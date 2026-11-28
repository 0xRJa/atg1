#include "hw_render.h"
#include "mgl_video.h"
#include "settings.h"
#include "pause_map.h"

#include "game_bridge.h"
#include "globals.h"
#include "gfx.h"
#include "map.h"
#include "player.h"
#include "graphics.h"
#include "frame_pace.h"

/* Defined in gfx.c. Not declared in gfx.h: adding them there shifts MSVC 4.2 code
   generation in the matching units that include it. */
void Gfx_Cache_LoadAnimFrame(uint32_t primitiveData, uint32_t primitiveFlags);
extern uint8_t* g_ActiveTexturePtr;
extern int32_t g_ActiveTexOriginU;
extern int32_t g_ActiveTexOriginV;
extern int32_t g_RenderingViewportClipLeft;
extern int32_t g_RenderingViewportClipRight;
extern int32_t g_RenderingViewportClipTop;
extern int32_t g_RenderingViewportClipBottom;

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define HW_TEX_SLOTS 4096
#define HW_TEX_BUCKETS 4096
#define HW_TILE_PITCH 256
#define HW_TILE_SIZE 64
#define HW_GRID_MAX 12
#define HW_HUD_OVERLAY_MAX 64

/* Software translucency (draw_mode 66) blends through the 50% table that
 * Gfx_Vram_RegisterMapTextureArena(..., 0.5) builds: (src + dst) / 2. */
#define HW_ALPHA_TRANSLUCENT 128
#define HW_ALPHA_OPAQUE 255

/* CPU HUD canvas clear value. 32-bit palettes never set the top byte, so any
 * other value is a pixel the HUD wrote this frame, pure black included. The
 * software path shows every written pixel; this keeps the same criterion. */
#define HW_HUD_CLEAR 0xFF000000u

/* Bucket heads and next links store slot + 1; 0 ends a chain. */
typedef struct HwTexCacheEntry
{
    const uint8_t* src;
    const uint8_t* pal;
    SDL_Texture* tex;
    uint32_t key;
    uint32_t fingerprint;
    int16_t u;
    int16_t v;
    int16_t w;
    int16_t h;
    uint16_t next;
    bool colorkey;
    bool occupied;
    bool referenced;
    /* tex is drawn later by the queued HUD overlays: never evict or rewrite it. */
    bool hud_queued;
} HwTexCacheEntry;

typedef struct HwHudOverlay
{
    SDL_Texture* tex;
    uint16_t slot;
    int16_t w, h;
    int16_t x0, x1, x2, x3;
    int16_t y0, y1, y2, y3;
} HwHudOverlay;


static SDL_Renderer* s_renderer;
static bool s_want_hw;
static bool s_game_ctx;
static bool s_targets_failed;
static int32_t s_max_texture_size;
static int32_t s_width;
static int32_t s_height;
static int32_t s_hud_width;
static int32_t s_hud_height;
static bool s_hud_pass;
static bool s_hud_pass_ran;
static int32_t s_saved_focal_zoom;

static SDL_Texture* s_world_target;
static SDL_Texture* s_hud_tex;
static uint32_t* s_hud_argb;
static size_t s_hud_argb_count;
static bool s_frame_started;
static int32_t s_hud_dirty_y0;
static int32_t s_hud_dirty_y1;
static HwHudOverlay s_hud_overlays[HW_HUD_OVERLAY_MAX];
static int32_t s_hud_overlay_count;
/* Textures replaced while a queued overlay still referenced them. */
static SDL_Texture* s_hud_retired[HW_HUD_OVERLAY_MAX];
static int32_t s_hud_retired_count;

static HwTexCacheEntry s_tex_cache[HW_TEX_SLOTS];
static uint16_t s_tex_bucket[HW_TEX_BUCKETS];
static uint32_t s_tex_clock;
static uint32_t* s_convert_buf;
static size_t s_convert_cap;

static SDL_ScaleMode Hw_OpaqueTileScaleMode(void)
{
    return Settings_GetTilesUseNearest() ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR;
}

static uint32_t Hw_HashKey(
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    uint32_t hash = 2166136261u;
    uintptr_t s = (uintptr_t)src;
    uintptr_t p = (uintptr_t)pal;

    hash ^= (uint32_t)(s & 0xFFFFFFFFu);
    hash *= 16777619u;
    hash ^= (uint32_t)(p & 0xFFFFFFFFu);
    hash *= 16777619u;
    hash ^= (uint32_t)u;
    hash *= 16777619u;
    hash ^= (uint32_t)v;
    hash *= 16777619u;
    hash ^= (uint32_t)w;
    hash *= 16777619u;
    hash ^= (uint32_t)h;
    hash *= 16777619u;
    hash ^= (uint32_t)colorkey;
    hash *= 16777619u;
    return hash;
}

static uint64_t Hw_MixWord(uint64_t hash, uint64_t word)
{
    hash ^= word;
    hash *= 0x100000001B3ull;
    return hash ^ (hash >> 29);
}

/* Change detection for texels the game rewrites in place (animated tiles).
 * Hashes eight bytes per step; the caller compares it with the stored value. */
static uint32_t Hw_Fingerprint(const uint8_t* src, int32_t u, int32_t v, int32_t w, int32_t h)
{
    uint64_t hash = 0xCBF29CE484222325ull;
    int32_t x;
    int32_t y;

    if (!src || w <= 0 || h <= 0)
        return 0;

    for (y = 0; y < h; ++y)
    {
        const uint8_t* row = src + (v + y) * HW_TILE_PITCH + u;
        uint64_t word;

        for (x = 0; x + 8 <= w; x += 8)
        {
            memcpy(&word, row + x, sizeof(word));
            hash = Hw_MixWord(hash, word);
        }
        if (x < w)
        {
            word = 0;
            memcpy(&word, row + x, (size_t)(w - x));
            hash = Hw_MixWord(hash, word);
        }
    }
    return (uint32_t)(hash ^ (hash >> 32));
}

static uint32_t Hw_LookupPalette(const uint8_t* pal, uint8_t index)
{
    uintptr_t p;

    if (!pal)
        return 0xFF000000u;

    /* Same BYTE1(pointer)=index trick as the software 32-bit span rasterizer. */
    p = (uintptr_t)pal;
    p = (p & ~(uintptr_t)0xFF00) | ((uintptr_t)index << 8);
    return *(const uint32_t*)p;
}

static void Hw_ConvertTile(
    uint32_t* dst,
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    int32_t x;
    int32_t y;

    for (y = 0; y < h; ++y)
    {
        const uint8_t* row = src + (v + y) * HW_TILE_PITCH + u;
        for (x = 0; x < w; ++x)
        {
            uint8_t idx = row[x];
            uint32_t c;
            uint8_t a;
            uint8_t r;
            uint8_t g;
            uint8_t b;

            if (colorkey && idx == 0)
            {
                dst[y * w + x] = 0;
                continue;
            }

            c = Hw_LookupPalette(pal, idx);
            a = 255;
            r = (uint8_t)((c >> 16) & 0xFF);
            g = (uint8_t)((c >> 8) & 0xFF);
            b = (uint8_t)(c & 0xFF);
            dst[y * w + x] = ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
        }
    }

    /* Copy RGB into transparent neighbors so bilinear edges are not black. */
    if (colorkey)
    {
        for (y = 0; y < h; ++y)
        {
            for (x = 0; x < w; ++x)
            {
                uint32_t px;
                int32_t nx;
                int32_t ny;
                if (dst[y * w + x] != 0)
                    continue;
                for (ny = y - 1; ny <= y + 1; ++ny)
                {
                    if (ny < 0 || ny >= h)
                        continue;
                    for (nx = x - 1; nx <= x + 1; ++nx)
                    {
                        if (nx < 0 || nx >= w)
                            continue;
                        px = dst[ny * w + nx];
                        if (px & 0xFF000000u)
                        {
                            dst[y * w + x] = px & 0x00FFFFFFu;
                            ny = y + 2;
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* Converts into a reusable scratch buffer that only grows. */
static const uint32_t* Hw_ConvertToScratch(
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    size_t count = (size_t)w * (size_t)h;

    if (count > s_convert_cap)
    {
        uint32_t* grown = (uint32_t*)realloc(s_convert_buf, count * sizeof(uint32_t));
        if (!grown)
            return NULL;
        s_convert_buf = grown;
        s_convert_cap = count;
    }
    Hw_ConvertTile(s_convert_buf, src, pal, u, v, w, h, colorkey);
    return s_convert_buf;
}

static SDL_Texture* Hw_CreateTileTexture(
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    const uint32_t* pixels = Hw_ConvertToScratch(src, pal, u, v, w, h, colorkey);
    SDL_Texture* tex;

    if (!pixels)
        return NULL;
    tex = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!tex)
        return NULL;

    /* Opaque tiles follow atg.ini (linear by default). Color-key sprites stay
     * nearest so index 0 does not smear into a black rectangle. */
    SDL_SetTextureScaleMode(tex, colorkey ? SDL_SCALEMODE_NEAREST : Hw_OpaqueTileScaleMode());
    SDL_SetTextureBlendMode(tex, colorkey ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_UpdateTexture(tex, NULL, pixels, w * 4);
    return tex;
}

static void Hw_EvictSlot(uint32_t slot)
{
    HwTexCacheEntry* e = &s_tex_cache[slot];
    uint16_t* link = &s_tex_bucket[e->key & (HW_TEX_BUCKETS - 1)];

    while (*link != 0 && *link != slot + 1)
        link = &s_tex_cache[*link - 1].next;
    if (*link != 0)
        *link = e->next;
    if (e->tex)
        SDL_DestroyTexture(e->tex);
    memset(e, 0, sizeof(*e));
}

/* Clock (second-chance) replacement: amortized O(1) per miss once full.
 * Two sweeps always find a victim, since at most HW_HUD_OVERLAY_MAX slots
 * are pinned by the HUD queue. Returns an unoccupied slot. */
static uint32_t Hw_ClaimSlot(void)
{
    uint32_t n;

    for (n = 0; n < 2u * HW_TEX_SLOTS; ++n)
    {
        uint32_t slot = s_tex_clock;
        HwTexCacheEntry* e = &s_tex_cache[slot];

        s_tex_clock = (s_tex_clock + 1) & (HW_TEX_SLOTS - 1);
        if (!e->occupied)
            return slot;
        if (e->hud_queued)
            continue;
        if (e->referenced)
        {
            e->referenced = false;
            continue;
        }
        Hw_EvictSlot(slot);
        return slot;
    }
    return HW_TEX_SLOTS;
}

static void Hw_RefreshEntry(HwTexCacheEntry* e, uint32_t fingerprint)
{
    SDL_Texture* tex;

    if (!e->hud_queued)
    {
        const uint32_t* pixels = Hw_ConvertToScratch(e->src, e->pal, e->u, e->v, e->w, e->h, e->colorkey);
        if (pixels && SDL_UpdateTexture(e->tex, NULL, pixels, e->w * 4))
            e->fingerprint = fingerprint;
        return;
    }

    /* A queued HUD overlay draws the current pixels at present. Give the entry
     * a new texture and keep the old one alive until the queue is reset. Each
     * retirement consumes a queued reference, so the array cannot overflow. */
    if (s_hud_retired_count >= HW_HUD_OVERLAY_MAX)
        return;
    tex = Hw_CreateTileTexture(e->src, e->pal, e->u, e->v, e->w, e->h, e->colorkey);
    if (!tex)
        return;
    s_hud_retired[s_hud_retired_count++] = e->tex;
    e->tex = tex;
    e->hud_queued = false;
    e->fingerprint = fingerprint;
}

static HwTexCacheEntry* Hw_GetTextureEntry(
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    uint32_t key;
    uint32_t fingerprint;
    uint32_t slot;
    uint16_t* head;
    uint16_t link;
    HwTexCacheEntry* e;
    SDL_Texture* tex;

    if (!s_renderer || !src || w <= 0 || h <= 0)
        return NULL;

    key = Hw_HashKey(src, pal, u, v, w, h, colorkey);
    fingerprint = Hw_Fingerprint(src, u, v, w, h);
    head = &s_tex_bucket[key & (HW_TEX_BUCKETS - 1)];

    for (link = *head; link != 0; link = e->next)
    {
        e = &s_tex_cache[link - 1];
        if (e->src == src && e->pal == pal && e->u == u && e->v == v
            && e->w == w && e->h == h && e->colorkey == colorkey)
        {
            e->referenced = true;
            if (e->fingerprint != fingerprint)
                Hw_RefreshEntry(e, fingerprint);
            return e;
        }
    }

    slot = Hw_ClaimSlot();
    if (slot >= HW_TEX_SLOTS)
        return NULL;

    /* On failure the claimed slot stays unoccupied and unlinked. */
    tex = Hw_CreateTileTexture(src, pal, u, v, w, h, colorkey);
    if (!tex)
        return NULL;

    e = &s_tex_cache[slot];
    e->src = src;
    e->pal = pal;
    e->tex = tex;
    e->key = key;
    e->fingerprint = fingerprint;
    e->u = (int16_t)u;
    e->v = (int16_t)v;
    e->w = (int16_t)w;
    e->h = (int16_t)h;
    e->colorkey = colorkey;
    e->occupied = true;
    e->referenced = true;
    e->hud_queued = false;
    e->next = *head;
    *head = (uint16_t)(slot + 1);
    return e;
}

static SDL_Texture* Hw_GetTexture(
    const uint8_t* src,
    const uint8_t* pal,
    int32_t u,
    int32_t v,
    int32_t w,
    int32_t h,
    bool colorkey)
{
    HwTexCacheEntry* e = Hw_GetTextureEntry(src, pal, u, v, w, h, colorkey);
    return e ? e->tex : NULL;
}

/* Unpins the queued overlays' textures and frees the ones replaced meanwhile. */
static void Hw_ResetHudQueue(void)
{
    int32_t i;

    for (i = 0; i < s_hud_overlay_count; ++i)
        s_tex_cache[s_hud_overlays[i].slot].hud_queued = false;
    s_hud_overlay_count = 0;

    for (i = 0; i < s_hud_retired_count; ++i)
        SDL_DestroyTexture(s_hud_retired[i]);
    s_hud_retired_count = 0;
}

static void Hw_DestroyCache(void)
{
    int32_t i;

    Hw_ResetHudQueue();
    for (i = 0; i < HW_TEX_SLOTS; ++i)
    {
        if (s_tex_cache[i].tex)
            SDL_DestroyTexture(s_tex_cache[i].tex);
    }
    memset(s_tex_cache, 0, sizeof(s_tex_cache));
    memset(s_tex_bucket, 0, sizeof(s_tex_bucket));
    s_tex_clock = 0;
}

static void Hw_DestroyTargets(void)
{
    if (s_world_target)
    {
        SDL_DestroyTexture(s_world_target);
        s_world_target = NULL;
    }
    if (s_hud_tex)
    {
        SDL_DestroyTexture(s_hud_tex);
        s_hud_tex = NULL;
    }
    free(s_hud_argb);
    s_hud_argb = NULL;
    s_hud_argb_count = 0;
    s_frame_started = false;
    s_hud_dirty_y0 = 0;
    s_hud_dirty_y1 = 0;
    Hw_ResetHudQueue();
}

static int32_t Hw_HudW(void)
{
    return s_hud_width > 0 ? s_hud_width : s_width;
}

static int32_t Hw_HudH(void)
{
    return s_hud_height > 0 ? s_hud_height : s_height;
}

/* Logged once: Hw_IsEnabled() turns false, so mgl_video.c rebinds the game
 * context at software sizes after this frame's present. Until then Hw_IsActive()
 * stays true and primitives are dropped, because the CPU canvas is still the
 * smaller HUD canvas and software rasterizing world-sized spans would overrun it. */
static bool Hw_FailTargets(const char* what, int32_t w, int32_t h)
{
    fprintf(stderr, "[HW] %s target %dx%d failed: %s; falling back to the software renderer\n",
        what, w, h, SDL_GetError());
    s_targets_failed = true;
    Hw_DestroyTargets();
    return false;
}

static bool Hw_EnsureTargets(void)
{
    int32_t hud_w;
    int32_t hud_h;
    bool hud_created = false;

    if (s_targets_failed || !s_renderer || s_width <= 0 || s_height <= 0)
        return false;

    hud_w = Hw_HudW();
    hud_h = Hw_HudH();

    if (!s_world_target)
    {
        s_world_target = SDL_CreateTexture(
            s_renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_TARGET,
            s_width,
            s_height);
        if (!s_world_target)
            return Hw_FailTargets("world", s_width, s_height);
        SDL_SetTextureScaleMode(s_world_target, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(s_world_target, SDL_BLENDMODE_NONE);
        /* Presents without a world pass reuse this target; start it black. */
        if (SDL_SetRenderTarget(s_renderer, s_world_target))
        {
            SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
            SDL_RenderClear(s_renderer);
            SDL_SetRenderTarget(s_renderer, NULL);
        }
    }

    if (!s_hud_tex)
    {
        s_hud_tex = SDL_CreateTexture(
            s_renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            hud_w,
            hud_h);
        if (!s_hud_tex)
            return Hw_FailTargets("HUD", hud_w, hud_h);
        SDL_SetTextureScaleMode(s_hud_tex, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(s_hud_tex, SDL_BLENDMODE_BLEND);
        hud_created = true;
    }

    if (s_hud_argb_count != (size_t)hud_w * (size_t)hud_h)
    {
        uint32_t* resized = (uint32_t*)realloc(
            s_hud_argb,
            (size_t)hud_w * (size_t)hud_h * sizeof(uint32_t));
        if (!resized)
            return Hw_FailTargets("HUD buffer", hud_w, hud_h);
        s_hud_argb = resized;
        s_hud_argb_count = (size_t)hud_w * (size_t)hud_h;
        memset(s_hud_argb, 0, s_hud_argb_count * sizeof(uint32_t));
        s_hud_dirty_y0 = 0;
        s_hud_dirty_y1 = 0;
    }

    /* A new streaming texture has undefined contents: upload every row once. */
    if (hud_created)
    {
        s_hud_dirty_y0 = 0;
        s_hud_dirty_y1 = hud_h;
    }

    return true;
}

static void Hw_ApplyClip(void)
{
    SDL_Rect clip;
    int32_t x0 = g_RenderingViewportClipLeft;
    int32_t y0 = g_RenderingViewportClipTop;
    int32_t x1 = g_RenderingViewportClipRight;
    int32_t y1 = g_RenderingViewportClipBottom;

    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 < x0)
        x1 = x0;
    if (y1 < y0)
        y1 = y0;

    clip.x = x0;
    clip.y = y0;
    clip.w = x1 - x0 + 1;
    clip.h = y1 - y0 + 1;
    SDL_SetRenderClipRect(s_renderer, &clip);
}

static bool Hw_BeginWorldPass(void)
{
    if (!Hw_IsActive())
        return false;
    if (!Hw_EnsureTargets())
        return false;
    if (s_frame_started)
        return true;

    if (!SDL_SetRenderTarget(s_renderer, s_world_target))
        return false;

    SDL_SetRenderDrawBlendMode(s_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
    SDL_RenderClear(s_renderer);
    Hw_ApplyClip();
    s_frame_started = true;
    return true;
}

static int32_t Hw_GridDiv(float x0, float y0, float x1, float y1)
{
    float dx = x1 - x0;
    float dy = y1 - y0;
    int32_t n = (int32_t)(SDL_sqrtf(dx * dx + dy * dy) * (1.f / 24.f) + 0.5f);
    if (n < 1)
        n = 1;
    if (n > HW_GRID_MAX)
        n = HW_GRID_MAX;
    return n;
}

static void Hw_DrawQuad(
    SDL_Texture* tex,
    float x0,
    float y0,
    float x1,
    float y1,
    float x2,
    float y2,
    float x3,
    float y3,
    float u0,
    float v0,
    float u1,
    float v1,
    float u2,
    float v2,
    float u3,
    float v3,
    float alpha)
{
    SDL_Vertex verts[(HW_GRID_MAX + 1) * (HW_GRID_MAX + 1)];
    int32_t indices[HW_GRID_MAX * HW_GRID_MAX * 6];
    /* SDL_RenderGeometry ignores texture alpha mod; modulate per vertex. */
    SDL_FColor color = { 1.f, 1.f, 1.f, 1.f };
    int32_t ns;
    int32_t nt;
    int32_t s;
    int32_t t;
    int32_t nverts;
    int32_t nidx;

    if (!tex)
        return;
    color.a = alpha;

    /* Software spans lerp independently along each axis of the trapezoid.
     * Two affine triangles on a perspective lid make grout/window lines
     * swim; a bilinear grid matches the span walker. */
    ns = Hw_GridDiv(x0, y0, x1, y1);
    t = Hw_GridDiv(x3, y3, x2, y2);
    if (t > ns)
        ns = t;
    nt = Hw_GridDiv(x0, y0, x3, y3);
    t = Hw_GridDiv(x1, y1, x2, y2);
    if (t > nt)
        nt = t;

    nverts = 0;
    for (t = 0; t <= nt; ++t)
    {
        float ft = (float)t / (float)nt;
        float it = 1.f - ft;
        float xa = x0 * it + x3 * ft;
        float ya = y0 * it + y3 * ft;
        float ua = u0 * it + u3 * ft;
        float va = v0 * it + v3 * ft;
        float xb = x1 * it + x2 * ft;
        float yb = y1 * it + y2 * ft;
        float ub = u1 * it + u2 * ft;
        float vb = v1 * it + v2 * ft;
        for (s = 0; s <= ns; ++s)
        {
            float fs = (float)s / (float)ns;
            float is = 1.f - fs;
            SDL_Vertex* vt = &verts[nverts++];
            vt->position.x = xa * is + xb * fs;
            vt->position.y = ya * is + yb * fs;
            vt->tex_coord.x = ua * is + ub * fs;
            vt->tex_coord.y = va * is + vb * fs;
            vt->color = color;
        }
    }

    nidx = 0;
    for (t = 0; t < nt; ++t)
    {
        for (s = 0; s < ns; ++s)
        {
            int32_t i0 = t * (ns + 1) + s;
            int32_t i1 = i0 + 1;
            int32_t i2 = i0 + (ns + 1);
            int32_t i3 = i2 + 1;
            indices[nidx++] = i0;
            indices[nidx++] = i1;
            indices[nidx++] = i3;
            indices[nidx++] = i0;
            indices[nidx++] = i3;
            indices[nidx++] = i2;
        }
    }

    SDL_RenderGeometry(s_renderer, tex, verts, nverts, indices, nidx);
}

static void Hw_Uv64(bool flip_u, float* u0, float* v0, float* u1, float* v1, float* u2, float* v2, float* u3, float* v3)
{
    const float a = 0.5f / 64.f;
    const float b = 63.5f / 64.f;

    *u0 = a;
    *v0 = a;
    *u1 = b;
    *v1 = a;
    *u2 = b;
    *v2 = b;
    *u3 = a;
    *v3 = b;
    if (flip_u)
    {
        *u0 = b;
        *u1 = a;
        *u2 = a;
        *u3 = b;
    }
}

/* Walls: software spans walk texture U down the column and V across X (90° CCW
 * from the floor/lid mapping). 0x400000 still flips U. */
static void Hw_Uv64Wall(bool flip_u, float* u0, float* v0, float* u1, float* v1, float* u2, float* v2, float* u3, float* v3)
{
    const float a = 0.5f / 64.f;
    const float b = 63.5f / 64.f;

    if (flip_u)
    {
        *u0 = b;
        *v0 = a;
        *u1 = b;
        *v1 = b;
        *u2 = a;
        *v2 = b;
        *u3 = a;
        *v3 = a;
    }
    else
    {
        *u0 = a;
        *v0 = a;
        *u1 = a;
        *v1 = b;
        *u2 = b;
        *v2 = b;
        *u3 = b;
        *v3 = a;
    }
}

static uint32_t Hw_SwapUvFlagBits(uint32_t primitiveFlags)
{
    uint32_t v9 = primitiveFlags & 0x400000;
    uint32_t v10 = primitiveFlags & 0x200000;
    uint32_t remapped = primitiveFlags & 0xFF9FFFFF;
    if (v9)
        remapped |= 0x200000u;
    if (v10)
        remapped |= 0x400000u;
    return remapped ^ 0x400000;
}

/* Shared floor/wall vertex swizzle. Rotation bytes 0x80 and 0xC0 (bit 0x8000)
 * flip U (0x400000) and transpose when 0x200000 is clear; 0x00 and 0x40
 * transpose when 0x200000 is set. */
static bool Hw_SwizzleTransposed(uint32_t* flags)
{
    if ((*flags & 0x8000u) != 0)
    {
        *flags ^= 0x400000u;
        return (*flags & 0x200000u) == 0;
    }
    return (*flags & 0x200000u) != 0;
}

void Hw_Init(struct SDL_Renderer* renderer)
{
    SDL_PropertiesID props;

    s_renderer = renderer;
    s_want_hw = Settings_GetRendererIsHardware() != 0;
    s_targets_failed = false;
    s_max_texture_size = 0;
    props = renderer ? SDL_GetRendererProperties(renderer) : 0;
    if (props)
        s_max_texture_size = (int32_t)SDL_GetNumberProperty(props, SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);
    printf("[HW] renderer=%s tiles=%s (atg.ini)\n",
        s_want_hw ? "hardware" : "software",
        Settings_GetTilesUseNearest() ? "nearest" : "linear");
}

void Hw_Shutdown(void)
{
    Hw_DestroyCache();
    Hw_DestroyTargets();
    free(s_convert_buf);
    s_convert_buf = NULL;
    s_convert_cap = 0;
    s_renderer = NULL;
    s_game_ctx = false;
}

void Hw_ReleaseLevelTextures(void)
{
    Hw_DestroyCache();
}

void Hw_SetEnabled(bool enabled)
{
    /* Switching hardware back on retries targets that failed earlier. */
    if (enabled && !s_want_hw)
        s_targets_failed = false;
    s_want_hw = enabled;
}

bool Hw_IsEnabled(void)
{
    return s_want_hw && !s_targets_failed;
}

/* Fixed when the game context is bound, so the camera, the CPU canvas and the
 * rasterizer choice always agree; mgl_video.c rebinds when Hw_IsEnabled() changes. */
bool Hw_IsActive(void)
{
    return s_game_ctx && s_renderer != NULL;
}

int32_t Hw_GetMaxTextureSize(void)
{
    return s_max_texture_size;
}

static void Hw_FillHudCanvas(int32_t y0, int32_t y1)
{
    uint8_t* fb = Game_GetFramebuffer();
    int32_t x;
    int32_t y;
    int32_t pitch;
    int32_t hud_w = Hw_HudW();
    int32_t hud_h = Hw_HudH();

    if (!fb || hud_w <= 0)
        return;
    if (y0 < 0)
        y0 = 0;
    if (y1 > hud_h)
        y1 = hud_h;
    pitch = g_MglStrideBytes;
    if (pitch <= 0)
        return;
    for (y = y0; y < y1; ++y)
    {
        uint32_t* row = (uint32_t*)(fb + y * pitch);
        for (x = 0; x < hud_w; ++x)
            row[x] = HW_HUD_CLEAR;
    }
}

void Hw_OnVideoContextChanged(int32_t width, int32_t height, int32_t hud_w, int32_t hud_h, bool is_game)
{
    Hw_DestroyTargets();
    s_width = width;
    s_height = height;
    s_hud_width = hud_w > 0 ? hud_w : width;
    s_hud_height = hud_h > 0 ? hud_h : height;
    s_game_ctx = is_game && Hw_IsEnabled();
    s_frame_started = false;
    s_hud_pass = false;
    s_hud_pass_ran = false;
    if (Hw_IsActive())
        Hw_FillHudCanvas(0, Hw_HudH());
}

void Hw_BeginHudPass(void)
{
    int32_t hud_w;
    int32_t hud_h;
    uint8_t* fb;
    PlayerCamera* cam;

    if (!Hw_IsActive())
        return;

    hud_w = Hw_HudW();
    hud_h = Hw_HudH();
    fb = Game_GetFramebuffer();
    g_MglStrideBytes = hud_w * 4;
    g_ScreenWidthPitch = hud_w;
    if (fb)
    {
        Gfx_UpdateScanlineTable(fb, g_MglStrideBytes, (uint32_t)hud_h);
        Mgl_Engine_SetRenderTargetCanvas(hud_w, hud_h, fb);
        g_VisibleScreenBuffer = fb;
    }

    s_hud_pass = true;
    s_hud_pass_ran = true;
    Hw_ResetHudQueue();
    if (hud_w == s_width && hud_h == s_height)
        return;

    cam = Player_GetCameraContext(g_LocalPlayerId);
    s_saved_focal_zoom = cam->focal_zoom_length;
    Player_SetupPlayerCamera(g_LocalPlayerId, hud_w, hud_h);
    cam->focal_zoom_length = cam->camera_target_scale * hud_w / 320;
    MglSdl_ApplyCameraAspect(g_LocalPlayerId);
    Gfx_UpdateCameraState();
    Gfx_SetViewportClipRect(0, 0, hud_w - 1, hud_h - 1);
}

void Hw_EndHudPass(void)
{
    PlayerCamera* cam;

    if (!s_hud_pass)
        return;

    s_hud_pass = false;
    if (Hw_HudW() == s_width && Hw_HudH() == s_height)
        return;

    cam = Player_GetCameraContext(g_LocalPlayerId);
    Player_SetupPlayerCamera(g_LocalPlayerId, s_width, s_height);
    MglSdl_ApplyCameraAspect(g_LocalPlayerId);
    cam->focal_zoom_length = s_saved_focal_zoom;
    Gfx_UpdateCameraState();
    Gfx_SetViewportClipRect(0, 0, s_width - 1, s_height - 1);
}

bool Hw_IsHudPass(void)
{
    return s_hud_pass;
}

void Hw_SubmitFloorPrimitive(
    uint32_t renderFlags,
    uint32_t textureId,
    int16_t v2_x,
    int16_t v2_y,
    int16_t v1_x,
    int16_t v1_y,
    int16_t v0_x,
    int16_t v0_y)
{
    int32_t a0x, a0y, a1x, a1y, a2x, a2y;
    SDL_Texture* tex;
    float u0, v0, u1, v1, u2, v2, u3, v3;
    bool flip_u;

    if (!Hw_BeginWorldPass())
        return;

    Gfx_Cache_LoadAnimFrame(textureId, renderFlags);

    if (Hw_SwizzleTransposed(&renderFlags))
    {
        a2x = v0_y;
        a2y = v0_x;
        a1x = v2_x;
        a1y = v2_y;
        a0x = v1_x;
        a0y = v1_y;
    }
    else
    {
        a2x = v0_x;
        a2y = v0_y;
        a1x = v1_x;
        a1y = v1_y;
        a0x = v2_x;
        a0y = v2_y;
    }

    tex = Hw_GetTexture(
        g_ActiveTexturePtr,
        g_ActiveColorPalettePtr,
        g_ActiveTexOriginU,
        g_ActiveTexOriginV,
        HW_TILE_SIZE,
        HW_TILE_SIZE,
        (renderFlags & 0x80) != 0);
    flip_u = (renderFlags & 0x400000) != 0;
    Hw_Uv64(flip_u, &u0, &v0, &u1, &v1, &u2, &v2, &u3, &v3);

    /* Span floor: Y from a2x..a2y, X left a0x->a1x, X right a0y->a1y. */
    Hw_DrawQuad(
        tex,
        (float)a0x, (float)a2x,
        (float)a0y, (float)a2x,
        (float)a1y, (float)a2y,
        (float)a1x, (float)a2y,
        u0, v0, u1, v1, u2, v2, u3, v3,
        1.f);
}

void Hw_SubmitPrimitive(
    uint32_t primitiveFlags,
    uint32_t primitiveData,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    int16_t x2,
    int16_t y2)
{
    uint32_t flagsb;
    int32_t v0x, v0y, v2x, v2y, v3x, v3y;
    SDL_Texture* tex;
    float u0, v0, u1, v1, u2, v2, u3, v3;
    bool flip_u;

    if (!Hw_BeginWorldPass())
        return;

    {
        uint32_t v8 = primitiveFlags & 0xC000;
        if (v8 > 0x4000)
        {
            if (v8 == 0x8000)
                primitiveFlags = (primitiveFlags & 0xFFFF3FFF) | 0xC000;
            else if (v8 == 49152)
                primitiveFlags &= 0xFFFF3FFF;
        }
        else if (v8 == 0x4000)
        {
            primitiveFlags = (primitiveFlags & 0xFFFF3FFF) | 0x8000;
        }
        else if ((primitiveFlags & 0xC000) == 0)
        {
            primitiveFlags = (primitiveFlags & 0xFFFF3FFF) | 0x4000;
        }
    }
    Gfx_Cache_LoadAnimFrame(primitiveData, primitiveFlags);
    flagsb = Hw_SwapUvFlagBits(primitiveFlags);

    if (Hw_SwizzleTransposed(&flagsb))
    {
        v0x = y2;
        v0y = x2;
        v2x = y0;
        v2y = x0;
        v3x = y1;
        v3y = x1;
    }
    else
    {
        v0x = x2;
        v0y = y2;
        v2x = x0;
        v2y = y0;
        v3x = x1;
        v3y = y1;
    }

    tex = Hw_GetTexture(
        g_ActiveTexturePtr,
        g_ActiveColorPalettePtr,
        g_ActiveTexOriginU,
        g_ActiveTexOriginV,
        HW_TILE_SIZE,
        HW_TILE_SIZE,
        (flagsb & 0x80) != 0);
    flip_u = (flagsb & 0x400000) != 0;
    Hw_Uv64Wall(flip_u, &u0, &v0, &u1, &v1, &u2, &v2, &u3, &v3);

    /* Span wall: X from v0x..v0y, top Y v2x->v2y, bottom Y v3x->v3y. */
    Hw_DrawQuad(
        tex,
        (float)v0x, (float)v2x,
        (float)v0y, (float)v2y,
        (float)v0y, (float)v3y,
        (float)v0x, (float)v3x,
        u0, v0, u1, v1, u2, v2, u3, v3,
        1.f);
}

/* Software sprite setup puts texel 0 on one vertex and texel w-1 on the
 * opposite one, so w-1 texels span the quad. Map vertices to texel centres,
 * like the Hw_DrawQuad fallback's half-texel UVs. */
static void Hw_SpriteTexelRect(int16_t w, int16_t h, SDL_FRect* r)
{
    r->x = w > 1 ? 0.5f : 0.f;
    r->y = h > 1 ? 0.5f : 0.f;
    r->w = w > 1 ? (float)(w - 1) : (float)w;
    r->h = h > 1 ? (float)(h - 1) : (float)h;
}

static void Hw_SubmitSpriteQuad(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight,
    uint8_t alpha)
{
    const uint8_t* src;
    int32_t u;
    int32_t v;
    SDL_Texture* tex;
    SDL_FRect texels;
    SDL_FPoint origin;
    SDL_FPoint right;
    SDL_FPoint down;
    const float ua = 0.5f;
    const float va = 0.5f;
    float uw;
    float vh;
    bool drawn;

    if (!Hw_BeginWorldPass())
        return;
    if (textureWidth <= 0 || textureHeight <= 0)
        return;

    src = (const uint8_t*)(packedTextureHandle & ~(uintptr_t)0xFFFF);
    u = (int32_t)(packedTextureHandle & 0xFFu);
    v = (int32_t)((packedTextureHandle >> 8) & 0xFFu);
    tex = Hw_GetTexture(src, g_ActiveColorPalettePtr, u, v, textureWidth, textureHeight, true);
    if (!tex)
        return;
    uw = (float)textureWidth;
    vh = (float)textureHeight;

    /* Software texels: v1=(0,0), v0=(w-1,0), v2=(0,h-1). Use the copy
     * pipeline (same as HUD) so index-0 alpha actually composites. */
    Hw_SpriteTexelRect(textureWidth, textureHeight, &texels);
    origin.x = (float)x1;
    origin.y = (float)y1;
    right.x = (float)x0;
    right.y = (float)y0;
    down.x = (float)x2;
    down.y = (float)y2;
    SDL_SetTextureAlphaMod(tex, alpha);
    drawn = SDL_RenderTextureAffine(s_renderer, tex, &texels, &origin, &right, &down);
    SDL_SetTextureAlphaMod(tex, HW_ALPHA_OPAQUE);
    if (drawn)
        return;

    Hw_DrawQuad(
        tex,
        (float)x0, (float)y0,
        (float)x1, (float)y1,
        (float)x2, (float)y2,
        (float)x3, (float)y3,
        (uw - ua) / uw, va / vh,
        ua / uw, va / vh,
        ua / uw, (vh - va) / vh,
        (uw - ua) / uw, (vh - va) / vh,
        (float)alpha / 255.f);
}

void Hw_SetupSolidPolygon(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight)
{
    Hw_SubmitSpriteQuad(
        packedTextureHandle, x0, x1, x2, x3, y0, y1, y2, y3,
        textureWidth, textureHeight, HW_ALPHA_OPAQUE);
}

static void Hw_QueueHudOverlay(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight)
{
    HwHudOverlay* o;
    HwTexCacheEntry* e;
    const uint8_t* src;
    int32_t u;
    int32_t v;

    if (s_hud_overlay_count >= HW_HUD_OVERLAY_MAX)
        return;
    if (textureWidth <= 0 || textureHeight <= 0)
        return;

    src = (const uint8_t*)(packedTextureHandle & ~(uintptr_t)0xFFFF);
    u = (int32_t)(packedTextureHandle & 0xFFu);
    v = (int32_t)((packedTextureHandle >> 8) & 0xFFu);
    e = Hw_GetTextureEntry(src, g_ActiveColorPalettePtr, u, v, textureWidth, textureHeight, true);
    if (!e)
        return;

    e->hud_queued = true;
    o = &s_hud_overlays[s_hud_overlay_count++];
    o->tex = e->tex;
    o->slot = (uint16_t)(e - s_tex_cache);
    o->w = textureWidth;
    o->h = textureHeight;
    o->x0 = x0;
    o->x1 = x1;
    o->x2 = x2;
    o->x3 = x3;
    o->y0 = y0;
    o->y1 = y1;
    o->y2 = y2;
    o->y3 = y3;
}

static void Hw_MapHudToDest(const SDL_FRect* dest, float hud_w, float hud_h, float x, float y, SDL_FPoint* out)
{
    out->x = dest->x + x * dest->w / hud_w;
    out->y = dest->y + y * dest->h / hud_h;
}

/* The queue persists until the next HUD pass, so a present without new
 * drawing shows the same overlays again. */
static void Hw_DrawHudOverlays(const SDL_FRect* dest)
{
    int32_t i;
    float hud_w = (float)Hw_HudW();
    float hud_h = (float)Hw_HudH();

    if (s_hud_overlay_count <= 0 || hud_w <= 0.f || hud_h <= 0.f)
        return;

    for (i = 0; i < s_hud_overlay_count; ++i)
    {
        const HwHudOverlay* o = &s_hud_overlays[i];
        SDL_FRect texels;
        SDL_FPoint origin;
        SDL_FPoint right;
        SDL_FPoint down;

        if (!o->tex)
            continue;

        Hw_SpriteTexelRect(o->w, o->h, &texels);
        Hw_MapHudToDest(dest, hud_w, hud_h, (float)o->x1, (float)o->y1, &origin);
        Hw_MapHudToDest(dest, hud_w, hud_h, (float)o->x0, (float)o->y0, &right);
        Hw_MapHudToDest(dest, hud_w, hud_h, (float)o->x2, (float)o->y2, &down);
        SDL_SetTextureAlphaMod(o->tex, HW_ALPHA_TRANSLUCENT);
        SDL_RenderTextureAffine(s_renderer, o->tex, &texels, &origin, &right, &down);
        SDL_SetTextureAlphaMod(o->tex, HW_ALPHA_OPAQUE);
    }
}

void Hw_SetupOverlayPolygon(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight)
{
    if (s_hud_pass)
    {
        Hw_QueueHudOverlay(
            packedTextureHandle, x0, x1, x2, x3, y0, y1, y2, y3, textureWidth, textureHeight);
        return;
    }

    /* Gfx_SetupOverlayPolygon is the translucent sprite path (draw_mode 66). */
    Hw_SubmitSpriteQuad(
        packedTextureHandle, x0, x1, x2, x3, y0, y1, y2, y3,
        textureWidth, textureHeight, HW_ALPHA_TRANSLUCENT);
}

void Hw_RasterizePrimitiveSetup(
    uint32_t renderFlags,
    uint32_t textureId,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t u0,
    int16_t u1,
    int16_t u2,
    int16_t u3,
    int16_t v0,
    int16_t v1,
    int16_t v2,
    int16_t v3)
{
    SDL_Texture* tex;
    float inv = 1.f / 64.f;
    bool colorkey = (renderFlags & 0x80) != 0;

    if (!Hw_BeginWorldPass())
        return;

    Gfx_Cache_LoadAnimFrame(textureId, renderFlags);
    tex = Hw_GetTexture(
        g_ActiveTexturePtr,
        g_ActiveColorPalettePtr,
        g_ActiveTexOriginU,
        g_ActiveTexOriginV,
        HW_TILE_SIZE,
        HW_TILE_SIZE,
        colorkey);

    if (u3 >= 0)
    {
        Hw_DrawQuad(
            tex,
            (float)x0, (float)y0,
            (float)x1, (float)y1,
            (float)x2, (float)y2,
            (float)x3, (float)y3,
            (u0 + 0.5f) * inv, (v0 + 0.5f) * inv,
            (u1 + 0.5f) * inv, (v1 + 0.5f) * inv,
            (u2 + 0.5f) * inv, (v2 + 0.5f) * inv,
            (u3 + 0.5f) * inv, (v3 + 0.5f) * inv,
            1.f);
    }
    else
    {
        Hw_DrawQuad(
            tex,
            (float)x0, (float)y0,
            (float)x1, (float)y1,
            (float)x2, (float)y2,
            (float)x2, (float)y2,
            (u0 + 0.5f) * inv, (v0 + 0.5f) * inv,
            (u1 + 0.5f) * inv, (v1 + 0.5f) * inv,
            (u2 + 0.5f) * inv, (v2 + 0.5f) * inv,
            (u2 + 0.5f) * inv, (v2 + 0.5f) * inv,
            1.f);
    }
}

void Hw_LetterboxDest(int32_t win_w, int32_t win_h, int32_t content_w, int32_t content_h, SDL_FRect* dst)
{
    float scale_x;
    float scale_y;
    float scale;
    float dw;
    float dh;

    if (content_w < 1)
        content_w = 1;
    if (content_h < 1)
        content_h = 1;

    scale_x = (float)win_w / (float)content_w;
    scale_y = (float)win_h / (float)content_h;
    scale = (scale_x < scale_y) ? scale_x : scale_y;
    dw = (float)content_w * scale;
    dh = (float)content_h * scale;
    dst->w = dw;
    dst->h = dh;
    dst->x = ((float)win_w - dw) * 0.5f;
    dst->y = ((float)win_h - dh) * 0.5f;
}

static bool Hw_HudRowDrawn(const uint32_t* src, int32_t w)
{
    const uint64_t clear2 = ((uint64_t)HW_HUD_CLEAR << 32) | HW_HUD_CLEAR;
    uint64_t diff = 0;
    int32_t x;

    for (x = 0; x + 1 < w; x += 2)
    {
        uint64_t pair;
        memcpy(&pair, src + x, sizeof(pair));
        diff |= pair ^ clear2;
    }
    if (x < w)
        diff |= (uint64_t)(src[x] ^ HW_HUD_CLEAR);
    return diff != 0;
}

static bool Hw_HudCanvasDrawn(const uint8_t* fb, int32_t pitch, int32_t hud_w, int32_t hud_h)
{
    int32_t y;

    for (y = 0; y < hud_h; ++y)
    {
        if (Hw_HudRowDrawn((const uint32_t*)(fb + y * pitch), hud_w))
            return true;
    }
    return false;
}

static void Hw_ConvertHudRow(uint32_t* dst, const uint32_t* src, int32_t w)
{
    int32_t x;
    for (x = 0; x < w; ++x)
    {
        uint32_t c = src[x];
        dst[x] = (c != HW_HUD_CLEAR) ? (c | 0xFF000000u) : 0;
    }
}

static void Hw_UploadHud(void)
{
    const uint8_t* fb = Game_GetFramebuffer();
    int32_t y;
    int32_t pitch;
    int32_t new_y0;
    int32_t new_y1;
    int32_t upload_y0;
    int32_t upload_y1;
    int32_t old_y0 = s_hud_dirty_y0;
    int32_t old_y1 = s_hud_dirty_y1;
    int32_t hud_w = Hw_HudW();
    int32_t hud_h = Hw_HudH();

    if (!fb || !s_hud_argb || !s_hud_tex)
        return;

    pitch = g_MglStrideBytes;

    /* Nothing drawn since the last present: keep the previous HUD, as the
     * software path re-presents its unchanged framebuffer. */
    if (!s_hud_pass_ran && !s_frame_started && !Hw_HudCanvasDrawn(fb, pitch, hud_w, hud_h))
        return;

    new_y0 = hud_h;
    new_y1 = 0;

    for (y = 0; y < hud_h; ++y)
    {
        const uint32_t* src = (const uint32_t*)(fb + y * pitch);
        uint32_t* dst = s_hud_argb + y * hud_w;
        if (Hw_HudRowDrawn(src, hud_w))
        {
            Hw_ConvertHudRow(dst, src, hud_w);
            if (y < new_y0)
                new_y0 = y;
            new_y1 = y + 1;
        }
        else if (y >= old_y0 && y < old_y1)
        {
            memset(dst, 0, (size_t)hud_w * 4u);
        }
    }

    if (new_y0 >= new_y1)
    {
        if (old_y1 > old_y0)
        {
            SDL_Rect rect;
            rect.x = 0;
            rect.y = old_y0;
            rect.w = hud_w;
            rect.h = old_y1 - old_y0;
            SDL_UpdateTexture(s_hud_tex, &rect, s_hud_argb + old_y0 * hud_w, hud_w * 4);
        }
        s_hud_dirty_y0 = 0;
        s_hud_dirty_y1 = 0;
        return;
    }

    upload_y0 = old_y0 < new_y0 ? old_y0 : new_y0;
    upload_y1 = old_y1 > new_y1 ? old_y1 : new_y1;
    if (upload_y1 > upload_y0)
    {
        SDL_Rect rect;
        rect.x = 0;
        rect.y = upload_y0;
        rect.w = hud_w;
        rect.h = upload_y1 - upload_y0;
        SDL_UpdateTexture(s_hud_tex, &rect, s_hud_argb + upload_y0 * hud_w, hud_w * 4);
    }

    s_hud_dirty_y0 = new_y0;
    s_hud_dirty_y1 = new_y1;
}

bool Hw_TryPresent(int32_t window_pixel_w, int32_t window_pixel_h)
{
    SDL_FRect dest;
    Uint64 t0;
    Uint64 t1;
    Uint64 t2;
    Uint64 t3;
    Uint64 t4;

    if (!Hw_IsActive())
        return false;
    if (!Hw_EnsureTargets())
        return false;

    /* Without a world pass this frame the world target still holds the last
     * frame (software likewise re-presents its framebuffer). */
    SDL_SetRenderClipRect(s_renderer, NULL);
    SDL_SetRenderTarget(s_renderer, NULL);

    t0 = SDL_GetTicksNS();
    Hw_UploadHud();
    Hw_FillHudCanvas(s_hud_dirty_y0, s_hud_dirty_y1);
    t1 = SDL_GetTicksNS();
    Hw_LetterboxDest(window_pixel_w, window_pixel_h, s_width, s_height, &dest);

    SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, 255);
    SDL_RenderClear(s_renderer);
    SDL_RenderTexture(s_renderer, s_world_target, NULL, &dest);
    SDL_RenderTexture(s_renderer, s_hud_tex, NULL, &dest);
    Hw_DrawHudOverlays(&dest);
    AtgPauseMap_Draw(s_renderer, &dest);
    t2 = SDL_GetTicksNS();
    SDL_RenderPresent(s_renderer);
    t3 = SDL_GetTicksNS();

    s_frame_started = false;
    s_hud_pass_ran = false;
    t4 = SDL_GetTicksNS();

    Platform_FrameStats_NotePresent(t1 - t0, t2 - t1, t3 - t2, t4 - t3, true);
    return true;
}
