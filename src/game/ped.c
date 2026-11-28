#include "ped.h"
/* TU-state: keeps door access exact and preserves trajectory/proximity matches. */
#include "angels.h"
#include "system.h"
#include "collision.h"
#include "graphics.h"
#include "vehicle.h"
#include "gmath.h"
#include "asmutil.h"
#include "projectile.h"
#include "map.h"
#include "tileattr.h"
#include "radio.h"
#include "player.h"
#include "vehiclehit.h"
#include "road.h"
#include "junction.h"
#include "transform.h"
#include "netplayer.h"
#include "triggers.h"
#include "sound.h"
#include "prop.h"
#include <stdlib.h>
#include <math.h>
#include "pickup.h"
#include "script.h"
#include "pursuit.h"
#include "hud.h"
#include "pathing.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign_game.h"
#endif

int16_t g_PedAnimRemapTable[272] =
{
  -1,
  0,
  1,
  2,
  3,
  4,
  5,
  6,
  7,
  8,
  9,
  10,
  11,
  12,
  13,
  14,
  15,
  16,
  17,
  18,
  19,
  20,
  21,
  22,
  23,
  24,
  26,
  25,
  27,
  28,
  29,
  30,
  31,
  32,
  33,
  80,
  86,
  84,
  39,
  38,
  39,
  40,
  41,
  42,
  44,
  43,
  45,
  46,
  47,
  48,
  49,
  50,
  51,
  52,
  53,
  54,
  55,
  56,
  57,
  58,
  59,
  60,
  61,
  63,
  63,
  64,
  65,
  66,
  67,
  68,
  69,
  70,
  71,
  72,
  73,
  74,
  75,
  76,
  77,
  78,
  79,
  80,
  81,
  82,
  83,
  84,
  85,
  86,
  87,
  88,
  38,
  39,
  40,
  41,
  38,
  39,
  40,
  41,
  89,
  89,
  25,
  26,
  27,
  28,
  45,
  89,
  90,
  25,
  26,
  27,
  28,
  25,
  26,
  27,
  28,
  91,
  92,
  93,
  94,
  95,
  96,
  58,
  59,
  60,
  61,
  62,
  63,
  84,
  97,
  26,
  27,
  29,
  30,
  31,
  32,
  33,
  98,
  38,
  38,
  38,
  39,
  14,
  14,
  14,
  41,
  41,
  41,
  80,
  80,
  80,
  46,
  45,
  45,
  99,
  100,
  101,
  102,
  103,
  104,
  105,
  106,
  107,
  108,
  109,
  110,
  111,
  112,
  113,
  114,
  50,
  51,
  52,
  53,
  54,
  55,
  38,
  38,
  38,
  39,
  118,
  119,
  120,
  121,
  122,
  123,
  123,
  125,
  126,
  127,
  128,
  129,
  130,
  131,
  132,
  133,
  136,
  137,
  138,
  139,
  140,
  141,
  142,
  143,
  144,
  145,
  146,
  147,
  148,
  149,
  150,
  151,
  154,
  155,
  156,
  157,
  158,
  159,
  160,
  161,
  162,
  163,
  164,
  165,
  166,
  167,
  168,
  169,
  134,
  135,
  152,
  153,
  170,
  171,
  172,
  173,
  174,
  175,
  176,
  177,
  178,
  179,
  180,
  177,
  178,
  179,
  180,
  181,
  182,
  183,
  184,
  185,
  186,
  187,
  188,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0
};

uint8_t g_PedMasterPalettePool[256] = {
    /* 0x00 - 0x0F */ 0x00, 0x00, 0x00, 0x02, 0x01, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00,
    /* 0x10 - 0x1F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x20 - 0x2F */ 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x06, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x30 - 0x3F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x40 - 0x4F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x50 - 0x5F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x60 - 0x6F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x70 - 0x7F */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0x80 - 0x8F */ 0x00, 0x00, 0x00, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x00, 0x12, 0x13,
    /* 0x90 - 0x9F */ 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23,
    /* 0xA0 - 0xAF */ 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33,
    /* 0xB0 - 0xBF */ 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x00, 0x00, 0x00, 0x00,
    /* 0xC0 - 0xCF */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0xD0 - 0xDF */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0xE0 - 0xEF */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* 0xF0 - 0xFF */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

uint8_t g_PedPaletteLookup[22] =
{
  39u,
  40u,
  41u,
  132u,
  133u,
  134u,
  136u,
  137u,
  138u,
  139u,
  140u,
  177u,
  178u,
  179u,
  180u,
  181u,
  182u,
  183u,
  184u,
  185u,
  186u,
  187u
};

char g_PlayerActiveFlag;
int g_ActiveSocialGroupCount;

int16_t g_VehicleEntryExitOffset;
int8_t g_GlobalStuckAIEvadeTicks;

SocialGroup5 g_SocialGroupRegistry[1];  /* retail 0x600BF0, stride 0x1B (see ped.h) */
int16_t g_AmbientSpawnOffset;           /* 0x600C0C, cycles 16..48 */

int g_ActivePlayerPedHandle;
int8_t g_CombatAngleAlternator;
int g_AmbientSpawnTargetPlayerId;

CollisionFootprint3D g_ProcessOccupantCollision3DScratchpad; // idb

PedEntityStruct g_PedEntityPool[620];

int16_t g_ActivePedestrianCount;
char g_SpawnSuccessFlag;
int16_t g_ActiveGlobalEntityCount;

char g_AmbientSpawnDirectionState;
int16_t g_FrameTickMod4;

int8_t g_GlobalAIEscapeFlip;
char g_PedestrianSpreadCounter;

char g_PedestrianPathAlternator;
int16_t g_PedChainLinkerLastPedId;
int8_t g_TacticalStrafeStepCounter;

int8_t g_GlobalIdleFidgetLock;
int8_t g_AiBehaviorStaggerTicker;
char g_FlamethrowerTickCounter;
char g_SpawnAngleFrameDivider;

int8_t g_TrafficScanDirectionIterator;
int8_t g_TrafficUpdateFramePool;
uint8_t g_PedPaletteSelectionSeed;
int16_t g_GameDifficultyFlag;

/* ---- merged from pedai.c ---- */
InteractionContext g_AiWaypointNavigationContext;

int16_t g_CurrentBoardingPassengerPedId;
TrackingTargetContext g_PlayerInsideVehicleContextProxy;

//----- (004424A0) --------------------------------------------------------
bool Pedestrian_IsSpaceObstructed(PedEntityStruct* a1)
{
    CollisionFootprint3D* v1; // eax
    SpatialGridLinkNode* ProximityArea; // esi

    v1 = Collision_BuildBoundingMatrix(
        a1->physics.worldX,
        a1->physics.worldY,
        a1->physics.worldZ,
        1,
        1,
        0,
        10,
        &g_ProcessOccupantCollision3DScratchpad);
    ProximityArea = SpatialGrid_QueryProximityArea(v1, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, a1->entity_id);
    SetSpatialQueryMutexLockZero();
    return ProximityArea != 0;
}

//----- (004424F0) --------------------------------------------------------
void Pedestrian_SetPaletteZeroFaction1(PedEntityStruct* a1)
{
    a1->paletteId = 0;
    PhysicsState_SetPaletteId(&a1->physics, 0);
    a1->likelyFactionId = 1;
}

//----- (00442520) --------------------------------------------------------
void Pedestrian_SetWeaponType(int16_t pedId, int32_t weaponType)
{
    PedEntityStruct* ped;

    ped = &g_PedEntityPool[pedId];
    switch (weaponType)
    {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        ped->equipped_weapon_type = weaponType;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 344, ped->equipped_weapon_type);
        break;
    }
}

//----- (00442570) --------------------------------------------------------
bool SpecialSquad_GetLeaderPosition(int32_t* outWorldX, int32_t* outWorldY)
{
    PedEntityStruct* v2; // edx

    if (g_PlayerActiveFlag != 1 || g_ActiveSocialGroupCount != 1)
        return 0;
    v2 = &g_PedEntityPool[g_SocialGroupRegistry[0].leaderPedHandle];
    *outWorldX = v2->physics.worldX;
    *outWorldY = v2->physics.worldY;
    return v2->healthPercent != 0;
}

//----- (004425D0) --------------------------------------------------------
void Pedestrian_SetRunSpeed(PedEntityStruct* pPed, char flag)
{
    if (flag == 1)
        pPed->nativeRunSpeed = 6;
    else
        pPed->nativeRunSpeed = 4;
}

//----- (004425F0) --------------------------------------------------------
void Pedestrian_SetSurrenderLockState(PedEntityStruct* param_1, bool forceSurrender)
{
    if (forceSurrender == 1)
    {
        param_1->is_surrender_locked = 1;
        return;
    }
    param_1->is_surrender_locked = 0;
}

//----- (00442610) --------------------------------------------------------
void Ped_LockRouteToVehicleDoor(PedEntityStruct* pedEntity)
{
    VehicleEntityMaster* vehicle;
    int32_t offsetX;
    int32_t offsetY;
    int32_t worldX;
    int32_t worldY;

    vehicle = Vehicle_GetFromId(pedEntity->targetVehicleHandle);
    offsetX = vehicle->door_rpy * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] - vehicle->door_rpx * g_SineTable[vehicle->physics_state.angle & 0x3FF];
    offsetY = vehicle->door_rpy * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] - vehicle->door_rpx * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256];
    worldX = offsetX + vehicle->physics_state.worldX;
    worldY = offsetY + vehicle->physics_state.worldY;
    pedEntity->sourceX = worldX;
    pedEntity->sourceY = worldY;
    pedEntity->targetTileX = worldX;
    pedEntity->targetTileY = worldY;
    pedEntity->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    pedEntity->waypointGoalType = GOAL_BOARD_VEHICLE;
}

//----- (004426C0) --------------------------------------------------------
void Ped_LockRouteToPassengerDoor(PedEntityStruct* pPed)
{
    VehicleEntityMaster* vehicle;
    int32_t forwardX;
    int32_t forwardY;
    int32_t lateralX;
    int32_t lateralY;
    int32_t offsetX;
    int32_t offsetY;
    int32_t worldX;
    int32_t worldY;
    int32_t vehicleX;
    int32_t vehicleY;
    int16_t angle;
    int16_t door_rpx;
    int16_t door_rpy;

    vehicle = Vehicle_GetFromId(pPed->targetVehicleHandle);
    angle = vehicle->physics_state.angle;
    door_rpx = vehicle->door_rpx;
    door_rpy = vehicle->door_rpy;
    vehicleX = vehicle->physics_state.worldX;
    vehicleY = vehicle->physics_state.worldY;
    forwardX = door_rpy * g_SineTable[(angle + 256) & 0x3FF];
    forwardY = door_rpy * g_SineTable[((angle + 256) & 0x3FF) + 256];
    lateralX = door_rpx * g_SineTable[angle & 0x3FF];
    lateralY = door_rpx * g_SineTable[(angle & 0x3FF) + 256];
    offsetX = forwardX + lateralX;
    offsetY = forwardY + lateralY;
    worldX = offsetX + vehicleX;
    worldY = offsetY + vehicleY;
    pPed->sourceX = worldX;
    pPed->sourceY = worldY;
    pPed->targetTileX = worldX;
    pPed->targetTileY = worldY;
    pPed->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    pPed->waypointGoalType = GOAL_BOARD_VEHICLE;
}

//----- (00442770) --------------------------------------------------------
void Ped_SetPersistenceTier(int16_t pedHandle, int16_t persistenceTier)
{
    g_PedEntityPool[pedHandle].persistenceTier = persistenceTier;
}

//----- (00442790) --------------------------------------------------------
/* TU-state: exact only with the local layout of the two Ped_LockRoute* functions above and the
   plain Level_IsGridPointWithinPlayerStreamingRadius loop (MSVC 4.2 hidden state). */
void Driver_UpdateSpriteAnimation(PedEntityStruct* entity)
{
    int16_t anim;
    int16_t activeState;

    activeState = entity->activeState;
    anim = g_PedAnimRemapTable[activeState];
    if (entity->isActivelyFiring == 1 && activeState > PED_STATE_INACTIVE && activeState < PED_STATE_EXITING_VEHICLE && entity->spriteRemap == 37)
    {
        switch (entity->equipped_weapon_type)
        {
        case 0:
            if (activeState > PED_STATE_WALK_7 && entity->movementSpeed > 0)
                anim += 173;
            break;
        case 1:
            anim += 99;
            break;
        case 2:
            anim += 136;
            break;
        case 3:
            anim += 154;
            break;
        case 4:
            anim += 118;
            break;
        default:
            break;
        }
    }
    if (entity->isActivelyFiring == 1 && entity->spriteRemap != 37 && activeState > PED_STATE_INACTIVE && activeState < PED_STATE_EXITING_VEHICLE)
        anim = 90;
    if (anim == 89 || anim == 90)
    {
        switch (entity->equipped_weapon_type)
        {
        case 2:
            if (entity->likelyFactionId == 1)
                anim += 15;
            else
                anim += 63;
            break;
        case 3:
            anim += 81;
            break;
        case 4:
            anim += 45;
            break;
        default:
            break;
        }
    }
    if (activeState >= PED_STATE_UNKNOWN_E9 && activeState <= PED_STATE_UNKNOWN_ED && entity->likelyFactionId == 1)
        anim -= 73;
    if (anim != -1)
        Traffic_SetSpriteIdAndInfo(&entity->physics, anim + g_SpriteBaseIndex_Objects + 189 * entity->likelyFactionId);
}

//----- (004428B0) --------------------------------------------------------
void Actor_ApplyCopProfile(int16_t* pSpriteGroupOffset, uint8_t* pPaletteId)
{
    *pSpriteGroupOffset = 1;
    *pPaletteId = g_PedMasterPalettePool[148];
}

//----- (004428D0) --------------------------------------------------------
void MasterEntity_Initialize(int16_t masterEntityObjectId)
{
    PedEntityStruct* v1; // eax

    g_PedEntityPool[masterEntityObjectId].entity_id = masterEntityObjectId;
    v1 = &g_PedEntityPool[masterEntityObjectId];
    v1->angularSteeringVelocity = 0;
    v1->movement_input_intent = 0;
    v1->movementSpeed = 0;
    v1->nativeRunSpeed = 4;
    v1->tickCounter = 0;
    v1->field6_0xb = 0;
    v1->offscreenFrameCounter = 0;
    v1->persistenceTier = 0;
    v1->turnAngleDelta = 0;
    v1->ownedVehicleId = -1;
    v1->likelyFactionId = 0;
    v1->activeState = PED_STATE_INACTIVE;
    v1->dwell_frame_timer = 0;
    v1->isPlayerControlled = 0;
    v1->structuralHealth = 0;
    v1->spawn_cache_x = 0;
    v1->spawn_cache_y = 0;
    v1->spawn_cache_z = 0;
    v1->sourceX = 0;
    v1->sourceY = 0;
    v1->field21_0x32 = -1;
    v1->targetTileX = 0;
    v1->targetTileY = 0;
    v1->passengerSlotEntityId = -1;
    v1->waypointGoalType = GOAL_NONE;
    v1->targetFacingAngleAtRest = 0;
    v1->isActivelyFiring = 0;
    v1->burst_fire_counter = 0;
    v1->hasArrivedAtWaypoint = 0;
    v1->healthPercent = 0;
    v1->is_surrender_locked = 0;
    v1->targetVehicleHandle = -1;
    v1->attachedObjectHandle = -1;
    v1->attachmentType = 0;
    v1->parentVehicleId = 0;
    v1->renderOffsetX = 0;
    v1->renderOffsetY = 0;
    v1->globalObjectsPoolIndex = -1;
    v1->killerPedHandle = -1;
    v1->drivingVehicleId = -1;
    v1->equipped_weapon_type = 0;
    v1->attack_cooldown = 0;
    v1->field44_0x5f = 0;
    v1->burstCooldownTimer = 0;
    v1->spriteRemap = 25;
    v1->ai_role = PED_AI_ROLE_WANDERER;
    v1->previousAiRole = 2;
    v1->driverActionMode = ACTION_MODE_NORMAL;
    v1->combatState = COMBAT_STATE_NONE;
    v1->previousCombatState = 2;
    v1->behaviorTimer = 0;
    v1->ownerEntityHandle = -1;
    v1->navigationTickCounter = 0;
    v1->companion_link_id = -1;
    v1->groupSlotIndex = -1;
    v1->isImmuneToCulling = 0;
    v1->trainIdx = -1;
    v1->hazardContactTimer = 0;
    v1->collisionObstructionTimer = 0;
    v1->previousAngle = 0;
    v1->stuckFrameCounter = 0;
    v1->stuckEvadeAttempts = 0;
    v1->stuckTrackingState = 0;
    v1->stuckFrameCounter = 0;
    v1->stuckEvadeAttempts = 0;
    v1->occupant_anim_state = 0;
    v1->arrestDurationCounter = 0;
}

//----- (00442A20) -------------------------------------------------------- 100%
void Pedestrian_InitializePool()
{
    int16_t i;
    PedEntityStruct* ped;
    RenderState* physics;

    g_AmbientSpawnDirectionState = 0;
    g_SpawnAngleFrameDivider = 0;
    g_GlobalStuckAIEvadeTicks = 0;
    g_GlobalAIEscapeFlip = 0;
    g_TacticalStrafeStepCounter = 0;
    g_AmbientSpawnOffset = 16;
    g_VehicleEntryExitOffset = 0;
    g_CombatAngleAlternator = 0;
    g_GlobalIdleFidgetLock = 0;
    g_AiBehaviorStaggerTicker = 0;
    g_TrafficScanDirectionIterator = 0;
    g_TrafficUpdateFramePool = 0;
    g_PedestrianSpreadCounter = 0;
    g_PedestrianPathAlternator = 0;
    g_FlamethrowerTickCounter = 0;
    g_SpawnSuccessFlag = 0;
    g_PlayerActiveFlag = 0;
    g_ActiveSocialGroupCount = 0;
    g_PedPaletteSelectionSeed = 0;
    g_ActiveGlobalEntityCount = 0;
    g_GameDifficultyFlag = 0;
    g_FrameTickMod4 = 0;

    g_AmbientSpawnTargetPlayerId = PlayerList_GetFirstId();

    i = 0;
    do
    {
        ped = &g_PedEntityPool[i];
        MasterEntity_Initialize(i);
        g_PedEntityPool[i].turnAngleDelta = 128;

        if (i & 1)
            ped->turnAngleDelta = -128;

        ped->persistenceTier = -1;
        ped->activeState = PED_STATE_INACTIVE;

        if (i >= 200 && i <= 600)
        {
            ped->targetVehicleHandle = i - 200;
            ped->ownedVehicleId = i - 200;
            ped->ai_role = PED_AI_ROLE_DRIVER;
            ped->healthPercent = 100;
        }

        physics = &g_PedEntityPool[i].physics;
        RenderState_Initialize(physics, 0, 0, 0x13F0000, 0, g_SpriteBaseIndex_Objects);
        PhysicsState_SetSpriteVramClut(physics, g_VramHardwareMemoryOffset);

        g_PedEntityPool[i].likelyFactionId = 0;
        g_PedEntityPool[i].paletteId = g_PedMasterPalettePool[g_PedPaletteLookup[g_PedPaletteSelectionSeed]];
        if (++g_PedPaletteSelectionSeed >= 22)
            g_PedPaletteSelectionSeed = 0;

        PhysicsState_SetPaletteId(physics, g_PedEntityPool[i].paletteId);
        i++;
    } while (i < 620);

    g_ActivePedestrianCount = 0;
}

//----- (00442BE0) --------------------------------------------------------
PedEntityStruct* Pedestrian_GetFromId(int16_t offset)
{
    return &g_PedEntityPool[offset];
}

//----- (00442C00) --------------------------------------------------------
void Vehicle_ExitDriver(VehicleEntityMaster* param_1)
{
    int16_t currentDriverEntityHandle; // ax
    PedEntityStruct* v2; // edi
    uint8_t isPlayerControlled; // cl

    if (param_1->model_id != 47)
    {
        currentDriverEntityHandle = param_1->currentDriverEntityHandle;
        if (currentDriverEntityHandle != -1)
        {
            v2 = &g_PedEntityPool[currentDriverEntityHandle];
            v2->attachmentType = 0;
            v2->movementSpeed = 8;
            v2->healthPercent = 100;
            if (param_1->car_vtype == V_MOTORCYCLE || (int16_t)Vehicle_GetIsConvertible(param_1->vehicle_id) == 1)
                Collision_UnregisterObjectFromGrid(v2, &v2->physics);
            v2->physics.worldX = param_1->physics_state.worldX;
            v2->physics.worldY = param_1->physics_state.worldY;
            v2->physics.angle = param_1->physics_state.angle;
            v2->physics.worldZ = param_1->physics_state.worldZ - 0x10000;
            v2->physics.groundZ = param_1->physics_state.groundZ - 0x10000;
            v2->killerPedHandle = -1;
            Player_FinalizeVehicleExitHandshake(param_1->currentDriverEntityHandle, param_1->vehicle_id);
            v2->targetVehicleHandle = param_1->vehicle_id;
            SpatialGrid_RegisterObject(
                SPATIAL_TYPE_PED,
                param_1->currentDriverEntityHandle,
                v2,
                &v2->physics,
                v2->physics.worldX,
                v2->physics.worldY);
            v2->activeState = PED_STATE_KNOCKED_DOWN_1;
            v2->spriteRemap = 25;
            isPlayerControlled = v2->isPlayerControlled;
            v2->ai_role = PED_AI_ROLE_FLEEING;
            if (isPlayerControlled == 1)
                v2->ai_role = PED_AI_ROLE_WANDERER;
            v2->parentVehicleId = 0;
            v2->attachmentType = 0;
            v2->driverActionMode = ACTION_MODE_NORMAL;
            v2->combatState = COMBAT_STATE_NONE;
            v2->behaviorTimer = 0;
            Driver_UpdateSpriteAnimation(v2);
            Radio_UpdateIncidentVoiceLinkState(0, v2->targetVehicleHandle, 1, param_1->currentDriverEntityHandle);
            v2->targetVehicleHandle = -1;
            param_1->driverAIClass = VEHICLE_CONTROL_DIRECT;
            param_1->is_law_enforcement_lockable = 0;
            param_1->doors_locked = 0;
            param_1->currentDriverEntityHandle = -1;
            ++g_ActivePedestrianCount;
        }
    }
}

//----- (00442D80) --------------------------------------------------------
void Pedestrian_SpawnFromVehicle(
    int32_t worldX,
    int32_t worldY,
    int32_t groundZ,
    int16_t initialSpeed,
    int16_t facingAngle,
    int16_t animationId,
    int16_t pedObjectId,
    int16_t targetVehicleHandle)
{
    PedEntityStruct* v8; // edi
    int16_t likelyFactionId; // bp

    v8 = &g_PedEntityPool[pedObjectId];
    if (v8->activeState == PED_STATE_INACTIVE)
    {
        likelyFactionId = v8->likelyFactionId;
        MasterEntity_Initialize(pedObjectId);
        v8->likelyFactionId = likelyFactionId;
        v8->physics.worldX = worldX;
        v8->physics.worldY = worldY;
        v8->physics.angle = facingAngle;
        v8->physics.worldZ = groundZ - 0x10000;
        v8->targetVehicleHandle = targetVehicleHandle;
        v8->physics.groundZ = groundZ;
        v8->activeState = animationId;
        Driver_UpdateSpriteAnimation(v8);
        v8->movementSpeed = initialSpeed;
        ++g_ActivePedestrianCount;
        v8->healthPercent = 100;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            pedObjectId,
            v8,
            &v8->physics,
            v8->physics.worldX,
            v8->physics.worldY);
        Radio_UpdateIncidentVoiceLinkState(0, v8->targetVehicleHandle, 1, pedObjectId);
        v8->persistenceTier = 0;
        v8->equipped_weapon_type = 0;
        v8->spriteRemap = 25;
        v8->ai_role = PED_AI_ROLE_WANDERER;
        v8->driverActionMode = ACTION_MODE_NORMAL;
        v8->combatState = COMBAT_STATE_NONE;
        v8->behaviorTimer = 0;
        Vehicle_GetFromId(v8->targetVehicleHandle)->currentDriverEntityHandle = -1;
        PhysicsState_SetSpriteVramClut(&g_PedEntityPool[pedObjectId].physics, g_VramHardwareMemoryOffset);
        PhysicsState_SetPaletteId(&g_PedEntityPool[pedObjectId].physics, g_PedEntityPool[pedObjectId].paletteId);
    }
}

//----- (00442EC0) --------------------------------------------------------
void Driver_SpawnForVehicle(VehicleEntityMaster* param_1)
{
    int16_t driverId;
    RenderState* pPhys;

    driverId = param_1->vehicle_id + 200;
    MasterEntity_Initialize(driverId);
    g_PedEntityPool[driverId].ai_role = PED_AI_ROLE_DRIVER;
    g_PedEntityPool[driverId].physics.worldX = param_1->physics_state.worldX;
    g_PedEntityPool[driverId].physics.worldY = param_1->physics_state.worldY;
    g_PedEntityPool[driverId].physics.angle = param_1->physics_state.angle;
    g_PedEntityPool[driverId].physics.worldZ = param_1->physics_state.worldZ - 1;
    g_PedEntityPool[driverId].targetVehicleHandle = param_1->vehicle_id;
    param_1->currentDriverEntityHandle = driverId;
    g_PedEntityPool[driverId].physics.groundZ = param_1->physics_state.groundZ - 1;
    if (!Vehicle_GetIsConvertible(param_1->vehicle_id))
    {
        g_PedEntityPool[driverId].activeState = PED_STATE_SEATED_DRIVER_7F;
        g_PedEntityPool[driverId].renderOffsetY = -6;
        g_PedEntityPool[driverId].renderOffsetX = 0;
    }
    else
    {
        g_PedEntityPool[driverId].renderOffsetY = 0;
#ifdef ATG_ENHANCEMENTS
        /* gta_uk.exe 00468A46: spawned convertible driver uses lateral offset -6. */
        g_PedEntityPool[driverId].renderOffsetX = Campaign_ConvertibleDriverOffset();
#else
        g_PedEntityPool[driverId].renderOffsetX = 6;
#endif
        g_PedEntityPool[driverId].activeState = PED_STATE_CONVERTIBLE_SEATED;
    }
    pPhys = &g_PedEntityPool[driverId].physics;
    Driver_UpdateSpriteAnimation(&g_PedEntityPool[driverId]);
    ++g_ActivePedestrianCount;
    g_PedEntityPool[driverId].healthPercent = 100;
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_PED,
        driverId,
        &g_PedEntityPool[driverId],
        pPhys,
        pPhys->worldX,
        pPhys->worldY);
    g_PedEntityPool[driverId].attachmentType = 1;
    g_PedEntityPool[driverId].parentVehicleId = param_1->vehicle_id;
    g_PedEntityPool[driverId].persistenceTier = 0;
    g_PedEntityPool[driverId].equipped_weapon_type = 0;
    g_PedEntityPool[driverId].spriteRemap = 25;
    g_PedEntityPool[driverId].ai_role = PED_AI_ROLE_DRIVER;
    g_PedEntityPool[driverId].driverActionMode = ACTION_MODE_NORMAL;
    g_PedEntityPool[driverId].combatState = COMBAT_STATE_NONE;
    g_PedEntityPool[driverId].behaviorTimer = 0;
    PhysicsState_SetPaletteId(pPhys, g_PedEntityPool[driverId].paletteId);
}

//----- (00443040) --------------------------------------------------------
void AI_RemoveMemberFromGroup(PedEntityStruct* pPed)
{
    int8_t memberIdx;
    int8_t slotIdx;
    int16_t killerHandle;
    AiRole role;
    AiRole leaderRole;
    SocialGroup5* pGroup;
    PedEntityStruct* pMember;

    memberIdx = 0;
    g_PlayerActiveFlag = 0;

    if (pPed->spriteRemap == 21)
    {
        if (g_SocialGroupRegistry[pPed->companion_link_id].activeMemberCount > 0)
        {
            do
            {
                pMember = &g_PedEntityPool[g_SocialGroupRegistry[pPed->companion_link_id].member_handles[memberIdx]];
                role = pMember->ai_role;

                if (role != (PED_AI_ROLE_DEAD) && role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                {
                    pMember->spriteRemap = 42;
                    pMember->ai_role = PED_AI_ROLE_FLEEING;
                    pMember->movementSpeed = 4;
                    pMember->ownerEntityHandle = g_ActivePlayerPedHandle;
                    pMember->targetTileX = 0;
                }
                memberIdx++;
            } while (g_SocialGroupRegistry[pPed->companion_link_id].activeMemberCount > memberIdx);
        }

        pGroup = &g_SocialGroupRegistry[pPed->companion_link_id];
        --g_ActiveSocialGroupCount;
        pGroup->leaderPedHandle = -1;
        pGroup->activeMemberCount = -1;
        g_ActiveGlobalEntityCount = 0;
    }
    else
    {
        pGroup = &g_SocialGroupRegistry[pPed->companion_link_id];
        slotIdx = pPed->groupSlotIndex;

        if (pGroup->activeMemberCount - 1 > slotIdx)
        {
            while (pGroup->activeMemberCount - 1 > slotIdx)
            {
                pGroup->member_handles[slotIdx] = pGroup->member_handles[slotIdx + 1];
                g_PedEntityPool[pGroup->member_handles[slotIdx]].groupSlotIndex = slotIdx;
                g_PedEntityPool[pGroup->member_handles[slotIdx]].ownerEntityHandle = pGroup->member_handles[slotIdx - 1];
                slotIdx++;
            }
        }

        leaderRole = g_PedEntityPool[pGroup->leaderPedHandle].ai_role;

        if (leaderRole != PED_AI_ROLE_FLEEING &&
            leaderRole != (PED_AI_ROLE_DEAD) &&
            leaderRole != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            pPed->ai_role = PED_AI_ROLE_FLEEING;
            pPed->movementSpeed = 4;

            killerHandle = pPed->killerPedHandle;
            pPed->ownerEntityHandle = killerHandle;

            if (killerHandle == -1)
            {
                pPed->sourceX = pPed->physics.worldX;
                pPed->sourceY = pPed->physics.worldY;
            }
        }

        pGroup->member_handles[slotIdx] = -1;
        --pGroup->activeMemberCount;
    }
}

//----- (004431F0) --------------------------------------------------------
void Ped_TickState(PedEntityStruct* pedEntity)
{
    CollisionFootprint3D* footprint;
    int32_t rollX;
    int16_t seatedInVehicle;
    int32_t deathX;
    int32_t exitY;
    int32_t rollY;
    car_info_struct* carInfo;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* passenger;
    PedEntityStruct* occupant;
    int32_t pullY;
    int32_t stepY;
    int32_t newY;
    int32_t exitX;
    int32_t deathY;
    int32_t groundZ;
    int32_t entryY;
    CollisionFootprint3D* bounds;
    bool hitWater;
    PedEntityStruct* ped;
    bool pathClear;
    VehicleEntityMaster* boardVehicle;
    bool canMove;
    int16_t doorY;
    VehicleEntityMaster* car;
    int32_t entryX;
    int8_t i;
    int32_t stepX;
    int32_t pullX;
    int16_t doorX;
    int32_t newX;
    int16_t activeState;

    hitWater = 0;
    ped = &g_PedEntityPool[pedEntity->entity_id];
    seatedInVehicle = 0;
    if (++ped->tickCounter >= 2)
    {
        ped->tickCounter = 0;
        if (ped->targetVehicleHandle == -1 || ped->targetVehicleHandle == 1000)
            vehicle = 0;
        else
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);

        activeState = ped->activeState;
        switch (activeState)
        {
        case PED_STATE_WALK_1:
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_RUN_1;
            ++ped->activeState;
            break;
        case PED_STATE_WALK_2:
            ped->activeState = activeState + 1;
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_RUN_1;
            break;
        case PED_STATE_WALK_3:
            if (ped->isPlayerControlled == 1)
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 19);
        case PED_STATE_WALK_4:
        case PED_STATE_WALK_5:
        case PED_STATE_WALK_6:
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_RUN_1;
            ++ped->activeState;
            break;
        case PED_STATE_WALK_7:
            ped->activeState = activeState + 1;
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_RUN_1;
            break;
        case PED_STATE_WALK_8:
            if (ped->isPlayerControlled == 1)
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 19);
            ped->activeState = PED_STATE_WALK_1;
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_RUN_1;
            break;
        case PED_STATE_WALK_9:
        case PED_STATE_WALK_10:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_RUN_1:
            if (ped->movementSpeed)
                ped->activeState = activeState + 1;
            else
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            if (ped->movementSpeed < 3)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_RUN_2:
            if (ped->isPlayerControlled == 1)
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 20);
        case PED_STATE_RUN_3:
        case PED_STATE_RUN_4:
            ++ped->activeState;
            break;
        case PED_STATE_RUN_5:
            if (ped->movementSpeed)
                ped->activeState = activeState + 1;
            else
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            if (ped->movementSpeed < 3)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_RUN_6:
            if (ped->isPlayerControlled == 1)
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 20);
            ped->activeState = PED_STATE_WALK_9;
            break;
        case PED_STATE_EXITING_VEHICLE:
            if (g_VehicleEntryExitOffset)
                g_VehicleEntryExitOffset = 0;
            ped->combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
            ped->ai_role = PED_AI_ROLE_DRIVER;
            ped->driverActionMode = ACTION_MODE_NORMAL;
            ped->waypointGoalType = GOAL_NONE;
            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 0);
            ped->offscreenFrameCounter = 0;
        case PED_STATE_EXIT_CAR_DR_2:
        case PED_STATE_EXIT_CAR_DR_3:
        case PED_STATE_EXIT_CAR_DR_4:
        case PED_STATE_EXIT_CAR_DR_5:
            if (ped->activeState == PED_STATE_EXIT_CAR_DR_5)
                g_VehicleEntryExitOffset += 4;
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            vehicle->is_law_enforcement_lockable = 1;
            exitX = (vehicle->door_rpy + g_VehicleEntryExitOffset - 4) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 1) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            exitY = (vehicle->door_rpy + g_VehicleEntryExitOffset - 4) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 1) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((exitX ^ ped->physics.worldX) & 0xFF800000) || ((exitY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, exitX, exitY);
            }
            ped->physics.worldX = exitX;
            ped->physics.worldY = exitY;
            Vehicle_StepOpenDoor(ped->targetVehicleHandle);
            Player_FinalizeVehicleExitHandshake(ped->entity_id, ped->targetVehicleHandle);
            activeState = ped->activeState;
            if (activeState != PED_STATE_EXITING_VEHICLE && activeState != PED_STATE_EXIT_CAR_DR_2)
                ++g_VehicleEntryExitOffset;
            ++ped->activeState;
            if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
            {
                groundZ = vehicle->physics_state.groundZ - 0x40000;
                ped->physics.groundZ = groundZ;
                if (groundZ < 0)
                    ped->physics.groundZ = 0x10000;
                seatedInVehicle = 1;
            }
            break;
        case PED_STATE_CLOSE_DOOR_DR_1:
        case PED_STATE_CLOSE_DOOR_DR_2:
            if (ped->movementSpeed)
                ped->movementSpeed = Vehicle_GetCurrentVelocityById(ped->targetVehicleHandle);
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            Vehicle_StepCloseDoor(ped->targetVehicleHandle);
            ++ped->activeState;
            exitX = (vehicle->door_rpx - 4) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->door_rpy * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->physics_state.worldX;
            exitY = (vehicle->door_rpx - 4) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->door_rpy * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((exitX ^ ped->physics.worldX) & 0xFF800000) || ((exitY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, exitX, exitY);
            }
            ped->physics.worldX = exitX;
            ped->physics.worldY = exitY;
            break;
        case PED_STATE_CLOSE_DOOR_DR_3:
            Vehicle_StepCloseDoor(ped->targetVehicleHandle);
            ++ped->activeState;
            break;
        case PED_STATE_CLOSE_DOOR_DR_4:
            ped->angularSteeringVelocity = 0;
            if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
            {
                seatedInVehicle = 1;
                ped->physics.groundZ = vehicle->physics_state.groundZ - 0x40000;
                vehicle->is_law_enforcement_lockable = 0;
                if (ped->physics.groundZ < 0)
                    ped->physics.groundZ = 0x10000;
            }
            if (Vehicle_StepCloseDoor(ped->targetVehicleHandle) == 1)
            {
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 1);
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
                ped->combatState = COMBAT_STATE_NONE;
                if (ped->ai_role != PED_AI_ROLE_ARRESTED)
                    ped->ai_role = PED_AI_ROLE_WANDERER;
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                if (vehicle->currentDriverEntityHandle == ped->entity_id)
                    Vehicle_SetDriver(ped->targetVehicleHandle, -1);
                ped->movementSpeed = 0;
                exitX = (vehicle->door_rpy + 2) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 4) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                exitY = (vehicle->door_rpy + 2) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 4) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
                if (((exitX ^ ped->physics.worldX) & 0xFF800000) || ((exitY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, exitX, exitY);
                }
                ped->physics.worldX = exitX;
                ped->physics.worldY = exitY;
                ped->physics.angle = (vehicle->physics_state.angle + 128) & 0x3FF;
                vehicle->is_law_enforcement_lockable = 0;
                vehicle->doors_locked = 0;
                g_VehicleEntryExitOffset = 0;
            }
            break;
        case PED_STATE_ENTER_CAR_DR_WAIT:
            ped->waypointGoalType = GOAL_NONE;
            Vehicle_GetFromId(ped->targetVehicleHandle)->is_law_enforcement_lockable = 1;
            if (Vehicle_StepOpenDoor(ped->targetVehicleHandle) == 1)
            {
                Vehicle_UpdateAIStateHandshake(Vehicle_GetFromId(ped->targetVehicleHandle));
                if (!Vehicle_GetDoorFrame(ped->targetVehicleHandle))
                    ped->activeState = PED_STATE_CLIMB_INTO_CAR_1;
                else
                    ++ped->activeState;
            }
            else
            {
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                switch (g_VehicleEntryExitOffset)
                {
                default:
                    entryX = (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                    entryY = (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
                    break;
                case 2:
                    Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 0);
                case 4:
                case 6:
                case 8:
                    entryX = (vehicle->door_rpx - 4) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                    entryY = (vehicle->door_rpx - 4) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
                    break;
                }
                entryX += (vehicle->door_rpy - 2) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF];
                entryY += (vehicle->door_rpy - 2) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256];
                if (((entryX ^ ped->physics.worldX) & 0xFF800000) || ((entryY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, entryX, entryY);
                }
                if (g_VehicleEntryExitOffset == 4)
                    ped->physics.angle = (ped->physics.angle + 128) & 0x3FF;
                ped->physics.worldX = entryX;
                ped->physics.worldY = entryY;
                g_VehicleEntryExitOffset += 2;
            }
            break;
        case PED_STATE_ENTER_CAR_DR_INIT:
            g_VehicleEntryExitOffset = 0;
            ped->activeState = PED_STATE_CLIMB_INTO_CAR_1;
            if (ped->passengerSlotEntityId != -1)
                ped->activeState = PED_STATE_REMOVE_EXISTING_OCCUPANT;
            break;
        case PED_STATE_REMOVE_EXISTING_OCCUPANT:
            if (ped->passengerSlotEntityId >= 0)
            {
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                vehicle->is_horn_emitting = 0;
                entryX = (vehicle->door_rpy - 6) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                entryY = (vehicle->door_rpy - 6) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
                if (!Vehicle_GetIsConvertible(ped->targetVehicleHandle))
                {
                    Pedestrian_SpawnFromVehicle(
                        entryX,
                        entryY,
                        ped->physics.worldZ + 1,
                        0,
                        (vehicle->physics_state.angle + 256) & 0x3FF,
                        147,
                        ped->passengerSlotEntityId,
                        vehicle->vehicle_id);
                    Player_FinalizeVehicleExitHandshake(ped->passengerSlotEntityId, ped->targetVehicleHandle);
                    occupant = &g_PedEntityPool[ped->passengerSlotEntityId];
                    if (vehicle->model_id == 4 && occupant->isPlayerControlled != 1)
                    {
                        occupant->paletteId = 0;
                        PhysicsState_SetPaletteId(&occupant->physics, 0);
                        occupant->likelyFactionId = 1;
                    }
                    vehicle->is_law_enforcement_lockable = 1;
                    occupant->combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                    occupant->targetVehicleHandle = ped->targetVehicleHandle;
                    if (ped->ai_role == PED_AI_ROLE_COP_ARRESTING)
                    {
                        vehicle->currentDriverEntityHandle = -1;
                        occupant->ai_role = PED_AI_ROLE_ARRESTED;
                        Audio_PlayLocalizedAmbientSfx(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 21, ped->entity_id);
                        vehicle->is_law_enforcement_lockable = 0;
                    }
                    Vehicle_SetIsSleepingZero(vehicle->vehicle_id);
                }
                else
                {
                    occupant = &g_PedEntityPool[ped->passengerSlotEntityId];
                    if (((entryX ^ occupant->physics.worldX) & 0xFF800000) || ((entryY ^ occupant->physics.worldY) & 0xFF800000))
                    {
                        Collision_UnregisterObjectFromGrid(occupant, &occupant->physics);
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, occupant->entity_id, occupant, &occupant->physics, entryX, entryY);
                    }
                    vehicle->scriptSpawned = 0;
                    occupant->physics.worldX = entryX;
                    occupant->physics.worldY = entryY;
                    vehicle->is_law_enforcement_lockable = 1;
                    occupant->combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                    if (ped->ai_role == PED_AI_ROLE_COP_ARRESTING)
                    {
                        occupant->ai_role = PED_AI_ROLE_ARRESTED;
                        Audio_PlayLocalizedAmbientSfx(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 21, ped->entity_id);
                        vehicle->is_law_enforcement_lockable = 0;
                    }
                    occupant->activeState = PED_STATE_EXIT_CAR_PASS_SLIDE_1;
                    occupant->physics.groundZ = g_PedEntityPool[ped->passengerSlotEntityId].physics.worldZ - 0x40000;
                    occupant->attachmentType = 0;
                    occupant->physics.angle = (vehicle->physics_state.angle + 256) & 0x3FF;
                    Radio_UpdateIncidentVoiceLinkState(0, ped->targetVehicleHandle, 1, occupant->entity_id);
                    seatedInVehicle = 1;
                    occupant->targetVehicleHandle = ped->targetVehicleHandle;
                    Player_FinalizeVehicleExitHandshake(ped->passengerSlotEntityId, ped->targetVehicleHandle);
                    Vehicle_SetIsSleepingZero(vehicle->vehicle_id);
                }
            }
            ++ped->activeState;
            if (ped->spriteRemap == 38)
                ped->activeState = PED_STATE_PALETTE_SHIFT_WAIT;
            break;
        case PED_STATE_REMOVE_EXISTING_OCCUPANT_WAIT:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_CLIMB_INTO_CAR_1:
        case PED_STATE_CLIMB_INTO_CAR_2:
        case PED_STATE_CLIMB_INTO_CAR_3:
        case PED_STATE_CLIMB_INTO_CAR_4:
            switch (activeState)
            {
            case PED_STATE_CLIMB_INTO_CAR_1:
                ped->movementSpeed = 4;
                break;
            case PED_STATE_CLIMB_INTO_CAR_2:
                ped->movementSpeed = 8;
                break;
            case PED_STATE_CLIMB_INTO_CAR_3:
                ped->movementSpeed = 12;
                break;
            case PED_STATE_CLIMB_INTO_CAR_4:
                ped->movementSpeed = 14;
                break;
            }
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            entryX = (vehicle->door_rpy - ped->movementSpeed) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->door_rpx * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            entryY = (vehicle->door_rpy - ped->movementSpeed) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + vehicle->door_rpx * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            ped->movementSpeed = 0;
            if (((entryX ^ ped->physics.worldX) & 0xFF800000) || ((entryY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, entryX, entryY);
            }
            ped->physics.worldX = entryX;
            ped->physics.worldY = entryY;
            if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
            {
                seatedInVehicle = 1;
                groundZ = vehicle->physics_state.groundZ - 0x40000;
                ped->physics.groundZ = groundZ;
                if (groundZ < 0)
                    ped->physics.groundZ = 0x10000;
            }
            ++ped->activeState;
        case PED_STATE_CLIMB_INTO_CAR_5:
            if (Vehicle_StepCloseDoor(ped->targetVehicleHandle) == 1)
            {
                ped->activeState = PED_STATE_INACTIVE;
                if (ped->passengerSlotEntityId != -2)
                    Vehicle_SetDriver(ped->targetVehicleHandle, ped->entity_id);
                Vehicle_SetAIState(ped->targetVehicleHandle, 1);
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                if (ped->passengerSlotEntityId != -2)
                {
                    vehicle->currentDriverEntityHandle = ped->entity_id;
                    if (!vehicle->scriptSpawned)
                        vehicle->despawn_countdown_timer = 4;
                }
                if (!Vehicle_GetIsConvertible(ped->targetVehicleHandle))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    ped->activeState = PED_STATE_INACTIVE;
                }
                else
                {
                    ped->attachmentType = 1;
                    ped->parentVehicleId = ped->targetVehicleHandle;
                    ped->activeState = PED_STATE_CONVERTIBLE_SEATED;
                    ped->renderOffsetY = 0;
#ifdef ATG_ENHANCEMENTS
                    /* gta_uk.exe 00469A11: completed entry uses the UK convertible seat offset. */
                    ped->renderOffsetX = Campaign_ConvertibleDriverOffset();
#else
                    ped->renderOffsetX = 6;
#endif
                }
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 1);
                ped->ai_role = PED_AI_ROLE_DRIVER;
                if (!vehicle->scriptSpawned)
                {
                    Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 5);
                    if (!vehicle->scriptSpawned)
                        vehicle->despawn_countdown_timer = 4;
                }
                vehicle->is_handbrake_active = 0;
                if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
                {
                    seatedInVehicle = 1;
                    groundZ = vehicle->physics_state.groundZ - 0x40000;
                    ped->physics.groundZ = groundZ;
                    if (groundZ < 0)
                        ped->physics.groundZ = 0x10000;
                }
                if (ped->isPlayerControlled == 1)
                {
                    Player_FinalizeVehicleEntryHandshake(ped->entity_id, ped->targetVehicleHandle);
                    vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                    if (!vehicle->is_sleeping_flag)
                        Vehicle_UpdatePhysicsTransform(vehicle->vehicle_id);
                }
                vehicle->is_law_enforcement_lockable = 0;
                ped->passengerSlotEntityId = -1;
            }
            break;
        case PED_STATE_PULL_OUT_DR_1:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            pullX = (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->door_rpy * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->physics_state.worldX;
            pullY = (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->door_rpy * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((pullX ^ ped->physics.worldX) & 0xFF800000) || ((pullY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, pullX, pullY);
            }
            ped->physics.worldX = pullX;
            ped->physics.worldY = pullY;
            ++ped->activeState;
            break;
        case PED_STATE_PULL_OUT_DR_2:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            pullX = (vehicle->door_rpy + 2) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            pullY = (vehicle->door_rpy + 2) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((pullX ^ ped->physics.worldX) & 0xFF800000) || ((pullY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, pullX, pullY);
            }
            ped->physics.worldX = pullX;
            ped->physics.worldY = pullY;
            ++ped->activeState;
            break;
        case PED_STATE_PULL_OUT_DR_3:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            pullX = (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + (vehicle->door_rpy + 4) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->physics_state.worldX;
            pullY = (vehicle->door_rpy + 4) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((pullX ^ ped->physics.worldX) & 0xFF800000) || ((pullY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, pullX, pullY);
            }
            ped->physics.worldX = pullX;
            ped->physics.worldY = pullY;
            ++ped->activeState;
            if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
            {
                seatedInVehicle = 1;
                groundZ = vehicle->physics_state.groundZ - 0x40000;
                ped->physics.groundZ = groundZ;
                if (groundZ < 0)
                    ped->physics.groundZ = 0x10000;
            }
            break;
        case PED_STATE_PULL_OUT_DR_4:
            ped->movementSpeed = 0;
            ped->activeState = PED_STATE_STAND_UP_COOLDOWN;
            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 15);
            Radio_UpdateIncidentVoiceLinkState(0, ped->targetVehicleHandle, 1, ped->entity_id);
            ped->angularSteeringVelocity = 0;
            if (Vehicle_GetIsConvertible(ped->targetVehicleHandle) == 1)
            {
                seatedInVehicle = 1;
                groundZ = ped->physics.worldZ - 0x40000;
                ped->physics.groundZ = groundZ;
                if (groundZ < 0)
                    ped->physics.groundZ = 0x10000;
            }
            break;
        case PED_STATE_KNOCKED_DOWN_1:
            if (!ped->movementSpeed)
                ped->movementSpeed = 1;
        case PED_STATE_KNOCKED_DOWN_2:
        case PED_STATE_KNOCKED_DOWN_3:
            ++ped->activeState;
            if (ped->movementSpeed > 2)
                --ped->movementSpeed;
            break;
        case PED_STATE_KNOCKED_DOWN_4:
            footprint = Collision_BuildBoundingMatrix(
                ped->physics.worldX,
                ped->physics.worldY,
                ped->physics.worldZ,
                1,
                1,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
                ped->activeState = PED_STATE_STAND_UP_COOLDOWN;
            else
                ped->activeState = PED_STATE_KNOCKED_DOWN_1;
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_STAND_UP_COOLDOWN:
            if (++ped->dwell_frame_timer > 20)
            {
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
                ped->dwell_frame_timer = 0;
                ped->movementSpeed = 0;
                ped->physics.angle = (ped->physics.angle + 256) & 0x3FF;
            }
            break;
        case PED_STATE_CORPSE_DISSOLVE_1:
        case PED_STATE_CORPSE_DISSOLVE_2:
            ped->angularSteeringVelocity = 0;
            if (ped->healthPercent)
            {
                ScoreSystem_OnEntityDestroyed(ped, 1);
                if (ped->spriteRemap == 21 || ped->spriteRemap == 22)
                    AI_RemoveMemberFromGroup(ped);
                ped->ai_role = PED_AI_ROLE_DEAD;
                if (ped->persistenceTier != 1 && !ped->isImmuneToCulling)
                    RoadNetwork_TryRegisterPedToGarbageScavenger(ped->entity_id);
                ped->healthPercent = 0;
                ped->physics.groundZ += ped->entity_id;
                ped->targetTileX = 0;
                ped->angularSteeringVelocity = 0;
                if (ped->isPlayerControlled == 1 && ped->targetVehicleHandle != -1)
                {
                    vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                    if (vehicle->currentDriverEntityHandle == ped->entity_id)
                    {
                        vehicle->currentDriverEntityHandle = -1;
                        if (vehicle->model_id == 4)
                            vehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                    }
                }
            }
            break;
        case PED_STATE_PALETTE_SHIFT_WAIT:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_COOLDOWN_TO_WALK:
            if (ped->ai_role != PED_AI_ROLE_ARRESTED && ped->ai_role != PED_AI_ROLE_UNKNOWN_5)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_TERRAIN_HAZARD_LOOP_1:
            if (ped->globalObjectsPoolIndex >= 0)
                GlobalObj_DestroyInstance(ped->globalObjectsPoolIndex);
            if (ped->dwell_frame_timer > 5)
            {
                ++ped->activeState;
                ped->dwell_frame_timer = 0;
            }
            ++ped->dwell_frame_timer;
            break;
        case PED_STATE_TERRAIN_HAZARD_LOOP_2:
            if (ped->dwell_frame_timer > 5)
            {
                ped->activeState = PED_STATE_TERRAIN_HAZARD_LOOP_1;
                ped->dwell_frame_timer = 0;
            }
            ++ped->dwell_frame_timer;
            break;
        case PED_STATE_HAZARD_LOOP_RECOVER:
            ped->activeState = PED_STATE_STAND_UP_COOLDOWN;
            break;
        case PED_STATE_BIKE_TAKEOVER_1:
        case PED_STATE_BIKE_TAKEOVER_2:
        case PED_STATE_BIKE_TAKEOVER_3:
        case PED_STATE_BIKE_TAKEOVER_4:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_CARJACKED_DRAGGING:
            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 16);
            if (ped->ai_role != PED_AI_ROLE_COP_ARRESTING)
                ped->activeState = PED_STATE_BIKE_MOUNT_1;
            break;
        case PED_STATE_CARJACKED_FALL_1:
            ped->physics.angle = (ped->physics.angle + 256) & 0x3FF;
            ped->physics.groundZ = ped->physics.worldZ - 0x80000;
            ped->attachmentType = 0;
            ped->parentVehicleId = 0;
            Vehicle_GetFromId(ped->targetVehicleHandle)->currentDriverEntityHandle = -1;
            stepX = ped->physics.worldX + 6 * g_SineTable[ped->physics.angle & 0x3FF];
            stepY = ped->physics.worldY + 6 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            if (((stepX ^ ped->physics.worldX) & 0xFF800000) || ((stepY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, stepX, stepY);
            }
            ped->physics.worldX = stepX;
            ped->physics.worldY = stepY;
            ++ped->activeState;
            break;
        case PED_STATE_CARJACKED_FALL_2:
            ped->activeState = PED_STATE_CAR_HIT_SLIDE_1;
            stepX = ped->physics.worldX + 6 * g_SineTable[ped->physics.angle & 0x3FF];
            stepY = ped->physics.worldY + 6 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            if (((stepX ^ ped->physics.worldX) & 0xFF800000) || ((stepY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, stepX, stepY);
            }
            ped->physics.worldX = stepX;
            ped->physics.worldY = stepY;
            ped->physics.angle = (ped->physics.angle + 512) & 0x3FF;
            ped->movementSpeed = 2;
            ped->ai_role = PED_AI_ROLE_WANDERER;
            ped->combatState = COMBAT_STATE_NONE;
            Radio_UpdateIncidentVoiceLinkState(0, ped->targetVehicleHandle, 1, ped->entity_id);
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            vehicle->is_law_enforcement_lockable = 0;
            if (ped->isPlayerControlled == 1)
                Player_FinalizeVehicleExitHandshake(ped->entity_id, ped->targetVehicleHandle);
            Vehicle_SetIsSleepingZero(vehicle->vehicle_id);
            break;
        case PED_STATE_TRAIN_BOARD_1:
        case PED_STATE_TRAIN_BOARD_2:
        case PED_STATE_TRAIN_BOARD_3:
        case PED_STATE_TRAIN_BOARD_4:
        case PED_STATE_TRAIN_BOARD_5:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_TRAIN_BOARD_FINISH:
            ped->activeState = PED_STATE_INACTIVE;
            Collision_UnregisterObjectFromGrid(ped, &ped->physics);
            break;
        case PED_STATE_TRAIN_EXIT_1:
        case PED_STATE_TRAIN_EXIT_2:
        case PED_STATE_TRAIN_EXIT_3:
        case PED_STATE_TRAIN_EXIT_4:
        case PED_STATE_TRAIN_EXIT_5:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_TRAIN_EXIT_FINISH:
            ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_TURN_LEFT_1:
            ped->activeState = activeState + 1;
            ped->physics.angle = (ped->physics.angle - 128) & 0x3FF;
        case PED_STATE_TURN_LEFT_2:
            ped->activeState = PED_STATE_WALK_1;
            ped->physics.angle = (ped->physics.angle - 128) & 0x3FF;
            break;
        case PED_STATE_TURN_RIGHT_1:
            ped->activeState = activeState + 1;
            ped->physics.angle = (ped->physics.angle + 128) & 0x3FF;
            break;
        case PED_STATE_TURN_RIGHT_2:
            ped->activeState = PED_STATE_WALK_1;
            ped->physics.angle = (ped->physics.angle + 128) & 0x3FF;
            break;
        case PED_STATE_DIVE_ROLL_FORWARD_1:
        case PED_STATE_DIVE_ROLL_FORWARD_2:
            rollX = g_SineTable[(ped->physics.angle + 256) & 0x3FF] + ped->physics.worldX;
            rollY = g_SineTable[((ped->physics.angle + 256) & 0x3FF) + 256] + ped->physics.worldY;
            footprint = Collision_BuildBoundingMatrix(rollX, rollY, ped->physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                if (((rollX ^ ped->physics.worldX) & 0xFF800000) || ((rollY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, rollX, rollY);
                }
                ped->physics.worldX = rollX;
                ped->physics.worldY = rollY;
            }
            ++ped->activeState;
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_DIVE_ROLL_FORWARD_END:
            rollX = g_SineTable[(ped->physics.angle + 256) & 0x3FF] + ped->physics.worldX;
            rollY = g_SineTable[((ped->physics.angle + 256) & 0x3FF) + 256] + ped->physics.worldY;
            footprint = Collision_BuildBoundingMatrix(rollX, rollY, ped->physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                if (((rollX ^ ped->physics.worldX) & 0xFF800000) || ((rollY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, rollX, rollY);
                }
                ped->physics.worldX = rollX;
                ped->physics.worldY = rollY;
            }
            ped->activeState = PED_STATE_WALK_1;
            switch ((int8_t)(ped->physics.angle / 128))
            {
            default:
                ped->physics.angle = 0;
                break;
            case 0:
            case 7:
                ped->physics.angle = 0;
                break;
            case 1:
            case 2:
                ped->physics.angle = 256;
                break;
            case 3:
            case 4:
                ped->physics.angle = 512;
                break;
            case 5:
            case 6:
                ped->physics.angle = 768;
                break;
            }
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_DIVE_ROLL_BACKWARD_1:
        case PED_STATE_DIVE_ROLL_BACKWARD_2:
            rollX = 3 * g_SineTable[(ped->physics.angle - 256) & 0x3FF] + ped->physics.worldX;
            rollY = 3 * g_SineTable[((ped->physics.angle - 256) & 0x3FF) + 256] + ped->physics.worldY;
            footprint = Collision_BuildBoundingMatrix(rollX, rollY, ped->physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                if (((rollX ^ ped->physics.worldX) & 0xFF800000) || ((rollY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, rollX, rollY);
                }
                ped->physics.worldX = rollX;
                ped->physics.worldY = rollY;
            }
            ++ped->activeState;
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_DIVE_ROLL_BACKWARD_END:
            rollX = 3 * g_SineTable[(ped->physics.angle - 256) & 0x3FF] + ped->physics.worldX;
            rollY = 3 * g_SineTable[((ped->physics.angle - 256) & 0x3FF) + 256] + ped->physics.worldY;
            footprint = Collision_BuildBoundingMatrix(rollX, rollY, ped->physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                if (((rollX ^ ped->physics.worldX) & 0xFF800000) || ((rollY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, rollX, rollY);
                }
                ped->physics.worldX = rollX;
                ped->physics.worldY = rollY;
            }
            ped->activeState = PED_STATE_WALK_1;
            switch ((int8_t)(ped->physics.angle / 128))
            {
            default:
                ped->physics.angle = 0;
                break;
            case 0:
            case 7:
                ped->physics.angle = 0;
                break;
            case 1:
            case 2:
                ped->physics.angle = 256;
                break;
            case 3:
            case 4:
                ped->physics.angle = 512;
                break;
            case 5:
            case 6:
                ped->physics.angle = 768;
                break;
            }
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_BIKE_MOUNT_1:
        case PED_STATE_BIKE_MOUNT_2:
        case PED_STATE_BIKE_MOUNT_3:
        case PED_STATE_BIKE_MOUNT_4:
            ped->physics.groundZ = ped->physics.worldZ - 0x80000;
            ped->attachmentType = 1;
            ped->parentVehicleId = ped->targetVehicleHandle;
            ++ped->activeState;
            break;
        case PED_STATE_BIKE_MOUNT_FINISH:
            ped->activeState = PED_STATE_SEATED_DRIVER_7F;
            Vehicle_SetIsSlotActive(ped->targetVehicleHandle, 0);
            Vehicle_SetAIState(ped->targetVehicleHandle, 1);
            ped->attachmentType = 1;
            ped->parentVehicleId = ped->targetVehicleHandle;
            ped->renderOffsetY = -6;
            ped->renderOffsetX = 0;
            if (ped->isPlayerControlled == 1)
            {
                Radio_UpdateIncidentVoiceLinkState(1, ped->entity_id, 0, ped->targetVehicleHandle);
                Player_FinalizeVehicleEntryHandshake(ped->entity_id, ped->targetVehicleHandle);
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                vehicle->is_law_enforcement_lockable = 0;
                vehicle->currentDriverEntityHandle = ped->entity_id;
                if (!vehicle->is_sleeping_flag)
                    Vehicle_UpdatePhysicsTransform(vehicle->vehicle_id);
            }
            break;
        case PED_STATE_BIKE_DISMOUNT_1:
        case PED_STATE_BIKE_DISMOUNT_2:
            Vehicle_SetIsSlotActive(ped->targetVehicleHandle, 8);
        case PED_STATE_BIKE_DISMOUNT_3:
            ++ped->activeState;
            if (ped->isPlayerControlled != 1)
            {
                stepX = g_SineTable[ped->physics.angle & 0x3FF] + ped->physics.worldX;
                stepY = g_SineTable[(ped->physics.angle & 0x3FF) + 256] + ped->physics.worldY;
                if (((stepX ^ ped->physics.worldX) & 0xFF800000) || ((stepY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, stepX, stepY);
                }
                ped->physics.worldX = stepX;
                ped->physics.worldY = stepY;
            }
            break;
        case PED_STATE_BIKE_DISMOUNT_FINISH:
            ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            ped->parentVehicleId = 0;
            ped->attachmentType = 0;
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            ped->ai_role = PED_AI_ROLE_WANDERER;
            if (ped->movementSpeed > 2)
                ped->activeState = PED_STATE_KNOCKED_DOWN_1;
            else
                ped->movementSpeed = 0;
            Player_FinalizeVehicleExitHandshake(ped->entity_id, ped->targetVehicleHandle);
            vehicle->is_law_enforcement_lockable = 0;
            Vehicle_SetIsSleepingZero(vehicle->vehicle_id);
            ped->combatState = COMBAT_STATE_NONE;
            ped->targetVehicleHandle = -1;
            break;
        case PED_STATE_STRUGGLE_STAND_UP_1:
            if (!ped->movementSpeed)
                ++ped->movementSpeed;
        case PED_STATE_STRUGGLE_STAND_UP_2:
        case PED_STATE_STRUGGLE_STAND_UP_3:
            ++ped->activeState;
            if (ped->movementSpeed > 2)
                --ped->movementSpeed;
            break;
        case PED_STATE_DROWNING_CHECK:
            if ((g_WorldGridTileMapArray[ped->physics.worldZ >> 22][ped->physics.worldY >> 22][ped->physics.worldX >> 22] & 0x70) == 0x10)
            {
                /* Original bug: this range can never match. */
                if (activeState < PED_STATE_TERRAIN_HAZARD_LOOP_1 && activeState >= PED_STATE_HAZARD_LOOP_RECOVER)
                    ped->activeState = PED_STATE_TERRAIN_HAZARD_LOOP_1;
                ped->healthPercent = 100;
            }
            else
            {
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 25);
                GlobalObject_SpawnAmbientEntity(
                    ped->physics.worldX,
                    ped->physics.worldY,
                    Map_GetTerrainHeightAt(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ) - 1,
                    63,
                    ped->entity_id);
                ped->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                SetSpatialQueryMutexLockZero();
            }
            break;
        case PED_STATE_DROWNING_LOOP_1:
        case PED_STATE_DROWNING_LOOP_2:
        case PED_STATE_DROWNING_LOOP_3:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_DROWNING_END:
            ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            if (ped->ai_role != PED_AI_ROLE_VERTICAL_GAP_0A)
                ped->ai_role = ped->previousAiRole;
            else
                ped->activeState = PED_STATE_DROWNING_LOOP_1;
            break;
        case PED_STATE_IDLE_COOLDOWN:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_WAIT_FOR_VEHICLE_STOP_1:
            if (!ped->hasArrivedAtWaypoint)
            {
                Vehicle_UpdateAIStateHandshake(Vehicle_GetFromId(ped->targetVehicleHandle));
                if (Vehicle_StepOpenDoor(ped->targetVehicleHandle) == 1)
                    ++ped->activeState;
            }
            break;
        case PED_STATE_WAIT_FOR_VEHICLE_STOP_2:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_EXIT_CAR_PASS_1:
            if (ped->passengerSlotEntityId >= 0)
            {
                car = Vehicle_GetFromId(ped->targetVehicleHandle);
                newX = (car->door_rpy - 6) * g_SineTable[(car->physics_state.angle + 256) & 0x3FF] + (car->door_rpx - 2) * g_SineTable[car->physics_state.angle & 0x3FF] + car->physics_state.worldX;
                newY = (car->door_rpy - 6) * g_SineTable[((car->physics_state.angle + 256) & 0x3FF) + 256] + (car->door_rpx - 2) * g_SineTable[(car->physics_state.angle & 0x3FF) + 256] + car->physics_state.worldY;
                passenger = &g_PedEntityPool[ped->passengerSlotEntityId];
                if (!Vehicle_GetIsConvertible(ped->targetVehicleHandle))
                {
                    if (g_PedEntityPool[ped->passengerSlotEntityId].likelyFactionId == 1
                        && !g_PedEntityPool[ped->passengerSlotEntityId].paletteId)
                    {
                        ped->activeState = PED_STATE_STRUGGLE_STAND_UP_1;
                        ped->physics.angle = (ped->physics.angle - 256) & 0x3FF;
                        Driver_UpdateSpriteAnimation(ped);
                    }
                    else
                    {
                        if (g_PedEntityPool[ped->passengerSlotEntityId].isPlayerControlled == 1)
                        {
                            if (((newX ^ passenger->physics.worldX) & 0xFF800000) || ((newY ^ passenger->physics.worldY) & 0xFF800000))
                                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, passenger->entity_id, passenger, &passenger->physics, newX, newY);
                            passenger->physics.worldX = newX;
                            passenger->physics.worldY = newY;
                        }
                        else
                        {
                            Pedestrian_SpawnFromVehicle(
                                ped->physics.worldX,
                                ped->physics.worldY,
                                ped->physics.worldZ + 1,
                                0,
                                (ped->physics.angle - 256) & 0x3FF,
                                147,
                                ped->passengerSlotEntityId,
                                car->vehicle_id);
                        }
                        passenger->combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                        car->is_law_enforcement_lockable = 1;
                        passenger->activeState = PED_STATE_EXIT_CAR_PASS_SLIDE_1;
                        passenger->physics.groundZ = passenger->physics.worldZ - 0x40000;
                    }
                }
                else
                {
                    g_PedEntityPool[ped->passengerSlotEntityId].attachmentType = 0;
                    g_PedEntityPool[ped->passengerSlotEntityId].physics.angle = (ped->physics.angle - 256) & 0x3FF;
                    g_PedEntityPool[ped->passengerSlotEntityId].combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                    car->is_law_enforcement_lockable = 1;
                    g_PedEntityPool[ped->passengerSlotEntityId].activeState = PED_STATE_EXIT_CAR_PASS_SLIDE_1;
                    g_PedEntityPool[ped->passengerSlotEntityId].physics.groundZ = g_PedEntityPool[ped->passengerSlotEntityId].physics.worldZ - 0x40000;
                }
                Player_FinalizeVehicleExitHandshake(ped->passengerSlotEntityId, ped->targetVehicleHandle);
            }
            if (g_PedEntityPool[ped->passengerSlotEntityId].isPlayerControlled == 1)
                Player_FinalizeVehicleExitHandshake(ped->passengerSlotEntityId, ped->targetVehicleHandle);
            ++ped->activeState;
            break;
        case PED_STATE_CLOSE_DOOR_PASS_1:
            if (Vehicle_StepCloseDoor(ped->targetVehicleHandle) == 1)
            {
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 1);
                car = Vehicle_GetFromId(ped->targetVehicleHandle);
                newX = (car->door_rpx - 4) * g_SineTable[car->physics_state.angle & 0x3FF] + (car->door_rpy + 4) * g_SineTable[(car->physics_state.angle + 256) & 0x3FF] + car->physics_state.worldX;
                newY = (car->door_rpy + 4) * g_SineTable[((car->physics_state.angle + 256) & 0x3FF) + 256] + (car->door_rpx - 4) * g_SineTable[(car->physics_state.angle & 0x3FF) + 256] + car->physics_state.worldY;
                if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
                }
                ped->physics.worldX = newX;
                ped->physics.worldY = newY;
                ped->movementSpeed = 0;
                ped->physics.angle = car->physics_state.angle & 0x3FF;
                ped->activeState = PED_STATE_IDLE_COOLDOWN;
                ped->dwell_frame_timer = 0;
                g_PedEntityPool[ped->passengerSlotEntityId].hasArrivedAtWaypoint = 1;
            }
            break;
        case PED_STATE_CLOSE_DOOR_PASS_WAIT:
            if (++ped->dwell_frame_timer > 4)
            {
                ++ped->activeState;
                ped->dwell_frame_timer = 0;
                ped->movementSpeed = 0;
            }
            break;
        case PED_STATE_CLOSE_DOOR_PASS_2:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_CLOSE_DOOR_PASS_END:
            ped->activeState = PED_STATE_IDLE_COOLDOWN;
            ped->dwell_frame_timer = 0;
            ped->movementSpeed = 0;
            break;
        case PED_STATE_UNKNOWN_6B:
            if (Vehicle_StepCranePickupCar(ped->targetVehicleHandle) == 1)
                ++ped->activeState;
            break;
        case PED_STATE_UNKNOWN_6C:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_UNKNOWN_6D:
            ped->attachedObjectHandle = GlobalObject_SpawnAttached(ped->entity_id, 4, 4, 0, 24);
            if (ped->attachedObjectHandle != -1)
                ++ped->activeState;
            break;
        case PED_STATE_UNKNOWN_6E:
            if (Vehicle_StepCraneLowerCar(ped->targetVehicleHandle) == 1)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_UNKNOWN_6F:
            Vehicle_StepCranePickupCar(ped->targetVehicleHandle);
            ++ped->activeState;
            break;
        case PED_STATE_UNKNOWN_70:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_UNKNOWN_71:
            if (Vehicle_StepCranePickupCar(ped->targetVehicleHandle) == 1)
            {
                GlobalObject_DestroyInstance(ped->attachedObjectHandle);
                ped->attachedObjectHandle = -1;
                ++ped->activeState;
            }
            break;
        case PED_STATE_UNKNOWN_72:
            if (Vehicle_StepCraneLowerCar(ped->targetVehicleHandle) == 1)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_VEHICLE_DODGE_START:
            ped->combatState = PED_BEHAVIOR_VEHICLE_DODGE;
        case PED_STATE_DODGE_VEHICLE_SIDE_2:
        case PED_STATE_DODGE_VEHICLE_SIDE_3:
            newX = ped->physics.worldX + 2 * g_SineTable[ped->physics.angle & 0x3FF];
            newY = ped->physics.worldY + 2 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            footprint = Collision_BuildBoundingMatrix(
                newX,
                newY,
                ped->physics.worldZ,
                6,
                6,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            if (SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                ++ped->activeState;
            }
            else
            {
                ped->activeState = PED_STATE_RUN_3;
                if (ped->isImmuneToCulling == 1)
                    ped->combatState = ped->previousCombatState;
                else
                    ped->combatState = COMBAT_STATE_NONE;
            }
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_DODGE_CHECK_SAFE:
            newX = ped->physics.worldX + 2 * g_SineTable[ped->physics.angle & 0x3FF];
            newY = ped->physics.worldY + 2 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            footprint = Collision_BuildBoundingMatrix(
                newX,
                newY,
                ped->physics.worldZ,
                6,
                6,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            if (!SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                ++ped->activeState;
                ped->activeState = PED_STATE_RUN_3;
                if (ped->isImmuneToCulling == 1)
                    ped->combatState = ped->previousCombatState;
                else
                    ped->combatState = COMBAT_STATE_NONE;
            }
            if (!ped->isImmuneToCulling)
                ped->ai_role = PED_AI_ROLE_WANDERER;
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_DODGE_COOLDOWN_1:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_DODGE_COOLDOWN_2:
            ped->activeState = PED_STATE_RUN_3;
            ped->combatState = COMBAT_STATE_NONE;
            if (ped->turnAngleDelta && ped->isPlayerControlled == 1)
                ped->angularSteeringVelocity = ped->turnAngleDelta;
            break;
        case PED_STATE_DODGE_LOOP_1:
        case PED_STATE_DODGE_LOOP_2:
        case PED_STATE_DODGE_LOOP_3:
        case PED_STATE_DODGE_LOOP_4:
        case PED_STATE_DODGE_LOOP_5:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_UNKNOWN_7E:
            ped->activeState = PED_STATE_INACTIVE;
            Collision_UnregisterObjectFromGrid(ped, &ped->physics);
            break;
        case PED_STATE_PASSENGER_BOARD_OPEN:
            if (Vehicle_IntensifyFireStage(ped->targetVehicleHandle) == 1)
            {
                Vehicle_UpdateAIStateHandshake(Vehicle_GetFromId(ped->targetVehicleHandle));
                if (!Vehicle_GetDoorFrame(ped->targetVehicleHandle))
                    ped->activeState = PED_STATE_PASSENGER_BOARD_STEP_1;
                else
                    ++ped->activeState;
            }
            else
            {
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                carInfo = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[vehicle->model_id]];
                doorX = carInfo->door[1].rpx;
                doorY = carInfo->door[1].rpy;
                switch (g_VehicleEntryExitOffset)
                {
                default:
                    newX = (doorX + 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                    newY = (doorX + 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256];
                    break;
                case 2:
                    Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 0);
                case 4:
                case 6:
                case 8:
                    newX = (doorX + 4) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
                    newY = (doorX + 4) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256];
                    break;
                }
                newY += vehicle->physics_state.worldY;
                newX += (doorY - 2) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF];
                newY += (doorY - 2) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256];
                if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
                }
                if (g_VehicleEntryExitOffset == 4)
                    ped->physics.angle = (ped->physics.angle + 128) & 0x3FF;
                ped->physics.worldX = newX;
                ped->physics.worldY = newY;
                g_VehicleEntryExitOffset += 2;
            }
            break;
        case PED_STATE_PASSENGER_BOARD_STEP_1:
        case PED_STATE_PASSENGER_BOARD_STEP_2:
        case PED_STATE_PASSENGER_BOARD_STEP_3:
        case PED_STATE_PASSENGER_BOARD_STEP_4:
        case PED_STATE_PASSENGER_BOARD_STEP_5:
            switch (activeState)
            {
            default:
                ped->movementSpeed = 4;
                break;
            case PED_STATE_PASSENGER_BOARD_STEP_1:
                ped->movementSpeed = 4;
                break;
            case PED_STATE_PASSENGER_BOARD_STEP_2:
                ped->movementSpeed = 8;
                break;
            case PED_STATE_PASSENGER_BOARD_STEP_3:
                ped->movementSpeed = 12;
                break;
            case PED_STATE_PASSENGER_BOARD_STEP_4:
                ped->movementSpeed = 16;
                break;
            case PED_STATE_PASSENGER_BOARD_STEP_5:
                ped->movementSpeed = 18;
                break;
            }
            boardVehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            carInfo = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[boardVehicle->model_id]];
            newX = (carInfo->door[1].rpy - ped->movementSpeed) * g_SineTable[(boardVehicle->physics_state.angle + 256) & 0x3FF] + (carInfo->door[1].rpx + 2) * g_SineTable[boardVehicle->physics_state.angle & 0x3FF] + boardVehicle->physics_state.worldX;
            newY = (carInfo->door[1].rpy - ped->movementSpeed) * g_SineTable[((boardVehicle->physics_state.angle + 256) & 0x3FF) + 256] + (carInfo->door[1].rpx + 2) * g_SineTable[(boardVehicle->physics_state.angle & 0x3FF) + 256] + boardVehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            seatedInVehicle = 1;
            ped->physics.worldY = newY;
            ped->movementSpeed = 0;
            ++boardVehicle->physics_state.groundZ;
            ++ped->activeState;
        case PED_STATE_PASSENGER_BOARD_FINISH:
            if (Vehicle_SuppressFireStage(ped->targetVehicleHandle) == 1)
            {
                ped->activeState = PED_STATE_INACTIVE;
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                ped->ai_role = PED_AI_ROLE_PASSENGER;
                ped->driverActionMode = ACTION_MODE_NORMAL;
                ped->combatState = COMBAT_STATE_NONE;
                Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 1);
                if (!vehicle->scriptSpawned)
                    Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 5);
            }
            break;
        case PED_STATE_IDLE_STAND_WAIT:
            if (ped->movementSpeed)
                ped->activeState = PED_STATE_WALK_1;
            break;
        case PED_STATE_PROJECTILE_DEATH_BACKWARD_1:
        case PED_STATE_PROJECTILE_DEATH_BACKWARD_2:
        case PED_STATE_PROJECTILE_DEATH_BACKWARD_3:
            deathX = ped->physics.worldX - 6 * g_SineTable[ped->physics.angle & 0x3FF];
            deathY = ped->physics.worldY - 6 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            footprint = Collision_BuildBoundingMatrix(deathX, deathY, ped->physics.worldZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            pathClear = 1;
            for (i = 0; i < 3; i++)
            {
                if ((g_WorldGridTileMapArray[ped->physics.worldZ >> 22][footprint->corner_y[i] >> 22][footprint->corner_x[i] >> 22] & 0x70) == 0x50)
                {
                    pathClear = 0;
                    break;
                }
            }
            if (pathClear == 1)
            {
                if (((deathX ^ ped->physics.worldX) & 0xFF800000) || ((deathY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, deathX, deathY);
                }
                ped->physics.worldX = deathX;
                ped->physics.worldY = deathY;
                GlobalObject_SpawnAmbientEntity(
                    ped->physics.worldX,
                    deathY,
                    Map_GetTerrainHeightAt(ped->physics.worldX, deathY, ped->physics.worldZ) - 1,
                    77,
                    ped->entity_id);
            }
            ++ped->activeState;
            ped->movementSpeed = 0;
            break;
        case PED_STATE_PROJECTILE_DEATH_BACKWARD_FINISH:
            if (ped->healthPercent)
            {
                ScoreSystem_OnEntityDestroyed(ped, 1);
                ped->physics.groundZ += 2 * ped->entity_id;
                GlobalObject_SpawnAmbientEntity(
                    ped->physics.worldX,
                    ped->physics.worldY,
                    Map_GetTerrainHeightAt(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ) - 1,
                    63,
                    ped->entity_id);
                ped->ai_role = PED_AI_ROLE_DEAD;
                if (ped->persistenceTier != 1 && !ped->isImmuneToCulling)
                    RoadNetwork_TryRegisterPedToGarbageScavenger(ped->entity_id);
                ped->healthPercent = 0;
                ped->targetTileX = 0;
                ped->angularSteeringVelocity = 0;
                if (ped->isPlayerControlled == 1 && ped->targetVehicleHandle != -1)
                {
                    vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                    vehicle->currentDriverEntityHandle = -1;
                    if (vehicle->model_id == 4 && vehicle->scriptObjectType < 0)
                        vehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                }
                ped->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                if (ped->spriteRemap == 21 || ped->spriteRemap == 22)
                    AI_RemoveMemberFromGroup(ped);
            }
            break;
        case PED_STATE_PROJECTILE_DEATH_FORWARD_1:
        case PED_STATE_PROJECTILE_DEATH_FORWARD_2:
        case PED_STATE_PROJECTILE_DEATH_FORWARD_3:
        case PED_STATE_PROJECTILE_DEATH_FORWARD_4:
            deathX = ped->physics.worldX + 6 * g_SineTable[ped->physics.angle & 0x3FF];
            deathY = ped->physics.worldY + 6 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            footprint = Collision_BuildBoundingMatrix(deathX, deathY, ped->physics.worldZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            pathClear = 1;
            for (i = 0; i < 3; i++)
            {
                if ((g_WorldGridTileMapArray[ped->physics.worldZ >> 22][footprint->corner_y[i] >> 22][footprint->corner_x[i] >> 22] & 0x70) == 0x50)
                {
                    pathClear = 0;
                    break;
                }
            }
            if (pathClear == 1)
            {
                if (((deathX ^ ped->physics.worldX) & 0xFF800000) || ((deathY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, deathX, deathY);
                }
                ped->physics.worldX = deathX;
                ped->physics.worldY = deathY;
                GlobalObject_SpawnAmbientEntity(
                    ped->physics.worldX,
                    deathY,
                    Map_GetTerrainHeightAt(ped->physics.worldX, deathY, ped->physics.worldZ) - 1,
                    77,
                    ped->entity_id);
            }
            ped->movementSpeed = 0;
            ++ped->activeState;
            break;
        case PED_STATE_PROJECTILE_DEATH_FORWARD_FINISH:
            if (ped->healthPercent)
            {
                ScoreSystem_OnEntityDestroyed(ped, 1);
                ped->physics.groundZ += 2 * ped->entity_id;
                GlobalObject_SpawnAmbientEntity(
                    ped->physics.worldX,
                    ped->physics.worldY,
                    Map_GetTerrainHeightAt(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ) - 1,
                    63,
                    ped->entity_id);
                ped->ai_role = PED_AI_ROLE_DEAD;
                if (ped->persistenceTier != 1 && !ped->isImmuneToCulling)
                    RoadNetwork_TryRegisterPedToGarbageScavenger(ped->entity_id);
                ped->healthPercent = 0;
                ped->targetTileX = 0;
                ped->angularSteeringVelocity = 0;
                if (ped->isPlayerControlled == 1 && ped->targetVehicleHandle != -1)
                {
                    vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                    vehicle->currentDriverEntityHandle = -1;
                    if (vehicle->model_id == 4 && vehicle->scriptObjectType < 0)
                        vehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                }
                ped->activeState = PED_STATE_CORPSE_DISSOLVE_1;
                if (ped->spriteRemap == 21 || ped->spriteRemap == 22)
                    AI_RemoveMemberFromGroup(ped);
            }
            break;
        case PED_STATE_VEHICLE_PROXIMITY_DODGE:
            footprint = Collision_BuildBoundingMatrix(
                ped->physics.worldX,
                ped->physics.worldY,
                ped->physics.worldZ,
                4,
                4,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            if (SpatialGrid_QueryProximityArea(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, ped->entity_id))
            {
                stepX = ped->physics.worldX + 2 * g_SineTable[ped->physics.angle & 0x3FF];
                stepY = ped->physics.worldY + 2 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
                if (((stepX ^ ped->physics.worldX) & 0xFF800000) || ((stepY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, stepX, stepY);
                }
                ped->physics.worldX = stepX;
                ped->physics.worldY = stepY;
            }
            else
            {
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            }
            SetSpatialQueryMutexLockZero();
            break;
        case PED_STATE_EXIT_CAR_PASS_SLIDE_1:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            newX = (vehicle->door_rpy - 6) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            newY = (vehicle->door_rpy - 6) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            ped->physics.worldY = newY;
            ++ped->activeState;
            break;
        case PED_STATE_EXIT_CAR_PASS_SLIDE_2:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            newX = (vehicle->door_rpx - 2) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->door_rpy * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->physics_state.worldX;
            newY = (vehicle->door_rpx - 2) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->door_rpy * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            ped->physics.worldY = newY;
            ++ped->activeState;
            break;
        case PED_STATE_EXIT_CAR_PASS_SLIDE_3:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            newX = (vehicle->door_rpx - 4) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + (vehicle->door_rpy + 4) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + vehicle->physics_state.worldX;
            newY = (vehicle->door_rpy + 4) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 4) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            ped->physics.worldY = newY;
            ++ped->activeState;
            ped->physics.angle = (ped->physics.angle - 256) & 0x3FF;
            break;
        case PED_STATE_EXIT_CAR_PASS_SLIDE_4:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            newX = (vehicle->door_rpy + 4) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 6) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            newY = (vehicle->door_rpy + 4) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 6) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            ped->physics.worldY = newY;
            ++ped->activeState;
            break;
        case PED_STATE_EXIT_CAR_PASS_SLIDE_5:
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            newX = (vehicle->door_rpy + 4) * g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] + (vehicle->door_rpx - 8) * g_SineTable[vehicle->physics_state.angle & 0x3FF] + vehicle->physics_state.worldX;
            newY = (vehicle->door_rpy + 4) * g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] + (vehicle->door_rpx - 8) * g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] + vehicle->physics_state.worldY;
            if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
            {
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
            }
            ped->physics.worldX = newX;
            ped->physics.worldY = newY;
            ++ped->activeState;
            break;
        case PED_STATE_PASS_EXIT_END:
            ped->movementSpeed = 0;
            ped->activeState = PED_STATE_STAND_UP_COOLDOWN;
            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 15);
            Radio_UpdateIncidentVoiceLinkState(0, ped->targetVehicleHandle, 1, ped->entity_id);
            ped->angularSteeringVelocity = 0;
            if (ped->ai_role == PED_AI_ROLE_ARRESTED)
            {
                ped->targetTileX = -1;
                ped->hasArrivedAtWaypoint = 30;
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                vehicle->currentDriverEntityHandle = -1;
            }
            else
            {
                ped->ai_role = PED_AI_ROLE_WANDERER;
            }
            if (ped->targetVehicleHandle > -1)
            {
                vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
                if (vehicle->currentDriverEntityHandle == ped->entity_id)
                    vehicle->currentDriverEntityHandle = -1;
            }
            ped->targetVehicleHandle = -1;
            ped->combatState = COMBAT_STATE_NONE;
            vehicle->is_law_enforcement_lockable = 0;
            break;
        case PED_STATE_UNARMED_HIT_1:
        case PED_STATE_UNARMED_HIT_2:
        case PED_STATE_UNARMED_HIT_3:
        case PED_STATE_UNARMED_HIT_4:
        case PED_STATE_UNARMED_HIT_5:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_UNARMED_HIT_RECOVER:
            if (ped->isImmuneToCulling == 1)
            {
                ped->combatState = ped->previousCombatState;
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
                ped->movementSpeed = 0;
            }
            else
            {
                ped->combatState = COMBAT_STATE_NONE;
                ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            }
            break;
        case PED_STATE_CAR_HIT_SLIDE_1:
        case PED_STATE_CAR_HIT_SLIDE_2:
        case PED_STATE_CAR_HIT_SLIDE_3:
            canMove = 1;
            newX = ped->physics.worldX - 2 * g_SineTable[ped->physics.angle & 0x3FF];
            newY = ped->physics.worldY - 2 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            bounds = Collision_BuildBoundingMatrix(
                newX,
                newY,
                ped->physics.worldZ,
                8,
                8,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            for (i = 0; i < 3; i++)
            {
                if ((g_WorldGridTileMapArray[ped->physics.worldZ >> 22][bounds->corner_y[i] >> 22][bounds->corner_x[i] >> 22] & 0x70) == 0x50)
                {
                    hitWater = 1;
                    canMove = 0;
                    break;
                }
            }
            newX = ped->physics.worldX + 6 * g_SineTable[ped->physics.angle & 0x3FF];
            newY = ped->physics.worldY + 6 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
            bounds = Collision_BuildBoundingMatrix(
                newX,
                newY,
                ped->physics.worldZ,
                6,
                6,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            Collision_UpdateActiveAABB(bounds);
            if (Collision_TestFootprintAgainstWalls(bounds, 0) != -1)
            {
                canMove = 0;
            }
            else
            {
                bounds = Collision_BuildBoundingMatrix(
                    ped->physics.worldX,
                    ped->physics.worldY,
                    ped->physics.worldZ,
                    4,
                    4,
                    0,
                    10,
                    &g_ProcessOccupantCollision3DScratchpad);
                Collision_UpdateActiveAABB(bounds);
                if (Collision_TestFootprintAgainstWalls(bounds, 0) != -1)
                    canMove = 0;
            }
            if (!hitWater)
            {
                bounds = Collision_BuildBoundingMatrix(
                    ped->physics.worldX,
                    ped->physics.worldY,
                    ped->physics.worldZ,
                    8,
                    8,
                    0,
                    10,
                    &g_ProcessOccupantCollision3DScratchpad);
                Collision_UpdateActiveAABB(bounds);
            }
            if (Collision_CheckMapObjectIntersection(bounds, 1) != -1)
                canMove = 0;
            if (canMove == 1)
            {
                newX = ped->physics.worldX - 2 * g_SineTable[ped->physics.angle & 0x3FF];
                newY = ped->physics.worldY - 2 * g_SineTable[(ped->physics.angle & 0x3FF) + 256];
                if (((newX ^ ped->physics.worldX) & 0xFF800000) || ((newY ^ ped->physics.worldY) & 0xFF800000))
                {
                    Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, ped->entity_id, ped, &ped->physics, newX, newY);
                }
                ped->physics.worldX = newX;
                ped->physics.worldY = newY;
            }
            ped->movementSpeed = 0;
            ++ped->activeState;
            break;
        case PED_STATE_CAR_HIT_SLIDE_END:
            ped->targetTileX = 0;
            ped->angularSteeringVelocity = 0;
            ped->activeState = PED_STATE_STAND_UP_COOLDOWN;
            if (ped->ai_role == PED_AI_ROLE_UNKNOWN_15)
                ped->activeState = PED_STATE_UNKNOWN_E9;
            break;
        case PED_STATE_UNKNOWN_E9:
            ped->activeState = activeState + 1;
            ped->dwell_frame_timer = 0;
            PhysicsState_SetPaletteId(&g_PedEntityPool[ped->entity_id].physics, 0);
            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 27);
            break;
        case PED_STATE_UNKNOWN_EA:
            ped->activeState = activeState + 1;
            ++ped->dwell_frame_timer;
            break;
        case PED_STATE_UNKNOWN_EB:
            if (ped->dwell_frame_timer > 10)
                ped->activeState = activeState + 1;
            else
                ped->activeState = PED_STATE_UNKNOWN_EA;
            break;
        case PED_STATE_UNKNOWN_EC:
            ped->activeState = PED_STATE_UNKNOWN_ED;
            break;
        case PED_STATE_UNKNOWN_ED:
            ped->isActivelyFiring = 0;
            if (ped->healthPercent)
            {
                ScoreSystem_OnEntityDestroyed(ped, 3);
                if (ped->spriteRemap == 21 || ped->spriteRemap == 22)
                    AI_RemoveMemberFromGroup(ped);
                ped->ai_role = PED_AI_ROLE_DEAD;
                ped->healthPercent = 0;
                ped->physics.groundZ += ped->entity_id;
                ped->targetTileX = 0;
                ped->angularSteeringVelocity = 0;
            }
            break;
        case PED_STATE_UNKNOWN_EE:
        case PED_STATE_UNKNOWN_EF:
        case PED_STATE_UNKNOWN_F0:
            ped->activeState = activeState + 1;
            break;
        case PED_STATE_UNKNOWN_F1:
            ped->activeState = PED_STATE_IDLE_STAND_WAIT;
            break;
        }

        if (ped->activeState == PED_STATE_CORPSE_DISSOLVE_1
            || ped->activeState == PED_STATE_CORPSE_DISSOLVE_2
            || ped->activeState == PED_STATE_STAND_UP_COOLDOWN
            || !ped->healthPercent)
        {
            ped->physics.groundZ = ped->physics.worldZ;
            ped->physics.groundZ = ped->physics.worldZ + 2 * ped->entity_id;
            if (ped->spriteRemap == 37)
                ped->physics.groundZ = ped->physics.worldZ + 1;
        }
        else if (!seatedInVehicle && !((Map_GetTileMetaData(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ) >> 8) & 0x3F))
        {
            if ((ped->activeState >= PED_STATE_BIKE_MOUNT_1 && ped->activeState <= PED_STATE_BIKE_DISMOUNT_1)
                || ped->activeState == PED_STATE_CARJACKED_FALL_1
                || ped->activeState == PED_STATE_CARJACKED_FALL_2
                || ped->activeState == PED_STATE_CONVERTIBLE_SEATED
                || ped->activeState == PED_STATE_SEATED_DRIVER_7F
                || (ped->activeState >= PED_STATE_VEHICLE_DODGE_START && ped->activeState <= PED_STATE_DODGE_LOOP_1))
            {
                if (ped->activeState == PED_STATE_CONVERTIBLE_SEATED || ped->activeState == PED_STATE_SEATED_DRIVER_7F)
                    ped->physics.groundZ = Vehicle_GetFromId(ped->targetVehicleHandle)->physics_state.groundZ - 1;
            }
            else
            {
                ped->physics.groundZ = ped->physics.worldZ;
            }
        }
        if ((g_WorldGridTileMapArray[ped->physics.worldZ >> 22][ped->physics.worldY >> 22][ped->physics.worldX >> 22] & 0x80)
            && ped->activeState != PED_STATE_CONVERTIBLE_SEATED
            && ped->activeState != PED_STATE_SEATED_DRIVER_7F
            && !seatedInVehicle
            && ped->combatState != PED_BEHAVIOR_VEHICLE_DODGE
            && ped->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
            && ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
        {
            ped->physics.groundZ = ped->physics.worldZ - 0x400000;
        }
    }
    Driver_UpdateSpriteAnimation(ped);
}

// TODO: objdiff
//----- (00446C70) --------------------------------------------------------
void AI_AlertPedestriansToThreat(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t targetEntityHandle)
{
    SpatialGridLinkNode* i; // esi
    PedEntityStruct* pMasterEntity; // ebp
    int16_t activeState; // ax
    AiRole ai_role; // eax
    int32_t v6; // eax
    int32_t spriteRemap; // eax
    int32_t leaderEntityId; // ecx
    PedEntityStruct* v12; // ecx
    int16_t ownerEntityHandle; // dx
    PedEntityStruct* v14; // ecx
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v16; // eax

    for (i = Collision_GatherEntitiesInArea(worldX, worldY, worldZ, SPATIAL_TYPE_PED); i; i = i->pNextNode)
    {
        pMasterEntity = i->pEntityStruct.pMasterEntity;
        v6 = pMasterEntity->physics.worldZ;
        if (v6 >= worldZ - 0x200000 && worldZ + 0x200000 >= v6)
        {
            activeState = pMasterEntity->activeState;
            if ((activeState >= 1 && activeState < 17 || activeState == 136)
                && !pMasterEntity->isPlayerControlled
                && !pMasterEntity->persistenceTier
                && pMasterEntity->movementSpeed < 4
                && pMasterEntity->persistenceTier != 2
                && pMasterEntity->entity_id != targetEntityHandle)
            {
                ai_role = pMasterEntity->ai_role;
                if (ai_role != PED_AI_ROLE_FLEEING)
                {
                    if (pMasterEntity->healthPercent)
                    {
                        if (ai_role != PED_AI_ROLE_FOLLOW_TARGET && ai_role != PED_AI_ROLE_STATIONARY
                            || (spriteRemap = pMasterEntity->spriteRemap, spriteRemap == 21)
                            || spriteRemap == 56)
                        {
                            if (pMasterEntity->spriteRemap != 22)
                            {
                            pMasterEntity->ai_role = PED_AI_ROLE_FLEEING;
                            pMasterEntity->turnAngleDelta = 0;
                            pMasterEntity->targetTileX = 0;
                            pMasterEntity->movementSpeed = 4;
                            if (targetEntityHandle == -1)
                            {
                                pMasterEntity->sourceX = worldX;
                                pMasterEntity->sourceY = worldY;
                            }
                            pMasterEntity->ownerEntityHandle = targetEntityHandle;
                            }
                            if (pMasterEntity->spriteRemap == 22)
                            {
                                leaderEntityId = g_SocialGroupRegistry[pMasterEntity->companion_link_id].leaderPedHandle;
                                v12 = &g_PedEntityPool[leaderEntityId];
                                if (v12->healthPercent)
                                {
                                    pMasterEntity->targetTileX = 0;
                                    v12->ai_role = PED_AI_ROLE_FLEEING;
                                    v12->ownerEntityHandle = g_ActivePlayerPedHandle;
                                }
                                if (targetEntityHandle == -1)
                                {
                                    v12->sourceX = worldX;
                                    v12->sourceY = worldY;
                                    v12->ownerEntityHandle = -1;
                                }
                                pMasterEntity = &g_PedEntityPool[g_SocialGroupRegistry[pMasterEntity->companion_link_id].leaderPedHandle];
                            }
                            if (targetEntityHandle != -1)
                            {
                                ownerEntityHandle = pMasterEntity->ownerEntityHandle;
                                v14 = &g_PedEntityPool[ownerEntityHandle];
                                if (v14->ai_role == PED_AI_ROLE_DRIVER)
                                {
                                    targetVehicleHandle = v14->targetVehicleHandle;
                                    if (targetVehicleHandle < 0)
                                    {
                                        pMasterEntity->ownerEntityHandle = -1;
                                        pMasterEntity->ai_role = PED_AI_ROLE_WANDERER;
                                        pMasterEntity->combatState = COMBAT_STATE_NONE;
                                        pMasterEntity->movementSpeed = 1;
                                    }
                                    else
                                    {
                                        v16 = Vehicle_GetFromId(targetVehicleHandle);
                                        pMasterEntity->physics.angle = Math_Atan2_FixedPoint(
                                            pMasterEntity->physics.worldY - v16->physics_state.worldY,
                                            pMasterEntity->physics.worldX - v16->physics_state.worldX);
                                        pMasterEntity->movementSpeed = 4;
                                        Audio_PlayPedestrianTrafficReactionVocal(
                                            pMasterEntity->physics.worldX,
                                            pMasterEntity->physics.worldY,
                                            pMasterEntity->physics.worldZ);
                                    }
                                }
                                else
                                {
                                    if (targetEntityHandle == ownerEntityHandle)
                                        pMasterEntity->physics.angle = Math_Atan2_FixedPoint(
                                            pMasterEntity->physics.worldY - v14->physics.worldY,
                                            pMasterEntity->physics.worldX - v14->physics.worldX);
                                    Audio_PlayPedestrianPanicVocal(
                                        pMasterEntity->physics.worldX,
                                        pMasterEntity->physics.worldY,
                                        pMasterEntity->physics.worldZ);
                                    pMasterEntity->movementSpeed = 4;
                                }
                            }
                            switch (g_GlobalStuckAIEvadeTicks)
                            {
                            case 0:
                                Audio_PlaySpatialWorldSFX_IfInitialized(
                                    pMasterEntity->physics.worldX,
                                    pMasterEntity->physics.worldY,
                                    pMasterEntity->physics.worldZ,
                                    23);
                                break;
                            case 1:
                                Audio_PlaySpatialWorldSFX_IfInitialized(
                                    pMasterEntity->physics.worldX,
                                    pMasterEntity->physics.worldY,
                                    pMasterEntity->physics.worldZ,
                                    22);
                                break;
                            case 2:
                                Audio_PlaySpatialWorldSFX_IfInitialized(
                                    pMasterEntity->physics.worldX,
                                    pMasterEntity->physics.worldY,
                                    pMasterEntity->physics.worldZ,
                                    21);
                                break;
                            }
                        }
                        if (++g_GlobalStuckAIEvadeTicks > 2)
                            g_GlobalStuckAIEvadeTicks = 0;
                    }
                }
            }
        }
    }
    SetSpatialQueryMutexLockZero();
}

//----- (00446F80) --------------------------------------------------------
void Player_StartFiringWeapon(InteractionContext* a1)
{
    int16_t activeState; // ax
    PedEntityStruct* ped; // ecx

    if (a1->state == VINTERACTION_STATE_ON_FOOT)
    {
        ped = &g_PedEntityPool[(int16_t)a1->poolIdx];
        activeState = ped->activeState;
        if (activeState != PED_STATE_STAND_UP_COOLDOWN)
        {
            if (ped->healthPercent)
            {
                if (activeState != PED_STATE_VEHICLE_DODGE_START)
                    ped->isActivelyFiring = 1;
            }
        }
    }
    if (a1->state == VINTERACTION_STATE_DRIVING)
        g_PedEntityPool[Vehicle_GetFromId(a1->poolIdx)->currentDriverEntityHandle].isActivelyFiring = 1;
}

//----- (00446FF0) --------------------------------------------------------
void Player_StopFiringWeapon(InteractionContext* a1)
{
    if (a1->state == VINTERACTION_STATE_ON_FOOT)
        g_PedEntityPool[(int16_t)a1->poolIdx].isActivelyFiring = 0;
}

//----- (00447020) --------------------------------------------------------
void Pedestrian_ClearTargetsInSector(int sectorWorldX, int sectorWorldY, int sectorWorldZ)
{
    int16_t i; // di

    for (i = 0; i < 200; ++i)
    {
        if (((sectorWorldX ^ g_PedEntityPool[i].targetTileX) & 0xFFC00000) == 0
            && ((sectorWorldY ^ g_PedEntityPool[i].targetTileY) & 0xFFC00000) == 0)
        {
            g_PedEntityPool[i].targetTileX = 0;
            g_PedEntityPool[i].targetTileY = 0;
        }
    }
}

//----- (00447090) --------------------------------------------------------
void Ped_SetEquipedWeaponType(int16_t pedId, int32_t weaponId)
{
    g_PedEntityPool[pedId].equipped_weapon_type = weaponId;
}

//----- (004470B0) --------------------------------------------------------
void AI_ProcessFireWeapon(PedEntityStruct* param_1)
{
    int32_t equipped_weapon_type; // eax
    int16_t movementSpeed; // ax
    uint8_t isPlayerControlled; // cl
    int16_t v5; // ax

    equipped_weapon_type = param_1->equipped_weapon_type;
    if (equipped_weapon_type || param_1->combatState == PED_BEHAVIOR_UNARMED_ATTACK)
    {
        if (param_1->isActivelyFiring)
        {
            if (equipped_weapon_type)
            {
                if (param_1->attack_cooldown <= 0)
                {
                    AI_AlertPedestriansToThreat(
                        param_1->physics.worldX,
                        param_1->physics.worldY,
                        param_1->physics.worldZ,
                        param_1->entity_id);
                    if (param_1->activeState == PED_STATE_IDLE_STAND_WAIT)
                        param_1->activeState = PED_STATE_IDLE_COOLDOWN;
                    isPlayerControlled = param_1->isPlayerControlled;
                    param_1->dwell_frame_timer = 0;
                    if (isPlayerControlled != 1)
                        param_1->movementSpeed = 0;
                    switch (param_1->equipped_weapon_type)
                    {
                    case 0:
                        break;
                    case 1:
                        Audio_PlaySpatialSFX(param_1->physics.worldX, param_1->physics.worldY, param_1->physics.worldZ, 33);
                        Ped_ProcessBulletFire(param_1);
                        break;
                    case 2:
                        Audio_PlaySpatialSFX(param_1->physics.worldX, param_1->physics.worldY, param_1->physics.worldZ, 34);
                        Weapon_FireMachineGun(param_1);
                        ++param_1->burst_fire_counter;
                        break;
                    case 3:
                        Audio_PlaySpatialSFX(param_1->physics.worldX, param_1->physics.worldY, param_1->physics.worldZ, 36);
                        Weapon_FireRocketProjectile(param_1);
                        break;
                    case 4:
                        Audio_PlaySpatialSFX(param_1->physics.worldX, param_1->physics.worldY, param_1->physics.worldZ, 35);
                        Weapon_FireFlameEmitter(param_1);
                        break;
                    default:
                        sys_FatalEngineError(ERR_INVALID_CASE, 344, param_1->equipped_weapon_type);
                    }
                    v5 = Player_FindWithPedHandle(param_1->entity_id);
                    if (v5 != -1)
                        Player_ProcessAmmoConsumption(v5);
                }
            }
        }
    }
    else
    {
        movementSpeed = param_1->movementSpeed;
        if (!movementSpeed)
        {
            param_1->activeState = PED_STATE_UNARMED_HIT_1;
        }
        if (movementSpeed >= 0)
            param_1->combatState = PED_BEHAVIOR_UNARMED_ATTACK;
    }
}

//----- (00447250) --------------------------------------------------------
int16_t Entity_IsVisibleToAnyPlayer(PedEntityStruct* entity)
{
    int16_t playerId;
    int32_t id;
    int16_t visible;
    int32_t tileX;
    MapRect* bounds;
    int32_t tileY;

    visible = 0;
    tileX = entity->physics.worldX >> 16;
    tileY = entity->physics.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        id = playerId;
        bounds = Player_GetViewBoundsPtr(id);
        if (bounds->min_x <= tileX
            && bounds->min_y <= tileY
            && bounds->max_x >= tileX
            && bounds->max_y >= tileY
            && tileX >= 0x10
            && tileY >= 0x10
            && tileX <= 0x3FF0
            && tileY <= 0x3FF0)
        {
            visible = 1;
            break;
        }
        playerId = PlayerList_GetNextId(id);
    }
    if (entity->physics.worldX <= 0x100000
        || entity->physics.worldY <= 0x100000
        || entity->physics.worldX >= 0x3FF00000
        || entity->physics.worldY >= 0x3FF00000)
    {
        visible = 0;
    }
    return visible;
}

//----- (00447320) --------------------------------------------------------
int16_t Entity_CheckCameraVisibility(PedEntityStruct* ped)
{
    int16_t visible;
    uint8_t immune;
    MapRect* bounds;
    int16_t playerId;
    int32_t id;
    int32_t tileX;
    int32_t tileY;
    int16_t counter;

    visible = 0;
    tileX = ped->physics.worldX >> 16;
    tileY = ped->physics.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        id = playerId;
        bounds = Player_GetViewBoundsPtr(id);
        if (bounds->min_x <= tileX
            && bounds->min_y <= tileY
            && bounds->max_x >= tileX
            && bounds->max_y >= tileY
            && tileX >= 0x10
            && tileY >= 0x10
            && tileX <= 0x3FF0
            && tileY <= 0x3FF0)
        {
            visible = 1;
            break;
        }
        playerId = PlayerList_GetNextId(id);
    }
    immune = ped->isImmuneToCulling;
    if (immune == 1)
        visible = 1;
    if (visible == 0)
    {
        counter = ped->offscreenFrameCounter + 1;
        ped->offscreenFrameCounter = counter;
        if (counter < 30 || immune == 1)
            visible = 1;
    }
    else
    {
        ped->offscreenFrameCounter = 0;
    }
    if (ped->physics.worldX <= 0x100000
        || ped->physics.worldY <= 0x100000
        || ped->physics.worldX >= 0x3FF00000
        || ped->physics.worldY >= 0x3FF00000)
        visible = 0;
    return visible;
}

//----- (00447430) --------------------------------------------------------
int16_t Level_IsGridPointWithinPlayerStreamingRadius(int32_t targetGridX, int32_t targetGridY)
{
    int16_t inRange;
    int16_t playerId;
    int32_t id;
    MapRect* bounds;

    inRange = 0;
    targetGridX >>= 16;
    targetGridY >>= 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        id = playerId;
        bounds = Player_GetViewBoundsPtr(id);
        if (bounds->min_x - 320 <= targetGridX
            && bounds->min_y - 320 <= targetGridY
            && bounds->max_x + 320 >= targetGridX
            && bounds->max_y + 320 >= targetGridY
            && targetGridX >= 0x10
            && targetGridY >= 0x10
            && targetGridX <= 0x3FF0
            && targetGridY <= 0x3FF0)
        {
            inRange = 1;
            break;
        }
        playerId = PlayerList_GetNextId(id);
    }
    return inRange;
}

/* Unused inline copy of the view-range test; kept because removing it shifts MSVC 4.2
   TU state (loses Ped_TrySpawnAmbientEntity). */
static __inline int16_t Ped_CheckSimulationRangeInline(PedEntityStruct* ped)
{
    int32_t cachedWorldY; // ebp
    int32_t viewX; // ebx
    int16_t player; // ax
    int32_t viewY; // ebp
    int32_t playerId; // esi
    MapRect* bounds; // eax
    int16_t withinRange; // [esp+12h] [ebp-2h]

    withinRange = 0;
    viewX = ped->physics.worldX >> 16;
    cachedWorldY = ped->physics.worldY;
    player = PlayerList_GetFirstId();
    viewY = cachedWorldY >> 16;
    if (player >= 0)
    {
        while (1)
        {
            playerId = player;
            bounds = Player_GetViewBoundsPtr(player);
            if (bounds->min_x - 320 <= viewX
                && bounds->min_y - 320 <= viewY
                && bounds->max_x + 320 >= viewX
                && bounds->max_y + 320 >= viewY
                && viewX >= 0x10
                && viewY >= 0x10
                && viewX <= 0x3FF0
                && viewY <= 0x3FF0)
            {
                break;
            }
            player = PlayerList_GetNextId(playerId);
            if (player < 0)
                goto CHECK_WORLD_BOUNDS;
        }
        withinRange = 1;
    }
CHECK_WORLD_BOUNDS:
    if (ped->physics.worldX <= 0x100000
        || ped->physics.worldY <= 0x100000
        || ped->physics.worldX >= 0x3FF00000
        || ped->physics.worldY >= 0x3FF00000)
        withinRange = 0;
    return withinRange;
}

//----- (004474D0) --------------------------------------------------------
int16_t Pedestrian_IsWithinSimulationRange(PedEntityStruct* entity)
{
    int16_t playerId;
    int32_t id;
    int16_t visible;
    int32_t tileX;
    MapRect* bounds;
    int32_t tileY;

    visible = 0;
    tileX = entity->physics.worldX >> 16;
    tileY = entity->physics.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        id = playerId;
        bounds = Player_GetViewBoundsPtr(id);
        if (bounds->min_x - 320 <= tileX
            && bounds->min_y - 320 <= tileY
            && bounds->max_x + 320 >= tileX
            && bounds->max_y + 320 >= tileY
            && tileX >= 0x10
            && tileY >= 0x10
            && tileX <= 0x3FF0
            && tileY <= 0x3FF0)
        {
            visible = 1;
            break;
        }
        playerId = PlayerList_GetNextId(id);
    }
    if (entity->physics.worldX <= 0x100000
        || entity->physics.worldY <= 0x100000
        || entity->physics.worldX >= 0x3FF00000
        || entity->physics.worldY >= 0x3FF00000)
    {
        visible = 0;
    }
    return visible;
}

//----- (004475B0) -------------------------------------------------------- 100%
void Ped_TrySpawnAmbientEntity(int16_t forcedPoolSlotIdx)
{
    PedEntityStruct* v3; // edi
    int16_t slot; // si
    int16_t v2; // bx
    AiRole ai_role; // ecx
    PedEntityStruct* v5; // ebp
    int16_t LastVehiclePoolIndex; // ax
    VehicleEntityMaster* v7; // eax
    int16_t angle; // ax
    int16_t v9; // ax
    char v12; // cl
    int pixelX; // eax
    int pixelY; // ebp
    //int TerrainHeightAt; // eax
    uint16_t v21; // bl
    int16_t FirstId; // ax
    MapRect* v24; // eax
    char followerIdx; // bl
    int16_t minX; // [esp+10h] [ebp-10h]
    int16_t v38; // [esp+10h] [ebp-10h]
    int16_t maxX; // [esp+12h] [ebp-Eh]
    MapRect* ViewBoundsPtr; // [esp+14h] [ebp-Ch]
    int16_t maxY; // [esp+14h] [ebp-Ch]
    int pedX; // [esp+14h] [ebp-Ch]
    SpatialGridLinkNode* SpatialGridNeighbors; // [esp+18h] [ebp-8h] BYREF
    int pedY; // [esp+1Ch] [ebp-4h]
    int16_t minY;

    slot = forcedPoolSlotIdx;
    v2 = 0;
    v3 = 0;
    if (forcedPoolSlotIdx == -1)
    {
        slot = 0;
        while (1)
        {
            v3 = &g_PedEntityPool[slot];
            if (v3->activeState == PED_STATE_INACTIVE)
            {
                ai_role = v3->ai_role;
                if (ai_role != PED_AI_ROLE_DRIVER
                    && ai_role != (PED_AI_ROLE_PASSENGER)
                    && v3->isImmuneToCulling != 1
                    && ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
                    && ai_role != (PED_AI_ROLE_DEAD))
                {
                    break;
                }
            }
            if (++slot >= 200)
                goto LABEL_12;
        }
    }
LABEL_12:
    if (slot == 200)
        return;

    g_AmbientSpawnTargetPlayerId = NetPlayer_GetNextActiveIndexIfUsingDp(g_AmbientSpawnTargetPlayerId);
    ViewBoundsPtr = Player_GetViewBoundsPtr(g_AmbientSpawnTargetPlayerId);
    v5 = &g_PedEntityPool[Player_GetPedHandle(g_AmbientSpawnTargetPlayerId)];

    minX = ViewBoundsPtr->min_x - 64;
    maxX = ViewBoundsPtr->max_x + 64;
    minY = ViewBoundsPtr->min_y - 64;
    maxY = ViewBoundsPtr->max_y + 64;

    v3->physics.worldZ = v5->physics.worldZ;

    if (Player_GetLastVehicleInteractionState(g_AmbientSpawnTargetPlayerId) == VINTERACTION_STATE_DRIVING)
    {
        LastVehiclePoolIndex = Player_GetLastVehiclePoolIndex(g_AmbientSpawnTargetPlayerId);
        v7 = Vehicle_GetFromId(LastVehiclePoolIndex);
        if (v5->ai_role == PED_AI_ROLE_DRIVER)
        {
            v5->physics.angle = v7->physics_state.angle;
            v5->physics.worldZ = v7->physics_state.worldZ;
        }
    }

    angle = v5->physics.angle;
    if ((angle < 128 && angle >= 0) || angle >= 896)
    {
        v9 = 2;
    }
    else if (angle < 128 || angle >= 384)
    {
        if (angle >= 896 || angle < 640)
            v9 = 3;
        else
            v9 = 0;
    }
    else
    {
        v9 = 1;
    }
    if (!v5->movementSpeed)
    {
        v9 = g_AmbientSpawnDirectionState++;
        if (g_AmbientSpawnDirectionState > 3)
            g_AmbientSpawnDirectionState = 0;
    }
    if (++g_SpawnAngleFrameDivider > 9)
        g_SpawnAngleFrameDivider = 0;
    switch (v9)
    {
    case 0:
        v3->physics.worldX = minX << 16;
        v3->physics.worldY = (minY + (maxY - minY) * Math_GetRandomShort() / 0x7FFF) << 16;
        if (g_SpawnAngleFrameDivider > 7)
            v3->physics.angle = 768;
        else
            v3->physics.angle = 256;
        goto LABEL_44;
    case 1:
        v3->physics.worldX = maxX << 16;
        v3->physics.worldY = (minY + (maxY - minY) * Math_GetRandomShort() / 0x7FFF) << 16;
        if (g_SpawnAngleFrameDivider > 7)
            v3->physics.angle = 256;
        else
            v3->physics.angle = 768;
        goto LABEL_44;
    case 2:
        v3->physics.worldY = maxY << 16;
        v3->physics.worldX = (minX + (maxX - minX) * Math_GetRandomShort() / 0x7FFF) << 16;
        v12 = g_SpawnAngleFrameDivider;
        v3->physics.angle = 0;
        if (v12 > 7)
            goto LABEL_44;
    LABEL_43:
        v3->physics.angle = 512;
        goto LABEL_44;
    }
    v3->physics.worldY = minY << 16;
    v3->physics.worldX = (minX + (maxX - minX) * Math_GetRandomShort() / 0x7FFF) << 16;
    if (g_SpawnAngleFrameDivider > 7)
        goto LABEL_43;
    v3->physics.angle = 0;

LABEL_44:
    g_PedEntityPool[slot].physics.worldX >>= 22;
    g_PedEntityPool[slot].physics.worldY >>= 22;
    g_PedEntityPool[slot].physics.worldX <<= 22;
    g_PedEntityPool[slot].physics.worldY <<= 22;
    g_PedEntityPool[slot].physics.worldX >>= 16;
    g_PedEntityPool[slot].physics.worldY >>= 16;
    g_PedEntityPool[slot].physics.worldX += g_AmbientSpawnOffset;
    g_PedEntityPool[slot].physics.worldY += g_AmbientSpawnOffset;

    g_PedEntityPool[slot].physics.worldX <<= 16;
    g_PedEntityPool[slot].physics.worldY <<= 16;

    pixelY = (g_PedEntityPool[slot].physics.worldY >> 16);
    pixelX = (g_PedEntityPool[slot].physics.worldX >> 16);

    ++g_AmbientSpawnOffset;

    if (g_AmbientSpawnOffset > 48)
        g_AmbientSpawnOffset = 16;

    SpatialGridNeighbors = 0;
    if (pixelX <= 16 || pixelY <= 16 || pixelY > 16368 || pixelX > 16368)
    {
    LABEL_62:
        SpatialGridNeighbors = (SpatialGridLinkNode*)&SpatialGridNeighbors;
    LABEL_63:
        if (!SpatialGridNeighbors && v2 == 3)
        {
            SpatialGridNeighbors = Collision_QuerySpatialGridNeighbors(
                g_PedEntityPool[slot].physics.worldX,
                g_PedEntityPool[slot].physics.worldY,
                g_PedEntityPool[slot].physics.worldZ,
                SPATIAL_QUERY_ANY,
                1);

            if (!SpatialGridNeighbors)
            {
                ++g_ActiveGlobalEntityCount;
                MasterEntity_Initialize(slot);

                g_PedEntityPool[slot].activeState = PED_STATE_WALK_1;
                g_PedEntityPool[slot].likelyFactionId = 0;

                g_PedEntityPool[slot].paletteId = g_PedMasterPalettePool[g_PedPaletteLookup[g_PedPaletteSelectionSeed]];

                if (++g_PedPaletteSelectionSeed >= 22)
                    g_PedPaletteSelectionSeed = 0;

                PhysicsState_SetPaletteId(&g_PedEntityPool[slot].physics, g_PedEntityPool[slot].paletteId);

                followerIdx = 0;

                g_PedEntityPool[slot].offscreenFrameCounter = 0;
                Driver_UpdateSpriteAnimation(&g_PedEntityPool[slot]);
                g_PedEntityPool[slot].movementSpeed = 1;
                g_PedEntityPool[slot].healthPercent = 100;
                ++g_ActivePedestrianCount;
                g_PedEntityPool[slot].equipped_weapon_type = 0;
                g_PedEntityPool[slot].persistenceTier = 0;

                if (g_ActiveGlobalEntityCount != 100 || g_ActiveSocialGroupCount)
                {
                    g_PedEntityPool[slot].spriteRemap = 25;
                    g_PedEntityPool[slot].ai_role = PED_AI_ROLE_WANDERER;
                    g_PedEntityPool[slot].driverActionMode = ACTION_MODE_NORMAL;
                    g_PedEntityPool[slot].combatState = COMBAT_STATE_NONE;
                    g_PedEntityPool[slot].behaviorTimer = 0;
                }
                else
                {
                    g_PedEntityPool[slot].spriteRemap = 21;
                    g_PedEntityPool[slot].ai_role = PED_AI_ROLE_WANDERER;
                    g_PedEntityPool[slot].driverActionMode = ACTION_MODE_NORMAL;
                    g_PedEntityPool[slot].combatState = COMBAT_STATE_NONE;
                    g_PedEntityPool[slot].behaviorTimer = 0;
                    g_PedEntityPool[slot].likelyFactionId = 0;
                    g_PedEntityPool[slot].paletteId = g_PedMasterPalettePool[143];

                    Driver_UpdateSpriteAnimation(&g_PedEntityPool[slot]);
                    PhysicsState_SetPaletteId(&g_PedEntityPool[slot].physics, g_PedEntityPool[slot].paletteId);

                    g_PedChainLinkerLastPedId = g_PedEntityPool[slot].entity_id;
                    g_PedEntityPool[slot].groupSlotIndex = 0;
                    g_PedEntityPool[slot].companion_link_id = g_ActiveSocialGroupCount;
                    g_SocialGroupRegistry[g_ActiveSocialGroupCount].leaderPedHandle = g_PedChainLinkerLastPedId;
                    g_SocialGroupRegistry[g_ActiveSocialGroupCount].member_handles[0] = g_PedChainLinkerLastPedId;
                    g_SocialGroupRegistry[g_ActiveSocialGroupCount].activeMemberCount = 1;

                    do
                    {
                        Ped_SpawnEntityDirect(
                            g_PedEntityPool[slot].physics.worldX + (followerIdx * 4 - 16),
                            g_PedEntityPool[slot].physics.worldY + (followerIdx * 4 - 16),
                            g_PedEntityPool[slot].physics.worldZ,
                            1,
                            g_PedEntityPool[slot].physics.angle,
                            1,
                            22);
                        followerIdx++;
                    } while (followerIdx < 6);

                    g_PlayerActiveFlag = 1;
                    ++g_ActiveSocialGroupCount;
                }
                Trigger_CancelRoadblockPursuit(g_PedEntityPool[slot].entity_id);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_PED,
                    slot,
                    &g_PedEntityPool[slot],
                    &g_PedEntityPool[slot].physics,
                    g_PedEntityPool[slot].physics.worldX,
                    g_PedEntityPool[slot].physics.worldY);
                g_SpawnSuccessFlag = 1;
            }
            SetSpatialQueryMutexLockZero();
        }
        return;
    }

    g_PedEntityPool[slot].physics.worldZ = Map_GetTerrainHeightAt(
        g_PedEntityPool[slot].physics.worldX,
        g_PedEntityPool[slot].physics.worldY,
        g_PedEntityPool[slot].physics.worldZ) - 0x10000;

    v21 = g_WorldGridTileMapArray
        [g_PedEntityPool[slot].physics.worldZ >> 22]
        [g_PedEntityPool[slot].physics.worldY >> 22]
        [g_PedEntityPool[slot].physics.worldX >> 22];

    if (v21 & 0x80)
        SpatialGridNeighbors = (SpatialGridLinkNode*)&SpatialGridNeighbors;

    v2 = (v21 & 0x70) >> 4;

    if (!SpatialGridNeighbors)
    {
        pedX = g_PedEntityPool[slot].physics.worldX >> 16;
        v38 = 1;
        pedY = g_PedEntityPool[slot].physics.worldY >> 16;
        FirstId = PlayerList_GetFirstId();
        if (FirstId >= 0)
        {
            while (1)
            {
                v24 = Player_GetViewBoundsPtr(FirstId);
                if (v24->min_x - 64 <= pedX && v24->min_y - 64 <= pedY && v24->max_x + 64 >= pedX && v24->max_y + 64 >= pedY)
                    break;
                FirstId = PlayerList_GetNextId(FirstId);
                if (FirstId < 0)
                    goto LABEL_61;
            }
            v38 = 0;
        }
    LABEL_61:
        if (v38 == 1)
            goto LABEL_63;
        goto LABEL_62;
    }
}

//----- (00447D40) --------------------------------------------------------
int16_t Ped_SpawnEntityDirect(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t movementSpeed,
    int16_t angle,
    int16_t activeAnimationId,
    int16_t spawnChain)
{
    int16_t result;
    AiRole role;
    int16_t i;
    PedEntityStruct* ped;
    int32_t z;
    int32_t memberCount;

    i = 0;
    result = -1;
    do
    {
        if (g_PedEntityPool[i].activeState == PED_STATE_INACTIVE)
        {
            role = g_PedEntityPool[i].ai_role;
            if (role != PED_AI_ROLE_DRIVER
                && g_PedEntityPool[i].isImmuneToCulling != 1
                && role != (PED_AI_ROLE_DEAD)
                && role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
            {
                break;
            }
        }
        i++;
    } while (i < 200);
    if (i != 200)
    {
        ped = &g_PedEntityPool[i];
        MasterEntity_Initialize(i);
        ped->healthPercent = 0;
        ped->spriteRemap = 25;
        ped->physics.worldX = worldX;
        ped->physics.worldY = worldY;
        ped->physics.angle = angle;
        z = (worldZ & 0xFFC00000) + 0x3F0000;
        ped->physics.worldZ = z;
        if (z > 0x13F0000)
            ped->physics.worldZ = 0x13F0000;
        ped->activeState = activeAnimationId;
        Driver_UpdateSpriteAnimation(ped);
        ped->movementSpeed = movementSpeed;
        g_PedEntityPool[i].killerPedHandle = -1;
        ++g_ActivePedestrianCount;
        if (ped->activeState == PED_STATE_CORPSE_DISSOLVE_1)
            ped->healthPercent = 0;
        else
            ped->healthPercent = 100;
        ped->persistenceTier = 0;
        result = i;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            i,
            ped,
            &g_PedEntityPool[i].physics,
            g_PedEntityPool[i].physics.worldX,
            g_PedEntityPool[i].physics.worldY);
        if (spawnChain == 22)
        {
            ped->ownerEntityHandle = g_PedChainLinkerLastPedId;
            ped->spriteRemap = 22;
            ped->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
            ped->driverActionMode = ACTION_MODE_NORMAL;
            ped->combatState = COMBAT_STATE_NONE;
            ped->behaviorTimer = 0;
            g_PedChainLinkerLastPedId = ped->entity_id;
            ped->groupSlotIndex = g_SocialGroupRegistry[g_ActiveSocialGroupCount].activeMemberCount;
            ped->companion_link_id = g_ActiveSocialGroupCount;
            memberCount = g_SocialGroupRegistry[g_ActiveSocialGroupCount].activeMemberCount;
            g_SocialGroupRegistry[g_ActiveSocialGroupCount].member_handles[memberCount] = ped->entity_id;
            ++g_SocialGroupRegistry[g_ActiveSocialGroupCount].activeMemberCount;
            g_PedEntityPool[i].likelyFactionId = 0;
            g_PedEntityPool[i].paletteId = g_PedMasterPalettePool[143];
            Driver_UpdateSpriteAnimation(ped);
            PhysicsState_SetPaletteId(&g_PedEntityPool[i].physics, g_PedEntityPool[i].paletteId);
            return result;
        }
        ped->spriteRemap = 25;
        ped->ownerEntityHandle = -1;
        ped->ai_role = PED_AI_ROLE_WANDERER;
        ped->driverActionMode = ACTION_MODE_NORMAL;
        ped->combatState = COMBAT_STATE_NONE;
        ped->behaviorTimer = 0;
    }
    return result;
}

//----- (00447F70) --------------------------------------------------------
void Pedestrian_SpawnWorldInstance(int32_t spawnX, int32_t spawnY, uint32_t spawnZ, int16_t angle, int16_t entityId)
{
    int32_t z;
    PedEntityStruct* ped;

    if (g_PedEntityPool[entityId].activeState == PED_STATE_INACTIVE)
    {
        MasterEntity_Initialize(entityId);
        g_PedEntityPool[entityId].physics.worldX = spawnX;
        g_PedEntityPool[entityId].physics.worldY = spawnY;
        g_PedEntityPool[entityId].physics.angle = angle;
        z = (spawnZ & 0xFFC00000) + 0x3F0000;
        g_PedEntityPool[entityId].physics.worldZ = z;
        if (z > 0x13F0000)
            g_PedEntityPool[entityId].physics.worldZ = 0x13F0000;
        g_PedEntityPool[entityId].activeState = PED_STATE_WALK_1;
        ped = &g_PedEntityPool[entityId];
        Driver_UpdateSpriteAnimation(ped);
        g_PedEntityPool[entityId].movementSpeed = 0;
        ++g_ActivePedestrianCount;
        g_PedEntityPool[entityId].killerPedHandle = -1;
        g_PedEntityPool[entityId].drivingVehicleId = -1;
        g_PedEntityPool[entityId].healthPercent = 100;
        g_PedEntityPool[entityId].dwell_frame_timer = 0;
        g_PedEntityPool[entityId].tickCounter = 0;
        g_PedEntityPool[entityId].offscreenFrameCounter = 0;
        g_PedEntityPool[entityId].persistenceTier = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            entityId,
            ped,
            &g_PedEntityPool[entityId].physics,
            g_PedEntityPool[entityId].physics.worldX,
            g_PedEntityPool[entityId].physics.worldY);
    }
}

//----- (00448070) --------------------------------------------------------
int16_t PedPool_SpawnReservedLawEnforcement(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t movementSpeed,
    int16_t headingAngle,
    int16_t attachmentType,
    int16_t parentVehicleId,
    int16_t renderOffsetY,
    int16_t renderOffsetX)
{
    int16_t i;
    int16_t result;
    uint8_t palette;
    PedEntityStruct* ped;
    RenderState* phys;

    result = -1;
    for (i = 600; i < 620; i++)
    {
        if (g_PedEntityPool[i].activeState == PED_STATE_INACTIVE
            && g_PedEntityPool[i].ai_role != PED_AI_ROLE_DRIVER
            && g_PedEntityPool[i].isImmuneToCulling != 1
            && g_PedEntityPool[i].ai_role != (PED_AI_ROLE_DEAD)
            && g_PedEntityPool[i].ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            break;
        }
    }
    if (i != 620)
    {
        MasterEntity_Initialize(i);
        phys = &g_PedEntityPool[i].physics;
        ped = &g_PedEntityPool[i];
        phys->worldX = worldX;
        g_PedEntityPool[i].physics.worldY = worldY;
        g_PedEntityPool[i].physics.angle = headingAngle;
        g_PedEntityPool[i].physics.worldZ = worldZ;
        if (worldZ > 0x13F0000)
            g_PedEntityPool[i].physics.worldZ = 0x13F0000;
        if (g_PedEntityPool[i].physics.worldZ <= 0x10000)
            g_PedEntityPool[i].physics.worldZ = 0x10000;
        g_PedEntityPool[i].physics.groundZ = worldZ - 1;
        g_PedEntityPool[i].activeState = PED_STATE_WALK_1;
        Driver_UpdateSpriteAnimation(ped);
        palette = g_PedMasterPalettePool[148];
        g_PedEntityPool[i].likelyFactionId = 1;
        g_PedEntityPool[i].paletteId = palette;
        PhysicsState_SetPaletteId(phys, palette);
        g_PedEntityPool[i].movementSpeed = movementSpeed;
        g_PedEntityPool[i].attachmentType = attachmentType;
        g_PedEntityPool[i].parentVehicleId = parentVehicleId;
        g_PedEntityPool[i].healthPercent = 100;
        g_PedEntityPool[i].renderOffsetY = renderOffsetY;
        ++g_ActivePedestrianCount;
        g_PedEntityPool[i].targetVehicleHandle = -1;
        g_PedEntityPool[i].renderOffsetX = renderOffsetX;
        g_PedEntityPool[i].persistenceTier = 2;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            i,
            ped,
            phys,
            phys->worldX,
            g_PedEntityPool[i].physics.worldY);
        result = i;
    }
    return result;
}

//----- (00448210) --------------------------------------------------------
int16_t Ped_CreateTrainInstance(
    int32_t posX,
    int32_t posY,
    int32_t posZ,
    int16_t subtypeWeight,
    int16_t headingAngle,
    int16_t initialAiState)
{
    int16_t i;
    int16_t result;
    uint8_t palette;
    PedEntityStruct* ped;
    RenderState* phys;

    result = -1;
    for (i = 0; i < 200; i++)
    {
        if (g_PedEntityPool[i].activeState == PED_STATE_INACTIVE
            && g_PedEntityPool[i].ai_role != PED_AI_ROLE_DRIVER
            && g_PedEntityPool[i].isImmuneToCulling != 1
            && g_PedEntityPool[i].ai_role != (PED_AI_ROLE_DEAD)
            && g_PedEntityPool[i].ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            break;
        }
    }
    if (i != 200)
    {
        ped = &g_PedEntityPool[i];
        MasterEntity_Initialize(i);
        g_PedEntityPool[i].likelyFactionId = 0;
        palette = g_PedMasterPalettePool[g_PedPaletteLookup[g_PedPaletteSelectionSeed]];
        g_PedEntityPool[i].paletteId = palette;
        if (++g_PedPaletteSelectionSeed >= 22)
            g_PedPaletteSelectionSeed = 0;
        phys = &g_PedEntityPool[i].physics;
        PhysicsState_SetPaletteId(phys, palette);
        phys->worldX = posX;
        g_PedEntityPool[i].physics.worldY = posY;
        g_PedEntityPool[i].movementSpeed = 4;
        ped->healthPercent = 100;
        g_PedEntityPool[i].physics.angle = headingAngle;
        g_PedEntityPool[i].physics.worldZ = posZ;
        g_PedEntityPool[i].activeState = initialAiState;
        Driver_UpdateSpriteAnimation(ped);
        g_PedEntityPool[i].movementSpeed = subtypeWeight;
        g_PedEntityPool[i].behaviorTimer = 20;
        g_PedEntityPool[i].offscreenFrameCounter = 0;
        ++g_ActivePedestrianCount;
        g_PedEntityPool[i].persistenceTier = 0;
        g_PedEntityPool[i].ai_role = PED_AI_ROLE_UNKNOWN_16;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            i,
            ped,
            phys,
            phys->worldX,
            g_PedEntityPool[i].physics.worldY);
        result = i;
    }
    return result;
}

//----- (00448390) --------------------------------------------------------
int16_t Ped_SpawnPassenger(int worldX, int worldY, int worldZ, int32_t headingAngle)
{
    return Ped_CreateTrainInstance(worldX, worldY, worldZ, 2, headingAngle, 65) != -1;
}

//----- (004483C0) --------------------------------------------------------
int16_t Pedestrian_SpawnTransitPassenger(
    int16_t pedPoolIdx,
    int spawnX,
    int spawnY,
    int spawnZ,
    int16_t spawnAngle,
    int waypointX,
    int waypointY)
{
    PedEntityStruct* v7; // esi

    v7 = &g_PedEntityPool[pedPoolIdx];
    v7->physics.worldX = spawnX;
    v7->physics.worldY = spawnY;
    v7->physics.worldZ = spawnZ;
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_PED,
        pedPoolIdx,
        v7,
        &g_PedEntityPool[pedPoolIdx].physics,
        g_PedEntityPool[pedPoolIdx].physics.worldX,
        g_PedEntityPool[pedPoolIdx].physics.worldY);
    v7->physics.angle = spawnAngle;
    Pedestrian_RequestMovementToWaypoint(v7, waypointX, waypointY, spawnAngle, 57);
    v7->movement_input_intent = 1;
    v7->ai_role = PED_AI_ROLE_UNKNOWN_16;
    return 1;
}
//----- (00448460) --------------------------------------------------------
int32_t Map_GetTerrainHeightAt(int32_t mapX, int32_t mapY, int32_t mapZ)
{
    uint8_t tileX;
    uint8_t tileY;
    uint8_t tileZ;
    uint8_t tile;
    int32_t slopeType;
    int32_t metadata;
    int32_t offsetX;
    int32_t offsetY;
    int32_t height;
    int32_t result;

    tileX = mapX >> 22;
    tileY = mapY >> 22;
    tileZ = mapZ >> 22;
    switch ((uint8_t)(mapZ >> 22))
    {
    case 0:
        if (g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0x70)
            break;
        tileZ++;
    case 1:
        if (g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0x70)
            break;
        tileZ++;
    case 2:
        if (g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0x70)
            break;
        tileZ++;
    case 3:
        if (g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0x70)
            break;
        tileZ++;
    case 4:
        if (g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0x70)
            break;
        tileZ++;
    }
    if (tileZ > 4)
        tileZ = 4;
    tile = g_WorldGridTileMapArray[tileZ][tileY][tileX];
    if (tile & 0x80)
    {
        height = 0;
        metadata = Map_GetTileMetaData(mapX, mapY, tileZ << 22);
        slopeType = (metadata & 0x3F00) >> 8;
        offsetX = (int16_t)(mapX >> 16) - ((int32_t)(mapX & 0xFFC0FFFF) >> 16);
        offsetY = (int16_t)(mapY >> 16) - ((int32_t)(mapY & 0xFFC0FFFF) >> 16);
        switch (slopeType)
        {
        case 0: height = 63; break;
        case 1: height = 31 - (offsetY >> 1); break;
        case 2: height = 63 - (offsetY >> 1); break;
        case 3: height = offsetY >> 1; break;
        case 4: height = (offsetY >> 1) + 32; break;
        case 5: height = 31 - (offsetX >> 1); break;
        case 6: height = 63 - (offsetX >> 1); break;
        case 7: height = offsetX >> 1; break;
        case 8: height = (offsetX >> 1) + 32; break;
        case 9: height = 9 - (offsetY >> 3); break;
        case 10: height = 15 - (offsetY >> 3); break;
        case 11: height = 23 - (offsetY >> 3); break;
        case 12: height = 31 - (offsetY >> 3); break;
        case 13: height = 39 - (offsetY >> 3); break;
        case 14: height = 47 - (offsetY >> 3); break;
        case 15: height = 55 - (offsetY >> 3); break;
        case 16: height = 63 - (offsetY >> 3); break;
        case 17: height = (offsetY >> 3) + 2; break;
        case 18: height = (offsetY >> 3) + 8; break;
        case 19: height = (offsetY >> 3) + 16; break;
        case 20: height = (offsetY >> 3) + 24; break;
        case 21: height = (offsetY >> 3) + 32; break;
        case 22: height = (offsetY >> 3) + 40; break;
        case 23: height = (offsetY >> 3) + 48; break;
        case 24: height = (offsetY >> 3) + 56; break;
        case 25: height = 9 - (offsetX >> 3); break;
        case 26: height = 15 - (offsetX >> 3); break;
        case 27: height = 23 - (offsetX >> 3); break;
        case 28: height = 31 - (offsetX >> 3); break;
        case 29: height = 39 - (offsetX >> 3); break;
        case 30: height = 47 - (offsetX >> 3); break;
        case 31: height = 55 - (offsetX >> 3); break;
        case 32: height = 63 - (offsetX >> 3); break;
        case 33: height = (offsetX >> 3) + 2; break;
        case 34: height = (offsetX >> 3) + 8; break;
        case 35: height = (offsetX >> 3) + 16; break;
        case 36: height = (offsetX >> 3) + 24; break;
        case 37: height = (offsetX >> 3) + 32; break;
        case 38: height = (offsetX >> 3) + 40; break;
        case 39: height = (offsetX >> 3) + 48; break;
        case 40: height = (offsetX >> 3) + 56; break;
        case 41: height = 63 - offsetY; break;
        case 42: height = offsetY; break;
        case 43: height = 63 - offsetX; break;
        case 44: height = offsetX; break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 84, slopeType);
            break;
        }
        result = (((tileZ + 1) << 6) - height) << 16;
    }
    else
        result = (tileZ << 22) + 0x3F0000;
    return result;
}

//----- (004488C0) --------------------------------------------------------
int32_t Map_CalculateSlopeHeightOffset(uint16_t tileMetadata, int32_t worldX, int32_t worldY, int32_t predX, int32_t predY)
{
    int32_t result = 0; // eax
    int16_t v6; // ax

    if ((tileMetadata & 0x3F00) == 0)
        return 0;
    /* Retail 004488D2 decodes the masked metadata with SAR AX,8. */
    v6 = (int16_t)(tileMetadata & 0x3F00) >> 8;
    switch (v6)
    {
    case 0:
        result = 0;
        break;
    case 1:
    case 2:
        result = (predY - worldY) >> 1;
        break;
    case 3:
    case 4:
        result = -((predY - worldY) >> 1);
        break;
    case 5:
    case 6:
        result = (predX - worldX) >> 1;
        break;
    case 7:
    case 8:
        result = -((predX - worldX) >> 1);
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        result = (predY - worldY) >> 3;
        break;
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        result = -((predY - worldY) >> 3);
        break;
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
        result = (predX - worldX) >> 3;
        break;
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
        result = -((predX - worldX) >> 3);
        break;
    case 41:
        result = worldY - predY;
        break;
    case 42:
        result = predY - worldY;
        break;
    case 43:
        result = predX - worldX;
        break;
    case 44:
        result = worldX - predX;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 84, v6);
    }
    return result;
}

//----- (00448A30) --------------------------------------------------------
void AI_ProcessVehicleEntrySequence(PedEntityStruct* pPed)
{
    int16_t angle;
    VehicleEntityMaster* pVehicle;
    int32_t worldY;
    int16_t doorY;
    int32_t worldZ;
    int16_t driver;
    car_info_struct* pCarInfo;
    int16_t doorX;
    int32_t worldX;

    pVehicle = Vehicle_GetFromId(pPed->targetVehicleHandle);
    pCarInfo = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]];
    doorX = pCarInfo->door[1].rpx;
    doorY = pCarInfo->door[1].rpy;
    SetSpatialQueryMutexLockZero();
    if (pVehicle->currentVelocitySigned > 2)
        return;

    angle = pVehicle->physics_state.angle;
    worldX = doorY * g_SineTable[(angle + 256) & 0x3FF] + doorX * g_SineTable[angle & 0x3FF]
        + pVehicle->physics_state.worldX;
    driver = -1;
    worldY = doorY * g_SineTable[((angle + 256) & 0x3FF) + 256] + doorX * g_SineTable[(angle & 0x3FF) + 256]
        + pVehicle->physics_state.worldY;
    if (pPed->passengerSlotEntityId != -2 && pPed->passengerSlotEntityId != -3)
    {
        Radio_UpdateIncidentVoiceLinkState(1, pPed->entity_id, 0, pVehicle->vehicle_id);
        driver = pVehicle->currentDriverEntityHandle;
        if (driver > -1)
        {
            if (g_PedEntityPool[driver].isPlayerControlled == 1)
                Player_FinalizeVehicleExitHandshake(driver, pVehicle->vehicle_id);
            pPed->passengerSlotEntityId = driver;
            g_PedEntityPool[driver].targetVehicleHandle = pVehicle->vehicle_id;
            pVehicle->currentDriverEntityHandle = pPed->entity_id;
            if (!pVehicle->scriptSpawned)
                pVehicle->despawn_countdown_timer = 4;
        }
    }
    pPed->targetVehicleHandle = pVehicle->vehicle_id;
    pPed->physics.angle = pVehicle->physics_state.angle;
    if (((worldX ^ pPed->physics.worldX) & 0xFF800000) != 0
        || ((worldY ^ pPed->physics.worldY) & 0xFF800000) != 0)
    {
        Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, worldX, worldY);
    }
    if (!pVehicle->scriptSpawned)
        pVehicle->despawn_countdown_timer = 4;
    if (pPed->isPlayerControlled != 1)
    {
        pVehicle->is_handbrake_active = 0;
        if (pVehicle->driverAIClass != VEHICLE_CONTROL_UNKNOWN_08
            && pPed->passengerSlotEntityId != -2
            && pPed->isPlayerControlled == 1)
        {
            pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
        }
    }
    if (pPed->passengerSlotEntityId == -2)
        pVehicle->currentDriverEntityHandle = -1;
    pPed->physics.worldY = worldY;
    pPed->physics.worldX = worldX;
    pPed->targetTileX = 0;
    pPed->targetTileY = 0;
    worldZ = pVehicle->physics_state.worldZ;
    pPed->movementSpeed = 0;
    pPed->ai_role = PED_AI_ROLE_PASSENGER;
    pPed->driverActionMode = PED_ACTION_0F;
    pPed->combatState = PED_BEHAVIOR_VEHICLE_BOARDING;
    pPed->activeState = PED_STATE_PASSENGER_BOARD_OPEN;
    pPed->physics.groundZ = worldZ + 0x10000;
    if (pVehicle->car_vtype == V_MOTORCYCLE)
    {
        pVehicle->status = VEHICLE_STATUS_BIKE_RIDER_TRANSITION;
        pPed->activeState = PED_STATE_BIKE_MOUNT_1;
        if (driver != -1)
        {
            pPed->activeState = PED_STATE_BIKE_TAKEOVER_1;
            pPed->physics.groundZ = pVehicle->physics_state.worldZ - 0x10000;
            g_PedEntityPool[driver].activeState = PED_STATE_CARJACKED_FALL_1;
        }
    }
}

//----- (00448CC0) --------------------------------------------------------
void AI_ProcessWaypointNavigation(PedEntityStruct* pEntity)
{
    VehicleEntityMaster* pVehicle;
    int16_t rightDelta;
    int32_t doorX;
    int32_t doorY;
    int32_t entryX;
    CollisionFootprint3D* pFootprint;
    int16_t* pEvadeAttempts;
    int32_t pedY;
    int32_t targetX;
    int16_t targetAngle;
    int32_t minX;
    int32_t dist;
    int16_t startAngle;
    int32_t distY;
    int32_t targetY;
    int16_t curAngle;
    int16_t newAngle;
    int16_t leftDelta;
    int16_t turnDelta;
    int32_t pedX;
    int32_t entryY;
    int32_t range;
    SpatialGridLinkNode* pHit;
    bool blocked;
    bool nearHit;
    bool closeHit;
    bool midHit;

    range = 0x120000;
    pVehicle = 0;
    targetAngle = 0;
    nearHit = 0;
    closeHit = 0;
    startAngle = pEntity->physics.angle;
    midHit = 0;
    if (g_GameDifficultyFlag == 1)
        range = 0x80000;
    if (pEntity->waypointGoalType == 1
        || pEntity->waypointGoalType == 3
        || pEntity->waypointGoalType == GOAL_BOARD_VEHICLE
        || pEntity->waypointGoalType == 4
        || pEntity->waypointGoalType == 5
        || pEntity->waypointGoalType == 14
        || pEntity->waypointGoalType == GOAL_UNKNOWN_3D
        || pEntity->waypointGoalType == 200)
    {
        pVehicle = Vehicle_GetFromId(pEntity->targetVehicleHandle);
        if (pEntity->waypointGoalType == 14)
        {
            doorX = pVehicle->physics_state.worldX - pVehicle->door_rpx * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
            doorY = pVehicle->physics_state.worldY - pVehicle->door_rpx * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
        }
        else
        {
            doorX = pVehicle->physics_state.worldX + pVehicle->door_rpx * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
            doorY = pVehicle->physics_state.worldY + pVehicle->door_rpx * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
        }
        entryX = pVehicle->door_rpy * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF] + doorX;
        entryY = pVehicle->door_rpy * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256] + doorY;
        if (!pVehicle->currentVelocitySigned
            && abs(pEntity->targetTileX - entryX) < 0x1400000
            && abs(pEntity->targetTileY - entryY) < 0x1400000)
        {
            pEntity->targetTileX = entryX;
            pEntity->targetTileY = entryY;
        }
    }
    pedX = pEntity->physics.worldX;
    pedY = pEntity->physics.worldY;
    targetX = pEntity->targetTileX;
    targetY = pEntity->targetTileY;
    minX = pedX - range;
    if (targetX > minX && targetX < pedX + range && targetY > pedY - range && targetY < range + pedY)
    {
        if (pEntity->activeState < PED_STATE_EXITING_VEHICLE)
        {
            switch (pEntity->waypointGoalType)
            {
            case GOAL_WALK_TO_POINT:
                pEntity->hasArrivedAtWaypoint = 1;
                pEntity->targetTileX = 0;
                pEntity->physics.angle = pEntity->targetFacingAngleAtRest;
                break;
            case GOAL_BOARD_VEHICLE:
                if (pEntity->isPlayerControlled == 1)
                {
                    pEntity->targetTileX = 0;
                    pEntity->hasArrivedAtWaypoint = 0;
                    pEntity->movementSpeed = 0;
                    pEntity->physics.angle = pEntity->targetFacingAngleAtRest;
                    if (pVehicle->currentVelocitySigned <= 4)
                    {
                        if (((targetX ^ pEntity->physics.worldX) & 0xFF800000) != 0
                            || ((targetY ^ pedY) & 0xFF800000) != 0)
                        {
                            Collision_UnregisterObjectFromGrid(pEntity, &pEntity->physics);
                            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pEntity->entity_id, pEntity, &pEntity->physics, targetX, targetY);
                        }
                        pEntity->physics.worldX = targetX;
                        pEntity->physics.worldY = targetY;
                        pEntity->passengerSlotEntityId = pVehicle->currentDriverEntityHandle;
                    }
                    if (pEntity->passengerSlotEntityId != -1)
                        g_PedEntityPool[pEntity->passengerSlotEntityId].targetVehicleHandle = pVehicle->vehicle_id;
                    g_AiWaypointNavigationContext.poolIdx = pEntity->entity_id;
                    g_AiWaypointNavigationContext.state = VINTERACTION_STATE_ON_FOOT;
                    pEntity->driverActionMode = 11;
                    pEntity->activeState = PED_STATE_WALK_1;
                    Pedestrian_ExecuteVehicleOrTrainBoarding(&g_AiWaypointNavigationContext);
                }
                break;
            case GOAL_TRANSIT_BOARD_1:
                pEntity->targetTileX = 0;
                g_AiWaypointNavigationContext.poolIdx = pEntity->entity_id;
                g_AiWaypointNavigationContext.state = VINTERACTION_STATE_ON_FOOT;
                pEntity->ai_role = PED_AI_ROLE_TRANSIT_BOARD_0F;
                Pedestrian_ExecuteVehicleOrTrainBoarding(&g_AiWaypointNavigationContext);
                break;
            case GOAL_TRANSIT_BOARD_2:
                pEntity->targetTileX = 0;
                pEntity->ai_role = PED_AI_ROLE_TRANSIT_BOARD_10;
                pEntity->movement_input_intent = 0;
                g_AiWaypointNavigationContext.poolIdx = pEntity->entity_id;
                g_AiWaypointNavigationContext.state = VINTERACTION_STATE_ON_FOOT;
                Pedestrian_ExecuteVehicleOrTrainBoarding(&g_AiWaypointNavigationContext);
                break;
            case GOAL_STOP_AND_IDLE:
                pEntity->targetTileX = 0;
                pEntity->movementSpeed = 0;
                pEntity->movement_input_intent = 0;
                pEntity->waypointGoalType = GOAL_NONE;
                break;
            case GOAL_SNAP_TO_CARDINAL:
                pEntity->targetTileX = 0;
                pEntity->waypointGoalType = GOAL_NONE;
                switch ((int8_t)(pEntity->physics.angle / 128))
                {
                case 0:
                case 7:
                    pEntity->physics.angle = 0;
                    break;
                case 1:
                case 2:
                    pEntity->physics.angle = 256;
                    break;
                case 3:
                case 4:
                    pEntity->physics.angle = 512;
                    break;
                case 5:
                case 6:
                    pEntity->physics.angle = 768;
                    break;
                default:
                    pEntity->physics.angle = 0;
                    break;
                }
                break;
            case GOAL_STOP_AND_FACE_TARGET:
                pEntity->targetTileX = 0;
                pEntity->ai_role = PED_AI_ROLE_STATIONARY;
                pEntity->driverActionMode = ACTION_MODE_NORMAL;
                pEntity->combatState = PED_BEHAVIOR_COMBAT_READY;
                pEntity->movementSpeed = 0;
                pEntity->physics.angle = pEntity->targetFacingAngleAtRest;
                break;
            }
        }
    }
    else if (pEntity->activeState < PED_STATE_EXITING_VEHICLE)
    {
        curAngle = pEntity->physics.angle;
        newAngle = curAngle;
        if (targetX > pedX + range)
            newAngle = 256;
        if (targetX < minX)
            newAngle = 768;
        if (targetY > pedY + range)
            newAngle = 0;
        if (targetY < pedY - range)
            newAngle = 512;
        if (targetX > pedX + range && targetY > pedY + range)
            newAngle = 128;
        if (targetX < minX && targetY > pedY + range)
            newAngle = 896;
        if (targetX > pedX + range && targetY < pedY - range)
            newAngle = 384;
        if (targetX < minX && targetY < pedY - range)
            newAngle = 640;
        if (newAngle != curAngle)
        {
            if (!pEntity->turnAngleDelta && pEntity->driverActionMode == 11)
            {
                if (pEntity->ownerEntityHandle > -1
                    && g_PedEntityPool[pEntity->ownerEntityHandle].targetVehicleHandle > -1)
                {
                    Vehicle_GetFromId(g_PedEntityPool[pEntity->ownerEntityHandle].targetVehicleHandle);
                    SetSpatialQueryMutexLockZero();
                    if (!pEntity->movementSpeed && pEntity->activeState < PED_STATE_EXITING_VEHICLE)
                        pEntity->movementSpeed = 1;
                    if (pEntity->targetVehicleHandle != -1 && pEntity->persistenceTier == 2)
                        pEntity->hasArrivedAtWaypoint = 0;
                }
                else if ((curAngle + 128 < newAngle && ((newAngle - curAngle) & 0x3FF) < 0x200)
                    || (curAngle - 128 > newAngle && ((curAngle - newAngle) & 0x3FF) > 0x200))
                {
                    curAngle = (curAngle + 128) & 0x3FF;
                    pEntity->physics.angle = curAngle;
                    if (pEntity->previousAngle == curAngle)
                        pEntity->physics.angle = (curAngle - 400) & 0x3FF;
                }
                else if ((curAngle + 128 < newAngle && ((newAngle - curAngle) & 0x3FF) > 0x200)
                    || (curAngle - 128 > newAngle && ((curAngle - newAngle) & 0x3FF) < 0x200))
                {
                    curAngle = (curAngle - 128) & 0x3FF;
                    pEntity->physics.angle = curAngle;
                    if (pEntity->previousAngle == curAngle)
                        pEntity->physics.angle = (curAngle - 400) & 0x3FF;
                }
            }
            pFootprint = Collision_BuildBoundingMatrix(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, 32, 32, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            if (SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pEntity->entity_id))
                nearHit = 1;
            SetSpatialQueryMutexLockZero();
            targetAngle = Math_Atan2_FixedPoint(pEntity->targetTileY - pedY, pEntity->targetTileX - pedX);
            leftDelta = (pEntity->physics.angle - targetAngle) & 0x3FF;
            rightDelta = (targetAngle - pEntity->physics.angle) & 0x3FF;
            dist = abs(pEntity->targetTileX - pEntity->physics.worldX) >> 16;
            distY = abs(pEntity->targetTileY - pEntity->physics.worldY) >> 16;
            if (!dist)
                dist = distY;
            else if (distY)
                dist = (int32_t)sqrt((double)(distY * distY + dist * dist));
            if (dist <= 64)
                pFootprint = Collision_BuildBoundingMatrix(dist / 2 * g_SineTable[targetAngle & 0x3FF] + pEntity->physics.worldX, dist / 2 * g_SineTable[(targetAngle & 0x3FF) + 256] + pEntity->physics.worldY, pEntity->physics.worldZ, 2, (dist - 4) / 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            else
                pFootprint = Collision_BuildBoundingMatrix(32 * g_SineTable[targetAngle & 0x3FF] + pEntity->physics.worldX, 32 * g_SineTable[(targetAngle & 0x3FF) + 256] + pEntity->physics.worldY, pEntity->physics.worldZ, 4, 28, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            pHit = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pEntity->entity_id);
            SetSpatialQueryMutexLockZero();
            blocked = pHit != 0;
            pHit = 0;
            if (nearHit == 1)
            {
                pFootprint = Collision_BuildBoundingMatrix(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, 10, 10, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                if (SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pEntity->entity_id))
                    closeHit = 1;
                SetSpatialQueryMutexLockZero();
                pFootprint = Collision_BuildBoundingMatrix(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, 20, 20, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                pHit = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pEntity->entity_id);
                if (pHit)
                    midHit = 1;
                SetSpatialQueryMutexLockZero();
            }
            SetSpatialQueryMutexLockZero();
            if (!pHit || (!closeHit && nearHit == 1))
            {
                if (blocked == 1 && nearHit == 1 && (turnDelta = pEntity->turnAngleDelta) != 0 && midHit == 1 && !closeHit
                    && (pEntity->stuckTrackingState == 1 || pEntity->stuckFrameCounter > 10 && turnDelta))
                {
                    pEvadeAttempts = &pEntity->stuckEvadeAttempts;
                    if (pEntity->stuckTrackingState)
                        *pEvadeAttempts = 0;
                    else
                        ++*pEvadeAttempts;
                    pEntity->stuckTrackingState = 0;
                    pEntity->stuckFrameCounter = 0;
                    if (turnDelta > 0)
                    {
                        if (*pEvadeAttempts < 4)
                            pEntity->physics.angle = (pEntity->physics.angle - 256) & 0x3FF;
                        else
                        {
                            pEntity->physics.angle = (pEntity->physics.angle + 256) & 0x3FF;
                            *pEvadeAttempts = 0;
                        }
                    }
                    else if (*pEvadeAttempts < 4)
                        pEntity->physics.angle = (pEntity->physics.angle + 256) & 0x3FF;
                    else
                    {
                        pEntity->physics.angle = (pEntity->physics.angle - 256) & 0x3FF;
                        *pEvadeAttempts = 0;
                    }
                    SetSpatialQueryMutexLockZero();
                    pFootprint = Collision_BuildBoundingMatrix(pEntity->physics.worldX + 12 * g_SineTable[pEntity->physics.angle & 0x3FF], pEntity->physics.worldY + 12 * g_SineTable[(pEntity->physics.angle & 0x3FF) + 256], pEntity->physics.worldZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                    pHit = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pEntity->entity_id);
                    SetSpatialQueryMutexLockZero();
                    if (pHit)
                    {
                        pEntity->stuckFrameCounter = 5;
                        if (pEntity->turnAngleDelta > 0)
                            pEntity->physics.angle = (pEntity->physics.angle + 256) & 0x3FF;
                        else
                            pEntity->physics.angle = (pEntity->physics.angle - 256) & 0x3FF;
                    }
                }
                else
                {
                    if (!closeHit && !midHit)
                    {
                        if (pEntity->isPlayerControlled != 1
                            && (pEntity->ai_role == PED_AI_ROLE_FLEEING || pEntity->ai_role == PED_AI_ROLE_FOLLOW_TARGET))
                        {
                            pEntity->turnAngleDelta = 0;
                            pEntity->stuckTrackingState = 0;
                            pEntity->stuckFrameCounter = 0;
                            pEntity->stuckEvadeAttempts = 0;
                        }
                        if (rightDelta > leftDelta)
                        {
                            if (leftDelta > 512)
                                pEntity->physics.angle = (pEntity->physics.angle - 128) & 0x3FF;
                            else
                                pEntity->physics.angle = targetAngle;
                        }
                        else if (rightDelta > 512)
                            pEntity->physics.angle = (pEntity->physics.angle + 128) & 0x3FF;
                        else
                            pEntity->physics.angle = targetAngle;
                    }
                    if (nearHit == 1 && !blocked)
                        pEntity->physics.angle = targetAngle;
                }
            }
            SetSpatialQueryMutexLockZero();
        }
    }
    if (pEntity->physics.angle == targetAngle
        && pEntity->ai_role != 17
        && pEntity->ai_role != PED_AI_ROLE_TRANSIT_BOARD_0F
        && pEntity->ai_role != PED_AI_ROLE_TRANSIT_BOARD_10)
    {
        if (!AI_CheckMovementPathClear(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, pEntity->physics.angle))
            pEntity->physics.angle = startAngle;
        else if (pEntity->ownerEntityHandle == -1
            && pEntity->waypointGoalType != GOAL_BOARD_VEHICLE
            && pEntity->driverActionMode != 14
            && pEntity->driverActionMode != PED_ACTION_0F)
        {
            if (!AI_CheckForwardTrajectoryClear(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, (startAngle - 128) & 0x3FF))
                pEntity->physics.angle = startAngle;
            else if (!AI_CheckForwardTrajectoryClear(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, (startAngle + 128) & 0x3FF))
            {
                pEntity->driverActionMode = 13;
                pEntity->behaviorTimer = 4;
                pEntity->physics.angle = startAngle;
            }
            else if (!AI_CheckForwardTrajectoryClear(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, pEntity->physics.angle))
            {
                pEntity->driverActionMode = 13;
                pEntity->behaviorTimer = 4;
                pEntity->physics.angle = startAngle;
            }
        }
    }
    if (!pEntity->movementSpeed && pEntity->activeState < PED_STATE_EXITING_VEHICLE)
        pEntity->movementSpeed = 1;
    if (pEntity->targetVehicleHandle != -1 && pEntity->persistenceTier == 2)
        pEntity->hasArrivedAtWaypoint = 0;
}

//----- (00449900) --------------------------------------------------------
uint8_t Physics_CheckFlankClearance(PedEntityStruct* pEntity, int8_t targetSide)
{
    int8_t i; // cl
    int32_t v6; // edx
    int32_t v7; // edi
    CollisionFootprint3D* v9; // edi
    CollisionFootprint3D* v11; // esi

    for (i = 1; i < 4; ++i)
    {
        if (targetSide == 1)
        {
            v6 = pEntity->physics.worldX + ((i * g_SineTable[(pEntity->physics.angle - 256) & 0x3FF]) << 6);
            v7 = pEntity->physics.worldY + ((i * g_SineTable[((pEntity->physics.angle - 256) & 0x3FF) + 256]) << 6);
        }
        else
        {
            v6 = pEntity->physics.worldX + ((i * g_SineTable[(pEntity->physics.angle + 256) & 0x3FF]) << 6);
            v7 = pEntity->physics.worldY + ((i * g_SineTable[((pEntity->physics.angle + 256) & 0x3FF) + 256]) << 6);
        }
        if ((int32_t)(v6 & 0xFFC00000) < 0x800000
            || (int32_t)(v6 & 0xFFC00000) > 0x3F000000
            || (int32_t)(v7 & 0xFFC00000) < 0x800000
            || (int32_t)(v7 & 0xFFC00000) > 0x3F000000)
        {
            return 0;
        }
        /* Retail tests the masked tile value against both 0x50 and zero. */
        if ((g_WorldGridTileMapArray[0][v7 >> 22][((int32_t)(pEntity->physics.worldZ & 0xFFC0003F) >> 6) + (v6 >> 22)] & 0x70) == 0x50
            && !(g_WorldGridTileMapArray[0][v7 >> 22][((int32_t)(pEntity->physics.worldZ & 0xFFC0003F) >> 6) + (v6 >> 22)] & 0x70))
            return 0;
    }
    /* Retail retains both side comparisons even though each probe's branches
       use identical coordinates (004499BF and 00449A4E). */
    if (targetSide == 1)
    {
        v6 = pEntity->physics.worldX + 6 * g_SineTable[(pEntity->physics.angle - 256) & 0x3FF];
        v7 = pEntity->physics.worldY + 6 * g_SineTable[((pEntity->physics.angle - 256) & 0x3FF) + 256];
        v9 = Collision_BuildBoundingMatrix(
            v6,
            v7,
            pEntity->physics.worldZ,
            6,
            6,
            0,
            10,
            &g_ProcessOccupantCollision3DScratchpad);
    }
    else
    {
        v6 = pEntity->physics.worldX + 6 * g_SineTable[(pEntity->physics.angle - 256) & 0x3FF];
        v7 = pEntity->physics.worldY + 6 * g_SineTable[((pEntity->physics.angle - 256) & 0x3FF) + 256];
        v9 = Collision_BuildBoundingMatrix(
            v6,
            v7,
            pEntity->physics.worldZ,
            6,
            6,
            0,
            10,
            &g_ProcessOccupantCollision3DScratchpad);
    }
    Collision_UpdateActiveAABB(v9);
    if (Collision_TestFootprintAgainstWalls(v9, 0) != -1)
        return 0;
    if (targetSide == 1)
    {
        v6 = pEntity->physics.worldX + 4 * g_SineTable[(pEntity->physics.angle + 256) & 0x3FF];
        v7 = pEntity->physics.worldY + 4 * g_SineTable[((pEntity->physics.angle + 256) & 0x3FF) + 256];
        v11 = Collision_BuildBoundingMatrix(
            v6,
            v7,
            pEntity->physics.worldZ,
            4,
            4,
            0,
            10,
            &g_ProcessOccupantCollision3DScratchpad);
    }
    else
    {
        v6 = pEntity->physics.worldX + 4 * g_SineTable[(pEntity->physics.angle + 256) & 0x3FF];
        v7 = pEntity->physics.worldY + 4 * g_SineTable[((pEntity->physics.angle + 256) & 0x3FF) + 256];
        v11 = Collision_BuildBoundingMatrix(
            v6,
            v7,
            pEntity->physics.worldZ,
            4,
            4,
            0,
            10,
            &g_ProcessOccupantCollision3DScratchpad);
    }
    Collision_UpdateActiveAABB(v11);
    return Collision_TestFootprintAgainstWalls(v11, 0) == -1;
}

//----- (00449AC0) --------------------------------------------------------
bool AI_CheckMovementPathClear(int32_t worldX, int32_t worldY, int32_t centerZ, int16_t headingAngle)
{
    int8_t i;
    CollisionFootprint3D* pTrail;
    int8_t tile;
    int8_t objectHit;
    int8_t wallHit;
    int8_t blocked;
    int32_t x;
    int32_t y;

    x = worldX + 16 * g_SineTable[headingAngle & 0x3FF];
    y = worldY + 16 * g_SineTable[(headingAngle & 0x3FF) + 256];
    pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
    blocked = 0;
    wallHit = 0;
    objectHit = 0;
    for (i = 0; i < 4; i++)
    {
        tile = (uint8_t)(g_WorldGridTileMapArray[centerZ >> 22][pTrail->corner_y[i] >> 22][pTrail->corner_x[i] >> 22] & 0x70) >> 4;
        if (tile == 5 || tile == 0)
        {
            blocked = 1;
            break;
        }
    }
    x = worldX + 6 * g_SineTable[headingAngle & 0x3FF];
    y = worldY + 6 * g_SineTable[(headingAngle & 0x3FF) + 256];
    pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 6, 6, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
    Collision_UpdateActiveAABB(pTrail);
    if (Collision_TestFootprintAgainstWalls(pTrail, 0) != -1)
    {
        wallHit = 1;
    }
    else
    {
        x = worldX + 4 * g_SineTable[headingAngle & 0x3FF];
        y = worldY + 4 * g_SineTable[(headingAngle & 0x3FF) + 256];
        pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pTrail);
        if (Collision_TestFootprintAgainstWalls(pTrail, 0) != -1)
            wallHit = 1;
    }
    if (!blocked)
    {
        x = worldX + 8 * g_SineTable[headingAngle & 0x3FF];
        y = worldY + 8 * g_SineTable[(headingAngle & 0x3FF) + 256];
        pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pTrail);
    }
    if (Collision_CheckMapObjectIntersection(pTrail, 1) != -1)
        objectHit = 1;
    x = worldX + 6 * g_SineTable[headingAngle & 0x3FF];
    y = worldY + 6 * g_SineTable[(headingAngle & 0x3FF) + 256];
    if (Map_QueryTileAttributes(1, x >> 22, y >> 22, centerZ >> 22))
    {
        blocked = 1;
    }
    return blocked != 1 && wallHit != 1 && objectHit != 1;
}

//----- (00449CE0) --------------------------------------------------------
bool AI_CheckForwardTrajectoryClear(int worldX, int worldY, int centerZ, int16_t angle)
{
    int8_t i;
    CollisionFootprint3D* pTrail;
    int8_t tile;
    int8_t objectHit;
    int8_t wallHit;
    int8_t blocked;
    int32_t x;
    int32_t y;

    x = worldX + 32 * g_SineTable[angle & 0x3FF];
    y = worldY + 32 * g_SineTable[(angle & 0x3FF) + 256];
    pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 16, 16, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
    blocked = 0;
    wallHit = 0;
    objectHit = 0;
    for (i = 0; i < 4; i++)
    {
        tile = (uint8_t)(g_WorldGridTileMapArray[centerZ >> 22][pTrail->corner_y[i] >> 22][pTrail->corner_x[i] >> 22] & 0x70) >> 4;
        if (tile == 5 || tile == 0)
        {
            blocked = 1;
            break;
        }
    }
    x = worldX + 24 * g_SineTable[angle & 0x3FF];
    y = worldY + 24 * g_SineTable[(angle & 0x3FF) + 256];
    pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 12, 12, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
    Collision_UpdateActiveAABB(pTrail);
    if (Collision_TestFootprintAgainstWalls(pTrail, 0) != -1)
    {
        wallHit = 1;
    }
    else
    {
        x = worldX + 4 * g_SineTable[angle & 0x3FF];
        y = worldY + 4 * g_SineTable[(angle & 0x3FF) + 256];
        pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pTrail);
        if (Collision_TestFootprintAgainstWalls(pTrail, 0) != -1)
            wallHit = 1;
    }
    if (!blocked)
    {
        x = worldX + 32 * g_SineTable[angle & 0x3FF];
        y = worldY + 32 * g_SineTable[(angle & 0x3FF) + 256];
        pTrail = Collision_BuildBoundingMatrix(x, y, centerZ, 16, 16, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pTrail);
    }
    if (Collision_CheckMapObjectIntersection(pTrail, 1) != -1)
        objectHit = 1;
    x = worldX + 6 * g_SineTable[angle & 0x3FF];
    y = worldY + 6 * g_SineTable[(angle & 0x3FF) + 256];
    if (Map_QueryTileAttributes(1, x >> 22, y >> 22, centerZ >> 22))
    {
        blocked = 1;
    }
    return blocked != 1 && wallHit != 1 && objectHit != 1;
}

//----- (00449F00) --------------------------------------------------------
void AI_ResolveObstacleAvoidance(PedEntityStruct* pEntity)
{
    int16_t turnOffset;
    int16_t snappedAngle;
    int16_t resultingAngle;
    bool pathClear;
    /* Keep the retail flag stores and repeated byte reloads. */
    volatile int8_t positiveSideClearance;
    volatile int8_t targetSide;

    targetSide = 1;
    positiveSideClearance = 1;
    turnOffset = 256;
    switch (pEntity->physics.angle / 64)
    {
    case 0:
    case 1:
    case 14:
    case 15:
        snappedAngle = 0;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        snappedAngle = 256;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        snappedAngle = 512;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        snappedAngle = 768;
        break;
    default:
        snappedAngle = 0;
        break;
    }
    pEntity->physics.angle = snappedAngle;
    if ((pEntity->isPlayerControlled != 1 || pEntity->targetTileX > 0)
        && !AI_CheckMovementPathClear(pEntity->physics.worldX, pEntity->physics.worldY, pEntity->physics.worldZ, snappedAngle))
    {
        pathClear = AI_CheckMovementPathClear(pEntity->physics.worldX, pEntity->physics.worldY,
            pEntity->physics.worldZ, pEntity->physics.angle + 256);
        positiveSideClearance = 1;
        if (!pathClear)
            positiveSideClearance = -1;
        pathClear = AI_CheckMovementPathClear(pEntity->physics.worldX, pEntity->physics.worldY,
            pEntity->physics.worldZ, pEntity->physics.angle - 256);
        targetSide = 1;
        if (!pathClear)
            targetSide = -1;
        if (targetSide == 1 && positiveSideClearance == 1)
        {
            switch (pEntity->ai_role)
            {
            case PED_AI_ROLE_FLEEING:
                switch (pEntity->physics.angle)
                {
                case 0:
                    /* Retail repeats these checks in each fleeing-angle case. */
                    if (targetSide == 1 && positiveSideClearance == 1)
                    {
                        if (!pEntity->sourceX)
                        {
                            if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldX < pEntity->physics.worldX)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                        else
                        {
                            if (pEntity->physics.worldX > pEntity->sourceX)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                    }
                    break;
                case 256:
                    if (targetSide == 1 && positiveSideClearance == 1)
                    {
                        if (!pEntity->sourceX)
                        {
                            if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldY >= pEntity->physics.worldY)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                        else
                        {
                            if (pEntity->sourceY >= pEntity->physics.worldY)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                    }
                    break;
                case 512:
                    if (targetSide == 1 && positiveSideClearance == 1)
                    {
                        if (!pEntity->sourceX)
                        {
                            if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldX >= pEntity->physics.worldX)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                        else
                        {
                            if (pEntity->physics.worldX <= pEntity->sourceX)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                    }
                    break;
                case 768:
                    if (targetSide == 1 && positiveSideClearance == 1)
                    {
                        if (!pEntity->sourceX)
                        {
                            if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldY < pEntity->physics.worldY)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                        else
                        {
                            if (pEntity->sourceY < pEntity->physics.worldY)
                                targetSide = -1;
                            else
                                positiveSideClearance = -1;
                        }
                    }
                    break;
                }
                break;
            case PED_AI_ROLE_FOLLOW_TARGET:
                switch (pEntity->physics.angle)
                {
                case 0:
                    if (!pEntity->sourceX)
                    {
                        if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldX < pEntity->physics.worldX)
                            positiveSideClearance = -1;
                        else
                            targetSide = -1;
                    }
                    else
                    {
                        if (pEntity->physics.worldX > pEntity->sourceX)
                            positiveSideClearance = -1;
                        else
                            targetSide = -1;
                    }
                    if (positiveSideClearance == -1)
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = 1;
                        else
                        {
                            positiveSideClearance = 1;
                            targetSide = -1;
                        }
                    }
                    else if (targetSide == -1)
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = -1;
                        else
                        {
                            targetSide = 1;
                            positiveSideClearance = -1;
                        }
                    }
                    break;
                case 256:
                    if (!pEntity->sourceX)
                    {
                        if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldY < pEntity->physics.worldY)
                            targetSide = -1;
                        else
                            positiveSideClearance = -1;
                    }
                    else
                    {
                        if (pEntity->sourceY < pEntity->physics.worldY)
                            targetSide = -1;
                        else
                            positiveSideClearance = -1;
                    }
                    if (positiveSideClearance == -1)
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = 1;
                        else
                        {
                            positiveSideClearance = 1;
                            targetSide = -1;
                        }
                    }
                    else
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = -1;
                        else
                        {
                            targetSide = 1;
                            positiveSideClearance = -1;
                        }
                    }
                    break;
                case 512:
                    if (!pEntity->sourceX)
                    {
                        if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldX < pEntity->physics.worldX)
                            targetSide = -1;
                        else
                            positiveSideClearance = -1;
                    }
                    else
                    {
                        if (pEntity->physics.worldX > pEntity->sourceX)
                            targetSide = -1;
                        else
                            positiveSideClearance = -1;
                    }
                    if (positiveSideClearance == -1)
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = 1;
                        else
                        {
                            positiveSideClearance = 1;
                            targetSide = -1;
                        }
                    }
                    else
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = -1;
                        else
                        {
                            targetSide = 1;
                            positiveSideClearance = -1;
                        }
                    }
                    break;
                case 768:
                    if (!pEntity->sourceX)
                    {
                        if (g_PedEntityPool[pEntity->ownerEntityHandle].physics.worldY < pEntity->physics.worldY)
                            positiveSideClearance = -1;
                        else
                            targetSide = -1;
                    }
                    else
                    {
                        if (pEntity->sourceY < pEntity->physics.worldY)
                            positiveSideClearance = -1;
                        else
                            targetSide = -1;
                    }
                    if (positiveSideClearance == -1)
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = 1;
                        else
                        {
                            positiveSideClearance = 1;
                            targetSide = -1;
                        }
                    }
                    else
                    {
                        if (Physics_CheckFlankClearance(pEntity, targetSide))
                            targetSide = -1;
                        else
                        {
                            targetSide = 1;
                            positiveSideClearance = -1;
                        }
                    }
                    break;
                }
                break;
            default:
                if (!g_GlobalAIEscapeFlip)
                    targetSide = -1;
                else
                    positiveSideClearance = -1;
                ++g_GlobalStuckAIEvadeTicks;
                if (g_GlobalAIEscapeFlip > 1)
                    g_GlobalAIEscapeFlip = 0;
                break;
            }
        }
        if (positiveSideClearance == 1)
            turnOffset = 256;
        if (targetSide == 1)
            turnOffset = 768;
        if (pEntity->waypointGoalType == GOAL_BOARD_VEHICLE && pEntity->targetTileX > 0)
        {
            pEntity->physics.angle = (pEntity->physics.angle + 512) & 0x3FF;
            pEntity->turnAngleDelta = -pEntity->turnAngleDelta;
        }
        else
        {
            pEntity->navigationTickCounter = 0;
            if (turnOffset == 256)
            {
                pEntity->physics.angle = (pEntity->physics.angle + 256) & 0x3FF;
            }
            else
            {
                if (turnOffset == 768)
                {
                    pEntity->physics.angle = (pEntity->physics.angle - 256) & 0x3FF;
                }
                else
                {
                    resultingAngle = (turnOffset + pEntity->physics.angle) & 0x3FF;
                    pEntity->physics.angle = resultingAngle;
                    if (pEntity->previousAngle == resultingAngle)
                        pEntity->physics.angle = (resultingAngle - 400) & 0x3FF;
                }
            }
        }
    }
}

//----- (0044A590) --------------------------------------------------------
int16_t AI_CanEntityAccessVehicleDoor(VehicleEntityMaster* param_1, PedEntityStruct* param_2)
{
    int32_t x;
    int32_t y;
    CollisionFootprint3D* pTrail;
    int16_t tile;
    int16_t result;

    result = 0;
    x = param_2->physics.worldX + 48 * g_SineTable[param_2->physics.angle & 0x3FF];
    y = param_2->physics.worldY + 48 * g_SineTable[(param_2->physics.angle & 0x3FF) + 256];
    if (x <= 0x100000 || y <= 0x100000 || x >= 0x3FF00000 || y >= 0x3FF00000)
        return 0;
    pTrail = Collision_BuildBoundingMatrix(x, y, param_1->physics_state.worldZ, 16, 16, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
    if (SpatialGrid_QueryProximityArea(pTrail, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_VEHICLE, param_1->vehicle_id))
        return 1;
    SetSpatialQueryMutexLockZero();
    if (x <= 0x100000 || y <= 0x100000 || x >= 0x3FF00000 || y >= 0x3FF00000)
        return 0;
    tile = (uint8_t)(g_WorldGridTileMapArray[param_1->physics_state.worldZ >> 22]
        [(param_2->physics.worldY + 96 * g_SineTable[(param_2->physics.angle & 0x3FF) + 256]) >> 22]
        [(param_2->physics.worldX + 96 * g_SineTable[param_2->physics.angle & 0x3FF]) >> 22] & 0x70) >> 4;
    if (tile == 5 || tile == 0)
        result = 1;
    return result;
}

//----- (0044A720) --------------------------------------------------------
void AI_ProcessCombatEngagement(PedEntityStruct* pPed)
{
    SpatialGridLinkNode* pBlocker;
    CollisionFootprint3D* pFootprint;
    SpatialGridLinkNode* pNode;
    int16_t owner;
    PedEntityStruct* pTarget;
    int16_t savedAngle;
    int32_t targetX;
    int32_t targetY;
    int32_t aimY;
    int32_t aimDx;
    int32_t dx;
    int32_t dy;
    int32_t dist;
    int32_t sideAngle;
    uint8_t cooldown;
    int8_t strafeStep;
    int8_t strafeLimit;
    int16_t leader;
    int32_t aimDy;
    CollisionFootprint3D* pAimFootprint;
    VehicleEntityMaster* pVehicle;
    uint8_t timer;
    int32_t aimX;

    pVehicle = NULL;
    strafeLimit = 0;
    strafeStep = 0;
    switch (pPed->spriteRemap)
    {
    case 0x18:
    case 0x1C:
    case 0x29:
    case 0x2B:
    case 0x37:
        strafeLimit = 10;
        strafeStep = 16;
        break;
    case 0x1A:
    case 0x1D:
    case 0x2C:
    case 0x2D:
        strafeLimit = 5;
        strafeStep = 8;
        break;
    case 0x1E:
        strafeLimit = 0;
        g_TacticalStrafeStepCounter = 1;
        break;
    case 0x1B:
    case 0x1F:
    case 0x20:
    case 0x2E:
    case 0x2F:
    case 0x33:
        strafeLimit = 0;
        g_TacticalStrafeStepCounter = 1;
        break;
    default:
        break;
    }
    if (pPed->ownerEntityHandle == -1)
    {
        pFootprint = Collision_BuildBoundingMatrix(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ,
            128, 128, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_PED, pPed->entity_id);
        if (pNode)
        {
            pTarget = pNode->pEntityStruct.pMasterEntity;
            pPed->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
            pPed->ownerEntityHandle = pTarget->entity_id;
        }
        return;
    }
    if (pPed->ai_role == PED_AI_ROLE_STATIONARY)
    {
        pPed->movementSpeed = 0;
        pPed->turnAngleDelta = 0;
        if (!Entity_IsVisibleToAnyPlayer(pPed) && pPed->spriteRemap != 48)
        {
            pPed->isActivelyFiring = 0;
            pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
            pPed->burstCooldownTimer = 0;
        }
        else
        {
            owner = pPed->ownerEntityHandle;
            if (g_PedEntityPool[owner].ai_role != PED_AI_ROLE_DRIVER && pPed->spriteRemap != 48)
            {
                if (g_TacticalStrafeStepCounter <= strafeLimit)
                {
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        g_PedEntityPool[owner].physics.worldY - pPed->physics.worldY,
                        g_PedEntityPool[owner].physics.worldX - pPed->physics.worldX);
                    targetX = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX;
                    targetY = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY;
                    dx = abs(targetX - pPed->physics.worldX) >> 16;
                    dy = abs(targetY - pPed->physics.worldY) >> 16;
                    if (!dx)
                        dist = dy;
                    else if (!dy)
                        dist = dx;
                    else
                        dist = (int32_t)sqrt((double)(dy * dy + dx * dx));
                    if (dist > 64)
                    {
                        if (!g_CombatAngleAlternator)
                        {
                            sideAngle = pPed->physics.angle + 256;
                            targetX += strafeStep * g_SineTable[sideAngle & 0x3FF];
                            targetY += strafeStep * g_SineTable[(sideAngle & 0x3FF) + 256];
                        }
                        else
                        {
                            sideAngle = pPed->physics.angle - 256;
                            targetX += strafeStep * g_SineTable[sideAngle & 0x3FF];
                            targetY += strafeStep * g_SineTable[(sideAngle & 0x3FF) + 256];
                        }
                    }
                    else if (dist > 32)
                    {
                        if (!g_CombatAngleAlternator)
                            sideAngle = pPed->physics.angle + 256;
                        else
                            sideAngle = pPed->physics.angle - 256;
                        targetX += (int8_t)(strafeStep / 2) * g_SineTable[sideAngle & 0x3FF];
                        targetY += (int8_t)(strafeStep / 2) * g_SineTable[(sideAngle & 0x3FF) + 256];
                    }
                    pPed->physics.angle = Math_Atan2_FixedPoint(targetY - pPed->physics.worldY, targetX - pPed->physics.worldX);
                    ++g_TacticalStrafeStepCounter;
                }
                else
                {
                    g_TacticalStrafeStepCounter = 0;
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY - pPed->physics.worldY,
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX - pPed->physics.worldX);
                }
            }
            else
            {
                if (pPed->spriteRemap != 48)
                {
                    /* Retail aims at the stale (initially NULL) vehicle when there is no target. */
                    if (g_PedEntityPool[owner].targetVehicleHandle > -1)
                        pVehicle = Vehicle_GetFromId(g_PedEntityPool[owner].targetVehicleHandle);
                }
                else if (g_PedEntityPool[owner].isPlayerControlled == 1)
                {
                    if (Player_IsImmuneToArrest((int8_t)Player_FindWithPedHandle(g_PedEntityPool[owner].entity_id)))
                        pVehicle = Vehicle_GetFromId(Player_GetLastVehiclePoolIndex(Player_FindWithPedHandle(pPed->ownerEntityHandle)));
                    else
                        pVehicle = Vehicle_GetFromId(pPed->ownerEntityHandle);
                }
                else
                {
                    pVehicle = Vehicle_GetFromId(owner);
                }
                pPed->physics.angle = Math_Atan2_FixedPoint(
                    pVehicle->physics_state.worldY - pPed->physics.worldY,
                    pVehicle->physics_state.worldX - pPed->physics.worldX);
            }
            if (pPed->combatState != PED_BEHAVIOR_COMBAT_ATTACK_WAIT)
            {
                cooldown = pPed->burstCooldownTimer;
                if (!cooldown)
                {
                    ++g_TacticalStrafeStepCounter;
                    pPed->isActivelyFiring = 1;
                    if ((int8_t)pPed->burst_fire_counter > 5)
                        pPed->burst_fire_counter = 0;
                    pPed->combatState = PED_BEHAVIOR_COMBAT_ATTACK_WAIT;
                    return;
                }
                pPed->isActivelyFiring = 0;
                pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                pPed->burstCooldownTimer = cooldown - 1;
            }
            else if (!pPed->attack_cooldown)
            {
                pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                if (pPed->spriteRemap == 51)
                {
                    pPed->burstCooldownTimer = 20;
                }
                else
                {
                    if (pPed->ai_role == PED_AI_ROLE_STATIONARY)
                        pPed->burstCooldownTimer = 50;
                    else
                        pPed->burstCooldownTimer = 100;
                    if (pPed->equipped_weapon_type == 2)
                    {
                        pPed->burstCooldownTimer = 0;
                        if ((int8_t)pPed->burst_fire_counter >= 4)
                            pPed->burstCooldownTimer = 20;
                    }
                }
            }
        }
    }
    if (pPed->ai_role == PED_AI_ROLE_FOLLOW_TARGET && pPed->driverActionMode != 13)
    {
        savedAngle = pPed->physics.angle;
        if (!Entity_IsVisibleToAnyPlayer(pPed) && pPed->spriteRemap != 57)
        {
            pPed->isActivelyFiring = 0;
            pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
            pPed->burstCooldownTimer = 50;
        }
        else
        {
            leader = pPed->ownerEntityHandle;
            if (g_PedEntityPool[leader].ai_role != PED_AI_ROLE_DRIVER && pPed->spriteRemap != 57)
            {
                if (g_TacticalStrafeStepCounter <= strafeLimit)
                {
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        g_PedEntityPool[leader].physics.worldY - pPed->physics.worldY,
                        g_PedEntityPool[leader].physics.worldX - pPed->physics.worldX);
                    aimX = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX;
                    aimY = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY;
                    aimDx = abs(aimX - pPed->physics.worldX) >> 16;
                    aimDy = abs(aimY - pPed->physics.worldY) >> 16;
                    if (!aimDx)
                        dist = aimDy;
                    else if (!aimDy)
                        dist = aimDx;
                    else
                        dist = (int32_t)sqrt((double)(aimDy * aimDy + aimDx * aimDx));
                    if (dist > 64)
                    {
                        sideAngle = pPed->physics.angle + 256;
                        aimX += strafeStep * g_SineTable[sideAngle & 0x3FF];
                        aimY += strafeStep * g_SineTable[(sideAngle & 0x3FF) + 256];
                    }
                    else if (dist > 32)
                    {
                        sideAngle = pPed->physics.angle + 256;
                        aimX += (int8_t)(strafeStep / 2) * g_SineTable[sideAngle & 0x3FF];
                        aimY += (int8_t)(strafeStep / 2) * g_SineTable[(sideAngle & 0x3FF) + 256];
                    }
                    ++g_TacticalStrafeStepCounter;
                    pPed->physics.angle = Math_Atan2_FixedPoint(aimY - pPed->physics.worldY, aimX - pPed->physics.worldX);
                }
                else
                {
                    g_TacticalStrafeStepCounter = 0;
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY - pPed->physics.worldY,
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX - pPed->physics.worldX);
                }
            }
            else if (pPed->spriteRemap == 57)
            {
                if (leader > -1)
                {
                    pVehicle = Vehicle_GetFromId(leader);
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        pVehicle->physics_state.worldY - pPed->physics.worldY,
                        pVehicle->physics_state.worldX - pPed->physics.worldX);
                }
            }
            else if (g_PedEntityPool[leader].targetVehicleHandle > -1)
            {
                pVehicle = Vehicle_GetFromId(g_PedEntityPool[leader].targetVehicleHandle);
                pPed->physics.angle = Math_Atan2_FixedPoint(
                    pVehicle->physics_state.worldY - pPed->physics.worldY,
                    pVehicle->physics_state.worldX - pPed->physics.worldX);
            }
            if (pPed->combatState != PED_BEHAVIOR_COMBAT_ATTACK_WAIT)
            {
                timer = pPed->burstCooldownTimer;
                if (!timer)
                {
                    pPed->isActivelyFiring = 1;
                    if ((int8_t)pPed->burst_fire_counter > 7)
                        pPed->burst_fire_counter = 0;
                    pPed->combatState = PED_BEHAVIOR_COMBAT_ATTACK_WAIT;
                    aimX = pPed->physics.worldX + 8 * g_SineTable[pPed->physics.angle];
                    aimY = pPed->physics.worldY + 8 * g_SineTable[pPed->physics.angle + 256];
                    pAimFootprint = Collision_BuildBoundingMatrix(aimX, aimY,
                        pPed->physics.worldZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                    pBlocker = SpatialGrid_QueryProximityArea(pAimFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id);
                    SetSpatialQueryMutexLockZero();
                    if (pBlocker)
                    {
                        pPed->burstCooldownTimer = 20;
                        pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                        pPed->physics.angle = savedAngle;
                    }
                    return;
                }
                pPed->physics.angle = savedAngle;
                pPed->isActivelyFiring = 0;
                pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                pPed->burstCooldownTimer = timer - 1;
            }
            else
            {
                if (pPed->attack_cooldown)
                    return;
                pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                pPed->isActivelyFiring = 0;
                pPed->burstCooldownTimer = 200;
                if (pPed->equipped_weapon_type == 2)
                {
                    pPed->burstCooldownTimer = 0;
                    if ((int8_t)pPed->burst_fire_counter >= 4)
                        pPed->burstCooldownTimer = 20;
                }
            }
        }
    }
    if (++g_CombatAngleAlternator > 1)
        g_CombatAngleAlternator = 0;
}

//----- (0044AEC0) --------------------------------------------------------
void AI_CalculateNextMovementStep(int32_t* outNextX, int32_t* outNextY, PedEntityStruct* pPed)
{
    int16_t ownerHandle;
    int16_t owner;
    uint8_t tileType;
    int32_t y;
    int8_t blocked;
    int8_t wallHit;
    int8_t objectHit;
    bool keepStill;
    SpatialGridLinkNode* pNearby;
    CollisionFootprint3D* pBox;
    PedEntityStruct* pOwner;
    int32_t aheadX;
    int16_t* pAngle;
    int16_t heading;
    int16_t delta;
    VehicleEntityMaster* pVehicle;
    int32_t role;
    int16_t oldDelta;
    int16_t vehicleId;
    int32_t ty;
    int32_t sprite;
    int32_t x;
    int32_t tx;
    int32_t sy;
    int16_t newAngle;
    int32_t sinA;
    int32_t cosA;
    int32_t dy;
    int32_t sx;
    int32_t dz;
    int16_t angle;
    int32_t dist;
    int32_t aheadY;
    int32_t stepY;
    uint8_t tile;
    int32_t doorSide;
    int32_t srcX;
    int32_t stepX;
    int32_t doorFwd;
    int32_t srcY;
    int16_t leader;
    int16_t driver;
    int32_t vehX;
    int32_t vehY;
    int32_t ownerX;
    int32_t ownerY;
    int32_t goalX;
    int32_t goalY;
    int32_t doorX;
    int32_t doorY;
    int32_t dx;

    tileType = 0;
    ownerHandle = 0;
    blocked = 0;
    wallHit = 0;
    objectHit = 0;
    if (++g_AiBehaviorStaggerTicker > 20)
        g_AiBehaviorStaggerTicker = 1;
    switch (pPed->spriteRemap)
    {
    case 21:
        pBox = Collision_BuildBoundingMatrix(
            pPed->physics.worldX,
            pPed->physics.worldY,
            pPed->physics.worldZ,
            32,
            32,
            0,
            10,
            &g_ProcessOccupantCollision3DScratchpad);
        pNearby = SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_PED, SPATIAL_TYPE_PED, pPed->entity_id);
        if (pNearby && pNearby->pEntityStruct.pVehicle->vehicle_id == g_ActivePlayerPedHandle)
        {
            pPed->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
            pPed->ownerEntityHandle = g_ActivePlayerPedHandle;
        }
        SetSpatialQueryMutexLockZero();
        break;
    case 24:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 41:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 51:
    case 55:
    case 57:
        if (pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE
            && pPed->ownerEntityHandle != -1
            && pPed->ai_role != PED_AI_ROLE_FLEEING)
        {
            AI_ProcessCombatEngagement(pPed);
        }
        break;
    }
    switch (pPed->ai_role)
    {
    case PED_AI_ROLE_FLEEING:
        if (pPed->offscreenFrameCounter > 500 && !pPed->isImmuneToCulling)
        {
            pPed->ai_role = PED_AI_ROLE_WANDERER;
            pPed->combatState = COMBAT_STATE_NONE;
            pPed->driverActionMode = ACTION_MODE_NORMAL;
            pPed->isImmuneToCulling = 0;
            break;
        }
        if (pPed->driverActionMode == 13)
        {
            if ((int8_t)pPed->navigationTickCounter >= 5 && pPed->combatState != 15)
            {
                owner = pPed->ownerEntityHandle;
                if (owner != -1)
                {
                    role = g_PedEntityPool[owner].ai_role;
                    if (role != PED_AI_ROLE_DRIVER && role != PED_AI_ROLE_PASSENGER)
                    {
                        angle = Math_Atan2_FixedPoint(
                            pPed->physics.worldY - g_PedEntityPool[owner].physics.worldY,
                            pPed->physics.worldX - g_PedEntityPool[owner].physics.worldX);
                    }
                    else
                    {
                        if (g_PedEntityPool[owner].targetVehicleHandle < 0)
                        {
                            pPed->ai_role = PED_AI_ROLE_WANDERER;
                            pPed->combatState = COMBAT_STATE_NONE;
                            pPed->sourceX = 0;
                            pPed->sourceY = 0;
                            pPed->targetTileX = 0;
                            pPed->targetTileY = 0;
                            pPed->ownerEntityHandle = -1;
                            *outNextX = pPed->physics.worldX + pPed->movementSpeed * g_SineTable[pPed->physics.angle];
                            *outNextY = pPed->physics.worldY + pPed->movementSpeed * g_SineTable[pPed->physics.angle + 256];
                            return;
                        }
                        pVehicle = Vehicle_GetFromId(g_PedEntityPool[owner].targetVehicleHandle);
                        angle = Math_Atan2_FixedPoint(
                            pVehicle->physics_state.worldY - g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY,
                            pVehicle->physics_state.worldX - g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX);
                    }
                }
                else
                {
                    if (pPed->sourceX <= 0 || pPed->sourceY <= 0)
                    {
                        pPed->sourceX = pPed->targetTileX;
                        pPed->sourceY = pPed->targetTileY;
                    }
                    angle = Math_Atan2_FixedPoint(
                        pPed->physics.worldY - pPed->sourceY,
                        pPed->physics.worldX - pPed->sourceX);
                }
                angle &= 0x3FF;
                x = pPed->physics.worldX;
                cosA = g_SineTable[angle + 256];
                sinA = g_SineTable[angle];
                aheadX = x + 20 * sinA;
                aheadY = pPed->physics.worldY + 20 * cosA;
                tile = (uint8_t)(g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][aheadY >> 22][aheadX >> 22] & 0x70) >> 4;
                if (tile == 5 || tile == 0 || tile == 1)
                    blocked = 1;
                stepX = x + 6 * sinA;
                stepY = pPed->physics.worldY + 6 * cosA;
                tile = (uint8_t)(g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][stepY >> 22][stepX >> 22] & 0x70) >> 4;
                if (tile == 5 || tile == 0 || tile == 1)
                    blocked = 1;
                if (Map_QueryTileAttributes(1, stepX >> 22, stepY >> 22, pPed->physics.worldZ >> 22))
                    blocked = 1;
                pBox = Collision_BuildBoundingMatrix(stepX, stepY, pPed->physics.worldZ, 6, 6, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                Collision_UpdateActiveAABB(pBox);
                if (Collision_TestFootprintAgainstWalls(pBox, 0) != -1)
                    wallHit = 1;
                if (!blocked)
                {
                    pBox = Collision_BuildBoundingMatrix(stepX, stepY, pPed->physics.worldZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                    Collision_UpdateActiveAABB(pBox);
                }
                if (Collision_CheckMapObjectIntersection(pBox, 1) != -1)
                    objectHit = 1;
                if (blocked != 1 && wallHit != 1 && objectHit != 1)
                    pPed->behaviorTimer = 0;
                pPed->navigationTickCounter = 0;
            }
            pPed->navigationTickCounter++;
            if (pPed->behaviorTimer <= 0)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->driverActionMode = ACTION_MODE_NORMAL;
                pPed->behaviorTimer = 0;
                pPed->movementSpeed = pPed->nativeRunSpeed;
            }
            break;
        }
        if (pPed->navigationTickCounter == 4)
        {
            owner = pPed->ownerEntityHandle;
            if (owner != -1)
            {
                role = g_PedEntityPool[owner].ai_role;
                if (role != PED_AI_ROLE_DRIVER || g_PedEntityPool[owner].combatState == PED_BEHAVIOR_VEHICLE_TRANSITION_13)
                {
                    angle = Math_Atan2_FixedPoint(
                        pPed->physics.worldY - g_PedEntityPool[owner].physics.worldY,
                        pPed->physics.worldX - g_PedEntityPool[owner].physics.worldX);
                }
                else
                {
                    if (g_PedEntityPool[owner].targetVehicleHandle < 0)
                    {
                        pPed->ai_role = PED_AI_ROLE_WANDERER;
                        pPed->combatState = COMBAT_STATE_NONE;
                        pPed->sourceX = 0;
                        pPed->sourceY = 0;
                        pPed->targetTileX = 0;
                        pPed->targetTileY = 0;
                        pPed->ownerEntityHandle = -1;
                        *outNextX = pPed->physics.worldX + pPed->movementSpeed * g_SineTable[pPed->physics.angle];
                        *outNextY = pPed->physics.worldY + pPed->movementSpeed * g_SineTable[pPed->physics.angle + 256];
                        return;
                    }
                    pVehicle = Vehicle_GetFromId(g_PedEntityPool[owner].targetVehicleHandle);
                    angle = Math_Atan2_FixedPoint(
                        pPed->physics.worldY - pVehicle->physics_state.worldY,
                        pPed->physics.worldX - pVehicle->physics_state.worldX);
                }
            }
            else
            {
                if (pPed->sourceX <= 0 || pPed->sourceY <= 0)
                {
                    pPed->sourceX = pPed->targetTileX;
                    pPed->sourceY = pPed->targetTileY;
                }
                angle = Math_Atan2_FixedPoint(
                    pPed->physics.worldY - pPed->sourceY,
                    pPed->physics.worldX - pPed->sourceX);
            }
            angle &= 0x3FF;
            pPed->targetTileX = pPed->physics.worldX + 63 * g_SineTable[angle];
            pPed->targetTileY = pPed->physics.worldY + 63 * g_SineTable[angle + 256];
            pPed->navigationTickCounter = 0;
            AI_ProcessWaypointNavigation(pPed);
        }
        else
        {
            angle = pPed->physics.angle & 0x3FF;
            pPed->targetTileX = pPed->physics.worldX + 63 * g_SineTable[angle];
            pPed->targetTileY = pPed->physics.worldY + 63 * g_SineTable[angle + 256];
        }
        if ((int8_t)++pPed->navigationTickCounter > 4)
            pPed->navigationTickCounter = 0;
        pPed->isActivelyFiring = 0;
        pPed->movementSpeed = pPed->nativeRunSpeed;
        break;
    case PED_AI_ROLE_WANDERER:
        if (Map_GetBlockLidPropertyAtWorldPos(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) == 62
            || pPed->spriteRemap == 21)
        {
            g_AiBehaviorStaggerTicker = 8;
        }
        if (!pPed->behaviorTimer && pPed->driverActionMode == 12)
            pPed->driverActionMode = ACTION_MODE_NORMAL;
        if (!pPed->behaviorTimer && pPed->driverActionMode == 16)
            pPed->driverActionMode = ACTION_MODE_NORMAL;
        if (!pPed->behaviorTimer && pPed->spriteRemap != 36 && pPed->spriteRemap != 35)
        {
            pPed->driverActionMode = ACTION_MODE_NORMAL;
            switch (g_AiBehaviorStaggerTicker)
            {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->behaviorTimer = Math_GetRandomShort() % 400;
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
                pPed->combatState = 4;
                pPed->behaviorTimer = Math_GetRandomShort() % 200;
                break;
            case 15:
                pPed->combatState = 5;
                pPed->behaviorTimer = Math_GetRandomShort() % 200;
                break;
            case 16:
            case 17:
            case 18:
            case 19:
                if (pPed->combatState != 7)
                {
                    pPed->combatState = 7;
                    pPed->behaviorTimer = Math_GetRandomShort() % 64;
                }
                else
                {
                    pPed->combatState = COMBAT_STATE_NONE;
                    pPed->behaviorTimer = Math_GetRandomShort() % 400;
                }
                break;
            case 20:
                pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                pPed->behaviorTimer = Math_GetRandomShort() % 200;
                break;
            }
        }
        if (--pPed->behaviorTimer < 0)
            pPed->behaviorTimer = 0;
        break;
    case PED_AI_ROLE_STATIONARY:
        if (pPed->combatState == PED_BEHAVIOR_COMBAT_READY)
            pPed->movementSpeed = 0;
        break;
    case PED_AI_ROLE_FOLLOW_TARGET:
        if (pPed->driverActionMode == 13)
        {
            pPed->combatState = COMBAT_STATE_NONE;
            pPed->isActivelyFiring = 0;
        }
        if (pPed->combatState == PED_BEHAVIOR_COMBAT_ATTACK_WAIT)
        {
            *outNextX = pPed->physics.worldX;
            *outNextY = pPed->physics.worldY;
            pPed->movementSpeed = 0;
            return;
        }
        if (pPed->combatState == 15 && !pPed->behaviorTimer)
            pPed->combatState = COMBAT_STATE_NONE;
        if (pPed->driverActionMode == 13)
        {
            if (pPed->behaviorTimer < 5)
                pPed->behaviorTimer--;
            if ((int8_t)pPed->navigationTickCounter >= 5 && pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE)
            {
                owner = pPed->ownerEntityHandle;
                x = pPed->physics.worldX;
                y = pPed->physics.worldY;
                sprite = pPed->spriteRemap;
                if (owner != -1 && sprite != 57)
                {
                    role = g_PedEntityPool[owner].ai_role;
                    if ((role == PED_AI_ROLE_DRIVER || role == PED_AI_ROLE_PASSENGER) && !pPed->sourceX)
                    {
                        pVehicle = Vehicle_GetFromId(g_PedEntityPool[owner].targetVehicleHandle);
                        vehX = pVehicle->physics_state.worldX;
                        vehY = pVehicle->physics_state.worldY;
                        pAngle = &pPed->physics.angle;
                        switch (*pAngle)
                        {
                        case 0:
                            newAngle = (vehX > x) ? 256 : 768;
                            break;
                        case 256:
                            newAngle = (vehY < y) ? 512 : 0;
                            break;
                        case 512:
                            newAngle = (vehX > x) ? 256 : 768;
                            break;
                        case 768:
                            newAngle = (vehY < y) ? 512 : 0;
                            break;
                        default:
                            newAngle = 512;
                            break;
                        }
                    }
                    else if (!pPed->sourceX)
                    {
                        ownerX = g_PedEntityPool[owner].physics.worldX;
                        ownerY = g_PedEntityPool[owner].physics.worldY;
                        pAngle = &pPed->physics.angle;
                        switch (*pAngle)
                        {
                        case 0:
                            newAngle = (ownerX > x) ? 256 : 768;
                            break;
                        case 256:
                            newAngle = (ownerY < y) ? 512 : 0;
                            break;
                        case 512:
                            newAngle = (ownerX > x) ? 256 : 768;
                            break;
                        case 768:
                            newAngle = (ownerY < y) ? 512 : 0;
                            break;
                        default:
                            newAngle = 512;
                            break;
                        }
                    }
                    else
                    {
                        srcX = pPed->sourceX;
                        srcY = pPed->sourceY;
                        pAngle = &pPed->physics.angle;
                        switch (*pAngle)
                        {
                        case 0:
                            newAngle = (srcX > x) ? 256 : 768;
                            break;
                        case 256:
                            newAngle = (srcY < y) ? 512 : 0;
                            break;
                        case 512:
                            newAngle = (srcX > x) ? 256 : 768;
                            break;
                        case 768:
                            newAngle = (srcY < y) ? 512 : 0;
                            break;
                        default:
                            newAngle = 512;
                            break;
                        }
                    }
                }
                else if (sprite == 57)
                {
                    pVehicle = Vehicle_GetFromId(owner);
                    vehX = pVehicle->physics_state.worldX;
                    vehY = pVehicle->physics_state.worldY;
                    pPed->sourceX = vehX;
                    pPed->sourceY = vehY;
                    pPed->targetTileX = vehX;
                    pPed->targetTileY = vehY;
                    pAngle = &pPed->physics.angle;
                    switch (*pAngle)
                    {
                    case 0:
                        newAngle = (vehX > x) ? 256 : 768;
                        break;
                    case 256:
                        newAngle = (vehY < y) ? 512 : 0;
                        break;
                    case 512:
                        newAngle = (vehX > x) ? 256 : 768;
                        break;
                    case 768:
                        newAngle = (vehY < y) ? 512 : 0;
                        break;
                    default:
                        newAngle = 512;
                        break;
                    }
                }
                else
                {
                    sx = pPed->sourceX;
                    sy = pPed->sourceY;
                    delta = pPed->turnAngleDelta;
                    pAngle = &pPed->physics.angle;
                    switch ((int16_t)(*pAngle / 64))
                    {
                    case 0:
                    case 1:
                    case 14:
                    case 15:
                        heading = 0;
                        break;
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                        heading = 256;
                        break;
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                        heading = 512;
                        break;
                    case 10:
                    case 11:
                    case 12:
                    case 13:
                        heading = 768;
                        break;
                    default:
                        heading = 0;
                        break;
                    }
                    switch (heading)
                    {
                    case 0:
                        if (sx > x)
                            newAngle = (delta >= 0) ? 256 : 768;
                        else
                            newAngle = (delta >= 0) ? 768 : 256;
                        break;
                    case 256:
                        newAngle = (sy < y) ? 512 : 0;
                        break;
                    case 512:
                        newAngle = (sx > x) ? 256 : 768;
                        break;
                    case 768:
                        newAngle = (sy < y) ? 512 : 0;
                        break;
                    default:
                        newAngle = 512;
                        break;
                    }
                }
                if (AI_CheckMovementPathClear(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ, newAngle))
                {
                    pPed->behaviorTimer = 2;
                    *pAngle = newAngle;
                    if (pPed->ownerEntityHandle != -1)
                        pPed->behaviorTimer = 2;
                }
                pPed->navigationTickCounter = 0;
            }
            pPed->navigationTickCounter++;
            if (pPed->behaviorTimer <= 0 && pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->driverActionMode = ACTION_MODE_NORMAL;
                pPed->behaviorTimer = 0;
            }
            break;
        }
        if (pPed->navigationTickCounter == 4)
        {
            owner = pPed->ownerEntityHandle;
            sprite = pPed->spriteRemap;
            if (owner != -1 && sprite != 57)
            {
                ownerHandle = owner;
                role = g_PedEntityPool[owner].ai_role;
                if ((role == PED_AI_ROLE_DRIVER || role == PED_AI_ROLE_PASSENGER) && !pPed->sourceX)
                {
                    pVehicle = Vehicle_GetFromId(g_PedEntityPool[owner].targetVehicleHandle);
                    goalX = pVehicle->physics_state.worldX;
                    goalY = pVehicle->physics_state.worldY;
                }
                else if (!pPed->sourceX)
                {
                    goalX = g_PedEntityPool[owner].physics.worldX;
                    goalY = g_PedEntityPool[owner].physics.worldY;
                }
                else
                {
                    goalX = pPed->sourceX;
                    goalY = pPed->sourceY;
                }
            }
            else if (sprite == 57)
            {
                pVehicle = Vehicle_GetFromId(owner);
                goalX = pVehicle->physics_state.worldX;
                goalY = pVehicle->physics_state.worldY;
                pPed->sourceX = goalX;
                pPed->sourceY = goalY;
                pPed->targetTileX = goalX;
                pPed->targetTileY = goalY;
            }
            else
            {
                goalX = pPed->sourceX;
                goalY = pPed->sourceY;
            }
            pPed->targetTileX = goalX;
            pPed->targetTileY = goalY;
            AI_ProcessWaypointNavigation(pPed);
            pPed->navigationTickCounter = 0;
        }
        else if (pPed->targetTileX)
        {
            AI_ProcessWaypointNavigation(pPed);
        }
        if ((int8_t)++pPed->navigationTickCounter > 4)
            pPed->navigationTickCounter = 0;
        if (pPed->waypointGoalType == GOAL_ROAD_EDGE_TARGET_3E)
        {
            tileType = (uint8_t)(g_WorldGridTileMapArray[pPed->physics.worldZ >> 22]
                [pPed->physics.worldY >> 22]
                [pPed->physics.worldX >> 22] & 0x70) >> 4;
            if (tileType == 2 && pPed->driverActionMode == 17)
                pPed->driverActionMode = 18;
        }
        switch (pPed->spriteRemap)
        {
        default:
            if (!pPed->sourceX)
            {
                ty = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY;
                tx = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX;
            }
            else
            {
                tx = pPed->sourceX;
                ty = pPed->sourceY;
            }
            dist = abs(ty - pPed->physics.worldY) >> 16;
            dx = abs(tx - pPed->physics.worldX) >> 16;
            dist = max(dist, dx);
            if (dist < 8)
            {
                pPed->movementSpeed = 0;
                pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
                if (pPed->sourceX)
                {
                    if (pPed->driverActionMode == 18 && tileType == 3)
                    {
                        pPed->driverActionMode = 16;
                        pPed->ai_role = PED_AI_ROLE_WANDERER;
                        pPed->combatState = COMBAT_STATE_NONE;
                        pPed->behaviorTimer = 100;
                        pPed->waypointGoalType = GOAL_NONE;
                        pPed->sourceX = -1;
                        pPed->sourceY = -1;
                        pPed->targetTileX = -1;
                        pPed->targetTileY = -1;
                    }
                    else
                    {
                        pPed->sourceX = 0;
                        pPed->sourceY = 0;
                        pPed->targetTileX = 0;
                        pPed->ai_role = PED_AI_ROLE_STATIONARY;
                        pPed->driverActionMode = ACTION_MODE_NORMAL;
                        pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                        pPed->movementSpeed = 0;
                        pPed->physics.angle = pPed->targetFacingAngleAtRest;
                    }
                }
            }
            else if (dist < 12)
            {
                pPed->movementSpeed = 2;
            }
            else if (dist > 24)
            {
                pPed->movementSpeed = pPed->nativeRunSpeed;
            }
            else if (!pPed->sourceX)
            {
                pPed->movementSpeed = g_PedEntityPool[pPed->ownerEntityHandle].movementSpeed;
                if (pPed->nativeRunSpeed <= pPed->movementSpeed)
                    pPed->movementSpeed = pPed->nativeRunSpeed;
                if (pPed->movementSpeed <= 0)
                    pPed->movementSpeed = 2;
            }
            else
            {
                pPed->movementSpeed = pPed->nativeRunSpeed;
            }
            break;
        case 22:
            leader = g_SocialGroupRegistry[pPed->companion_link_id].member_handles[pPed->groupSlotIndex - 1];
            dx = abs(g_PedEntityPool[leader].physics.worldX - pPed->physics.worldX) >> 16;
            dy = abs(g_PedEntityPool[leader].physics.worldY - pPed->physics.worldY) >> 16;
            if (!dx)
                dist = dy;
            else if (!dy)
                dist = dx;
            else
                dist = (int32_t)sqrt((double)(dx * dx + dy * dy));
            if (dist < 12)
            {
                pPed->movementSpeed = 0;
                pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
            }
            else if (dist > 32)
            {
                pPed->movementSpeed = pPed->nativeRunSpeed;
            }
            else
            {
                pPed->movementSpeed = g_PedEntityPool[pPed->ownerEntityHandle].movementSpeed;
                if (pPed->movementSpeed <= 0)
                    pPed->movementSpeed = 1;
            }
            break;
        case 28:
        case 29:
        case 30:
        case 43:
        case 45:
        case 47:
            pOwner = &g_PedEntityPool[pPed->ownerEntityHandle];
            role = g_PedEntityPool[pPed->ownerEntityHandle].ai_role;
            if (role != PED_AI_ROLE_DRIVER && role != PED_AI_ROLE_PASSENGER)
            {
                tx = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX;
                ty = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY;
            }
            else
            {
                pVehicle = Vehicle_GetFromId(pOwner->targetVehicleHandle);
                tx = pVehicle->physics_state.worldX;
                ty = pVehicle->physics_state.worldY;
            }
            dist = abs(ty - pPed->physics.worldY) >> 16;
            dx = abs(tx - pPed->physics.worldX) >> 16;
            dist = max(dist, dx);
            if (dist < 32)
            {
                pPed->movementSpeed = 0;
                if (pPed->equipped_weapon_type != 2)
                    pPed->burstCooldownTimer = 0;
            }
            else
            {
                role = g_PedEntityPool[pPed->ownerEntityHandle].ai_role;
                if (role != PED_AI_ROLE_DRIVER && role != PED_AI_ROLE_PASSENGER)
                {
                    if (dist > 64)
                    {
                        if (pPed->activeState != PED_STATE_IDLE_COOLDOWN && pPed->activeState != PED_STATE_UNKNOWN_63)
                            pPed->movementSpeed = pPed->nativeRunSpeed;
                        else
                            pPed->movementSpeed = 0;
                    }
                    else if (pPed->activeState != PED_STATE_IDLE_COOLDOWN && pPed->activeState != PED_STATE_UNKNOWN_63)
                    {
                        pPed->movementSpeed = g_PedEntityPool[ownerHandle].movementSpeed;
                        if (pPed->movementSpeed == 4)
                            pPed->movementSpeed = 3;
                        if (pPed->movementSpeed <= 0)
                            pPed->movementSpeed = 2;
                    }
                    else
                    {
                        pPed->movementSpeed = 0;
                    }
                }
                else if (dist < 96)
                {
                    pPed->movementSpeed = 0;
                    if (pPed->equipped_weapon_type != 2)
                        pPed->burstCooldownTimer = 0;
                }
                else
                {
                    pPed->movementSpeed = pPed->nativeRunSpeed;
                }
            }
            break;
        case 31:
        case 33:
            pPed->waypointGoalType = GOAL_NONE;
            role = g_PedEntityPool[pPed->ownerEntityHandle].ai_role;
            if (role != PED_AI_ROLE_DRIVER)
            {
                tx = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX;
                ty = g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY;
            }
            else
            {
                pVehicle = Vehicle_GetFromId(g_PedEntityPool[pPed->ownerEntityHandle].targetVehicleHandle);
                tx = pVehicle->physics_state.worldX;
                ty = pVehicle->physics_state.worldY;
            }
            dist = abs(ty - pPed->physics.worldY) >> 16;
            dx = abs(tx - pPed->physics.worldX) >> 16;
            dist = max(dist, dx);
            if (dist < 20)
            {
                owner = pPed->ownerEntityHandle;
                if ((g_PedEntityPool[owner].activeState < PED_STATE_EXITING_VEHICLE
                        || g_PedEntityPool[owner].activeState == PED_STATE_IDLE_STAND_WAIT
                        || g_PedEntityPool[owner].activeState == PED_STATE_UNARMED_HIT_1
                        || g_PedEntityPool[owner].activeState == PED_STATE_IDLE_COOLDOWN
                        || g_PedEntityPool[owner].activeState == PED_STATE_UNKNOWN_63)
                    && g_PedEntityPool[owner].ai_role != PED_AI_ROLE_DRIVER
                    && abs(pPed->physics.worldZ - g_PedEntityPool[owner].physics.worldZ) < 500000
                    && g_PedEntityPool[owner].ai_role != PED_AI_ROLE_TRAIN)
                {
                    pPed->activeState = PED_STATE_CLOSE_DOOR_PASS_WAIT;
                    pPed->dwell_frame_timer = 0;
                    g_PedEntityPool[owner].movementSpeed = 0;
                    pPed->activeState = PED_STATE_CLOSE_DOOR_PASS_WAIT;
                    g_PedEntityPool[pPed->ownerEntityHandle].activeState = PED_STATE_STAND_UP_COOLDOWN;
                    g_PedEntityPool[pPed->ownerEntityHandle].isActivelyFiring = 0;
                    pPed->targetTileX = 0;
                    pPed->physics.angle = Math_Atan2_FixedPoint(
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldY - pPed->physics.worldY,
                        g_PedEntityPool[pPed->ownerEntityHandle].physics.worldX - pPed->physics.worldX);
                    g_PedEntityPool[pPed->ownerEntityHandle].physics.groundZ--;
                    g_PedEntityPool[pPed->ownerEntityHandle].ai_role = PED_AI_ROLE_ARRESTED;
                    Audio_PlayLocalizedAmbientSfx(
                        pPed->physics.worldX,
                        pPed->physics.worldY,
                        pPed->physics.worldZ,
                        21,
                        pPed->entity_id);
                    g_PedEntityPool[pPed->ownerEntityHandle].targetTileX = -1;
                    pPed->ai_role = PED_AI_ROLE_STATIONARY;
                    pPed->combatState = PED_BEHAVIOR_COMBAT_READY;
                    pPed->spriteRemap = 33;
                    pPed->burstCooldownTimer = 200;
                    pPed->isActivelyFiring = 0;
                }
            }
            if (dist < 32)
            {
                pPed->burstCooldownTimer = 100;
                pPed->movementSpeed = 3;
            }
            else if (dist > 200)
            {
                pPed->movementSpeed = 5;
            }
            else if (dist < 64)
            {
                pPed->movementSpeed = 3;
            }
            else
            {
                pPed->movementSpeed = 4;
            }
            break;
        case 39:
        case 40:
            pVehicle = Vehicle_GetFromId(pPed->targetVehicleHandle);
            if (pVehicle->car_vtype != V_MOTORCYCLE)
            {
                Ped_LockRouteToPassengerDoor(pPed);
            }
            else
            {
                pPed->sourceX = pVehicle->physics_state.worldX;
                pPed->sourceY = pVehicle->physics_state.worldY;
                pPed->targetTileX = pVehicle->physics_state.worldX;
                pPed->targetTileY = pVehicle->physics_state.worldY;
            }
            dz = abs(pPed->physics.worldZ - pVehicle->physics_state.worldZ);
            dist = abs(pPed->sourceX - pPed->physics.worldX) >> 16;
            dy = abs(pPed->sourceY - pPed->physics.worldY) >> 16;
            dist = max(dist, dy);
            if (dist > 16 || pVehicle->is_law_enforcement_lockable == 1 || dz >= 500000)
            {
                pPed->movementSpeed = 4;
                pPed->passengerSlotEntityId = -1;
            }
            else
            {
                owner = pPed->ownerEntityHandle;
                if (owner != -1 && g_PedEntityPool[owner].ai_role == PED_AI_ROLE_ARRESTED)
                {
                    pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
                }
                else if (pPed->spriteRemap == 39)
                {
                    if (!pVehicle->is_law_enforcement_lockable
                        && !Player_IsImmuneToArrest(Player_FindWithPedHandle(owner)))
                    {
                        pPed->ai_role = PED_AI_ROLE_COP_ARRESTING;
                        pPed->spriteRemap = 38;
                        pPed->driverActionMode = ACTION_MODE_NORMAL;
                        pPed->combatState = COMBAT_STATE_NONE;
                        pPed->waypointGoalType = GOAL_NONE;
                        pPed->targetTileX = 0;
                        if (pVehicle->car_vtype == V_MOTORCYCLE)
                        {
                            pVehicle->is_law_enforcement_lockable = 1;
                            pVehicle->currentVelocitySigned = 0;
                            pVehicle->is_emergency_braking = 0;
                            pVehicle->is_handbrake_active = 1;
                            driver = pVehicle->currentDriverEntityHandle;
                            if (driver > -1)
                                g_PedEntityPool[driver].occupant_anim_state = 1;
                            pPed->movementSpeed = 0;
                            pPed->occupant_anim_state = 1;
                            Player_FinalizeVehicleExitHandshake(pVehicle->currentDriverEntityHandle, pVehicle->vehicle_id);
                            Audio_PlayLocalizedAmbientSfx(
                                pPed->physics.worldX,
                                pPed->physics.worldY,
                                pPed->physics.worldZ,
                                21,
                                pPed->entity_id);
                            g_PedEntityPool[pVehicle->currentDriverEntityHandle].activeState = PED_STATE_CARJACKED_FALL_1;
                            pPed->targetTileX = 0;
                            pPed->waypointGoalType = GOAL_WALK_TO_POINT;
                            pPed->movementSpeed = 0;
                        }
                        else
                        {
                            pVehicle->is_law_enforcement_lockable = 1;
                            driver = pVehicle->currentDriverEntityHandle;
                            if (driver > -1)
                                g_PedEntityPool[driver].occupant_anim_state = 1;
                            pPed->occupant_anim_state = 1;
                            pPed->activeState = PED_STATE_ENTER_CAR_DR_WAIT;
                            pPed->passengerSlotEntityId = pVehicle->currentDriverEntityHandle;
                            pPed->targetTileX = 0;
                            pPed->waypointGoalType = GOAL_WALK_TO_POINT;
                            pPed->movementSpeed = 0;
                            doorSide = pVehicle->door_rpy - 4;
                            doorFwd = pVehicle->door_rpx;
                            doorX = pVehicle->physics_state.worldX
                                + doorFwd * g_SineTable[pVehicle->physics_state.angle & 0x3FF]
                                + doorSide * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF];
                            doorY = pVehicle->physics_state.worldY
                                + doorFwd * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256]
                                + doorSide * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
                            pPed->physics.angle = pVehicle->physics_state.angle;
                            if (((doorX ^ pPed->physics.worldX) & 0xFF800000) != 0
                                || ((doorY ^ pPed->physics.worldY) & 0xFF800000) != 0)
                            {
                                Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                                SpatialGrid_RegisterObject(
                                    SPATIAL_TYPE_PED,
                                    pPed->entity_id,
                                    pPed,
                                    &pPed->physics,
                                    doorX,
                                    doorY);
                            }
                            pPed->physics.worldX = doorX;
                            pPed->physics.worldY = doorY;
                        }
                    }
                }
                else if (!pVehicle->is_law_enforcement_lockable)
                {
                    vehicleId = pPed->targetVehicleHandle;
                    pPed->hasArrivedAtWaypoint = 0;
                    pPed->movementSpeed = 0;
                    pVehicle = Vehicle_GetFromId(vehicleId);
                    pPed->targetVehicleHandle = vehicleId;
                    pPed->physics.angle = pVehicle->physics_state.angle;
                    pVehicle->aiActionOverrideState = 0;
                    pVehicle->is_emergency_braking = 0;
                    pPed->passengerSlotEntityId = pVehicle->currentDriverEntityHandle;
                    Vehicle_AssignDriverAndHandleCarjacking(pVehicle, pPed->entity_id);
                    pPed->combatState = PED_BEHAVIOR_VEHICLE_BOARDING;
                    pPed->driverActionMode = ACTION_MODE_NORMAL;
                    pPed->ai_role = PED_AI_ROLE_DRIVER;
                }
            }
            break;
        case 50:
            break;
        case 52:
        case 53:
            if (pPed->spriteRemap == 52)
            {
                Vehicle_GetFromId(pPed->targetVehicleHandle);
                Ped_LockRouteToVehicleDoor(pPed);
            }
            else
            {
                Vehicle_GetFromId(pPed->targetVehicleHandle);
                Ped_LockRouteToPassengerDoor(pPed);
            }
            pVehicle = Vehicle_GetFromId(pPed->targetVehicleHandle);
            dist = abs(pPed->sourceX - pPed->physics.worldX) >> 16;
            dy = abs(pPed->sourceY - pPed->physics.worldY) >> 16;
            dist = max(dist, dy);
            if (dist > 16 || pPed->combatState == PED_BEHAVIOR_VEHICLE_DODGE)
            {
                pPed->movementSpeed = 4;
                pPed->passengerSlotEntityId = -1;
            }
            else if (pPed->spriteRemap == 52)
            {
                if (!pVehicle->is_law_enforcement_lockable)
                {
                    pPed->hasArrivedAtWaypoint = 0;
                    pPed->movementSpeed = 0;
                    pPed->passengerSlotEntityId = -3;
                    pPed->activeState = PED_STATE_WALK_1;
                    AI_ProcessVehicleEntrySequence(pPed);
                }
            }
            else if (!pVehicle->is_law_enforcement_lockable)
            {
                vehicleId = pPed->targetVehicleHandle;
                pPed->hasArrivedAtWaypoint = 0;
                pPed->movementSpeed = 0;
                pVehicle = Vehicle_GetFromId(vehicleId);
                pPed->targetVehicleHandle = vehicleId;
                pPed->physics.angle = pVehicle->physics_state.angle;
                pVehicle->aiActionOverrideState = 0;
                pVehicle->is_emergency_braking = 0;
                pPed->passengerSlotEntityId = pVehicle->currentDriverEntityHandle;
                Vehicle_AssignDriverAndHandleCarjacking(pVehicle, pPed->entity_id);
                pPed->combatState = PED_BEHAVIOR_VEHICLE_BOARDING;
                pPed->driverActionMode = ACTION_MODE_NORMAL;
                pPed->ai_role = PED_AI_ROLE_DRIVER;
            }
            break;
        case 57:
            pVehicle = Vehicle_GetFromId(pPed->ownerEntityHandle);
            dist = abs(pVehicle->physics_state.worldY - pPed->physics.worldY) >> 16;
            dx = abs(pVehicle->physics_state.worldX - pPed->physics.worldX) >> 16;
            dist = max(dist, dx);
            if (dist < 48)
            {
                pPed->burstCooldownTimer = 0;
                pPed->movementSpeed = 0;
            }
            else if (pPed->activeState != PED_STATE_IDLE_COOLDOWN && pPed->activeState != PED_STATE_UNKNOWN_63)
            {
                pPed->movementSpeed = pPed->nativeRunSpeed;
            }
            else
            {
                pPed->movementSpeed = 0;
            }
            break;
        }
        break;
    case PED_AI_ROLE_VERTICAL_GAP_0A:
        if (pPed->movementSpeed > 0)
            pPed->movementSpeed = 2;
        else
            pPed->movementSpeed = -2;
        pPed->healthPercent -= 2;
        break;
    }
    role = pPed->ai_role;
    if (role != PED_AI_ROLE_UNKNOWN_0E
        && role != PED_AI_ROLE_UNKNOWN_5
        && role != PED_AI_ROLE_FLEEING
        && pPed->driverActionMode != 13
        && pPed->combatState != PED_BEHAVIOR_COMBAT_ATTACK_WAIT
        && role != PED_AI_ROLE_FOLLOW_TARGET
        && role != PED_AI_ROLE_VERTICAL_GAP_0A
        && role != PED_AI_ROLE_COP_ARRESTING
        && pPed->activeState < PED_STATE_CAR_HIT_SLIDE_1
        && pPed->spriteRemap != 35)
    {
        switch (pPed->combatState)
        {
        case 2:
            if (pPed->spriteRemap == 36)
            {
                pPed->combatState = 5;
            }
            else if (Math_GetRandomShort() > 20000
                && pPed->driverActionMode != 12
                && Map_GetBlockLidPropertyAtWorldPos(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) != 62)
            {
                oldDelta = pPed->turnAngleDelta;
                pPed->turnAngleDelta = Math_GetRandomShort() % 64 - 32;
                if (oldDelta < 0 && pPed->turnAngleDelta < 0)
                    pPed->turnAngleDelta = abs(pPed->turnAngleDelta);
                if (oldDelta > 0 && pPed->turnAngleDelta > 0)
                    pPed->turnAngleDelta = -pPed->turnAngleDelta;
                pPed->physics.angle = (pPed->physics.angle + pPed->turnAngleDelta) & 0x3FF;
            }
            break;
        case 4:
            if (pPed->behaviorTimer)
            {
                pPed->movementSpeed = 2;
                if (Math_GetRandomShort() > 20000)
                {
                    oldDelta = pPed->turnAngleDelta;
                    pPed->turnAngleDelta = Math_GetRandomShort() % 64 - 32;
                    if (oldDelta < 0 && pPed->turnAngleDelta < 0)
                        pPed->turnAngleDelta = abs(pPed->turnAngleDelta);
                    if (oldDelta > 0 && pPed->turnAngleDelta > 0)
                        pPed->turnAngleDelta = -pPed->turnAngleDelta;
                    pPed->physics.angle = (pPed->physics.angle + pPed->turnAngleDelta) & 0x3FF;
                }
            }
            else
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->movementSpeed = 1;
            }
            break;
        case 5:
            if (!pPed->behaviorTimer && pPed->spriteRemap != 36)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->movementSpeed = 1;
            }
            else
            {
                pPed->movementSpeed = 3;
                if (Math_GetRandomShort() > 20000 && pPed->spriteRemap != 36)
                {
                    oldDelta = pPed->turnAngleDelta;
                    pPed->turnAngleDelta = Math_GetRandomShort() % 64 - 32;
                    if (oldDelta < 0 && pPed->turnAngleDelta < 0)
                        pPed->turnAngleDelta = abs(pPed->turnAngleDelta);
                    if (oldDelta > 0 && pPed->turnAngleDelta > 0)
                        pPed->turnAngleDelta = -pPed->turnAngleDelta;
                    pPed->physics.angle = (pPed->physics.angle + pPed->turnAngleDelta) & 0x3FF;
                }
            }
            break;
        case 7:
            oldDelta = pPed->turnAngleDelta;
            pPed->turnAngleDelta = Math_GetRandomShort() % 64 - 32;
            if (oldDelta < 0 && pPed->turnAngleDelta < 0)
                pPed->turnAngleDelta = abs(pPed->turnAngleDelta);
            if (oldDelta > 0 && pPed->turnAngleDelta > 0)
                pPed->turnAngleDelta = -pPed->turnAngleDelta;
            pPed->movementSpeed = 1;
            pPed->behaviorTimer = 0;
            pPed->physics.angle = (pPed->physics.angle + pPed->turnAngleDelta) & 0x3FF;
            break;
        case 8:
            keepStill = false;
            if (pPed->isImmuneToCulling == 1)
                keepStill = true;
            switch (pPed->spriteRemap)
            {
            case 24:
            case 26:
            case 27:
            case 32:
            case 41:
            case 44:
            case 46:
            case 51:
                keepStill = true;
                break;
            }
            if (keepStill != true)
            {
                if (!pPed->behaviorTimer && role != PED_AI_ROLE_STATIONARY)
                {
                    pPed->angularSteeringVelocity = 0;
                    pPed->hasArrivedAtWaypoint = 0;
                    pPed->combatState = COMBAT_STATE_NONE;
                    pPed->activeState = PED_STATE_WALK_1;
                    pPed->movementSpeed = 1;
                    pPed->activeState = PED_STATE_WALK_1;
                }
                else
                {
                    pPed->movementSpeed = 0;
                    pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
                    if (pPed->spriteRemap != 35)
                    {
                        if (!g_GlobalIdleFidgetLock)
                        {
                            if (Math_GetRandomShort() < 10000)
                            {
                                pPed->physics.angle = (pPed->physics.angle - 32) & 0x3FF;
                                g_GlobalIdleFidgetLock = 1;
                            }
                            else if (Math_GetRandomShort() > 20000)
                            {
                                pPed->physics.angle = (pPed->physics.angle + 32) & 0x3FF;
                                g_GlobalIdleFidgetLock = 1;
                            }
                        }
                        else if (Math_GetRandomShort() < 16000)
                        {
                            g_GlobalIdleFidgetLock = 0;
                        }
                    }
                }
            }
            break;
        case 9:
            if (!pPed->behaviorTimer)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->behaviorTimer = 100;
                pPed->physics.angle = (pPed->physics.angle + 128) & 0x3FF;
                switch ((int16_t)(pPed->physics.angle / 128))
                {
                case 0:
                case 7:
                    pPed->physics.angle = 0;
                    break;
                case 1:
                case 2:
                    pPed->physics.angle = 256;
                    break;
                case 3:
                case 4:
                    pPed->physics.angle = 512;
                    break;
                case 5:
                case 6:
                    pPed->physics.angle = 768;
                    break;
                }
                if (pPed->spriteRemap == 36)
                    pPed->combatState = 5;
            }
            break;
        case 10:
            if (!pPed->behaviorTimer)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->behaviorTimer = 100;
                pPed->physics.angle = (pPed->physics.angle - 128) & 0x3FF;
                switch ((int16_t)(pPed->physics.angle / 128))
                {
                case 0:
                case 7:
                    pPed->physics.angle = 0;
                    break;
                case 1:
                case 2:
                    pPed->physics.angle = 256;
                    break;
                case 3:
                case 4:
                    pPed->physics.angle = 512;
                    break;
                case 5:
                case 6:
                    pPed->physics.angle = 768;
                    break;
                }
                if (pPed->spriteRemap == 36)
                    pPed->combatState = 5;
            }
            break;
        case 12:
            if (!pPed->behaviorTimer)
            {
                pPed->behaviorTimer = 100;
                pPed->physics.angle = (pPed->physics.angle - 128) & 0x3FF;
                switch ((int16_t)(pPed->physics.angle / 128))
                {
                case 0:
                case 7:
                    pPed->physics.angle = 0;
                    break;
                case 1:
                case 2:
                    pPed->physics.angle = 256;
                    break;
                case 3:
                case 4:
                    pPed->physics.angle = 512;
                    break;
                case 5:
                case 6:
                    pPed->physics.angle = 768;
                    break;
                }
            }
            break;
        case 13:
            if (!pPed->behaviorTimer)
            {
                pPed->combatState = COMBAT_STATE_NONE;
                pPed->behaviorTimer = 100;
                switch ((int16_t)(pPed->physics.angle / 128))
                {
                case 0:
                case 7:
                    pPed->physics.angle = 0;
                    break;
                case 1:
                case 2:
                    pPed->physics.angle = 256;
                    break;
                case 3:
                case 4:
                    pPed->physics.angle = 512;
                    break;
                case 5:
                case 6:
                    pPed->physics.angle = 768;
                    break;
                }
            }
            break;
        case 21:
        case 22:
        case 23:
        case 24:
            pPed->movementSpeed = 0;
            break;
        }
    }
    *outNextX = pPed->physics.worldX + pPed->movementSpeed * g_SineTable[pPed->physics.angle];
    *outNextY = pPed->physics.worldY + pPed->movementSpeed * g_SineTable[pPed->physics.angle + 256];
}

//----- (0044CF80) --------------------------------------------------------
void AI_ProcessPedestrianProximity(PedEntityStruct* pVehicle, PedEntityStruct* pObject)
{
    int16_t avoidanceAngle; // bx
    CombatStateEnum combatState; // eax
    int16_t angle; // eax
    int16_t cardinalAngle; // bp
    int16_t alignedX; // ax
    int16_t tileOffsetX; // cx
    int16_t alignedY; // ax
    int16_t tileOffsetY; // dx
    int32_t objectCoordinate; // ebp
    int32_t nextWorldY; // ebp
    int32_t nextWorldX; // [esp+10h] [ebp-4h]

    avoidanceAngle = 0;
    if (pVehicle->movementSpeed < 2)
    {
        if (pObject->isPlayerControlled != 1 && pObject->driverActionMode == ACTION_MODE_NORMAL && !pObject->targetTileX)
        {
            combatState = pObject->combatState;
            if (combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT && combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
            {
                angle = Math_Atan2_FixedPoint(
                    pVehicle->physics.worldY - pObject->physics.worldY,
                    pVehicle->physics.worldX - pObject->physics.worldX) & 0x3FF;
                switch (angle / 128)
                {
                default:
                    pObject->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                    pObject->physics.angle = (pObject->physics.angle - 128) & 0x3FF;
                    switch (pObject->movementSpeed)
                    {
                    case 0:
                        pObject->behaviorTimer = 0;
                        break;
                    case 1:
                        pObject->behaviorTimer = 24;
                        break;
                    case 2:
                        pObject->behaviorTimer = 12;
                        break;
                    case 3:
                        pObject->behaviorTimer = 8;
                        break;
                    case 4:
                        pObject->behaviorTimer = 4;
                        break;
                    default:
                        return;
                    }
                    break;
                case 1:
                case 3:
                case 5:
                case 7:
                    pObject->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                    pObject->physics.angle = (pObject->physics.angle + 128) & 0x3FF;
                    switch (pObject->movementSpeed)
                    {
                    case 0:
                        pObject->behaviorTimer = 0;
                        break;
                    case 1:
                        pObject->behaviorTimer = 16;
                        break;
                    case 2:
                        pObject->behaviorTimer = 12;
                        break;
                    case 3:
                        pObject->behaviorTimer = 8;
                        break;
                    case 4:
                        pObject->behaviorTimer = 4;
                        break;
                    default:
                        return;
                    }
                    break;
                }
            }
        }
    }
    else
    {
        angle = pVehicle->physics.angle;
        pVehicle->movementSpeed = 0;
        switch (angle / 64)
        {
        case 0:
        case 1:
        case 0xE:
        case 0xF:
            cardinalAngle = 0;
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            cardinalAngle = 256;
            break;
        case 6:
        case 7:
        case 8:
        case 9:
            cardinalAngle = 512;
            break;
        case 0xA:
        case 0xB:
        case 0xC:
        case 0xD:
            cardinalAngle = 768;
            break;
        default:
            cardinalAngle = 0;
            break;
        }
        Collision_UnregisterObjectFromGrid(pObject, &pObject->physics);
        tileOffsetX = pObject->physics.worldX >> 16;
        tileOffsetY = pObject->physics.worldY >> 16;
        alignedX = tileOffsetX & ~0x3F;
        tileOffsetX -= alignedX;
        alignedY = tileOffsetY & ~0x3F;
        tileOffsetY -= alignedY;
        switch (cardinalAngle)
        {
        case 0:
            objectCoordinate = pObject->physics.worldX;
            if (pVehicle->physics.worldX > objectCoordinate)
            {
                if (tileOffsetX < 8)
                    avoidanceAngle = 128;
                else
                    avoidanceAngle = 896;
            }
            else
            {
                if (tileOffsetX > 52)
                    avoidanceAngle = 896;
                else
                    avoidanceAngle = 128;
            }
            break;
        case 256:
            objectCoordinate = pObject->physics.worldY;
            if (pVehicle->physics.worldY > objectCoordinate)
            {
                if (tileOffsetY < 8)
                    avoidanceAngle = 128;
                else
                    avoidanceAngle = 384;
            }
            else
            {
                if (tileOffsetY > 52)
                    avoidanceAngle = 384;
                else
                    avoidanceAngle = 128;
            }
            break;
        case 512:
            objectCoordinate = pObject->physics.worldX;
            if (pVehicle->physics.worldX > objectCoordinate)
            {
                if (tileOffsetX < 8)
                    avoidanceAngle = 384;
                else
                    avoidanceAngle = 640;
            }
            else
            {
                if (tileOffsetX > 58)
                    avoidanceAngle = 640;
                else
                    avoidanceAngle = 384;
            }
            break;
        case 768:
            objectCoordinate = pObject->physics.worldY;
            if (pVehicle->physics.worldY > objectCoordinate)
            {
                if (tileOffsetY < 8)
                    avoidanceAngle = 896;
                else
                    avoidanceAngle = 640;
            }
            else
            {
                if (tileOffsetY > 52)
                    avoidanceAngle = 896;
                else
                {
                    /* Retail uses 650 at 0044D277. */
                    avoidanceAngle = 650;
                }
            }
            break;
        }
        if (tileOffsetX < 8)
            avoidanceAngle = 256;
        if (tileOffsetX > 52)
            avoidanceAngle = 768;
        if (tileOffsetY < 8)
            avoidanceAngle = 0;
        if (tileOffsetY > 52)
            avoidanceAngle = 512;
        nextWorldX = pObject->physics.worldX + 4 * g_SineTable[avoidanceAngle];
        nextWorldY = pObject->physics.worldY + 4 * g_SineTable[avoidanceAngle + 256];
        pVehicle->movementSpeed = 1;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            pObject->entity_id,
            pObject,
            &pObject->physics,
            nextWorldX,
            nextWorldY);
        pObject->physics.angle = avoidanceAngle;
        pObject->physics.worldX = nextWorldX;
        pObject->physics.worldY = nextWorldY;
    }
}

//----- (0044D380) --------------------------------------------------------
void AI_ProcessObjectCollisionResponse(PedEntityStruct* a1, GlobalObjectEntry* a2)
{
    int16_t angle; // bx
    int8_t v5; // cl
    int16_t v6; // ax
    CollisionFootprint3D* v8; // esi
    int8_t v9; // al
    bool v10; // al
    int16_t v18; // ax
    int16_t relAngle;
    int32_t dodgeX;

    switch (a2->objectTypeId)
    {
    case 6:
    case 7:
    case 0x18:
        if (a1->isPlayerControlled == 1)
        {
            a1->movementSpeed = 0;
        }
        else
        {
            v6 = (a1->physics.angle - 256) & 0x3FF;
            a1->physics.angle = v6;
            switch (v6 / 128)
            {
            case 0:
            case 7:
                a1->physics.angle = 0;
                break;
            case 1:
            case 2:
                a1->physics.angle = 256;
                break;
            case 3:
            case 4:
                a1->physics.angle = 512;
                break;
            case 5:
            case 6:
                a1->physics.angle = 768;
                break;
            default:
                return;
            }
        }
        break;
    case 0x28:
        return;
    case 0x4E:
    case 0x4F:
    case 0x50:
    case 0x51:
    case 0x53:
    case 0x5F:
    case 0x60:
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x65:
        v18 = Player_FindWithPedHandle(a1->entity_id);
        if (v18 != -1)
            Player_CollectMapObjectPickup(v18, a2->physics.worldX, a2->physics.worldY, 2);
        break;
    default:
        if (a1->isPlayerControlled != 1 && a1->driverActionMode == ACTION_MODE_NORMAL && !a1->targetTileX)
        {
            if (a1->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT && a1->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
            {
                angle = a1->physics.angle;
                relAngle = (Math_Atan2_FixedPoint(
                    a2->physics.worldY - a1->physics.worldY,
                    a2->physics.worldX - a1->physics.worldX)
                    - a2->physics.angle)
                    & 0x3FF;
                switch (relAngle / 128)
                {
                case 1:
                case 3:
                case 5:
                case 7:
                    v5 = 1;
                    a1->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                    v6 = (a1->physics.angle + 128) & 0x3FF;
                    a1->physics.angle = v6;
                    if (a1->movementSpeed < 0)
                        v5 = -1;
                    dodgeX = a1->physics.worldX + 4 * v5 * g_SineTable[v6];
                    v8 = Collision_BuildBoundingMatrix(
                        dodgeX,
                        a1->physics.worldY + 4 * v5 * g_SineTable[v6 + 256],
                        a1->physics.worldZ,
                        4,
                        4,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                    Collision_UpdateActiveAABB(v8);
                    v9 = 0;
                    do
                    {
                        if ((g_WorldGridTileMapArray[0][v8->corner_y[v9] >> 22][(v8->corner_x[v9] >> 22)
                            + ((int32_t)(a1->physics.worldZ & 0xFFC0003F) >> 6)]
                            & 0x70) == 0x50)
                        {
                            v10 = 0;
                            goto LABEL_29;
                        }
                    } while (++v9 < 3);
                    v10 = Collision_TestFootprintAgainstWalls(v8, 0) == -1;
                LABEL_29:
                    if (!v10)
                    {
                        a1->physics.angle = angle;
                    }
                    else
                    {
                        switch (a1->movementSpeed)
                        {
                        case 0:
                            a1->behaviorTimer = 0;
                            break;
                        case 1:
                            a1->behaviorTimer = 16;
                            break;
                        case 2:
                            a1->behaviorTimer = 12;
                            break;
                        case 3:
                            a1->behaviorTimer = 8;
                            break;
                        case 4:
                            a1->behaviorTimer = 4;
                            break;
                        default:
                            return;
                        }
                    }
                    break;
                default:
                    v5 = 1;
                    a1->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                    v6 = (a1->physics.angle - 128) & 0x3FF;
                    a1->physics.angle = v6;
                    if (a1->movementSpeed < 0)
                        v5 = -1;
                    dodgeX = a1->physics.worldX + 4 * v5 * g_SineTable[v6];
                    v8 = Collision_BuildBoundingMatrix(
                        dodgeX,
                        a1->physics.worldY + 4 * v5 * g_SineTable[v6 + 256],
                        a1->physics.worldZ,
                        4,
                        4,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                    Collision_UpdateActiveAABB(v8);
                    v9 = 0;
                    do
                    {
                        if ((g_WorldGridTileMapArray[0][v8->corner_y[v9] >> 22][(v8->corner_x[v9] >> 22)
                            + ((int32_t)(a1->physics.worldZ & 0xFFC0003F) >> 6)]
                            & 0x70) == 0x50)
                        {
                            v10 = 0;
                            goto LABEL_14;
                        }
                    } while (++v9 < 3);
                    v10 = Collision_TestFootprintAgainstWalls(v8, 0) == -1;
                LABEL_14:
                    if (!v10)
                    {
                        a1->physics.angle = angle;
                    }
                    else
                    {
                        switch (a1->movementSpeed)
                        {
                        case 0:
                            a1->behaviorTimer = 0;
                            break;
                        case 1:
                            a1->behaviorTimer = 24;
                            break;
                        case 2:
                            a1->behaviorTimer = 12;
                            break;
                        case 3:
                            a1->behaviorTimer = 8;
                            break;
                        case 4:
                            a1->behaviorTimer = 4;
                            break;
                        default:
                            return;
                        }
                    }
                    break;
                }
            }
        }
        break;
    }
}

//----- (0044D820) --------------------------------------------------------
bool Map_CheckVerticalLayerPassability(int32_t worldX, int32_t worldY, uint32_t worldZ)
{
    int32_t row;
    int16_t tile;
    int32_t upZ;
    int8_t i;
    int32_t downZ;
    int16_t layer;
    uint32_t meta;
    int32_t col;

    upZ = worldZ;
    i = 0;
    downZ = worldZ;
    row = worldY >> 22;
    col = worldX >> 22;
    do
    {
        tile = (uint8_t)(g_WorldGridTileMapArray[upZ >> 22][row][col] & 0x70) >> 4;
        if (!tile)
            upZ += 0x400000;
        ++i;
    } while (!tile && i < 2 && upZ < 0x1400000);
    layer = (upZ >> 22) + 1;
    if (layer > 5)
    {
        layer = 5;
        upZ = 0x13E0000;
    }
    if (layer < 1)
        upZ = 0x3E0000;
    tile = (uint8_t)(g_WorldGridTileMapArray[upZ >> 22][row][col] & 0x70) >> 4;
    meta = (Map_GetTileMetaData(worldX, worldY, upZ) & 0x3F00) >> 8;
    if (tile == 5)
        return 0;
    if (tile && meta)
        return meta != 0;
    i = 0;
    do
    {
        tile = (uint8_t)(g_WorldGridTileMapArray[downZ >> 22][row][col] & 0x70) >> 4;
        if (!tile)
            downZ -= 0x400000;
        ++i;
    } while (!tile && i < 2 && downZ > 0x400000);
    layer = (downZ >> 22) + 1;
    if (layer > 5)
    {
        layer = 5;
        downZ = 0x13E0000;
    }
    if (layer < 1)
        downZ = 0x3E0000;
    tile = (uint8_t)(g_WorldGridTileMapArray[downZ >> 22][row][col] & 0x70) >> 4;
    meta = (Map_GetTileMetaData(worldX, worldY, downZ) & 0x3F00) >> 8;
    if (tile == 5)
        return 0;
    if (!tile)
        return 0;
    if (meta)
        return 1;
    /* Retail tests meta again here; it is zero on this path, so this returns 1. */
    return meta == 0;
}

//----- (0044D9E0) --------------------------------------------------------
void Entity_SnapToLinearNavigationRail(int16_t slopeType, PedEntityStruct* pPed)
{
    int8_t railAxis = 0;

    switch (slopeType)
    {
    case 0:
        return;
    case 1:
        railAxis = 1;
        break;
    case 2:
        railAxis = 1;
        break;
    case 3:
        railAxis = 3;
        break;
    case 4:
        railAxis = 3;
        break;
    case 5:
        railAxis = 4;
        break;
    case 6:
        railAxis = 4;
        break;
    case 7:
        railAxis = 2;
        break;
    case 8:
        railAxis = 2;
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        railAxis = 1;
        break;
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        railAxis = 3;
        break;
    case 25:
        railAxis = 4;
        break;
    case 26:
        railAxis = 4;
        break;
    case 27:
        railAxis = 4;
        break;
    case 28:
        railAxis = 4;
        break;
    case 29:
        railAxis = 4;
        break;
    case 30:
        railAxis = 4;
        break;
    case 31:
        railAxis = 4;
        break;
    case 32:
        railAxis = 4;
        break;
    case 33:
        railAxis = 2;
        break;
    case 34:
        railAxis = 2;
        break;
    case 35:
        railAxis = 2;
        break;
    case 36:
        railAxis = 2;
        break;
    case 37:
        railAxis = 2;
        break;
    case 38:
        railAxis = 2;
        break;
    case 39:
        railAxis = 2;
        break;
    case 40:
        railAxis = 2;
        break;
    case 41:
        railAxis = 1;
        break;
    case 42:
        railAxis = 3;
        break;
    case 43:
        railAxis = 4;
        break;
    case 44:
        railAxis = 2;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 84, slopeType);
        break;
    }

    switch (railAxis)
    {
    case 1:
    case 3:
        switch ((int8_t)(pPed->physics.angle / 128))
        {
        case 0:
        case 7:
            pPed->physics.angle = 0;
            break;
        case 1:
        case 2:
            pPed->physics.angle = 0;
            break;
        case 3:
        case 4:
            pPed->physics.angle = 512;
            break;
        case 5:
        case 6:
            pPed->physics.angle = 512;
            break;
        }
        break;
    case 2:
    case 4:
        switch ((int8_t)(pPed->physics.angle / 128))
        {
        case 0:
        case 7:
            pPed->physics.angle = 256;
            break;
        case 1:
        case 2:
            pPed->physics.angle = 256;
            break;
        case 3:
        case 4:
            pPed->physics.angle = 768;
            break;
        case 5:
        case 6:
            pPed->physics.angle = 768;
            break;
        }
        break;
    }
}

//----- (0044DC10) --------------------------------------------------------
bool AI_EvaluateTrajectorySafety(
    CollisionFootprint3D* pTrail,
    PedEntityStruct* param_2,
    int* unused,
    uint32_t* statusOut,
    int targetX,
    int targetY)
{
    uint32_t status;
    int8_t i;
    int8_t found;

    found = 0;
    for (i = 0; i < 3; i++)
    {
        status = (uint8_t)(g_WorldGridTileMapArray[param_2->physics.worldZ >> 22][pTrail->corner_y[i] >> 22][pTrail->corner_x[i] >> 22]
            & 0x70) >> 4;
        *statusOut = status;
        if (status == 5)
        {
            found = 1;
            break;
        }
    }
    if (!found)
    {
        status = (uint8_t)(g_WorldGridTileMapArray[param_2->physics.worldZ >> 22][targetY >> 22][targetX >> 22]
            & 0x70) >> 4;
        *statusOut = status;
        if (status != 0
            || param_2->isPlayerControlled == 1 && param_2->waypointGoalType != GOAL_BOARD_VEHICLE
            || param_2->spriteRemap == 35)
            return 0;
        if (Map_CheckVerticalLayerPassability(targetX, targetY, param_2->physics.worldZ) == 1)
        {
            *statusOut = 3;
            return 0;
        }
        param_2->physics.angle = (param_2->physics.angle + 512) & 0x3FF;
        param_2->turnAngleDelta = -param_2->turnAngleDelta;
    }
    return 1;
}

//----- (0044DD30) --------------------------------------------------------
void AI_SlideAlongVehicleChassis(PedEntityStruct* pPed, int16_t* pVehicleId, int16_t relativeAngle)
{
    VehicleEntityMaster* pVehicle;
    int16_t turnAngleDelta;
    int16_t angle;
    int16_t vehicleAngle;
    AiRole aiRole;
    int16_t targetHeading;
    int32_t headingError;

    pVehicle = Vehicle_GetFromId(*pVehicleId);
    if (relativeAngle >= 96 && relativeAngle <= 416 || relativeAngle <= 928 && relativeAngle >= 608)
    {
        turnAngleDelta = pPed->turnAngleDelta;
        if (turnAngleDelta == 0)
        {
            if (relativeAngle < 256 && relativeAngle >= 96 || relativeAngle < 768 && relativeAngle >= 608)
                angle = pVehicle->physics_state.angle;
            else
                angle = pVehicle->physics_state.angle + 512;
            angle &= 0x3FF;
            if (relativeAngle > 256 && relativeAngle < 768)
                pPed->turnAngleDelta = -128;
            else
                pPed->turnAngleDelta = 128;
#ifdef ATG_ENHANCEMENTS
            /* gta_uk.exe 004760DF/004760E7: reverse the initial chassis-slide turn. */
            Campaign_AdjustChassisSlide(pPed, NULL);
#endif
            aiRole = pPed->ai_role;
            if (aiRole == PED_AI_ROLE_FOLLOW_TARGET || aiRole == PED_AI_ROLE_FLEEING)
            {
                targetHeading = Math_Atan2_FixedPoint(pPed->targetTileY - pPed->physics.worldY, pPed->targetTileX - pPed->physics.worldX);
                headingError = targetHeading - angle;
                if (headingError > 256 || headingError < -256)
                {
                    angle = (angle + 512) & 0x3FF;
                    pPed->turnAngleDelta = -pPed->turnAngleDelta;
                }
                pPed->physics.angle = angle;
            }
        }
        else if (pPed->stuckTrackingState == 0)
        {
            if (relativeAngle >= 96 && relativeAngle <= 416)
            {
                if (turnAngleDelta < 0)
                    pPed->physics.angle = pVehicle->physics_state.angle;
                else
                    pPed->physics.angle = (pVehicle->physics_state.angle + 512) & 0x3FF;
            }
            else
            {
                if (turnAngleDelta < 0)
                    pPed->physics.angle = pVehicle->physics_state.angle & 0x3FF;
                else
                    pPed->physics.angle = (pVehicle->physics_state.angle + 512) & 0x3FF;
            }
        }
        else
        {
            if (relativeAngle >= 96 && relativeAngle <= 416)
            {
                if (turnAngleDelta > 0)
                    pPed->physics.angle = pVehicle->physics_state.angle & 0x3FF;
                else
                    pPed->physics.angle = (pVehicle->physics_state.angle + 512) & 0x3FF;
            }
            else
            {
                if (turnAngleDelta <= 0)
                    pPed->physics.angle = pVehicle->physics_state.angle & 0x3FF;
                else
                    pPed->physics.angle = (pVehicle->physics_state.angle + 512) & 0x3FF;
            }
        }
    }
    else
    {
        turnAngleDelta = pPed->turnAngleDelta;
        if (turnAngleDelta == 0)
        {
            if (relativeAngle > 416 && relativeAngle < 608)
            {
                vehicleAngle = pVehicle->physics_state.angle;
                angle = (vehicleAngle + 256) & 0x3FF;
                pPed->turnAngleDelta = -128;
            }
            else
            {
                vehicleAngle = pVehicle->physics_state.angle;
                angle = (vehicleAngle + 256) & 0x3FF;
                pPed->turnAngleDelta = 128;
            }
#ifdef ATG_ENHANCEMENTS
            /* gta_uk.exe 00476325/0047633F: reverse the end-contact heading. */
            Campaign_AdjustChassisSlide(pPed, &angle);
#endif
            aiRole = pPed->ai_role;
            if (aiRole == PED_AI_ROLE_FOLLOW_TARGET || aiRole == PED_AI_ROLE_FLEEING)
            {
                targetHeading = Math_Atan2_FixedPoint(pPed->targetTileY - pPed->physics.worldY, pPed->targetTileX - pPed->physics.worldX);
                headingError = targetHeading - angle;
                if (headingError > 256 || headingError < -256)
                {
                    angle = (angle + 512) & 0x3FF;
                    pPed->turnAngleDelta = -pPed->turnAngleDelta;
                }
                pPed->physics.angle = angle;
            }
            else
                pPed->physics.angle = angle;
        }
        else if (relativeAngle > 416 && relativeAngle < 600)
        {
            if (turnAngleDelta <= 0)
                pPed->physics.angle = (pVehicle->physics_state.angle + 256) & 0x3FF;
            else
                pPed->physics.angle = (pVehicle->physics_state.angle - 256) & 0x3FF;
        }
        else
        {
            if (turnAngleDelta > 0)
                pPed->physics.angle = (pVehicle->physics_state.angle + 256) & 0x3FF;
            else
                pPed->physics.angle = (pVehicle->physics_state.angle - 256) & 0x3FF;
        }
    }
    pPed->stuckTrackingState = 1;
}

//----- (0044DFD0) --------------------------------------------------------
void Entity_SnapToValidSidewalk(PedEntityStruct* pPed)
{
    int32_t newX;
    int32_t worldX;
    int32_t worldY;
    int32_t newY;

    worldY = pPed->physics.worldY;
    worldX = pPed->physics.worldX;
    pPed->physics.angle = 512;
    if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[768]) >> 22][(worldX + 16 * g_SineTable[512]) >> 22] & 0x70) == 0x30)
    {
        newX = worldX + g_SineTable[512];
        newY = worldY + g_SineTable[768];
        if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
        {
            Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
        }
        pPed->physics.worldX = newX;
        pPed->physics.worldY = newY;
    }
    else
    {
        pPed->physics.angle = 256;
        if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[512]) >> 22][(worldX + 16 * g_SineTable[256]) >> 22] & 0x70) == 0x30)
        {
            newX = worldX + g_SineTable[256];
            newY = worldY + g_SineTable[512];
            if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
            {
                Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
            }
            pPed->physics.worldX = newX;
            pPed->physics.worldY = newY;
        }
        else
        {
            pPed->physics.angle = 0;
            if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[256]) >> 22][(worldX + 16 * g_SineTable[0]) >> 22] & 0x70) == 0x30)
            {
                newX = worldX + g_SineTable[0];
                newY = worldY + g_SineTable[256];
                if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
                {
                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
                }
                pPed->physics.worldX = newX;
                pPed->physics.worldY = newY;
            }
            else
            {
                pPed->physics.angle = 768;
                if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[1024]) >> 22][(worldX + 16 * g_SineTable[768]) >> 22] & 0x70) == 0x30)
                {
                    newX = worldX + g_SineTable[768];
                    newY = worldY + g_SineTable[1024];
                    if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
                    {
                        Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
                    }
                    pPed->physics.worldX = newX;
                    pPed->physics.worldY = newY;
                }
            }
        }
    }
}

//----- (0044E230) --------------------------------------------------------
void Entity_EscapeInvalidTile(PedEntityStruct* pPed)
{
    int32_t newX;
    int32_t worldX;
    int32_t worldY;
    int32_t newY;

    worldY = pPed->physics.worldY;
    worldX = pPed->physics.worldX;
    pPed->physics.angle = 512;
    if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[768]) >> 22][(worldX + 16 * g_SineTable[512]) >> 22] & 0x70) != 0x50)
    {
        newX = worldX + g_SineTable[512];
        newY = worldY + g_SineTable[768];
        if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
        {
            Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
        }
        pPed->physics.worldX = newX;
        pPed->physics.worldY = newY;
    }
    else
    {
        pPed->physics.angle = 256;
        if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[512]) >> 22][(worldX + 16 * g_SineTable[256]) >> 22] & 0x70) != 0x50)
        {
            newX = worldX + g_SineTable[256];
            newY = worldY + g_SineTable[512];
            if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
            {
                Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
            }
            pPed->physics.worldX = newX;
            pPed->physics.worldY = newY;
        }
        else
        {
            pPed->physics.angle = 0;
            if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[256]) >> 22][(worldX + 16 * g_SineTable[0]) >> 22] & 0x70) != 0x50)
            {
                newX = worldX + g_SineTable[0];
                newY = worldY + g_SineTable[256];
                if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
                {
                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
                }
                pPed->physics.worldX = newX;
                pPed->physics.worldY = newY;
            }
            else
            {
                pPed->physics.angle = 768;
                if ((g_WorldGridTileMapArray[pPed->physics.worldZ >> 22][(worldY + 16 * g_SineTable[1024]) >> 22][(worldX + 16 * g_SineTable[768]) >> 22] & 0x70) != 0x50)
                {
                    newX = worldX + g_SineTable[768];
                    newY = worldY + g_SineTable[1024];
                    if (((newX ^ worldX) & 0xFF800000) != 0 || ((newY ^ worldY) & 0xFF800000) != 0)
                    {
                        Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, newX, newY);
                    }
                    pPed->physics.worldX = newX;
                    pPed->physics.worldY = newY;
                }
            }
        }
    }
}

//----- (0044E480) --------------------------------------------------------
void Traffic_LockTargetNodeCoordinates(PedEntityStruct* pPed)
{
    int32_t x;
    int32_t y;
    CombatStateEnum state;

    state = pPed->combatState;
    switch (state)
    {
    case PED_BEHAVIOR_NAVIGATION_19:
        x = pPed->physics.worldX;
        y = pPed->physics.worldY;
        do
        {
            x += g_SineTable[256] << 6;
            y += g_SineTable[512] << 6;
        } while ((g_WorldGridTileMapArray[0][y >> 22][(x >> 22)
            + ((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)]
            & 0x70) != 0x30);
        pPed->targetTileX = x >> 22;
        pPed->targetTileY = y >> 22;
        pPed->targetTileX <<= 6;
        pPed->targetTileY <<= 6;
        pPed->targetTileX += 32;
        pPed->targetTileY += 32;
        pPed->targetTileX <<= 16;
        pPed->targetTileY <<= 16;
        pPed->sourceX = pPed->targetTileX;
        pPed->sourceY = pPed->targetTileY;
        pPed->waypointGoalType = GOAL_ROAD_EDGE_TARGET_3E;
        break;
    case PED_BEHAVIOR_NAVIGATION_1A:
        x = pPed->physics.worldX;
        y = pPed->physics.worldY;
        do
        {
            x += g_SineTable[768] << 6;
            y += g_SineTable[1024] << 6;
        } while ((g_WorldGridTileMapArray[0][y >> 22][(x >> 22)
            + ((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)]
            & 0x70) != 0x30);
        pPed->targetTileX = x >> 22;
        pPed->targetTileY = y >> 22;
        pPed->targetTileX <<= 6;
        pPed->targetTileY <<= 6;
        pPed->targetTileX += 32;
        pPed->targetTileY += 32;
        pPed->targetTileX <<= 16;
        pPed->targetTileY <<= 16;
        pPed->sourceX = pPed->targetTileX;
        pPed->sourceY = pPed->targetTileY;
        pPed->waypointGoalType = GOAL_ROAD_EDGE_TARGET_3E;
        break;
    case PED_BEHAVIOR_NAVIGATION_1B:
        x = pPed->physics.worldX;
        y = pPed->physics.worldY;
        do
        {
            x += g_SineTable[512] << 6;
            y += g_SineTable[768] << 6;
        } while ((g_WorldGridTileMapArray[0][y >> 22][(x >> 22)
            + ((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)]
            & 0x70) != 0x30);
        pPed->targetTileX = x >> 22;
        pPed->targetTileY = y >> 22;
        pPed->targetTileX <<= 6;
        pPed->targetTileY <<= 6;
        pPed->targetTileX += 32;
        pPed->targetTileY += 32;
        pPed->targetTileX <<= 16;
        pPed->targetTileY <<= 16;
        pPed->sourceX = pPed->targetTileX;
        pPed->sourceY = pPed->targetTileY;
        pPed->waypointGoalType = GOAL_ROAD_EDGE_TARGET_3E;
        break;
    case PED_BEHAVIOR_NAVIGATION_1C:
        x = pPed->physics.worldX;
        y = pPed->physics.worldY;
        do
        {
            x += g_SineTable[0] << 6;
            y += g_SineTable[256] << 6;
        } while ((g_WorldGridTileMapArray[0][y >> 22][(x >> 22)
            + ((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)]
            & 0x70) != 0x30);
        pPed->targetTileX = x >> 22;
        pPed->targetTileY = y >> 22;
        pPed->targetTileX <<= 6;
        pPed->targetTileY <<= 6;
        pPed->targetTileX += 32;
        pPed->targetTileY += 32;
        pPed->targetTileX <<= 16;
        pPed->targetTileY <<= 16;
        pPed->sourceX = pPed->targetTileX;
        pPed->sourceY = pPed->targetTileY;
        pPed->waypointGoalType = GOAL_ROAD_EDGE_TARGET_3E;
        break;
    }
}

//----- (0044E720) --------------------------------------------------------
void Traffic_NavigateJunctionGrid(PedEntityStruct* param_1)
{
    int32_t v1; // ebx
    int32_t v2; // edi
    int32_t v3; // edi
    uint8_t junctionState;

    v1 = 0;
    v2 = 0;
    if (Map_QueryTileAttributes(
        2,
        param_1->physics.worldX >> 22,
        param_1->physics.worldY >> 22,
        param_1->physics.worldZ >> 22))
    {
        if (!g_TrafficUpdateFramePool)
        {
            if (param_1->ai_role != PED_AI_ROLE_STATIONARY)
            {
                if (++g_TrafficScanDirectionIterator > 4)
                    g_TrafficScanDirectionIterator = 1;
                switch (g_TrafficScanDirectionIterator)
                {
                case 1:
                    v1 = param_1->physics.worldX + (g_SineTable[512] << 6);
                    v2 = param_1->physics.worldY + (g_SineTable[768] << 6);
                    if (Map_QueryTileAttributes(2, v1 >> 22, v2 >> 22, param_1->physics.worldZ >> 22))
                    {
                        param_1->combatState = PED_BEHAVIOR_NAVIGATION_15;
                        goto LABEL_15;
                    }
                    break;
                case 2:
                    v1 = param_1->physics.worldX + (g_SineTable[256] << 6);
                    v2 = param_1->physics.worldY + (g_SineTable[512] << 6);
                    if (Map_QueryTileAttributes(2, v1 >> 22, v2 >> 22, param_1->physics.worldZ >> 22))
                    {
                        param_1->combatState = PED_BEHAVIOR_NAVIGATION_17;
                        goto LABEL_15;
                    }
                    break;
                case 3:
                    v1 = param_1->physics.worldX + (g_SineTable[0] << 6);
                    v2 = param_1->physics.worldY + (g_SineTable[256] << 6);
                    if (Map_QueryTileAttributes(2, v1 >> 22, v2 >> 22, param_1->physics.worldZ >> 22))
                    {
                        param_1->combatState = PED_BEHAVIOR_NAVIGATION_16;
                        goto LABEL_15;
                    }
                    break;
                case 4:
                    v1 = param_1->physics.worldX + (g_SineTable[768] << 6);
                    v2 = param_1->physics.worldY + (g_SineTable[1024] << 6);
                    if (Map_QueryTileAttributes(2, v1 >> 22, v2 >> 22, param_1->physics.worldZ >> 22))
                    {
                        param_1->combatState = PED_BEHAVIOR_NAVIGATION_18;
                    LABEL_15:
                        param_1->ai_role = PED_AI_ROLE_STATIONARY;
                    }
                    break;
                default:
                    break;
                }
            }
            switch (param_1->combatState)
            {
            case PED_BEHAVIOR_NAVIGATION_15:
                v1 = param_1->physics.worldX + (g_SineTable[512] << 6);
                v3 = g_SineTable[768];
                goto LABEL_21;
            case PED_BEHAVIOR_NAVIGATION_16:
                v1 = param_1->physics.worldX + (g_SineTable[0] << 6);
                v3 = g_SineTable[256];
                goto LABEL_21;
            case PED_BEHAVIOR_NAVIGATION_17:
                v1 = param_1->physics.worldX + (g_SineTable[256] << 6);
                v3 = g_SineTable[512];
                goto LABEL_21;
            case PED_BEHAVIOR_NAVIGATION_18:
                v1 = param_1->physics.worldX + (g_SineTable[768] << 6);
                v3 = g_SineTable[1024];
            LABEL_21:
                v2 = param_1->physics.worldY + (v3 << 6);
                break;
            default:
                break;
            }
            junctionState = Traffic_QueryJunctionSystemState(0x34u, v1 >> 22, v2 >> 22);
            if (junctionState == 1 || junctionState == 0)
            {
                switch (param_1->combatState)
                {
                case PED_BEHAVIOR_NAVIGATION_15:
                    param_1->combatState = PED_BEHAVIOR_NAVIGATION_1B;
                    param_1->physics.angle = 512;
                    break;
                case PED_BEHAVIOR_NAVIGATION_16:
                    param_1->combatState = PED_BEHAVIOR_NAVIGATION_1C;
                    param_1->physics.angle = 0;
                    break;
                case PED_BEHAVIOR_NAVIGATION_17:
                    param_1->combatState = PED_BEHAVIOR_NAVIGATION_19;
                    param_1->physics.angle = 256;
                    break;
                case PED_BEHAVIOR_NAVIGATION_18:
                    param_1->combatState = PED_BEHAVIOR_NAVIGATION_1A;
                    param_1->physics.angle = 768;
                    break;
                default:
                    break;
                }
                param_1->targetTileX = 0;
                param_1->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                param_1->driverActionMode = 17;
                param_1->waypointGoalType = GOAL_NONE;
                param_1->movementSpeed = 2;
                Traffic_LockTargetNodeCoordinates(param_1);
            }
        }
    }
    if (++g_TrafficUpdateFramePool > 10)
        g_TrafficUpdateFramePool = 0;
}

//----- (0044EA60) --------------------------------------------------------
void Entity_TickMovementAndCollision(PedEntityStruct* pPed)
{
    int32_t leftTile;
    int8_t restoreAngle;
    int8_t enterVehicle;
    int8_t blocked;
    int16_t speed;
    int16_t savedAngle;
    int16_t hitObstacle;
    int16_t canMove;
    int32_t outNextX;
    int32_t outNextY;
    CollisionFootprint3D* pFootprint;
    int32_t slopeType;
    int32_t centerZ;
    int32_t aheadTile;
    int32_t rightTile;
    uint32_t statusOut;
    int32_t probeY;
    int32_t leftX;
    int16_t i;
    int16_t doorAngle;
    int32_t leftY;
    int32_t ground;
    int16_t relAngle;
    int16_t blockDoor;
    int8_t hazardTimer;
    VehicleEntityMaster* pVehicle;
    int8_t lidType;
    CollisionFootprint3D* pBox;
    PedEntityStruct* pOther;
    GlobalObjectEntry* pObject;
    SpatialGridLinkNode* pNode;
    int32_t tileType;
    int16_t angle;
    int32_t probeX;

    savedAngle = 0;
    hitObstacle = 0;
    blocked = 0;
    aheadTile = 0;
    restoreAngle = 0;
    enterVehicle = 0;
    outNextX = 0;
    outNextY = 0;
    canMove = 1;
    slopeType = 0;
    if (pPed->activeState != PED_STATE_INACTIVE && !pPed->healthPercent)
    {
        if (pPed->ai_role != PED_AI_ROLE_DEAD
            && pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
            && pPed->ai_role != PED_AI_ROLE_DRIVER
            && pPed->ai_role != PED_AI_ROLE_TERRAIN_HAZARD_18)
        {
            pPed->activeState = PED_STATE_CORPSE_DISSOLVE_2;
            pPed->movementSpeed = 0;
        }
    }
    if (!Entity_CheckCameraVisibility(pPed) && !pPed->movementSpeed && pPed->ai_role == PED_AI_ROLE_STATIONARY)
        return;
    if (pPed->combatState == PED_BEHAVIOR_VEHICLE_DODGE && !pPed->movementSpeed)
        pPed->movementSpeed = 4;
    if ((pPed->activeState <= PED_STATE_STAND_UP_COOLDOWN || pPed->activeState > PED_STATE_CORPSE_DISSOLVE_2)
        && pPed->activeState
        && pPed->ai_role != PED_AI_ROLE_DEAD
        && pPed->ai_role != PED_AI_ROLE_UNKNOWN_15
        && pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
        && pPed->ai_role != PED_AI_ROLE_DRIVER
        && pPed->ai_role != PED_AI_ROLE_PASSENGER)
    {
        if (!pPed->movementSpeed
            && pPed->ai_role != PED_AI_ROLE_VERTICAL_GAP_0A
            && pPed->activeState >= PED_STATE_WALK_1
            && pPed->activeState < PED_STATE_EXITING_VEHICLE)
        {
            pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
        }
        if (pPed->activeState == PED_STATE_STAND_UP_COOLDOWN)
            pPed->movementSpeed = 0;
        if (pPed->isPlayerControlled != 1)
        {
            if (pPed->movementSpeed > 4)
                pPed->movementSpeed = 4;
            if (pPed->globalObjectsPoolIndex > -1)
            {
                pPed->sourceX = pPed->physics.worldX;
                pPed->sourceY = pPed->physics.worldY;
                pPed->ai_role = PED_AI_ROLE_FLEEING;
                pPed->combatState = COMBAT_STATE_NONE;
            }
        }
        else
        {
            Player_GetThreatResponseTier(Player_FindWithPedHandle(pPed->entity_id));
            if (pPed->ai_role == PED_AI_ROLE_ARRESTED && (int8_t)++pPed->arrestDurationCounter > 200)
            {
                pPed->ai_role = PED_AI_ROLE_WANDERER;
                pPed->arrestDurationCounter = 0;
            }
            if (pPed->ai_role != PED_AI_ROLE_DRIVER)
                pPed->occupant_anim_state = 0;
            if (pPed->globalObjectsPoolIndex > -1
                && pPed->activeState != PED_STATE_STAND_UP_COOLDOWN
                && pPed->ai_role == PED_AI_ROLE_FLEEING)
            {
                pPed->ai_role = PED_AI_ROLE_WANDERER;
            }
            pPed->ownerEntityHandle = -1;
            if (pPed->combatState == PED_BEHAVIOR_UNARMED_ATTACK
                && (pPed->activeState < PED_STATE_UNARMED_HIT_1 || pPed->activeState > PED_STATE_UNARMED_HIT_RECOVER)
                && !pPed->isActivelyFiring)
            {
                pPed->combatState = COMBAT_STATE_NONE;
            }
            if (pPed->movementSpeed > pPed->nativeRunSpeed)
                pPed->movementSpeed = pPed->nativeRunSpeed;
            if (pPed->movementSpeed < -2)
                pPed->movementSpeed = -2;
        }
        if (--pPed->attack_cooldown < 0)
            pPed->attack_cooldown = 0;
        if (pPed->combatState == PED_BEHAVIOR_UNARMED_ATTACK)
        {
            ++g_FlamethrowerTickCounter;
            probeX = pPed->physics.worldX + 8 * g_SineTable[pPed->physics.angle];
            probeY = pPed->physics.worldY + 8 * g_SineTable[pPed->physics.angle + 256];
            pBox = Collision_BuildBoundingMatrix(
                probeX,
                probeY,
                pPed->physics.worldZ,
                6,
                6,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            pNode = SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_PED, SPATIAL_TYPE_PED, pPed->entity_id);
            if (pNode)
            {
                pOther = pNode->pEntityStruct.pMasterEntity;
                if ((pOther->likelyFactionId != 1 || pOther->paletteId)
                    && !pOther->parentVehicleId
                    && pOther->ai_role != PED_AI_ROLE_DRIVER)
                {
                    if (g_FlamethrowerTickCounter > 12)
                        g_FlamethrowerTickCounter = 0;
                    if (pOther->ai_role != PED_AI_ROLE_DEAD && pOther->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                    {
                        if (g_FlamethrowerTickCounter < 10 && (pOther->likelyFactionId != 1 || pOther->paletteId))
                        {
                            if (pOther->activeState < PED_STATE_CAR_HIT_SLIDE_1)
                            {
                                pOther->activeState = PED_STATE_CAR_HIT_SLIDE_1;
                                Audio_PlaySpatialWorldSFX_IfInitialized(
                                    pOther->physics.worldX,
                                    pOther->physics.worldY,
                                    pOther->physics.worldZ,
                                    16);
                                pOther->movementSpeed = 0;
                            }
                        }
                        else if (g_FlamethrowerTickCounter < 11 || (pOther->likelyFactionId == 1 && !pOther->paletteId))
                        {
                            pOther->activeState = PED_STATE_UNARMED_HIT_1;
                            if (pOther->combatState != PED_BEHAVIOR_UNARMED_ATTACK)
                                pOther->previousCombatState = pOther->combatState;
                            pOther->combatState = PED_BEHAVIOR_UNARMED_ATTACK;
                            pOther->physics.angle = (pPed->physics.angle + 512) & 0x3FF;
                            pPed->isActivelyFiring = 0;
                            pPed->activeState = PED_STATE_CAR_HIT_SLIDE_1;
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pPed->physics.worldX,
                                pPed->physics.worldY,
                                pPed->physics.worldZ,
                                16);
                            pPed->movementSpeed = 0;
                            if (pPed->isImmuneToCulling == 1)
                                pPed->combatState = pPed->previousCombatState;
                            else
                                pPed->combatState = COMBAT_STATE_NONE;
                            g_FlamethrowerTickCounter = 0;
                        }
                    }
                }
            }
            SetSpatialQueryMutexLockZero();
            pNode = SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_PED, pPed->entity_id);
            if (pNode && pNode->pEntityStruct.pGlobalObj->objectTypeId == 84)
            {
                MapObject_SetDestroyedState(
                    pNode->pEntityStruct.pGlobalObj->physics.worldX,
                    pNode->pEntityStruct.pGlobalObj->physics.worldY);
            }
            SetSpatialQueryMutexLockZero();
        }
        if (pPed->isPlayerControlled == 1
            && (pPed->driverActionMode == 11 || pPed->waypointGoalType == GOAL_BOARD_VEHICLE)
            && pPed->targetVehicleHandle > -1
            && abs(Vehicle_GetFromId(pPed->targetVehicleHandle)->currentVelocitySigned) > 2)
        {
            pPed->combatState = COMBAT_STATE_NONE;
            pPed->ai_role = PED_AI_ROLE_WANDERER;
            pPed->driverActionMode = ACTION_MODE_NORMAL;
            pPed->targetTileX = 0;
            pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
            pPed->movementSpeed = 0;
            pPed->waypointGoalType = GOAL_NONE;
        }
        if (pPed->targetTileX
            && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
            && pPed->ai_role != PED_AI_ROLE_FLEEING
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E)
        {
            AI_ProcessWaypointNavigation(pPed);
        }
        else if (pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET)
        {
            pPed->waypointGoalType = GOAL_NONE;
        }
        speed = pPed->movementSpeed;
        tileType = (uint8_t)(g_WorldGridTileMapArray[0][pPed->physics.worldY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)
            + (pPed->physics.worldX >> 22)] & 0x70) >> 4;
        if (World_GetCurrentStyleIdForCity() != 2 && (pPed->movementSpeed || pPed->isPlayerControlled == 1))
        {
            if (Map_QueryTileAttributes(
                1,
                pPed->physics.worldX >> 22,
                pPed->physics.worldY >> 22,
                pPed->physics.worldZ >> 22))
            {
                hazardTimer = pPed->hazardContactTimer;
                if (hazardTimer > 20)
                {
                    if (pPed->ai_role != PED_AI_ROLE_UNKNOWN_15
                        && pPed->ai_role != PED_AI_ROLE_UNKNOWN_16
                        && pPed->ai_role != PED_AI_ROLE_TRANSIT_BOARD_0F
                        && pPed->ai_role != 16
                        && pPed->ai_role != 17
                        && pPed->ai_role != 18)
                    {
                        pPed->ai_role = PED_AI_ROLE_UNKNOWN_15;
                        pPed->activeState = PED_STATE_CAR_HIT_SLIDE_1;
                        pPed->movementSpeed = 0;
                        pPed->physics.angle = (pPed->physics.angle + 512) & 0x3FF;
                    }
                    else
                    {
                        pPed->hazardContactTimer = 0;
                    }
                }
                else
                {
                    pPed->hazardContactTimer = hazardTimer + 1;
                }
            }
            else
            {
                pPed->hazardContactTimer = 0;
            }
        }
        if (pPed->ai_role == PED_AI_ROLE_UNKNOWN_16
            && !Map_QueryTileAttributes(
                1,
                pPed->physics.worldX >> 22,
                pPed->physics.worldY >> 22,
                pPed->physics.worldZ >> 22))
        {
            pPed->ai_role = PED_AI_ROLE_WANDERER;
        }
        if (pPed->isPlayerControlled != 1)
        {
            if (tileType == 3
                && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
                && pPed->driverActionMode != 16
                && pPed->isImmuneToCulling != 1
                && pPed->driverActionMode != 1
                && pPed->spriteRemap != 22
                && (pPed->likelyFactionId != 1 || pPed->paletteId))
            {
                Traffic_NavigateJunctionGrid(pPed);
            }
            else if (tileType == 2
                && !pPed->persistenceTier
                && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
                && pPed->ai_role != PED_AI_ROLE_FLEEING
                && pPed->ai_role != PED_AI_ROLE_STATIONARY
                && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
                && pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
                && pPed->isImmuneToCulling != 1
                && pPed->ai_role != PED_AI_ROLE_UNKNOWN_16)
            {
                pPed->targetTileX = pPed->physics.worldX;
                pPed->targetTileY = pPed->physics.worldY;
                pPed->sourceX = pPed->physics.worldX;
                pPed->sourceY = pPed->physics.worldY;
                pPed->ai_role = PED_AI_ROLE_FLEEING;
            }
        }
        if (tileType == 5)
            Entity_EscapeInvalidTile(pPed);
        slopeType = 0;
        slopeType = (Map_GetTileMetaData(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) & 0x3F00) >> 8;
        if (slopeType)
            Map_GetTerrainHeightAt(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ - 0x200000);
        if (slopeType && pPed->isPlayerControlled != 1)
        {
            pNode = NULL;
            lidType = Map_GetBlockLidPropertyAtWorldPos(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ);
            if (lidType != 128 && lidType != 50)
            {
                pBox = Collision_BuildBoundingMatrix(
                    pPed->physics.worldX,
                    pPed->physics.worldY,
                    pPed->physics.worldZ,
                    32,
                    32,
                    0,
                    10,
                    &g_ProcessOccupantCollision3DScratchpad);
                pNode = SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id);
            }
            SetSpatialQueryMutexLockZero();
            if (tileType != 2 && !pNode)
            {
                /* Retail pushes the ped position as two extra arguments (0044F1FB); the callee ignores them. */
                ((void (*)(int16_t, PedEntityStruct*, int32_t, int32_t))Entity_SnapToLinearNavigationRail)(slopeType, pPed, pPed->physics.worldX, pPed->physics.worldY);
                pPed->targetTileX = 0;
                pPed->waypointGoalType = GOAL_NONE;
            }
        }
        if (pPed->isPlayerControlled != 1
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE
            && pPed->ai_role != 20
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_5
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
            && pPed->waypointGoalType != GOAL_SNAP_TO_CARDINAL
            && pPed->activeState < PED_STATE_CAR_HIT_SLIDE_1
            && pPed->activeState != PED_STATE_STAND_UP_COOLDOWN
            && (!slopeType || pPed->ai_role == PED_AI_ROLE_FOLLOW_TARGET))
        {
            AI_CalculateNextMovementStep(&outNextX, &outNextY, pPed);
        }
        else
        {
            outNextX = pPed->physics.worldX + speed * g_SineTable[pPed->physics.angle];
            outNextY = pPed->physics.worldY + speed * g_SineTable[pPed->physics.angle + 256];
        }
        if ((pPed->activeState < PED_STATE_EXITING_VEHICLE
                || pPed->activeState == PED_STATE_IDLE_STAND_WAIT
                || pPed->combatState == PED_BEHAVIOR_COMBAT_ATTACK_WAIT
                || pPed->combatState == PED_BEHAVIOR_COMBAT_READY
                || pPed->activeState == PED_STATE_STAND_UP_COOLDOWN
                || pPed->isActivelyFiring == 1)
            && pPed->ai_role != 20
            && pPed->ai_role != PED_AI_ROLE_DEAD
            && pPed->ai_role != PED_AI_ROLE_ARRESTED)
        {
            leftX = pPed->physics.worldX + g_SineTable[pPed->physics.angle];
            leftY = pPed->physics.worldY + g_SineTable[pPed->physics.angle + 256];
            pBox = Collision_BuildBoundingMatrix(
                leftX,
                leftY,
                pPed->physics.worldZ,
                1,
                1,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
            if (SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id))
            {
                probeX = pPed->physics.worldX + g_SineTable[pPed->physics.angle];
                probeY = pPed->physics.worldY + g_SineTable[pPed->physics.angle + 256];
                SetSpatialQueryMutexLockZero();
                pBox = Collision_BuildBoundingMatrix(
                    probeX,
                    probeY,
                    pPed->physics.worldZ,
                    1,
                    1,
                    0,
                    10,
                    &g_ProcessOccupantCollision3DScratchpad);
                if (SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id))
                {
                    probeX = pPed->physics.worldX - 2 * g_SineTable[pPed->physics.angle];
                    probeY = pPed->physics.worldY - 2 * g_SineTable[pPed->physics.angle + 256];
                    SetSpatialQueryMutexLockZero();
                    pBox = Collision_BuildBoundingMatrix(
                        probeX,
                        probeY,
                        pPed->physics.worldZ,
                        1,
                        1,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                    pNode = SpatialGrid_QueryProximityArea(pBox, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id);
                    if (pNode)
                    {
                        pVehicle = pNode->pEntityStruct.pVehicle;
                        if (pPed->isPlayerControlled == 1
                            && pVehicle->currentVelocitySigned <= 4
                            && pPed->likelyFactionId != 1)
                        {
                            if (pVehicle->car_vtype == V_BUS
                                || pVehicle->car_vtype == V_FRONT_OF_JUGGERNAUT
                                || pVehicle->car_vtype == V_BACK_OF_JUGGERNAUT
                                || pVehicle->car_vtype == V_UNKNOWN_0E
                                || pVehicle->collision_filter_flags >= 20)
                            {
                                pPed->activeState = PED_STATE_VEHICLE_PROXIMITY_DODGE;
                            }
                            else
                            {
                                if (pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE)
                                    pPed->previousCombatState = pPed->combatState;
                                pPed->activeState = PED_STATE_VEHICLE_DODGE_START;
                                pPed->physics.groundZ = pVehicle->physics_state.groundZ - 0x10000;
                                pPed->movementSpeed = 4;
                            }
                        }
                        else if (pVehicle->currentVelocitySigned <= 4
                            && pPed->isPlayerControlled != 1
                            && pPed->likelyFactionId != 1
                            && pVehicle->car_vtype != V_UNKNOWN_0E)
                        {
                            if (pVehicle->car_vtype == V_BUS
                                || pVehicle->car_vtype == V_FRONT_OF_JUGGERNAUT
                                || pVehicle->car_vtype == V_BACK_OF_JUGGERNAUT
                                || pVehicle->collision_filter_flags >= 20)
                            {
                                pPed->activeState = PED_STATE_VEHICLE_PROXIMITY_DODGE;
                            }
                            else
                            {
                                if (pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE)
                                    pPed->previousCombatState = pPed->combatState;
                                pPed->activeState = PED_STATE_VEHICLE_DODGE_START;
                                pPed->physics.groundZ = pVehicle->physics_state.groundZ - 0x10000;
                                pPed->movementSpeed = 4;
                            }
                        }
                        else
                        {
                            if (pPed->ai_role != PED_AI_ROLE_COP_ARRESTING && pVehicle->car_vtype != V_MOTORCYCLE)
                            {
                                Radio_DispatchScannerEvent(
                                    0,
                                    pVehicle->vehicle_id,
                                    3,
                                    pPed->physics.worldX,
                                    pPed->physics.worldY,
                                    pPed->physics.worldZ);
                                pPed->killerPedHandle = pVehicle->currentDriverEntityHandle;
                                if (pPed->activeState != PED_STATE_STAND_UP_COOLDOWN)
                                {
                                    pPed->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                                    outNextX = pPed->physics.worldX;
                                    outNextY = pPed->physics.worldY;
                                    GlobalObject_SpawnAmbientEntity(
                                        pPed->physics.worldX,
                                        pPed->physics.worldY,
                                        Map_GetTerrainHeightAt(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) - 1,
                                        63,
                                        pPed->entity_id);
                                    pPed->ai_role = PED_AI_ROLE_WANDERER;
                                    pPed->targetTileX = 0;
                                    pPed->targetTileY = 0;
                                    pPed->waypointGoalType = GOAL_NONE;
                                    Audio_PlaySpatialWorldSFX_IfInitialized(
                                        pPed->physics.worldX,
                                        pPed->physics.worldY,
                                        pPed->physics.worldZ,
                                        17);
                                }
                                else
                                {
                                    outNextX = pPed->physics.worldX;
                                    outNextY = pPed->physics.worldY;
                                    GlobalObject_SpawnAmbientEntity(
                                        pPed->physics.worldX,
                                        pPed->physics.worldY,
                                        Map_GetTerrainHeightAt(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) - 1,
                                        63,
                                        pPed->entity_id);
                                    pPed->ai_role = PED_AI_ROLE_WANDERER;
                                    pPed->combatState = COMBAT_STATE_NONE;
                                    pPed->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                                    Audio_PlaySpatialWorldSFX_IfInitialized(
                                        pPed->physics.worldX,
                                        pPed->physics.worldY,
                                        pPed->physics.worldZ,
                                        17);
                                    pPed->movementSpeed = 0;
                                }
                            }
                            else
                            {
                                pPed->movementSpeed = 0;
                            }
                        }
                    }
                }
            }
            SetSpatialQueryMutexLockZero();
        }
        if (pPed->ai_role != PED_AI_ROLE_FLEEING && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET)
        {
            pBox = Collision_BuildBoundingMatrix(
                outNextX,
                outNextY,
                pPed->physics.worldZ,
                4,
                4,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
        }
        else
        {
            probeX = pPed->physics.worldX + 6 * g_SineTable[pPed->physics.angle];
            probeY = pPed->physics.worldY + 6 * g_SineTable[pPed->physics.angle + 256];
            pBox = Collision_BuildBoundingMatrix(
                probeX,
                probeY,
                pPed->physics.worldZ,
                6,
                6,
                0,
                10,
                &g_ProcessOccupantCollision3DScratchpad);
        }
        Collision_UpdateActiveAABB(pBox);
        if ((slopeType && pPed->isPlayerControlled != 1)
            || pPed->ai_role == PED_AI_ROLE_VERTICAL_GAP_0A
            || !pPed->movementSpeed)
        {
            statusOut = 3;
        }
        else
        {
            blocked = AI_EvaluateTrajectorySafety(pBox, pPed, &slopeType, &statusOut, outNextX, outNextY);
            if (blocked == 1 && !slopeType && (pPed->isPlayerControlled != 1 || !slopeType))
            {
                outNextX = pPed->physics.worldX;
                outNextY = pPed->physics.worldY;
                canMove = 0;
            }
            Collision_UpdateActiveAABB(pBox);
            if (blocked == 1 && pPed->isPlayerControlled == 1 && slopeType)
                blocked = 0;
            if (!pPed->isImmuneToCulling
                && pPed->isPlayerControlled != 1
                && pPed->spriteRemap != 36
                && pPed->ai_role == PED_AI_ROLE_WANDERER
                && statusOut == 4
                && tileType != 4)
            {
                blocked = 1;
                canMove = 0;
            }
            if (Collision_TestFootprintAgainstWalls(pBox, 0) != -1)
            {
                outNextX = pPed->physics.worldX;
                outNextY = pPed->physics.worldY;
                blocked = 1;
                canMove = 0;
            }
            if (!blocked)
            {
                if (pPed->isPlayerControlled != 1)
                {
                    probeX = pPed->physics.worldX + 8 * g_SineTable[pPed->physics.angle];
                    probeY = pPed->physics.worldY + 8 * g_SineTable[pPed->physics.angle + 256];
                    pBox = Collision_BuildBoundingMatrix(
                        probeX,
                        probeY,
                        pPed->physics.worldZ,
                        8,
                        8,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                }
                else
                {
                    pBox = Collision_BuildBoundingMatrix(
                        outNextX,
                        outNextY,
                        pPed->physics.worldZ,
                        4,
                        4,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                }
                Collision_UpdateActiveAABB(pBox);
            }
            if (Collision_CheckMapObjectIntersection(pBox, 1) != -1)
            {
                outNextX = pPed->physics.worldX;
                outNextY = pPed->physics.worldY;
                blocked = 2;
                canMove = 0;
            }
        }
        if (World_GetCurrentStyleIdForCity() != 2
            && pPed->ai_role == PED_AI_ROLE_FLEEING
            && pPed->isImmuneToCulling == 1
            && Map_QueryTileAttributes(1, outNextX >> 22, outNextY >> 22, pPed->physics.worldZ >> 22))
        {
            blocked = 1;
            canMove = 0;
        }
        if (pPed->isPlayerControlled != 1
            && pPed->movementSpeed
            && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
            && pPed->ai_role != PED_AI_ROLE_FLEEING
            && statusOut != 3
            && tileType != statusOut
            && !pPed->targetTileX
            && pPed->globalObjectsPoolIndex == -1
            && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT
            && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT)
        {
            canMove = 0;
            if (statusOut != 3 && statusOut != 4)
            {
                probeX = pPed->physics.worldX + 96 * g_SineTable[pPed->physics.angle & 0x3FF];
                probeY = pPed->physics.worldY + 96 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                if ((int32_t)(probeX & 0xFFC00000) > 0
                    && (int32_t)(probeX & 0xFFC00000) < 0x3FC00000
                    && (int32_t)(probeY & 0xFFC00000) > 0
                    && (int32_t)(probeY & 0xFFC00000) < 0x3FC00000)
                {
                    statusOut = (uint8_t)(g_WorldGridTileMapArray[0][probeY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)
                        + (probeX >> 22)] & 0x70) >> 4;
                }
                if (statusOut == 3)
                    canMove = 1;
            }
        }
        if ((pPed->activeState < PED_STATE_TURN_LEFT_1 || pPed->activeState > PED_STATE_TURN_RIGHT_2)
            && (pPed->movementSpeed || Entity_CheckCameraVisibility(pPed) == 1))
        {
            if (pPed->activeState < PED_STATE_EXITING_VEHICLE
                || (pPed->activeState >= PED_STATE_TRAIN_EXIT_1 && pPed->activeState <= PED_STATE_TRAIN_EXIT_4
                    && pPed->isPlayerControlled == 1)
                || (pPed->activeState >= PED_STATE_DROWNING_LOOP_1 && pPed->activeState <= PED_STATE_DROWNING_END)
                || pPed->activeState == PED_STATE_IDLE_STAND_WAIT)
            {
                probeX = pPed->physics.worldX + 8 * g_SineTable[pPed->physics.angle];
                probeY = pPed->physics.worldY + 8 * g_SineTable[pPed->physics.angle + 256];
                pFootprint = Collision_BuildBoundingMatrix(
                    probeX,
                    probeY,
                    pPed->physics.worldZ,
                    6,
                    6,
                    0,
                    10,
                    &g_ProcessOccupantCollision3DScratchpad);
                for (pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_PED, pPed->entity_id);
                     pNode;
                     pNode = pNode->pNextNode)
                {
                    pOther = pNode->pEntityStruct.pMasterEntity;
                    if (pOther->activeState != PED_STATE_IDLE_STAND_WAIT && pOther->activeState >= PED_STATE_EXITING_VEHICLE)
                        continue;
                    if (pPed->ai_role == 17
                        || pOther->ai_role == PED_AI_ROLE_FLEEING
                        || pPed->ai_role == PED_AI_ROLE_FLEEING
                        || pPed->ai_role == PED_AI_ROLE_TRANSIT_BOARD_0F
                        || pPed->ai_role == 16)
                    {
                        continue;
                    }
                    if (pPed->isPlayerControlled == 1 && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET)
                    {
                        if (pOther->isImmuneToCulling)
                        {
                            pPed->movementSpeed = 0;
                        }
                        else
                        {
                            AI_ProcessPedestrianProximity(pPed, pOther);
                            if (pPed->spriteRemap != 22 && pPed->spriteRemap != 21)
                                Audio_ProcessAmbientWorldSound(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ);
                        }
                    }
                    else if (pPed->ai_role == PED_AI_ROLE_FOLLOW_TARGET && pPed->ownerEntityHandle > -1)
                    {
                        switch (pOther->spriteRemap)
                        {
                        case 0x19:
                        case 0x1C:
                        case 0x1F:
                        case 0x21:
                            pPed->driverActionMode = 13;
                            pPed->behaviorTimer = 2;
                            pPed->movementSpeed = 0;
                            break;
                        }
                    }
                }
                SetSpatialQueryMutexLockZero();
                centerZ = pPed->physics.worldZ;
                leftTile = (uint8_t)(g_WorldGridTileMapArray[0][(pPed->physics.worldY + 12 * g_SineTable[((pPed->physics.angle + 256) & 0x3FF) + 256]) >> 22]
                    [((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6) + ((pPed->physics.worldX + 12 * g_SineTable[(pPed->physics.angle + 256) & 0x3FF]) >> 22)]
                    & 0x70) >> 4;
                statusOut = (uint8_t)(g_WorldGridTileMapArray[0][(pPed->physics.worldY + 12 * g_SineTable[((pPed->physics.angle - 256) & 0x3FF) + 256]) >> 22]
                    [((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6) + ((pPed->physics.worldX + 12 * g_SineTable[(pPed->physics.angle - 256) & 0x3FF]) >> 22)]
                    & 0x70) >> 4;
                if (pPed->isPlayerControlled == 1 || pPed->driverActionMode == 14 || pPed->driverActionMode == PED_ACTION_0F)
                {
                    probeX = outNextX;
                    probeY = outNextY;
                    if (pPed->isPlayerControlled == 1)
                    {
                        if (speed >= 0)
                        {
                            probeX = pPed->physics.worldX + 6 * g_SineTable[pPed->physics.angle];
                            probeY = pPed->physics.worldY + 6 * g_SineTable[pPed->physics.angle + 256];
                        }
                        else
                        {
                            probeX = pPed->physics.worldX - 6 * g_SineTable[pPed->physics.angle];
                            probeY = pPed->physics.worldY - 6 * g_SineTable[pPed->physics.angle + 256];
                        }
                    }
                    pFootprint = Collision_BuildBoundingMatrix(
                        probeX,
                        probeY,
                        centerZ,
                        2,
                        4,
                        0,
                        10,
                        &g_ProcessOccupantCollision3DScratchpad);
                    if (pPed->isPlayerControlled == 1 && !pPed->targetTileX)
                    {
                        pFootprint = Collision_BuildBoundingMatrix(
                            probeX,
                            probeY,
                            pPed->physics.worldZ,
                            4,
                            4,
                            0,
                            10,
                            &g_ProcessOccupantCollision3DScratchpad);
                    }
                }
                pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_QUERY_NON_PED_COLLIDABLE, SPATIAL_TYPE_PED, pPed->entity_id);
                SetSpatialQueryMutexLockZero();
                if (pNode
                    && (pPed->activeState < PED_STATE_EXITING_VEHICLE || pPed->activeState == PED_STATE_IDLE_STAND_WAIT)
                    && pPed->combatState != PED_BEHAVIOR_COMBAT_ATTACK_WAIT)
                {
                    pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pPed->entity_id);
                    hitObstacle = 0;
                    if (pNode)
                    {
                        angle = pPed->physics.angle;
                        outNextX = pPed->physics.worldX;
                        outNextY = pPed->physics.worldY;
                        hitObstacle = 1;
                        pVehicle = pNode->pEntityStruct.pVehicle;
                        SetSpatialQueryMutexLockZero();
                        probeX = pVehicle->physics_state.worldX
                            + (pVehicle->door_rpx + 4) * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
                        probeY = pVehicle->physics_state.worldY
                            + (pVehicle->door_rpx + 4) * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
                        doorAngle = Math_Atan2_FixedPoint(probeY - pPed->physics.worldY, probeX - pPed->physics.worldX) & 0x3FF;
                        doorAngle = (pVehicle->physics_state.angle - doorAngle) & 0x3FF;
                        relAngle = doorAngle;
                        if (doorAngle > 416 && doorAngle < 600)
                            doorAngle = 0;
                        blockDoor = 0;
#ifdef ATG_ENHANCEMENTS
                        /* gta_uk.exe 00478347: UK door-approach redirect compares angle > 600. */
                        if (pPed->targetTileX && Campaign_ShouldRedirectVehicleApproach(doorAngle))
#else
                        if (pPed->targetTileX && doorAngle < 416)
#endif
                            blockDoor = 1;
                        if (pPed->isPlayerControlled == 1
                            && pPed->targetTileX
                            && pPed->targetVehicleHandle != pVehicle->vehicle_id)
                        {
                            blockDoor = 1;
                        }
                        if (pVehicle->collision_filter_flags < 20)
                        {
                            if (pPed->movementSpeed > 2
                                && doorAngle > 96
                                && doorAngle < 928
                                && !blockDoor
                                && pPed->targetTileX)
                            {
                                savedAngle = pPed->physics.angle;
                                if (doorAngle < 512)
                                    pPed->physics.angle = (pVehicle->physics_state.angle - 256) & 0x3FF;
                                if (doorAngle > 512)
                                    pPed->physics.angle = (pVehicle->physics_state.angle + 256) & 0x3FF;
                                if (doorAngle != 512)
                                    restoreAngle = 1;
                            }
                            if (pVehicle->collision_filter_flags < 20
                                && pPed->movementSpeed > 2
                                && !AI_CanEntityAccessVehicleDoor(pVehicle, pPed)
                                && doorAngle > 96
                                && doorAngle < 928
                                && pPed->spriteRemap != 39
                                && !blockDoor
                                && pPed->targetTileX)
                            {
                                enterVehicle = 1;
                            }
                        }
                        if (pPed->isPlayerControlled == 1)
                        {
                            if (pPed->movementSpeed > 2 && Player_GetIsHandbrakePressedByPedHandle(pPed->entity_id))
                            {
                                if (pVehicle->collision_filter_flags < 20)
                                {
                                    enterVehicle = 1;
                                }
                                else
                                {
                                    enterVehicle = 0;
                                    pPed->activeState = PED_STATE_VEHICLE_PROXIMITY_DODGE;
                                }
                            }
                            if (pPed->targetTileX && pPed->targetVehicleHandle != pVehicle->vehicle_id)
                                enterVehicle = 0;
                        }
                        if (enterVehicle && pPed->likelyFactionId != 1)
                        {
                            pPed->activeState = PED_STATE_VEHICLE_DODGE_START;
                            if (pPed->angularSteeringVelocity)
                            {
                                pPed->angularSteeringVelocity = 0;
                                pPed->turnAngleDelta = 0;
                            }
                            pPed->physics.groundZ = pVehicle->physics_state.groundZ - 0x10000;
                            if (pPed->isPlayerControlled == 1)
                                pPed->movementSpeed = pPed->nativeRunSpeed;
                            else
                                pPed->movementSpeed = 4;
                            if (doorAngle >= 256 && doorAngle <= 768)
                                pPed->turnAngleDelta = -127;
                            else
                                pPed->turnAngleDelta = 127;
                        }
                        else if (pPed->combatState != PED_BEHAVIOR_UNARMED_ATTACK)
                        {
                            if (restoreAngle == 1)
                                pPed->physics.angle = savedAngle;
                            if (pPed->waypointGoalType == GOAL_SNAP_TO_CARDINAL)
                                pPed->targetTileX = 0;
                            if (pPed->isPlayerControlled != 1 && pPed->ai_role == PED_AI_ROLE_WANDERER)
                                canMove = 0;
                            if (pPed->targetTileX)
                            {
                                if (abs(pPed->turnAngleDelta) < 128)
                                {
                                    if (pPed->targetTileX || pPed->sourceX)
                                        AI_SlideAlongVehicleChassis(pPed, &pVehicle->vehicle_id, relAngle);
                                }
                                else
                                {
                                    if (pPed->turnAngleDelta == 128
                                        || (pPed->turnAngleDelta == 256 && pPed->ai_role == PED_AI_ROLE_FLEEING)
                                        || pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E)
                                    {
                                        AI_SlideAlongVehicleChassis(pPed, &pVehicle->vehicle_id, relAngle);
                                        hitObstacle = 0;
                                    }
                                    else
                                    {
                                        canMove = 0;
                                    }
                                    if (angle == pPed->physics.angle)
                                        pPed->physics.angle = (pPed->physics.angle + 64) & 0x3FF;
                                }
                            }
                        }
                    }
                    else
                    {
                        SetSpatialQueryMutexLockZero();
                        pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_PED, pPed->entity_id);
                        if (pNode)
                        {
                            hitObstacle = 1;
                            relAngle = (Math_Atan2_FixedPoint(
                                pNode->pEntityStruct.pRender->worldY - pPed->physics.worldY,
                                pNode->pEntityStruct.pRender->worldX - pPed->physics.worldX)
                                - pNode->pEntityStruct.pRender->angle)
                                & 0x3FF;
                            if (relAngle >= 256 && relAngle <= 768)
                                pPed->turnAngleDelta = -128;
                            else
                                pPed->turnAngleDelta = 128;
                            if (pPed->targetTileX > 0
                                && pPed->activeState >= PED_STATE_TRAIN_EXIT_1
                                && pPed->activeState <= PED_STATE_TRAIN_EXIT_5)
                            {
                                if (pPed->turnAngleDelta == 128
                                    || (pPed->turnAngleDelta == 256 && pPed->ai_role == PED_AI_ROLE_FLEEING))
                                {
                                    pPed->physics.angle = (pPed->physics.angle + 128) & 0x3FF;
                                    if (pPed->previousAngle == pPed->physics.angle)
                                        pPed->physics.angle = (pPed->physics.angle - 400) & 0x3FF;
                                    hitObstacle = 0;
                                }
                                else if (pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E)
                                {
                                    pPed->physics.angle = (pPed->physics.angle - 128) & 0x3FF;
                                    if (pPed->previousAngle == pPed->physics.angle)
                                        pPed->physics.angle = (pPed->physics.angle - 400) & 0x3FF;
                                    hitObstacle = 0;
                                }
                                else
                                {
                                    canMove = 0;
                                }
                            }
                        }
                        else
                        {
                            SetSpatialQueryMutexLockZero();
                            pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_PED, pPed->entity_id);
                            if (pNode
                                && pPed->ai_role != PED_AI_ROLE_FLEEING
                                && pPed->ai_role != PED_AI_ROLE_STATIONARY
                                && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET)
                            {
                                canMove = 1;
                                pObject = pNode->pEntityStruct.pGlobalObj;
                                SetSpatialQueryMutexLockZero();
                                if (pObject->objectTypeId != 65 && pObject->objectTypeId != 66)
                                    AI_ProcessObjectCollisionResponse(pPed, pObject);
                                else
                                    canMove = 0;
                            }
                        }
                    }
                    SetSpatialQueryMutexLockZero();
                }
                if (pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
                    && pPed->persistenceTier != 2
                    && pPed->isPlayerControlled != 1
                    && pPed->ai_role != PED_AI_ROLE_FLEEING
                    && !hitObstacle
                    && pPed->ai_role != PED_AI_ROLE_STATIONARY
                    && pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E
                    && pPed->spriteRemap != 38)
                {
                    if (tileType == 3)
                    {
                        angle = pPed->physics.angle;
                        if (angle != 256 && angle != 512 && angle != 768 && angle)
                        {
                            if (leftTile != 3)
                            {
                                if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                    && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                {
                                    pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                                    pPed->behaviorTimer = 4;
                                    pPed->physics.angle = (angle - 128) & 0x3FF;
                                }
                                pPed->targetTileX = 0;
                                canMove = 1;
                                pPed->angularSteeringVelocity = 0;
                            }
                            if (statusOut != 3)
                            {
                                if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                    && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                {
                                    pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                                    pPed->behaviorTimer = 4;
                                    pPed->physics.angle = (pPed->physics.angle + 128) & 0x3FF;
                                }
                                pPed->targetTileX = 0;
                                pPed->angularSteeringVelocity = 0;
                                canMove = 1;
                            }
                        }
                    }
                    if (Map_GetBlockLidPropertyAtWorldPos(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ) == 62)
                    {
                        switch ((Map_GetTileMetaData(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ + 0x400000)
                            & 0xC000) >> 14)
                        {
                        case 0:
                            if ((pPed->physics.worldX & 0x3F0000) > 0x200000)
                            {
                                if (((outNextX ^ pPed->physics.worldX) & 0xFF800000) != 0
                                    || ((pPed->physics.worldY ^ outNextY) & 0xFF800000) != 0)
                                {
                                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, outNextX, outNextY);
                                }
                                pPed->physics.worldX = outNextX;
                                pPed->physics.worldY = outNextY;
                                angle = pPed->physics.angle;
                                if (angle <= 640 && angle >= 384)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle + 128) & 0x3FF;
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                                    }
                                }
                                else if ((angle >= 896 && angle <= 1024) || (angle >= 0 && angle <= 128))
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle - 128) & 0x3FF;
                                    }
                                }
                            }
                            break;
                        case 1:
                            if ((pPed->physics.worldY & 0x3F0000) > 0x200000)
                            {
                                if (((pPed->physics.worldX ^ outNextX) & 0xFF800000) != 0
                                    || ((outNextY ^ pPed->physics.worldY) & 0xFF800000) != 0)
                                {
                                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, outNextX, outNextY);
                                }
                                pPed->physics.worldX = outNextX;
                                pPed->physics.worldY = outNextY;
                                angle = pPed->physics.angle;
                                if (angle <= 384 && angle >= 128)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle + 128) & 0x3FF;
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                                    }
                                }
                                else if (angle <= 896 && angle >= 640)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle - 128) & 0x3FF;
                                    }
                                }
                            }
                            break;
                        case 2:
                            if ((pPed->physics.worldX & 0x3F0000) < 0x200000)
                            {
                                if (((outNextX ^ pPed->physics.worldX) & 0xFF800000) != 0
                                    || ((pPed->physics.worldY ^ outNextY) & 0xFF800000) != 0)
                                {
                                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, outNextX, outNextY);
                                }
                                pPed->physics.worldX = outNextX;
                                pPed->physics.worldY = outNextY;
                                angle = pPed->physics.angle;
                                if (angle <= 640 && angle >= 384)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle - 128) & 0x3FF;
                                    }
                                }
                                angle = pPed->physics.angle;
                                if ((angle >= 896 && angle <= 1024) || (angle >= 0 && angle <= 128))
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle + 128) & 0x3FF;
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                                    }
                                }
                            }
                            break;
                        case 3:
                            if ((pPed->physics.worldY & 0x3F0000) < 0x200000)
                            {
                                if (((pPed->physics.worldX ^ outNextX) & 0xFF800000) != 0
                                    || ((outNextY ^ pPed->physics.worldY) & 0xFF800000) != 0)
                                {
                                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, outNextX, outNextY);
                                }
                                pPed->physics.worldX = outNextX;
                                pPed->physics.worldY = outNextY;
                                angle = pPed->physics.angle;
                                if (angle <= 384 && angle >= 128)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_LEFT;
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle - 128) & 0x3FF;
                                    }
                                }
                                else if (angle <= 896 && angle >= 640)
                                {
                                    if (pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                                    {
                                        pPed->behaviorTimer = 4;
                                        pPed->physics.angle = (angle + 128) & 0x3FF;
                                        pPed->combatState = COMBAT_STATE_DODGE_OBSTACLE_RIGHT;
                                    }
                                }
                            }
                            break;
                        }
                    }
                    if (tileType == 2
                        && !pPed->persistenceTier
                        && !hitObstacle
                        && pPed->combatState != PED_BEHAVIOR_COMBAT_READY
                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                    {
                        Entity_SnapToValidSidewalk(pPed);
                        pPed->driverActionMode = 12;
                        pPed->behaviorTimer = 20;
                    }
                    if (!pPed->persistenceTier
                        && tileType == 3
                        && pPed->waypointGoalType != GOAL_SNAP_TO_CARDINAL
                        && !hitObstacle
                        && pPed->combatState != PED_BEHAVIOR_COMBAT_READY
                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_LEFT
                        && pPed->combatState != COMBAT_STATE_DODGE_OBSTACLE_RIGHT)
                    {
                        probeX = pPed->physics.worldX + 48 * g_SineTable[pPed->physics.angle & 0x3FF];
                        probeY = pPed->physics.worldY + 48 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                        if ((int32_t)(probeX & 0xFFC00000) > 0
                            && (int32_t)(probeX & 0xFFC00000) < 0x3FC00000
                            && (int32_t)(probeY & 0xFFC00000) > 0
                            && (int32_t)(probeY & 0xFFC00000) < 0x3FC00000)
                        {
                            aheadTile = (uint8_t)(g_WorldGridTileMapArray[0][probeY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)
                                + (probeX >> 22)] & 0x70) >> 4;
                        }
                        if (slopeType && aheadTile == 5)
                            aheadTile = 3;
                        slopeType = 0;
                        if (!aheadTile)
                        {
                            if (!Map_CheckVerticalLayerPassability(probeX, probeY, pPed->physics.worldZ))
                            {
                                aheadTile = 5;
                                slopeType = 0;
                            }
                            else
                            {
                                aheadTile = 3;
                                slopeType = 1;
                            }
                        }
                        if (slopeType == 1 && aheadTile == 5)
                            aheadTile = 3;
                        if (aheadTile != 3 && slopeType != 1)
                        {
                            switch ((int8_t)(pPed->physics.angle / 128))
                            {
                            case 0:
                            case 7:
                                pPed->physics.angle = 0;
                                break;
                            case 1:
                            case 2:
                                pPed->physics.angle = 256;
                                break;
                            case 3:
                            case 4:
                                pPed->physics.angle = 512;
                                break;
                            case 5:
                            case 6:
                                pPed->physics.angle = 768;
                                break;
                            }
                            probeX = pPed->physics.worldX + (g_SineTable[(pPed->physics.angle - 256) & 0x3FF] << 6);
                            probeY = pPed->physics.worldY + (g_SineTable[((pPed->physics.angle - 256) & 0x3FF) + 256] << 6);
                            if ((int32_t)(probeX & 0xFFC00000) >= 0
                                && (int32_t)(probeX & 0xFFC00000) <= 0x3FC00000
                                && (int32_t)(probeY & 0xFFC00000) >= 0
                                && (int32_t)(probeY & 0xFFC00000) <= 0x3FC00000)
                            {
                                rightTile = (uint8_t)(g_WorldGridTileMapArray[0][probeY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)
                                    + (probeX >> 22)] & 0x70) >> 4;
                                if (!rightTile && Map_CheckVerticalLayerPassability(probeX, probeY, pPed->physics.worldZ) == 1)
                                    rightTile = 3;
                            }
                            else
                            {
                                rightTile = -1;
                            }
                            leftX = pPed->physics.worldX + (g_SineTable[(pPed->physics.angle + 256) & 0x3FF] << 6);
                            leftY = pPed->physics.worldY + (g_SineTable[((pPed->physics.angle + 256) & 0x3FF) + 256] << 6);
                            if ((int32_t)(leftX & 0xFFC00000) >= 0
                                && (int32_t)(leftX & 0xFFC00000) <= 0x3FC00000
                                && (int32_t)(leftY & 0xFFC00000) >= 0
                                && (int32_t)(leftY & 0xFFC00000) <= 0x3FC00000)
                            {
                                leftTile = (uint8_t)(g_WorldGridTileMapArray[0][leftY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)
                                    + (leftX >> 22)] & 0x70) >> 4;
                                if (!leftTile && Map_CheckVerticalLayerPassability(leftX, leftY, pPed->physics.worldZ) == 1)
                                    leftTile = 3;
                            }
                            else
                            {
                                leftTile = -1;
                            }
                            if (leftTile == 3 && rightTile == 3)
                            {
                                if (g_PedestrianPathAlternator == 1)
                                    rightTile = -1;
                                else
                                    leftTile = -1;
                                if (++g_PedestrianPathAlternator > 1)
                                    g_PedestrianPathAlternator = 0;
                            }
                            if (rightTile == 3)
                            {
                                switch (g_PedestrianSpreadCounter)
                                {
                                case 1:
                                    probeX += 10 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    probeY += 10 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                case 2:
                                    probeX += 26 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    probeY += 26 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                case 3:
                                    probeX += 40 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    probeY += 40 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                }
                                if (++g_PedestrianSpreadCounter > 4)
                                    g_PedestrianSpreadCounter = 1;
                                pPed->targetTileX = probeX;
                                pPed->targetTileY = probeY;
                                pPed->turnAngleDelta = 0;
                                pPed->waypointGoalType = GOAL_SNAP_TO_CARDINAL;
                            }
                            if (leftTile == 3)
                            {
                                switch (g_PedestrianSpreadCounter)
                                {
                                case 1:
                                    leftX += 10 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    leftY += 10 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                case 2:
                                    leftX += 26 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    leftY += 26 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                case 3:
                                    leftX += 40 * g_SineTable[pPed->physics.angle & 0x3FF];
                                    leftY += 40 * g_SineTable[(pPed->physics.angle & 0x3FF) + 256];
                                    break;
                                }
                                if (++g_PedestrianSpreadCounter > 4)
                                    g_PedestrianSpreadCounter = 1;
                                pPed->targetTileX = leftX;
                                pPed->targetTileY = leftY;
                                pPed->turnAngleDelta = 0;
                                pPed->waypointGoalType = GOAL_SNAP_TO_CARDINAL;
                            }
                        }
                    }
                }
            }
            ground = Map_GetTerrainHeightAt(outNextX, outNextY, pPed->physics.worldZ - 0x200000);
            if (pPed->physics.worldZ - 0x100000 <= ground && pPed->physics.worldZ + 0x100000 >= ground)
            {
                if (pPed->activeState)
                {
                    if ((g_WorldGridTileMapArray[0][outNextY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6) + (outNextX >> 22)]
                            & 0x70) == 0x10
                        && !pPed->parentVehicleId
                        && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
                        && pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING)
                    {
                        if (pPed->ai_role != PED_AI_ROLE_TERRAIN_HAZARD_18)
                        {
                            GlobalObject_SpawnAmbientEntity(
                                pPed->physics.worldX,
                                pPed->physics.worldY,
                                pPed->physics.worldZ + 1,
                                54,
                                pPed->physics.angle);
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pPed->physics.worldX,
                                pPed->physics.worldY,
                                pPed->physics.worldZ,
                                18);
                            if (pPed->isPlayerControlled != 1)
                                pPed->healthPercent = 0;
                        }
                        pPed->driverActionMode = ACTION_MODE_NORMAL;
                        pPed->ai_role = PED_AI_ROLE_TERRAIN_HAZARD_18;
                        pPed->activeState = PED_STATE_TERRAIN_HAZARD_LOOP_1;
                        pPed->healthPercent -= 3;
                    }
                    else if (pPed->ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
                    {
                        pPed->ai_role = PED_AI_ROLE_WANDERER;
                        pPed->healthPercent = 100;
                        pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
                    }
                }
                if (pPed->activeState < PED_STATE_VEHICLE_DODGE_START)
                    pPed->physics.worldZ = ground - 0x10000;
            }
            else
            {
                canMove = 0;
            }
            if (pPed->physics.worldZ + 0x100000 < ground)
            {
                canMove = 1;
                if (pPed->activeState < PED_STATE_EXITING_VEHICLE || pPed->activeState == PED_STATE_IDLE_STAND_WAIT)
                    pPed->activeState = PED_STATE_DROWNING_LOOP_1;
                if (pPed->ai_role != PED_AI_ROLE_VERTICAL_GAP_0A)
                    pPed->previousAiRole = pPed->ai_role;
                pPed->physics.worldZ += 0x20000;
                pPed->healthPercent -= 2;
                pPed->ai_role = PED_AI_ROLE_VERTICAL_GAP_0A;
                if (pPed->movementSpeed < 0)
                    pPed->physics.angle = (pPed->physics.angle + 512) & 0x3FF;
                pPed->movementSpeed = 1;
            }
            else if (pPed->ai_role == PED_AI_ROLE_VERTICAL_GAP_0A)
            {
                pPed->ai_role = pPed->previousAiRole;
                if (pPed->healthPercent > 0)
                    pPed->healthPercent = 100;
            }
            angle = pPed->physics.angle;
            if (pPed->previousAngle == angle)
                ++pPed->stuckFrameCounter;
            if (outNextX == pPed->physics.worldX && pPed->physics.worldY == outNextY)
                ++pPed->collisionObstructionTimer;
            else
                pPed->collisionObstructionTimer = 0;
            if (((pPed->collisionObstructionTimer > 8
                        && pPed->isPlayerControlled != 1
                        && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
                    || (pPed->collisionObstructionTimer > 4 && pPed->isPlayerControlled == 1 && pPed->targetTileX))
                && pPed->movementSpeed
                && pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
                && (pPed->combatState != PED_BEHAVIOR_COMBAT_READY || pPed->ai_role != PED_AI_ROLE_STATIONARY)
                && pPed->isActivelyFiring != 1
                && pPed->activeState != PED_STATE_STAND_UP_COOLDOWN
                && pPed->activeState != PED_STATE_CORPSE_DISSOLVE_2)
            {
                pPed->turnAngleDelta = 128;
                pPed->physics.angle = (angle + 320) & 0x3FF;
                pPed->collisionObstructionTimer = 0;
                if (pPed->ai_role == PED_AI_ROLE_FOLLOW_TARGET)
                {
                    pPed->driverActionMode = 13;
                    pPed->behaviorTimer = 20;
                }
            }
            if ((canMove == 1 || pPed->movementSpeed > 3 || pPed->ai_role == PED_AI_ROLE_UNKNOWN_0E)
                && !hitObstacle
                && (!blocked || pPed->ai_role == PED_AI_ROLE_VERTICAL_GAP_0A))
            {
                canMove = 1;
                if (outNextX > 0 && outNextY > 0 && outNextX < 0x40000000 && outNextY < 0x40000000)
                {
                    if (((outNextX ^ pPed->physics.worldX) & 0xFF800000) != 0
                        || ((pPed->physics.worldY ^ outNextY) & 0xFF800000) != 0)
                    {
                        Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pPed->entity_id, pPed, &pPed->physics, outNextX, outNextY);
                    }
                    pPed->physics.worldX = outNextX;
                    pPed->physics.worldY = outNextY;
                }
                else
                {
                    outNextX = pPed->physics.worldX;
                    outNextY = pPed->physics.worldY;
                }
            }
        }
        if (!canMove && (pPed->movementSpeed <= 3 || blocked))
        {
            if (pPed->combatState == PED_BEHAVIOR_VEHICLE_DODGE)
                pPed->physics.angle = (pPed->physics.angle + 128) & 0x3FF;
            if (pPed->isPlayerControlled != 1 && pPed->spriteRemap != 40 && pPed->spriteRemap != 39)
            {
                if (pPed->activeState < PED_STATE_EXITING_VEHICLE)
                {
                    pPed->driverActionMode = 12;
                    if (pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E)
                        pPed->combatState = COMBAT_STATE_NONE;
                    if (pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET && pPed->ai_role != PED_AI_ROLE_FLEEING)
                    {
                        pPed->behaviorTimer = 50;
                    }
                    else if (blocked)
                    {
                        pPed->driverActionMode = 13;
                        pPed->behaviorTimer = 100;
                        if (pPed->spriteRemap == 22)
                            pPed->behaviorTimer = 2;
                    }
                }
                if (pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE)
                    pPed->previousCombatState = COMBAT_STATE_NONE;
            }
            if (pPed->isPlayerControlled != 1
                && pPed->ai_role != PED_AI_ROLE_FLEEING
                && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
                && ((pPed->combatState == COMBAT_STATE_NONE && hitObstacle == 1)
                    || (pPed->combatState == COMBAT_STATE_NONE && !canMove)))
            {
                if (hitObstacle == 1)
                    angle = pPed->physics.angle + 64;
                else
                    angle = pPed->physics.angle - 384;
                pPed->driverActionMode = ACTION_MODE_NORMAL;
                pPed->behaviorTimer = 3;
                pPed->physics.angle = angle & 0x3FF;
            }
            else if (pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE && pPed->targetTileX > 0)
            {
                /* Retail pushes blocked as an extra argument (00451223); the callee ignores it. */
                ((void (*)(PedEntityStruct*, int8_t))AI_ResolveObstacleAvoidance)(pPed, blocked);
                pPed->turnAngleDelta = 0;
            }
            if (pPed->activeState > PED_STATE_KNOCKED_DOWN_1 && pPed->activeState < PED_STATE_KNOCKED_DOWN_4)
                pPed->physics.angle = (pPed->physics.angle - 256) & 0x3FF;
            if (pPed->ai_role != PED_AI_ROLE_UNKNOWN_0E
                && pPed->isPlayerControlled != 1
                && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
                && pPed->ai_role != PED_AI_ROLE_FLEEING)
            {
                pPed->targetTileX = 0;
            }
        }
    }
    if ((g_WorldGridTileMapArray[0][pPed->physics.worldY >> 22][((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6) + (pPed->physics.worldX >> 22)]
            & 0x70) == 0x10
        && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
        && pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        if (pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            if (pPed->ai_role != PED_AI_ROLE_TERRAIN_HAZARD_18)
            {
                if (pPed->globalObjectsPoolIndex > -1)
                    GlobalObj_DestroyInstance(pPed->globalObjectsPoolIndex);
                GlobalObject_SpawnAmbientEntity(
                    pPed->physics.worldX,
                    pPed->physics.worldY,
                    pPed->physics.worldZ + 1,
                    54,
                    pPed->physics.angle);
                Audio_PlaySpatialWorldSFX_IfInitialized(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ, 18);
                if (pPed->isPlayerControlled != 1)
                    pPed->healthPercent = 0;
            }
            pPed->ai_role = PED_AI_ROLE_TERRAIN_HAZARD_18;
            pPed->activeState = PED_STATE_TERRAIN_HAZARD_LOOP_1;
            pPed->healthPercent -= 3;
            if (pPed->healthPercent < 0)
                pPed->healthPercent = 0;
        }
    }
    else if (pPed->ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
    {
        pPed->ai_role = PED_AI_ROLE_WANDERER;
        pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
    }
    ground = Map_GetTerrainHeightAt(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ - 0x200000) - 0x10000;
    slopeType = 0;
    pBox = Collision_BuildBoundingMatrix(
        pPed->physics.worldX,
        pPed->physics.worldY,
        pPed->physics.worldZ,
        8,
        8,
        0,
        10,
        &g_ProcessOccupantCollision3DScratchpad);
    for (i = 0; i < 4; i++)
    {
        slopeType = g_WorldGridTileMapArray[0][pBox->corner_y[i] >> 22][(pBox->corner_x[i] >> 22)
            + ((int32_t)(pPed->physics.worldZ & 0xFFC0003F) >> 6)] & 0x80;
        if (slopeType)
        {
            probeY = Map_GetTerrainHeightAt(pBox->corner_x[i], pBox->corner_y[i], pPed->physics.worldZ - 0x400000) - 0x10000;
            if ((int32_t)(abs(ground - probeY) & 0xFFFF0000) > 0x100000)
            {
                slopeType = 0;
            }
            break;
        }
    }
    if (slopeType)
    {
        if (pPed->targetVehicleHandle > -1
            && (pPed->combatState == PED_BEHAVIOR_VEHICLE_BOARDING || pPed->combatState == PED_BEHAVIOR_VEHICLE_TRANSITION_13)
            && Vehicle_GetIsConvertible(pPed->targetVehicleHandle) == 1)
        {
            pPed->physics.groundZ = Vehicle_GetFromId(pPed->targetVehicleHandle)->physics_state.groundZ - 0x400000;
            if (pPed->physics.groundZ < 0)
                pPed->physics.groundZ = 0x10000;
        }
        else
        {
            pPed->physics.groundZ = ground - 0x400000;
        }
        if (pPed->physics.groundZ < 0)
            pPed->physics.groundZ = 0x10000;
        if (pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
        {
            pPed->physics.worldZ = ground;
            pPed->physics.groundZ = ground - 0x3FFFF6;
            if (pPed->physics.groundZ < 0)
                pPed->physics.groundZ = 0x10000;
        }
        if (pPed->combatState == PED_BEHAVIOR_VEHICLE_DODGE)
        {
            pPed->physics.groundZ -= 0x400000;
            if (pPed->physics.groundZ < 0)
                pPed->physics.groundZ = 0x10000;
        }
    }
    else
    {
        if (pPed->activeState < PED_STATE_VEHICLE_DODGE_START
            && pPed->activeState != PED_STATE_CARJACKED_FALL_1
            && pPed->activeState != PED_STATE_CARJACKED_FALL_2
            && pPed->targetVehicleHandle > 0
            && !Vehicle_GetIsConvertible(pPed->targetVehicleHandle))
        {
            pPed->physics.groundZ = pPed->physics.worldZ;
        }
        if (pPed->activeState >= PED_STATE_STAND_UP_COOLDOWN && pPed->activeState <= PED_STATE_CORPSE_DISSOLVE_2)
        {
            pPed->physics.worldZ = ground;
            pPed->physics.groundZ = ground + pPed->entity_id + 1;
            if (pPed->spriteRemap == 37)
                pPed->physics.groundZ = ground + 1;
        }
    }
    if (pPed->isActivelyFiring == 1 && pPed->isPlayerControlled != 1)
        pPed->movementSpeed = 0;
    Ped_TickState(pPed);
}

static __inline int32_t Fixed_Sin(int32_t a)
{
    return g_SineTable[a];
}
static __inline int32_t Fixed_Cos(int32_t a)
{
    return g_SineTable[a + 256];
}

//----- (004515F0) --------------------------------------------------------
void Entity_UpdateAttachedSubpart(PedEntityStruct* pPed)
{
    int32_t worldX;
    int16_t angle;
    int32_t worldY;
    int16_t attachmentType;
    VehicleEntityMaster* pVehicle;
    GlobalObjectEntry* pObject;
    PedEntityStruct* pParentPed;
    int16_t activeState;
    int32_t newX;
    int32_t newY;
    int16_t entityId;

    worldX = 0;
    angle = 0;
    worldY = 0;
    attachmentType = pPed->attachmentType;
    switch (attachmentType)
    {
    case 1:
        pVehicle = Vehicle_GetFromId(pPed->parentVehicleId);
        angle = pVehicle->physics_state.angle;
        worldX = pVehicle->physics_state.worldX;
        worldY = pVehicle->physics_state.worldY;
        pPed->movementSpeed = 1;
        pPed->physics.groundZ = pVehicle->physics_state.groundZ - 1;
        pPed->physics.worldZ = pVehicle->physics_state.worldZ - 1;
        break;
    case 2:
        pObject = Game_GetGlobalObjectById(pPed->parentVehicleId);
        angle = pObject->physics.angle;
        worldX = pObject->physics.worldX;
        worldY = pObject->physics.worldY;
        if (pPed->persistenceTier == 2 && pObject->ownerType == 4)
        {
            pParentPed = &g_PedEntityPool[pObject->ownerHandle];
            if (pParentPed)
                pPed->movementSpeed = pParentPed->movementSpeed;
            else
                pPed->movementSpeed = 0;
        }
        else
        {
            pPed->movementSpeed = 1;
        }
        break;
    case 3:
        pParentPed = &g_PedEntityPool[pPed->parentVehicleId];
        angle = pParentPed->physics.angle;
        worldX = pParentPed->physics.worldX;
        worldY = pParentPed->physics.worldY;
        pPed->movementSpeed = pParentPed->movementSpeed;
        activeState = pParentPed->activeState;
        if (activeState >= PED_STATE_EXITING_VEHICLE)
            pPed->activeState = activeState;
        break;
    }
    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
    worldX += pPed->renderOffsetY * Fixed_Sin(angle);
    worldY += pPed->renderOffsetY * Fixed_Cos(angle);
    newX = worldX + pPed->renderOffsetX * Fixed_Sin((angle + 256) & 0x3FF);
    pPed->physics.worldX = newX;
    newY = worldY + pPed->renderOffsetX * Fixed_Cos((angle + 256) & 0x3FF);
    pPed->physics.worldY = newY;
    entityId = pPed->entity_id;
    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, entityId, pPed, &pPed->physics, newX, newY);
    pPed->physics.angle = angle;
    Ped_TickState(pPed);
}

//----- (004517B0) --------------------------------------------------------
void AI_TickWorldEntities()
{
    PedEntityStruct* pPed;
    uint8_t isPlayerControlled;
    int16_t steering;
    int32_t worldY;
    int32_t worldX;
    int8_t spawnAttempt;
    int16_t tickedCount;
    int16_t i;

    tickedCount = 0;
    for (i = 0; i < 620; ++i)
    {
        pPed = &g_PedEntityPool[i];
        pPed->previousAngle = pPed->physics.angle;
        if (pPed->activeState == PED_STATE_INACTIVE)
            continue;
        if (pPed->isPlayerControlled == 1)
        {
            pPed->spriteRemap = 37;
            if (pPed->ai_role == PED_AI_ROLE_VERTICAL_GAP_0A || pPed->ai_role == PED_AI_ROLE_ARRESTED)
                pPed->angularSteeringVelocity = 0;
            if (pPed->combatState == PED_BEHAVIOR_UNARMED_ATTACK && pPed->movementSpeed < 0)
                pPed->combatState = COMBAT_STATE_NONE;
            pPed->isPlayerControlled = 1;

            g_ActivePlayerPedHandle = pPed->entity_id;

            if (pPed->ai_role == PED_AI_ROLE_WANDERER && pPed->combatState == COMBAT_STATE_NONE)
                Player_CacheActiveInteraction(Player_FindWithPedHandle(pPed->entity_id));
        }
        if (pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_5
            && pPed->ai_role != PED_AI_ROLE_DEAD
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_15
            && pPed->ai_role != PED_AI_ROLE_VERTICAL_GAP_0A)
        {
            isPlayerControlled = pPed->isPlayerControlled;
            if (isPlayerControlled != 1)
                goto not_player;
            if (!pPed->targetTileX)
            {
                if (pPed->ai_role == PED_AI_ROLE_ARRESTED
                    || pPed->healthPercent <= 0
                    || pPed->activeState == PED_STATE_STAND_UP_COOLDOWN
                    || pPed->ai_role == PED_AI_ROLE_VERTICAL_GAP_0A)
                {
                    g_PedEntityPool[0].angularSteeringVelocity = 0;
                }
                else
                {
                    steering = Player_GetSteeringAxisDirectionByPedHandle(pPed->entity_id);
                    if (steering < 0)
                        Player_UpdateSteeringInput(Player_FindWithPedHandle(pPed->entity_id), -1);
                    else if (steering > 0)
                        Player_UpdateSteeringInput(Player_FindWithPedHandle(pPed->entity_id), 1);
                    else
                        Player_UpdateSteeringInput(Player_FindWithPedHandle(pPed->entity_id), 0);
                    steering = Player_GetSteeringForceByPedHandle(pPed->entity_id);
                    Player_SetSteeringForceByPedHandle(pPed->entity_id, steering);
                    if (pPed->combatState == PED_BEHAVIOR_VEHICLE_DODGE)
                        g_PedEntityPool[i].angularSteeringVelocity = steering / 2;
                    else
                        g_PedEntityPool[i].angularSteeringVelocity = steering;
                }
            }
            isPlayerControlled = pPed->isPlayerControlled;
            if (isPlayerControlled == 1
                && pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE
                && ((pPed->activeState >= 1 && pPed->activeState < 17)
                    || pPed->activeState == 136
                    || pPed->isActivelyFiring == 1
                    || pPed->activeState == 48))
            {
                pPed->movement_input_intent = Player_GetIsThrottleActiveByPedHandle(pPed->entity_id);
                if (pPed->movement_input_intent > 0)
                    pPed->movement_input_intent = 3;
                switch (pPed->movement_input_intent)
                {
                case 0:
                    if (pPed->targetTileX <= 0)
                        pPed->movementSpeed = 0;
                    break;
                case 3:
                    if (Player_GetThrottleDirectionByPedHandle(pPed->entity_id) == 1)
                    {
                        if (!pPed->movementSpeed && pPed->isActivelyFiring == 1)
                        {
                            pPed->activeState = PED_STATE_WALK_9;
                            pPed->movementSpeed = 4;
                        }
                        if (!pPed->movementSpeed)
                            pPed->movementSpeed = 4;
                        else
                            ++pPed->movementSpeed;
                        pPed->targetTileX = 0;
                    }
                    else
                    {
                        if (pPed->activeState == PED_STATE_IDLE_COOLDOWN
                            || pPed->activeState == PED_STATE_UNKNOWN_63
                            || pPed->combatState == PED_BEHAVIOR_UNARMED_ATTACK)
                        {
                            pPed->activeState = PED_STATE_WALK_1;
                        }
                        pPed->movementSpeed = -2;
                        pPed->targetTileX = 0;
                    }
                    break;
                default:
                    pPed->movementSpeed = 0;
                    break;
                }
            }
            else
            {
            not_player:
                if (isPlayerControlled != 1)
                    pPed->movement_input_intent = 1;
            }
        }
        if (pPed->activeState == PED_STATE_WALK_1 && !pPed->movementSpeed)
            pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
        if (pPed->isActivelyFiring == 1
            && pPed->activeState != PED_STATE_STAND_UP_COOLDOWN
            && pPed->ai_role != PED_AI_ROLE_DEAD
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_5
            && pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
            && pPed->ai_role != PED_AI_ROLE_VERTICAL_GAP_0A
            && pPed->attachmentType <= 0
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_DODGE
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
            && pPed->ai_role != PED_AI_ROLE_ARRESTED
            && pPed->ai_role != PED_AI_ROLE_DRIVER
            && pPed->ai_role != PED_AI_ROLE_UNKNOWN_15)
        {
            AI_ProcessFireWeapon(pPed);
        }
        if (pPed->activeState == PED_STATE_IDLE_STAND_WAIT
            && pPed->isPlayerControlled != 1
            && pPed->combatState != PED_BEHAVIOR_COMBAT_READY
            && ++pPed->dwell_frame_timer > 16)
        {
            pPed->dwell_frame_timer = 0;
            pPed->activeState = PED_STATE_WALK_1;
            pPed->movementSpeed = 1;
        }
        if (pPed->movementSpeed < 0 && pPed->isPlayerControlled != 1)
            pPed->movementSpeed = 1;
        if (pPed->globalObjectsPoolIndex != -1)
        {
            --pPed->healthPercent;
            if (pPed->isPlayerControlled != 1)
                pPed->movementSpeed = 4;
        }
        if (pPed->healthPercent <= 0)
        {
            pPed->healthPercent = 0;
            if (pPed->activeState
                && pPed->ai_role != PED_AI_ROLE_DEAD
                && pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
                && pPed->ai_role != PED_AI_ROLE_DRIVER)
            {
                if (pPed->ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
                {
                    pPed->activeState = PED_STATE_INACTIVE;
                    Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
                }
                else
                {
                    if (pPed->activeState != PED_STATE_CORPSE_DISSOLVE_1)
                        Audio_PlaySpatialWorldSFX_IfInitialized(pPed->physics.worldX, pPed->physics.worldY, pPed->physics.worldZ, 25);
                    worldY = pPed->physics.worldY;
                    worldX = pPed->physics.worldX;
                    GlobalObject_SpawnAmbientEntity(worldX, worldY, Map_GetTerrainHeightAt(worldX, worldY, pPed->physics.worldZ) - 1, 63, pPed->entity_id);
                    pPed->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                }
                pPed->ai_role = PED_AI_ROLE_DEAD;
                pPed->driverActionMode = ACTION_MODE_NORMAL;
                pPed->attachmentType = 0;
            }
        }
        if (pPed->activeState == PED_STATE_INACTIVE)
            continue;
        if (pPed->angularSteeringVelocity)
        {
            pPed->physics.angle = (pPed->angularSteeringVelocity + pPed->physics.angle) & 0x3FF;
            if (!pPed->movementSpeed)
                Ped_TickState(pPed);
        }
        if (pPed->hasArrivedAtWaypoint == 1 && pPed->activeState < PED_STATE_EXITING_VEHICLE)
            pPed->movementSpeed = 0;
        if (!pPed->isActivelyFiring && pPed->activeState == PED_STATE_UNKNOWN_63)
            pPed->activeState = PED_STATE_IDLE_STAND_WAIT;
        if (pPed->activeState != PED_STATE_INACTIVE
            && !pPed->attachmentType
            && pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
            && pPed->activeState != PED_STATE_INACTIVE
            && !Entity_CheckCameraVisibility(pPed)
            && pPed->ai_role != PED_AI_ROLE_DEAD
            && pPed->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
            && !pPed->parentVehicleId
            && !pPed->persistenceTier
            && !pPed->isPlayerControlled
            && pPed->spriteRemap != 21
            && pPed->ai_role != PED_AI_ROLE_FLEEING
            && pPed->ai_role != PED_AI_ROLE_FOLLOW_TARGET
            && !pPed->isImmuneToCulling
            && pPed->persistenceTier != 1
            && pPed->ai_role != PED_AI_ROLE_TERRAIN_HAZARD_18)
        {
            pPed->activeState = PED_STATE_INACTIVE;
            Driver_UpdateSpriteAnimation(pPed);
            --g_ActivePedestrianCount;
            Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
            g_SpawnSuccessFlag = 0;
        }
        if ((pPed->ai_role == PED_AI_ROLE_DEAD || pPed->ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C)
            && !pPed->isImmuneToCulling
            && pPed->offscreenFrameCounter > 1000
            && (pPed->likelyFactionId != 1 || pPed->paletteId)
            && pPed->activeState)
        {
            pPed->activeState = PED_STATE_INACTIVE;
            Driver_UpdateSpriteAnimation(pPed);
            --g_ActivePedestrianCount;
            Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
            pPed->ai_role = PED_AI_ROLE_WANDERER;
            Trigger_CancelRoadblockPursuit(pPed->entity_id);
        }
        if (!pPed->attachmentType)
        {
            if (pPed->spriteRemap == 21
                || pPed->ai_role == PED_AI_ROLE_FOLLOW_TARGET
                || pPed->ai_role == PED_AI_ROLE_FLEEING
                || pPed->offscreenFrameCounter < 50
                || pPed->targetTileX)
            {
            check_position:
                if (!pPed->physics.worldX)
                    continue;
            }
            else if (pPed->likelyFactionId != 1 || pPed->paletteId || !pPed->physics.worldX)
            {
                if (pPed->spriteRemap != 36)
                    continue;
                goto check_position;
            }
            Entity_TickMovementAndCollision(pPed);
            if (pPed->spriteRemap == 25)
                ++tickedCount;
        }
        else
        {
            Entity_UpdateAttachedSubpart(pPed);
        }
    }
    if (g_ActivePedestrianCount < 200)
    {
        for (spawnAttempt = 0; spawnAttempt < 2; ++spawnAttempt)
        {
            Ped_TrySpawnAmbientEntity(-1);
            if (g_SpawnSuccessFlag == 1)
                break;
        }
    }
    if (++g_FrameTickMod4 == 4)
        g_FrameTickMod4 = 0;
    if (g_bShowVehicleDebugOverlay)
    {
        HUD_DismissNotificationByType(0x60u);
        sprintf(g_szStringScratchpad, "peds : %d", tickedCount);
        HUD_PrintTextMessage(g_szStringScratchpad, 0x60u);
    }
}

//----- (00451E60) --------------------------------------------------------
void Vehicle_ExitOrEjectOccupant(InteractionContext* pInteraction, int16_t pedHandle)
{
    VehicleEntityMaster* pVehicle;
    PedEntityStruct* pPed;
    CollisionFootprint3D* pFootprint;
    SpatialGridLinkNode* pBlocker;
    int32_t player;
    int32_t tileType;
    int32_t doorWorldX;
    int32_t doorWorldY;
    int32_t posX;
    int32_t posY;
    int32_t posZ;
    int32_t checkX;
    int32_t checkY;
    int16_t doorX;
    int16_t doorY;
    int16_t angle;
    int16_t driver;
    int16_t vehicleId;
    int16_t canExit;
    int8_t corner;
    uint8_t trainIdx;

    doorX = 0;
    posZ = 0;
    angle = 0;
    posX = 0;
    posY = 0;
    doorY = 0;
    driver = 0;
    pPed = &g_PedEntityPool[pedHandle];
    if (pPed->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
    {
        vehicleId = 0;
        canExit = 1;
        if (!pInteraction->state)
        {
            pVehicle = Vehicle_GetFromId(pInteraction->poolIdx);
            if (abs(pVehicle->currentVelocitySigned) > 4 || pVehicle->is_law_enforcement_lockable == 1)
            {
                canExit = 0;
            }
            else
            {
                if (pVehicle->model_id == 47)
                {
                    pVehicle->currentDriverEntityHandle = -1;
                    pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
                    player = Player_FindWithPedHandle(pedHandle);
                    pVehicle = Vehicle_GetFromId((int16_t)Player_GetUnarrestableTimer(player));
                    Player_SetLastVehicleParams(player, VINTERACTION_STATE_DRIVING, pVehicle->vehicle_id);
                    Player_SetTargetVehicleParams(player, VINTERACTION_STATE_DRIVING, pVehicle->vehicle_id);
                    Player_ClearUnarrestableTimer(player);
                }
                if (pVehicle->model_id != 47)
                {
                    if (Player_FindWithPedHandle(pedHandle) > -1)
                        Player_SetOccupiedVehicleId(Player_FindWithPedHandle(pedHandle), pVehicle->vehicle_id);
                    doorWorldX = pVehicle->door_rpx * g_SineTable[pVehicle->physics_state.angle & 0x3FF] + pVehicle->physics_state.worldX - 2;
                    doorWorldY = pVehicle->door_rpx * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256] + pVehicle->physics_state.worldY - 2;
                    checkX = (pVehicle->door_rpy + 2) * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF] + doorWorldX;
                    checkY = doorWorldY + (pVehicle->door_rpy + 2) * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
                    pFootprint = Collision_BuildBoundingMatrix(checkX, checkY,
                        pVehicle->physics_state.worldZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                    Collision_UpdateActiveAABB(pFootprint);
                    pBlocker = SpatialGrid_FindNearestEntity(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
                    for (corner = 0; corner < 4; corner++)
                    {
                        tileType = (uint8_t)(g_WorldGridTileMapArray[0][pFootprint->corner_y[corner] >> 22]
                            [(pFootprint->corner_x[corner] >> 22) + ((int32_t)(pVehicle->physics_state.worldZ & 0xFFC0003F) >> 6)]
                            & 0x70) >> 4;
                    }
                    checkX = doorWorldX + pVehicle->door_rpy * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF];
                    checkY = doorWorldY + pVehicle->door_rpy * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
                    pFootprint = Collision_BuildBoundingMatrix(checkX, checkY,
                        pVehicle->physics_state.worldZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                    Collision_UpdateActiveAABB(pFootprint);
                    if (Collision_TestFootprintAgainstWalls(pFootprint, 0) != -1)
                        tileType = 5;
                    Collision_UpdateActiveAABB(pFootprint);
                    if (Collision_CheckMapObjectIntersection(pFootprint, 1) != -1)
                        tileType = 5;
                    if (tileType == 5 || !tileType)
                    {
                        /* Any non-null value marks the exit as blocked. */
                        pBlocker = (SpatialGridLinkNode*)&pBlocker;
                    }
                    vehicleId = pVehicle->vehicle_id;
                    if (!pBlocker)
                    {
                        driver = pVehicle->currentDriverEntityHandle;
                        pPed->waypointGoalType = GOAL_NONE;
                        if (pVehicle->currentDriverEntityHandle >= 0)
                        {
                            Radio_UpdateIncidentVoiceLinkState(0, pVehicle->vehicle_id, 1, pVehicle->currentDriverEntityHandle);
                            canExit = 1;
                        }
                    }
                    else
                    {
                        driver = pVehicle->currentDriverEntityHandle;
                        g_PedEntityPool[driver].waypointGoalType = GOAL_NONE;
                        Radio_UpdateIncidentVoiceLinkState(0, pVehicle->vehicle_id, 1, pVehicle->currentDriverEntityHandle);
                        Vehicle_ResetAttachedObjects(pVehicle);
                        pVehicle->current_applied_force = 0;
                        pVehicle->field53_0xb7 = 0;
                        pVehicle->accelAccumulator = 0;
                        pVehicle->steering_correction_rate = 0;
                        pVehicle->currentDriverEntityHandle = -1;
                        if (!pVehicle->currentVelocitySigned)
                        {
                            pVehicle->scriptSpawned = 0;
                            pVehicle->despawn_countdown_timer = 0;
                        }
                        posX = pVehicle->physics_state.worldX + (pVehicle->chassis_half_length >> 1) * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
                        posY = pVehicle->physics_state.worldY + (pVehicle->chassis_half_length >> 1) * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
                        if (Vehicle_GetIsConvertible(g_PedEntityPool[driver].targetVehicleHandle) == 1
                            || g_PedEntityPool[driver].activeState == PED_STATE_SEATED_DRIVER_7F)
                        {
                            Collision_UnregisterObjectFromGrid(&g_PedEntityPool[driver], &g_PedEntityPool[driver].physics);
                        }
                        checkX = pVehicle->physics_state.worldX + (pVehicle->chassis_half_length + 8) * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
                        checkY = pVehicle->physics_state.worldY + (pVehicle->chassis_half_length + 8) * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
                        g_PedEntityPool[driver].physics.worldX = posX;
                        g_PedEntityPool[driver].physics.worldY = posY;
                        g_PedEntityPool[driver].physics.worldZ = pVehicle->physics_state.worldZ - 0x10000;
                        Collision_BuildBoundingMatrix(checkX, checkY, pVehicle->physics_state.worldZ, 4, 4, 0, 10,
                            &g_ProcessOccupantCollision3DScratchpad);
                        pBlocker = NULL;
                        g_PedEntityPool[driver].physics.angle = (pVehicle->physics_state.angle + 256) & 0x3FF;
                        g_PedEntityPool[driver].isPlayerControlled = 1;
                        g_PedEntityPool[driver].isActivelyFiring = 0;
                        RenderState_Initialize(&g_PedEntityPool[driver].physics,
                            g_PedEntityPool[driver].physics.worldX,
                            g_PedEntityPool[driver].physics.worldY,
                            g_PedEntityPool[driver].physics.worldZ,
                            g_PedEntityPool[driver].physics.angle,
                            g_SpriteBaseIndex_Objects);
                        g_PedEntityPool[driver].physics.groundZ = pVehicle->physics_state.groundZ - 0x10000;
                        PhysicsState_SetSpriteVramClut(&g_PedEntityPool[driver].physics, g_VramHardwareMemoryOffset);
                        PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
                        if (g_PedEntityPool[driver].activeState != PED_STATE_SEATED_DRIVER_7F && !Vehicle_GetIsConvertible(vehicleId))
                        {
                            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                                g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
                        }
                        else
                        {
                            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                                g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
                            g_PedEntityPool[driver].attachmentType = 0;
                            g_PedEntityPool[driver].parentVehicleId = 0;
                        }
                        g_PedEntityPool[driver].activeState = PED_STATE_VEHICLE_DODGE_START;
                        g_PedEntityPool[driver].physics.angle = pVehicle->physics_state.angle;
                        Driver_UpdateSpriteAnimation(&g_PedEntityPool[driver]);
                        g_PedEntityPool[driver].movementSpeed = 4;
                        g_PedEntityPool[driver].ai_role = PED_AI_ROLE_WANDERER;
                        g_PedEntityPool[driver].combatState = COMBAT_STATE_NONE;
                        g_PedEntityPool[driver].driverActionMode = ACTION_MODE_NORMAL;
                        Player_FinalizeVehicleExitHandshake(driver, pVehicle->vehicle_id);
                        canExit = 0;
                    }
                    SetSpatialQueryMutexLockZero();
                }
                else
                {
                    canExit = 0;
                }
            }
        }
        else
        {
            canExit = g_PedEntityPool[pedHandle].ai_role == PED_AI_ROLE_TRAIN;
            if (Train_CheckStationPlatformAlignment(g_PedEntityPool[pedHandle].trainIdx) == -1)
                return;
            if (!Train_DispatchEntityMessage(5u, g_PedEntityPool[pedHandle].trainIdx))
                Radio_UpdateIncidentVoiceLinkState(2, pInteraction->poolIdx, 1, pedHandle);
            else
                canExit = 0;
            driver = pedHandle;
        }
        if (canExit)
        {
            if ((g_PedEntityPool[driver].activeState == PED_STATE_INACTIVE
                    || g_PedEntityPool[driver].activeState == PED_STATE_VEHICLE_DODGE_START
                    || g_PedEntityPool[driver].attachmentType)
                && g_PedEntityPool[driver].healthPercent > 0
                && (g_PedEntityPool[driver].activeState == PED_STATE_VEHICLE_DODGE_START
                    || g_PedEntityPool[driver].activeState == PED_STATE_INACTIVE
                    || g_PedEntityPool[driver].attachmentType)
                && driver >= 0)
            {
                if (!pInteraction->state)
                {
                    Vehicle_ResetAttachedObjects(pVehicle);
                    pVehicle->current_applied_force = 0;
                    pVehicle->field53_0xb7 = 0;
                    pVehicle->accelAccumulator = 0;
                    pVehicle->steering_correction_rate = 0;
                    pVehicle->currentDriverEntityHandle = -1;
                    if (!pVehicle->currentVelocitySigned)
                    {
                        pVehicle->scriptSpawned = 0;
                        pVehicle->despawn_countdown_timer = 0;
                    }
                    pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
                    posX = pVehicle->physics_state.worldX;
                    posY = pVehicle->physics_state.worldY;
                    posZ = pVehicle->physics_state.worldZ;
                    doorX = pVehicle->door_rpx;
                    doorY = pVehicle->door_rpy;
                    angle = pVehicle->physics_state.angle;
                    g_PedEntityPool[driver].activeState = PED_STATE_EXITING_VEHICLE;
                    g_PedEntityPool[driver].targetVehicleHandle = pVehicle->vehicle_id;
                    if (pVehicle->car_vtype == V_MOTORCYCLE)
                    {
                        g_PedEntityPool[driver].activeState = PED_STATE_BIKE_DISMOUNT_1;
                        g_PedEntityPool[driver].combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                        pVehicle->status = VEHICLE_STATUS_BIKE_RIDER_TRANSITION;
                    }
                    else
                    {
                        Vehicle_UpdateAIStateHandshake(pVehicle);
                        Vehicle_StepOpenDoor(pVehicle->vehicle_id);
                    }
                    g_PedEntityPool[driver].combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
                    g_PedEntityPool[driver].ai_role = PED_AI_ROLE_WANDERER;
                    g_PedEntityPool[driver].driverActionMode = ACTION_MODE_NORMAL;
                }
                else if (pInteraction->state == VINTERACTION_STATE_IN_TRAIN)
                {
                    if (Train_IsLocomotiveCarriage(g_PedEntityPool[pedHandle].trainIdx) == 1)
                        Train_DispatchEntityMessage(2u, g_PedEntityPool[pedHandle].trainIdx);
                    Train_DispatchEntityMessage(7u, g_PedEntityPool[pedHandle].trainIdx);
                    trainIdx = g_PedEntityPool[pedHandle].trainIdx;
                    if (!Train_GetPlatformInteractionOffsets(0))
                        Train_AnimateCarriageDoors(g_PedEntityPool[pedHandle].trainIdx);
                    Train_DebarkPassenger(trainIdx, pedHandle);
                    Player_FinalizeTrainExitHandshake(pedHandle);
                    angle = g_PedEntityPool[pedHandle].physics.angle;
                    g_PedEntityPool[pedHandle].movementSpeed = 2;
                    g_PedEntityPool[pedHandle].activeState = PED_STATE_TRAIN_EXIT_1;
                    driver = pedHandle;
                }
                if (g_PedEntityPool[pedHandle].activeState != PED_STATE_TRAIN_EXIT_1)
                {
                    posX += doorX * g_SineTable[angle & 0x3FF];
                    posY += doorX * g_SineTable[(angle & 0x3FF) + 256];
                    if (Vehicle_GetIsConvertible(g_PedEntityPool[driver].targetVehicleHandle) == 1
                        || g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1)
                    {
                        Collision_UnregisterObjectFromGrid(&g_PedEntityPool[driver], &g_PedEntityPool[driver].physics);
                    }
                    if (g_PedEntityPool[pedHandle].activeState != PED_STATE_TRAIN_EXIT_1)
                    {
                        if (g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1)
                        {
                            g_PedEntityPool[driver].physics.worldX = posX + doorY * g_SineTable[(angle + 256) & 0x3FF];
                            g_PedEntityPool[driver].physics.worldY = posY + doorY * g_SineTable[((angle + 256) & 0x3FF) + 256];
                            angle = (angle + 256) & 0x3FF;
                        }
                        else
                        {
                            g_PedEntityPool[driver].physics.worldX = posX + (doorY - 8) * g_SineTable[(angle + 256) & 0x3FF];
                            g_PedEntityPool[driver].physics.worldY = posY + (doorY - 8) * g_SineTable[((angle + 256) & 0x3FF) + 256];
                        }
                        g_PedEntityPool[driver].physics.worldZ = posZ;
                    }
                }
                g_PedEntityPool[driver].isPlayerControlled = 1;
                g_PedEntityPool[driver].isActivelyFiring = 0;
                RenderState_Initialize(&g_PedEntityPool[driver].physics,
                    g_PedEntityPool[driver].physics.worldX,
                    g_PedEntityPool[driver].physics.worldY,
                    g_PedEntityPool[driver].physics.worldZ,
                    angle,
                    g_SpriteBaseIndex_Objects);
                PhysicsState_SetSpriteVramClut(&g_PedEntityPool[driver].physics, g_VramHardwareMemoryOffset);
                PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
                if (g_PedEntityPool[driver].activeState != PED_STATE_TRAIN_EXIT_1)
                {
                    if (g_PedEntityPool[driver].activeState != PED_STATE_BIKE_DISMOUNT_1 && !Vehicle_GetIsConvertible(vehicleId))
                    {
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                            g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
                    }
                    else
                    {
                        SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                            g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
                        g_PedEntityPool[driver].attachmentType = 0;
                        g_PedEntityPool[driver].parentVehicleId = 0;
                    }
                }
                Driver_UpdateSpriteAnimation(&g_PedEntityPool[driver]);
                if (g_PedEntityPool[driver].activeState == PED_STATE_TRAIN_EXIT_1
                    && g_PedEntityPool[driver].isPlayerControlled == 1)
                {
                    g_PedEntityPool[driver].activeState = PED_STATE_WALK_1;
                }
            }
        }
    }
}

//----- (00452960) --------------------------------------------------------
void Vehicle_AssignDriverAndHandleCarjacking(VehicleEntityMaster* pVehicle, int16_t pedId)
{
    int16_t currentDriverEntityHandle; 
    int16_t persistenceTier; 
    int16_t v4; 

    currentDriverEntityHandle = pVehicle->currentDriverEntityHandle;
    pVehicle->hasCollision = 1;
    Radio_UpdateIncidentVoiceLinkState(1, pedId, 0, pVehicle->vehicle_id);
    pVehicle->is_handbrake_active = 1;
    switch (pVehicle->driverAIClass)
    {
    case VEHICLE_CONTROL_ROAD_AI_03:
        if (g_PedEntityPool[pedId].spriteRemap != 40)
            Vehicle_MobilizeOccupantToTarget(pVehicle, pedId);
        break;
    /* Retail keeps separate jump-table slots for 5, 9 and 11 (00452960); their
       original bodies were optimised away, so these stores are never read. */
    case VEHICLE_CONTROL_UNKNOWN_05:
        v4 = 1;
        break;
    case VEHICLE_CONTROL_PURSUIT_AI_09:
        v4 = 2;
        break;
    case 11:
        v4 = 3;
        break;
    }
    persistenceTier = g_PedEntityPool[pedId].persistenceTier;
    if (persistenceTier == 1)
    {
        pVehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
    }
    else
    {
        pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
        if (persistenceTier)
            pVehicle->driverAIClass = VEHICLE_CONTROL_PARKED;
    }
    v4 = pVehicle->vehicle_id;
    pVehicle->is_emergency_braking = 0;
    pVehicle->accelAccumulator = 0;
    pVehicle->current_applied_force = 0;
    Vehicle_SetThrottleInput(v4, 0);
    g_PedEntityPool[pedId].activeState = PED_STATE_ENTER_CAR_DR_WAIT;
    if (pVehicle->car_vtype == V_MOTORCYCLE)
    {
        pVehicle->status = VEHICLE_STATUS_BIKE_RIDER_TRANSITION;
        g_PedEntityPool[pedId].activeState = PED_STATE_BIKE_MOUNT_1;
        if (currentDriverEntityHandle != -1)
        {
            g_PedEntityPool[pedId].activeState = PED_STATE_BIKE_TAKEOVER_1;
            g_PedEntityPool[pedId].physics.groundZ = pVehicle->physics_state.worldZ - 0x40000;
            g_PedEntityPool[currentDriverEntityHandle].activeState = PED_STATE_CARJACKED_FALL_1;
        }
    }
    pVehicle->currentDriverEntityHandle = pedId;
    if (currentDriverEntityHandle != -1)
        Radio_DispatchScannerEvent(
            0,
            pVehicle->vehicle_id,
            5,
            pVehicle->physics_state.worldX,
            pVehicle->physics_state.worldY,
            pVehicle->physics_state.worldZ);
    if (!pVehicle->scriptSpawned)
        pVehicle->despawn_countdown_timer = 4;
}

//----- (00452AF0) --------------------------------------------------------
void Pedestrian_ExecuteVehicleOrTrainBoarding(InteractionContext* pInteraction)
{
    int32_t checkY;
    int32_t worldX;
    bool isVehicle;
    int32_t angleOffset;
    int32_t worldY;
    VehicleEntityMaster* pVehicle;
    int16_t dist;
    int32_t checkX;
    int16_t tileType;
    int16_t corner;
    int16_t i;
    CollisionFootprint3D* pFootprint;
    int32_t destY;
    int32_t baseX;
    int16_t searchVehicles;
    int32_t destX;
    int16_t pedId;
    int32_t targetY;
    int32_t vehicleZ;
    SpatialGridLinkNode* pBlocker;
    int16_t driver;
    int16_t relAngle;
    int32_t targetX;
    int32_t baseY;
    int16_t step;
    SpatialGridLinkNode* pTrainNode;
    PedEntityStruct* pDriver;
    SpatialGridLinkNode* pNode;
    int16_t blocked;
    TrainCarriageState* pTrain;

    searchVehicles = 1;
    isVehicle = false;
    pedId = pInteraction->poolIdx;
    g_PedEntityPool[pedId].collisionObstructionTimer = 0;
    if ((g_PedEntityPool[pedId].ai_role == PED_AI_ROLE_ARRESTED
            || g_PedEntityPool[pedId].targetTileX
            || g_PedEntityPool[pedId].activeState < PED_STATE_WALK_1
            || g_PedEntityPool[pedId].activeState >= PED_STATE_EXITING_VEHICLE)
        && g_PedEntityPool[pedId].activeState != PED_STATE_IDLE_STAND_WAIT)
        return;

    for (dist = 1; dist < 8; dist++)
    {
        for (step = 0; step < 17; step++)
        {
            angleOffset = step * 32;
            destX = g_PedEntityPool[pedId].physics.worldX
                + g_SineTable[(g_PedEntityPool[pedId].physics.angle + angleOffset) & 0x3FF] * dist * 12;
            destY = g_PedEntityPool[pedId].physics.worldY
                + g_SineTable[((g_PedEntityPool[pedId].physics.angle + angleOffset) & 0x3FF) + 256] * dist * 12;
            pFootprint = Collision_BuildBoundingMatrix(destX, destY,
                g_PedEntityPool[pedId].physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_PED, pedId);
            if (!pNode)
                SetSpatialQueryMutexLockZero();
            if (pNode)
                break;
            pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pedId);
            if (!pNode)
                SetSpatialQueryMutexLockZero();
            if (pNode)
            {
                isVehicle = true;
                break;
            }
            destX = g_PedEntityPool[pedId].physics.worldX
                + g_SineTable[(g_PedEntityPool[pedId].physics.angle - angleOffset) & 0x3FF] * dist * 12;
            destY = g_PedEntityPool[pedId].physics.worldY
                + g_SineTable[((g_PedEntityPool[pedId].physics.angle - angleOffset) & 0x3FF) + 256] * dist * 12;
            pFootprint = Collision_BuildBoundingMatrix(destX, destY,
                g_PedEntityPool[pedId].physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
            pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_PED, pedId);
            if (!pNode)
                SetSpatialQueryMutexLockZero();
            if (pNode)
                break;
            pNode = SpatialGrid_QueryProximityArea(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pedId);
            if (!pNode)
                SetSpatialQueryMutexLockZero();
            if (pNode)
            {
                isVehicle = true;
                break;
            }
        }
        if (pNode)
            break;
    }

    if (pNode && !isVehicle && g_PedEntityPool[pedId].driverActionMode != 11)
    {
        searchVehicles = 0;
        do
        {
            pTrain = (TrainCarriageState*)pNode->pEntityStruct.pGlobalObj;
            pTrainNode = pNode;
            worldX = pTrain->bogies[0].physics.worldX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 32;
            worldY = pTrain->bogies[0].physics.worldY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 32;
            baseX = pTrain->bogies[0].physics.worldX - g_SineTable[pTrain->bogies[0].physics.angle & 0x3FF] * 2;
            baseY = pTrain->bogies[0].physics.worldY - g_SineTable[(pTrain->bogies[0].physics.angle & 0x3FF) + 256] * 2;
            if (g_PedEntityPool[pedId].waypointGoalType != GOAL_TRANSIT_BOARD_1
                && g_PedEntityPool[pedId].waypointGoalType != GOAL_TRANSIT_BOARD_2)
            {
                relAngle = (Math_Atan2_FixedPoint(pTrain->bogies[0].physics.worldY - g_PedEntityPool[pedId].physics.worldY,
                                pTrain->bogies[0].physics.worldX - g_PedEntityPool[pedId].physics.worldX)
                               - pTrain->bogies[0].physics.angle) & 0x3FF;
                if (relAngle > 0 && relAngle < 512)
                {
                    destX = baseX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 56;
                    destY = baseY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 56;
                }
                else
                {
                    destX = baseX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * -56;
                    destY = baseY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * -56;
                }
                g_PedEntityPool[pedId].ai_role = 17;
            }
            if (g_PedEntityPool[pedId].waypointGoalType == GOAL_TRANSIT_BOARD_1)
            {
                relAngle = (Math_Atan2_FixedPoint(pTrain->bogies[0].physics.worldY - g_PedEntityPool[pedId].physics.worldY,
                                pTrain->bogies[0].physics.worldX - g_PedEntityPool[pedId].physics.worldX)
                               - pTrain->bogies[0].physics.angle) & 0x3FF;
                if (relAngle > 0 && relAngle < 512)
                {
                    destX = baseX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 56;
                    destY = baseY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 56;
                }
                else
                {
                    destX = baseX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * -56;
                    destY = baseY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * -56;
                }
            }
            if (g_PedEntityPool[pedId].waypointGoalType == GOAL_TRANSIT_BOARD_2
                || g_PedEntityPool[pedId].waypointGoalType == GOAL_TRANSIT_BOARD_1
                    && g_PedEntityPool[pedId].ai_role == PED_AI_ROLE_TRANSIT_BOARD_0F)
            {
                relAngle = (Math_Atan2_FixedPoint(pTrain->bogies[0].physics.worldY - g_PedEntityPool[pedId].physics.worldY,
                                pTrain->bogies[0].physics.worldX - g_PedEntityPool[pedId].physics.worldX)
                               - pTrain->bogies[0].physics.angle) & 0x3FF;
                if (relAngle > 0 && relAngle < 512)
                {
                    destX = baseX + g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 16;
                    destY = baseY + g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 16;
                }
                else
                {
                    destX = baseX - g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 16;
                    destY = baseY - g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 16;
                }
            }
            if (!Train_DispatchEntityMessage(5, pNode->entityId / 4))
                break;
            if (Train_DispatchEntityMessage(5, pNode->entityId / 4))
            {
                g_PedEntityPool[pedId].ai_role = PED_AI_ROLE_WANDERER;
                pNode = NULL;
                g_PedEntityPool[pedId].movementSpeed = 0;
                g_PedEntityPool[pedId].waypointGoalType = GOAL_NONE;
                g_PedEntityPool[pedId].targetTileX = 0;
                g_PedEntityPool[pedId].sourceX = 0;
                break;
            }
            pNode = pNode->pNextNode;
        } while (pNode);

        if (pNode)
        {
            if (g_PedEntityPool[pedId].waypointGoalType != GOAL_TRANSIT_BOARD_1
                && g_PedEntityPool[pedId].waypointGoalType != GOAL_TRANSIT_BOARD_2)
            {
                Pedestrian_RequestMovementToWaypoint(&g_PedEntityPool[pedId], destX, destY, relAngle, GOAL_TRANSIT_BOARD_1);
                g_PedEntityPool[pedId].movementSpeed = 4;
                g_PedEntityPool[pedId].movement_input_intent = 1;
            }
            else if (g_PedEntityPool[pedId].waypointGoalType == GOAL_TRANSIT_BOARD_1
                && g_PedEntityPool[pedId].ai_role == PED_AI_ROLE_TRANSIT_BOARD_0F)
            {
                g_PedEntityPool[pedId].movementSpeed = 2;
                Pedestrian_RequestMovementToWaypoint(&g_PedEntityPool[pedId], destX, destY, relAngle, GOAL_TRANSIT_BOARD_2);
            }
            else if (g_PedEntityPool[pedId].waypointGoalType == GOAL_TRANSIT_BOARD_2
                && g_PedEntityPool[pedId].ai_role == PED_AI_ROLE_TRANSIT_BOARD_10)
            {
                relAngle = (Math_Atan2_FixedPoint(pTrain->bogies[0].physics.worldY - g_PedEntityPool[pedId].physics.worldY,
                                pTrain->bogies[0].physics.worldX - g_PedEntityPool[pedId].physics.worldX)
                               - pTrain->bogies[0].physics.angle) & 0x3FF;
                if (relAngle >= 512 && relAngle < 1024)
                {
                    worldX = pTrain->bogies[0].physics.worldX - g_SineTable[(pTrain->bogies[0].physics.angle - 256) & 0x3FF] * 32;
                    worldY = pTrain->bogies[0].physics.worldY - g_SineTable[((pTrain->bogies[0].physics.angle - 256) & 0x3FF) + 256] * 32;
                    g_PedEntityPool[pedId].physics.angle = (pTrain->bogies[0].physics.angle - 256) & 0x3FF;
                }
                else
                {
                    g_PedEntityPool[pedId].physics.angle = (pTrain->bogies[0].physics.angle + 256) & 0x3FF;
                }
                if (((worldX ^ g_PedEntityPool[pedId].physics.worldX) & 0xFF800000) != 0
                    || ((worldY ^ g_PedEntityPool[pedId].physics.worldY) & 0xFF800000) != 0)
                {
                    Collision_UnregisterObjectFromGrid(&g_PedEntityPool[pedId], &g_PedEntityPool[pedId].physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pedId, &g_PedEntityPool[pedId],
                        &g_PedEntityPool[pedId].physics, worldX, worldY);
                }
                g_PedEntityPool[pedId].physics.worldX = worldX;
                g_PedEntityPool[pedId].physics.worldY = worldY;
                g_PedEntityPool[pedId].waypointGoalType = GOAL_WALK_TO_POINT;
                g_CurrentBoardingPassengerPedId = pedId;
                Train_DispatchEntityMessage(9, pTrainNode->entityId / 4);
                g_PedEntityPool[pedId].targetVehicleHandle = -1;
                Radio_UpdateIncidentVoiceLinkState(1, pedId, 2, pTrainNode->entityId / 4);
                g_PedEntityPool[pedId].activeState = PED_STATE_TRAIN_BOARD_1;
                g_PedEntityPool[pedId].ai_role = PED_AI_ROLE_TRAIN;
                g_PedEntityPool[pedId].trainIdx = pTrainNode->entityId / 4;
                Player_FinalizeTrainEntryHandshake(pedId);
            }
        }
    }
    SetSpatialQueryMutexLockZero();
    if (searchVehicles != 1)
        return;

    if (g_PedEntityPool[pedId].driverActionMode != 11)
    {
        for (dist = 1; dist < 8; dist++)
        {
            for (i = 0; i < 17; i++)
            {
                checkX = g_PedEntityPool[pedId].physics.worldX + g_SineTable[(g_PedEntityPool[pedId].physics.angle + i * 32) & 0x3FF] * dist * 24;
                checkY = g_PedEntityPool[pedId].physics.worldY + g_SineTable[((g_PedEntityPool[pedId].physics.angle + i * 32) & 0x3FF) + 256] * dist * 24;
                pFootprint = Collision_BuildBoundingMatrix(checkX, checkY, g_PedEntityPool[pedId].physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                pNode = SpatialGrid_FindNearestEntity(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pedId);
                if (!pNode)
                    SetSpatialQueryMutexLockZero();
                if (pNode)
                    break;
                checkX = g_PedEntityPool[pedId].physics.worldX + g_SineTable[(g_PedEntityPool[pedId].physics.angle - i * 32) & 0x3FF] * dist * 24;
                checkY = g_PedEntityPool[pedId].physics.worldY + g_SineTable[((g_PedEntityPool[pedId].physics.angle - i * 32) & 0x3FF) + 256] * dist * 24;
                pFootprint = Collision_BuildBoundingMatrix(checkX, checkY, g_PedEntityPool[pedId].physics.worldZ, 2, 2, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
                pNode = SpatialGrid_FindNearestEntity(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_PED, pedId);
                if (!pNode)
                    SetSpatialQueryMutexLockZero();
                if (pNode)
                    break;
            }
            if (pNode)
                break;
        }
    }
    if (pNode || g_PedEntityPool[pedId].driverActionMode == 11)
    {
        SetSpatialQueryMutexLockZero();

        if (g_PedEntityPool[pedId].driverActionMode == 11)
        {
            pVehicle = Vehicle_GetFromId(g_PedEntityPool[pedId].targetVehicleHandle);
            /* Any non-null value lets the boarding checks below proceed. */
            pNode = (SpatialGridLinkNode*)&pVehicle;
            if (Crane_IsVehicleTargetedOrStored(g_PedEntityPool[pedId].targetVehicleHandle) == 1)
                return;
            if (pVehicle->currentVelocitySigned > 4)
            {
                g_PedEntityPool[pedId].driverActionMode = ACTION_MODE_NORMAL;
                g_PedEntityPool[pedId].targetVehicleHandle = -1;
                g_PedEntityPool[pedId].targetTileX = 0;
            }
        }
        else
        {
            pVehicle = pNode->pEntityStruct.pVehicle;
        }

        worldX = pVehicle->physics_state.worldX + g_SineTable[pVehicle->physics_state.angle & 0x3FF] * pVehicle->door_rpx;
        worldY = pVehicle->physics_state.worldY + g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256] * pVehicle->door_rpx;
        targetX = worldX + g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF] * (pVehicle->door_rpy - 4);
        targetY = worldY + g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256] * (pVehicle->door_rpy - 4);
        checkX = worldX + g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF] * (pVehicle->door_rpy + 2);
        checkY = worldY + g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256] * (pVehicle->door_rpy + 2);
        if (pVehicle->model_id == 42 && Pursuit_IsVehicleTargetedByActiveSquad(pVehicle->vehicle_id) == 1
            || pVehicle->attachedChildCount > 0
            || pVehicle->is_law_enforcement_lockable == 1
            || pVehicle->doors_locked == 1
            || g_PedEntityPool[pedId].globalObjectsPoolIndex >= 0
            || pVehicle->damagePercent >= 100)
        {
            pNode = NULL;
        }

        pFootprint = Collision_BuildBoundingMatrix(checkX, checkY, pVehicle->physics_state.worldZ, 4, 4, 0, 10,
            &g_ProcessOccupantCollision3DScratchpad);
        pBlocker = SpatialGrid_FindNearestEntity(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
        SetSpatialQueryMutexLockZero();
        blocked = 0;
        vehicleZ = pVehicle->physics_state.worldZ;
        for (corner = 0; corner < 3; corner++)
        {
            tileType = (uint8_t)(g_WorldGridTileMapArray[0][pFootprint->corner_y[corner] >> 22]
                [(pFootprint->corner_x[corner] >> 22) + ((int32_t)(vehicleZ & 0xFFC0003F) >> 6)] & 0x70) >> 4;
        }
        checkX = worldX + g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF] * pVehicle->door_rpy;
        checkY = worldY + g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256] * pVehicle->door_rpy;
        pFootprint = Collision_BuildBoundingMatrix(checkX, checkY, vehicleZ, 8, 8, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pFootprint);
        if (Collision_TestFootprintAgainstWalls(pFootprint, 0) != -1)
            tileType = 5;
        if (tileType == 5)
            pBlocker = (SpatialGridLinkNode*)&pBlocker;
        if (pBlocker)
            blocked = 1;
        if (pVehicle->currentVelocitySigned < -4 || pVehicle->currentVelocitySigned > 8 || pVehicle->bForceSimActive || blocked)
            pNode = NULL;
        driver = pVehicle->currentDriverEntityHandle;
        if (driver > 0)
        {
            pDriver = &g_PedEntityPool[driver];
            if (pDriver->isPlayerControlled != 1 && pDriver->likelyFactionId == 1 && !pDriver->paletteId)
                pNode = NULL;
        }

        if (pNode)
        {
            if (targetX - 0x100000 < g_PedEntityPool[pedId].physics.worldX
                && targetX + 0x100000 > g_PedEntityPool[pedId].physics.worldX
                && targetY - 0x100000 < g_PedEntityPool[pedId].physics.worldY
                && targetY + 0x100000 > g_PedEntityPool[pedId].physics.worldY)
            {
                g_PedEntityPool[pedId].movementSpeed = 2;
            }
            if (targetX - 0x80000 < g_PedEntityPool[pedId].physics.worldX
                && targetX + 0x80000 > g_PedEntityPool[pedId].physics.worldX
                && targetY - 0x80000 < g_PedEntityPool[pedId].physics.worldY
                && targetY + 0x80000 > g_PedEntityPool[pedId].physics.worldY
                && g_PedEntityPool[pedId].activeState < PED_STATE_EXITING_VEHICLE)
            {
                g_PedEntityPool[pedId].physics.angle = pVehicle->physics_state.angle;
                pVehicle->aiActionOverrideState = 0;
                pVehicle->is_emergency_braking = 0;
                if (((targetX ^ g_PedEntityPool[pedId].physics.worldX) & 0xFF800000) != 0
                    || ((targetY ^ g_PedEntityPool[pedId].physics.worldY) & 0xFF800000) != 0)
                {
                    Collision_UnregisterObjectFromGrid(&g_PedEntityPool[pedId], &g_PedEntityPool[pedId].physics);
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, pedId, &g_PedEntityPool[pedId],
                        &g_PedEntityPool[pedId].physics, targetX, targetY);
                }
                g_PedEntityPool[pedId].physics.worldX = targetX;
                g_PedEntityPool[pedId].physics.worldY = targetY;
                g_PedEntityPool[pedId].physics.worldZ = pVehicle->physics_state.worldZ;
                g_PedEntityPool[pedId].movementSpeed = pVehicle->currentVelocitySigned;
                driver = pVehicle->currentDriverEntityHandle;
                if (driver > 0)
                {
                    pDriver = &g_PedEntityPool[driver];
                    if (pDriver->likelyFactionId != 1 || pDriver->paletteId)
                        g_PedEntityPool[pedId].passengerSlotEntityId = driver;
                }
                g_PedEntityPool[pedId].targetVehicleHandle = pVehicle->vehicle_id;
                if (g_PedEntityPool[pedId].isPlayerControlled == 1)
                    Vehicle_AssignDriverAndHandleCarjacking(pVehicle, pedId);
                g_PedEntityPool[pedId].driverActionMode = ACTION_MODE_NORMAL;
                g_PedEntityPool[pedId].combatState = PED_BEHAVIOR_VEHICLE_BOARDING;
                pVehicle->is_law_enforcement_lockable = 1;
                g_PedEntityPool[pedId].ai_role = PED_AI_ROLE_DRIVER;
            }
            else
            {
                driver = pVehicle->currentDriverEntityHandle;
                if (driver > 0)
                {
                    pDriver = &g_PedEntityPool[driver];
                    if (pDriver->likelyFactionId != 1 || pDriver->paletteId)
                    {
                        Pedestrian_RequestMovementToWaypoint(&g_PedEntityPool[pedId], targetX, targetY,
                            Math_Atan2_FixedPoint(pVehicle->physics_state.worldY - g_PedEntityPool[pedId].physics.worldY,
                                pVehicle->physics_state.worldX - g_PedEntityPool[pedId].physics.worldX) & 0x3FF,
                            GOAL_BOARD_VEHICLE);
                        g_PedEntityPool[pedId].passengerSlotEntityId = pVehicle->currentDriverEntityHandle;
                        g_PedEntityPool[pedId].targetVehicleHandle = pVehicle->vehicle_id;
                    }
                }
                else
                {
                    g_PedEntityPool[pedId].targetVehicleHandle = pVehicle->vehicle_id;
                    Pedestrian_RequestMovementToWaypoint(&g_PedEntityPool[pedId], targetX, targetY,
                        Math_Atan2_FixedPoint(pVehicle->physics_state.worldY - g_PedEntityPool[pedId].physics.worldY,
                            pVehicle->physics_state.worldX - g_PedEntityPool[pedId].physics.worldX) & 0x3FF,
                        GOAL_BOARD_VEHICLE);
                }
                g_PedEntityPool[pedId].movementSpeed = 4;
                g_PedEntityPool[pedId].movement_input_intent = 1;
            }
        }
    }
    SetSpatialQueryMutexLockZero();
}

//----- (00453AB0) --------------------------------------------------------
uint8_t Vehicle_ProcessOccupantExit(int16_t vehicleId)
{
    VehicleEntityMaster* pVehicle;
    CollisionFootprint3D* pFootprint;
    int32_t slopeType;
    int32_t posZ;
    int32_t checkX;
    int32_t checkY;
    int16_t halfLength;
    int16_t doorX;
    int16_t doorY;
    int16_t angle;
    int16_t driver;
    int16_t vehicleHandle;
    int32_t exitX;
    int32_t exitY;
    int32_t clearX;
    uint32_t tileType;
    int32_t clearY;
    int32_t seatX;
    int32_t seatY;
    SpatialGridLinkNode* pBlocker;
    int8_t corner;
    int8_t speed;
    int16_t canExit;

    driver = 0;
    speed = 0;
    vehicleHandle = 0;
    canExit = 1;
    pVehicle = Vehicle_GetFromId(vehicleId);
    if (pVehicle->currentVelocitySigned > 8 || pVehicle->model_id == 47)
    {
        canExit = 0;
    }
    else
    {
        angle = pVehicle->physics_state.angle;
        checkX = (pVehicle->door_rpy + 2) * g_SineTable[(angle + 256) & 0x3FF]
            + pVehicle->door_rpx * g_SineTable[angle & 0x3FF]
            + pVehicle->physics_state.worldX;
        checkY = (pVehicle->door_rpy + 2) * g_SineTable[((angle + 256) & 0x3FF) + 256]
            + pVehicle->door_rpx * g_SineTable[(angle & 0x3FF) + 256]
            + pVehicle->physics_state.worldY;
        pFootprint = Collision_BuildBoundingMatrix(checkX, checkY,
            pVehicle->physics_state.worldZ, 4, 4, 0, 10, &g_ProcessOccupantCollision3DScratchpad);
        Collision_UpdateActiveAABB(pFootprint);
        pBlocker = SpatialGrid_FindNearestEntity(pFootprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
        for (corner = 0; corner < 4; corner++)
        {
            tileType = (uint8_t)(g_WorldGridTileMapArray[0][pFootprint->corner_y[corner] >> 22]
                [((int32_t)(pVehicle->physics_state.worldZ & 0xFFC0003F) >> 6) + (pFootprint->corner_x[corner] >> 22)]
                & 0x70) >> 4;
            if (Collision_TestFootprintAgainstWalls(pFootprint, 0) != -1)
                tileType = 5;
            if (tileType == 5 || tileType == 0)
            {
                /* Any non-null value marks the exit as blocked. */
                pBlocker = (SpatialGridLinkNode*)&pBlocker;
                break;
            }
        }
        vehicleHandle = pVehicle->vehicle_id;
        if (!pBlocker)
        {
            speed = (int8_t)pVehicle->currentVelocitySigned;
            if (pVehicle->currentDriverEntityHandle > -1)
            {
                driver = pVehicle->currentDriverEntityHandle;
                g_PedEntityPool[driver].offscreenFrameCounter = 0;
                Radio_UpdateIncidentVoiceLinkState(0, pVehicle->vehicle_id, 1, pVehicle->currentDriverEntityHandle);
            }
            canExit = 1;
            SetSpatialQueryMutexLockZero();
        }
        else
        {
            driver = pVehicle->currentDriverEntityHandle;
            g_PedEntityPool[driver].offscreenFrameCounter = 0;
            halfLength = pVehicle->chassis_half_length >> 1;
            exitX = pVehicle->physics_state.worldX + halfLength * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
            exitY = pVehicle->physics_state.worldY + halfLength * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
            if (Vehicle_GetIsConvertible(g_PedEntityPool[driver].targetVehicleHandle) == 1
                || g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1
                || pVehicle->car_vtype == V_MOTORCYCLE)
            {
                Collision_UnregisterObjectFromGrid(&g_PedEntityPool[driver], &g_PedEntityPool[driver].physics);
            }
            clearX = pVehicle->physics_state.worldX + (pVehicle->chassis_half_length + 8) * g_SineTable[pVehicle->physics_state.angle & 0x3FF];
            clearY = pVehicle->physics_state.worldY + (pVehicle->chassis_half_length + 8) * g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
            g_PedEntityPool[driver].physics.worldX = exitX;
            g_PedEntityPool[driver].physics.worldY = exitY;
            g_PedEntityPool[driver].physics.worldZ = pVehicle->physics_state.worldZ;
            pFootprint = Collision_BuildBoundingMatrix(clearX, clearY, pVehicle->physics_state.worldZ, 4, 4, 0, 10,
                &g_ProcessOccupantCollision3DScratchpad);
            pBlocker = NULL;
            if (AI_EvaluateTrajectorySafety(pFootprint, &g_PedEntityPool[driver], &slopeType, &tileType, clearX, clearY) != 1)
                g_PedEntityPool[driver].physics.angle = pVehicle->physics_state.angle;
            else
                g_PedEntityPool[driver].physics.angle = 256;
            g_PedEntityPool[driver].entity_id = driver;
            g_PedEntityPool[driver].isPlayerControlled = 0;
            g_PedEntityPool[driver].isActivelyFiring = 0;
            g_PedEntityPool[driver].physics.groundZ = pVehicle->physics_state.groundZ - 0x10000;
            RenderState_Initialize(&g_PedEntityPool[driver].physics,
                g_PedEntityPool[driver].physics.worldX,
                g_PedEntityPool[driver].physics.worldY,
                g_PedEntityPool[driver].physics.worldZ,
                g_PedEntityPool[driver].physics.angle,
                g_SpriteBaseIndex_Objects);
            PhysicsState_SetSpriteVramClut(&g_PedEntityPool[driver].physics, g_VramHardwareMemoryOffset);
            PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
            if (g_PedEntityPool[driver].activeState != PED_STATE_BIKE_DISMOUNT_1
                && g_PedEntityPool[driver].activeState != PED_STATE_SEATED_DRIVER_7F
                && !Vehicle_GetIsConvertible(vehicleHandle))
            {
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                    g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
            }
            else
            {
                SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                    g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
                g_PedEntityPool[driver].attachmentType = 0;
                g_PedEntityPool[driver].parentVehicleId = 0;
            }
            g_PedEntityPool[driver].activeState = PED_STATE_VEHICLE_DODGE_START;
            Driver_UpdateSpriteAnimation(&g_PedEntityPool[driver]);
            g_PedEntityPool[driver].movementSpeed = 4;
            pVehicle->current_applied_force = 0;
            pVehicle->is_emergency_braking = 1;
            pVehicle->field53_0xb7 = 0;
            pVehicle->accelAccumulator = 0;
            pVehicle->steering_correction_rate = 0;
            pVehicle->currentDriverEntityHandle = -1;
            pVehicle->is_law_enforcement_lockable = 0;
            if (pVehicle->road_segment_id > -1 && pVehicle->road_segment_id == g_ActiveProcessingSlotId)
                g_ActiveProcessingSlotId = -1;
            SetSpatialQueryMutexLockZero();
        }
    }
    if (canExit
        && (!g_PedEntityPool[driver].activeState || g_PedEntityPool[driver].attachmentType)
        && g_PedEntityPool[driver].healthPercent > 0
        && (!g_PedEntityPool[driver].activeState || g_PedEntityPool[driver].attachmentType)
        && driver >= 0)
    {
        pVehicle->current_applied_force = 0;
        pVehicle->field53_0xb7 = 0;
        pVehicle->accelAccumulator = 0;
        pVehicle->steering_correction_rate = 0;
        pVehicle->currentDriverEntityHandle = -1;
        if (pVehicle->road_segment_id > -1 && pVehicle->road_segment_id == g_ActiveProcessingSlotId)
            g_ActiveProcessingSlotId = -1;
        if (!pVehicle->currentVelocitySigned)
            pVehicle->scriptSpawned = 0;

        doorX = pVehicle->door_rpx;
        seatX = pVehicle->physics_state.worldX;
        seatY = pVehicle->physics_state.worldY;
        angle = pVehicle->physics_state.angle;
        posZ = pVehicle->physics_state.worldZ;
        doorY = pVehicle->door_rpy;
        g_PedEntityPool[driver].activeState = PED_STATE_EXITING_VEHICLE;
        g_PedEntityPool[driver].targetVehicleHandle = pVehicle->vehicle_id;
        if (pVehicle->car_vtype == V_MOTORCYCLE)
        {
            g_PedEntityPool[driver].activeState = PED_STATE_BIKE_DISMOUNT_1;
            pVehicle->status = VEHICLE_STATUS_BIKE_RIDER_TRANSITION;
            if (speed > 6)
                speed >>= 1;
        }
        else
        {
            Vehicle_UpdateAIStateHandshake(pVehicle);
            Vehicle_StepOpenDoor(pVehicle->vehicle_id);
        }
        seatX += doorX * g_SineTable[angle & 0x3FF];
        seatY += doorX * g_SineTable[(angle & 0x3FF) + 256];
        if (Vehicle_GetIsConvertible(g_PedEntityPool[driver].targetVehicleHandle) == 1
            || g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1)
        {
            Collision_UnregisterObjectFromGrid(&g_PedEntityPool[driver], &g_PedEntityPool[driver].physics);
        }
        if (g_PedEntityPool[driver].activeState != PED_STATE_TRAIN_EXIT_1)
        {
            if (g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1)
            {
                g_PedEntityPool[driver].physics.worldX = seatX + (doorY + 2) * g_SineTable[(angle + 256) & 0x3FF];
                g_PedEntityPool[driver].physics.worldY = seatY + (doorY + 2) * g_SineTable[((angle + 256) & 0x3FF) + 256];
                angle = (angle + 256) & 0x3FF;
            }
            else
            {
                g_PedEntityPool[driver].physics.worldX = seatX + (doorY - 8) * g_SineTable[(angle + 256) & 0x3FF];
                g_PedEntityPool[driver].physics.worldY = seatY + (doorY - 8) * g_SineTable[((angle + 256) & 0x3FF) + 256];
            }
            g_PedEntityPool[driver].physics.worldZ = posZ;
        }
        g_PedEntityPool[driver].entity_id = driver;
        if (g_PedEntityPool[driver].persistenceTier == -1)
            g_PedEntityPool[driver].persistenceTier = 0;
        g_PedEntityPool[driver].isActivelyFiring = 0;
        pVehicle->is_law_enforcement_lockable = 1;
        g_PedEntityPool[driver].combatState = PED_BEHAVIOR_VEHICLE_TRANSITION_13;
        g_PedEntityPool[driver].isPlayerControlled = 0;
        RenderState_Initialize(&g_PedEntityPool[driver].physics,
            g_PedEntityPool[driver].physics.worldX,
            g_PedEntityPool[driver].physics.worldY,
            g_PedEntityPool[driver].physics.worldZ,
            angle,
            g_SpriteBaseIndex_Objects);
        PhysicsState_SetSpriteVramClut(&g_PedEntityPool[driver].physics, g_VramHardwareMemoryOffset);
        PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
        PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
        if (g_PedEntityPool[driver].activeState != PED_STATE_BIKE_DISMOUNT_1 && !Vehicle_GetIsConvertible(vehicleHandle))
        {
            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
        }
        else
        {
            SpatialGrid_RegisterObject(SPATIAL_TYPE_PED, driver, &g_PedEntityPool[driver], &g_PedEntityPool[driver].physics,
                g_PedEntityPool[driver].physics.worldX, g_PedEntityPool[driver].physics.worldY);
            g_PedEntityPool[driver].attachmentType = 0;
            g_PedEntityPool[driver].parentVehicleId = 0;
        }
        Driver_UpdateSpriteAnimation(&g_PedEntityPool[driver]);
        g_PedEntityPool[driver].movementSpeed = speed;
        if (!speed)
            g_PedEntityPool[driver].movement_input_intent = 0;
        if (g_PedEntityPool[driver].activeState == PED_STATE_TRAIN_EXIT_1
            && g_PedEntityPool[driver].isPlayerControlled == 1)
        {
            g_PedEntityPool[driver].activeState = PED_STATE_WALK_1;
        }
        return 1;
    }
    return 0;
}

//----- (00454300) --------------------------------------------------------
void Pedestrian_SendToVehiclePassengerDoor(PedEntityStruct* pPed, int16_t vehicleId)
{
    VehicleEntityMaster* pVehicle;
    car_info_struct* pInfo;
    int32_t c1, s1, c2, s2;
    int32_t doorX;
    int32_t doorY;

    pVehicle = Vehicle_GetFromId(vehicleId);
    pInfo = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]];
    if (pInfo->doors < 1)
    {
        sys_FatalEngineError(ERR_SEND_PED_TO_CAR_WITHOUT_BACK_DOOR, 254, 0);
        return;
    }

    c1 = g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF];
    s1 = g_SineTable[pVehicle->physics_state.angle & 0x3FF];
    c2 = g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
    s2 = g_SineTable[(pVehicle->physics_state.angle & 0x3FF) + 256];
    doorX = pInfo->door[0].rpy * c1 + pInfo->door[0].rpx * s1 + pVehicle->physics_state.worldX;
    doorY = pInfo->door[0].rpy * c2 + pInfo->door[0].rpx * s2 + pVehicle->physics_state.worldY;
    pPed->physics.angle = Math_Atan2_FixedPoint(pVehicle->physics_state.worldY - pPed->physics.worldY, pVehicle->physics_state.worldX - pPed->physics.worldX);
    pPed->sourceX = doorX;
    pPed->sourceY = doorY;
    pPed->targetTileX = doorX;
    pPed->targetTileY = doorY;
    if (pPed->spriteRemap != 39 && pPed->spriteRemap != 40)
        pPed->spriteRemap = 53;
    pPed->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    pPed->driverActionMode = 14;
    pPed->combatState = COMBAT_STATE_NONE;
    pPed->targetVehicleHandle = vehicleId;
}

//----- (00454440) --------------------------------------------------------
void Pedestrian_HandleInteractiveVehicleCommand(InteractionContext* pInteraction, int16_t occupantPedHandle)
{
    PedEntityStruct* pOccupant = &g_PedEntityPool[occupantPedHandle];

    if (pInteraction->state != VINTERACTION_STATE_ON_FOOT)
    {
        if (pOccupant->healthPercent > 0)
            Vehicle_ExitOrEjectOccupant(pInteraction, occupantPedHandle);
    }
    else
    {
        g_PedEntityPool[pInteraction->poolIdx].driverActionMode = ACTION_MODE_NORMAL;
        g_PedEntityPool[pInteraction->poolIdx].waypointGoalType = GOAL_NONE;
        g_PedEntityPool[pInteraction->poolIdx].targetTileX = 0;
        Pedestrian_ExecuteVehicleOrTrainBoarding(pInteraction);
    }
}

//----- (004544E0) --------------------------------------------------------
void Player_ProcessVehicleContextSwitch(InteractionContext* a1)
{
    if (a1->state != VINTERACTION_STATE_ON_FOOT)
        Pedestrian_ExecuteVehicleOrTrainExit(a1);
    else
        Pedestrian_ExecuteVehicleOrTrainBoarding(a1);
}

//----- (00454500) --------------------------------------------------------
void Pedestrian_ApplySteeringFilter(int16_t* pSteeringTargetForce, int poolId)
{
    AiRole ai_role; // eax
    int16_t activeState; // ax
    int16_t v4; // ax

    if (g_PedEntityPool[poolId].isPlayerControlled == 1)
    {
        ai_role = g_PedEntityPool[poolId].ai_role;
        if (ai_role == (PED_AI_ROLE_DEAD) || !g_PedEntityPool[poolId].healthPercent)
        {
            g_PedEntityPool[poolId].angularSteeringVelocity = 0;
            g_PedEntityPool[poolId].turnAngleDelta = 0;
            *pSteeringTargetForce = 0;
        }
        else
        {
            if (ai_role != PED_AI_ROLE_ARRESTED && g_PedEntityPool[poolId].activeState == PED_STATE_IDLE_STAND_WAIT)
                g_PedEntityPool[poolId].activeState = PED_STATE_WALK_1;
            activeState = g_PedEntityPool[poolId].activeState;
            if (activeState >= PED_STATE_WALK_1 && activeState < PED_STATE_EXITING_VEHICLE
                || g_PedEntityPool[poolId].combatState == PED_BEHAVIOR_VEHICLE_DODGE
                || activeState == PED_STATE_IDLE_COOLDOWN
                || activeState == (PED_STATE_UNKNOWN_63)
                || g_PedEntityPool[poolId].ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
            {
                v4 = *pSteeringTargetForce;
                if (v4 > 0)
                {
                    v4 *= 4;
                    if (v4 > 48)
                        v4 = 48;
                }
                else if (v4 < 0)
                {
                    v4 *= 4;
                    v4 = -v4; /* retail negates twice here (neg ax; neg ax) */
                    v4 = -v4;
                    if (v4 < -48)
                        v4 = -48;
                }
                *pSteeringTargetForce = v4;
                if (g_PedEntityPool[poolId].combatState == PED_BEHAVIOR_VEHICLE_DODGE)
                {
                    g_PedEntityPool[poolId].angularSteeringVelocity = 0;
                    g_PedEntityPool[poolId].turnAngleDelta = v4;
                }
                else
                {
                    g_PedEntityPool[poolId].angularSteeringVelocity = v4;
                }
            }
            else
            {
                g_PedEntityPool[poolId].angularSteeringVelocity = 0;
            }
            g_PedEntityPool[poolId].targetTileX = 0;
        }
    }
}

//----- (00454620) --------------------------------------------------------
void Pedestrian_RequestMovementToWaypoint(
    PedEntityStruct* pPed,
    int32_t targetX,
    int32_t targetY,
    int16_t arrivalAngle,
    int16_t goalBehaviorType)
{
    GlobalObjectEntry* pObject;
    int16_t ownerHandle;
    PedEntityStruct* pOwner;

    pPed->targetTileX = targetX;
    pPed->targetTileY = targetY;
    pPed->hasArrivedAtWaypoint = 0;
    pPed->targetFacingAngleAtRest = arrivalAngle;
    pPed->waypointGoalType = goalBehaviorType;
    pPed->physics.angle = arrivalAngle;
    if (pPed->movementSpeed == 0 && pPed->activeState < PED_STATE_EXITING_VEHICLE)
        pPed->movementSpeed = 1;
    pPed->movementSpeed = 4;
    pPed->turnAngleDelta = 0;
    if (pPed->persistenceTier == 2 && pPed->attachmentType == 2)
    {
        pObject = Game_GetGlobalObjectById(pPed->parentVehicleId);
        if (pObject)
        {
            if (pObject->ownerType == 4)
            {
                ownerHandle = pObject->ownerHandle;
                pOwner = &g_PedEntityPool[ownerHandle];
                if (pOwner)
                    Entity_UpdateAttachedSubpart(pOwner);
            }
        }
    }
}

//----- (004546C0) --------------------------------------------------------
void Ped_SetNewTargetTile(PedEntityStruct* a1, int32_t worldX, int32_t worldY, int16_t angle)
{
    a1->targetTileX = worldX;
    a1->targetTileY = worldY;
    a1->sourceX = worldX;
    a1->physics.angle = angle;
    a1->sourceY = worldY;
    a1->spriteRemap = 54;
    a1->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
}

//----- (00454700) --------------------------------------------------------
void Pedestrian_AssignPassengerBoarding(PedEntityStruct* pPed, int16_t vehicleId)
{
    VehicleEntityMaster* pVehicle;
    car_info_struct* pInfo;
    int16_t angle;
    int32_t c1, s1, c2, s2;
    int32_t doorX;
    int32_t doorY;

    pVehicle = Vehicle_GetFromId(vehicleId);
    pInfo = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]];
    if (pInfo->doors < 2)
    {
        sys_FatalEngineError(ERR_SEND_PED_TO_CAR_WITHOUT_BACK_DOOR, 254, 0);
        return;
    }
    angle = pVehicle->physics_state.angle;
    c1 = g_SineTable[(angle + 256) & 0x3FF];
    s1 = g_SineTable[angle & 0x3FF];
    c2 = g_SineTable[((angle + 256) & 0x3FF) + 256];
    s2 = g_SineTable[(angle & 0x3FF) + 256];
    doorX = pInfo->door[1].rpy * c1 + pInfo->door[1].rpx * s1 + pVehicle->physics_state.worldX;
    doorY = pInfo->door[1].rpy * c2 + pInfo->door[1].rpx * s2 + pVehicle->physics_state.worldY;
    pPed->physics.angle = Math_Atan2_FixedPoint(pVehicle->physics_state.worldY - pPed->physics.worldY, pVehicle->physics_state.worldX - pPed->physics.worldX);
    pPed->sourceX = doorX;
    pPed->sourceY = doorY;
    pPed->targetTileX = doorX;
    pPed->targetTileY = doorY;
    pPed->spriteRemap = 52;
    pPed->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    pPed->driverActionMode = PED_ACTION_0F;
    pPed->combatState = COMBAT_STATE_NONE;
    pPed->targetVehicleHandle = vehicleId;
}

//----- (00454830) --------------------------------------------------------
void Vehicle_InitiateExitSequence(uint32_t exitType, int32_t entityId)
{
    int16_t activeState; // ax
    AiRole ai_role; // eax
    VehicleEntityMaster* v4; // eax
    int16_t* p_vehicle_id; // ebx

    if (g_PedEntityPool[entityId].isPlayerControlled == 1)
    {
        activeState = g_PedEntityPool[entityId].activeState;
        if (activeState == (PED_STATE_UNKNOWN_63) || activeState == PED_STATE_IDLE_STAND_WAIT)
            g_PedEntityPool[entityId].activeState = PED_STATE_WALK_1;
        if (g_PedEntityPool[entityId].activeState == PED_STATE_INACTIVE
            && g_PedEntityPool[entityId].dwell_frame_timer > 100)
        {
            ai_role = g_PedEntityPool[entityId].ai_role;
            if (ai_role != (PED_AI_ROLE_DEAD) && ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
            {
                v4 = Vehicle_GetFromId(g_PedEntityPool[entityId].drivingVehicleId);
                p_vehicle_id = &v4->vehicle_id;
                if (!v4->currentVelocitySigned)
                {
                    Pedestrian_SpawnWorldInstance(
                        v4->rear_axle_pos_x,
                        v4->rear_axle_pos_y,
                        v4->physics_state.worldZ,
                        (v4->physics_state.angle + 256) & 0x3FF,
                        entityId);
                    Player_UpdateInteractionState(VINTERACTION_STATE_DRIVING, *p_vehicle_id, VINTERACTION_STATE_ON_FOOT, entityId);
                    g_PedEntityPool[entityId].killerPedHandle = -1;
                    g_PedEntityPool[entityId].healthPercent = 100;
                }
            }
        }
    }
}

//----- (00454910) --------------------------------------------------------
void Ped_ConfigureAsPlayer(int pedId)
{
    int v1; // eax

    v1 = pedId;
    g_PedEntityPool[v1].isPlayerControlled = 1;
    g_PedEntityPool[v1].persistenceTier = 8;
}

//----- (00454940) --------------------------------------------------------
void Pedestrian_ConvertPlayerToCivilianAI(int pedPoolIndex)
{
    int v1; // eax

    g_PedEntityPool[pedPoolIndex].isPlayerControlled = 0;
    v1 = pedPoolIndex;
    g_PedEntityPool[v1].persistenceTier = 0;
    g_PedEntityPool[v1].spriteRemap = 25;
}

//----- (00454970) --------------------------------------------------------
void Ped_DeactivatePoolEntry(int16_t entityId)
{
    int16_t v1; // edi

    v1 = entityId;
    if (g_PedEntityPool[v1].globalObjectsPoolIndex == -1)
    {
        g_PedEntityPool[entityId].activeState = PED_STATE_INACTIVE;
        g_PedEntityPool[entityId].targetVehicleHandle = -1;
        g_PedEntityPool[entityId].healthPercent = 0;
        Driver_UpdateSpriteAnimation(&g_PedEntityPool[v1]);
        --g_ActivePedestrianCount;
        Collision_UnregisterObjectFromGrid(&g_PedEntityPool[v1], &g_PedEntityPool[v1].physics);
    }
}

//----- (004549E0) --------------------------------------------------------
TrackingTargetContext* Ped_GetTrackingFromPed(int32_t masterEntityId)
{
    int16_t movementSpeed; // cx

    g_PlayerInsideVehicleContextProxy.world_pos_x = g_PedEntityPool[masterEntityId].physics.worldX;
    g_PlayerInsideVehicleContextProxy.world_pos_y = g_PedEntityPool[masterEntityId].physics.worldY;
    g_PlayerInsideVehicleContextProxy.world_pos_z_delta = g_PedEntityPool[masterEntityId].physics.worldZ;
    movementSpeed = g_PedEntityPool[masterEntityId].movementSpeed;
    g_PlayerInsideVehicleContextProxy.rotation_heading = g_PedEntityPool[masterEntityId].physics.angle;
    g_PlayerInsideVehicleContextProxy.current_speed = movementSpeed;
    g_PlayerInsideVehicleContextProxy.turn_radius_limiter = 8;
    g_PlayerInsideVehicleContextProxy.skid_threshold = 8;
    return &g_PlayerInsideVehicleContextProxy;
}

//----- (00454A50) --------------------------------------------------------
TrackingTargetContext* Train_Vehicle_GetTrackingFromTrain(int targetTrainId)
{
    Train_DispatchEntityMessage(7u, targetTrainId);
    g_PlayerInsideVehicleContextProxy.world_pos_x = g_ActiveTrainPlayerContext.telemetry_world_x;
    g_PlayerInsideVehicleContextProxy.world_pos_y = g_ActiveTrainPlayerContext.telemetry_world_y;
    g_PlayerInsideVehicleContextProxy.world_pos_z_delta = g_ActiveTrainPlayerContext.telemetry_world_z;
    g_PlayerInsideVehicleContextProxy.rotation_heading = g_ActiveTrainPlayerContext.telemetry_heading;
    g_PlayerInsideVehicleContextProxy.current_speed = g_ActiveTrainPlayerContext.telemetry_throttle / 10;
    g_PlayerInsideVehicleContextProxy.turn_radius_limiter = g_ActiveTrainPlayerContext.turn_radius_limiter;
    g_PlayerInsideVehicleContextProxy.skid_threshold = g_ActiveTrainPlayerContext.skid_threshold;
    return &g_PlayerInsideVehicleContextProxy;
}

//----- (00454AD0) --------------------------------------------------------
int16_t Train_GetBoardingPassengerId()
{
    return g_CurrentBoardingPassengerPedId;
}

//----- (00454AE0) --------------------------------------------------------
void Pedestrian_SetHealthPercentage(int16_t entityId, char healthPercent)
{
    g_PedEntityPool[entityId].healthPercent = healthPercent;
}

//----- (00454B00) --------------------------------------------------------
void Ped_SetRemapAndPaletteWithFaction(int16_t pedId, int16_t factionId, uint8_t palette)
{
    int16_t v3; // esi

    v3 = pedId;
    g_PedEntityPool[v3].likelyFactionId = factionId;
    g_PedEntityPool[v3].paletteId = g_PedMasterPalettePool[palette];
    Driver_UpdateSpriteAnimation(&g_PedEntityPool[v3]);
    PhysicsState_SetPaletteId(&g_PedEntityPool[v3].physics, g_PedEntityPool[v3].paletteId);
}

//----- (00454B60) --------------------------------------------------------
void Pedestrian_ExecuteVehicleOrTrainExit(InteractionContext* a1)
{
    int16_t driver;
    int16_t trainPed;
    VehicleEntityMaster* pVehicle;
    int8_t exitSpeed;
    int16_t canExit;
    int16_t angle;
    int32_t outTileX;
    int32_t outTileY;
    int8_t trainIdx;
    int16_t vehicleId;
    PedEntityStruct* pTrainPed;

    exitSpeed = 0;
    pVehicle = 0;
    angle = 0;
    driver = 0;
    if (a1->state == VINTERACTION_STATE_DRIVING)
    {
        vehicleId = a1->poolIdx;
        pVehicle = Vehicle_GetFromId(vehicleId);
        if (pVehicle->model_id == 47 || pVehicle->damagePercent >= 100)
        {
            canExit = 0;
        }
        else
        {
            driver = pVehicle->currentDriverEntityHandle;
            exitSpeed = pVehicle->currentVelocitySigned;
            Radio_UpdateIncidentVoiceLinkState(0, pVehicle->vehicle_id, 1, driver);
            canExit = 1;
        }
    }
    else
    {
        trainPed = a1->poolIdx;
        pTrainPed = &g_PedEntityPool[trainPed];
        canExit = g_PedEntityPool[trainPed].ai_role == PED_AI_ROLE_TRAIN;
        trainIdx = pTrainPed->trainIdx;
        exitSpeed = Train_DispatchEntityMessage(5, trainIdx);
        driver = Train_DispatchEntityMessage(8, trainIdx);
        Radio_UpdateIncidentVoiceLinkState(2, a1->poolIdx, 1, driver);
    }
    if (!canExit)
        return;
    if ((g_PedEntityPool[driver].activeState == PED_STATE_INACTIVE || g_PedEntityPool[driver].attachmentType)
        && g_PedEntityPool[driver].healthPercent > 0
        && (g_PedEntityPool[driver].activeState == PED_STATE_INACTIVE || g_PedEntityPool[driver].attachmentType)
        && driver >= 0)
    {
        if (a1->state == VINTERACTION_STATE_DRIVING)
        {
            if (!exitSpeed)
                Vehicle_SetAIState(pVehicle->vehicle_id, 0);
            Vehicle_ResetAttachedObjects(pVehicle);
            pVehicle->current_applied_force = 0;
            pVehicle->field53_0xb7 = 0;
            pVehicle->accelAccumulator = 0;
            pVehicle->steering_correction_rate = 0;
            pVehicle->currentDriverEntityHandle = -1;
            Vehicle_SetIsSleepingZero(pVehicle->vehicle_id);
            if (!pVehicle->currentVelocitySigned)
                pVehicle->scriptSpawned = 0;
            pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
            g_PedEntityPool[driver].activeState = PED_STATE_IDLE_STAND_WAIT;
            angle = pVehicle->physics_state.angle;
            g_PedEntityPool[driver].targetVehicleHandle = pVehicle->vehicle_id;
            if (pVehicle->car_vtype == V_MOTORCYCLE)
            {
                g_PedEntityPool[driver].activeState = PED_STATE_BIKE_DISMOUNT_1;
                pVehicle->status = VEHICLE_STATUS_BIKE_RIDER_TRANSITION;
                if (exitSpeed > 6)
                    exitSpeed >>= 1;
            }
            else
            {
                Vehicle_UpdateAIStateHandshake(pVehicle);
                Vehicle_StepOpenDoor(pVehicle->vehicle_id);
            }
        }
        if (Vehicle_GetIsConvertible(g_PedEntityPool[driver].targetVehicleHandle) == 1
            || g_PedEntityPool[driver].activeState == PED_STATE_BIKE_DISMOUNT_1)
        {
            Collision_UnregisterObjectFromGrid(&g_PedEntityPool[driver], &g_PedEntityPool[driver].physics);
        }
        Script_GetCommandTargetTransform(&outTileX, &outTileY, &angle);
        g_PedEntityPool[driver].physics.worldX = outTileX << 16;
        g_PedEntityPool[driver].physics.worldY = outTileY << 16;
        g_PedEntityPool[driver].physics.worldZ = pVehicle->physics_state.worldZ;
        g_PedEntityPool[driver].activeState = PED_STATE_IDLE_STAND_WAIT;
        Player_FinalizeVehicleExitHandshake(g_PedEntityPool[driver].entity_id, g_PedEntityPool[driver].targetVehicleHandle);
        pVehicle->is_law_enforcement_lockable = 0;
        pVehicle->hasCollision = 0;
        g_PedEntityPool[driver].physics.angle = angle;
        g_PedEntityPool[driver].entity_id = driver;
        g_PedEntityPool[driver].isPlayerControlled = 1;
        g_PedEntityPool[driver].isActivelyFiring = 0;
        RenderState_Initialize(
            &g_PedEntityPool[driver].physics,
            g_PedEntityPool[driver].physics.worldX,
            g_PedEntityPool[driver].physics.worldY,
            g_PedEntityPool[driver].physics.worldZ,
            angle,
            g_SpriteBaseIndex_Objects);
        PhysicsState_SetSpriteVramClut(&g_PedEntityPool[driver].physics, g_VramHardwareMemoryOffset);
        PhysicsState_SetPaletteId(&g_PedEntityPool[driver].physics, g_PedEntityPool[driver].paletteId);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            driver,
            &g_PedEntityPool[driver],
            &g_PedEntityPool[driver].physics,
            g_PedEntityPool[driver].physics.worldX,
            g_PedEntityPool[driver].physics.worldY);
        g_PedEntityPool[driver].attachmentType = 0;
        g_PedEntityPool[driver].parentVehicleId = 0;
        Driver_UpdateSpriteAnimation(&g_PedEntityPool[driver]);
        g_PedEntityPool[driver].movementSpeed = exitSpeed;
        if (!exitSpeed)
            g_PedEntityPool[driver].movement_input_intent = 0;
        a1->state = VINTERACTION_STATE_ON_FOOT;
        a1->poolIdx = driver;
        g_PedEntityPool[driver].ai_role = PED_AI_ROLE_WANDERER;
        g_PedEntityPool[driver].combatState = COMBAT_STATE_NONE;
        g_PedEntityPool[driver].driverActionMode = ACTION_MODE_NORMAL;
        g_PedEntityPool[driver].waypointGoalType = GOAL_NONE;
    }
}

//----- (00454F40) --------------------------------------------------------
bool Traffic_ValidateSpawnTrajectory(
    int32_t* pTileX,
    int32_t* pTileY,
    int32_t* pTileZ,
    int16_t* outSpawnAngle,
    int32_t clearanceRange)
{
    int32_t steps;
    int32_t found;
    SpatialGridLinkNode* node;
    int32_t stepX;
    int32_t stepY;
    int32_t direction;

    stepX = 0;
    stepY = 0;
    direction = g_WorldGridTileMapArray[*pTileZ - 1][*pTileY][*pTileX] & 0x0F;
    switch (direction)
    {
    case 1:
        stepX = 0;
        stepY = -1;
        *outSpawnAngle = 512;
        break;
    case 2:
        stepX = 0;
        stepY = 1;
        *outSpawnAngle = 0;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        *outSpawnAngle = 768;
        break;
    case 8:
        stepX = 1;
        stepY = 0;
        *outSpawnAngle = 256;
        break;
    default:
        sys_FatalEngineError(ERR_NO_DIRECTION_ARROW_ABOVE_HOSPITAL, 193, direction);
        break;
    }
    found = 0;
    *pTileX += stepX;
    *pTileY += stepY;
    SpatialGrid_PurgeLinearCorridor(*pTileX, *pTileY, *pTileZ, -1, clearanceRange, stepX, stepY);
    for (steps = 0; steps < 15; steps++)
    {
        if (*pTileX < 0 || *pTileX > 255 || *pTileY < 0 || *pTileY > 255)
        {
            found = 0;
            break;
        }
        if ((g_WorldGridTileMapArray[*pTileZ][*pTileY][*pTileX] & 0x70) == 0x30)
        {
            SetSpatialQueryMutexLockZero();
            node = SpatialGrid_Query3x3Neighborhood(*pTileX << 22, *pTileY << 22, -1);
            found = 1;
            for (; node; node = node->pNextNode)
            {
                if (node->pEntityStruct.pVehicle->physics_state.worldX >> 22 == *pTileX && node->pEntityStruct.pVehicle->physics_state.worldY >> 22 == *pTileY)
                    found = 0;
            }
            SetSpatialQueryMutexLockZero();
        }
        if (found == 1)
            break;
        *pTileX += stepX;
        *pTileY += stepY;
    }
    return found != 0;
}

//----- (00455140) --------------------------------------------------------
void Player_ResolveSpawnLocation(PedEntityStruct* pPed, int32_t spawnPoolSel)
{
    int16_t i;
    int16_t j;
    int16_t n;
    int16_t k;
    int16_t swap;
    int16_t found;
    uint8_t tileX;
    uint8_t tileY;
    int32_t dx;
    int32_t dy;
    int32_t sortLimit;
    bool sorted;
    struct TileCoord3D* pSpawn;
    struct TileCoord3D* pCandidate;
    VehicleEntityMaster* pVehicle;
    int16_t outSpawnAngle;
    int16_t activeNodeCount;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    int16_t sortedSpawnIdx[6];
    int16_t spawnDistance[6];

    worldX = 0;
    worldY = 0;
    worldZ = 0;
    outSpawnAngle = 0;
    for (i = 0; i < 6; i++)
    {
        spawnDistance[i] = -1;
        sortedSpawnIdx[i] = -1;
    }
    tileX = pPed->physics.worldX >> 22;
    tileY = pPed->physics.worldY >> 22;
    switch (spawnPoolSel)
    {
    case 1:
        pSpawn = g_GameSpawnPointTable->hospital;
        break;
    case 2:
        pSpawn = g_GameSpawnPointTable->police_station;
        break;
    default:
        pSpawn = g_GameSpawnPointTable->police_station;
        break;
    }
    for (activeNodeCount = 0; activeNodeCount < g_ActiveHospitalCount; activeNodeCount++)
    {
        dy = abs(tileY - pSpawn->y);
        dx = abs(tileX - pSpawn->x);
        spawnDistance[activeNodeCount] = (dy > dx) ? dy : dx;
        sortedSpawnIdx[activeNodeCount] = activeNodeCount;
        pSpawn++;
    }
    sortLimit = activeNodeCount - 1;
    do
    {
        sorted = 1;
        for (j = 0; j < sortLimit; j++)
        {
            swap = sortedSpawnIdx[j];
            if (spawnDistance[sortedSpawnIdx[j + 1]] < spawnDistance[swap])
            {
                sorted = 0;
                sortedSpawnIdx[j] = sortedSpawnIdx[j + 1];
                sortedSpawnIdx[j + 1] = swap;
            }
        }
    } while (!sorted);
    k = 1;
    found = 0;
    while (k < activeNodeCount && !found)
    {
        switch (spawnPoolSel)
        {
        case 1:
            pCandidate = g_GameSpawnPointTable->hospital;
            break;
        case 2:
            pCandidate = g_GameSpawnPointTable->police_station;
            break;
        default:
            pCandidate = g_GameSpawnPointTable->police_station;
            break;
        }
        for (n = 0; n < sortedSpawnIdx[k]; n++)
            pCandidate++;
        pPed->spawn_cache_x = pCandidate->x;
        pPed->spawn_cache_y = pCandidate->y;
        pPed->spawn_cache_z = pCandidate->z;
        worldX = pPed->spawn_cache_x;
        worldY = pPed->spawn_cache_y;
        worldZ = pPed->spawn_cache_z;
        found = Traffic_ValidateSpawnTrajectory(&worldX, &worldY, &worldZ, &outSpawnAngle, 15);
        if (found == 1)
            break;
        k++;
    }
    if (found == 1)
    {
        pPed->spawn_cache_x = (worldX << 22) + 0x200000;
        pPed->spawn_cache_y = (worldY << 22) + 0x200000;
        pPed->spawn_cache_z = (worldZ << 22) + 0x3F0000;
        if (pPed->activeState != PED_STATE_INACTIVE && pPed->ai_role != PED_AI_ROLE_TERRAIN_HAZARD_18)
            Collision_UnregisterObjectFromGrid(pPed, &pPed->physics);
        pPed->physics.worldX = pPed->spawn_cache_x;
        pPed->physics.worldY = pPed->spawn_cache_y;
        pPed->physics.angle = outSpawnAngle;
        pPed->physics.worldZ = (pPed->spawn_cache_z & 0xFFC00000) + 0x3F0000;
        pPed->attachmentType = 0;
        pPed->physics.groundZ = pPed->physics.worldZ;
        pPed->parentVehicleId = 0;
        pPed->movementSpeed = 0;
        pPed->targetTileX = 0;
        pPed->angularSteeringVelocity = 0;
        pPed->isActivelyFiring = 0;
        pPed->isPlayerControlled = 1;
        pPed->hasArrivedAtWaypoint = 1;
        pPed->activeState = PED_STATE_WALK_3;
        pPed->movement_input_intent = 0;
        pPed->tickCounter = 0;
        pPed->dwell_frame_timer = 0;
        if (pPed->globalObjectsPoolIndex >= 0)
            GlobalObj_DestroyInstance(pPed->globalObjectsPoolIndex);
        if (pPed->targetVehicleHandle != -1)
        {
            pVehicle = Vehicle_GetFromId(pPed->targetVehicleHandle);
            pVehicle->is_law_enforcement_lockable = 0;
            pVehicle->doors_locked = 0;
            if (pPed->entity_id == pVehicle->currentDriverEntityHandle)
                pVehicle->currentDriverEntityHandle = -1;
        }
        pPed->hasArrivedAtWaypoint = 0;
        pPed->driverActionMode = ACTION_MODE_NORMAL;
        pPed->combatState = COMBAT_STATE_NONE;
        pPed->ai_role = PED_AI_ROLE_WANDERER;
        pPed->spriteRemap = 37;
        pPed->targetVehicleHandle = -1;
        pPed->waypointGoalType = GOAL_WALK_TO_POINT;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            pPed->entity_id,
            pPed,
            &pPed->physics,
            pPed->physics.worldX,
            pPed->physics.worldY);
    }
    else
    {
        sys_FatalEngineError(ERR_NO_AVAILABLE_HOSPITAL_RELEASE_LOCATION, 219, found);
    }
}

//----- (004554B0) --------------------------------------------------------
void Player_ResolveMultiplayerSpawnLocation(PedEntityStruct* pObject)
{
    int16_t attempt;
    struct TileCoord3D* pSpawn;
    int32_t hospitalIndex;
    int32_t nodeIndex;
    int16_t k;
    int16_t spawnFound;
    int16_t playerIndex;
    VehicleEntityMaster* pVehicle;
    int16_t outSpawnAngle;
    int32_t pTileZ;
    int32_t pTileY;
    int32_t pTileX;
    int32_t x;
    int32_t y;
    int32_t z;

    pSpawn = 0;
    outSpawnAngle = 0;
    hospitalIndex = -1;
    x = 0;
    y = 0;
    z = 0;
    pTileX = 0;
    pTileY = 0;
    pTileZ = 0;
    do
    {
        if (g_ActiveHospitalCount == ++hospitalIndex)
            hospitalIndex = 0;
        for (attempt = 0; attempt < g_ActiveHospitalCount; ++attempt)
        {
            nodeIndex = Spawn_SelectBestNode(pObject, hospitalIndex);
            k = 0;
            for (pSpawn = g_GameSpawnPointTable->hospital; k < nodeIndex; ++pSpawn)
                ++k;
            pTileX = pSpawn->x;
            pTileY = pSpawn->y;
            pTileZ = pSpawn->z;
            Traffic_ValidateSpawnTrajectory(&pTileX, &pTileY, &pTileZ, &outSpawnAngle, 15);
            if (SpatialGrid_BroadcastAlertArea(pTileX << 6, pTileY << 6, pTileZ << 6, 3, -1, 0))
                break;
        }
        pObject->spawn_cache_x = pSpawn->x;
        pObject->spawn_cache_y = pSpawn->y;
        pObject->spawn_cache_z = pSpawn->z;
        x = pSpawn->x;
        y = pSpawn->y;
        z = pSpawn->z;
        spawnFound = Traffic_ValidateSpawnTrajectory(&x, &y, &z, &outSpawnAngle, 15);
        if (spawnFound == 1)
        {
            playerIndex = Player_FindWithPedHandle(pObject->entity_id);
            pObject->spawn_cache_x = ((playerIndex + 4 * x) << 20) + 0x80000;
            pObject->spawn_cache_y = (y << 22) + 0x200000;
            pObject->spawn_cache_z = (z << 22) + 0x3F0000;
            Collision_UnregisterObjectFromGrid(pObject, &pObject->physics);
            pObject->physics.worldX = pObject->spawn_cache_x;
            pObject->physics.worldY = pObject->spawn_cache_y;
            pObject->physics.worldZ = pObject->spawn_cache_z;
            pObject->physics.angle = outSpawnAngle;
            pObject->physics.groundZ = pObject->spawn_cache_z;
            pObject->targetTileX = 0;
            pObject->isPlayerControlled = 1;
            pObject->attachmentType = 0;
            pObject->parentVehicleId = 0;
            pObject->activeState = PED_STATE_WALK_3;
            pObject->movementSpeed = 0;
            pObject->angularSteeringVelocity = 0;
            pObject->movement_input_intent = 0;
            pObject->tickCounter = 0;
            pObject->dwell_frame_timer = 0;
            pObject->hasArrivedAtWaypoint = 1;
            if (pObject->targetVehicleHandle != -1)
            {
                pVehicle = Vehicle_GetFromId(pObject->targetVehicleHandle);
                pVehicle->is_law_enforcement_lockable = 0;
                pVehicle->doors_locked = 0;
                if (pObject->entity_id == pVehicle->currentDriverEntityHandle)
                    pVehicle->currentDriverEntityHandle = -1;
            }
            pObject->hasArrivedAtWaypoint = 0;
            pObject->combatState = COMBAT_STATE_NONE;
            pObject->driverActionMode = ACTION_MODE_NORMAL;
            pObject->ai_role = PED_AI_ROLE_WANDERER;
            pObject->spriteRemap = 37;
            pObject->targetVehicleHandle = -1;
            pObject->waypointGoalType = GOAL_WALK_TO_POINT;
            pObject->killerPedHandle = -1;
            Player_ClearControlLockByPedHandle(pObject->entity_id);
            SpatialGrid_RegisterObject(
                SPATIAL_TYPE_PED,
                pObject->entity_id,
                pObject,
                &pObject->physics,
                pObject->physics.worldX,
                pObject->physics.worldY);
        }
    } while (!spawnFound);
}

//----- (00455760) --------------------------------------------------------
bool Ped_GetIsAiRole9Arrested(int16_t pedHandle)
{
    return g_PedEntityPool[pedHandle].ai_role == PED_AI_ROLE_ARRESTED;
}

//----- (00455790) --------------------------------------------------------
bool Ped_GetIsAiRole10Drowning(int16_t pedHandle)
{
    return g_PedEntityPool[pedHandle].ai_role == PED_AI_ROLE_VERTICAL_GAP_0A;
}
