#include "mgl_video.h"
#include "game_bridge.h"
#include "stubs.h"

#include "platform/mglimpl.h"
#include "globals.h"
#include "player.h"
#include "gfx.h"
#include "graphics.h"
#include "hud.h"
#include "hw_render.h"
#include "settings.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MENU_WIDTH  640
#define MENU_HEIGHT 480
/* Software gameplay and the HUD rasterize at 1/N of the selected aspect fit. */
#define GAME_PRESENT_SCALE 2

/* Original Engine_SwitchContext treats (uint32_t)-1 as front-end and -2 as Smacker. */
#define MGL_SDL_CONTEXT_MOVIE ((uint32_t)-2)
#define MGL_SDL_CONTEXT_MENU  ((uint32_t)-1)

typedef enum {
    VIDEO_CTX_UNBOUND = 0,
    VIDEO_CTX_MENU,
    VIDEO_CTX_GAME,
    VIDEO_CTX_MOVIE
} VideoContext;

uint32_t g_GameScreenWidth;
uint32_t g_GameScreenHeight;

static GameVideoState g_video_state = {
    .width = MENU_WIDTH,
    .height = MENU_HEIGHT,
    .bpp = 16,
    .pitch = MENU_WIDTH * 2,
    .mode_changed = false
};

static VideoContext g_video_ctx = VIDEO_CTX_UNBOUND;
/* Selected only on gameplay entry; resizing retains this aspect. */
static bool s_game_widescreen;
static uint8_t* g_menu_framebuffer = NULL;
static uint8_t* g_game_framebuffer = NULL;
static size_t g_game_framebuffer_bytes = 0;
static uint8_t* g_bound_framebuffer = NULL;

static int32_t g_window_pixel_w = MENU_WIDTH;
static int32_t g_window_pixel_h = MENU_HEIGHT;

static void PublishVideoState(int32_t width, int32_t height, int32_t bpp)
{
    if (g_video_state.width != width
        || g_video_state.height != height
        || g_video_state.bpp != bpp)
    {
        g_video_state.mode_changed = true;
    }

    g_video_state.width = width;
    g_video_state.height = height;
    g_video_state.bpp = bpp;
    g_video_state.pitch = width * (bpp / 8);
}

static void ComputeFit43(int32_t win_w, int32_t win_h, int32_t* out_w, int32_t* out_h)
{
    int32_t k;

    if (win_w < 4)
        win_w = 4;
    if (win_h < 3)
        win_h = 3;

    /* Largest 4:3 with 3*w == 4*h so is_widescreen_mode stays off. */
    k = win_w / 4;
    if (k > win_h / 3)
        k = win_h / 3;
    if (k < 1)
        k = 1;

    /* g_ScanlineBufferTable has SCANLINE_TABLE_SIZE entries. */
    if (3 * k >= SCANLINE_TABLE_SIZE)
        k = (SCANLINE_TABLE_SIZE - 1) / 3;

    *out_w = 4 * k;
    *out_h = 3 * k;
}

static void ComputeFit169(int32_t win_w, int32_t win_h, int32_t* out_w, int32_t* out_h)
{
    int32_t k = win_w / 16;
    if (k > win_h / 9)
        k = win_h / 9;
    /* Unclipped HUD blits require at least 640x480; keep exact 16:9. */
    if (k < 54)
        k = 54;
    if (k > (SCANLINE_TABLE_SIZE - 1) / 9)
        k = (SCANLINE_TABLE_SIZE - 1) / 9;
    *out_w = 16 * k;
    *out_h = 9 * k;
}

/* Window size divided by scale, fitted to the selected aspect. max_size > 0
   caps both sides to the GPU texture limit; the fits keep their exact aspect. */
static void ComputeRenderSize(bool widescreen, int32_t scale, int32_t max_size,
    int32_t* out_w, int32_t* out_h)
{
    int32_t fit_w = g_window_pixel_w / scale;
    int32_t fit_h = g_window_pixel_h / scale;

    if (max_size > 0)
    {
        if (fit_w > max_size)
            fit_w = max_size;
        if (fit_h > max_size)
            fit_h = max_size;
    }
    if (widescreen)
        ComputeFit169(fit_w, fit_h, out_w, out_h);
    else
        ComputeFit43(fit_w, fit_h, out_w, out_h);
    /* HUD sprites are authored for >= 640x480 and blit with no dest clip. */
    if (*out_w < MENU_WIDTH)
        *out_w = MENU_WIDTH;
    if (*out_h < MENU_HEIGHT)
        *out_h = MENU_HEIGHT;
}

static void ComputeGameRenderSize(bool widescreen, int32_t* out_w, int32_t* out_h)
{
    if (Hw_IsEnabled())
        ComputeRenderSize(widescreen, 1, Hw_GetMaxTextureSize(), out_w, out_h);
    else
        ComputeRenderSize(widescreen, GAME_PRESENT_SCALE, 0, out_w, out_h);
}

static void ComputeHudRenderSize(bool widescreen, int32_t* out_w, int32_t* out_h)
{
    ComputeRenderSize(widescreen, GAME_PRESENT_SCALE, Hw_GetMaxTextureSize(), out_w, out_h);
}

static int32_t s_game_cpu_fb_w;
static int32_t s_game_cpu_fb_h;
/* Hw_IsEnabled() when the game context was bound; a change requires a rebind. */
static bool s_game_bound_hw;

void MglSdl_ApplyCameraAspect(int32_t player_id)
{
    PlayerCamera* camera;
    if (g_video_ctx != VIDEO_CTX_GAME || !s_game_widescreen || player_id != g_LocalPlayerId)
        return;
    camera = Player_GetCameraContext(player_id);
    /* Host adaptation of GTA1 00465A80 and 0042BAF7-0042BB08.
       00435230's non-4:3 flag scales Y by 5/6; square pixels need it off.
       Height/240 preserves the original 4:3 vertical field of view. */
    camera->is_widescreen_mode = 0;
    camera->focal_zoom_length = (int32_t)((int64_t)camera->camera_target_scale
        * camera->screen_height_px / 240);
}

void MglSdl_ApplyWorldAspect(int32_t player_id)
{
    PlayerCamera* camera;
    MapRect* bounds;
    int32_t extent;
    if (g_video_ctx != VIDEO_CTX_GAME || !s_game_widescreen || player_id != g_LocalPlayerId)
        return;
    MglSdl_ApplyCameraAspect(player_id);
    camera = Player_GetCameraContext(player_id);
    bounds = Player_GetViewBoundsPtr(player_id);
    /* Host adaptation of GTA1 0042BB40: retain its Y bounds and activity
       margin, but include the additional horizontal world in entity queries.
       This is shared with spawn/activity checks, not just sprite clipping.
       Host-only feature; no London counterpart is claimed or verified. */
    extent = (int32_t)((int64_t)bounds->view_scale * 4 / 3);
    bounds->min_x = camera->camera_offset_x - extent;
    bounds->max_x = camera->camera_offset_x + extent;
    if (bounds->min_x < 0)
        bounds->min_x = 0;
    if (bounds->max_x < 0)
        bounds->max_x = 0;
}

static void BindCpuGameCanvas(int32_t fb_w, int32_t fb_h)
{
    if (!g_bound_framebuffer || fb_w <= 0 || fb_h <= 0)
        return;

    g_MglStrideBytes = fb_w * (g_BytesPerPixel ? g_BytesPerPixel : 4);
    g_ScreenWidthPitch = fb_w;
    Gfx_UpdateScanlineTable(g_bound_framebuffer, g_MglStrideBytes, (uint32_t)fb_h);
    Mgl_Engine_SetRenderTargetCanvas(fb_w, fb_h, g_bound_framebuffer);
}

static void ApplyEngineBind(int32_t width, int32_t height, int32_t bpp, uint8_t* pixels,
    int32_t canvas_width, int32_t canvas_height)
{
    g_GameScreenWidth = (uint32_t)width;
    g_GameScreenHeight = (uint32_t)height;
    g_bound_framebuffer = pixels;
    g_VisibleScreenBuffer = pixels;

    if (bpp == 16)
    {
        g_CurrentBitDepth = 273;
        g_BytesPerPixel = 2;
        g_RenderColorDepth = 16;
        g_SrcShift_Red = 3;
        g_DstShift_Red = 11;
        g_SrcShift_Green = 2;
        g_DstShift_Green = 5;
        g_SrcShift_Blue = 3;
        g_DstShift_Blue = 0;
    }
    else
    {
        /* Original 32-bit path does not assign g_CurrentBitDepth. */
        g_BytesPerPixel = 4;
        g_RenderColorDepth = 32;
        g_SrcShift_Red = 0;
        g_DstShift_Red = 16;
        g_SrcShift_Green = 0;
        g_DstShift_Green = 8;
        g_SrcShift_Blue = 0;
        g_DstShift_Blue = 0;
    }

    /* Camera/world size may exceed the CPU allocation in hardware mode. */
    g_MglStrideBytes = canvas_width * (bpp / 8);
    g_ScreenWidthPitch = canvas_width;

    Player_SetupPlayerCamera(g_LocalPlayerId, width, height);
    MglSdl_ApplyCameraAspect(g_LocalPlayerId);
    Gfx_SetViewportClipRect(0, 0, width - 1, height - 1);
    Gfx_UpdateScanlineTable(pixels, g_MglStrideBytes, (uint32_t)canvas_height);
    Mgl_Engine_SetRenderTargetCanvas(canvas_width, canvas_height, pixels);
    PublishVideoState(canvas_width, canvas_height, bpp);
}

static bool EnsureMenuFramebuffer(void)
{
    if (g_menu_framebuffer)
        return true;

    g_menu_framebuffer = (uint8_t*)calloc((size_t)MENU_WIDTH * MENU_HEIGHT * 2, 1);
    if (!g_menu_framebuffer)
    {
        fprintf(stderr, "[MGL SDL] Failed to allocate menu framebuffer\n");
        return false;
    }
    return true;
}

static bool EnsureGameFramebuffer(int32_t width, int32_t height)
{
    size_t bytes = (size_t)width * (size_t)height * 4u;
    uint8_t* resized;

    if (g_game_framebuffer && g_game_framebuffer_bytes == bytes)
        return true;

    resized = (uint8_t*)realloc(g_game_framebuffer, bytes);
    if (!resized)
    {
        fprintf(stderr, "[MGL SDL] Failed to allocate %dx%d 32-bit framebuffer\n", width, height);
        return false;
    }

    g_game_framebuffer = resized;
    g_game_framebuffer_bytes = bytes;
    memset(g_game_framebuffer, 0, bytes);
    return true;
}

static void BindMenuContext(void)
{
    if (!EnsureMenuFramebuffer())
        return;

    g_video_ctx = VIDEO_CTX_MENU;
    ApplyEngineBind(MENU_WIDTH, MENU_HEIGHT, 16, g_menu_framebuffer, MENU_WIDTH, MENU_HEIGHT);
    Hw_OnVideoContextChanged(MENU_WIDTH, MENU_HEIGHT, MENU_WIDTH, MENU_HEIGHT, false);
}

static void BindGameContext(bool widescreen)
{
    int32_t width;
    int32_t height;
    int32_t hud_w;
    int32_t hud_h;
    bool hardware = Hw_IsEnabled();

    ComputeGameRenderSize(widescreen, &width, &height);
    if (hardware)
        ComputeHudRenderSize(widescreen, &hud_w, &hud_h);
    else
    {
        hud_w = width;
        hud_h = height;
    }
    if (!EnsureGameFramebuffer(hud_w, hud_h))
        return;

    g_video_ctx = VIDEO_CTX_GAME;
    s_game_widescreen = widescreen;
    s_game_bound_hw = hardware;
    ApplyEngineBind(width, height, 32, g_game_framebuffer, hud_w, hud_h);
    s_game_cpu_fb_w = hud_w;
    s_game_cpu_fb_h = hud_h;
    Hw_OnVideoContextChanged(width, height, hud_w, hud_h, true);
}

static void ReloadFontsForWidth(int32_t width)
{
    /* Original Video_SetDisplayMode always calls this; the loader itself skips
       when g_CurrentFontResolutionMode already matches. */
    uint8_t mode = (width <= 400) ? 1u : 2u;
    Font_ReLoadResolutionSet(mode);
}

void MglSdl_Init(void)
{
    BindMenuContext();
}

void MglSdl_Shutdown(void)
{
    free(g_menu_framebuffer);
    free(g_game_framebuffer);
    g_menu_framebuffer = NULL;
    g_game_framebuffer = NULL;
    g_game_framebuffer_bytes = 0;
    g_bound_framebuffer = NULL;
    g_video_ctx = VIDEO_CTX_UNBOUND;
    Hw_OnVideoContextChanged(0, 0, 0, 0, false);
}

void MglSdl_NotifyWindowPixelSize(int32_t width, int32_t height)
{
    if (width < MENU_WIDTH)
        width = MENU_WIDTH;
    if (height < MENU_HEIGHT)
        height = MENU_HEIGHT;
    g_window_pixel_w = width;
    g_window_pixel_h = height;
}

void Engine_SwitchContext(uint32_t transitionMode)
{
    if (transitionMode == MGL_SDL_CONTEXT_MOVIE)
    {
        g_video_ctx = VIDEO_CTX_MOVIE;
        return;
    }

    if (transitionMode == MGL_SDL_CONTEXT_MENU)
        BindMenuContext();
    else
        BindGameContext(Settings_GetWidescreen());
}

void Video_SetDisplayMode(uint8_t* pDisplayMode)
{
    (void)pDisplayMode;
    Engine_SwitchContext(0);
    ReloadFontsForWidth((int32_t)g_GameScreenWidth);
}

uint8_t Video_GetCurrentDisplayModeIdx(void)
{
    return 0;
}

void Gfx_ResolveDisplayModeIndex(uint8_t* pSavedModeIdx)
{
    (void)pSavedModeIdx;
}

void Gfx_FramePresent(void)
{
    /* Present the frame that was just drawn, then rebind for the next one. */
    if (pFnPresent != NULL)
        pFnPresent();

    if (g_video_ctx == VIDEO_CTX_GAME)
    {
        int32_t width;
        int32_t height;
        ComputeGameRenderSize(s_game_widescreen, &width, &height);
        /* Hardware toggled or its targets failed: CPU canvas sizes differ. */
        if (width != (int32_t)g_GameScreenWidth || height != (int32_t)g_GameScreenHeight
            || s_game_bound_hw != Hw_IsEnabled())
        {
            BindGameContext(s_game_widescreen);
            ReloadFontsForWidth(width);
        }
    }

    if (g_bound_framebuffer)
    {
        if (g_video_ctx == VIDEO_CTX_GAME)
            BindCpuGameCanvas(s_game_cpu_fb_w, s_game_cpu_fb_h);
        else
        {
            Gfx_UpdateScanlineTable(g_bound_framebuffer, g_MglStrideBytes, g_GameScreenHeight);
            Mgl_Engine_SetRenderTargetCanvas((int32_t)g_GameScreenWidth, (int32_t)g_GameScreenHeight, g_bound_framebuffer);
        }
        g_VisibleScreenBuffer = g_bound_framebuffer;
    }
}

const GameVideoState* Game_GetVideoState(void)
{
    return &g_video_state;
}

void Game_AcknowledgeModeChange(void)
{
    g_video_state.mode_changed = false;
}

uint8_t* Game_GetFramebuffer(void)
{
    return g_bound_framebuffer;
}
