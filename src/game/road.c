#include "road.h"
#include "system.h"
#include "traffic.h"
#include "ped.h"
#include "crime.h"
#include "triggers.h"
#include "pathing.h"
#include "radio.h"
#include "map.h"
#include "tileattr.h"
#include "gmath.h"
#include "asmutil.h"
#include "graphics.h"
#include "sound.h"
#include "player.h"
#include "prop.h"
#include "junction.h"
#include <stdlib.h>
#include <string.h>
#include "language.h"
#include "hud.h"

/* Defined in traffic.c. */
extern int g_GamePoliceRouteCounts;
extern int g_GameSpecialRouteCounts;

TileCoord3D g_RouteVertexPool[300];
RoadblockRouteEntry g_RoadblockRouteTable[51];
/* TU-state: defined next to its table; this definition order matches retail scheduling in Route_ParseData */
RoadblockRouteEntry* g_pRoadblockTableTrack;

int16_t g_DeferredBarrierDeletionPool[112];

int16_t g_LevelRoadblocksEnabled;

int g_SpecialRouteCount;
/* TU-state: defined here (not after g_TotalRoadblockVertices) so Route_ParseData loads g_SpecialRouteCount first, as retail */
int g_PoliceRouteCount;
location_data_struct* g_pLocationData;
int g_TotalSpecialRoutes;
int g_TotalRoadblockVertices;
TileCoord3D* g_pVertexPoolTrack;

char s_LanguageKey_Crimes[] = "crimes"; // idb
char aCrimeban[] = "crimeBAN"; // idb
char aCrimemur[] = "crimeMUR"; // idb
char aCrimesho[] = "crimeSHO"; // idb
char aCrimecar[] = "crimeCAR"; // idb
char aCrimehij[] = "crimeHIJ"; // idb
char aCrimehar[] = "crimeHAR"; // idb
char aCrimerta[] = "crimeRTA"; // idb
char aCrimegta[] = "crimeGTA"; // idb

//----- (0043CF10) --------------------------------------------------------
void Roadblock_TickDeferredDeletionQueue()
{
    int16_t i; // si
    int16_t* v1; // ebx
    GlobalObjectEntry* GlobalObjectById; // eax
    int16_t* p_entityId; // ebp
    int16_t v4; // dx
    int16_t v5; // si
    int16_t v6; // ax
    int v7; // ecx

    for (i = 0; i < g_QueuedBarrierCount; ++i)
    {
        v1 = &g_DeferredBarrierDeletionPool[i];
        if (*v1 != -1)
        {
            GlobalObjectById = Game_GetGlobalObjectById(*v1);
            p_entityId = &GlobalObjectById->entityId;
            if (!GlobalObjectById->currentSpeed && !GlobalObject_IsStrictlyOnScreen(GlobalObjectById))
            {
                Projectile_DestroyEntity(*p_entityId);
                *v1 = -1;
            }
        }
    }
    v4 = 0;
    v5 = 0;
    if (g_QueuedBarrierCount)
    {
        do
        {
            v6 = g_DeferredBarrierDeletionPool[v5];
            if (v6 != -1)
            {
                v7 = v4++;
                g_DeferredBarrierDeletionPool[v7] = v6;
            }
            ++v5;
        } while (g_QueuedBarrierCount != v5);
    }
    g_QueuedBarrierCount = v4;
}

//----- (0043CFC0) --------------------------------------------------------
void HUD_CompileAndDisplayLocalPlayerRapSheet()
{
    int16_t CrimeCount; // si
    char* LanguageTextString; // eax
    int16_t v2; // si
    char* v3; // eax
    int16_t v4; // si
    char* v5; // eax
    int16_t v6; // si
    char* v7; // eax
    int16_t v8; // si
    char* v9; // eax
    int16_t v10; // si
    char* v11; // eax
    int16_t v12; // si
    char* v13; // eax
    int16_t v14; // si
    char* v15; // eax

    strcpy(g_szStringScratchpad, GetLanguageTextString(s_LanguageKey_Crimes));
    CrimeCount = Player_GetCrimeCount(0, 2);
    if (CrimeCount)
    {
        LanguageTextString = GetLanguageTextString(aCrimerta);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, CrimeCount, LanguageTextString);
    }
    v2 = Player_GetCrimeCount(0, 3);
    if (v2)
    {
        v3 = GetLanguageTextString(aCrimehar);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v2, v3);
    }
    v4 = Player_GetCrimeCount(0, 4);
    if (v4)
    {
        v5 = GetLanguageTextString(aCrimehij);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v4, v5);
    }
    v6 = Player_GetCrimeCount(0, 5);
    if (v6)
    {
        v7 = GetLanguageTextString(aCrimecar);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v6, v7);
    }
    v8 = Player_GetCrimeCount(0, 6);
    if (v8)
    {
        v9 = GetLanguageTextString(aCrimegta);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v8, v9);
    }
    v10 = Player_GetCrimeCount(0, 7);
    if (v10)
    {
        v11 = GetLanguageTextString(aCrimesho);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v10, v11);
    }
    v12 = Player_GetCrimeCount(0, 8);
    if (v12)
    {
        v13 = GetLanguageTextString(aCrimemur);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v12, v13);
    }
    v14 = Player_GetCrimeCount(0, 9);
    if (v14)
    {
        v15 = GetLanguageTextString(aCrimeban);
        sprintf(g_szStringScratchpad, "%s %d %s, ", g_szStringScratchpad, v14, v15);
    }
    g_szStringScratchpad[strlen(g_szStringScratchpad) - 2] = 46;
    HUD_TriggerDispatchNotification(4u, g_szStringScratchpad);
    Player_SetAllCrimeCountersZero(0);
}

//----- (0043D210) --------------------------------------------------------
void Vehicle_ProcessDepotLifecycle(RoadSegment* param_1)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // edi
    int16_t masterEntityId; // ax
    struct VehicleEntityMaster* pVehicle;
    PedEntityStruct* v4; // eax

    param_1->recoveryPhaseIndex = 0;
    pOccupyingVehicle = param_1->pOccupyingVehicle;
    Vehicle_ResetAttachedObjects(pOccupyingVehicle);
    if (pOccupyingVehicle->waterImmersionState == 9)
        pOccupyingVehicle->waterImmersionState = 0;
    if (param_1->isDepotSpawnedVehicle != 1)
    {
        RoadSegment_TeardownAndPurge(param_1);
    }
    else
    {
        masterEntityId = param_1->masterEntityId;
        if (masterEntityId < 0)
        {
            param_1->pOccupyingVehicle->currentDriverEntityHandle = pOccupyingVehicle->vehicle_id + 200;
            Vehicle_ResetAttachedObjects(param_1->pOccupyingVehicle);
            if (pOccupyingVehicle->waterImmersionState == 9)
                pOccupyingVehicle->waterImmersionState = 0;
            param_1->scriptAiMode = AI_MODE_DEPOT_WARP_TRACKING;
            param_1->previousScriptAiMode = AI_MODE_DEPOT_WARP_TRACKING;
            param_1->lookaheadCeiling = 0;
            param_1->pathPhaseIndex = 0;
            param_1->pOccupyingVehicle->is_emergency_braking = 0;
            param_1->pOccupyingVehicle->is_handbrake_active = 0;
            while (!Vehicle_StepCloseDoor(param_1->masterVehicleId))
                ;
            Vehicle_InitializeDepotRoute(param_1);
        }
        else
        {
            v4 = Pedestrian_GetFromId(masterEntityId);
            param_1->scriptAiMode = AI_MODE_REBOARD_REQUEST;
            pOccupyingVehicle->is_law_enforcement_lockable = 0;
            if (!v4->healthPercent)
            {
                v4->healthPercent = 100;
                v4->activeState = PED_STATE_IDLE_STAND_WAIT;
            }
            param_1->previousScriptAiMode = AI_MODE_ABORT_DESPAWN;
        }
    }
}

//----- (0043D300) --------------------------------------------------------
int16_t TrafficTracker_CheckAndCleanDeadSegment(int16_t roadSegmentId)
{
    int16_t result;
    RoadSegment* lookupResult;
    int16_t masterEntityId;
    RoadSegment* segment;
    uint8_t scriptAiMode;
    PedEntityStruct* ped;
    AiRole ai_role;
    uint8_t currentMode;
    int16_t voiceStateId;
    PlayerVoiceAudioState* voiceState;
    int16_t voiceAudioStateId;
    PlayerVoiceAudioState* audioState;

    result = 1;
    lookupResult = Game_GetRoadSegment(roadSegmentId);
    masterEntityId = lookupResult->masterEntityId;
    segment = lookupResult;
    if (masterEntityId == -1)
        goto done;
    scriptAiMode = lookupResult->scriptAiMode;
    if (scriptAiMode == 50)
        goto done;
    if (scriptAiMode == AI_MODE_ABORT_DESPAWN)
        goto done;
    if (segment->previousScriptAiMode == 0xFE)
        goto done;
    ped = Pedestrian_GetFromId(masterEntityId);
    if (ped->healthPercent)
    {
        ai_role = ped->ai_role;
        if (ai_role != PED_AI_ROLE_UNKNOWN_5
            && ai_role != 20
            && ai_role != PED_AI_ROLE_UNKNOWN_15)
        {
            goto done;
        }
    }
    currentMode = segment->scriptAiMode;
    if (currentMode < 0xD5u || currentMode > AI_MODE_FELONY_BUSTED_TRIGGER)
    {
        Pedestrian_GetFromId(segment->masterEntityId);
        voiceAudioStateId = g_PursuitTrackers[segment->associatedPursuitTrackerId].voiceAudioStateId;
        if (voiceAudioStateId >= 0)
        {
            audioState = Radio_GetAudioState(voiceAudioStateId);
            if (!audioState)
                return 0;
            result = 0;
            audioState->isChannelActive = 1;
            TrafficTracker_RemoveRoadSegment(segment);
            segment->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        }
        goto done;
    }
    Pedestrian_GetFromId(segment->masterEntityId);
    voiceStateId = g_PursuitTrackers[segment->associatedPursuitTrackerId].voiceAudioStateId;
    if (voiceStateId < 0)
        goto done;
    voiceState = Radio_GetAudioState(voiceStateId);
    if (!voiceState)
        return 0;
    voiceState->isChannelActive = 1;
    Pedestrian_GetFromId(voiceState->incidentSourceId)->ai_role = PED_AI_ROLE_WANDERER;
    TrafficTracker_RemoveRoadSegment(segment);
    result = 0;
    segment->scriptAiMode = AI_MODE_ABORT_DESPAWN;
    goto done;
done:
    return result;
}

//----- (0043D440) --------------------------------------------------------
void Traffic_UpdateVehicleNavigation_AI3(VehicleEntityMaster* param_1)
{
    Traffic_UpdateVehicleNavigation(param_1);
}

static void Level_SpawnPolicePatrols();

//----- (0043D450) --------------------------------------------------------
void Level_InitializePolicePatrols()
{
    if (g_GamePoliceRouteCounts > 0)
        Level_SpawnPolicePatrols();
}

//----- (0043D460) --------------------------------------------------------
/* Retail keeps this as a separate function reached by a tail jump from
   Level_InitializePolicePatrols (0043D450, 15 bytes + padding). */
static void Level_SpawnPolicePatrols()
{
    int16_t v0; // si
    int16_t PoolSlot; // bp
    RoadSegment* RoadSegment; // edi
    VehicleEntityMaster* v3; // ebx
    PedEntityStruct* pedPhysics; // eax
    int16_t roadSegmentId; // [esp+0h] [ebp-4h]
    int16_t roadSegmentId_2; // [esp+2h] [ebp-2h]

    roadSegmentId_2 = 0;
    v0 = g_GameSpecialRouteCounts + 50;
    while (roadSegmentId_2 < g_GamePoliceRouteCounts)
    {
        if (g_ActiveMissionObjectCount < 100)
        {
            roadSegmentId = RoadSegments_FindFreeDynamicSlot();
            PoolSlot = Entity_AllocatePoolSlot(
                (g_NavigationWaypointGrid[v0][0].tile_x << 22) + 0x200000,
                (g_NavigationWaypointGrid[v0][0].tile_y << 22) + 0x200000,
                (g_NavigationWaypointGrid[v0][0].tile_z << 22) + 0x3E0000,
                4,
                1);
            if (PoolSlot > -1)
            {
                RoadSegment = Game_GetRoadSegment(roadSegmentId);
                v3 = Vehicle_GetFromId(PoolSlot);
                v3->hasCollision = 1;
                v3->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                v3->current_path_index = 1;
                v3->road_segment_id = roadSegmentId;
                v3->braking_deceleration_limit = 6;
                v3->currentDriverEntityHandle = v3->vehicle_id + 200;
                v3->entity_type = 0;
                RoadSegment->isDepotSpawnedVehicle = 1;
                RoadSegment->baseConnectionIndex = 0;
                RoadSegment->activeConnectionCount = 0;
                RoadSegment->scriptAiMode = AI_MODE_CRUISE;
                RoadSegment->pathfind_origin_segment_id = v0;
                RoadSegment->assignedRouteId = v0;
                RoadSegment->masterEntityId = -1;
                RoadSegment->masterVehicleId = PoolSlot;
                RoadSegment->async_search_ticks = 0;
                RoadSegment->pOccupyingVehicle = v3;
                RoadSegment->controllerSlotState = 2;

                pedPhysics = Pedestrian_GetFromId(v3->currentDriverEntityHandle);
                pedPhysics->ownedVehicleId = RoadSegment->masterVehicleId;
                pedPhysics->persistenceTier = 1;
                pedPhysics->likelyFactionId = 1;
                pedPhysics->paletteId = 0;

                RenderState_Initialize(
                    &pedPhysics->physics,
                    v3->physics_state.worldX,
                    v3->physics_state.worldY,
                    v3->physics_state.worldZ,
                    v3->physics_state.angle,
                    g_SpriteBaseIndex_Objects);

                g_ActiveMissionObjects[g_ActiveMissionObjectCount++] = RoadSegment->segment_id;
            }
            ++v0;
        }
        ++roadSegmentId_2;
    }
}

//----- (0043D620) --------------------------------------------------------
int16_t RoadNetwork_SpawnPoliceVehicleAtPrecinct(int16_t targetSegmentId)
{
    uint32_t tileX = (uint8_t)g_FirstPoliceStationTileX;
    uint32_t tileY = (uint8_t)g_FirstPoliceStationTileY;
    uint32_t tileZ = (uint8_t)g_FirstPoliceStationTileZ;
    return RoadNetwork_InitializeActiveSquadCar(targetSegmentId, tileX, tileY, tileZ);
}

//----- (0043D650) --------------------------------------------------------
int16_t RoadNetwork_InitializeActiveSquadCar(int16_t segmentId, int32_t tileX, int32_t tileY, int32_t tileZ)
{
    int16_t PoolSlot; // bp
    RoadSegment* RoadSegment; // edi
    VehicleEntityMaster* v6; // esi
    PedEntityStruct* v7; // eax
    PedEntityStruct* v8; // ebx
    int16_t v10; // ax

    if (g_ActiveMissionObjectCount < 100)
    {
        PoolSlot = Entity_AllocatePoolSlot((tileX << 22) + 0x200000, (tileY << 22) + 0x200000, (tileZ << 22) + 4063232, 4, 1);
        if (PoolSlot > -1)
        {
            RoadSegment = Game_GetRoadSegment(segmentId);
            v6 = Vehicle_GetFromId(PoolSlot);
            v6->entity_type = 0;
            v7 = Pedestrian_GetFromId(v6->vehicle_id + 200);
            v8 = v7;
    
            if ((v7->activeState || v7->healthPercent) && v7->persistenceTier != -1)
            {
                Vehicle_Teardown(v6->vehicle_id);
                return -1;
            }
    
            v6->hasCollision = 0;
            v6->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
            v6->current_path_index = 1;
            v6->road_segment_id = segmentId;
            v6->braking_deceleration_limit = 6;
            v6->currentDriverEntityHandle = v6->vehicle_id + 200;
            v7->persistenceTier = 1;
            v7->likelyFactionId = 1;
            v7->paletteId = 0;
            RenderState_Initialize(
                &v7->physics,
                v6->physics_state.worldX,
                v6->physics_state.worldY,
                v6->physics_state.worldZ,
                v6->physics_state.angle,
                g_SpriteBaseIndex_Objects);
            v8->ownedVehicleId = RoadSegment->masterVehicleId;
            v10 = g_WorldGridTileMapArray[0][tileY + (tileZ << 8)][tileX] & 0xF;
            v6->binned_heading_axis = v10;
            switch (v10)
            {
            case HEADING_NORTH:
                v6->physics_state.angle = 512;
                break;
            case HEADING_SOUTH:
                v6->physics_state.angle = 0;
                break;
            case HEADING_WEST:
                v6->physics_state.angle = 768;
                break;
            case HEADING_EAST:
                v6->physics_state.angle = 256;
                break;
            default:
                break;
            }
            v6->front_wheel_angle = v6->physics_state.angle;
            v6->front_axle_pos_x = v6->physics_state.worldX
                - (v6->wheelbase_total_length >> 1) * g_SineTable[v6->physics_state.angle];
            v6->front_axle_pos_y = v6->physics_state.worldY
                - (v6->wheelbase_total_length >> 1) * g_SineTable[v6->physics_state.angle + 256];
            v6->rear_axle_pos_x = v6->physics_state.worldX
                + (v6->wheelbase_total_length >> 1) * g_SineTable[v6->physics_state.angle];
            v6->rear_axle_pos_y = v6->physics_state.worldY
                + (v6->wheelbase_total_length >> 1) * g_SineTable[v6->physics_state.angle + 256];
            RoadSegment->baseConnectionIndex = 0;
            RoadSegment->activeConnectionCount = 0;
            RoadSegment->scriptAiMode = AI_MODE_CRUISE;
            RoadSegment->pathfind_origin_segment_id = RoadSegment->segment_id;
            RoadSegment->masterVehicleId = PoolSlot;
            RoadSegment->async_search_ticks = 0;
            RoadSegment->masterEntityId = -1;
            RoadSegment->activeWaypointIndex = -1;
            RoadSegment->pOccupyingVehicle = v6;
            RoadSegment->controllerSlotState = 2;
        }
        return PoolSlot;
    }
    return -1;
}

static __inline TrafficJunction* Traffic_GetJunctionRecordInline(int16_t junctionId)
{
    return &g_TrafficJunctions[junctionId];
}

//----- (0043D8F0) --------------------------------------------------------
void TrafficTracker_RemoveRoadSegment(RoadSegment* param_1)
{
    int16_t i;
    int32_t trackerId;
    int8_t count;
    int32_t compactRow;
    int16_t kept;
    int16_t j;

    int16_t segmentId;
    int16_t* focalSegment;

    i = 0;
    trackerId = param_1->associatedPursuitTrackerId;
    count = g_PursuitTrackers[trackerId].active_segment_count;
    if (count > 0)
    {
        while (g_PursuitTrackers[trackerId].tracked_road_segments[i] != param_1->segment_id)
        {
            if (count <= ++i)
                goto compact;
        }
        g_PursuitTrackers[trackerId].tracked_road_segments[i] = -1;
    }
compact:
    compactRow = param_1->associatedPursuitTrackerId;
    j = 0;
    kept = 0;
    if (g_PursuitTrackers[compactRow].active_segment_count)
    {
        do
        {
            segmentId = g_PursuitTrackers[param_1->associatedPursuitTrackerId].tracked_road_segments[j];
            if (segmentId == -1)
                j++;
            else
            {
                j++;
                g_PursuitTrackers[param_1->associatedPursuitTrackerId].tracked_road_segments[kept++] = segmentId;
            }
        } while (g_PursuitTrackers[param_1->associatedPursuitTrackerId].active_segment_count != j);
    }
    g_PursuitTrackers[param_1->associatedPursuitTrackerId].active_segment_count = kept;
    focalSegment = &g_PursuitTrackers[param_1->associatedPursuitTrackerId].focalSegmentId;
    if (*focalSegment == param_1->segment_id)
        *focalSegment = -1;
    param_1->scriptAiMode = AI_MODE_ABORT_DESPAWN;
}

//----- (0043DA10) --------------------------------------------------------
void Vehicle_MobilizeOccupantToTarget(VehicleEntityMaster* pVehicle, int16_t pedId)
{
    RoadSegment* RoadSegment; // esi
    PedEntityStruct* v3; // esi

    RoadSegment = Game_GetRoadSegment(pVehicle->road_segment_id);
    TrafficTracker_RemoveRoadSegment(RoadSegment);
    Road_RegisterMonitoredSegment(RoadSegment->segment_id);
    v3 = Pedestrian_GetFromId(RoadSegment->masterEntityId);
    if (v3->healthPercent)
    {
        v3->spriteRemap = 30;
        Pedestrian_SetWeaponType(v3->entity_id, 1);
        v3->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v3->isActivelyFiring = 1;
        v3->driverActionMode = ACTION_MODE_NORMAL;
        v3->combatState = COMBAT_STATE_NONE;
        v3->ownerEntityHandle = pedId;
        v3->isActivelyFiring = 1;
    }
}

//----- (0043DA90) --------------------------------------------------------
void Traffic_RemoveActorFromIntersection(RoadSegment* road)
{
    bool found = false;
    int16_t occupiedCount;
    int16_t laneIndex;
    int16_t activeIndex;
    uint16_t* activeJunctionSlot;
    int32_t junctionId;

    laneIndex = 0;

    for (occupiedCount = Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->occupiedVehicleCount;
         occupiedCount > laneIndex; ++laneIndex)
    {
        if (Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->connected_lanes[laneIndex]
            == road->masterVehicleId)
        {
            Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->connected_lanes[laneIndex] = -1;
            found = true;
            break;
        }
    }

    if (found)
    {
        for (; Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->occupiedVehicleCount > laneIndex; ++laneIndex)
            Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->connected_lanes[laneIndex] = Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->connected_lanes[laneIndex + 1];
        Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->connected_lanes[laneIndex] = -1;
        --Traffic_GetJunctionRecordInline(road->trackedJunctionPoolIdx)->occupiedVehicleCount;

        for (activeIndex = 0; activeIndex < g_ActiveJunctionCount; ++activeIndex)
        {
            if (g_ActiveJunctionsList[activeIndex] == road->trackedJunctionPoolIdx)
                break;
        }

        activeJunctionSlot = &g_ActiveJunctionsList[activeIndex];
        junctionId = (int16_t)*activeJunctionSlot;
        if (Traffic_GetJunctionRecordInline(junctionId)->occupiedVehicleCount <= 0)
        {
            Traffic_GetJunctionRecordInline(junctionId)->isJunctionActive = 0;
            Traffic_GetJunctionRecordInline(junctionId)->occupiedVehicleCount = 0;
            *activeJunctionSlot = -1;
        }
        road->trackedJunctionPoolIdx = -1;
    }
}

//----- (0043DBE0) --------------------------------------------------------
void RoadSegment_TeardownAndPurge(RoadSegment* param_1)
{
    int16_t attachedRoadblockBarrierId; // ax
    int16_t entityId; // ax
    GlobalObjectEntry* barrier;
    int32_t v3; // ecx
    bool v4; // cc
    int16_t masterEntityId; // ax
    PedEntityStruct* v6; // eax
    VehicleEntityMaster* vehicle;

    attachedRoadblockBarrierId = param_1->attachedRoadblockBarrierId;
    if (attachedRoadblockBarrierId != -1)
    {
        barrier = Game_GetGlobalObjectById(attachedRoadblockBarrierId);
        entityId = barrier->entityId;
        v3 = g_QueuedBarrierCount++;
        v4 = g_QueuedBarrierCount < 100;
        g_DeferredBarrierDeletionPool[v3] = entityId;
        if (!v4)
            sys_FatalEngineError(ERR_NO_SLOT_TO_STORE_BARRIER, 204, -1);
        param_1->attachedRoadblockBarrierId = -1;
    }
    if (param_1->associatedPursuitTrackerId > -1)
        TrafficTracker_RemoveRoadSegment(param_1);
    if (param_1->trackedJunctionPoolIdx > -1)
        Traffic_RemoveActorFromIntersection(param_1);
    masterEntityId = param_1->masterEntityId;
    if (masterEntityId > -1)
    {
        v6 = Pedestrian_GetFromId(masterEntityId);
        if (v6->healthPercent)
            Ped_DeactivatePoolEntry(v6->entity_id);
    }
    if (param_1->segment_id == g_ActiveProcessingSlotId)
        g_ActiveProcessingSlotId = -1;
    vehicle = Vehicle_GetFromId(param_1->masterVehicleId);
    if (vehicle->status != VEHICLE_STATUS_UNASSIGNED)
        Vehicle_Teardown(param_1->masterVehicleId);
    RoadSegment_Clear(param_1);
}

//----- (0043DCC0) --------------------------------------------------------
int16_t Mission_FindNearestActiveVehicle(int32_t targetWorldX, int32_t targetWorldY)
{
    int16_t v2; // si
    int16_t i; // di
    RoadSegment* RoadSegment; // eax
    VehicleEntityMaster* vehicle;
    uint8_t scriptAiMode; // cl
    int32_t v6; // ebp
    int16_t v8; // [esp+12h] [ebp-2h]

    v8 = 0x7FFF;
    v2 = 0;
    for (i = -1; g_ActiveMissionObjectCount > v2; ++v2)
    {
        RoadSegment = Game_GetRoadSegment(g_ActiveMissionObjects[v2]);
        scriptAiMode = RoadSegment->scriptAiMode;
        if (scriptAiMode == AI_MODE_CRUISE
            || scriptAiMode == AI_MODE_DEPOT_INITIALIZE
            || scriptAiMode == AI_MODE_DEPOT_WARP_TRACKING)
        {
            vehicle = RoadSegment->pOccupyingVehicle;
            v6 = abs(targetWorldX - vehicle->physics_state.worldX);
            v6 += abs(targetWorldY - vehicle->physics_state.worldY);
            v6 >>= 22;
            if (v8 > (int16_t)v6)
            {
                i = g_ActiveMissionObjects[v2];
                v8 = v6;
            }
        }
    }
    return i;
}

//----- (0043DD60) --------------------------------------------------------
int16_t Pursuit_FindFarthestChasingUnit(int16_t trafficTrackerId)
{
    PlayerVoiceAudioState* audioState;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;
    RoadSegment* segment;
    int16_t i;
    int16_t distance;
    int16_t farthestDistance;
    int16_t farthestId;
    int32_t targetX;
    int32_t targetY;

    farthestDistance = 0;
    targetX = 0;
    targetY = 0;
    farthestId = -1;
    audioState = Radio_GetAudioState(g_PursuitTrackers[trafficTrackerId].voiceAudioStateId);
    if (!audioState)
        return -1;
    switch (audioState->eventSourceClass)
    {
        case 0:
            vehicle = Vehicle_GetFromId(audioState->targetVehicleId);
            targetX = vehicle->physics_state.worldX;
            targetY = vehicle->physics_state.worldY;
            break;
        case 1:
            ped = Pedestrian_GetFromId(audioState->incidentSourceId);
            targetX = ped->physics.worldX;
            targetY = ped->physics.worldY;
            break;
    }
    for (i = 0; g_PursuitTrackers[trafficTrackerId].active_segment_count > i; i++)
    {
        segment = Game_GetRoadSegment(g_PursuitTrackers[trafficTrackerId].tracked_road_segments[i]);
        vehicle = segment->pOccupyingVehicle;
        distance = (abs(targetX - vehicle->physics_state.worldX) + abs(targetY - vehicle->physics_state.worldY)) >> 22;
        if (farthestDistance < distance)
        {
            farthestDistance = distance;
            farthestId = segment->segment_id;
            segment->distance_cache = distance;
        }
    }
    return farthestId;
}

//----- (0043DEA0) --------------------------------------------------------
int16_t Pursuit_FindClosestChasingUnit(int16_t playerId)
{
    int16_t i;
    VehicleEntityMaster* vehicle;
    PlayerVoiceAudioState* audioState;
    PedEntityStruct* ped;
    RoadSegment* segment;
    int16_t distance;
    int16_t closestId;
    int32_t closestDistance;
    int32_t targetX;
    int32_t targetY;

    targetX = 0;
    targetY = 0;
    closestId = -1;
    closestDistance = 9999999;
    audioState = Radio_GetAudioState(g_PursuitTrackers[playerId].voiceAudioStateId);
    if (!audioState)
        return -1;
    switch (audioState->eventSourceClass)
    {
        case 0:
            vehicle = Vehicle_GetFromId(audioState->targetVehicleId);
            targetX = vehicle->physics_state.worldX;
            targetY = vehicle->physics_state.worldY;
            break;
        case 1:
            ped = Pedestrian_GetFromId(audioState->incidentSourceId);
            targetX = ped->physics.worldX;
            targetY = ped->physics.worldY;
            break;
    }
    for (i = 0; g_PursuitTrackers[playerId].active_segment_count > i; i++)
    {
        segment = Game_GetRoadSegment(g_PursuitTrackers[playerId].tracked_road_segments[i]);
        vehicle = segment->pOccupyingVehicle;
        distance = (abs(targetY - vehicle->physics_state.worldY) + abs(targetX - vehicle->physics_state.worldX)) >> 22;
        if (closestDistance > distance)
        {
            closestDistance = distance;
            closestId = segment->segment_id;
        }
    }
    return closestId;
}

//----- (0043DFE0) --------------------------------------------------------
int16_t Pursuit_CheckLineOfSightToTarget(RoadSegment* a1, int32_t checkDistanceTiles)
{
    struct VehicleEntityMaster* pOccupyingVehicle;
    PlayerVoiceAudioState* audioState;
    VehicleEntityMaster* target;
    PedEntityStruct* ped;
    int32_t deltaX;
    int32_t deltaY;
    int16_t angle;
    int16_t range;
    int16_t step;
    int16_t result;

    pOccupyingVehicle = a1->pOccupyingVehicle;
    audioState = Radio_GetAudioState(g_PursuitTrackers[a1->associatedPursuitTrackerId].voiceAudioStateId);
    if (!audioState)
        return -1;
    switch (audioState->eventSourceClass)
    {
        case 0:
            target = Vehicle_GetFromId(audioState->targetVehicleId);
            deltaX = target->physics_state.worldX - pOccupyingVehicle->physics_state.worldX;
            deltaY = target->physics_state.worldY - pOccupyingVehicle->physics_state.worldY;
            break;
        case 1:
            ped = Pedestrian_GetFromId(audioState->incidentSourceId);
            deltaX = ped->physics.worldX - pOccupyingVehicle->physics_state.worldX;
            deltaY = ped->physics.worldY - pOccupyingVehicle->physics_state.worldY;
            break;
        case 2:
            Train_Vehicle_GetTrackingFromTrain(audioState->targetTrainId);
        default:
            deltaX = 0;
            deltaY = 0;
            break;
    }
    range = checkDistanceTiles;
    angle = Math_Atan2_FixedPoint(deltaY, deltaX);
    if (range > 15)
        range = 15;
    result = 1;
    for (step = 0; step < range; step++)
    {
        if ((g_WorldGridTileMapArray[pOccupyingVehicle->physics_state.worldZ >> 22]
                [(pOccupyingVehicle->physics_state.worldY + ((step * g_SineTable[angle + 256]) << 6)) >> 22]
                [(pOccupyingVehicle->physics_state.worldX + ((step * g_SineTable[angle]) << 6)) >> 22]
                & 0x70) == 0x50)
        {
            result = 0;
            break;
        }
    }
    return result;
}

//----- (0043E150) --------------------------------------------------------
void Pursuit_UpdateUnitVisualLock(RoadSegment* a1)
{
    PlayerVoiceAudioState* AudioState;
    int16_t visible;

    AudioState = Radio_GetAudioState(g_PursuitTrackers[a1->associatedPursuitTrackerId].voiceAudioStateId);
    if (AudioState)
    {
        switch (AudioState->eventSourceClass)
        {
            case 0:
                Vehicle_GetFromId(AudioState->targetVehicleId);
                break;
            case 1:
                Pedestrian_GetFromId(AudioState->incidentSourceId);
                break;
            case 2:
                Train_Vehicle_GetTrackingFromTrain(AudioState->targetTrainId);
                break;
        }
        visible = 1;
        if (a1->distance_cache <= 15)
        {
            visible = Pursuit_CheckLineOfSightToTarget(a1, a1->distance_cache);
            if (g_PursuitTrackers[a1->associatedPursuitTrackerId].focalSegmentId == -1)
            {
                g_PursuitTrackers[a1->associatedPursuitTrackerId].focalSegmentId = a1->segment_id;
                g_PursuitTrackers[a1->associatedPursuitTrackerId].lostSightTimer = 0;
            }
        }
        if (visible == 1)
            g_PursuitTrackers[a1->associatedPursuitTrackerId].lostSightTimer = 0;
    }
}

//----- (0043E230) --------------------------------------------------------
void Vehicle_InitializeDepotRoute(RoadSegment* a1)
{
    int16_t segment_id; // di
    uint8_t tile_z; // [esp-Ch] [ebp-20h]
    struct VehicleEntityMaster* pOccupyingVehicle; // ecx
    uint8_t tile_y; // cl
    int32_t v4; // edx
    uint8_t tile_x; // bl
    uint8_t srcY; // [esp+12h] [ebp-2h]
    int16_t assignedRouteId; // bx
    uint8_t srcX; // [esp+13h] [ebp-1h]
    int32_t v5; // ebp

    if (a1->isDepotSpawnedVehicle != 1)
    {
        a1->scriptAiMode = AI_MODE_ABORT_DESPAWN;
    }
    else
    {
        pOccupyingVehicle = a1->pOccupyingVehicle;
        a1->async_search_ticks = 0;
        pOccupyingVehicle->current_path_index = 1;
        segment_id = a1->segment_id;
        assignedRouteId = a1->assignedRouteId;
        a1->pathfind_origin_segment_id = a1->segment_id;
        a1->activeWaypointIndex = assignedRouteId;
        srcX = pOccupyingVehicle->physics_state.worldX >> 22;
        v4 = pOccupyingVehicle->physics_state.worldZ >> 22;
        srcY = pOccupyingVehicle->physics_state.worldY >> 22;
        if ((g_WorldGridTileMapArray[0][srcY + ((uint8_t)v4 << 8)][srcX] & 0xF) != 0)
        {
            v5 = assignedRouteId;
            tile_x = g_NavigationWaypointGrid[v5][0].tile_x;
            a1->tile.x = tile_x;
            tile_y = g_NavigationWaypointGrid[v5][0].tile_y;
            a1->tile.y = tile_y;
            tile_z = g_NavigationWaypointGrid[v5][0].tile_z;
            a1->tile.z = tile_z;
            G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(srcX, srcY, v4, tile_x, tile_y, tile_z, 3u, segment_id);
        }
    }
}

//----- (0043E300) --------------------------------------------------------
void Vehicle_InitializePoliceStationRoute(RoadSegment* param_1)
{
    int32_t v4;
    int32_t v2;
    int32_t v3;
    int16_t pathfind_origin_segment_id;
    struct VehicleEntityMaster* pOccupyingVehicle; // edx

    param_1->pathfind_origin_segment_id = param_1->segment_id;
    pOccupyingVehicle = param_1->pOccupyingVehicle;
    param_1->async_search_ticks = 0;
    pOccupyingVehicle->current_path_index = 1;
    v2 = pOccupyingVehicle->physics_state.worldX >> 22;
    v3 = pOccupyingVehicle->physics_state.worldY >> 22;
    v4 = pOccupyingVehicle->physics_state.worldZ >> 22;
    if ((g_WorldGridTileMapArray[0][v3 + (v4 << 8)][v2] & 0xF) != 0)
    {
        pathfind_origin_segment_id = param_1->pathfind_origin_segment_id;
        param_1->tile.x = g_FirstPoliceStationTileX;
        param_1->tile.y = g_FirstPoliceStationTileY;
        param_1->tile.z = g_FirstPoliceStationTileZ;
        G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
            v2,
            v3,
            v4,
            g_FirstPoliceStationTileX,
            g_FirstPoliceStationTileY,
            g_FirstPoliceStationTileZ,
            2u,
            pathfind_origin_segment_id);
    }
    else
    {
        RoadSegment_TeardownAndPurge(param_1);
    }
}

//----- (0043E3B0) --------------------------------------------------------
void Roadblock_UpdatePlayerInterceptLookahead(RoadSegment* a1)
{
    PlayerVoiceAudioState* audioState;
    VehicleEntityMaster* vehicle;
    RoadblockRouteEntry* route;
    TileCoord3D* vertex;
    int16_t stepX;
    int16_t stepY;
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t steps;
    int16_t tile;
    int16_t junction;
    int16_t count;
    int16_t deployed;

    stepX = 0;
    stepY = 0;
    deployed = 0;
    audioState = Radio_GetAudioState(g_PursuitTrackers[a1->associatedPursuitTrackerId].voiceAudioStateId);
    if (!audioState
        || Player_GetWantedLevelByPedHandle(audioState->incidentSourceId) <= 2
        || !g_LevelRoadblocksEnabled
        || audioState->eventSourceClass != 0)
        return;

    vehicle = Vehicle_GetFromId(audioState->targetVehicleId);
    steps = 10;
    switch (vehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        stepY = -1;
        stepX = 0;
        break;
    case HEADING_SOUTH:
        stepY = 1;
        stepX = 0;
        break;
    case HEADING_WEST:
        stepX = -1;
        stepY = 0;
        break;
    case HEADING_EAST:
        stepX = 1;
        stepY = 0;
        break;
    }
    x = vehicle->physics_state.worldX >> 22;
    y = vehicle->physics_state.worldY >> 22;
    z = vehicle->physics_state.worldZ >> 22;
    for (;;)
    {
        tile = Map_QueryTileAttributes(2, x, y, z);
        if (tile == 1)
            break;
        x += stepX;
        y += stepY;
        if (--steps < 0)
            return;
    }

    junction = Traffic_QueryJunctionSystemState(0x3A, x, y);
    if (g_TrafficJunctions[junction].traffic_light_idx < 0)
        return;

    route = &g_pRoadblockTableTrack[g_TrafficJunctions[junction].light_heading];
    count = route->numVertices;
    vertex = route->pVertices;
    while (count > 0)
    {
        if (g_TrafficJunctions[junction].isJunctionActive == 0)
        {
            if (g_ActiveJunctionCount < 20)
            {
                Roadblock_DeployUnitsAtJunction(vertex, junction, a1->associatedPursuitTrackerId);
                deployed = 1;
            }
        }
        else if (g_TrafficJunctions[junction].isJunctionActive == 1)
        {
            g_TrafficJunctions[junction].junctionDespawnTimer = 400;
        }
        vertex++;
        count--;
    }
    if (deployed == 1)
    {
        g_TrafficJunctions[junction].isJunctionActive = 1;
        g_TrafficJunctions[junction].junctionDespawnTimer = 400;
        g_ActiveJunctionsList[g_ActiveJunctionCount++] = g_TrafficJunctions[junction].junction_id;
    }
}

//----- (0043E5C0) --------------------------------------------------------
void Roadblock_DeployUnitsAtJunction(TileCoord3D* a1, int16_t trafficJunctionIdx, int16_t a3)
{
    VehicleEntityMaster* vehicle;
    RoadSegment* segment;
    PedEntityStruct* ped;
    int32_t x;
    int32_t y;
    int32_t tileX;
    int32_t tileY;
    int32_t tileZ;
    int32_t offsetX;
    int32_t firstX;
    int32_t firstY;
    int32_t offsetY;
    int32_t tileType;
    int32_t groundZ;
    int16_t stepX;
    int16_t stepY;
    int16_t n;
    int16_t i;
    int16_t roadCount;
    int16_t segmentId;
    int16_t simIndex;
    int16_t angle;
    int16_t barrierId;
    bool found;

    offsetY = 0;
    angle = 0;
    firstX = 0;
    firstY = 0;
    offsetX = 0;
    tileZ = a1->z;
    x = a1->x;
    y = a1->y;
    tileType = g_WorldGridTileMapArray[tileZ][y][x] & 0xF;
    switch (tileType)
    {
    case 1:
        stepX = -1;
        stepY = 0;
        break;
    case 2:
        stepX = 1;
        stepY = 0;
        break;
    case 4:
        stepX = 0;
        stepY = 1;
        break;
    case 8:
        stepX = 0;
        stepY = -1;
        break;
    default:
        stepY = 0;
        stepX = 0;
        break;
    }
    if (World_GetCurrentStyleIdForCity() == 2)
    {
        x -= stepX;
        y -= stepY;
    }
    roadCount = 0;
    found = false;
    for (n = 0; n < 6; n++)
    {
        if ((g_WorldGridTileMapArray[tileZ][y][x] & 0x70) != 0x20)
            break;
        roadCount++;
        if (!found)
        {
            firstX = x;
            firstY = y;
            found = true;
        }
        x += stepX;
        y += stepY;
    }
    tileX = firstX;
    tileY = firstY;
    if (Level_IsGridPointWithinPlayerStreamingRadius(firstX << 22, firstY << 22))
        return;
    for (i = 0; i < roadCount; i++)
    {
        segmentId = RoadSegments_FindFreeDynamicSlot();
        if (segmentId != -1)
        {
            SpatialGrid_BroadcastAlertArea(tileX >> 6, tileY >> 6, tileZ >> 6, 0, -1, 1);
            simIndex = RoadNetwork_InitializeActiveSquadCar(segmentId, tileX, tileY, tileZ);
            if (!Radio_GetAudioState(g_PursuitTrackers[a3].voiceAudioStateId))
                return;
            if (simIndex != -1)
            {
                g_TrafficJunctions[trafficJunctionIdx].connected_lanes[g_TrafficJunctions[trafficJunctionIdx].occupiedVehicleCount] = simIndex;
                g_TrafficJunctions[trafficJunctionIdx].occupiedVehicleCount++;
                switch (tileType)
                {
                case 1:
                    angle = 760;
                    break;
                case 2:
                    angle = 250;
                    break;
                case 4:
                    angle = 6;
                    break;
                case 8:
                    angle = 518;
                    break;
                }
                vehicle = Vehicle_GetFromId(simIndex);
                vehicle->physics_state.angle = angle;
                vehicle->front_wheel_angle = angle;
                vehicle->hasCollision = 1;
                vehicle->road_segment_id = segmentId;
                vehicle->binned_heading_axis = g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0xF;
                switch (vehicle->binned_heading_axis)
                {
                case 1:
                    vehicle->physics_state.angle = 760;
                    break;
                case 2:
                    vehicle->physics_state.angle = 250;
                    break;
                case 4:
                    vehicle->physics_state.angle = 6;
                    break;
                case 8:
                    vehicle->physics_state.angle = 508;
                    break;
                }
                vehicle->visualHeadingAngle = vehicle->physics_state.angle;
                vehicle->front_wheel_angle = vehicle->physics_state.angle;
                vehicle->front_axle_pos_x = vehicle->physics_state.worldX
                    - (vehicle->wheelbase_total_length >> 1) * g_SineTable[vehicle->physics_state.angle];
                vehicle->front_axle_pos_y = vehicle->physics_state.worldY
                    - (vehicle->wheelbase_total_length >> 1) * g_SineTable[vehicle->physics_state.angle + 256];
                vehicle->rear_axle_pos_x = vehicle->physics_state.worldX
                    + (vehicle->wheelbase_total_length >> 1) * g_SineTable[vehicle->physics_state.angle];
                vehicle->rear_axle_pos_y = vehicle->physics_state.worldY
                    + (vehicle->wheelbase_total_length >> 1) * g_SineTable[vehicle->physics_state.angle + 256];
                vehicle->cached_last_pos_x = vehicle->physics_state.worldX;
                vehicle->cached_last_pos_y = vehicle->physics_state.worldY;
                vehicle->cached_last_pos_z = vehicle->physics_state.worldZ;
                Collision_BuildBoundingMatrix(vehicle->cached_last_pos_x, vehicle->cached_last_pos_y,
                    vehicle->cached_last_pos_z, vehicle->chassis_half_width, vehicle->chassis_half_length,
                    vehicle->visualHeadingAngle, 24, &vehicle->collision_snapshot);
                Vehicle_CommitCachedPosition(vehicle);
                tileX += stepX;
                tileY += stepY;
                segment = Game_GetRoadSegment(segmentId);
                switch (tileType)
                {
                case 1:
                    offsetX = 0x200000;
                    offsetY = 0x80000;
                    break;
                case 2:
                    offsetX = 0x200000;
                    offsetY = 0x180000;
                    break;
                case 4:
                    offsetX = 0x80000;
                    offsetY = 0x200000;
                    break;
                case 8:
                    offsetX = 0x180000;
                    offsetY = 0x200000;
                    break;
                }
                ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
                groundZ = (tileZ << 22) + 0x3F0000;
                Pedestrian_SpawnFromVehicle(offsetX + (tileX << 22), offsetY + (tileY << 22), groundZ,
                    0, 0, 98, vehicle->currentDriverEntityHandle, vehicle->vehicle_id);
                segment->masterEntityId = ped->entity_id;
                segment->associatedPursuitTrackerId = a3;
                segment->scriptAiMode = AI_MODE_ROADBLOCK_STANDBY;
                segment->is_occupant_transitioning = 1;
                segment->trackedJunctionPoolIdx = trafficJunctionIdx;
                segment->occupantCount = 4;
                segment->activeWaypointIndex = -2;
                ped->movementSpeed = 0;
                ped->ownedVehicleId = segment->masterVehicleId;
                ped->targetTileX = 0;
                ped->targetTileY = 0;
                ped->likelyFactionId = 1;
                ped->persistenceTier = 1;
                ped->targetVehicleHandle = simIndex;
                ped->spriteRemap = 32;
                ped->sourceX = 0;
                ped->ai_role = PED_AI_ROLE_STATIONARY;
                ped->driverActionMode = ACTION_MODE_NORMAL;
                ped->combatState = PED_BEHAVIOR_COMBAT_READY;
                ped->ownerEntityHandle = -1;
                ped->isActivelyFiring = 0;
                switch (tileType)
                {
                case 1:
                    angle = 0;
                    offsetY = 0x200000;
                    offsetX = 0x200000;
                    break;
                case 2:
                    angle = 512;
                    offsetY = 0x200000;
                    offsetX = 0x200000;
                    break;
                case 4:
                    angle = 256;
                    offsetY = 0x200000;
                    offsetX = 0x200000;
                    break;
                case 8:
                    angle = 768;
                    offsetY = 0x200000;
                    offsetX = 0x200000;
                    break;
                }
                barrierId = GlobalObject_SpawnAmbientEntity(offsetX + (tileX << 22), offsetY + (tileY << 22),
                    groundZ, 24, angle);
                if (barrierId != -1)
                {
                    Game_GetGlobalObjectById(barrierId)->physics.angle = angle;
                    segment->attachedRoadblockBarrierId = barrierId;
                }
            }
        }
        i++;
        tileX += stepX;
        tileY += stepY;
    }
}

//----- (0043EC80) --------------------------------------------------------
void Roadblock_UpdateEscapedUnits(RoadSegment* a1)
{
    int16_t isInRange;
    VehicleEntityMaster* vehicle;
    int16_t count;
    int16_t hasOccupant;
    int16_t isVisible;
    PedEntityStruct* ped;
    RoadSegment* segment;
    int16_t i;

    isInRange = 0;
    ped = 0;
    i = 0;
    count = g_PursuitTrackers[a1->associatedPursuitTrackerId].active_segment_count;
    if (count > 0)
    {
        do
        {
            segment = Game_GetRoadSegment(g_PursuitTrackers[a1->associatedPursuitTrackerId].tracked_road_segments[i]);
            vehicle = segment->pOccupyingVehicle;
            isVisible = Vehicle_IsWithinAnyPlayerView(vehicle);
            if (segment->is_occupant_transitioning == 1)
            {
                ped = Pedestrian_GetFromId(segment->masterEntityId);
                isInRange = Pedestrian_IsWithinSimulationRange(ped);
                hasOccupant = 1;
            }
            else if (vehicle->currentDriverEntityHandle > -1)
            {
                ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
                isInRange = 0;
                hasOccupant = 0;
            }
            else if (segment->masterEntityId > -1)
            {
                ped = Pedestrian_GetFromId(segment->masterEntityId);
                isInRange = Pedestrian_IsWithinSimulationRange(ped);
                hasOccupant = 1;
            }
            else
            {
                hasOccupant = 0;
            }

            if (isVisible || isInRange)
            {
                segment->scriptAiMode = AI_MODE_REBOARD_REQUEST;
                segment->previousScriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            }
            else
            {
                if (hasOccupant == 1)
                {
                    if (!ped->healthPercent)
                        return;
                    if (ped->activeState)
                    {
                        vehicle->currentDriverEntityHandle = ped->entity_id;
                        Ped_DeactivatePoolEntry(ped->entity_id);
                        segment->masterEntityId = -1;
                        segment->is_occupant_transitioning = 0;
                    }
                }
                segment->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            }
            i++;
        } while (count > i);
    }
    Radio_ReleaseAudioStateChannel(g_PursuitTrackers[a1->associatedPursuitTrackerId].voiceAudioStateId);
}

//----- (0043EE00) --------------------------------------------------------
void Traffic_CheckBoardingVisibilityShortCircuit(RoadSegment* param_1)
{
    PedEntityStruct* ped;
    int16_t isInRange;
    struct VehicleEntityMaster* vehicle;
    int16_t hasOccupant;
    int16_t isVisible;

    isInRange = 0;
    ped = 0;
    vehicle = param_1->pOccupyingVehicle;
    isVisible = Vehicle_IsWithinAnyPlayerView(vehicle);
    if (param_1->is_occupant_transitioning == 1)
    {
        ped = Pedestrian_GetFromId(param_1->masterEntityId);
        isInRange = Pedestrian_IsWithinSimulationRange(ped);
        hasOccupant = 1;
    }
    else if (vehicle->currentDriverEntityHandle > -1)
    {
        ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
        isInRange = 0;
        hasOccupant = 0;
    }
    else if (param_1->masterEntityId > -1)
    {
        ped = Pedestrian_GetFromId(param_1->masterEntityId);
        isInRange = Pedestrian_IsWithinSimulationRange(ped);
        hasOccupant = 1;
    }
    else
    {
        hasOccupant = 0;
    }

    if (isVisible || isInRange)
    {
        param_1->scriptAiMode = AI_MODE_REBOARD_REQUEST;
        param_1->previousScriptAiMode = AI_MODE_DEPOT_INITIALIZE;
    }
    else
    {
        if (hasOccupant == 1)
        {
            if (!ped->healthPercent)
                return;
            if (ped->activeState)
            {
                vehicle->currentDriverEntityHandle = ped->entity_id;
                Ped_DeactivatePoolEntry(ped->entity_id);
                param_1->is_occupant_transitioning = 0;
                param_1->masterEntityId = -1;
            }
        }
        param_1->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
    }
}

static __inline int32_t Fixed_Max(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

//----- (0043EEF0) --------------------------------------------------------
int16_t Radio_GetClosestIncidentForRoadSegment(RoadSegment* param_1)
{
    PedEntityStruct* sourcePed;
    int16_t closestChannel;
    int16_t channel;
    struct VehicleEntityMaster* vehicle;
    int32_t dy;
    PlayerVoiceAudioState* audioState;
    int32_t dx;
    int32_t worldX;
    uint8_t closestDistance;
    int32_t worldY;
    VehicleEntityMaster* sourceVehicle;
    uint8_t distance;

    closestChannel = -1;
    closestDistance = -1;
    worldY = 0;
    worldX = 0;
    vehicle = param_1->pOccupyingVehicle;
    channel = 0;
    do
    {
        audioState = Radio_GetAudioState(channel);
        if (!audioState)
            return -1;
        if (audioState->isChannelActive == 1)
        {
            switch (audioState->eventSourceClass)
            {
            case 0:
                sourceVehicle = Vehicle_GetFromId(audioState->targetVehicleId);
                worldX = sourceVehicle->physics_state.worldX;
                worldY = sourceVehicle->physics_state.worldY;
                break;
            case 1:
                sourcePed = Pedestrian_GetFromId(audioState->incidentSourceId);
                worldX = sourcePed->physics.worldX;
                worldY = sourcePed->physics.worldY;
                break;
            }
            dx = vehicle->physics_state.worldX - worldX;
            if (dx < 0)
                dx = worldX - vehicle->physics_state.worldX;
            dy = vehicle->physics_state.worldY - worldY;
            if (dy < 0)
                dy = worldY - vehicle->physics_state.worldY;
            distance = Fixed_Max(dx, dy) >> 22;
            if (distance < closestDistance)
            {
                closestChannel = channel;
                closestDistance = distance;
            }
        }
        ++channel;
    } while (channel < 4);
    return closestChannel;
}

//----- (0043EFD0) --------------------------------------------------------
void Traffic_EvictFarthestSegmentIfCloser(RoadSegment* pRoad)
{
    PlayerVoiceAudioState* audioState;
    int16_t farthestUnit;
    PedEntityStruct* sourcePed;
    int16_t incident;
    int32_t worldX;
    VehicleEntityMaster* sourceVehicle;
    int32_t worldY;

    worldX = 0;
    worldY = 0;
    incident = Radio_GetClosestIncidentForRoadSegment(pRoad);
    if (incident > -1)
    {
        audioState = Radio_GetAudioState(g_PursuitTrackers[incident].voiceAudioStateId);
        if (audioState)
        {
            switch (audioState->eventSourceClass)
            {
            case 0:
                sourceVehicle = Vehicle_GetFromId(audioState->targetVehicleId);
                worldX = sourceVehicle->physics_state.worldX;
                worldY = sourceVehicle->physics_state.worldY;
                break;
            case 1:
                sourcePed = Pedestrian_GetFromId(audioState->incidentSourceId);
                worldX = sourcePed->physics.worldX;
                worldY = sourcePed->physics.worldY;
                break;
            }
            worldX = abs(worldX - pRoad->pOccupyingVehicle->physics_state.worldX)
                + abs(worldY - pRoad->pOccupyingVehicle->physics_state.worldY);
            farthestUnit = Pursuit_FindFarthestChasingUnit(incident);
            worldX >>= 22;
            if (farthestUnit > -1 && Game_GetRoadSegment(farthestUnit)->distance_cache > (int16_t)worldX)
                TrafficTracker_RemoveRoadSegment(Game_GetRoadSegment(farthestUnit));
        }
    }
}

//----- (0043F0C0) --------------------------------------------------------
void Traffic_AdjustVehicleSpeedForPursuit(RoadSegment* param_1)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // esi
    int16_t associatedPursuitTrackerId; // ax
    int16_t voiceAudioStateId; // ax
    PlayerVoiceAudioState* AudioState; // eax

    pOccupyingVehicle = param_1->pOccupyingVehicle;
    if (pOccupyingVehicle)
    {
        associatedPursuitTrackerId = param_1->associatedPursuitTrackerId;
        if (associatedPursuitTrackerId > -1)
        {
            voiceAudioStateId = g_PursuitTrackers[associatedPursuitTrackerId].voiceAudioStateId;
            if (voiceAudioStateId < 0)
            {
                pOccupyingVehicle->max_speed = 25;
                return;
            }
            AudioState = Radio_GetAudioState(voiceAudioStateId);
            if (AudioState)
            {
                switch (Player_GetWantedLevelByPedHandle(AudioState->incidentSourceId))
                {
                case 0:
                    pOccupyingVehicle->max_speed = 25;
                    break;
                case 1:
                    pOccupyingVehicle->max_speed = 30;
                    break;
                case 2:
                    pOccupyingVehicle->max_speed = 35;
                    break;
                case 3:
                case 4:
                    pOccupyingVehicle->max_speed = 38;
                    break;
                default:
                    pOccupyingVehicle->max_speed = 25;
                    break;
                }
            }
        }
        else
        {
            pOccupyingVehicle->max_speed = 25;
        }
    }
}

//----- (0043F170) --------------------------------------------------------
int16_t RoadSegment_UpdateEntry(RoadSegment* pRoad)
{
    VehicleEntityMaster* v29; // ebp
    int16_t v54; // ax
    int16_t FarthestChasingUnit; // ax
    struct VehicleEntityMaster* v13; // ecx
    int16_t currentDriverEntityHandle; // eax
    PedEntityStruct* v16; // ebx
    int32_t v21; // ebp
    int16_t voiceAudioStateId; // ax
    PlayerVoiceAudioState* AudioState; // ebx
    PedEntityStruct* v26; // esi
    struct VehicleEntityMaster* v28; // esi
    int32_t v31; // ecx
    PedEntityStruct* v39; // eax
    int32_t v42; // ecx
    int16_t v49; // dx
    int16_t v56; // ax
    PedEntityStruct* v58; // esi
    PedEntityStruct* v57; // eax
    int16_t v59; // bx
    int16_t IsWithinSimulationRange; // ax
    struct VehicleEntityMaster* v61; // ebx
    int16_t v62; // ax
    PlayerVoiceAudioState* v63; // eax
    int16_t isChannelActive; // ax
    int16_t pathfind_origin_segment_id; // ax
    int32_t y; // edx
    int32_t v66; // ebx
    int32_t x; // eax
    int16_t v69; // cx
    int16_t currentVelocitySigned; // ax
    int16_t v71; // ax
    struct VehicleEntityMaster* v72; // ecx
    int16_t v73; // ax
    PlayerVoiceAudioState* v74; // eax
    int16_t v75; // ax
    int16_t v76; // ax
    PlayerVoiceAudioState* v77; // eax
    int16_t v79; // ax
    int16_t v81; // ax
    PlayerVoiceAudioState* v82; // eax
    int16_t v83; // ax
    int16_t v88; // ax
    PlayerVoiceAudioState* v89; // esi
    VehicleEntityMaster* v92; // esi
    uint8_t distance_cache; // al
    PlayerVoiceAudioState* v95; // ebp
    TrackingTargetContext* TrackingFromTrain; // eax
    int16_t v101; // ecx
    uint8_t v104; // al
    int16_t v106; // cx
    int16_t v108; // ax
    int16_t v109; // ax
    PedEntityStruct* v110; // esi
    int16_t v111; // ax
    PlayerVoiceAudioState* v113; // ebx
    int16_t v115; // ax
    PedEntityStruct* v116; // eax
    int16_t activeState; // ax
    int16_t v119; // ax
    int16_t angle; // dx
    VehicleEntityMaster* v122; // ebx
    PedEntityStruct* v131; // esi
    int32_t v124; // ecx
    int32_t v130; // esi
    int16_t v132; // ax
    int16_t v133; // ax
    PedEntityStruct* v134; // esi
    int16_t v135; // ax
    PlayerVoiceAudioState* v137; // esi
    PedEntityStruct* v138; // ebx
    VehicleEntityMaster* v139; // eax
    int16_t v1; // bx
    PedEntityStruct* v118; // ebp
    PedEntityStruct* v198; // esi
    int8_t hasArrivedAtWaypoint; // al
    PlayerVoiceAudioState* v142; // ebp
    int32_t v87; // ecx
    PedEntityStruct* v15; // eax
    int16_t v141; // ax
    PedEntityStruct* v143; // ebx
    PedEntityStruct* v144; // esi
    int16_t v145; // ax
    int16_t v146; // ax
    PedEntityStruct* v147; // ebx
    int16_t v148; // ax
    PlayerVoiceAudioState* v149; // eax
    int16_t v150; // dx
    int32_t v152; // ecx
    int16_t v153; // ax
    PlayerVoiceAudioState* v154; // eax
    int16_t v155; // ax
    int16_t v156; // ax
    PlayerVoiceAudioState* v157; // eax
    PedEntityStruct* v158; // eax
    PlayerVoiceAudioState* v159; // esi
    PedEntityStruct* v160; // eax
    int16_t ownerEntityHandle; // ax
    PedEntityStruct* v162; // eax
    AiRole ai_role; // ecx
    RoadSegment* pRoadSeg; // eax
    RoadSegment* v165; // esi
    int16_t v166; // ax
    PlayerVoiceAudioState* v167; // eax
    PedEntityStruct* v168; // ebx
    int16_t PedHandle; // ax
    PedEntityStruct* v170; // eax
    PedEntityStruct* v171; // esi
    int16_t v172; // ax
    PlayerVoiceAudioState* v174; // ebx
    PedEntityStruct* v177; // ebp
    int16_t v178; // ax
    int16_t v179; // ax
    int16_t v180; // ax
    PlayerVoiceAudioState* v181; // eax
    int16_t v182; // ax
    PlayerVoiceAudioState* v184; // ebx
    VehicleEntityMaster* v187; // ebp
    int16_t v189; // ax
    PedEntityStruct* v190; // eax
    int16_t v192; // ax
    int16_t v193; // ax
    PedEntityStruct* v194; // eax
    int16_t v196; // ax
    PedEntityStruct* v197; // eax
    int16_t v199; // ax
    PedEntityStruct* v200; // ebx
    int16_t v201; // ax
    AiRole v202; // eax
    RoadSegment* pRoadSeg2; // eax
    RoadSegment* v204; // ebx
    int16_t v205; // ax
    PlayerVoiceAudioState* v206; // eax
    PedEntityStruct* v207; // ebp
    AiRole v208; // ecx
    int16_t v209; // ax
    VehicleEntityMaster* v210; // eax
    struct VehicleEntityMaster* v211; // edx
    int32_t v212; // eax
    int16_t v224; // [esp+18h] [ebp-1Ch]
    int16_t result; // [esp+12h] [ebp-22h]
    struct VehicleEntityMaster* destZa; // [esp+14h] [ebp-20h]
    int32_t z;
    int16_t destZc; // [esp+14h] [ebp-20h]
    int32_t v225; // [esp+18h] [ebp-1Ch]
    int32_t door_rpx; // [esp+1Ch] [ebp-18h]
    PlayerVoiceAudioState* v226; // [esp+18h] [ebp-1Ch]
    int32_t v228; // [esp+1Ch] [ebp-18h]
    int16_t v230; // [esp+1Ch] [ebp-18h]
    int32_t worldY; // [esp+20h] [ebp-14h]
    int32_t worldZ; // [esp+24h] [ebp-10h]
    int32_t worldX; // [esp+28h] [ebp-Ch]
    PedEntityStruct* v247; // [esp+30h] [ebp-4h]
    VehicleEntityMaster* v246; // [esp+2Ch] [ebp-8h]
    struct VehicleEntityMaster* v90; // ebx
    struct VehicleEntityMaster* pOccupyingVehicle; // esi
    int16_t v12; // ax
    int16_t v9; // ax
    PedEntityStruct* v55; // eax
    int16_t occupiedVehicleCount; // cx
    int16_t IsWithinAnyPlayerView; // ax
    int16_t v18; // bp

    v1 = 0;
    v246 = 0;
    v224 = 0;
    worldX = 0;
    worldY = 0;
    worldZ = 0;
    v247 = 0;
    pOccupyingVehicle = pRoad->pOccupyingVehicle;
    switch (pOccupyingVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        v224 = 0;
        v1 = -1;
        break;
    case HEADING_SOUTH:
        v224 = 0;
        v1 = 1;
        break;
    case HEADING_WEST:
        v224 = -1;
        v1 = 0;
        break;
    case HEADING_EAST:
        v224 = 1;
        v1 = 0;
        break;
    default:
        break;
    }
    result = 0;
    if (pRoad->masterEntityId > -1)
        TrafficTracker_CheckAndCleanDeadSegment(pRoad->segment_id);
    if (pOccupyingVehicle->damagePercent >= 100)
        pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
    Traffic_AdjustVehicleSpeedForPursuit(pRoad);
    switch (pRoad->scriptAiMode)
    {
    case AI_MODE_CRUISE:
        pRoad->evadeState = 0;
        Vehicle_ResetAttachedObjects(pRoad->pOccupyingVehicle);
        Traffic_EvictFarthestSegmentIfCloser(pRoad);
        pOccupyingVehicle->scriptSpawned = 1;
        pOccupyingVehicle->is_emergency_braking = 0;
        pOccupyingVehicle->is_handbrake_active = 0;
        if (pOccupyingVehicle->waterImmersionState == 9)
            pOccupyingVehicle->waterImmersionState = 0;
        while (!Vehicle_StepCloseDoor(pRoad->masterVehicleId))
            ;
        if (!pRoad->target_tile_x)
        {
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            pOccupyingVehicle->current_path_index = 1;
        }
        else
        {
            result = 1;
        }
        break;
    case POLICE_ROUTE_PREPARE_REMOVAL:
        if (!Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle))
        {
            RoadSegment_TeardownAndPurge(pRoad);
        }
        else if (g_ActiveProcessingSlotId < 0)
        {
            Vehicle_ResetAttachedObjects(pOccupyingVehicle);
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            pRoad->evadeState = 1;
            pRoad->scriptAiMode = POLICE_ROUTE_RETURN_WAIT;
            result = 1;
            Vehicle_InitializePoliceStationRoute(pRoad);
        }
        else
        {
            pOccupyingVehicle->is_emergency_braking = 1;
        }
        break;
    case POLICE_ROUTE_RETURN_WAIT:
        if (!Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle))
            RoadSegment_TeardownAndPurge(pRoad);
        else
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        break;
    case AI_MODE_DEPOT_INITIALIZE:
        if (pRoad->isDepotSpawnedVehicle != 1)
        {
            pRoad->scriptAiMode = POLICE_ROUTE_PREPARE_REMOVAL;
            break;
        }
        pRoad->activeWaypointIndex = pRoad->assignedRouteId;
        if (!Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle))
        {
            pOccupyingVehicle = pRoad->pOccupyingVehicle;
            if (!Collision_QuerySpatialGridNeighbors(
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_x,
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_y,
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_z,
                SPATIAL_TYPE_VEHICLE,
                -1))
            {
                pRoad->pathfind_origin_segment_id = pRoad->activeWaypointIndex;
                pRoad->lookaheadCeiling = 0;
                pRoad->pathPhaseIndex = 0;
                result = 1;
                pRoad->scriptAiMode = AI_MODE_CRUISE;
                pRoad->previousScriptAiMode = AI_MODE_CRUISE;
                pOccupyingVehicle->current_path_index = 1;
                worldX = (g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_x << 22) + 0x200000;
                worldY = (g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_y << 22) + 0x200000;
                worldZ = g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_z;
                pRoad->activeWaypointIndex = -1;
                worldZ = (worldZ << 22) + 0x3E0000;
                SetSpatialQueryMutexLockZero();
                Vehicle_WarpToTile(pOccupyingVehicle, worldX, worldY, worldZ);
            }
            else
            {
                SetSpatialQueryMutexLockZero();
            }
        }
        else if (g_ActiveProcessingSlotId < 0)
        {
            Vehicle_ResetAttachedObjects(pOccupyingVehicle);
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            pRoad->scriptAiMode = AI_MODE_DEPOT_WARP_TRACKING;
            pRoad->previousScriptAiMode = AI_MODE_DEPOT_WARP_TRACKING;
            result = 1;
            pOccupyingVehicle->is_emergency_braking = 0;
            Vehicle_InitializeDepotRoute(pRoad);
        }
        else
        {
            pOccupyingVehicle->is_emergency_braking = 1;
        }
        break;
    case POLICE_ROUTE_START_STATION:
        if (g_ActiveProcessingSlotId < 0)
        {
            Vehicle_ResetAttachedObjects(pOccupyingVehicle);
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            pRoad->scriptAiMode = POLICE_ROUTE_RETURN_WAIT;
            pRoad->previousScriptAiMode = POLICE_ROUTE_RETURN_WAIT;
            Vehicle_InitializePoliceStationRoute(pRoad);
        }
        else
        {
            pOccupyingVehicle->is_emergency_braking = 1;
        }
        break;
    case AI_MODE_DEPOT_WARP_TRACKING:
        pRoad->activeWaypointIndex = pRoad->assignedRouteId;
        if (!Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle))
        {
            pOccupyingVehicle = pRoad->pOccupyingVehicle;
            if (!Collision_QuerySpatialGridNeighbors(
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_x,
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_y,
                g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_z,
                SPATIAL_TYPE_VEHICLE,
                -1))
            {
                worldX = (g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_x << 22) + 0x200000;
                worldY = (g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_y << 22) + 0x200000;
                worldZ = (g_NavigationWaypointGrid[pRoad->activeWaypointIndex][0].tile_z << 22) + 0x3E0000;
                SetSpatialQueryMutexLockZero();
                v9 = Vehicle_WarpToTile(pOccupyingVehicle, worldX, worldY, worldZ);
                if (v9 == 0)
                {
                    pRoad->target_tile_x = 1;
                }
                else if (v9 == 1)
                {
                    pRoad->target_tile_x = 1;
                }
                else if (v9 == 2)
                {
                    pOccupyingVehicle->physics_state.groundZ = pOccupyingVehicle->physics_state.worldZ;
                    pRoad->target_tile_x = 0;
                }
            }
            else
            {
                SetSpatialQueryMutexLockZero();
            }
        }
        if (!pRoad->target_tile_x)
        {
            pOccupyingVehicle->physics_state.groundZ = pOccupyingVehicle->physics_state.worldZ;
            pRoad->scriptAiMode = AI_MODE_CRUISE;
            pRoad->pathfind_origin_segment_id = pRoad->activeWaypointIndex;
            pRoad->previousScriptAiMode = AI_MODE_CRUISE;
            pRoad->activeWaypointIndex = -1;
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            result = 1;
            pOccupyingVehicle->current_path_index = 1;
        }
        else
        {
            result = 1;
        }
        break;
    case AI_MODE_TRAFFIC_LIGHT_WAIT:
        UpdateVehicleTrafficLightAI(pRoad, pOccupyingVehicle);
        v12 = abs(g_CurrentVehicleTileX - pRoad->tile.x) + abs(g_CurrentVehicleTileY - pRoad->tile.y);
        if (pRoad->target_tile_x && (pOccupyingVehicle->currentVelocitySigned > 3 || v12 >= 4))
            { result = 1; break; }
        pRoad->scriptAiMode = AI_MODE_TRAFFIC_LIGHT_RESUME;
        pRoad->lookaheadCeiling = 0;
        pRoad->pathPhaseIndex = 0;
        break;
    case AI_MODE_TRAFFIC_LIGHT_RESUME:
        if (!pOccupyingVehicle->steering_correction_rate)
        {
            if (pRoad->isDepotSpawnedVehicle == 1)
                pRoad->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            else
                pRoad->scriptAiMode = POLICE_ROUTE_PREPARE_REMOVAL;
        }
        break;
    case AI_MODE_IDLE_NOOP_50:
    case AI_MODE_IDLE_NOOP_51:
    case AI_MODE_IDLE_NOOP_199:
        break;
    case AI_MODE_COMMAND_EXIT_VEHICLE:
        v13 = pRoad->pOccupyingVehicle;
        v13->current_applied_force = 0;
        v13->currentVelocitySigned = 0;
        v13->is_handbrake_active = 1;
        currentDriverEntityHandle = v13->currentDriverEntityHandle;
        if (currentDriverEntityHandle == -1)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        }
        else
        {
            pRoad->masterEntityId = currentDriverEntityHandle;
            v15 = Pedestrian_GetFromId(v13->currentDriverEntityHandle);
            v15->healthPercent = 100;
            v15->ownedVehicleId = pRoad->masterVehicleId;
            Vehicle_ProcessOccupantExit(pRoad->masterVehicleId);
            pRoad->is_occupant_transitioning = 1;
            pRoad->scriptAiMode = AI_MODE_DEPLOY_CREW_ON_FOOT;
        }
        break;
    case AI_MODE_DEPLOY_CREW_ON_FOOT:
        v16 = Pedestrian_GetFromId(pRoad->masterEntityId);
        Audio_PlayLocalizedAmbientSfx(v16->physics.worldX, v16->physics.worldY, v16->physics.worldZ, 18, v16->entity_id);
        v18 = Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle);
        if (v16->activeState > PED_STATE_INACTIVE)
            IsWithinAnyPlayerView = Pedestrian_IsWithinSimulationRange(v16);
        else
            IsWithinAnyPlayerView = v18;
        if ((v16->activeState == PED_STATE_INACTIVE || v16->activeState >= PED_STATE_EXITING_VEHICLE)
            && v16->activeState != PED_STATE_IDLE_STAND_WAIT)
        {
            if (v18 || IsWithinAnyPlayerView)
                break;
            v225 = (pOccupyingVehicle->door_rpy + 20) * g_SineTable[((pOccupyingVehicle->physics_state.angle + 256) & 0x3FF)] + pOccupyingVehicle->door_rpx * g_SineTable[(pOccupyingVehicle->physics_state.angle & 0x3FF)] + pOccupyingVehicle->physics_state.worldX;
            v21 = (pOccupyingVehicle->door_rpy + 20) * g_SineTable[((pOccupyingVehicle->physics_state.angle + 256) & 0x3FF) + 256] + pOccupyingVehicle->door_rpx * g_SineTable[(pOccupyingVehicle->physics_state.angle & 0x3FF) + 256] + pOccupyingVehicle->physics_state.worldY;
            if (v16->activeState == PED_STATE_INACTIVE)
            {
                Pedestrian_SpawnFromVehicle(
                    v225,
                    v21,
                    pOccupyingVehicle->physics_state.worldZ,
                    0,
                    0,
                    98,
                    pOccupyingVehicle->currentDriverEntityHandle,
                    pOccupyingVehicle->vehicle_id);
                while (!Vehicle_StepCloseDoor(pRoad->masterVehicleId))
                    ;
                pOccupyingVehicle->is_law_enforcement_lockable = 0;
            }
            else
            {
                v16->activeState = PED_STATE_IDLE_STAND_WAIT;
                Collision_UnregisterObjectFromGrid(v16, &v16->physics);
                v16->physics.worldX = v225;
                v16->physics.worldY = v21;
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_PED,
                    v16->entity_id,
                    v16,
                    &v16->physics,
                    v16->physics.worldX,
                    v21);
                pOccupyingVehicle->is_law_enforcement_lockable = 0;
                while (!Vehicle_StepCloseDoor(pRoad->masterVehicleId))
                    ;
            }
            pRoad->scriptAiMode = pRoad->previousScriptAiMode;
            v16->hasArrivedAtWaypoint = 1;
            pRoad->occupantCount = 4;
            v16->movementSpeed = 0;
            v16->targetTileX = 0;
            v16->targetTileY = 0;
            v16->likelyFactionId = 1;
            v16->paletteId = 0;
            PhysicsState_SetPaletteId(&v16->physics, 0);
            v16->ownedVehicleId = pRoad->masterVehicleId;
        }
        else
        {
            pRoad->scriptAiMode = pRoad->previousScriptAiMode;
            v16->likelyFactionId = 1;
            v16->paletteId = 0;
            PhysicsState_SetPaletteId(&v16->physics, 0);
            v16->targetTileX = 0;
            v16->targetTileY = 0;
            v16->hasArrivedAtWaypoint = 1;
            v16->movementSpeed = 0;
            pRoad->occupantCount = 4;
        }
        break;
    case AI_MODE_ROADBLOCK_STANDBY:
        destZa = pRoad->pOccupyingVehicle;
        voiceAudioStateId = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (voiceAudioStateId < 0)
            break;
        AudioState = Radio_GetAudioState(voiceAudioStateId);
        if (!AudioState)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        if (pRoad->masterEntityId != -1)
        {
            v26 = Pedestrian_GetFromId(pRoad->masterEntityId);
            if (Player_GetWantedLevelByPedHandle(AudioState->incidentSourceId) != 4)
                Pedestrian_SetWeaponType(v26->entity_id, 1);
            else
                Pedestrian_SetWeaponType(v26->entity_id, 2);
            if (!v26->healthPercent)
            {
                v28 = pRoad->pOccupyingVehicle;
                pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                Pedestrian_GetFromId(pRoad->masterEntityId)->isPlayerControlled = 0;
                v28->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                break;
            }
            switch (AudioState->eventSourceClass)
            {
            case 0:
                v29 = Vehicle_GetFromId(AudioState->targetVehicleId);
                v31 = Fixed_Max(abs((destZa->physics_state.worldX - v29->physics_state.worldX) >> 22),
                    abs((destZa->physics_state.worldY - v29->physics_state.worldY) >> 22));
                pRoad->distance_cache = v31;
                if (v29->currentVelocitySigned)
                {
                    v26->spriteRemap = 32;
                    v26->ai_role = PED_AI_ROLE_STATIONARY;
                    v26->driverActionMode = ACTION_MODE_NORMAL;
                    if (pRoad->distance_cache < 6)
                        v26->ownerEntityHandle = AudioState->incidentSourceId;
                    else
                        v26->ownerEntityHandle = -1;
                    break;
                }
                if ((uint8_t)v31 >= 6)
                    break;
                Audio_PlayLocalizedAmbientSfx(v26->physics.worldX, v26->physics.worldY, v26->physics.worldZ, 19, v26->entity_id);
                v49 = 0;
                pRoad->previousScriptAiMode = AI_MODE_ROADBLOCK_STANDBY;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                for (occupiedVehicleCount = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount;
                     occupiedVehicleCount > v49; ++v49)
                {
                    if (Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] == pRoad->masterVehicleId)
                    {
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[occupiedVehicleCount - 1];
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount - 1] = -1;
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount--;
                        break;
                    }
                }
                FarthestChasingUnit = Pursuit_FindFarthestChasingUnit(pRoad->associatedPursuitTrackerId);
                if (FarthestChasingUnit > -1)
                {
                    TrafficTracker_RemoveRoadSegment(Game_GetRoadSegment(FarthestChasingUnit));
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].tracked_road_segments[g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count] = pRoad->segment_id;
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count++;
                }
                break;
            case 1:
                v39 = Pedestrian_GetFromId(AudioState->incidentSourceId);
                v42 = Fixed_Max(abs((destZa->physics_state.worldY - v39->physics.worldY) >> 22),
                    abs((destZa->physics_state.worldX - v39->physics.worldX) >> 22));
                pRoad->distance_cache = v42;
                if ((uint8_t)v42 >= 6)
                    break;
                pRoad->previousScriptAiMode = AI_MODE_ROADBLOCK_STANDBY;
                v49 = 0;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                for (occupiedVehicleCount = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount;
                     occupiedVehicleCount > v49; ++v49)
                {
                    if (Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] == pRoad->masterVehicleId)
                    {
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[occupiedVehicleCount - 1];
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount - 1] = -1;
                        Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount--;
                        break;
                    }
                }
                FarthestChasingUnit = Pursuit_FindFarthestChasingUnit(pRoad->associatedPursuitTrackerId);
                if (FarthestChasingUnit > -1)
                {
                    TrafficTracker_RemoveRoadSegment(Game_GetRoadSegment(FarthestChasingUnit));
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].tracked_road_segments[g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count] = pRoad->segment_id;
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count++;
                }
                break;
            }
        }
        else
        {
            pRoad->previousScriptAiMode = AI_MODE_ROADBLOCK_STANDBY;
            v49 = 0;
            pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
            for (occupiedVehicleCount = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount;
                 occupiedVehicleCount > v49; ++v49)
            {
                if (Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] == pRoad->masterVehicleId)
                {
                    Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[v49] = Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->connected_lanes[occupiedVehicleCount - 1];
                    Traffic_GetJunctionRecordInline(pRoad->trackedJunctionPoolIdx)->occupiedVehicleCount--;
                    break;
                }
            }
            FarthestChasingUnit = Pursuit_FindFarthestChasingUnit(pRoad->associatedPursuitTrackerId);
            if (FarthestChasingUnit > -1)
            {
                TrafficTracker_RemoveRoadSegment(Game_GetRoadSegment(FarthestChasingUnit));
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].tracked_road_segments[g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count] = pRoad->segment_id;
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].active_segment_count++;
            }
        }
        break;
    case AI_MODE_REBOARD_REQUEST:
        v54 = pRoad->masterEntityId;
        if (v54 == -1)
        {
            pRoad->is_occupant_transitioning = 0;
            pRoad->scriptAiMode = pRoad->previousScriptAiMode;
        }
        else
        {
            v55 = Pedestrian_GetFromId(v54);
            if (v55->globalObjectsPoolIndex < 0)
            {
                if (v55->activeState)
                {
                    v55->hasArrivedAtWaypoint = 0;
                    v55->activeState = PED_STATE_WALK_3;
                    v55->isActivelyFiring = 0;
                    v55->spriteRemap = 40;
                    Pedestrian_SendToVehiclePassengerDoor(v55, pRoad->masterVehicleId);
                }
                pRoad->scriptAiMode = AI_MODE_REBOARD_WAIT;
            }
        }
        break;
    case AI_MODE_REBOARD_WAIT:
        v56 = pRoad->masterEntityId;
        if (v56 == -1)
        {
            pRoad->is_occupant_transitioning = 0;
            pRoad->scriptAiMode = pRoad->previousScriptAiMode;
        }
        else
        {
            v57 = Pedestrian_GetFromId(v56);
            v58 = v57;
            if (v57->globalObjectsPoolIndex < 0)
            {
                if (!v57->activeState)
                {
                    pRoad->is_occupant_transitioning = 0;
                    v57->targetVehicleHandle = pRoad->pOccupyingVehicle->vehicle_id;
                    pRoad->masterEntityId = -1;
                    pRoad->scriptAiMode = pRoad->previousScriptAiMode;
                }
                else
                {
                    v59 = Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle);
                    IsWithinSimulationRange = Pedestrian_IsWithinSimulationRange(v58);
                    if (!v59 && !IsWithinSimulationRange)
                    {
                        v61 = pRoad->pOccupyingVehicle;
                        v61->scriptSpawned = 1;
                        pRoad->pOccupyingVehicle->currentDriverEntityHandle = v58->entity_id;
                        Ped_DeactivatePoolEntry(v58->entity_id);
                        v58->targetVehicleHandle = pRoad->pOccupyingVehicle->vehicle_id;
                        v58->ai_role = PED_AI_ROLE_DRIVER;
                        v58->spriteRemap = 38;
                        pRoad->is_occupant_transitioning = 0;
                        pRoad->masterEntityId = -1;
                        pRoad->scriptAiMode = pRoad->previousScriptAiMode;
                        while (!Vehicle_StepCloseDoor(pRoad->masterVehicleId))
                            ;
                        v61->is_law_enforcement_lockable = 0;
                    }
                }
            }
        }
        break;
    case AI_MODE_ASYNC_PATHFIND_START:
        v62 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v62 < 0)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v63 = Radio_GetAudioState(v62);
        if (!v63)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        pRoad->pOccupyingVehicle->is_emergency_braking = 0;
        isChannelActive = v63->isChannelActive;
        if (isChannelActive == 3 || isChannelActive == 5)
        {
            result = 1;
            pRoad->scriptAiMode = AI_MODE_EMERGENCY_HALT;
            break;
        }
        Vehicle_IfModel37_SetChildAttachment1(pOccupyingVehicle);
        if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId != -1)
        {
            pRoad->pOccupyingVehicle->is_emergency_braking = 0;
            pRoad->evadeState = 1;
            pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pathfind_origin_segment_id = pRoad->pathfind_origin_segment_id;
            /* TU-state: these three waypoint checks are written as nested ifs (identical code); keeps Route_ParseData exact */
            if (pathfind_origin_segment_id >= 50)
            {
                if (pRoad->activeWaypointIndex < 0)
                    pRoad->activeWaypointIndex = pathfind_origin_segment_id;
            }
            pRoad->target_tile_x = pOccupyingVehicle->physics_state.worldX >> 22;
            pRoad->target_tile_y = pOccupyingVehicle->physics_state.worldY >> 22;
            pRoad->target_tile_z = pOccupyingVehicle->physics_state.worldZ >> 22;
            break;
        }
        v66 = (uint8_t)(pOccupyingVehicle->physics_state.worldX >> 22);
        worldY = (uint8_t)(pOccupyingVehicle->physics_state.worldY >> 22);
        worldZ = (uint8_t)(pOccupyingVehicle->physics_state.worldZ >> 22);
        y = pRoad->tile.y;
        x = pRoad->tile.x;
        z = pRoad->tile.z;
        if (pRoad->distance_cache < 0xFu || !g_WorldGridTileMapArray[z & 0xF][y][x] || pRoad->evadeState)
        {
            v71 = pRoad->pathfind_origin_segment_id;
            if (v71 >= 50)
            {
                if (pRoad->activeWaypointIndex < 0)
                    pRoad->activeWaypointIndex = v71;
            }
            v72 = pRoad->pOccupyingVehicle;
            pRoad->pathfind_origin_segment_id = pRoad->segment_id;
            v72->is_emergency_braking = 0;
            pRoad->target_tile_x = v66;
            pRoad->target_tile_y = worldY;
            pRoad->target_tile_z = worldZ;
            pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->previousScriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->evadeState = 1;
            { result = 1; break; }
        }
        if ((g_WorldGridTileMapArray[worldZ][worldY][v66] & 0xF) != 0
            && (g_WorldGridTileMapArray[z][y][x] & 0xF) != 0)
        {
            if (g_ActiveProcessingSlotId < 0)
            {
                v69 = pRoad->pathfind_origin_segment_id;
                if (v69 >= 50)
                {
                    if (pRoad->activeWaypointIndex < 0)
                        pRoad->activeWaypointIndex = v69;
                }
                pRoad->pathfind_origin_segment_id = pRoad->segment_id;
                pRoad->async_search_ticks = 0;
                pOccupyingVehicle->current_path_index = 1;
                pOccupyingVehicle->is_emergency_braking = 1;
                G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                    v66,
                    worldY,
                    worldZ,
                    x,
                    y,
                    z,
                    3u,
                    pRoad->pathfind_origin_segment_id);
                if (G_LastPathfindRecallStatus == 1)
                {
                    pRoad->scriptAiMode = AI_MODE_VISUAL_CHASE_LOOKAHEAD;
                    pRoad->previousScriptAiMode = AI_MODE_VISUAL_CHASE_LOOKAHEAD;
                    pOccupyingVehicle->is_emergency_braking = 0;
                    pOccupyingVehicle->is_handbrake_active = 0;
                    pRoad->lookaheadCeiling = 0;
                    pRoad->pathPhaseIndex = 0;
                    { result = 1; break; }
                }
                if (G_LastPathfindRecallStatus == 3)
                {
                    pRoad->scriptAiMode = AI_MODE_ASYNC_PATHFIND_WAIT;
                    pRoad->previousScriptAiMode = AI_MODE_ASYNC_PATHFIND_WAIT;
                }
            }
            else
            {
                currentVelocitySigned = pOccupyingVehicle->currentVelocitySigned;
                if (currentVelocitySigned > 0)
                {
                    pOccupyingVehicle->currentVelocitySigned = currentVelocitySigned - 1;
                    pOccupyingVehicle->current_applied_force = 0;
                }
            }
        }
        else
        {
            pRoad->scriptAiMode = AI_MODE_DEACTIVATED;
        }
        break;
    case AI_MODE_ASYNC_PATHFIND_WAIT:
        v73 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v73 < 0)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v74 = Radio_GetAudioState(v73);
        if (!v74)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v75 = v74->isChannelActive;
        if (v75 == 3 || v75 == 5)
        {
            result = 1;
            pRoad->scriptAiMode = AI_MODE_EMERGENCY_HALT;
            break;
        }
        else
        {
            if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId != -1)
            {
                pRoad->evadeState = 1;
                pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
                pRoad->target_tile_x = pOccupyingVehicle->physics_state.worldX >> 22;
                pRoad->target_tile_y = pOccupyingVehicle->physics_state.worldY >> 22;
                pRoad->target_tile_z = pOccupyingVehicle->physics_state.worldZ >> 22;
                { result = 1; break; }
            }
            if (pRoad->segment_id != g_ActiveProcessingSlotId)
            {
                pRoad->scriptAiMode = AI_MODE_VISUAL_CHASE_LOOKAHEAD;
                pRoad->previousScriptAiMode = AI_MODE_VISUAL_CHASE_LOOKAHEAD;
                { result = 1; break; }
            }
        }
        break;
    case AI_MODE_VISUAL_CHASE_LOOKAHEAD:
        v76 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v76 < 0)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v77 = Radio_GetAudioState(v76);
        if (!v77)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v79 = v77->isChannelActive;
        if (v79 == 3 || v79 == 5)
        {
            result = 1;
            pRoad->scriptAiMode = AI_MODE_EMERGENCY_HALT;
            break;
        }
        Pursuit_UpdateUnitVisualLock(pRoad);
        UpdateVehicleTrafficLightAI(pRoad, pOccupyingVehicle);
        if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId != -1)
        {
            pRoad->evadeState = 1;
            pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->target_tile_x = pOccupyingVehicle->physics_state.worldX >> 22;
            pRoad->target_tile_y = pOccupyingVehicle->physics_state.worldY >> 22;
            pRoad->target_tile_z = pOccupyingVehicle->physics_state.worldZ >> 22;
            { result = 1; break; }
        }
        if (!pRoad->target_tile_x)
        {
            pRoad->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            break;
        }
        if (pRoad->distance_cache < 0xFu)
        {
            worldX = pOccupyingVehicle->physics_state.worldX >> 22;
            worldY = pOccupyingVehicle->physics_state.worldY >> 22;
            worldZ = pOccupyingVehicle->physics_state.worldZ >> 22;
            switch (v77->eventSourceClass)
            {
            case 0:
                Vehicle_GetFromId(v77->targetVehicleId);
                break;
            case 1:
                Pedestrian_GetFromId(v77->incidentSourceId);
                break;
            case 2:
                Train_Vehicle_GetTrackingFromTrain(v77->targetTrainId);
                break;
            }
            pRoad->target_tile_x = worldX;
            pRoad->target_tile_y = worldY;
            pRoad->target_tile_z = worldZ;
            pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->previousScriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->evadeState = 1;
            if (pRoad->is_occupant_transitioning == 1)
                pRoad->is_occupant_transitioning = 0;
        }
        { result = 1; break; }
    case AI_MODE_CLOSE_PROXIMITY_INTERCEPT:
        v81 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v81 < 0)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v82 = Radio_GetAudioState(v81);
        if (!v82)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v83 = v82->isChannelActive;
        if (v83 == 3 || v83 == 5)
        {
            pRoad->scriptAiMode = AI_MODE_EMERGENCY_HALT;
            break;
        }
        UpdateVehicleTrafficLightAI(pRoad, pOccupyingVehicle);
        if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId == -1)
        {
            g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId = pRoad->segment_id;
            g_PursuitTrackers[pRoad->associatedPursuitTrackerId].lostSightTimer = 0;
        }
        else if (pRoad->segment_id == g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId)
        {
            Pursuit_UpdateUnitVisualLock(pRoad);
            Roadblock_UpdatePlayerInterceptLookahead(pRoad);
        }
        if (pRoad->distance_cache <= 4u)
            pRoad->scriptAiMode = AI_MODE_INTERCEPT_HALTED_TARGET;
        else
            pRoad->evadeState = 1;
        if ((g_WorldGridTileMapArray[pOccupyingVehicle->physics_state.worldZ >> 22][pOccupyingVehicle->physics_state.worldY >> 22][pOccupyingVehicle->physics_state.worldX >> 22]
            & 0xF) == 0
            && !Vehicle_IsWithinAnyPlayerView(pOccupyingVehicle))
        {
            Vehicle_SanitizeOffScreenTransform(pOccupyingVehicle);
        }
        { result = 1; break; }
    case AI_MODE_COP_RETURN_TO_VEH_WAIT:
        if (Pedestrian_GetFromId(pRoad->masterEntityId)->activeState == PED_STATE_INACTIVE)
        {
            pRoad->is_occupant_transitioning = 0;
            pRoad->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            pRoad->masterEntityId = -1;
        }
        break;
    case AI_MODE_INTERCEPT_HALTED_TARGET:
        UpdateVehicleTrafficLightAI(pRoad, pOccupyingVehicle);
        v87 = pRoad->associatedPursuitTrackerId;
        pRoad->evadeState = 3;
        v88 = g_PursuitTrackers[v87].voiceAudioStateId;
        if (v88 < 0)
            break;
        v89 = Radio_GetAudioState(v88);
        if (!v89)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v90 = pRoad->pOccupyingVehicle;
        if ((g_WorldGridTileMapArray[v90->physics_state.worldZ >> 22][v90->physics_state.worldY >> 22][v90->physics_state.worldX >> 22]
            & 0xF) == 0
            && !Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle))
        {
            Vehicle_SanitizeOffScreenTransform(v90);
        }
        switch (v89->eventSourceClass)
        {
        case 0:
            v92 = Vehicle_GetFromId(v89->targetVehicleId);
            if (v90->currentVelocitySigned
                || v92->currentVelocitySigned
                || ((v90->physics_state.worldZ ^ v92->physics_state.worldZ) & 0xFFC00000) != 0)
            {
                if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId == pRoad->segment_id)
                {
                    Pursuit_UpdateUnitVisualLock(pRoad);
                    Roadblock_UpdatePlayerInterceptLookahead(pRoad);
                }
                distance_cache = pRoad->distance_cache;
                if (distance_cache > 4u)
                {
                    pRoad->evadeState = 1;
                    pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
                }
                else if (distance_cache <= 2u && v92->currentVelocitySigned <= 3)
                {
                    pRoad->scriptAiMode = AI_MODE_ARREST_ENGAGED;
                }
                else
                {
                    pRoad->evadeState = 3;
                }
            }
            else
            {
                pRoad->scriptAiMode = AI_MODE_COMMAND_EXIT_VEHICLE;
                pRoad->previousScriptAiMode = AI_MODE_TACTICAL_SHOOTOUT;
            }
            break;
        case 1:
            pRoad->scriptAiMode = AI_MODE_ARREST_ENGAGED;
            pRoad->evadeState = 1;
            break;
        }
        { result = 1; break; }
    case AI_MODE_ARREST_ENGAGED:
        if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId < 0)
            break;
        Pursuit_UpdateUnitVisualLock(pRoad);
        result = 1;
        v95 = Radio_GetAudioState(g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId);
        if (!v95)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        switch (v95->eventSourceClass)
        {
        case 0:
            v246 = Vehicle_GetFromId(v95->targetVehicleId);
            worldX = v246->physics_state.worldX >> 22;
            worldY = v246->physics_state.worldY >> 22;
            worldZ = v246->physics_state.worldZ >> 22;
            pRoad->incident_snapshot_speed = v246->currentVelocitySigned;
            if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId == pRoad->segment_id)
                Roadblock_UpdatePlayerInterceptLookahead(pRoad);
            break;
        case 1:
            v247 = Pedestrian_GetFromId(v95->incidentSourceId);
            worldX = v247->physics.worldX >> 22;
            worldY = v247->physics.worldY >> 22;
            worldZ = v247->physics.worldZ >> 22;
            pRoad->incident_snapshot_speed = v247->movementSpeed;
            break;
        case 2:
            v247 = Pedestrian_GetFromId(v95->incidentSourceId);
            TrackingFromTrain = Train_Vehicle_GetTrackingFromTrain(v95->targetTrainId);
            worldX = TrackingFromTrain->world_pos_x >> 22;
            worldY = TrackingFromTrain->world_pos_y >> 22;
            worldZ = TrackingFromTrain->world_pos_z_delta >> 22;
            pRoad->incident_snapshot_speed = TrackingFromTrain->current_speed;
            break;
        }
        v101 = Fixed_Max(abs(v224 - pRoad->tile.x + g_CurrentVehicleTileX), abs(v1 - pRoad->tile.y + g_CurrentVehicleTileY));
        if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][v1 + g_CurrentVehicleTileY][v224 + g_CurrentVehicleTileX] & 0xF) == 0)
            v101 = 0;
        v104 = pRoad->distance_cache;
        if ((v104 > 2u || v104 >= v101 && pOccupyingVehicle->currentVelocitySigned > 3) && v104 > 2u
            && (v104 > 6u || v95->eventSourceClass != 1))
        {
            pRoad->target_tile_x = worldX;
            pRoad->target_tile_y = worldY;
            pRoad->target_tile_z = worldZ;
            pRoad->evadeState = 1;
            pOccupyingVehicle->is_emergency_braking = 0;
            if (pRoad->is_occupant_transitioning == 1)
                pRoad->is_occupant_transitioning = 0;
            pRoad->previousScriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            pRoad->scriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            break;
        }
        switch (v95->eventSourceClass)
        {
        case 0:
            if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].focalSegmentId == pRoad->segment_id
                && pOccupyingVehicle->currentVelocitySigned <= 3
                && v246->currentVelocitySigned <= 3)
            {
                pRoad->isYieldLockActive = 1;
                v106 = pRoad->pOccupyingVehicle->currentDriverEntityHandle;
                pRoad->masterEntityId = v106;
                pRoad->is_occupant_transitioning = 1;
                pRoad->scriptAiMode = AI_MODE_COMMAND_EXIT_VEHICLE;
                pRoad->previousScriptAiMode = AI_MODE_TACTICAL_SHOOTOUT;
                if (v106 < 0)
                    pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                else
                    Pedestrian_GetFromId(v106)->healthPercent = 100;
            }
            break;
        case 1:
            if (((v247->physics.worldZ ^ pOccupyingVehicle->physics_state.worldZ) & 0xFFC00000) == 0)
            {
                pRoad->isYieldLockActive = 1;
                pOccupyingVehicle->is_emergency_braking = 1;
                pOccupyingVehicle->is_handbrake_active = 1;
            }
            if (pOccupyingVehicle->currentVelocitySigned <= 3)
            {
                pRoad->is_occupant_transitioning = 1;
                v108 = pRoad->pOccupyingVehicle->currentDriverEntityHandle;
                pRoad->scriptAiMode = AI_MODE_COMMAND_EXIT_VEHICLE;
                pRoad->previousScriptAiMode = AI_MODE_TACTICAL_SHOOTOUT;
                pRoad->masterEntityId = v108;
                if (v108 < 0)
                    pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                else
                    Pedestrian_GetFromId(v108)->healthPercent = 100;
            }
            break;
        }
        v109 = v95->isChannelActive;
        if (v109 != 3 && v109 != 5)
        {
            if (pOccupyingVehicle->currentVelocitySigned <= 3
                && (char)pRoad->incident_snapshot_speed <= 2
                && !pRoad->recoveryPhaseIndex)
            {
                pOccupyingVehicle->is_handbrake_active = 1;
                pRoad->masterEntityId = pRoad->pOccupyingVehicle->currentDriverEntityHandle;
                pRoad->is_occupant_transitioning = 1;
                pRoad->scriptAiMode = AI_MODE_COMMAND_EXIT_VEHICLE;
                pRoad->previousScriptAiMode = AI_MODE_TACTICAL_SHOOTOUT;
            }
        }
        else
        {
            pRoad->scriptAiMode = AI_MODE_EMERGENCY_HALT;
        }
        break;
    case AI_MODE_TACTICAL_SHOOTOUT:
        v110 = Pedestrian_GetFromId(pRoad->masterEntityId);
        v111 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v111 < 0)
            break;
        v113 = Radio_GetAudioState(v111);
        if (!v113)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        switch (v113->eventSourceClass)
        {
        case 0:
            v246 = Vehicle_GetFromId(v113->targetVehicleId);
            v115 = v110->activeState;
            if (v115 && v115 < 17 || v115 == 136)
            {
                v110->spriteRemap = 55;
                v110->ownerEntityHandle = v113->incidentSourceId;
                v110->burstCooldownTimer = 0;
                v110->movementSpeed = 0;
                v110->ai_role = PED_AI_ROLE_STATIONARY;
                v110->driverActionMode = ACTION_MODE_NORMAL;
                v110->combatState = PED_BEHAVIOR_COMBAT_READY;
                Pedestrian_SetWeaponType(v110->entity_id, 1);
                if (v110->combatState != PED_BEHAVIOR_COMBAT_ATTACK_WAIT)
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                v110->targetTileX = 0;
            }
            break;
        case 1:
            v116 = Pedestrian_GetFromId(v113->incidentSourceId);
            if (!g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled)
            {
                v110->activeState = PED_STATE_WALK_3;
                v110->spriteRemap = 33;
                v110->sourceX = 0;
                v110->sourceY = 0;
                v110->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                v110->driverActionMode = ACTION_MODE_NORMAL;
                v110->combatState = COMBAT_STATE_NONE;
                v110->ownerEntityHandle = v116->entity_id;
                v110->hasArrivedAtWaypoint = 0;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_TACTICAL_APPROACH;
                pRoad->suspectProximityTimer = 0;
            }
            else
            {
                activeState = v110->activeState;
                if (activeState && activeState < 17 || activeState == 136)
                {
                    v110->spriteRemap = 32;
                    v110->ownerEntityHandle = v113->incidentSourceId;
                    v110->movementSpeed = 0;
                    v110->ai_role = PED_AI_ROLE_STATIONARY;
                    v110->combatState = PED_BEHAVIOR_COMBAT_READY;
                    v110->driverActionMode = ACTION_MODE_NORMAL;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                    Pedestrian_SetWeaponType(v110->entity_id, 1);
                }
            }
            break;
        }
        if (pRoad->scriptAiMode != AI_MODE_TACTICAL_SHOOTOUT)
            break;
        if (v113->isChannelActive == 4)
        {
            v110->spriteRemap = 40;
            Pedestrian_SendToVehiclePassengerDoor(v110, pRoad->masterVehicleId);
            pRoad->scriptAiMode = AI_MODE_COP_RETURN_TO_VEH_WAIT;
            break;
        }
        if (pRoad->distance_cache > 6u && v246->currentVelocitySigned >= 3)
        {
            v110->activeState = PED_STATE_WALK_3;
            v110->spriteRemap = 40;
            Pedestrian_SendToVehiclePassengerDoor(v110, pRoad->masterVehicleId);
            v110->movementSpeed = 4;
            pRoad->scriptAiMode = AI_MODE_REBOARD_REQUEST;
            pRoad->previousScriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
        }
        break;
    case AI_MODE_ON_FOOT_COMBAT:
        v118 = Pedestrian_GetFromId(pRoad->masterEntityId);
        v119 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v119 < 0)
            break;
        v226 = Radio_GetAudioState(v119);
        if (!v226)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        switch (v226->eventSourceClass)
        {
        case 0:
            v122 = Vehicle_GetFromId(v226->targetVehicleId);
            angle = v122->physics_state.angle;
            v228 = v122->door_rpx;
            v124 = v228 * g_SineTable[(angle & 0x3FF) + 256] + v122->physics_state.worldY;
            v118->targetTileX = v122->door_rpy * g_SineTable[(angle + 256) & 0x3FF] + v228 * g_SineTable[(angle & 0x3FF)] + v122->physics_state.worldX;
            v118->targetTileY = v122->door_rpy * g_SineTable[((v122->physics_state.angle + 256) & 0x3FF) + 256] + v124;
            if (v122->currentVelocitySigned <= 3 && v122->doors_locked != 1)
            {
                if (v122->attachedChildCount)
                {
                    pRoad->deployingPassengerIndex = 1;
                    v226->isChannelActive = 5;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                    break;
                }
                if (v118->ai_role != PED_AI_ROLE_COP_ARRESTING)
                    break;
                if (v226->incidentSourceId == -1)
                {
                    v122 = Vehicle_GetFromId(v226->targetVehicleId);
                    v226->incidentSourceId = v122->currentDriverEntityHandle;
                }
                if (v226->incidentSourceId == -1)
                    break;
                if (v122->car_vtype != V_MOTORCYCLE)
                {
                    worldX = (v122->door_rpy - 4) * g_SineTable[((v122->physics_state.angle + 256) & 0x3FF)] + v122->door_rpx * g_SineTable[(v122->physics_state.angle & 0x3FF)] + v122->physics_state.worldX;
                    v130 = (v122->door_rpy - 4) * g_SineTable[((v122->physics_state.angle + 256) & 0x3FF) + 256] + v122->door_rpx * g_SineTable[(v122->physics_state.angle & 0x3FF) + 256] + v122->physics_state.worldY;
                    v118->physics.angle = v122->physics_state.angle;
                    if (((v118->physics.worldX ^ worldX) & 0xFF800000) != 0
                        || ((v118->physics.worldY ^ v130) & 0xFF800000) != 0)
                    {
                        Collision_UnregisterObjectFromGrid(v118, &v118->physics);
                        SpatialGrid_RegisterObject(
                            SPATIAL_TYPE_PED,
                            v118->entity_id,
                            v118,
                            &v118->physics,
                            worldX,
                            v130);
                    }
                    v118->physics.worldX = worldX;
                    v118->physics.worldY = v130;
                }
                else
                {
                    v118->hasArrivedAtWaypoint = 1;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
                    v122->driverAIClass = VEHICLE_CONTROL_DIRECT;
                    v122->is_emergency_braking = 1;
                    v122->current_applied_force = 0;
                }
                v131 = Pedestrian_GetFromId(v226->incidentSourceId);
                v132 = v131->activeState;
                if ((v132 == PED_STATE_INACTIVE || v132 == PED_STATE_CONVERTIBLE_SEATED)
                    && v131->ai_role == PED_AI_ROLE_DRIVER
                    && v122->is_law_enforcement_lockable != 1)
                {
                    Audio_PlayLocalizedAmbientSfx(
                        v118->physics.worldX,
                        v118->physics.worldY,
                        v118->physics.worldZ,
                        21,
                        v118->entity_id);
                    v118->hasArrivedAtWaypoint = 0;
                    v118->activeState = PED_STATE_ENTER_CAR_DR_WAIT;
                    v118->passengerSlotEntityId = v131->entity_id;
                    pRoad->scriptAiMode = AI_MODE_EXECUTE_ARREST_BUST;
                    v122->driverAIClass = VEHICLE_CONTROL_DIRECT;
                    v122->currentVelocitySigned = 0;
                    v122->accelAccumulator = 0;
                    v122->is_emergency_braking = 1;
                    v122->current_applied_force = 0;
                    v122->is_law_enforcement_lockable = 1;
                    Vehicle_SetThrottleInput(v122->vehicle_id, 0);
                }
            }
            else
            {
                v133 = v118->activeState;
                if (v133 && v133 < 17 || v133 == 136)
                {
                    v118->targetTileX = 0;
                    v118->targetTileY = 0;
                    v118->movementSpeed = 0;
                    v118->ai_role = PED_AI_ROLE_STATIONARY;
                    v118->combatState = PED_BEHAVIOR_COMBAT_READY;
                    v118->spriteRemap = 32;
                    v118->driverActionMode = ACTION_MODE_NORMAL;
                    Pedestrian_SetWeaponType(v118->entity_id, 1);
                    v118->isActivelyFiring = 1;
                    v118->ownerEntityHandle = v226->incidentSourceId;
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].isFiringOnVehicle = 1;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_FIRE_ON_VEHICLE;
                }
            }
            break;
        case 1:
            v134 = Pedestrian_GetFromId(v226->incidentSourceId);
            if (v134->isActivelyFiring == 1 && v134->equipped_weapon_type)
            {
                v118->burstCooldownTimer = 100;
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled = 1;
            }
            if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled)
            {
                v118->spriteRemap = 31;
                v118->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                v118->driverActionMode = ACTION_MODE_NORMAL;
                v118->combatState = COMBAT_STATE_NONE;
                if (v134->ai_role == PED_AI_ROLE_ARRESTED)
                {
                    v118->burstCooldownTimer = 100;
                    v118->spriteRemap = 38;
                    v118->ai_role = PED_AI_ROLE_STATIONARY;
                    v118->combatState = PED_BEHAVIOR_COMBAT_READY;
                }
                Pedestrian_SetWeaponType(v118->entity_id, 1);
                v118->ownerEntityHandle = v226->incidentSourceId;
            }
            else
            {
                v118->spriteRemap = 33;
                v118->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                v118->driverActionMode = ACTION_MODE_NORMAL;
                v118->combatState = COMBAT_STATE_NONE;
                Pedestrian_SetWeaponType(v118->entity_id, 1);
                v118->ownerEntityHandle = v226->incidentSourceId;
                v118->isActivelyFiring = 0;
            }
            v118->sourceX = 0;
            v118->sourceY = 0;
            v118->passengerSlotEntityId = v134->entity_id;
            pRoad->scriptAiMode = AI_MODE_ON_FOOT_TACTICAL_APPROACH;
            pRoad->suspectProximityTimer = 0;
            v118->hasArrivedAtWaypoint = 0;
            break;
        }
        if (v226->isChannelActive == 4)
        {
            v118->spriteRemap = 40;
            Pedestrian_SendToVehiclePassengerDoor(v118, pRoad->masterVehicleId);
            v118->movementSpeed = 4;
            pRoad->scriptAiMode = AI_MODE_COP_RETURN_TO_VEH_WAIT;
        }
        break;
    case AI_MODE_EXECUTE_ARREST_BUST:
        g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled = 0;
        Pedestrian_GetFromId(pRoad->masterEntityId);
        v135 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v135 < 0)
            break;
        v137 = Radio_GetAudioState(v135);
        if (!v137)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v138 = Pedestrian_GetFromId(v137->incidentSourceId);
        v139 = Vehicle_GetFromId(v137->targetVehicleId);
        if (v139->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
            v139->driverAIClass = -1;
        v139->currentVelocitySigned = 0;
        v139->accelAccumulator = 0;
        v139->is_emergency_braking = 1;
        v139->current_applied_force = 0;
        Vehicle_SetThrottleInput(v139->vehicle_id, 0);
        if (v138->activeState == PED_STATE_STAND_UP_COOLDOWN)
        {
            Player_UpdateInteractionState(
                VINTERACTION_STATE_DRIVING,
                v138->targetVehicleHandle,
                VINTERACTION_STATE_ON_FOOT,
                v138->entity_id);
            v137->isChannelActive = 4;
            pRoad->scriptAiMode = AI_MODE_FELONY_BUSTED_TRIGGER;
        }
        hasArrivedAtWaypoint = v138->hasArrivedAtWaypoint;
        if (hasArrivedAtWaypoint > 1)
            v138->hasArrivedAtWaypoint = hasArrivedAtWaypoint - 1;
        break;
    case AI_MODE_ARREST_SECURE_SUSPECT:
        v141 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v141 < 0)
            break;
        v142 = Radio_GetAudioState(v141);
        if (!v142)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v143 = Pedestrian_GetFromId(pRoad->masterEntityId);
        v144 = Pedestrian_GetFromId(v142->incidentSourceId);
        v143->hasArrivedAtWaypoint = 1;
        if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].spike_strips_enabled == 1)
        {
            v142->isChannelActive = 6;
            v143->spriteRemap = 32;
            v143->ownerEntityHandle = v142->incidentSourceId;
            v143->movementSpeed = 0;
            v143->ai_role = PED_AI_ROLE_STATIONARY;
            v143->combatState = PED_BEHAVIOR_COMBAT_READY;
            v143->driverActionMode = ACTION_MODE_NORMAL;
            v143->isActivelyFiring = 1;
            Pedestrian_SetWeaponType(v143->entity_id, 1);
        }
        if (v144->ai_role == PED_AI_ROLE_UNKNOWN_5)
        {
            v144->isActivelyFiring = 0;
            break;
        }
        v145 = v144->activeState;
        if (v145 && v145 < 17 || v145 == 136 || v145 == 43)
        {
            v142->isChannelActive = 4;
            pRoad->scriptAiMode = AI_MODE_PASSENGER_STAGGER_DEPLOY;
            pRoad->deployingPassengerIndex = 4;
        }
        break;
    case AI_MODE_PASSENGER_STAGGER_DEPLOY:
        v146 = pRoad->masterEntityId;
        --pRoad->deployingPassengerIndex;
        v147 = Pedestrian_GetFromId(v146);
        v148 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v148 < 0)
            break;
        v149 = Radio_GetAudioState(v148);
        if (!v149)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        Pedestrian_GetFromId(v149->incidentSourceId);
        v147->targetTileX = 0;
        v147->targetTileY = 0;
        v147->movementSpeed = 0;
        if (pRoad->deployingPassengerIndex)
            break;
        v150 = pOccupyingVehicle->physics_state.angle;
        door_rpx = pOccupyingVehicle->door_rpx;
        v152 = door_rpx * g_SineTable[(v150 & 0x3FF) + 256] + pOccupyingVehicle->physics_state.worldY;
        v147->targetTileX = (pOccupyingVehicle->door_rpy + 30) * g_SineTable[(v150 + 256) & 0x3FF] + door_rpx * g_SineTable[v150 & 0x3FF] + pOccupyingVehicle->physics_state.worldX;
        v147->targetTileY = (pOccupyingVehicle->door_rpy + 30) * g_SineTable[((pOccupyingVehicle->physics_state.angle + 256) & 0x3FF) + 256] + v152;
        v147->activeState = PED_STATE_WALK_3;
        Pedestrian_RequestMovementToWaypoint(
            v147,
            v147->targetTileX,
            v147->targetTileY,
            (pOccupyingVehicle->physics_state.angle - 256) & 0x3FF,
            0);
        v147->movementSpeed = 4;
        pRoad->scriptAiMode = AI_MODE_PASSENGER_DEPLOY_WALK;
        break;
    case AI_MODE_PASSENGER_DEPLOY_WALK:
        Pedestrian_GetFromId(pRoad->masterEntityId);
        v153 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v153 < 0)
            break;
        v154 = Radio_GetAudioState(v153);
        if (!v154)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        Pedestrian_GetFromId(v154->incidentSourceId);
        v155 = pRoad->deployingPassengerIndex + 1;
        pRoad->deployingPassengerIndex = v155;
        if (v155 == 3)
            pRoad->scriptAiMode = AI_MODE_FELONY_BUSTED_TRIGGER;
        break;
    case AI_MODE_PASSENGER_DEPLOY_WAIT:
        if (Pedestrian_GetFromId(pRoad->masterEntityId)->activeState == PED_STATE_INACTIVE)
        {
            pRoad->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            Roadblock_UpdateEscapedUnits(pRoad);
        }
        break;
    case AI_MODE_FELONY_BUSTED_TRIGGER:
        v156 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v156 < 0)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        if (g_GamePlayerCount > 1)
        {
            v157 = Radio_GetAudioState(v156);
            if (!v157)
            {
                pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                break;
            }
            v158 = Pedestrian_GetFromId(v157->incidentSourceId);
            v158->healthPercent = 0;
            Audio_PlaySpatialSFX(v158->physics.worldX, v158->physics.worldY, v158->physics.worldZ, 33);
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        v159 = Radio_GetAudioState(v156);
        v160 = Pedestrian_GetFromId(pRoad->masterEntityId);
        if (v160->healthPercent <= 0 || (ownerEntityHandle = v160->ownerEntityHandle, ownerEntityHandle <= -1))
        {
            PedHandle = Player_GetPedHandle(0);
            v170 = Pedestrian_GetFromId(PedHandle);
            if (v170->ai_role == PED_AI_ROLE_ARRESTED)
                v170->ai_role = PED_AI_ROLE_WANDERER;
            v159->isChannelActive = 1;
        }
        else
        {
            v162 = Pedestrian_GetFromId(ownerEntityHandle);
            ai_role = v162->ai_role;
            if (ai_role != PED_AI_ROLE_DEAD
                && ai_role != PED_AI_ROLE_UNKNOWN_5
                && v162->healthPercent > 0
                && v162->globalObjectsPoolIndex <= 0)
            {
                pRoadSeg = ((RoadSegment* (*)(int32_t))Game_GetRoadSegment)(pRoad->segment_id); /* retail pushes movsx segment_id here */
                v165 = pRoadSeg;
                if (pRoadSeg->associatedPursuitTrackerId > -1)
                {
                    pRoadSeg->deployingPassengerIndex = 0;
                    v166 = g_PursuitTrackers[pRoadSeg->associatedPursuitTrackerId].voiceAudioStateId;
                    if (v166 >= 0)
                    {
                        v167 = Radio_GetAudioState(v166);
                        if (v167)
                        {
                            v168 = Pedestrian_GetFromId(v167->incidentSourceId);
                            if (v168->healthPercent > 0)
                            {
                                Road_TickMonitoredSegmentsGarbageCollector();
                                Roadblock_UpdateEscapedUnits(v165);
                                Player_ResetWantedLevelByPedHandle(v168->entity_id);
                                Player_ResetWantedPointsByPedHandle(v168->entity_id);
                            }
                        }
                    }
                }
                /* Retail pushes the road segment id as an extra argument (0044164B); the callee ignores it. */
                ((void (*)(int32_t, int32_t))Player_TriggerBustedSequence)(0, pRoad->segment_id);
                pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                break;
            }
        }
        pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        break;
    case AI_MODE_ON_FOOT_TACTICAL_APPROACH:
        v171 = Pedestrian_GetFromId(pRoad->masterEntityId);
        v172 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v172 < 0)
            break;
        v174 = Radio_GetAudioState(v172);
        if (!v174)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        switch (v174->eventSourceClass)
        {
        case 0:
            Audio_PlayLocalizedAmbientSfx(
                v171->physics.worldX,
                v171->physics.worldY,
                v171->physics.worldZ,
                19,
                v171->entity_id);
            Vehicle_GetFromId(v174->targetVehicleId);
            Pedestrian_GetFromId(v174->incidentSourceId);
            v171->spriteRemap = 39;
            v171->isActivelyFiring = 0;
            Pedestrian_SendToVehiclePassengerDoor(v171, v174->targetVehicleId);
            v171->activeState = PED_STATE_WALK_3;
            v171->movementSpeed = 4;
            pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
            g_PursuitTrackers[pRoad->associatedPursuitTrackerId].isFiringOnVehicle = 0;
            v171->hasArrivedAtWaypoint = 0;
            break;
        case 1:
            v177 = Pedestrian_GetFromId(v174->incidentSourceId);
            if (v177->isActivelyFiring == 1 && v177->equipped_weapon_type && v171->spriteRemap != 31)
            {
                v171->spriteRemap = 31;
                Pedestrian_SetWeaponType(v171->entity_id, 1);
                v171->burstCooldownTimer = 100;
            }
            Audio_PlayLocalizedAmbientSfx(
                v171->physics.worldX,
                v171->physics.worldY,
                v171->physics.worldZ,
                18,
                v171->entity_id);
            v178 = v171->activeState;
            if ((v178 == 0 || v178 >= 17) && v178 != 136)
            {
                if (!v177->healthPercent)
                {
                    v171->spriteRemap = 40;
                    Pedestrian_SendToVehiclePassengerDoor(v171, pRoad->masterVehicleId);
                    v171->isActivelyFiring = 0;
                    v171->hasArrivedAtWaypoint = 0;
                    pRoad->scriptAiMode = AI_MODE_PASSENGER_DEPLOY_WAIT;
                }
            }
            else
            {
                if (v177->ai_role == PED_AI_ROLE_WANDERER && v171->ai_role == PED_AI_ROLE_STATIONARY)
                    v171->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                if (!v177->movementSpeed)
                    pRoad->suspectProximityTimer = 0;
                else
                    ++pRoad->suspectProximityTimer;
            }
            if (v177->ai_role == PED_AI_ROLE_ARRESTED)
                pRoad->scriptAiMode = AI_MODE_ARREST_SECURE_SUSPECT;
            break;
        }
        v179 = v174->isChannelActive;
        if (v179 == 4 || v179 == 3 || v179 == 5)
        {
            v171->activeState = PED_STATE_WALK_3;
            v171->movementSpeed = 1;
            v171->spriteRemap = 40;
            Pedestrian_SendToVehiclePassengerDoor(v171, pRoad->masterVehicleId);
            pRoad->scriptAiMode = AI_MODE_COP_RETURN_TO_VEH_WAIT;
        }
        break;
    case AI_MODE_PURSUIT_COMPLETE_WAIT:
        if (Pedestrian_GetFromId(pRoad->masterEntityId)->activeState != PED_STATE_INACTIVE)
            break;
        v180 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v180 > -1)
        {
            v181 = Radio_GetAudioState(v180);
            if (!v181)
            {
                pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                break;
            }
            v181->isChannelActive = 3;
            pRoad->field59_0x66 = 20;
            pRoad->scriptAiMode = AI_MODE_IDLE_UNKNOWN_FC;
            Roadblock_UpdateEscapedUnits(pRoad);
        }
        else
        {
            pRoad->field59_0x66 = 20;
            pRoad->scriptAiMode = AI_MODE_IDLE_UNKNOWN_FC;
        }
        break;
    case AI_MODE_ON_FOOT_FIRE_ON_VEHICLE:
        v110 = Pedestrian_GetFromId(pRoad->masterEntityId);
        v182 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
        if (v182 < 0)
            break;
        v184 = Radio_GetAudioState(v182);
        if (!v184)
        {
            pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
            break;
        }
        switch (v184->eventSourceClass)
        {
        case 0:
            v187 = Vehicle_GetFromId(v184->targetVehicleId);
            if (v187->damagePercent > 100)
            {
                v184->isChannelActive = 5;
                break;
            }
            if (v187->currentVelocitySigned <= 3 && v187->doors_locked != 1)
            {
                v110->spriteRemap = 39;
                v110->isActivelyFiring = 0;
                Pedestrian_SendToVehiclePassengerDoor(v110, v184->targetVehicleId);
                v110->activeState = PED_STATE_WALK_3;
                v110->movementSpeed = 4;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].isFiringOnVehicle = 0;
                v110->hasArrivedAtWaypoint = 0;
            }
            else
            {
                v189 = v110->activeState;
                if (v189 && v189 < 17 || v189 == 136 || v189 == 98)
                {
                    v110->targetTileX = 0;
                    v110->targetTileY = 0;
                    v110->movementSpeed = 0;
                    v110->spriteRemap = 32;
                    Audio_PlayLocalizedAmbientSfx(
                        v110->physics.worldX,
                        v110->physics.worldY,
                        v110->physics.worldZ,
                        19,
                        v110->entity_id);
                    v110->ai_role = PED_AI_ROLE_STATIONARY;
                    v110->driverActionMode = ACTION_MODE_NORMAL;
                    v110->combatState = PED_BEHAVIOR_COMBAT_READY;
                    Pedestrian_SetWeaponType(v110->entity_id, 1);
                    v110->isActivelyFiring = 1;
                    v110->ownerEntityHandle = v184->incidentSourceId;
                    g_PursuitTrackers[pRoad->associatedPursuitTrackerId].isFiringOnVehicle = 1;
                }
            }
            if (pRoad->distance_cache > 6u && v187->currentVelocitySigned > 3)
            {
                v110->activeState = PED_STATE_WALK_3;
                v110->spriteRemap = 40;
                v110->isActivelyFiring = 0;
                Pedestrian_SendToVehiclePassengerDoor(v110, pRoad->masterVehicleId);
                pRoad->scriptAiMode = AI_MODE_REBOARD_REQUEST;
                pRoad->previousScriptAiMode = AI_MODE_CLOSE_PROXIMITY_INTERCEPT;
            }
            break;
        case 1:
            v190 = Pedestrian_GetFromId(v184->incidentSourceId);
            if (v190->isActivelyFiring == 1 && v190->equipped_weapon_type)
            {
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled = 1;
                v110->burstCooldownTimer = 100;
            }
            if (!v190->healthPercent)
            {
                g_PursuitTrackers[pRoad->associatedPursuitTrackerId].isFiringOnVehicle = 0;
                v184->isChannelActive = 3;
            }
            v110->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
            if (!g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled)
            {
                v110->hasArrivedAtWaypoint = 0;
                v110->isActivelyFiring = 0;
                v110->spriteRemap = 33;
                v110->ownerEntityHandle = v190->entity_id;
                v110->driverActionMode = ACTION_MODE_NORMAL;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
            }
            else
            {
                v110->hasArrivedAtWaypoint = 0;
                v110->spriteRemap = 31;
                v110->ownerEntityHandle = v190->entity_id;
                v110->driverActionMode = ACTION_MODE_NORMAL;
                pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
                Pedestrian_SetWeaponType(v110->entity_id, 1);
            }
            v110->sourceX = 0;
            v110->sourceY = 0;
            break;
        }
        v192 = v184->isChannelActive;
        if (v192 == 3 || v192 == 5)
        {
            v110->activeState = PED_STATE_WALK_3;
            v110->isActivelyFiring = 0;
            v110->movementSpeed = 1;
            pRoad->scriptAiMode = AI_MODE_REBOARD_REQUEST;
            pRoad->previousScriptAiMode = AI_MODE_EMERGENCY_HALT;
            Roadblock_UpdateEscapedUnits(pRoad);
        }
        else if (v192 == 4)
        {
            v110->spriteRemap = 40;
            Pedestrian_SendToVehiclePassengerDoor(v110, pRoad->masterVehicleId);
            pRoad->scriptAiMode = AI_MODE_COP_RETURN_TO_VEH_WAIT;
        }
        else if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].roadblocks_enabled == 1)
        {
            switch (v184->eventSourceClass)
            {
            case 0:
                if (Vehicle_GetFromId(v184->targetVehicleId)->currentVelocitySigned > 3)
                {
                    v193 = v110->activeState;
                    if (v193 == 136 || v193 && v193 < 17 || v193 >= 98)
                    {
                        v110->targetTileX = 0;
                        v110->targetTileY = 0;
                        v110->movementSpeed = 0;
                        v110->ai_role = PED_AI_ROLE_STATIONARY;
                        v110->hasArrivedAtWaypoint = 0;
                        v110->movementSpeed = 0;
                        v110->spriteRemap = 32;
                        v110->driverActionMode = ACTION_MODE_NORMAL;
                        v110->combatState = PED_BEHAVIOR_COMBAT_READY;
                        v110->isActivelyFiring = 1;
                        Pedestrian_SetWeaponType(v110->entity_id, 1);
                        v110->ownerEntityHandle = v184->incidentSourceId;
                    }
                }
                break;
            case 1:
                v194 = Pedestrian_GetFromId(v184->incidentSourceId);
                if (v194->movementSpeed && v194->activeState < 17 && v194->activeState)
                {
                    v110->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
                    v110->hasArrivedAtWaypoint = 0;
                    v110->spriteRemap = 31;
                    v110->sourceX = 0;
                    v110->sourceY = 0;
                    v110->ownerEntityHandle = v194->entity_id;
                    v110->driverActionMode = ACTION_MODE_NORMAL;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
                    Pedestrian_SetWeaponType(v110->entity_id, 1);
                }
                else
                {
                    v110->hasArrivedAtWaypoint = 0;
                    v110->activeState = PED_STATE_WALK_3;
                    pRoad->scriptAiMode = AI_MODE_ON_FOOT_COMBAT;
                }
                break;
            }
        }
        break;
    case AI_MODE_EMERGENCY_HALT:
        pRoad->pOccupyingVehicle->is_emergency_braking = 1;
        pRoad->pOccupyingVehicle->is_handbrake_active = 1;
        pRoad->pOccupyingVehicle->current_applied_force = 0;
        pRoad->pOccupyingVehicle->currentVelocitySigned = 0;
        break;
    case AI_MODE_ABORT_DESPAWN:
        if (pRoad->associatedPursuitTrackerId > -1)
            TrafficTracker_RemoveRoadSegment(pRoad);
        if (pRoad->trackedJunctionPoolIdx > -1)
            Traffic_RemoveActorFromIntersection(pRoad);
        pRoad->evadeState = 0;
        v230 = Vehicle_IsWithinAnyPlayerView(pRoad->pOccupyingVehicle);
        v196 = pRoad->masterEntityId;
        if (v196 > -1)
        {
            v197 = Pedestrian_GetFromId(v196);
            destZc = Pedestrian_IsWithinSimulationRange(v197);
            if (destZc)
            {
                v198 = Pedestrian_GetFromId(pRoad->masterEntityId);
                v199 = v198->ownerEntityHandle;
                if (v199 > -1)
                {
                    v200 = Pedestrian_GetFromId(v199);
                    v201 = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
                    if (v201 < 0 && v198->healthPercent > 0 && v198->ai_role != PED_AI_ROLE_DEAD)
                    {
                        v198->ai_role = PED_AI_ROLE_FLEEING;
                        v198->spriteRemap = 38;
                        break;
                    }
                    if (v200->ai_role == PED_AI_ROLE_ARRESTED)
                    {
                        if (v201 < 0)
                            break;
                        v198 = Pedestrian_GetFromId(pRoad->masterEntityId);
                        v202 = v200->ai_role;
                        if (v202 != PED_AI_ROLE_DEAD
                            && v198->healthPercent > 0
                            && v200->healthPercent > 0
                            && v202 != PED_AI_ROLE_UNKNOWN_5
                            && v200->globalObjectsPoolIndex <= 0)
                        {
                            /* Same extra segment id argument as above (00441E5A). */
                            ((void (*)(int32_t, int32_t))Player_TriggerBustedSequence)(0, pRoad->segment_id);
                            pRoadSeg2 = ((RoadSegment* (*)(int32_t))Game_GetRoadSegment)(pRoad->segment_id); /* retail pushes movsx segment_id here */
                            v204 = pRoadSeg2;
                            if (pRoadSeg2->associatedPursuitTrackerId > -1)
                            {
                                pRoadSeg2->deployingPassengerIndex = 0;
                                v205 = g_PursuitTrackers[pRoadSeg2->associatedPursuitTrackerId].voiceAudioStateId;
                                if (v205 >= 0)
                                {
                                    v206 = Radio_GetAudioState(v205);
                                    if (v206)
                                    {
                                        v207 = Pedestrian_GetFromId(v206->incidentSourceId);
                                        if (v207->healthPercent > 0)
                                        {
                                            Road_TickMonitoredSegmentsGarbageCollector();
                                            Roadblock_UpdateEscapedUnits(v204);
                                            Player_ResetWantedLevelByPedHandle(v207->entity_id);
                                            Player_ResetWantedPointsByPedHandle(v207->entity_id);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                v208 = v198->ai_role;
                if (v208 != PED_AI_ROLE_DEAD)
                {
                    v209 = v198->activeState;
                    if (v209)
                    {
                        if (v209 != PED_STATE_RUN_2 && v208 != PED_AI_ROLE_TERRAIN_HAZARD_18)
                        {
                            if (v198->healthPercent)
                            {
                                if (v208 != PED_AI_ROLE_UNKNOWN_15 && v198->spriteRemap != 40 && v208 != PED_AI_ROLE_DRIVER)
                                {
                                    v210 = Vehicle_GetFromId(pRoad->pOccupyingVehicle->vehicle_id);
                                    if (v210->damagePercent < 100)
                                    {
                                        v210->is_law_enforcement_lockable = 0;
                                        v198->spriteRemap = 40;
                                        Pedestrian_SendToVehiclePassengerDoor(v198, pRoad->masterVehicleId);
                                        v198->isActivelyFiring = 0;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            destZc = v230;
        }
        if (!destZc && !v230 && Vehicle_GetFromId(pRoad->pOccupyingVehicle->vehicle_id)->attachedChildCount <= 0)
        {
            Vehicle_ResetState(pRoad->pOccupyingVehicle);
            Vehicle_ProcessDepotLifecycle(pRoad);
        }
        if (v230 == 1 && pRoad->masterEntityId < 0 && pRoad->isDepotSpawnedVehicle == 1)
            Vehicle_ProcessDepotLifecycle(pRoad);
        break;
    case AI_MODE_DEACTIVATED:
        v211 = pRoad->pOccupyingVehicle;
        v212 = pRoad->pathfind_origin_segment_id;
        pRoad->tile.x = g_NavigationWaypointGrid[v212][v211->current_path_index].tile_x;
        pRoad->tile.y = g_NavigationWaypointGrid[v212][v211->current_path_index].tile_y;
        pRoad->tile.z = g_NavigationWaypointGrid[v212][v211->current_path_index].tile_z;
        v211->current_path_index = 0;
        pRoad->scriptAiMode = AI_MODE_CRUISE;
        Vehicle_WarpToTile(v211, pRoad->tile.x << 22, pRoad->tile.y << 22, pRoad->tile.z << 22);
        { result = 1; break; }
    default:
        sys_FatalEngineError(ERR_NO_ROUTINE_IN_DO_POLICE_ANIM, 166, pRoad->scriptAiMode);
    }
    return result;
}

//----- (00442210) --------------------------------------------------------
void Route_ParseData(uint8_t* pRawRouteBuffer, int32_t bufferSize)
{
    int32_t offset;
    int32_t count;
    int32_t i;
    uint8_t length;
    uint8_t routeId;

    g_pRoadblockTableTrack = g_RoadblockRouteTable;
    g_pVertexPoolTrack = g_RouteVertexPool;
    offset = 0;
    g_TotalRoadblockVertices = 0;
    g_TotalSpecialRoutes = 0;
    g_PoliceRouteCount = 0;
    g_SpecialRouteCount = 0;
    for (; offset < bufferSize; offset += 3 * count + 2)
    {
        length = pRawRouteBuffer[offset];
        routeId = pRawRouteBuffer[offset + 1];
        if (g_PoliceRouteCount + g_SpecialRouteCount >= 100)
            sys_FatalEngineError(ERR_NO_PATH_TO_LOAD_ROUTE, 305, g_PoliceRouteCount + g_SpecialRouteCount);
        if (routeId == 0xFE)
        {
            g_SpecialRouteCount++;
            for (i = 0; i < length; i++)
            {
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_x = pRawRouteBuffer[offset + 2 + i * 3];
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_y = pRawRouteBuffer[offset + 3 + i * 3];
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_z = pRawRouteBuffer[offset + 4 + i * 3];
            }
            count = length;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][count].tile_x = 0;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][count].tile_y = 0;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes++ + 50][count].tile_z = 0;
        }
        else if (routeId == 0xFF)
        {
            g_PoliceRouteCount++;
            for (i = 0; i < length; i++)
            {
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_x = pRawRouteBuffer[offset + 2 + i * 3];
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_y = pRawRouteBuffer[offset + 3 + i * 3];
                g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][i].tile_z = pRawRouteBuffer[offset + 4 + i * 3];
            }
            count = length;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][count].tile_x = 0;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes + 50][count].tile_y = 0;
            g_NavigationWaypointGrid[g_TotalSpecialRoutes++ + 50][count].tile_z = 0;
        }
        else
        {
            count = length;
            if (g_TotalRoadblockVertices + count > 300)
                sys_FatalEngineError(ERR_MAX_ROADBLOCK_NODES_EXCEEDED, 46, 0);
            g_pRoadblockTableTrack[routeId].pVertices = &g_pVertexPoolTrack[g_TotalRoadblockVertices];
            g_pRoadblockTableTrack[routeId].numVertices = length;
            memcpy(&g_pVertexPoolTrack[g_TotalRoadblockVertices], &pRawRouteBuffer[offset + 2], 3 * count);
            g_TotalRoadblockVertices += count;
        }
    }
    g_pLocationData = (location_data_struct*)&pRawRouteBuffer[bufferSize];
}

//----- (00442470) --------------------------------------------------------
void Game_SetRouteCountsToParams(int* specialRouteCount, int* policeRouteCount, location_data_struct** locationData)
{
    *specialRouteCount = g_SpecialRouteCount;
    *policeRouteCount = g_PoliceRouteCount;
    *locationData = g_pLocationData;
}

