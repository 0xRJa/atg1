#include "game_mode.h"

#include "settings.h"
#include "menu.h"
#include "globals.h"
#include "map.h"
#include "player.h"
#include "ped.h"
#include "script.h"
#include "crime.h"
#include "traffic.h"
#include "road.h"
#include "vehicle.h"
#include "pickup.h"
#include "prop.h"

#include <string.h>
#include "triggers.h"

/* No src/game header declares these. */
extern PlayerStruct g_SessionPlayers[4];
/* road.c:783 (0043DFE0). Not in road.h: adding the prototype there shifts MSVC 4.2
   code generation in the matching units that include it. */
int16_t Pursuit_CheckLineOfSightToTarget(RoadSegment* a1, int32_t checkDistanceTiles);
extern MapObjectEntry g_MapObjectTable[256];

#define GAME_MODE_COUNT_OF(array) ((int32_t)(sizeof(array) / sizeof((array)[0])))

#define GAME_MODE_CHARGE_CAP 32
#define GAME_MODE_LOG_MAX 64
#define GAME_MODE_REGISTRY GAME_MODE_COUNT_OF(g_ScriptObjectsRegistry)
#define GAME_MODE_PICKUP_QUEUE 32
#define GAME_MODE_PICKUP_RESPAWN_TICKS SETTINGS_LOGIC_TICKS(5 * 60)
/* MapObject_Create fails when the object table or entity pool is full.
   Try again every five seconds for a minute, then give up on that crate. */
#define GAME_MODE_PICKUP_RETRY_TICKS SETTINGS_LOGIC_TICKS(5)
#define GAME_MODE_PICKUP_RETRY_MAX 12
/* MapObject_SetDestroyedState marks a crate whose broken model is showing. */
#define GAME_MODE_MAP_OBJECT_BROKEN 2

typedef struct GameModeCounterLog
{
    int32_t registryIndex;
    int32_t delta;
    int32_t param4;
    int32_t valueBefore;
} GameModeCounterLog;

static bool s_missionOpen;
static int32_t s_phoneReg = -1;
static int32_t s_phoneObject = -1;
static int32_t s_latchLogged;
static bool s_hasSnap;
static GameModeCounterLog s_log[GAME_MODE_LOG_MAX];
static int32_t s_logCount;
static int32_t s_snapType[GAME_MODE_COUNT_OF(g_ScriptObjectsRegistry)];
static int32_t s_snapOpcode[GAME_MODE_COUNT_OF(g_ScriptObjectsRegistry)];
static int32_t s_unseenTicks;

typedef struct GameModePickupRespawn
{
    bool active;
    int32_t ticksLeft;
    int32_t attempts;
    int32_t objectType;
    int32_t payload;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
} GameModePickupRespawn;

static GameModePickupRespawn s_pickups[GAME_MODE_PICKUP_QUEUE];

bool GameMode_IsModern(void)
{
    return Settings_GetGameModeIsModern() && !Settings_IsMultiplayerSession();
}

void GameMode_ApplySpawnHearts(int32_t playerId)
{
    int16_t ped;

    if (!GameMode_IsModern())
        return;
    if (playerId < 0 || playerId >= GAME_MODE_COUNT_OF(g_SessionPlayers))
        return;

    Player_SetIsArrestLockedTime((int16_t)playerId, 2);
    ped = g_SessionPlayers[playerId].player_ped_handle;
    if (ped < 0)
        return;
    Pedestrian_SetSurrenderLockState(Pedestrian_GetFromId(ped), 1);
}

int32_t GameMode_AddVestCharges(int32_t count)
{
    if (count < 0)
        count = 0;
    if (count > GAME_MODE_CHARGE_CAP - 3)
        return GAME_MODE_CHARGE_CAP;
    return count + 3;
}

static void PlotPixel(int32_t x, int32_t y, uint32_t xrgb)
{
    uint8_t* pixel;

    if (x < 0 || y < 0)
        return;
    if (x >= g_UI_ScreenWidth || x >= g_ScreenWidthPitch)
        return;
    if (y >= g_UI_ScreenHeight || y >= SCANLINE_TABLE_SIZE)
        return;
    pixel = &g_ScanlineBufferTable[y][x * g_BytesPerPixel];
    if (g_BytesPerPixel == 4)
    {
        *(uint32_t*)pixel = xrgb;
        return;
    }
    if (g_BytesPerPixel == 2)
    {
        uint16_t r = (uint16_t)((xrgb >> 19) & 0x1F);
        uint16_t g = (uint16_t)((xrgb >> 10) & 0x3F);
        uint16_t b = (uint16_t)((xrgb >> 3) & 0x1F);
        *(uint16_t*)pixel = (uint16_t)((r << 11) | (g << 5) | b);
    }
}

static void BlitHeart(int32_t x, int32_t y, int32_t scale)
{
    /* 11x10, drawn at an integer scale so it stays a readable heart. */
    static const uint8_t kHeart[10 * 11] = {
        0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0,
        1, 2, 1, 1, 0, 0, 1, 1, 1, 1, 0,
        1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
        0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0,
        0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0,
        0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    int32_t row;
    int32_t col;

    for (row = 0; row < 10; ++row)
    {
        for (col = 0; col < 11; ++col)
        {
            uint8_t ink = kHeart[row * 11 + col];
            uint32_t color;
            int32_t sy;
            int32_t sx;

            if (!ink)
                continue;
            color = ink == 2 ? 0x00FF6060u : 0x00E01818u;
            for (sy = 0; sy < scale; ++sy)
            {
                for (sx = 0; sx < scale; ++sx)
                    PlotPixel(x + col * scale + sx, y + row * scale + sy, color);
            }
        }
    }
}

void GameMode_DrawHealthHud(int32_t anchorRight, int32_t topY, int32_t lineHeight)
{
    int32_t count;
    int32_t hearts;
    int32_t scale;
    int32_t heartW;
    int32_t gap;
    int32_t i;
    int32_t x;
    int32_t y;

    count = Player_GetIsArrestLockedTime(0);
    if (count < 0)
        count = 0;
    hearts = (count < 2 ? count : 2) + 1;

    scale = 2;
    if (lineHeight >= 24)
        scale = 3;
    else if (lineHeight > 0 && lineHeight < 14)
        scale = 1;

    heartW = 11 * scale;
    gap = 2 * scale;
    y = topY + 12;
    x = anchorRight - heartW;
    for (i = 0; i < hearts; ++i)
    {
        BlitHeart(x, y, scale);
        x -= heartW + gap;
    }
}

static void CloseMissionAttempt(void)
{
    s_missionOpen = false;
    s_phoneReg = -1;
    s_phoneObject = -1;
    s_latchLogged = 0;
    s_logCount = 0;
    s_hasSnap = false;
}

static void SnapshotRegistry(void)
{
    int32_t i;

    for (i = 0; i < GAME_MODE_REGISTRY; ++i)
    {
        s_snapType[i] = g_ScriptObjectsRegistry[i].objectType;
        s_snapOpcode[i] = (int32_t)g_ScriptObjectsRegistry[i].scriptOpcode;
    }
    s_hasSnap = true;
}

static void RestoreRegistry(void)
{
    int32_t i;

    if (!s_hasSnap)
        return;
    for (i = 0; i < GAME_MODE_REGISTRY; ++i)
    {
        g_ScriptObjectsRegistry[i].objectType = s_snapType[i];
        g_ScriptObjectsRegistry[i].scriptOpcode = (ScriptObjectDeclType)s_snapOpcode[i];
    }
}

void GameMode_ClearMissionAttempt(void)
{
    int32_t i;

    CloseMissionAttempt();
    for (i = 0; i < GAME_MODE_PICKUP_QUEUE; ++i)
        s_pickups[i].active = false;
}

void GameMode_NoteCrateBroken(int32_t objectType, int32_t payload, int32_t worldX, int32_t worldY, int32_t worldZ)
{
    int32_t i;
    int32_t slot;

    if (!GameMode_IsModern())
        return;
    /* Crates only. Type 14 is a pager note. Payload 100+ is a kill frenzy. */
    if (objectType < 1 || objectType > 4 || payload >= 100)
        return;

    for (i = 0; i < GAME_MODE_PICKUP_QUEUE; ++i)
    {
        if (s_pickups[i].active
            && s_pickups[i].worldX == worldX
            && s_pickups[i].worldY == worldY
            && s_pickups[i].worldZ == worldZ)
        {
            return;
        }
    }

    slot = -1;
    for (i = 0; i < GAME_MODE_PICKUP_QUEUE; ++i)
    {
        if (!s_pickups[i].active)
        {
            slot = i;
            break;
        }
    }
    if (slot < 0)
        return;

    s_pickups[slot].active = true;
    s_pickups[slot].ticksLeft = GAME_MODE_PICKUP_RESPAWN_TICKS;
    s_pickups[slot].attempts = 0;
    s_pickups[slot].objectType = objectType;
    s_pickups[slot].payload = payload;
    s_pickups[slot].worldX = worldX;
    s_pickups[slot].worldY = worldY;
    s_pickups[slot].worldZ = worldZ;
}

/* MapObject_RemoveAtGrid ignores Z, so a stacked object could go instead. */
static int32_t FindMapObjectAt(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    int32_t i;

    for (i = 0; i < GAME_MODE_COUNT_OF(g_MapObjectTable); ++i)
    {
        if (g_MapObjectTable[i].instanceHandle != -1
            && g_MapObjectTable[i].gridX == worldX
            && g_MapObjectTable[i].gridY == worldY
            && g_MapObjectTable[i].gridZ == worldZ)
        {
            return i;
        }
    }
    return -1;
}

/* Same teardown as MapObject_RemoveAtGrid, for one table slot. */
static void RemoveMapObject(int32_t slot)
{
    MapObjectEntry* entry = &g_MapObjectTable[slot];

    GlobalObject_DestroyInstance((int16_t)entry->instanceHandle);
    entry->pickupPayload = 0;
    entry->gridX = 0;
    entry->gridY = 0;
    entry->gridZ = 0;
    entry->instanceHandle = -1;
    entry->state = 0;
    entry->objectType = 0;
}

void GameMode_TickPickups(void)
{
    int32_t i;

    if (!GameMode_IsModern())
        return;

    for (i = 0; i < GAME_MODE_PICKUP_QUEUE; ++i)
    {
        GameModePickupRespawn* pickup = &s_pickups[i];
        int32_t existing;

        if (!pickup->active)
            continue;
        if (pickup->ticksLeft > 0)
        {
            pickup->ticksLeft--;
            continue;
        }

        existing = FindMapObjectAt(pickup->worldX, pickup->worldY, pickup->worldZ);
        if (existing >= 0 && g_MapObjectTable[existing].state != GAME_MODE_MAP_OBJECT_BROKEN)
        {
            /* Something intact already stands there. */
            pickup->active = false;
            continue;
        }
        /* Drop the broken shell, then put the closed crate back. A failed
           create leaves nothing here, so a retry never removes anything. */
        if (existing >= 0)
            RemoveMapObject(existing);
        if (MapObject_Create(pickup->objectType, pickup->payload,
                pickup->worldX, pickup->worldY, pickup->worldZ))
        {
            pickup->active = false;
        }
        else if (++pickup->attempts >= GAME_MODE_PICKUP_RETRY_MAX)
        {
            pickup->active = false;
        }
        else
        {
            pickup->ticksLeft = GAME_MODE_PICKUP_RETRY_TICKS;
        }
    }
}

void GameMode_NoteMissionStarted(void)
{
    if (!GameMode_IsModern())
        return;
    if (s_missionOpen)
        return;
    CloseMissionAttempt();
    s_missionOpen = true;
    SnapshotRegistry();
}

void GameMode_NotePhoneConsumed(int32_t registryIndex, int32_t objectType)
{
    if (!GameMode_IsModern())
        return;
    CloseMissionAttempt();
    s_missionOpen = true;
    s_phoneReg = registryIndex;
    s_phoneObject = objectType;
    SnapshotRegistry();
}

void GameMode_NoteCounter(int32_t registryIndex, int32_t delta, int32_t param4, int32_t valueBefore)
{
    GameModeCounterLog* entry;

    if (!s_missionOpen || !GameMode_IsModern())
        return;
    if (registryIndex < 0 || registryIndex >= GAME_MODE_REGISTRY)
        return;
    if (s_logCount >= GAME_MODE_LOG_MAX)
        return;

    entry = &s_log[s_logCount++];
    entry->registryIndex = registryIndex;
    entry->delta = delta;
    entry->param4 = param4;
    entry->valueBefore = valueBefore;
    if (!s_latchLogged && delta > 0 && param4 == 0 && valueBefore == 0)
        s_latchLogged = s_logCount;
}

void GameMode_MissionFailed(void)
{
    int32_t latchReg;
    int32_t latchValue;

    if (!s_missionOpen || !GameMode_IsModern())
        return;

    latchReg = -1;
    latchValue = 0;
    if (s_latchLogged > 0 && s_latchLogged <= s_logCount)
    {
        latchReg = s_log[s_latchLogged - 1].registryIndex;
        latchValue = s_log[s_latchLogged - 1].valueBefore + s_log[s_latchLogged - 1].delta;
    }

    /* PARKED_ON and the other spawn commands replace a declaration's model
       id with the live vehicle id. A retry runs that spawn again, so the
       declaration has to be the model id it had when the phone was answered. */
    RestoreRegistry();

    if (s_phoneReg >= 0 && s_phoneReg < GAME_MODE_REGISTRY)
        g_ScriptObjectsRegistry[s_phoneReg].objectType = s_phoneObject;
    if (latchReg >= 0 && latchReg < GAME_MODE_REGISTRY)
        g_ScriptObjectsRegistry[latchReg].objectType = latchValue;

    CloseMissionAttempt();
}

void GameMode_MissionSucceeded(void)
{
    if (!s_missionOpen)
        return;
    CloseMissionAttempt();
}

static int32_t PlayerOccupiedVehicle(void)
{
    if (g_LocalPlayerId < 0)
        return -1;
    if (g_SessionPlayers[g_LocalPlayerId].last_interaction.state != VINTERACTION_STATE_DRIVING)
        return -1;
    return g_SessionPlayers[g_LocalPlayerId].last_interaction.poolIdx;
}

static bool PoliceVehicleOnScreen(void)
{
    int32_t occupied = PlayerOccupiedVehicle();
    int32_t i;

    for (i = 0; i < GAME_MODE_COUNT_OF(g_VehicleEntryPool); ++i)
    {
        VehicleEntityMaster* vehicle = &g_VehicleEntryPool[i];

        if (i == occupied)
            continue;
        if (vehicle->status <= VEHICLE_STATUS_UNASSIGNED)
            continue;
        /* Preserve the class-2 filter; this ID selects the service controller,
           independently of the vehicle's model. */
        if (vehicle->driverAIClass != VEHICLE_CONTROL_SERVICE_ROUTE)
            continue;
        if (Vehicle_IsVisibleToAnyPlayer((int16_t)i))
            return true;
    }
    return false;
}

static bool ChaserHasLineOfSight(int32_t playerId)
{
    PlayerTrafficTracker* tracker;
    int32_t i;

    if (playerId < 0 || playerId >= GAME_MODE_COUNT_OF(g_PursuitTrackers))
        return false;
    tracker = &g_PursuitTrackers[playerId];
    if (tracker->is_pursuit_active <= 0)
        return false;

    for (i = 0; i < tracker->active_segment_count
        && i < GAME_MODE_COUNT_OF(tracker->tracked_road_segments); ++i)
    {
        RoadSegment* segment = Game_GetRoadSegment(tracker->tracked_road_segments[i]);

        if (!segment || !segment->pOccupyingVehicle)
            continue;
        /* Stock pursuit sight is 15 tiles. Nine is about the edge of the
           screen, so a cop down an open street no longer holds the heads. */
        if (segment->distance_cache <= 8
            && Pursuit_CheckLineOfSightToTarget(segment, segment->distance_cache) == 1)
        {
            return true;
        }
        if (Vehicle_IsVisibleToAnyPlayer(segment->pOccupyingVehicle->vehicle_id))
            return true;
    }
    return false;
}

static bool CopOnFootChasing(void)
{
    int32_t i;

    for (i = 0; i < GAME_MODE_COUNT_OF(g_PedEntityPool); ++i)
    {
        PedEntityStruct* ped = &g_PedEntityPool[i];

        if (ped->healthPercent <= 0)
            continue;
        /* Role 0xB is the arrest chase. Sprites 38 and 39 are the cop on
           foot, including the walk up to the car door before that role flips. */
        if (ped->ai_role == PED_AI_ROLE_COP_ARRESTING)
            return true;
        if ((ped->spriteRemap == 38 || ped->spriteRemap == 39)
            && Entity_IsVisibleToAnyPlayer(ped))
        {
            return true;
        }
    }
    return false;
}

/* Ticks to wait before one wanted point comes off.
   Six is about forty seconds a head, nine about sixty, twelve about eighty. */
static int32_t WantedPointInterval(void)
{
    int32_t heads;

    heads = Player_GetWantedLevel(g_LocalPlayerId);
    if (heads >= 3)
        return 6;
    if (heads >= 1)
        return 9;
    return 12;
}

void GameMode_TickWanted(void)
{
    int16_t ped;
    int16_t points;
    int32_t interval;

    if (!GameMode_IsModern())
        return;

    points = Player_GetWantedPoints(g_LocalPlayerId);
    if (points <= 0)
    {
        s_unseenTicks = 0;
        return;
    }
    if (ChaserHasLineOfSight(g_LocalPlayerId) || PoliceVehicleOnScreen() || CopOnFootChasing())
    {
        s_unseenTicks = 0;
        return;
    }

    interval = WantedPointInterval();
    if (++s_unseenTicks < interval)
        return;
    s_unseenTicks = 0;

    ped = Player_GetPedHandle(g_LocalPlayerId);
    if (points <= 1)
        Player_ResetWantedPointsByPedHandle((uint16_t)ped);
    else
        Player_AddWantedPointsByPedHandle((uint16_t)ped, -1);
}
