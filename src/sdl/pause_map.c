#include "pause_map.h"
#include "game.h"
#include "hud.h"
#include "map.h"
#include "player.h"
#include "script.h"
#include "triggers.h"
#include "graphics.h"

#include <stdio.h>

#define MAP_SIZE 256
#define TILE_FIXED 4194304.0
#define MAP_LEFT 138.0f
#define MAP_TOP 66.0f
#define MAP_EXTENT 364.0f
/* Host UI choice: hide the waypoint arrow within half a tile of the target.
   Exact fixed-point equality is practically never reached while driving. */
#define WAYPOINT_ARRIVAL_FIXED 2097152
#define ARRAY_COUNT(a) ((int32_t)(sizeof(a) / sizeof((a)[0])))

static bool s_game_frame;
static bool s_was_open;
static bool s_waypoint;
static double s_target_x, s_target_y;
static SDL_Texture* s_texture;
static SDL_FRect s_game_rect;
static RenderState s_arrow;
static TargetTrackingContext s_arrow_target;
static int32_t s_arrow_animation;
static bool s_arrow_ready;

/* GTA1's terrain category is bits 4..6, also used by navigation and collision.
   Host adaptation: flatten the highest nonempty category in each column.
   Roads on bridges replace water; building volumes become dark footprints.
   These colours and this layer policy are UI choices, not retail behaviour. */
static uint32_t TerrainColour(int32_t x, int32_t y)
{
    static const uint32_t colours[8] = {
        0xff192229u, 0xff34566fu, 0xffd9d6cbu, 0xff92948au,
        0xff64765au, 0xff25282cu, 0xff6e7167u, 0xff6e7167u
    };
    int32_t z;
    uint8_t terrain = 0;
    for (z = 0; z < 6; ++z)
    {
        uint8_t next = (g_WorldGridTileMapArray[z][y][x] >> 4) & 7;
        if (next)
            terrain = next;
    }
    return colours[terrain];
}

void AtgPauseMap_Reset(void)
{
    SDL_DestroyTexture(s_texture);
    s_texture = NULL;
    s_game_frame = false;
    s_was_open = false;
    s_waypoint = false;
    s_arrow_ready = false;
    s_arrow_animation = 0;
    s_game_rect.w = s_game_rect.h = 0;
}

void AtgPauseMap_NoteGameFrame(void)
{
    s_game_frame = true;
}

static bool MapOpen(void)
{
    return s_game_frame && g_ShowMissionTelemetryBox
        && Game_CheckPauseMenuState()
        && !LocalPlayer_IsDialogPromptOpen() && !LocalPlayer_IsMenuOverlayOpen();
}

/* Keep the authored 640x480 map panel and mouse picking on one transform. */
static float MapPanelTransform(float* origin_x, float* origin_y)
{
    float scale = s_game_rect.w / 640.0f;
    float scale_y = s_game_rect.h / 480.0f;
    if (scale > scale_y)
        scale = scale_y;
    *origin_x = s_game_rect.x + (s_game_rect.w - 640.0f * scale) * 0.5f;
    *origin_y = s_game_rect.y + (s_game_rect.h - 480.0f * scale) * 0.5f;
    return scale;
}

void AtgPauseMap_HandleEvent(SDL_Window* window, const SDL_Event* event)
{
    float x, y, scale, origin_x, origin_y;
    int32_t window_w, window_h, pixel_w, pixel_h;
    if (!MapOpen() || event->type != SDL_EVENT_MOUSE_BUTTON_DOWN
        || s_game_rect.w <= 0 || s_game_rect.h <= 0)
        return;
    if (event->button.button == SDL_BUTTON_RIGHT)
    {
        s_waypoint = false;
        return;
    }
    if (event->button.button != SDL_BUTTON_LEFT)
        return;

    /* SDL mouse positions are window units; presentation uses drawable pixels. */
    SDL_GetWindowSize(window, &window_w, &window_h);
    SDL_GetWindowSizeInPixels(window, &pixel_w, &pixel_h);
    if (window_w <= 0 || window_h <= 0)
        return;
    scale = MapPanelTransform(&origin_x, &origin_y);
    x = (event->button.x * pixel_w / window_w - origin_x) / scale;
    y = (event->button.y * pixel_h / window_h - origin_y) / scale;
    if (x < MAP_LEFT || y < MAP_TOP
        || x >= MAP_LEFT + MAP_EXTENT || y >= MAP_TOP + MAP_EXTENT)
        return;
    s_target_x = (x - MAP_LEFT) * MAP_SIZE / MAP_EXTENT;
    s_target_y = (y - MAP_TOP) * MAP_SIZE / MAP_EXTENT;
    s_waypoint = true;
    s_arrow_animation = 0;
}

static void SetColour(SDL_Renderer* renderer, uint32_t colour)
{
    SDL_SetRenderDrawColor(renderer, (uint8_t)(colour >> 16),
        (uint8_t)(colour >> 8), (uint8_t)colour, 255);
}

static void Marker(SDL_Renderer* renderer, float x, float y, uint32_t colour, const char* label)
{
    SDL_FRect box = { x - 5, y - 5, 11, 11 };
    SetColour(renderer, 0x080c10);
    SDL_RenderFillRect(renderer, &box);
    SetColour(renderer, colour);
    SDL_RenderRect(renderer, &box);
    SDL_RenderDebugText(renderer, x - 3, y - 4, label);
}

static bool BuildMap(SDL_Renderer* renderer)
{
    static uint32_t pixels[MAP_SIZE][MAP_SIZE];
    int32_t x, y;
    if (!s_texture)
        s_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STATIC, MAP_SIZE, MAP_SIZE);
    if (!s_texture)
        return false;
    for (y = 0; y < MAP_SIZE; ++y)
        for (x = 0; x < MAP_SIZE; ++x)
            pixels[y][x] = TerrainColour(x, y);
    SDL_SetTextureScaleMode(s_texture, SDL_SCALEMODE_NEAREST);
    if (!SDL_UpdateTexture(s_texture, NULL, pixels, MAP_SIZE * sizeof(uint32_t)))
    {
        SDL_DestroyTexture(s_texture);
        s_texture = NULL;
        return false;
    }
    return true;
}

static void DrawMap(SDL_Renderer* renderer, float ox, float oy)
{
    SDL_FRect panel = { ox, oy, 640, 480 };
    SDL_FRect map = { ox + MAP_LEFT, oy + MAP_TOP, MAP_EXTENT, MAP_EXTENT };
    TrackingTargetContext* player = Player_ResolveLastValidTrackingContext(g_LocalPlayerId);
    char text[96];
    int32_t i, count = g_LiveEntityScriptStatesCount;
    SetColour(renderer, 0x10171d);
    SDL_RenderFillRect(renderer, &panel);
    SetColour(renderer, 0xeeeeee);
    snprintf(text, sizeof(text), "TARGET %d", Mission_GetObjectiveTargetSingle());
    SDL_RenderDebugText(renderer, ox + 16, oy + 12, text);
    snprintf(text, sizeof(text), "MISSIONS %d/%d", Mission_GetPrimaryTargetCurrent(), Mission_GetPrimaryTargetTotal());
    SDL_RenderDebugText(renderer, ox + 232, oy + 12, text);
    snprintf(text, sizeof(text), "SECRETS %d/%d", Mission_GetSecondaryTargetCurrent(), Mission_GetSecondaryTargetTotal());
    SDL_RenderDebugText(renderer, ox + 456, oy + 12, text);
    SDL_RenderDebugText(renderer, ox + 276, oy + 38, "PAUSED / MAP");
    if (s_texture)
        SDL_RenderTexture(renderer, s_texture, NULL, &map);
    else
        SDL_RenderDebugText(renderer, ox + 220, oy + 230, "MAP TEXTURE UNAVAILABLE");
    SetColour(renderer, 0x929b9f);
    SDL_RenderRect(renderer, &map);

    if (count < 0) count = 0;
    if (count > ARRAY_COUNT(g_LiveScriptTriggers)) count = ARRAY_COUNT(g_LiveScriptTriggers);
    for (i = 0; i < count; ++i)
    {
        const ScriptEntity* shop = &g_LiveScriptTriggers[i];
        if (shop->triggerState == TRIGGER_STATE_DISABLED)
            continue;
        if (shop->objectClassType == 3 || shop->objectClassType == 8)
            Marker(renderer, map.x + (shop->sectorGridX + 0.5f) * MAP_EXTENT / MAP_SIZE,
                map.y + (shop->sectorGridY + 0.5f) * MAP_EXTENT / MAP_SIZE,
                shop->objectClassType == 3 ? 0x76e0b0 : 0xffb767,
                shop->objectClassType == 3 ? "S" : "B");
    }
    count = g_CraneCount;
    if (count < 0) count = 0;
    if (count > ARRAY_COUNT(g_CranePool)) count = ARRAY_COUNT(g_CranePool);
    for (i = 0; i < count; ++i)
    {
        /* Crane_Declare (0048B4D0) stores whole world units, despite the
           targetGrid names. Divide by 64 to place the stationary crane base. */
        const LevelCrane* crane = &g_CranePool[i];
        if (crane->targetGridX < 0 || crane->targetGridX >= MAP_SIZE * 64
            || crane->targetGridY < 0 || crane->targetGridY >= MAP_SIZE * 64)
            continue;
        Marker(renderer, map.x + crane->targetGridX * (MAP_EXTENT / (MAP_SIZE * 64)),
            map.y + crane->targetGridY * (MAP_EXTENT / (MAP_SIZE * 64)), 0xc6a4ef, "C");
    }
    if (s_waypoint)
        Marker(renderer, map.x + (float)s_target_x * MAP_EXTENT / MAP_SIZE,
            map.y + (float)s_target_y * MAP_EXTENT / MAP_SIZE, 0x87b5ff, "+");
    if (player)
        Marker(renderer, map.x + (float)(player->world_pos_x / TILE_FIXED) * MAP_EXTENT / MAP_SIZE,
            map.y + (float)(player->world_pos_y / TILE_FIXED) * MAP_EXTENT / MAP_SIZE, 0xffffff, "P");
    SetColour(renderer, 0xdddddd);
    SDL_RenderDebugText(renderer, ox + 16, oy + 442, "P PLAYER  S RESPRAY  B BOMB  C CRANE  + WAYPOINT");
    SDL_RenderDebugText(renderer, ox + 16, oy + 462, "LEFT CLICK: SET WAYPOINT    RIGHT CLICK: CLEAR    F5: RESUME");
    SDL_RenderDebugText(renderer, ox + 520, oy + 68, "NORTH ^");
}

/* Host-owned third arrow: retail sprite/setup (0046BD30), vector/animation
   (00470B60) and sprite renderer. Own state and target; no script arrow slots.
   This UI addition has no London executable counterpart. Called within the
   port's HUD pass so software and hardware use the same projection/palette. */
void AtgPauseMap_DrawWaypoint(void)
{
    TrackingTargetContext* player;
    uint16_t sprite_id;
    if (!s_waypoint || !s_game_frame || g_HideHUDToggle || !g_RenderSpritesEnabled
        || Game_CheckPauseMenuState() || LocalPlayer_IsDialogPromptOpen()
        || LocalPlayer_IsMenuOverlayOpen())
        return;
    player = Player_ResolveTrackingContext(g_LocalPlayerId);
    if (!player)
        return;
    s_arrow_target.targetType = TARGET_TYPE_LOCATION;
    s_arrow_target.forcedWorldX = (int32_t)(s_target_x * TILE_FIXED);
    s_arrow_target.forcedWorldY = (int32_t)(s_target_y * TILE_FIXED);
    s_arrow_target.forcedWorldZ = player->world_pos_z_delta;
    s_arrow_target.arrowIconStyle = 1;
    {
        int64_t dx = (int64_t)s_arrow_target.forcedWorldX - player->world_pos_x;
        int64_t dy = (int64_t)s_arrow_target.forcedWorldY - player->world_pos_y;
        if (dx >= -WAYPOINT_ARRIVAL_FIXED && dx <= WAYPOINT_ARRIVAL_FIXED
            && dy >= -WAYPOINT_ARRIVAL_FIXED && dy <= WAYPOINT_ARRIVAL_FIXED)
            return;
    }
    sprite_id = (uint16_t)(g_HudSpriteIndexOffset + g_SpriteBaseIndex_Start);
    if (!s_arrow_ready || s_arrow.spriteId != sprite_id)
    {
        RenderState_Initialize(&s_arrow, 0, 0, 0, 0, sprite_id);
        PhysicsState_SetSpriteVramClut(&s_arrow, (int16_t)(g_HardwareTotalClutPages + 1));
        PhysicsState_SetPaletteId(&s_arrow, Player_GetHudColorStyle(3));
        RenderState_SetIsTranslucentTrue(&s_arrow);
        s_arrow_ready = true;
    }
    HUD_UpdateObjectiveArrowVector(&s_arrow, &s_arrow_target, &s_arrow_animation);
    Sprite_RenderForceUpdate(&s_arrow);
}

void AtgPauseMap_Draw(SDL_Renderer* renderer, const SDL_FRect* game_rect)
{
    bool open = MapOpen();
    float old_x, old_y, scale, origin_x, origin_y;
    s_game_rect = *game_rect;
    if (open)
    {
        if (!s_was_open)
            BuildMap(renderer);
        SDL_GetRenderScale(renderer, &old_x, &old_y);
        scale = MapPanelTransform(&origin_x, &origin_y);
        if (scale > 0)
        {
            SDL_SetRenderScale(renderer, scale, scale);
            DrawMap(renderer, origin_x / scale, origin_y / scale);
            SDL_SetRenderScale(renderer, old_x, old_y);
        }
    }
    s_was_open = open;
}
