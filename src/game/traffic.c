#include "traffic.h"
#include "system.h"
#include "prop.h"
#include "vehicle.h"
#include "collision.h"
#include "player.h"
#include "gmath.h"
#include "ped.h"
#include "radio.h"
#include "netplayer.h"
#include "scriptparse.h"
#include "scriptai.h"
#include "pursuit.h"
#include "pathing.h"
#include "map.h"
#include "tileattr.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Trigger_CancelRoadblockPursuit */
#include "graphics.h"
#include "triggers.h"
#include "roadservices.h"
#include "vehiclehit.h"
#include "road.h"
#include "renderstate.h"
#include "crime.h"
#include "junction.h"
#include <stdio.h>
#include <stdlib.h>
#include "garbage.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Game_InitializeTrafficJunction */
#include "vehicleai.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Traffic_CheckAdaptiveCruiseQueue */
#include "input.h"

PoliceSpawnQueueEntry g_PoliceSpawnQueue[100];
int16_t g_PoliceSpawnQueueCount;

int16_t g_ActiveMonitoredRoadSegments[6];
location_data_struct* g_GameSpawnPointTable;
LevelTrigger g_LevelTriggerPool[1020];
int16_t g_GarbageIndexQueueBuffer[1020];
int16_t g_GarbageQueueCount;

int16_t G_LastPathfindRecallStatus;

int16_t g_InitializeRuntimeStateUnknown1;

int g_GameSpecialRouteCounts;
int8_t g_FirstPoliceStationTileY;
int8_t g_FirstPoliceStationTileX;
int8_t g_FirstPoliceStationTileZ;

int g_GamePoliceRouteCounts; // idb

int16_t g_AmbientHazardCount;
int16_t g_ActiveHospitalCount;
int16_t g_ActivePoliceStationCount;
int16_t g_ActiveFireStationCount;
int16_t g_QueuedBarrierCount;

int16_t g_FirstHospitalTileX;
int16_t g_FirstHospitalTileY;
int16_t g_FirstHospitalTileZ;

int16_t g_ActiveMissionObjectCount;
int16_t g_ActiveMissionObjects[100];

int16_t g_CurrentVehicleTileX;
int16_t g_CurrentVehicleTileY;
int16_t g_CurrentVehicleTileZ;

int16_t g_WaypointDeltaX;
int16_t g_WaypointDeltaY;

int16_t g_ActiveJunctionCount;
int16_t g_ActiveJunctionsList[24];

LaneNode g_LaneNodes[4];

LevelTrigger* g_VehicleTargetTriggerCell;

RoadSegment g_RoadSegments[128];
TrafficJunction g_TrafficJunctions[88];

int16_t g_AI_LookAheadScanDistance;
int16_t g_DistanceToTargetTile;

char s_TrafficDiagLogPath[] = "adiag"; // idb

//----- (004121F0) --------------------------------------------------------
void Game_InitializeRoadSegments()
{
    int16_t i;
    int16_t lane;
    int16_t point;

    for (i = 0; i < 128; i++)
    {
        g_RoadSegments[i].segment_id = i;
        g_RoadSegments[i].controllerSlotState = 0;
        g_RoadSegments[i].isDepotSpawnedVehicle = 0;
        g_RoadSegments[i].assignedRouteId = -1;
        g_RoadSegments[i].scriptActionGroupIdx = 0;
        g_RoadSegments[i].target_tile_x = 0;
        g_RoadSegments[i].target_tile_y = 0;
        g_RoadSegments[i].target_tile_z = 0;
        g_RoadSegments[i].checkpointLoopCounter = 0;
        g_RoadSegments[i].clearanceFlagsA = 0;
        g_RoadSegments[i].clearanceFlagsB = 0;
        g_RoadSegments[i].recoveryPhaseIndex = 0;
        g_RoadSegments[i].recoveryInitialHeading = 0;
        g_RoadSegments[i].lookaheadCeiling = 0;
        g_RoadSegments[i].pathPhaseIndex = 0;
        g_RoadSegments[i].field16_0x17 = 0;
        g_RoadSegments[i].isLaneObstacleScanPending = 0;
        g_RoadSegments[i].scriptAiMode = 0;
        g_RoadSegments[i].previousScriptAiMode = 0;
        g_RoadSegments[i].masterVehicleId = -1;
        g_RoadSegments[i].is_occupant_transitioning = 0;
        g_RoadSegments[i].baseConnectionIndex = 0;
        g_RoadSegments[i].activeConnectionCount = 0;
        for (lane = 0; lane < 10; lane++)
            g_RoadSegments[i].node_connections[lane] = -1;
        g_RoadSegments[i].async_search_ticks = 0;
        g_RoadSegments[i].field27_0x39 = 0;
        g_RoadSegments[i].pOccupyingVehicle = 0;
        g_RoadSegments[i].pathfind_origin_segment_id = -1;
        g_RoadSegments[i].distance_cache = 0;
        g_RoadSegments[i].activeWaypointIndex = -1;
        g_RoadSegments[i].evadeState = 0;
        g_RoadSegments[i].isYieldLockActive = 0;
        g_RoadSegments[i].evadeTargetHeading = 0;
        g_RoadSegments[i].isCurrentlyReversing = 0;
        g_RoadSegments[i].attached_pursuit_vehicle_id = -1;
        g_RoadSegments[i].field37_0x4a = -1;
        g_RoadSegments[i].field39_0x4c = -1;
        g_RoadSegments[i].field41_0x4e = -1;
        g_RoadSegments[i].junctionTrackingState = 0;
        g_RoadSegments[i].savedSignalPhase = 0;
        g_RoadSegments[i].previousSignalPhase = 0;
        g_RoadSegments[i].trafficLightTileX = 0;
        g_RoadSegments[i].trafficLightTileY = 0;
        g_RoadSegments[i].trackedJunctionPoolIdx = -1;
        g_RoadSegments[i].masterEntityId = -1;
        g_RoadSegments[i].associatedHazardTriggerId = -1;
        g_RoadSegments[i].tile.x = 0;
        g_RoadSegments[i].tile.y = 0;
        g_RoadSegments[i].tile.z = 0;
        g_RoadSegments[i].field54_0x5e = -1;
        g_RoadSegments[i].attachedRoadblockBarrierId = -1;
        g_RoadSegments[i].associatedPursuitTrackerId = -1;
        g_RoadSegments[i].incident_snapshot_speed = 0;
        g_RoadSegments[i].occupantCount = 0;
        g_RoadSegments[i].field59_0x66 = 0;
        g_RoadSegments[i].suspectProximityTimer = 0;
        g_RoadSegments[i].deployingPassengerIndex = 0;
        g_RoadSegments[i].evadeHistoryRingIdx = 0;
        for (point = 0; point < 10; point++)
        {
            g_RoadSegments[i].localPathCheckArray[point].tile_x = 0;
            g_RoadSegments[i].localPathCheckArray[point].tile_y = 0;
            g_RoadSegments[i].localPathCheckArray[point].lane_heading = 0;
        }
        g_RoadSegments[i].isRoadblockActive = 0;
        g_RoadSegments[i].field65_0x8b = 0;
    }
}

//----- (00410220) --------------------------------------------------------
int16_t Vehicle_WarpToTile(VehicleEntityMaster* param_1, int32_t worldX, int32_t worldY, uint32_t worldZ)
{
    int16_t result;
    uint8_t reverseDir;
    uint8_t dir;
    int32_t groundZ;
    SpatialGridLinkNode* node;
    VehicleEntityMaster* other;
    int16_t angle;
    int32_t savedX;
    int32_t savedY;
    int32_t savedZ;

    result = 1;
    reverseDir = 0;
    worldX = (worldX & 0xFFC00000) + 0x200000;
    worldY = (worldY & 0xFFC00000) + 0x200000;
    dir = g_WorldGridTileMapArray[0][worldY >> 22][((int32_t)(worldZ & 0xFFC0003F) >> 6) + (worldX >> 22)] & 0xF;
    if (dir != 0 && dir != 1 && dir != 2 && dir != 4 && dir != 8)
        dir ^= param_1->binned_heading_axis;
    if (!Vehicle_IsWithinAnyPlayerView(param_1))
    {
        if (dir == 1 || dir == 2 || dir == 4 || dir == 8)
        {
            savedX = param_1->physics_state.worldX;
            savedY = param_1->physics_state.worldY;
            savedZ = param_1->physics_state.worldZ;
            param_1->physics_state.worldX = worldX;
            param_1->physics_state.worldY = worldY;
            param_1->physics_state.worldZ = groundZ = Map_GetTerrainHeightAt(worldX, worldY, worldZ);
            if (!Vehicle_IsWithinAnyPlayerView(param_1))
            {
            node = Collision_GatherEntitiesInArea(worldX, worldY, param_1->physics_state.worldZ, SPATIAL_TYPE_VEHICLE);
            if (node)
            {
                do
                {
                    other = Vehicle_GetFromId(node->pEntityStruct.pVehicle->vehicle_id);
                    if (!other->driverAIClass && !Vehicle_IsBoundToScriptObject(other))
                    {
                        result = 2;
                        param_1->physics_state.worldX = savedX;
                        param_1->physics_state.worldY = savedY;
                        param_1->physics_state.worldZ = savedZ;
                        Vehicle_SwapTransforms(param_1, other);
                        if (Collision_CheckDynamicEntityIntersections(&param_1->collision_snapshot, 6, param_1) != -1)
                        {
                            Vehicle_SwapTransforms(other, param_1);
                            result = 0;
                        }
                        else if (Collision_CheckDynamicEntityIntersections(&other->collision_snapshot, 6, other) != -1)
                        {
                            Vehicle_SwapTransforms(other, param_1);
                            result = 0;
                        }
                    }
                    else
                    {
                        param_1->physics_state.worldX = savedX;
                        param_1->physics_state.worldY = savedY;
                        param_1->physics_state.worldZ = savedZ;
                        result = 0;
                    }
                    node = node->pNextNode;
                } while (node && result == -10);
            }
            else
            {
                Collision_UnregisterObjectFromGrid(param_1, &param_1->physics_state);
                switch (dir)
                {
                case 1:
                    reverseDir = 2;
                    break;
                case 2:
                    reverseDir = 1;
                    break;
                case 4:
                    reverseDir = 8;
                    break;
                case 8:
                    reverseDir = 4;
                    break;
                }
                if (param_1->binned_heading_axis == reverseDir)
                    dir = reverseDir;
                switch (dir)
                {
                case 1:
                    param_1->physics_state.angle = 512;
                    break;
                case 2:
                    param_1->physics_state.angle = 0;
                    break;
                case 4:
                    param_1->physics_state.angle = 768;
                    break;
                case 8:
                    param_1->physics_state.angle = 256;
                    break;
                default:
                    sys_FatalEngineError(ERR_CAR_WARP_UNKNOWN_ROTATION, 0, param_1->vehicle_id);
                    break;
                }
                Collision_BuildBoundingMatrix(
                    worldX,
                    worldY,
                    groundZ,
                    param_1->chassis_half_width,
                    param_1->chassis_half_length,
                    param_1->physics_state.angle,
                    param_1->collision_filter_flags,
                    &param_1->collision_footprint);
                Vehicle_SyncTransformAndMatrix(param_1);
                Vehicle_InitializeAxlePositions(param_1);
                param_1->external_impulse_state = 0;
                param_1->impulse_magnitude_x = 0.0;
                param_1->impulse_magnitude_y = 0.0;
                angle = param_1->physics_state.angle;
                param_1->front_wheel_angle = angle;
                param_1->front_axle_pos_x = worldX - g_SineTable[angle] * (param_1->wheelbase_total_length >> 1);
                param_1->front_axle_pos_y = worldY - g_SineTable[angle + 256] * (param_1->wheelbase_total_length >> 1);
                param_1->rear_axle_pos_x = g_SineTable[angle] * (param_1->wheelbase_total_length >> 1) + worldX;
                param_1->rear_axle_pos_y = g_SineTable[angle + 256] * (param_1->wheelbase_total_length >> 1) + worldY;
                param_1->physics_state.groundZ = param_1->physics_state.worldZ - param_1->ground_elevation_baseline;
                result = 2;
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_VEHICLE,
                    param_1->vehicle_id,
                    param_1,
                    &param_1->physics_state,
                    worldX,
                    worldY);
            }
            SetSpatialQueryMutexLockZero();
            }
            else
            {
                result = 1;
                param_1->physics_state.worldX = savedX;
                param_1->physics_state.worldY = savedY;
                param_1->physics_state.worldZ = savedZ;
            }
        }
        else
            result = 0;
    }
    return result;
}

//----- (00410670) --------------------------------------------------------
void Game_InitializeTrafficJunction()
{
    int16_t i;
    int16_t lane;
    int16_t objectId;
    GlobalObjectEntry* object;
    int16_t junction;

    for (i = 0; i < 88; ++i)
    {
        g_TrafficJunctions[i].junction_id = i;
        g_TrafficJunctions[i].state_flags = -1;
        g_TrafficJunctions[i].active_state = 0;
        g_TrafficJunctions[i].flowDirectionOrientation = 0;
        g_TrafficJunctions[i].unknown2 = 0;
        g_TrafficJunctions[i].traffic_light_idx = -1;
        g_TrafficJunctions[i].grid_x = 0;
        g_TrafficJunctions[i].grid_y = 0;
        g_TrafficJunctions[i].isJunctionActive = 0;
        g_TrafficJunctions[i].junctionDespawnTimer = 0;
        g_TrafficJunctions[i].occupiedVehicleCount = 0;
        for (lane = 0; lane < 36; lane++)
            g_TrafficJunctions[i].connected_lanes[lane] = -1;
    }
    for (objectId = 0; objectId < 2500; ++objectId)
    {
        object = Game_GetGlobalObjectById(objectId);
        if (object->objectTypeId == 16)
        {
            junction = Traffic_QueryJunctionSystemState(0x3Au, object->physics.worldX >> 22, object->physics.worldY >> 22);
            g_TrafficJunctions[junction].grid_x = object->physics.worldX >> 22;
            g_TrafficJunctions[junction].grid_y = object->physics.worldY >> 22;
            g_TrafficJunctions[junction].traffic_light_idx = object->entityId;
            g_TrafficJunctions[junction].light_heading = object->physics.angle;
            object->physics.angle = 0;
        }
    }
}

//----- (00410780) --------------------------------------------------------
void Player_FindClosestSpawnPoint(RoadSegment* pSegment)
{
    TileCoord3D* pSpawnPoint; // edi
    int16_t closestDistance; // bp
    struct VehicleEntityMaster* pOccupyingVehicle; // ecx
    int16_t remainingSpawnPoints; // bx
    int32_t spawnDistance; // ecx
    int32_t distanceX; // eax
    uint8_t vehicleTileY; // [esp+12h] [ebp-2h]
    uint8_t vehicleTileX; // [esp+13h] [ebp-1h]

    pSpawnPoint = 0;
    closestDistance = 0x7FFF;
    pOccupyingVehicle = pSegment->pOccupyingVehicle;
    vehicleTileX = pOccupyingVehicle->physics_state.worldX >> 22;
    vehicleTileY = pOccupyingVehicle->physics_state.worldY >> 22;
    switch ((int8_t)pSegment->controllerSlotState)
    {
    case 1u:
        pSpawnPoint = g_GameSpawnPointTable->hospital;
        break;
    case 2u:
        pSpawnPoint = (TileCoord3D*)g_GameSpawnPointTable;
        break;
    case 5u:
        break;
    case 6u:
        pSpawnPoint = g_GameSpawnPointTable->fire_station;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 383, (int8_t)pSegment->controllerSlotState);
    }
    remainingSpawnPoints = 6;
    do
    {
        if (pSpawnPoint->x)
        {
            spawnDistance = abs(vehicleTileY - pSpawnPoint->y);
            distanceX = abs(vehicleTileX - pSpawnPoint->x);
            spawnDistance = spawnDistance > distanceX ? spawnDistance : distanceX;
            if (closestDistance > (int16_t)spawnDistance)
            {
                closestDistance = spawnDistance;
                pSegment->tile.x = pSpawnPoint->x;
                pSegment->tile.y = pSpawnPoint->y;
                pSegment->tile.z = pSpawnPoint->z;
            }
        }
        ++pSpawnPoint;
        --remainingSpawnPoints;
    } while (remainingSpawnPoints);
}

//----- (00410870) --------------------------------------------------------
void RoadNetwork_FindNearestDispatchBase(RoadSegment* pSegment, LevelTrigger* pTrigger)
{
    TileCoord3D* pSpawnPoint; // edi
    int16_t closestDistance; // bp
    int16_t remainingSpawnPoints; // bx
    int32_t distanceY;
    int16_t spawnDistance; // ecx
    int32_t distanceX; // eax
    uint8_t triggerTileY; // [esp+12h] [ebp-2h]
    uint8_t triggerTileX; // [esp+13h] [ebp-1h]

    pSpawnPoint = 0;
    closestDistance = 0x7FFF;
    triggerTileX = pTrigger->coord.tile.x;
    triggerTileY = pTrigger->coord.tile.y;
    switch ((int8_t)pSegment->controllerSlotState)
    {
    case 1u:
        pSpawnPoint = g_GameSpawnPointTable->hospital;
        break;
    case 2u:
        pSpawnPoint = (TileCoord3D*)g_GameSpawnPointTable;
        break;
    case 5u:
        break;
    case 6u:
        pSpawnPoint = g_GameSpawnPointTable->fire_station;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 383, (int8_t)pSegment->controllerSlotState);
    }
    remainingSpawnPoints = 6;
    do
    {
        if (pSpawnPoint->x)
        {
            distanceY = abs(triggerTileY - pSpawnPoint->y);
            distanceX = abs(triggerTileX - pSpawnPoint->x);
            spawnDistance = distanceY > distanceX ? distanceY : distanceX;
            if (closestDistance > spawnDistance)
            {
                closestDistance = spawnDistance;
                pSegment->tile.x = pSpawnPoint->x;
                pSegment->tile.y = pSpawnPoint->y;
                pSegment->tile.z = pSpawnPoint->z;
            }
        }
        ++pSpawnPoint;
        --remainingSpawnPoints;
    } while (remainingSpawnPoints);
}

//----- (00410950) --------------------------------------------------------
void Road_RegisterMonitoredSegment(int16_t segment_id)
{
    int16_t v1; // si
    RoadSegment* v2; // eax

    v1 = 0;
    while (g_ActiveMonitoredRoadSegments[v1] != -1)
    {
        if (++v1 >= 4)
            return;
    }
    if (segment_id < 0)
        sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, segment_id);
    if (segment_id > 0x80 || segment_id < 0)
        v2 = 0;
    else
        v2 = &g_RoadSegments[segment_id];
    if (v2)
        v2->scriptAiMode = 50;
    g_ActiveMonitoredRoadSegments[v1] = segment_id;
}

//----- (004109D0) --------------------------------------------------------
void Road_TickMonitoredSegmentsGarbageCollector()
{
    int16_t i;
    int16_t segmentId;
    RoadSegment* pSegment;
    int16_t slot;
    VehicleEntityMaster* pFound;
    VehicleEntityMaster* pVehicle;

    for (i = 0; i < 4; ++i)
    {
        segmentId = g_ActiveMonitoredRoadSegments[i];
        if (segmentId > -1)
        {
            if (segmentId < 0)
                sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, segmentId);
            if (segmentId > 0x80 || segmentId < 0)
                pSegment = 0;
            else
                pSegment = &g_RoadSegments[segmentId];
            slot = 0;
            if (pSegment)
            {
                pFound = Vehicle_GetFromId(pSegment->masterVehicleId);
                pVehicle = pFound;
                if (pFound)
                {
                    if (pVehicle->currentDriverEntityHandle > -1)
                    {
                        if (Pedestrian_GetFromId(pVehicle->currentDriverEntityHandle)->isPlayerControlled != 1)
                        {
                            pVehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                            pSegment->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                            pVehicle->hasCollision = 1;
                            while (g_ActiveMonitoredRoadSegments[slot] != pSegment->segment_id)
                            {
                                if (++slot >= 4)
                                    goto next;
                            }
                            g_ActiveMonitoredRoadSegments[slot] = -1;
                        }
                    }
                    else
                    {
                        pVehicle->driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
                        pSegment->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                        pVehicle->hasCollision = 1;
                        slot = 0;
                        while (g_ActiveMonitoredRoadSegments[slot] != pSegment->segment_id)
                        {
                            if (++slot >= 4)
                                goto next;
                        }
                        g_ActiveMonitoredRoadSegments[slot] = -1;
                    }
                }
            }
        }
    next:
        ;
    }
}

//----- (00410B00) --------------------------------------------------------
void Level_ManagerSubsystemTick()
{
    VehicleEntityMaster* pVehicle;
    PedEntityStruct* pPed;
    int16_t i;
    int16_t j;
    int16_t src;
    int16_t dst;
    int16_t triggerIdx;
    int16_t segmentId;
    int16_t junctionId;
    int16_t lane;
    int16_t roadSegmentId;
    LevelTrigger* pTrigger;
    RoadSegment* pSeg;
    VehicleEntityMaster* pOccupant;
    PlayerVoiceAudioState* pAudioState;
    TrafficJunction* pJunction;
    int16_t* pJunctionSlot;
    TileCoord coord;

    pVehicle = 0;
    Audio_ProcessEntitySoundTriggers();
    pPed = 0;
    Pursuit_TickAllPlayerTrackers();
    Roadblock_TickDeferredDeletionQueue();

    for (i = 0; i < g_GarbageQueueCount; i++)
    {
        triggerIdx = g_GarbageIndexQueueBuffer[i];
        pTrigger = &g_LevelTriggerPool[triggerIdx];
        if (triggerIdx < 620)
        {
            if (g_LevelPursuitEngineEnabled && pTrigger->linkedSegmentId == -1 && g_ActiveProcessingSlotId < 0)
                RoadNetwork_InjectHazardTrigger(pTrigger);
            if (pTrigger->linkedSegmentId > -1)
                g_GarbageIndexQueueBuffer[i] = -1;
        }
        else if (triggerIdx < 1020)
        {
            Vehicle_TryGarbageCollect(pTrigger);
        }
    }
    dst = 0;
    for (src = 0; src != g_GarbageQueueCount; src++)
    {
        if (g_GarbageIndexQueueBuffer[src] != -1)
            g_GarbageIndexQueueBuffer[dst++] = g_GarbageIndexQueueBuffer[src];
    }
    g_GarbageQueueCount = dst;

    for (i = 0; i < g_PoliceSpawnQueueCount; i++)
    {
        if (g_PoliceSpawnQueue[i].spawnSegmentId == -1)
        {
            switch (g_PoliceSpawnQueue[i].targetType)
            {
            case 0:
                pVehicle = Vehicle_GetFromId(g_PoliceSpawnQueue[i].pTargetEntry.pVehicle->vehicle_id);
                g_PoliceSpawnQueue[i].spawnSegmentId = Mission_FindNearestActiveVehicle(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY);
                break;
            case 1:
                pPed = Pedestrian_GetFromId(g_PoliceSpawnQueue[i].pTargetEntry.pVehicle->vehicle_id);
                g_PoliceSpawnQueue[i].spawnSegmentId = Mission_FindNearestActiveVehicle(pPed->physics.worldX, pPed->physics.worldY);
                break;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 451, g_PoliceSpawnQueue[i].targetType);
                break;
            }
            if (g_PoliceSpawnQueue[i].spawnSegmentId > -1
                && g_RoadSegments[g_PoliceSpawnQueue[i].spawnSegmentId].masterVehicleId == -1
                && RoadNetwork_SpawnPoliceVehicleAtPrecinct(g_PoliceSpawnQueue[i].spawnSegmentId) == -1)
            {
                g_PoliceSpawnQueue[i].spawnSegmentId = -1;
            }
        }
        segmentId = g_PoliceSpawnQueue[i].spawnSegmentId;
        if (segmentId != -1)
        {
            if (segmentId < 0)
                sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, segmentId);
            if (segmentId <= 0x80 && segmentId >= 0)
                pSeg = &g_RoadSegments[segmentId];
            else
                pSeg = 0;
            if (pSeg)
            {
                switch (g_PoliceSpawnQueue[i].targetType)
                {
                case 0:
                    pVehicle = Vehicle_GetFromId(g_PoliceSpawnQueue[i].pTargetEntry.pVehicle->vehicle_id);
                    coord.tile.x = pVehicle->physics_state.worldX >> 22;
                    coord.tile.y = pVehicle->physics_state.worldY >> 22;
                    coord.tile.z = pVehicle->physics_state.worldZ >> 22;
                    break;
                case 1:
                    pPed = Pedestrian_GetFromId(g_PoliceSpawnQueue[i].pTargetEntry.pVehicle->vehicle_id);
                    coord.tile.x = pPed->physics.worldX >> 22;
                    coord.tile.y = pPed->physics.worldY >> 22;
                    coord.tile.z = pPed->physics.worldZ >> 22;
                    break;
                default:
                    sys_FatalEngineError(ERR_INVALID_CASE, 452, g_PoliceSpawnQueue[i].targetType);
                    break;
                }
                pSeg->scriptAiMode = AI_MODE_ASYNC_PATHFIND_START;
                pSeg->previousScriptAiMode = AI_MODE_ASYNC_PATHFIND_START;
                pSeg->associatedPursuitTrackerId = g_PoliceSpawnQueue[i].assignedTrackerId;
                if (Map_AnchorCoordinateToRoad(&coord))
                {
                    pSeg->tile.x = coord.tile.x;
                    pSeg->tile.y = coord.tile.y;
                    pSeg->tile.z = coord.tile.z;
                }
                g_PoliceSpawnQueue[i].status = -1;
                g_PursuitTrackers[g_PoliceSpawnQueue[i].assignedTrackerId].tracked_road_segments[g_PursuitTrackers[g_PoliceSpawnQueue[i].assignedTrackerId].active_segment_count++] = pSeg->segment_id;
                pOccupant = pSeg->pOccupyingVehicle;
                pSeg->distance_cache = max(abs((uint8_t)(pOccupant->physics_state.worldX >> 22) - pSeg->tile.x),
                                           abs((uint8_t)(pOccupant->physics_state.worldY >> 22) - pSeg->tile.y));
            }
        }
    }
    dst = 0;
    for (src = 0; src != g_PoliceSpawnQueueCount; src++)
    {
        if (g_PoliceSpawnQueue[src].status != -1)
        {
            g_PoliceSpawnQueue[dst].status = g_PoliceSpawnQueue[src].status;
            g_PoliceSpawnQueue[dst].assignedTrackerId = g_PoliceSpawnQueue[src].assignedTrackerId;
            g_PoliceSpawnQueue[dst].pTargetEntry = g_PoliceSpawnQueue[src].pTargetEntry;
            g_PoliceSpawnQueue[dst].targetType = g_PoliceSpawnQueue[src].targetType;
            g_PoliceSpawnQueue[dst].spawnSegmentId = g_PoliceSpawnQueue[src].spawnSegmentId;
            dst++;
        }
    }
    g_PoliceSpawnQueueCount = dst;

    for (i = 0; i < 4; i++)
    {
        if (g_PursuitTrackers[i].is_pursuit_active > 0 && g_PursuitTrackers[i].voiceAudioStateId > -1)
        {
            pAudioState = Radio_GetAudioState(g_PursuitTrackers[i].voiceAudioStateId);
            if (!pAudioState)
                break;
            if (g_PursuitTrackers[i].active_segment_count < pAudioState->global_cooldown && pAudioState->eventSourceClass != 2)
            {
                for (j = g_PursuitTrackers[i].active_segment_count; j < pAudioState->global_cooldown; j++)
                {
                    switch (pAudioState->eventSourceClass)
                    {
                    case 0:
                        pVehicle = Vehicle_GetFromId(pAudioState->targetVehicleId);
                        segmentId = Mission_FindNearestActiveVehicle(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY);
                        break;
                    case 1:
                        pPed = Pedestrian_GetFromId(pAudioState->incidentSourceId);
                        segmentId = Mission_FindNearestActiveVehicle(pPed->physics.worldX, pPed->physics.worldY);
                        break;
                    default:
                        sys_FatalEngineError(ERR_INVALID_CASE, 453, pAudioState->eventSourceClass);
                        break;
                    }
                    if (segmentId > -1)
                    {
                        if (g_RoadSegments[segmentId].masterVehicleId == -1 && RoadNetwork_SpawnPoliceVehicleAtPrecinct(segmentId) == -1)
                            segmentId = -1;
                        if (segmentId > -1)
                        {
                            if (segmentId < 0)
                                sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, segmentId);
                            if (segmentId <= 0x80 && segmentId >= 0)
                                pSeg = &g_RoadSegments[segmentId];
                            else
                                pSeg = 0;
                            if (pSeg)
                            {
                                pSeg->scriptAiMode = AI_MODE_ASYNC_PATHFIND_START;
                                pSeg->previousScriptAiMode = AI_MODE_ASYNC_PATHFIND_START;
                                pSeg->associatedPursuitTrackerId = g_PursuitTrackers[i].player_id;
                                switch (pAudioState->eventSourceClass)
                                {
                                case 0:
                                    coord.tile.x = pVehicle->physics_state.worldX >> 22;
                                    coord.tile.y = pVehicle->physics_state.worldY >> 22;
                                    coord.tile.z = pVehicle->physics_state.worldZ >> 22;
                                    break;
                                case 1:
                                    coord.tile.x = pPed->physics.worldX >> 22;
                                    coord.tile.y = pPed->physics.worldY >> 22;
                                    coord.tile.z = pPed->physics.worldZ >> 22;
                                    break;
                                default:
                                    sys_FatalEngineError(ERR_INVALID_CASE, 454, pAudioState->eventSourceClass);
                                    break;
                                }
                                if (Map_AnchorCoordinateToRoad(&coord))
                                {
                                    pSeg->tile.x = coord.tile.x;
                                    pSeg->tile.y = coord.tile.y;
                                    pSeg->tile.z = coord.tile.z;
                                }
                                pOccupant = pSeg->pOccupyingVehicle;
                                pSeg->distance_cache = max(abs((uint8_t)(pOccupant->physics_state.worldX >> 22) - pSeg->tile.x),
                                                           abs((uint8_t)(pOccupant->physics_state.worldY >> 22) - pSeg->tile.y));
                                g_PursuitTrackers[i].tracked_road_segments[g_PursuitTrackers[i].active_segment_count++] = pSeg->segment_id;
                            }
                        }
                    }
                }
            }
        }
    }

    for (i = 0; i < g_ActiveJunctionCount; i++)
    {
        junctionId = g_ActiveJunctionsList[i];
        pJunctionSlot = &g_ActiveJunctionsList[i];
        if (junctionId > -1)
        {
            if (junctionId < 0 || junctionId >= 88)
                sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, junctionId);
            pJunction = &g_TrafficJunctions[junctionId];
            if (--pJunction->junctionDespawnTimer > 0)
            {
                if (junctionId < 0 || junctionId >= 88)
                    sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, junctionId);
                if (Player_IsAnyPlayerInHighPursuit())
                    continue;
            }
            for (lane = 0; lane < pJunction->occupiedVehicleCount; lane++)
            {
                if (pJunction->connected_lanes[lane] != -1
                    && Vehicle_IsVisibleToAnyPlayer(Vehicle_GetFromId(pJunction->connected_lanes[lane])->vehicle_id) == 1)
                {
                    pJunction->junctionDespawnTimer = 400;
                    break;
                }
            }
            if (pJunction->junctionDespawnTimer > 0 && Player_IsAnyPlayerInHighPursuit())
            {
                if (junctionId < 0 || junctionId >= 88)
                    sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, junctionId);
            }
            else
            {
                for (j = 0; j < pJunction->occupiedVehicleCount; j++)
                {
                    if (pJunction->connected_lanes[j] != -1)
                    {
                        pVehicle = Vehicle_GetFromId(pJunction->connected_lanes[j]);
                        roadSegmentId = pVehicle->road_segment_id;
                        if (roadSegmentId < 0)
                            sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, roadSegmentId);
                        if (roadSegmentId <= 0x80 && roadSegmentId >= 0)
                            pSeg = &g_RoadSegments[roadSegmentId];
                        else
                            pSeg = 0;
                        if (pSeg)
                        {
                            if (pSeg->scriptAiMode == AI_MODE_ROADBLOCK_STANDBY && pVehicle->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
                            {
                                if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
                                {
                                    RoadSegment_TeardownAndPurge(pSeg);
                                    j = 0;
                                }
                            }
                            else
                            {
                                pJunction->connected_lanes[j] = -1;
                            }
                        }
                    }
                }
                dst = 0;
                src = 0;
                if (pJunction->occupiedVehicleCount < 0)
                    pJunction->occupiedVehicleCount = 0;
                for (; src != pJunction->occupiedVehicleCount; src++)
                {
                    if (pJunction->connected_lanes[src] != -1)
                        pJunction->connected_lanes[dst++] = pJunction->connected_lanes[src];
                }
                pJunction->occupiedVehicleCount = dst;
                if (!dst)
                {
                    pJunction->isJunctionActive = 0;
                    pJunction->occupiedVehicleCount = 0;
                    *pJunctionSlot = -1;
                }
            }
        }
    }
    dst = 0;
    for (src = 0; src != g_ActiveJunctionCount; src++)
    {
        if (g_ActiveJunctionsList[src] != -1)
            g_ActiveJunctionsList[dst++] = g_ActiveJunctionsList[src];
    }
    g_ActiveJunctionCount = dst;
    Radio_ProcessScheduledAlerts();
    Road_TickMonitoredSegmentsGarbageCollector();
}

//----- (00411490) --------------------------------------------------------
void RoadNetwork_TryRegisterPedToGarbageScavenger(int16_t offset)
{
    PedEntityStruct* ped;
    LevelTrigger* trigger;

    if (!Pedestrian_GetFromId(offset)->persistenceTier)
    {
        if (!g_LevelTriggerPool[offset].is_active)
        {
            trigger = &g_LevelTriggerPool[offset];
            g_LevelTriggerPool[offset].is_active = 1;
            ped = Pedestrian_GetFromId(offset);
            trigger->linkedSegmentId = -1;
            g_LevelTriggerPool[offset].is_active = 2;
            trigger->coord.tile.x = ped->physics.worldX >> 22;
            trigger->coord.tile.y = ped->physics.worldY >> 22;
            trigger->coord.tile.z = ped->physics.worldZ >> 22;
            if (Map_AnchorCoordinateToRoad(&trigger->coord))
                g_GarbageIndexQueueBuffer[g_GarbageQueueCount++] = offset;
            else
                g_LevelTriggerPool[offset].is_active = 0;
        }
    }
}

//----- (00411540) --------------------------------------------------------
void Trigger_CancelRoadblockPursuit(int16_t entityId)
{
    int32_t matchFound;
    int16_t linkedSegmentId;
    RoadSegment* pSegment;
    const int16_t* connectionIds;
    int32_t remainingConnections;
    int16_t currentLinkedSegmentId;
    uint8_t* pScriptAiMode;
    int16_t queueIndex;
    int32_t lastQueueIndex;

    matchFound = 0;
    linkedSegmentId = g_LevelTriggerPool[entityId].linkedSegmentId;
    if (linkedSegmentId > -1)
    {
        if (linkedSegmentId < 0)
            sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, linkedSegmentId);
        if (linkedSegmentId > 0x80 || linkedSegmentId < 0)
            pSegment = 0;
        else
            pSegment = &g_RoadSegments[linkedSegmentId];
        if (pSegment)
        {
            connectionIds = pSegment->node_connections;
            /* Scan all ten connections in order, as in the retail countdown. */
            for (remainingConnections = 10; remainingConnections > 0; --remainingConnections)
            {
                if (connectionIds[10 - remainingConnections] == entityId)
                    matchFound = 1;
            }
        }
    }
    if (matchFound)
    {
        g_LevelTriggerPool[entityId].is_active = 0;
        currentLinkedSegmentId = g_LevelTriggerPool[entityId].linkedSegmentId;
        if (currentLinkedSegmentId != -1)
        {
            pScriptAiMode = &g_RoadSegments[currentLinkedSegmentId].scriptAiMode;
            if (*pScriptAiMode == AI_MODE_CRUISE)
            {
                *pScriptAiMode = (uint8_t)AI_MODE_DEACTIVATED;
                g_LevelTriggerPool[entityId].linkedSegmentId = -1;
                return;
            }
        }
        for (queueIndex = 0; queueIndex < g_GarbageQueueCount; ++queueIndex)
        {
            if (g_GarbageIndexQueueBuffer[queueIndex] == entityId)
            {
                lastQueueIndex = --g_GarbageQueueCount;
                g_LevelTriggerPool[entityId].is_active = 0;
                g_GarbageIndexQueueBuffer[queueIndex] = g_GarbageIndexQueueBuffer[lastQueueIndex];
            }
        }
    }
}

//----- (00411660) --------------------------------------------------------
void Garbage_FlagCruiserForRetirement(int16_t vehicleEntityId)
{
    VehicleEntityMaster* v1; // eax
    int16_t model_id; // cx

    v1 = Vehicle_GetFromId(vehicleEntityId);
    model_id = v1->model_id;
    if (model_id != 4
        && model_id != 32
        && model_id != 5
        && model_id != 15
        && model_id != 16
        && model_id != 3
        && v1->status != VEHICLE_STATUS_UNASSIGNED
        && !g_LevelTriggerPool[vehicleEntityId + 620].is_active)
    {
        g_LevelTriggerPool[vehicleEntityId + 620].is_active = 1;
        Garbage_QueueCleanupEvent(vehicleEntityId, v1);
    }
}

//----- (004116D0) --------------------------------------------------------
void Event_ClearEntityPathHook(int16_t vehicleId)
{
    int32_t triggerIdx; // edx
    int16_t linkedSegmentId; // ax
    int16_t segmentIdx; // eax
    uint8_t currentScriptAiMode; // bl
    int16_t queueIndex; // si
    int16_t remainingQueueCount; // di

    triggerIdx = vehicleId;
    g_LevelTriggerPool[triggerIdx].is_active = 0;
    linkedSegmentId = g_LevelTriggerPool[triggerIdx].linkedSegmentId;
    if (linkedSegmentId == -1
        || (segmentIdx = linkedSegmentId,
            currentScriptAiMode = g_RoadSegments[segmentIdx].scriptAiMode,
            currentScriptAiMode != AI_MODE_CRUISE))
    {
        queueIndex = 0;
        for (remainingQueueCount = g_GarbageQueueCount; remainingQueueCount > queueIndex; g_GarbageQueueCount = remainingQueueCount)
        {
            if (g_GarbageIndexQueueBuffer[queueIndex] == vehicleId)
            {
                --remainingQueueCount;
                g_LevelTriggerPool[vehicleId].is_active = 0;
                g_GarbageIndexQueueBuffer[queueIndex] = g_GarbageIndexQueueBuffer[remainingQueueCount];
            }
            ++queueIndex;
        }
    }
    else
    {
        g_RoadSegments[segmentIdx].scriptAiMode = (uint8_t)AI_MODE_DEACTIVATED;
        g_LevelTriggerPool[vehicleId].linkedSegmentId = -1;
    }
}

//----- (00411780) --------------------------------------------------------
bool Triggers_GetVehicleIsActive(int32_t triggerId)
{
    return g_LevelTriggerPool[triggerId + 620].is_active > 0u;
}

//----- (004117A0) --------------------------------------------------------
int Map_AnchorCoordinateToRoad(TileCoord* pCoord)
{
    int16_t v2; // si
    uint8_t x; // dl
    uint8_t y; // cl
    int v5; // edi
    int v6; // ebx
    int v7; // ebx
    int v8; // ebx
    uint8_t v9; // cl
    int v10; // ebx
    int16_t v12; // cx
    int16_t v1; // ax
    int16_t v13; // dx
    bool v14; // zf
    int16_t v15; // bx
    int16_t v16; // bx
    int16_t v17; // [esp+10h] [ebp-14h]
    int16_t v18; // [esp+10h] [ebp-14h]
    int16_t v19; // [esp+12h] [ebp-12h]
    int v20; // [esp+18h] [ebp-Ch]
    int v21; // [esp+1Ch] [ebp-8h]
    uint8_t z; // [esp+20h] [ebp-4h]

    v1 = 1;
    v2 = 0;
    v17 = 0;
    v19 = 0;
    x = pCoord->tile.x;
    z = pCoord->tile.z;
    v21 = z << 8;
    y = pCoord->tile.y;
    v5 = ((v21 + y) << 8) + x;
    v20 = g_WorldGridTileMapArray[0][0][v5] & 0xF;
    if ((unsigned int)(v20 - 1) <= 7)
    {
        switch (g_WorldGridTileMapArray[0][0][v5] & 0xF)
        {
        case 1:
            if (x)
            {
                v6 = g_WorldGridTileMapArray[0][0][v5] & 0xF;
                if ((g_WorldGridTileMapArray[-1][255][v5 + 255] & 0xF) == v20)
                {
                    pCoord->tile.x = x - 1;
                    goto LABEL_16;
                }
            }
            break;
        case 2:
            if (x != 0xFF)
            {
                v7 = g_WorldGridTileMapArray[0][0][v5] & 0xF;
                if ((g_WorldGridTileMapArray[0][0][v5 + 1] & 0xF) == v20)
                {
                    pCoord->tile.x = x + 1;
                    goto LABEL_16;
                }
            }
            break;
        case 3:
        case 5:
        case 6:
        case 7:
            break;
        case 4:
            if (y != 0xFF)
            {
                v8 = g_WorldGridTileMapArray[0][0][v5] & 0xF;
                if ((g_WorldGridTileMapArray[0][1][v5] & 0xF) == v20)
                {
                    v9 = y + 1;
                    goto LABEL_15;
                }
            }
            break;
        case 8:
            if (y)
            {
                v10 = g_WorldGridTileMapArray[0][0][v5] & 0xF;
                if ((g_WorldGridTileMapArray[-1][255][v5] & 0xF) == v20)
                {
                    v9 = y - 1;
                LABEL_15:
                    pCoord->tile.y = v9;
                LABEL_16:
                    v17 = 1;
                }
            }
            break;
        }
    }
    if (v17 == 1)
        return 1;
    v18 = 1;
    v12 = pCoord->tile.x;
    v13 = pCoord->tile.y;
    do
    {
        if ((v18 & 1) != 0)
        {
            v14 = v1 + v2 == 0;
            v2 += v1;
            v15 = v12;
            if (!v14)
            {
                while (v15 <= 0
                    || v15 >= 256
                    || v13 <= 0
                    || v13 >= 256
                    || z >= 6u
                    || (g_WorldGridTileMapArray[0][v21 + v13][v15] & 0xF) == 0)
                {
                    v15 += v1;
                    if (v2 + v12 == v15)
                        goto LABEL_31;
                }
                v19 = 1;
                v12 = v15;
            }
        LABEL_31:
            if (v19 == 1)
                break;
            v12 = v15;
        }
        else
        {
            v1 = -v1;
            v2 = -v2;
            v16 = v13;
            if (v2)
            {
                while (v12 <= 0
                    || v12 >= 256
                    || v16 <= 0
                    || v16 >= 256
                    || z >= 6u
                    || (g_WorldGridTileMapArray[0][v21 + v16][v12] & 0xF) == 0)
                {
                    v16 += v1;
                    if (v2 + v13 == v16)
                        goto LABEL_43;
                }
                v19 = 1;
                v13 = v16;
            }
        LABEL_43:
            if (v19 == 1)
                break;
            v13 = v16;
        }
        if (v19)
            goto LABEL_49;
        ++v18;
    } while (v18 <= 64);
    if (!v19)
        return 0;
LABEL_49:
    if (v12 <= 0 || v12 >= 256 || v13 <= 0 || v13 >= 256 || z >= 6u)
        goto LABEL_58;
    if ((g_WorldGridTileMapArray[0][v21 + v13][pCoord->tile.x] & 0xF) != 0)
    {
        pCoord->tile.y = v13;
        return 1;
    }
    if ((g_WorldGridTileMapArray[0][v21 + pCoord->tile.y][v12] & 0xF) != 0)
    {
        pCoord->tile.x = v12;
        return 1;
    }
    else
    {
    LABEL_58:
        pCoord->tile.x = v12;
        pCoord->tile.y = v13;
        return 1;
    }
}

//----- (00411AC0) --------------------------------------------------------
int Vehicle_SanitizeOffScreenTransform(VehicleEntityMaster* pVehicle)
{
    int32_t worldX;
    int32_t worldY;
    int16_t angle;
    int32_t anchored;
    uint8_t tileType;
    LevelTrigger anchor; /* retail frame reserves 12 bytes here (TileCoord alone is 6), as in RoadSegment_UpdateScriptAIState */

    anchored = 0;
    if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
    {
        anchor.coord.tile.x = pVehicle->physics_state.worldX >> 22;
        anchor.coord.tile.y = pVehicle->physics_state.worldY >> 22;
        anchor.coord.tile.z = pVehicle->physics_state.worldZ >> 22;
        anchored = Map_AnchorCoordinateToRoad(&anchor.coord);
        if (anchored)
        {
            worldX = (anchor.coord.tile.x << 22) + 0x200000;
            worldY = (anchor.coord.tile.y << 22) + 0x200000;
            tileType = g_WorldGridTileMapArray[0][anchor.coord.tile.y + (anchor.coord.tile.z << 8)][anchor.coord.tile.x] & 0xF;
            switch (tileType)
            {
            case 1:
                angle = 512;
                break;
            case 2:
                angle = 0;
                break;
            case 4:
                angle = 768;
                break;
            case 8:
                angle = 256;
                break;
            default:
                angle = pVehicle->physics_state.angle;
                break;
            }
            if (!Player_IsCoordinateNearViewport(worldX, worldY))
            {
                pVehicle->visualHeadingAngle = angle;
                pVehicle->cached_last_pos_x = worldX;
                pVehicle->cached_last_pos_y = worldY;
                Collision_BuildBoundingMatrix(
                    worldX,
                    worldY,
                    pVehicle->cached_last_pos_z - pVehicle->ground_elevation_baseline,
                    pVehicle->chassis_half_width,
                    pVehicle->chassis_half_length,
                    angle,
                    pVehicle->collision_filter_flags,
                    &pVehicle->collision_snapshot);
                Collision_UpdateActiveAABB(&pVehicle->collision_snapshot);
                if (Collision_CheckDynamicEntityIntersections(&pVehicle->collision_snapshot, 6u, pVehicle) == -1
                    && Collision_QueryAllFootprintObstacles(&pVehicle->collision_snapshot, 0) == -1)
                {
                    Collision_UnregisterObjectFromGrid(pVehicle, &pVehicle->physics_state);
                    pVehicle->external_impulse_state = 0;
                    pVehicle->impulse_magnitude_x = 0.0;
                    pVehicle->impulse_magnitude_y = 0.0;
                    pVehicle->front_axle_pos_x = pVehicle->cached_last_pos_x - g_SineTable[pVehicle->visualHeadingAngle] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
                    pVehicle->front_axle_pos_y = pVehicle->cached_last_pos_y - g_SineTable[pVehicle->visualHeadingAngle + 256] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
                    pVehicle->rear_axle_pos_x = pVehicle->cached_last_pos_x + g_SineTable[pVehicle->visualHeadingAngle] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
                    pVehicle->rear_axle_pos_y = pVehicle->cached_last_pos_y + g_SineTable[pVehicle->visualHeadingAngle + 256] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
                    Vehicle_UpdateGroundAlignment(pVehicle);
                    Vehicle_CommitCachedPosition(pVehicle);
                    SpatialGrid_RegisterObject(
                        SPATIAL_TYPE_VEHICLE,
                        pVehicle->vehicle_id,
                        pVehicle,
                        &pVehicle->physics_state,
                        pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY);
                }
                else
                {
                    Vehicle_SyncTransformAndMatrix(pVehicle);
                    anchored = 0;
                }
            }
        }
    }
    return anchored;
}

//----- (00411D30) --------------------------------------------------------
void RoadNetwork_DispatchVehiclePathfinder(RoadSegment* pSeg)
{
    struct VehicleEntityMaster* vehicle;
    int16_t srcX;
    int16_t srcY;
    int16_t srcZ;
    int8_t stepX;
    int8_t stepY;
    LevelTrigger* trigger;

    vehicle = pSeg->pOccupyingVehicle;
    g_pActivePursuitTargetVehicle = vehicle;
    srcX = vehicle->physics_state.worldX >> 22;
    srcY = vehicle->physics_state.worldY >> 22;
    srcZ = vehicle->physics_state.worldZ >> 22;
    switch (vehicle->binned_heading_axis)
    {
    case 1:
        stepX = 0;
        stepY = -1;
        break;
    case 2:
        stepX = 0;
        stepY = 1;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        break;
    case 8:
        stepX = 1;
        stepY = 0;
        break;
    }
    trigger = &g_LevelTriggerPool[pSeg->node_connections[pSeg->baseConnectionIndex]];
    trigger->linkedSegmentId = pSeg->segment_id;
    if (vehicle && g_ActiveProcessingSlotId < 0)
    {
        if ((g_WorldGridTileMapArray[srcZ][srcY][srcX] & 0xF)
            && (g_WorldGridTileMapArray[trigger->coord.tile.z][trigger->coord.tile.y][trigger->coord.tile.x] & 0xF))
        {
            pSeg->async_search_ticks = 0;
            g_pActivePursuitTargetVehicle = vehicle;
            G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                srcX, srcY, srcZ,
                trigger->coord.tile.x, trigger->coord.tile.y, trigger->coord.tile.z,
                3, pSeg->segment_id);
            if (!G_LastPathfindRecallStatus)
                pSeg->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            vehicle->trigger = trigger;
            pSeg->tile.x = trigger->coord.tile.x;
            pSeg->tile.y = trigger->coord.tile.y;
            pSeg->tile.z = trigger->coord.tile.z;
            vehicle->current_path_index = 0;
            if (G_LastPathfindRecallStatus == 3)
                pSeg->previousScriptAiMode = pSeg->scriptAiMode;
        }
        else
        {
            pSeg->scriptAiMode = AI_MODE_DEACTIVATED;
        }
    }
}

//----- (00411E90) --------------------------------------------------------
void RoadSegment_Clear(RoadSegment* entity)
{
    int32_t i;

    entity->controllerSlotState = 0;
    entity->isDepotSpawnedVehicle = 0;
    entity->assignedRouteId = 0;
    entity->scriptActionGroupIdx = 0;
    entity->target_tile_x = 0;
    entity->target_tile_y = 0;
    entity->target_tile_z = 0;
    entity->checkpointLoopCounter = 0;
    entity->clearanceFlagsA = 0;
    entity->clearanceFlagsB = 0;
    entity->recoveryPhaseIndex = 0;
    entity->recoveryInitialHeading = 0;
    entity->lookaheadCeiling = 0;
    entity->pathPhaseIndex = 0;
    entity->field16_0x17 = 0;
    entity->isLaneObstacleScanPending = 0;
    entity->scriptAiMode = 0;
    entity->previousScriptAiMode = AI_MODE_DEACTIVATED;
    entity->masterVehicleId = -1;
    entity->is_occupant_transitioning = 0;
    entity->baseConnectionIndex = 0;
    entity->activeConnectionCount = 0;
    memset(entity->node_connections, -1, sizeof(entity->node_connections));
    entity->async_search_ticks = 0;
    entity->field27_0x39 = 0;
    entity->pOccupyingVehicle = 0;
    entity->pathfind_origin_segment_id = -1;
    entity->distance_cache = 0;
    entity->activeWaypointIndex = -1;
    entity->evadeState = 0;
    entity->isYieldLockActive = 0;
    entity->evadeTargetHeading = 0;
    entity->scriptAiMode = 0;
    entity->isCurrentlyReversing = 0;
    entity->junctionTrackingState = 0;
    entity->savedSignalPhase = 0;
    entity->previousSignalPhase = 0;
    entity->trafficLightTileX = 0;
    entity->trafficLightTileY = 0;
    entity->trackedJunctionPoolIdx = -1;
    entity->masterEntityId = -1;
    entity->associatedHazardTriggerId = -1;
    entity->tile.x = 0;
    entity->tile.y = 0;
    entity->tile.z = 0;
    entity->field54_0x5e = -1;
    entity->attachedRoadblockBarrierId = -1;
    entity->associatedPursuitTrackerId = -1;
    entity->incident_snapshot_speed = 0;
    entity->occupantCount = 0;
    entity->field59_0x66 = 0;
    entity->suspectProximityTimer = 0;
    entity->deployingPassengerIndex = 0;
    entity->evadeHistoryRingIdx = 0;
    for (i = 0; i < 10; i++)
    {
        entity->localPathCheckArray[i].tile_x = 0;
        entity->localPathCheckArray[i].tile_y = 0;
        entity->localPathCheckArray[i].lane_heading = 0;
    }
    entity->isRoadblockActive = 0;
    entity->field65_0x8b = 0;
}

//----- (00411F90) --------------------------------------------------------
void Level_InitializeRuntimeState()
{
    int16_t i;
    int8_t j;
    int8_t k;
    int8_t m;
    int8_t n;
    TileCoord3D* station;

    i = 0;
    do
    {
        g_LevelTriggerPool[i].coord.id = i;
        g_LevelTriggerPool[i].is_active = 0;
        g_LevelTriggerPool[i].linkedSegmentId = -1;
        g_LevelTriggerPool[i].triggerMode = 0;
        g_LevelTriggerPool[i].linkedSegmentId = -1;
        i++;
    } while (i < 1020);
    j = 0;
    Game_InitializeRoadSegments();
    g_ActiveJunctionCount = 0;
    g_AmbientHazardCount = 0;
    g_ActiveMissionObjectCount = 0;
    g_QueuedBarrierCount = 0;
    g_GarbageQueueCount = 0;
    g_PoliceSpawnQueueCount = 0;
    Game_InitializeTrafficJunction();
    do
        g_ActiveMissionObjects[j++] = -1;
    while (j < 100);

    Game_SetRouteCountsToParams(&g_GameSpecialRouteCounts, &g_GamePoliceRouteCounts, &g_GameSpawnPointTable);

    g_FirstPoliceStationTileX = g_GameSpawnPointTable->police_station[0].x;
    g_FirstPoliceStationTileY = g_GameSpawnPointTable->police_station[0].y;
    g_FirstPoliceStationTileZ = g_GameSpawnPointTable->police_station[0].z;
    k = 0;
    g_ActiveFireStationCount = 0;
    g_ActivePoliceStationCount = 0;
    g_ActiveHospitalCount = 0;
    do
    {
        station = &g_GameSpawnPointTable->police_station[k];
        if (station[6].x)
            ++g_ActiveHospitalCount;
        if (station->x)
            ++g_ActivePoliceStationCount;
        if (station[24].x)
            ++g_ActiveFireStationCount;
        ++k;
    } while (k < 6);
    g_FirstHospitalTileX = g_GameSpawnPointTable->hospital[0].x;
    g_FirstHospitalTileY = g_GameSpawnPointTable->hospital[0].y;
    g_FirstHospitalTileZ = g_GameSpawnPointTable->hospital[0].z;
    m = 0;
    do
    {
        g_LaneNodes[m].x = g_GameSpawnPointTable->fire_station[m].x;
        g_LaneNodes[m].y = g_GameSpawnPointTable->fire_station[m].y;
        g_LaneNodes[m].flags = g_GameSpawnPointTable->fire_station[m].z;
        ++m;
    } while (m < 4);
    g_ActiveProcessingSlotId = -1;
    g_InitializeRuntimeStateUnknown1 = 0;
    n = 0;
    do
        g_ActiveMonitoredRoadSegments[n++] = -1;
    while (n < 4);
}

//----- (00412160) --------------------------------------------------------
int16_t RoadSegments_FindFreeDynamicSlot() // 100%
{
    int16_t result; // ax
    int16_t i; // cx

    result = -1;
    for (i = 0; i < 50; ++i)
    {
        if (result >= 0)
            break;
        if (!g_RoadSegments[i].controllerSlotState)
            result = i;
    }
    return result;
}

//----- (004121A0) --------------------------------------------------------
RoadSegment* Game_GetRoadSegment(int16_t roadSegmentId)
{
    if (roadSegmentId < 0)
        sys_FatalEngineError(ERR_ILLEGAL_SENTINEL_REQUEST, 166, roadSegmentId);
    if (roadSegmentId <= 0x80 && roadSegmentId >= 0)
        return &g_RoadSegments[roadSegmentId];
    return 0;
}

//----- (004123F0) --------------------------------------------------------
void Traffic_UpdateVehicleNavigation(VehicleEntityMaster* pVehicle)
{
    /* TU-state: several two-term conditions are written as nested ifs (identical codegen);
       the && forms shift MSVC 4.2 hidden state and flip Traffic_CheckAdaptiveCruiseQueue
       (the nested forms here also make Traffic_CheckEmergencyBrakeObstacle instruction-equivalent). */
    int16_t segmentId;
    RoadSegment* pRoad;
    int16_t worldX;
    int16_t worldY;
    int16_t worldZ;
    PlayerVoiceAudioState* pAudio;
    VehicleEntityMaster* pTargetVehicle;
    PedEntityStruct* pPed;
    TrackingTargetContext* pTracking;
    int16_t pathIndex;
    int16_t currentTileRaw;
    int16_t routeResult;
    int16_t advanceWaypoint;
    int16_t nextTileFlags;
    int16_t nextDeltaX;
    int16_t nextDeltaY;
    int16_t turnRate;
    int16_t tileDeltaX;
    int16_t tileDeltaY;
    int16_t distX;
    int16_t distY;
    int16_t currentTileHeading;
    int16_t obstacle;
    uint8_t laneAxis;
    uint8_t leftClear;
    uint8_t rightClear;
    int16_t alertCount;
    int32_t alertY;
    int32_t alertX;
    bool isSlopeTile;
    uint8_t nextTileY;
    uint8_t nextTileX;
    uint8_t startTileZ;
    uint8_t startTileX;
    uint8_t startTileY;
    int16_t forwardTileRaw;
    int16_t leftTileHeading;
    int16_t rightTileHeading;
    int16_t targetTileX;
    int16_t targetTileY;
    int16_t turnRateFar;
    int16_t inverseCardinalAxis;
    int16_t turnRateNear;
    int16_t vehicleHeadingAxis;
    int16_t lookaheadDeltaX;
    int16_t targetTileZ;
    TileCoord coord;
    int16_t slopeDeltaZ;
    int16_t lookaheadDeltaY;
    int16_t targetTileHeading;
    int16_t lookaheadTileRaw;

    rightTileHeading = 0;
    leftTileHeading = 0;
    inverseCardinalAxis = 0;
    targetTileHeading = 0;
    lookaheadTileRaw = 0;
    nextTileX = 0;
    lookaheadDeltaX = 0;
    nextTileY = 0;
    lookaheadDeltaY = 0;
    turnRateFar = 0;
    turnRateNear = 0;
    targetTileX = 0;
    g_VehicleTargetTriggerCell = pVehicle->trigger;
    segmentId = pVehicle->road_segment_id;
    targetTileY = 0;
    targetTileZ = 0;

    if (segmentId < 0)
        return;
    if (segmentId <= 0x80 && segmentId >= 0)
        pRoad = &g_RoadSegments[segmentId];
    else
        pRoad = 0;
    if (!pRoad)
        return;

    if (pVehicle->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03 || pVehicle->childAttachmentObject2)
        pVehicle->is_handbrake_active = 1;

    if (pRoad->segment_id == g_ActiveProcessingSlotId)
    {
        Vehicle_ProcessPathfindRecall(pRoad);
        return;
    }

    if (pRoad->scriptAiMode == AI_MODE_DEACTIVATED)
    {
        if (!Vehicle_IsWithinAnyPlayerView(pVehicle) && !Vehicle_HasNoAttachedChildren(pVehicle))
        {
            switch ((int8_t)pRoad->controllerSlotState)
            {
            case 1:
                Traffic_UnregisterAmbientSegment(pRoad);
                return;
            case 2:
                pRoad->scriptAiMode = AI_MODE_ABORT_DESPAWN;
                return;
            case 6:
                Pursuit_UnregisterTargetSegment(pRoad);
                return;
            case 9:
                return;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 384, (int8_t)pRoad->controllerSlotState);
                return;
            }
        }
        if (!Vehicle_GetIsStopped(pVehicle))
            return;
        Vehicle_ForceVehicleBrake(pVehicle);
        pVehicle->baseAccelerationRate = 0;
        pVehicle->current_applied_force = 0;
        return;
    }

    switch ((int8_t)pRoad->controllerSlotState)
    {
    case 1:
        g_AI_LookAheadScanDistance = 32;
        turnRateFar = 32;
        turnRateNear = 64;
        break;
    case 2:
        g_AI_LookAheadScanDistance = 36;
        turnRateFar = 32;
        turnRateNear = 64;
        break;
    case 5:
    case 6:
    case 9:
        g_AI_LookAheadScanDistance = pVehicle->chassis_half_length;
        turnRateFar = 32;
        turnRateNear = 64;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 385, (int8_t)pRoad->controllerSlotState);
        break;
    }

    switch (Vehicle_GetBinnedHeadingAxis(pVehicle))
    {
    case HEADING_NORTH:
        lookaheadDeltaX = 0;
        lookaheadDeltaY = -1;
        inverseCardinalAxis = HEADING_SOUTH;
        break;
    case HEADING_SOUTH:
        lookaheadDeltaX = 0;
        lookaheadDeltaY = 1;
        inverseCardinalAxis = HEADING_NORTH;
        break;
    case HEADING_WEST:
        lookaheadDeltaX = -1;
        lookaheadDeltaY = 0;
        inverseCardinalAxis = HEADING_EAST;
        break;
    case HEADING_EAST:
        lookaheadDeltaX = 1;
        lookaheadDeltaY = 0;
        inverseCardinalAxis = HEADING_WEST;
        break;
    }

    worldX = Vehicle_GetWorldX(pVehicle) >> 16;
    worldY = Vehicle_GetWorldY(pVehicle) >> 16;
    worldZ = Vehicle_GetWorldZ(pVehicle) >> 16;
    g_CurrentVehicleTileX = worldX >> 6;
    g_CurrentVehicleTileY = worldY >> 6;
    g_CurrentVehicleTileZ = worldZ >> 6;
    startTileY = (worldY + g_AI_LookAheadScanDistance * lookaheadDeltaY) >> 6;
    startTileZ = worldZ >> 6;
    startTileX = (worldX + g_AI_LookAheadScanDistance * lookaheadDeltaX) >> 6;

    if (pRoad->controllerSlotState == 2 && pRoad->associatedPursuitTrackerId != -1
        && g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId > -1)
    {
        pAudio = Radio_GetAudioState(g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId);
        if (!pAudio)
            return;
        switch (pAudio->eventSourceClass)
        {
        case 0:
            pTargetVehicle = Vehicle_GetFromId(pAudio->targetVehicleId);
            targetTileX = Vehicle_GetTileX(pTargetVehicle);
            targetTileY = Vehicle_GetTileY(pTargetVehicle);
            targetTileZ = (uint8_t)Vehicle_GetTileZ(pTargetVehicle);
            break;
        case 1:
            pPed = Pedestrian_GetFromId(pAudio->incidentSourceId);
            targetTileX = pPed->physics.worldX >> 22;
            targetTileY = pPed->physics.worldY >> 22;
            targetTileZ = pPed->physics.worldZ >> 22;
            break;
        case 2:
            pTracking = Train_Vehicle_GetTrackingFromTrain(pAudio->targetTrainId);
            targetTileX = pTracking->world_pos_x >> 22;
            targetTileY = pTracking->world_pos_y >> 22;
            targetTileZ = pTracking->world_pos_z_delta >> 22;
            break;
        }
        pRoad->distance_cache = max(abs(g_CurrentVehicleTileY - targetTileY), abs(g_CurrentVehicleTileX - targetTileX));
        if (!pAudio->eventSourceClass)
        {
            if (pRoad->lookaheadCeiling < 7)
            {
                if (pRoad->pOccupyingVehicle->speedModifier > 0)
                    pRoad->pOccupyingVehicle->speedModifier--;
            }
        }
    }

    if (!pRoad->evadeState)
    {
        pathIndex = Vehicle_GetVehicleCurrentPathIndex(pVehicle);
        pRoad->target_tile_x = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_x;
        pRoad->target_tile_y = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_y;
        pRoad->target_tile_z = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_z;
        if (!g_NavigationWaypointGrid[pRoad->segment_id][pathIndex + 1].tile_x)
        {
            g_WaypointDeltaX = pRoad->target_tile_x - g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_x;
            g_WaypointDeltaY = pRoad->target_tile_y - g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_y;
        }
        else
        {
            g_WaypointDeltaX = pRoad->target_tile_x - g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex + 1].tile_x;
            g_WaypointDeltaY = pRoad->target_tile_y - g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex + 1].tile_y;
        }
        pRoad->lookaheadCeiling = max(abs(g_CurrentVehicleTileY - pRoad->target_tile_y), abs(g_CurrentVehicleTileX - pRoad->target_tile_x));
        if (pRoad->pathPhaseIndex > pRoad->lookaheadCeiling)
            pRoad->pathPhaseIndex = pRoad->lookaheadCeiling;
        if (!pRoad->target_tile_x)
            pRoad->pathPhaseIndex = 0;
        if (!pRoad->pathPhaseIndex)
        {
            pRoad->pathPhaseIndex = pRoad->lookaheadCeiling;
            pRoad->clearanceFlagsA = 0;
            pRoad->clearanceFlagsB = 0;
        }
        g_DistanceToTargetTile = max(abs(g_CurrentVehicleTileY - pRoad->tile.y), abs(g_CurrentVehicleTileX - pRoad->tile.x));
        targetTileHeading = g_WorldGridTileMapArray[pRoad->target_tile_z][pRoad->target_tile_y][pRoad->target_tile_x] & 0xF;
        leftTileHeading = g_WorldGridTileMapArray[(uint8_t)g_CurrentVehicleTileZ][(uint8_t)(g_CurrentVehicleTileY - lookaheadDeltaX)]
            [(uint8_t)(g_CurrentVehicleTileX + lookaheadDeltaY)] & 0xF;
        rightTileHeading = g_WorldGridTileMapArray[(uint8_t)g_CurrentVehicleTileZ][(uint8_t)(g_CurrentVehicleTileY + lookaheadDeltaX)]
            [(uint8_t)(g_CurrentVehicleTileX - lookaheadDeltaY)] & 0xF;
        lookaheadTileRaw = g_WorldGridTileMapArray[startTileZ][startTileY][startTileX];
        nextTileY = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex + 1].tile_y;
        nextTileX = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex + 1].tile_x;
    }

    slopeDeltaZ = 0;
    currentTileRaw = g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY][g_CurrentVehicleTileX];
    vehicleHeadingAxis = g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY][g_CurrentVehicleTileX] & 0xF;
    isSlopeTile = (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY][g_CurrentVehicleTileX] & 0x80) != 0;
    if (g_CurrentVehicleTileZ < 4
        && Map_ValidateSlopeAlignment(
            Map_GetBlockTypeAtXYZ_Wrapped(g_CurrentVehicleTileX + lookaheadDeltaX, g_CurrentVehicleTileY + lookaheadDeltaY, g_CurrentVehicleTileZ + 1),
            vehicleHeadingAxis))
    {
        slopeDeltaZ = 1;
    }
    else if (isSlopeTile
        && (g_WorldGridTileMapArray[(uint8_t)(g_CurrentVehicleTileZ - 1)][(uint8_t)(g_CurrentVehicleTileY + lookaheadDeltaY)]
            [(uint8_t)(g_CurrentVehicleTileX + lookaheadDeltaX)] & 0xF))
    {
        slopeDeltaZ = -1;
    }
    forwardTileRaw = g_WorldGridTileMapArray[g_CurrentVehicleTileZ + slopeDeltaZ][g_CurrentVehicleTileY + lookaheadDeltaY]
        [g_CurrentVehicleTileX + lookaheadDeltaX];

    switch ((int8_t)pRoad->controllerSlotState)
    {
    case 1:
        routeResult = Traffic_UpdateScheduledServiceRouteAI(pRoad);
        if (pRoad->segment_id == g_ActiveProcessingSlotId || !routeResult)
            return;
        break;
    case 2:
        routeResult = RoadSegment_UpdateEntry(pRoad);
        if (pRoad->segment_id == g_ActiveProcessingSlotId || !routeResult)
            return;
        break;
    case 6:
        routeResult = AI_ProcessTacticalAmbush(pRoad);
        if (pRoad->segment_id == g_ActiveProcessingSlotId || !routeResult)
            return;
        break;
    case 9:
        routeResult = RoadSegment_UpdateScriptAIState(pRoad);
        if (pRoad->segment_id == g_ActiveProcessingSlotId || !routeResult || pVehicle->currentDriverEntityHandle == -1)
            return;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 386, (int8_t)pRoad->controllerSlotState);
        break;
    }

    if (pRoad->evadeState > 0)
    {
        Vehicle_HandleEmergencyYield(pRoad, startTileX, startTileY, startTileZ);
        if (!Vehicle_IsVisibleToAnyPlayer(pVehicle->vehicle_id) && !pVehicle->currentVelocitySigned
            && (pRoad->scriptAiMode < AI_MODE_ASYNC_PATHFIND_START || pRoad->scriptAiMode > AI_MODE_INTERCEPT_HALTED_TARGET))
        {
            switch (Vehicle_GetBinnedHeadingAxis(pVehicle))
            {
            case HEADING_NORTH:
                pVehicle->physics_state.angle = 512;
                break;
            case HEADING_SOUTH:
                pVehicle->physics_state.angle = 0;
                break;
            case HEADING_WEST:
                pVehicle->physics_state.angle = 768;
                break;
            case HEADING_EAST:
                pVehicle->physics_state.angle = 256;
                break;
            }
            pVehicle->steering_correction_rate = 0;
            pRoad->recoveryPhaseIndex = 0;
        }
        if (pRoad->associatedPursuitTrackerId != -1
            && g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId > -1)
        {
            if (max(abs(pRoad->tile.y - targetTileY), abs(pRoad->tile.x - targetTileX)) >= 12)
            {
                switch (Vehicle_WarpToTile(pVehicle, pRoad->tile.x << 22, pRoad->tile.y << 22, pRoad->tile.z << 22))
                {
                case 0:
                    pRoad->tile.x = targetTileX;
                    pRoad->tile.y = targetTileY;
                    pRoad->tile.z = targetTileZ;
                    break;
                case 2:
                    pRoad->tile.x = targetTileX;
                    pRoad->tile.y = targetTileY;
                    pRoad->tile.z = targetTileZ;
                    pRoad->lookaheadCeiling = 0;
                    pRoad->pathPhaseIndex = 0;
                    break;
                }
            }
            if (!vehicleHeadingAxis)
            {
                coord.tile.x = pVehicle->physics_state.worldX >> 22;
                coord.tile.y = pVehicle->physics_state.worldY >> 22;
                coord.tile.z = pVehicle->physics_state.worldZ >> 22;
                if (Map_AnchorCoordinateToRoad(&coord))
                {
                    switch (Vehicle_WarpToTile(pVehicle, coord.tile.x << 22, coord.tile.y << 22, coord.tile.z << 22))
                    {
                    case 0:
                    case 1:
                        Vehicle_SanitizeOffScreenTransform(pVehicle);
                        break;
                    case 2:
                        Vehicle_AddOneToCurrentVelocity(pVehicle);
                        break;
                    }
                }
            }
        }
        return;
    }

    if (pRoad->lookaheadCeiling <= 2)
    {
        advanceWaypoint = 1;
        if (pRoad->lookaheadCeiling > 0 && pRoad->lookaheadCeiling <= 2)
        {
            if ((pRoad->target_tile_y == startTileY && Vehicle_GetBinnedHeadingAxis(pVehicle) >= 4)
                || (pRoad->target_tile_x == startTileX && Vehicle_GetBinnedHeadingAxis(pVehicle) <= 2))
            {
                advanceWaypoint = 1;
            }
            else if ((pRoad->target_tile_y == startTileY && Vehicle_GetBinnedHeadingAxis(pVehicle) <= 2)
                || (pRoad->target_tile_x == startTileX && Vehicle_GetBinnedHeadingAxis(pVehicle) >= 4))
            {
                advanceWaypoint = 0;
            }
        }
        if ((pRoad->target_tile_x == startTileX && pRoad->target_tile_y == startTileY && pRoad->target_tile_z == startTileZ)
            || (!advanceWaypoint && (lookaheadTileRaw & targetTileHeading & 0xF) && !pVehicle->steering_correction_rate)
            || (pRoad->target_tile_x == g_CurrentVehicleTileX && pRoad->target_tile_y == g_CurrentVehicleTileY))
        {
            pRoad->lookaheadCeiling = 0;
            pRoad->pathPhaseIndex = 0;
            pRoad->recoveryPhaseIndex = 0;
            Vehicle_AddOneToCurrentPathIndex(pVehicle);
            pRoad->isLaneObstacleScanPending = 0;
            if (!nextTileX)
            {
                if (pRoad->controllerSlotState == 5)
                {
                    Vehicle_SetCurrentPathIndexZero(pVehicle);
                    pathIndex = Vehicle_GetVehicleCurrentPathIndex(pVehicle);
                    pRoad->tile.x = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_x;
                    pRoad->tile.y = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_y;
                    pRoad->tile.z = g_NavigationWaypointGrid[pRoad->pathfind_origin_segment_id][pathIndex].tile_z;
                }
                else
                {
                    if ((Vehicle_GetBinnedHeadingAxis(pVehicle) & vehicleHeadingAxis) || (vehicleHeadingAxis & inverseCardinalAxis))
                        return;
                    pVehicle->currentVelocitySigned = 2;
                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                    pVehicle->steering_correction_rate = 32;
                    pVehicle->is_auto_aligning = 0;
                    pVehicle->baseSteeringLimit = 32;
                    pVehicle->ai_lane_steering_state = 0;
                    pRoad->isCurrentlyReversing = 2;
                }
            }
            else if (nextTileX)
            {
                nextTileFlags = g_WorldGridTileMapArray[pRoad->target_tile_z][nextTileY][nextTileX] & 0xF;
                if (g_DistanceToTargetTile <= 1)
                {
                    if ((nextTileFlags & inverseCardinalAxis) == inverseCardinalAxis)
                    {
                        Vehicle_AddOneToCurrentPathIndex(pVehicle);
                        pRoad->lookaheadCeiling = 0;
                        pRoad->pathPhaseIndex = 0;
                        return;
                    }
                }
                if (g_DistanceToTargetTile <= 5)
                {
                    if (!Traffic_ResolveSpatialOverlap(nextTileX << 22, nextTileY << 22, pVehicle))
                    {
                        Vehicle_AddOneToCurrentPathIndex(pVehicle);
                        pRoad->lookaheadCeiling = 0;
                        pRoad->pathPhaseIndex = 0;
                        return;
                    }
                }
                if (pRoad->controllerSlotState == 5)
                {
                    if (pRoad->target_tile_x == nextTileX && pRoad->target_tile_y == nextTileY)
                    {
                        Vehicle_AddOneToCurrentPathIndex(pVehicle);
                        pRoad->lookaheadCeiling = 0;
                        pRoad->pathPhaseIndex = 0;
                        if (advanceWaypoint == 1 && ++pRoad->checkpointLoopCounter == 4)
                        {
                            pRoad->scriptAiMode = ROAD_MODE_02;
                            pRoad->checkpointLoopCounter = 0;
                        }
                    }
                }
                nextDeltaX = abs(nextTileX - startTileX);
                nextDeltaY = abs(nextTileY - startTileY);
                if (nextDeltaX + nextDeltaY == 1)
                {
                    Vehicle_CancelLaneAlignment(pVehicle);
                    if (!pVehicle->speedModifier)
                    {
                        if (pVehicle->braking_deceleration_limit < pVehicle->currentVelocitySigned)
                            Vehicle_ForceBrakingVelocityCap(pVehicle);
                    }
                    turnRate = turnRateNear;
                }
                else
                {
                    if (!pVehicle->steering_correction_rate)
                    {
                        Vehicle_CancelLaneAlignment(pVehicle);
                        if (!pVehicle->speedModifier)
                        {
                            if (pVehicle->braking_deceleration_limit < pVehicle->currentVelocitySigned)
                                Vehicle_ForceBrakingVelocityCap(pVehicle);
                        }
                    }
                    turnRate = turnRateFar;
                }
                switch (pVehicle->binned_heading_axis)
                {
                case HEADING_NORTH:
                    if (nextDeltaY <= nextDeltaX && nextDeltaX >= 2)
                    {
                        if (startTileX < nextTileX)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                pVehicle->baseSteeringLimit = -32;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 4))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        if (startTileX > nextTileX)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 8))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    break;
                case HEADING_SOUTH:
                    if (nextDeltaY <= nextDeltaX && nextDeltaX >= 2)
                    {
                        if (startTileX < nextTileX)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 4))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        if (startTileX > nextTileX)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 8))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    break;
                case HEADING_WEST:
                    if (nextDeltaY >= nextDeltaX && nextDeltaY >= 2)
                    {
                        if (startTileY < nextTileY)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 1))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        if (startTileY > nextTileY)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 2))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    break;
                case HEADING_EAST:
                    if (nextDeltaY >= nextDeltaX && nextDeltaY >= 2)
                    {
                        if (startTileY < nextTileY)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 1))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        if (startTileY > nextTileY)
                        {
                            if (turnRateNear == turnRate)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->currentVelocitySigned = 2;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            else
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                            }
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) != 1
                                || !Traffic_CheckAdaptiveCruiseQueue(startTileX, startTileY, startTileZ, pVehicle, 2))
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    break;
                }
            }
        }
    }

    Vehicle_CheckLaneAlignmentBreakout(pVehicle);
    if (!pRoad->target_tile_x)
    {
        if (!Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
        {
            if (!pRoad->isCurrentlyReversing)
                Vehicle_ForceVehicleBrake(pVehicle);
        }
    }
    if (((int8_t)pRoad->controllerSlotState <= 2 || pRoad->controllerSlotState == 6) && (int8_t)pRoad->recoveryPhaseIndex > 0)
        Vehicle_ExecuteReverseRecovery(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ);
    currentTileHeading = currentTileRaw & 0xF;
    if (!currentTileHeading && pRoad->controllerSlotState != 2 && !vehicleHeadingAxis && !isSlopeTile)
    {
        if (pRoad->controllerSlotState != 9)
        {
            switch (Vehicle_WarpToTile(pVehicle, pRoad->tile.x << 22, pRoad->tile.y << 22, pRoad->tile.z << 22))
            {
            case 0:
                if (!Vehicle_SanitizeOffScreenTransform(pVehicle))
                    pRoad->scriptAiMode = AI_MODE_DEACTIVATED;
                break;
            case 1:
                Vehicle_SanitizeOffScreenTransform(pVehicle);
                break;
            }
        }
        else
        {
            coord.tile.x = pVehicle->physics_state.worldX >> 22;
            coord.tile.y = pVehicle->physics_state.worldY >> 22;
            coord.tile.z = pVehicle->physics_state.worldZ >> 22;
            if (Map_AnchorCoordinateToRoad(&coord))
            {
                switch (Vehicle_WarpToTile(pVehicle, coord.tile.x << 22, coord.tile.y << 22, coord.tile.z << 22))
                {
                case 0:
                case 1:
                    Vehicle_SanitizeOffScreenTransform(pVehicle);
                    break;
                case 2:
                    Vehicle_AddOneToCurrentVelocity(pVehicle);
                    break;
                }
            }
        }
    }

    switch ((int8_t)pRoad->isCurrentlyReversing)
    {
    case 0:
        if (g_DistanceToTargetTile <= 3)
        {
            if (pRoad->pathPhaseIndex < pRoad->lookaheadCeiling)
                Vehicle_ForceVehicleBrake(pVehicle);
        }
        if (!Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
        {
            if (vehicleHeadingAxis == inverseCardinalAxis)
            {
                tileDeltaX = pRoad->target_tile_x - g_CurrentVehicleTileX;
                tileDeltaY = pRoad->target_tile_y - g_CurrentVehicleTileY;
                if ((Vehicle_GetBinnedHeadingAxis(pVehicle) == HEADING_NORTH && tileDeltaY > 0)
                    || (Vehicle_GetBinnedHeadingAxis(pVehicle) == HEADING_SOUTH && tileDeltaY < 0)
                    || (Vehicle_GetBinnedHeadingAxis(pVehicle) == HEADING_WEST && tileDeltaX > 0)
                    || (Vehicle_GetBinnedHeadingAxis(pVehicle) == HEADING_EAST && tileDeltaX < 0))
                {
                    pRoad->recoveryPhaseIndex = 1;
                }
            }
        }
        if (pRoad->pathPhaseIndex + 5 < pRoad->lookaheadCeiling)
        {
            if (vehicleHeadingAxis == inverseCardinalAxis)
                pRoad->recoveryPhaseIndex = 1;
            else
                Vehicle_AI_DispatchPathfindRequest(pRoad);
        }
        if (pRoad->target_tile_x != startTileX)
        {
            if (pRoad->target_tile_y != startTileY)
            {
                if (vehicleHeadingAxis == inverseCardinalAxis)
                    pRoad->isLaneObstacleScanPending = 1;
            }
        }
        break;
    case 2:
        if (!Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
            pRoad->isCurrentlyReversing = 3;
        break;
    case 3:
        if (Vehicle_GetAngle(pVehicle) % 256 == 0 || !Vehicle_GetIsStopped(pVehicle))
            pRoad->isCurrentlyReversing = 0;
        break;
    }

    if (pRoad->target_tile_x && !Vehicle_IsSteeringCorrectionRateNonZero(pVehicle) && Vehicle_GetIsStopped(pVehicle) == 1)
    {
        if (pRoad->isLaneObstacleScanPending == 1 || pRoad->controllerSlotState == 5)
        {
            Traffic_EvaluateLookAheadObstacles(
                pRoad,
                g_CurrentVehicleTileX + lookaheadDeltaY - 2 * lookaheadDeltaX,
                g_CurrentVehicleTileY - 2 * lookaheadDeltaY - lookaheadDeltaX,
                g_CurrentVehicleTileZ,
                2);
            Traffic_EvaluateLookAheadObstacles(
                pRoad,
                g_CurrentVehicleTileX - 2 * lookaheadDeltaX - lookaheadDeltaY,
                g_CurrentVehicleTileY + lookaheadDeltaX - 2 * lookaheadDeltaY,
                g_CurrentVehicleTileZ,
                2);
        }
        if (pRoad->lookaheadCeiling < 10 || vehicleHeadingAxis == inverseCardinalAxis)
        {
            pVehicle->alignment_tolerance = 8;
            distX = abs(g_CurrentVehicleTileX - pRoad->target_tile_x);
            distY = abs(g_CurrentVehicleTileY - pRoad->target_tile_y);
            switch (pVehicle->binned_heading_axis)
            {
            case HEADING_NORTH:
                if (!distY)
                {
                    if (pRoad->target_tile_x < g_CurrentVehicleTileX)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 4) == 1)
                        {
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->ai_lane_steering_state = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            if (!Traffic_CheckAdaptiveCruiseQueue(pRoad->target_tile_x, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 8))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY - 1, g_CurrentVehicleTileZ, pVehicle, 4) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    else if (pRoad->target_tile_x > g_CurrentVehicleTileX)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 8) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (!Traffic_CheckAdaptiveCruiseQueue(pRoad->target_tile_x, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 4))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY - 1, g_CurrentVehicleTileZ, pVehicle, 8) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                }
                else if (Vehicle_GetAiLaneSteeringState(pVehicle) <= 2)
                {
                    if (pRoad->target_tile_x < g_CurrentVehicleTileX
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 1, g_CurrentVehicleTileY + 2, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 4);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                    else if (pRoad->target_tile_x > g_CurrentVehicleTileX
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX + 1, g_CurrentVehicleTileY + 2, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 3);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                }
                break;
            case HEADING_SOUTH:
                if (!distY)
                {
                    if (pRoad->target_tile_x < g_CurrentVehicleTileX)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 4) == 1)
                        {
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->ai_lane_steering_state = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            if (!Traffic_CheckAdaptiveCruiseQueue(pRoad->target_tile_x, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 8))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY + 1, g_CurrentVehicleTileZ, pVehicle, 4) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    else if (pRoad->target_tile_x > g_CurrentVehicleTileX)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 8) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (!Traffic_CheckAdaptiveCruiseQueue(pRoad->target_tile_x, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, inverseCardinalAxis))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY + 1, g_CurrentVehicleTileZ, pVehicle, 8) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                }
                else if (Vehicle_GetAiLaneSteeringState(pVehicle) <= 2)
                {
                    if (pRoad->target_tile_x > g_CurrentVehicleTileX
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX + 1, g_CurrentVehicleTileY - 2, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 4);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                    else if (pRoad->target_tile_x < g_CurrentVehicleTileX
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 1, g_CurrentVehicleTileY - 2, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 3);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                }
                break;
            case HEADING_WEST:
                if (!distX)
                {
                    if (pRoad->target_tile_y < g_CurrentVehicleTileY)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 1) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (Traffic_CheckAdaptiveCruiseQueue(g_CurrentVehicleTileX, pRoad->target_tile_y, g_CurrentVehicleTileZ, pVehicle, 2))
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                            else
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX - 1, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 1) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    if (pRoad->target_tile_y > g_CurrentVehicleTileY)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 2) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (!Traffic_CheckAdaptiveCruiseQueue(g_CurrentVehicleTileX, pRoad->target_tile_y, g_CurrentVehicleTileZ, pVehicle, 1))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX - 1, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 2) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                }
                else if (Vehicle_GetAiLaneSteeringState(pVehicle) <= 2)
                {
                    if (pRoad->target_tile_y > g_CurrentVehicleTileY
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX + 2, g_CurrentVehicleTileY + 1, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 4);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                    else if (pRoad->target_tile_y < g_CurrentVehicleTileY
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX + 2, g_CurrentVehicleTileY - 1, g_CurrentVehicleTileZ, 2))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 3);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                }
                break;
            case HEADING_EAST:
                if (!distX)
                {
                    if (pRoad->target_tile_y < g_CurrentVehicleTileY)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 1) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (Traffic_CheckAdaptiveCruiseQueue(g_CurrentVehicleTileX, pRoad->target_tile_y, g_CurrentVehicleTileZ, pVehicle, 2))
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                            else
                                Vehicle_ForceVehicleBrake(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX + 1, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 1) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = 32;
                            pVehicle->baseSteeringLimit = 32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                    if (pRoad->target_tile_y > g_CurrentVehicleTileY)
                    {
                        if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 2) == 1)
                        {
                            pVehicle->currentVelocitySigned = 2;
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            if (!Traffic_CheckAdaptiveCruiseQueue(g_CurrentVehicleTileX, pRoad->target_tile_y, g_CurrentVehicleTileZ, pVehicle, 1))
                                Vehicle_ForceVehicleBrake(pVehicle);
                            else
                                Vehicle_SetEmergencyBrakingZero(pVehicle);
                        }
                        else if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX + 1, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, 2) == 1)
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_AddOneToCurrentPathIndex(pVehicle);
                            pRoad->pathPhaseIndex = 0;
                            pRoad->lookaheadCeiling = 0;
                        }
                        else
                        {
                            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                            pVehicle->currentVelocitySigned = 5;
                            pVehicle->is_auto_aligning = 0;
                            pVehicle->steering_correction_rate = -32;
                            pVehicle->baseSteeringLimit = -32;
                            pVehicle->ai_lane_steering_state = 0;
                            Vehicle_ForceVehicleBrake(pVehicle);
                        }
                    }
                }
                else if (Vehicle_GetAiLaneSteeringState(pVehicle) <= 2)
                {
                    if (pRoad->target_tile_y > g_CurrentVehicleTileY
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 2, g_CurrentVehicleTileY + 1, g_CurrentVehicleTileZ, 4))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 3);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                    else if (pRoad->target_tile_y < g_CurrentVehicleTileY
                        && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 2, g_CurrentVehicleTileY - 1, g_CurrentVehicleTileZ, 4))
                    {
                        Vehicle_SetAiLaneSteeringState(pVehicle, 4);
                        pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
                        pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
                    }
                }
                break;
            }
        }
    }

    if (pRoad->controllerSlotState == 9)
    {
        alertX = g_CurrentVehicleTileX << 6;
        alertY = g_CurrentVehicleTileY << 6;
        alertCount = 12;
        do
        {
            SpatialGrid_BroadcastAlertArea(alertX, alertY, g_CurrentVehicleTileZ << 6, 5, pVehicle->vehicle_id, 0);
            alertX += lookaheadDeltaX << 6;
            alertY += lookaheadDeltaY << 6;
        } while (--alertCount);
    }
    else
    {
        SpatialGrid_BroadcastAlertArea(
            g_CurrentVehicleTileX << 6,
            g_CurrentVehicleTileY << 6,
            g_CurrentVehicleTileZ << 6,
            2,
            pVehicle->vehicle_id,
            1);
    }

    obstacle = 0;
    laneAxis = 0;
    leftClear = 1;
    rightClear = 1;
    if (!Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
    {
        if (!(forwardTileRaw & 0xF) && !isSlopeTile)
        {
            switch (currentTileHeading + 16 * Vehicle_GetBinnedHeadingAxis(pVehicle))
            {
            case 20:
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->pathPhaseIndex = pRoad->lookaheadCeiling + 1;
                break;
            case 40:
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->pathPhaseIndex = pRoad->lookaheadCeiling + 1;
                break;
            case 66:
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->pathPhaseIndex = pRoad->lookaheadCeiling + 1;
                break;
            case 129:
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->pathPhaseIndex = pRoad->lookaheadCeiling + 1;
                break;
            case 24:
            case 36:
            case 65:
            case 130:
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->steering_correction_rate = -32;
                pVehicle->baseSteeringLimit = -32;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->pathPhaseIndex = pRoad->lookaheadCeiling + 1;
                break;
            }
        }
        obstacle = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, 0);
        if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - lookaheadDeltaX][g_CurrentVehicleTileX + lookaheadDeltaY] & 0x70) == 0x20)
            leftClear = Traffic_EvaluateLookAheadObstacles(
                pRoad,
                g_CurrentVehicleTileX + lookaheadDeltaY - lookaheadDeltaX,
                g_CurrentVehicleTileY - lookaheadDeltaY - lookaheadDeltaX,
                g_CurrentVehicleTileZ,
                5);
        if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY + lookaheadDeltaX][g_CurrentVehicleTileX - lookaheadDeltaY] & 0x70) == 0x20)
            rightClear = Traffic_EvaluateLookAheadObstacles(
                pRoad,
                g_CurrentVehicleTileX - lookaheadDeltaY - lookaheadDeltaX,
                g_CurrentVehicleTileY + lookaheadDeltaX - lookaheadDeltaY,
                g_CurrentVehicleTileZ,
                5);
        if (obstacle)
        {
            SpatialGrid_PurgeLinearCorridor(
                g_CurrentVehicleTileX << 6,
                g_CurrentVehicleTileY << 6,
                g_CurrentVehicleTileZ << 6,
                pVehicle->vehicle_id,
                obstacle,
                lookaheadDeltaX,
                lookaheadDeltaY);
        }
        else if (vehicleHeadingAxis == inverseCardinalAxis && !rightClear)
        {
            pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
            pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
            Vehicle_SetLaneStreetStateThree(pVehicle);
        }
    }
    else
    {
        switch (Vehicle_GetLockedLaneAxis(pVehicle))
        {
        case 1:
            if (Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
                laneAxis = 4;
            else
                laneAxis = 8;
            break;
        case 2:
            if (Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
                laneAxis = 8;
            else
                laneAxis = 4;
            break;
        case 4:
            if (Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
                laneAxis = 2;
            else
                laneAxis = 1;
            break;
        case 8:
            if (Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
                laneAxis = 1;
            else
                laneAxis = 2;
            break;
        }
        if (vehicleHeadingAxis & laneAxis)
        {
            if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, laneAxis) == 1)
            {
                obstacle = 0;
            }
            else
            {
                if (Vehicle_AI_LookaheadWarp(pVehicle, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ))
                    return;
                if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
                    Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, -1);
                obstacle = 3;
            }
        }
    }

    if ((!obstacle || (obstacle > 2 && !Vehicle_GetIsStopped(pVehicle))) && !pRoad->is_occupant_transitioning)
    {
        if (!pRoad->recoveryPhaseIndex && pVehicle->aiActionOverrideState != 2)
        {
            if (pVehicle->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03 && !Vehicle_IsWithinAnyPlayerView(pVehicle)
                && !Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
            {
                Vehicle_SetCurrentVelocitySigned(pVehicle, Vehicle_GetMaxSpeed(pVehicle));
            }
            else if (!Vehicle_GetIsStopped(pVehicle))
            {
                pVehicle->aiActionOverrideState = 0;
                pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
            }
            else if (pVehicle->max_speed > pVehicle->currentVelocitySigned
                && (!pVehicle->steering_correction_rate || pVehicle->braking_deceleration_limit > pVehicle->currentVelocitySigned))
            {
                pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
                pVehicle->is_handbrake_active = 1;
            }
            Vehicle_SetEmergencyBrakingZero(pVehicle);
        }
    }
    else if (Vehicle_GetIsStopped(pVehicle))
    {
        if (pVehicle->currentVelocitySigned > 20)
            Vehicle_SubtractOneToCurrentVelocity(pVehicle);
        if (vehicleHeadingAxis)
        {
            if (obstacle <= 5)
            {
                if (pVehicle->currentVelocitySigned > 8)
                    Vehicle_SubtractOneToCurrentVelocity(pVehicle);
            }
            if (obstacle <= 3)
            {
                if (pVehicle->currentVelocitySigned > 8)
                {
                    Vehicle_ForceVehicleBrake(pVehicle);
                    Vehicle_SetCurrentAppliedForceZero(pVehicle);
                }
                else
                {
                    Vehicle_SubtractOneToCurrentVelocity(pVehicle);
                }
            }
            if (obstacle <= 2)
            {
                Vehicle_ForceVehicleBrake(pVehicle);
                Vehicle_SetCurrentAppliedForceZero(pVehicle);
            }
        }
        if (pRoad->controllerSlotState == 2)
        {
            if (pRoad->scriptAiMode == AI_MODE_CRUISE)
                obstacle = Vehicle_AI_ScanPathObstacles3D(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, 5);
        }
        if (obstacle)
        {
            if (pRoad->controllerSlotState != 9)
            {
                Vehicle_SetPreviousWorldPositionFromCurrent(pVehicle);
                pVehicle->alignment_tolerance = 8;
                if (!leftClear && !rightClear)
                {
                    if (Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTileHeading)
                        Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                    else if (Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTileHeading)
                        Vehicle_SetLaneStreetStateThree(pVehicle);
                }
                else if (!leftClear && Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTileHeading)
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                else if (!rightClear && Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTileHeading)
                    Vehicle_SetLaneStreetStateThree(pVehicle);
                else if (rightClear < leftClear && leftClear >= obstacle && Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTileHeading)
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                else if (rightClear > leftClear && obstacle + 2 < rightClear && Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTileHeading)
                    Vehicle_SetLaneStreetStateThree(pVehicle);
                if (((!leftClear && rightClear <= obstacle) || (leftClear > obstacle && rightClear < leftClear))
                    && pRoad->controllerSlotState != 5
                    && !(uint8_t)Traffic_EvaluateLookAheadObstacles(
                        pRoad,
                        g_CurrentVehicleTileX + lookaheadDeltaY - 2 * lookaheadDeltaX,
                        g_CurrentVehicleTileY - 2 * lookaheadDeltaY - lookaheadDeltaX,
                        g_CurrentVehicleTileZ,
                        10))
                {
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                }
            }
        }
    }
    else
    {
        if (Vehicle_AI_LookaheadWarp(pVehicle, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ) == 1)
            return;
        if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
            obstacle = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, -1);
    }

    if (Vehicle_GetAiLaneSteeringState(pVehicle) > 2)
    {
        if (Vehicle_GetCurrentVelocity(pVehicle) < 8 && obstacle > 3)
        {
            Vehicle_AddOneToCurrentVelocity(pVehicle);
            Vehicle_SetCurrentAppliedForceFromBaseAccelerationRate(pVehicle);
            Vehicle_SetEmergencyBrakingZero(pVehicle);
        }
    }
}
/* Orphan comments:
TODO: if (std::abs(Angle) == 0 || Vehicle_GetIsStopped(pVehicle))
*/

//----- (00415470) --------------------------------------------------------
void Vehicle_AI_DispatchPathfindRequest(RoadSegment* param_1)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // edi
    int32_t v2; // edx
    int32_t v3; // ebx
    uint8_t target_tile_y; // cl
    uint8_t srcZ; // [esp+10h] [ebp-8h]
    uint8_t srcZ_1; // [esp+11h] [ebp-7h]
    uint8_t srcZ_2; // [esp+12h] [ebp-6h]
    uint8_t srcZ_3; // [esp+13h] [ebp-5h]

    pOccupyingVehicle = param_1->pOccupyingVehicle;
    v2 = pOccupyingVehicle->physics_state.worldX >> 22;
    v3 = pOccupyingVehicle->physics_state.worldY >> 22;
    srcZ_3 = pOccupyingVehicle->physics_state.worldZ >> 22;
    if (param_1->controllerSlotState == 2 && param_1->scriptAiMode == AI_MODE_CRUISE)
    {
        target_tile_y = param_1->target_tile_y;
        param_1->tile.x = param_1->target_tile_x;
        param_1->tile.y = target_tile_y;
        param_1->tile.z = param_1->target_tile_z;
    }
    srcZ_2 = param_1->tile.x;
    srcZ_1 = param_1->tile.y;
    srcZ = param_1->tile.z;
    if ((g_WorldGridTileMapArray[0][(uint8_t)v3 + (srcZ_3 << 8)][(uint8_t)v2] & 0xF) != 0
        && (g_WorldGridTileMapArray[0][srcZ_1 + (srcZ << 8)][srcZ_2] & 0xF) != 0)
    {
        if (g_ActiveProcessingSlotId < 0)
        {
            param_1->async_search_ticks = 0;
            pOccupyingVehicle->currentVelocitySigned = 0;
            G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                v2,
                v3,
                srcZ_3,
                srcZ_2,
                srcZ_1,
                srcZ,
                3u,
                param_1->segment_id);
            pOccupyingVehicle->current_path_index = 1;
            param_1->lookaheadCeiling = 0;
            param_1->pathPhaseIndex = 0;
        }
        else
        {
            pOccupyingVehicle->is_emergency_braking = 1;
        }
    }
}

//----- (004155C0) --------------------------------------------------------
void Vehicle_ExecuteReverseRecovery(RoadSegment* pRoad, int16_t worldX, int16_t worldY, int16_t worldZ)
{
    int16_t heading;
    int8_t phase;
    int32_t stepX;
    int32_t stepY;
    int32_t clear;
    int32_t probeX;
    int32_t probeY;
    int32_t probeZ;
    int32_t checkX;
    int32_t checkY;
    int32_t i;
    uint8_t tile;
    VehicleEntityMaster* pVehicle;

    stepX = 0;
    stepY = 0;
    if (pRoad->controllerSlotState != 2 && pRoad->controllerSlotState != 1)
        pRoad->recoveryPhaseIndex = 1;
    pVehicle = pRoad->pOccupyingVehicle;
    heading = pVehicle->binned_heading_axis;
    switch (heading)
    {
    case HEADING_NORTH:
        stepX = 0;
        stepY = -1;
        break;
    case HEADING_SOUTH:
        stepX = 0;
        stepY = 1;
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
    phase = pRoad->recoveryPhaseIndex;
    if (phase > 16)
    {
        if (pVehicle->steering_correction_rate && pVehicle->is_auto_aligning <= 256)
        {
            phase++;
            pRoad->recoveryPhaseIndex = phase;
            if (phase > 50)
            {
                pRoad->recoveryPhaseIndex = 0;
                pVehicle->steering_correction_rate = 0;
                pVehicle->is_auto_aligning = 0;
                pRoad->isCurrentlyReversing = 0;
            }
        }
        else
        {
            pRoad->isCurrentlyReversing = 0;
            pVehicle->steering_correction_rate = 0;
            pRoad->recoveryPhaseIndex = 0;
            if ((int8_t)pRoad->junctionTrackingState <= 4)
                pRoad->junctionTrackingState = 4;
        }
    }
    else if (phase > 10)
    {
        if (phase == 16)
        {
            probeX = pVehicle->physics_state.worldX + (stepX << 22);
            probeY = pVehicle->physics_state.worldY + (stepY << 22);
            probeZ = pVehicle->physics_state.worldZ;
            clear = 1;
            if (!Collision_RaycastObstacleCheck(probeX, probeY, probeZ, &pVehicle->vehicle_id))
                clear = 0;
            if (Collision_RaycastObstacleCheck(probeX, probeY, probeZ, &pVehicle->vehicle_id) == 1 && clear != 0)
            {
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->currentVelocitySigned = 5;
                pVehicle->ai_lane_steering_state = 0;
                pRoad->recoveryPhaseIndex = 17;
                pRoad->recoveryInitialHeading = pVehicle->binned_heading_axis;
            }
            else
            {
                pVehicle->currentVelocitySigned = 0;
            }
        }
        else
        {
            pRoad->recoveryPhaseIndex = phase + 1;
            pVehicle->currentVelocitySigned = 0;
        }
    }
    else if (phase > 1)
    {
        if (pRoad->recoveryInitialHeading != heading)
        {
            pRoad->recoveryPhaseIndex = phase + 1;
        }
        else
        {
            pRoad->recoveryPhaseIndex = 0;
            pRoad->isCurrentlyReversing = 0;
        }
    }
    else if (phase == 1)
    {
        if (Vehicle_IsVisibleToAnyPlayer(pVehicle->vehicle_id) == 1)
        {
            clear = 1;
            for (i = 1; i <= 5; i++)
            {
                checkX = worldX - stepX * i;
                checkY = worldY - stepY * i;
                probeZ = pVehicle->physics_state.worldZ;
                if (checkX > 0 && checkX < 255 && checkY > 0 && checkY < 255)
                {
                    tile = g_WorldGridTileMapArray[worldZ][worldY - stepY * i][worldX - stepX * i];
                    probeX = ((worldX - stepX * i) << 22) + 0x200000;
                    probeY = ((worldY - stepY * i) << 22) + 0x200000;
                    if ((int32_t)(probeX & 0xFFC00000) <= 0 || (int32_t)(probeX & 0xFFC00000) >= 0x40000000
                        || (int32_t)(probeY & 0xFFC00000) <= 0 || (int32_t)(probeY & 0xFFC00000) >= 0x40000000)
                        break;
                    if (!SpatialGrid_IsAreaClearOfVehicles(probeX, probeY, probeZ, pVehicle) || (tile & 0x70) != 0x20)
                        clear = 0;
                }
            }
            if (!SpatialGrid_IsAreaClearOfVehicles(
                    ((worldX - stepY - stepX) << 22) + 0x200000,
                    ((worldY - stepY + stepX) << 22) + 0x200000,
                    pVehicle->physics_state.worldZ,
                    pVehicle))
                clear = 0;
            tile = g_WorldGridTileMapArray[worldZ][worldY - stepY + stepX][worldX - stepY - stepX];
            if (clear == 1 && (tile & 0x70) == 0x20)
            {
                pVehicle->currentVelocitySigned = -4;
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = -32;
                pRoad->recoveryPhaseIndex = 2;
                pRoad->recoveryInitialHeading = pVehicle->binned_heading_axis;
                pVehicle->is_handbrake_active = 1;
                pRoad->isCurrentlyReversing = 1;
            }
            else
            {
                pRoad->recoveryPhaseIndex = 0;
                pRoad->isCurrentlyReversing = 0;
            }
        }
        else
        {
            Vehicle_ForceInstantUTurn(pVehicle);
            pRoad->recoveryPhaseIndex = 0;
            pRoad->isCurrentlyReversing = 0;
        }
    }
}

//----- (00415A60) --------------------------------------------------------
void Vehicle_ProcessPathfindRecall(RoadSegment* param_1)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // esi
    int8_t previousScriptAiMode; // al
    int8_t v3; // al

    pOccupyingVehicle = param_1->pOccupyingVehicle;
    G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(0, 0, 0, 0, 0, 0, 0, param_1->segment_id);
    if (g_TrafficDebugLoggingEnabled)
    {
        g_TrafficLogFileHandle = fopen(s_TrafficDiagLogPath, "a");
        fprintf(g_TrafficLogFileHandle, "\n[%d RECALL]=%d", param_1->segment_id, G_LastPathfindRecallStatus);
        fclose(g_TrafficLogFileHandle);
    }
    switch (G_LastPathfindRecallStatus)
    {
    case 0:
        param_1->evadeState = 1;
        param_1->scriptAiMode = AI_MODE_DEACTIVATED;
        param_1->async_search_ticks = 0;
        break;
    case 1:
        previousScriptAiMode = param_1->previousScriptAiMode;
        if (previousScriptAiMode)
            param_1->scriptAiMode = previousScriptAiMode;
        pOccupyingVehicle->current_path_index = 0;
        if (!param_1->is_occupant_transitioning)
        {
            pOccupyingVehicle->hasCollision = 1;
            if (param_1->activeWaypointIndex == -1)
                param_1->activeWaypointIndex = param_1->pathfind_origin_segment_id;
            param_1->pathfind_origin_segment_id = param_1->segment_id;
            pOccupyingVehicle->currentVelocitySigned = 0;
            Vehicle_SetEmergencyBrakingZero(pOccupyingVehicle);
            pOccupyingVehicle->current_applied_force = 0;
            param_1->pathPhaseIndex = 0;
            param_1->isCurrentlyReversing = 0;
            param_1->lookaheadCeiling = 0;
            param_1->async_search_ticks = 0;
            pOccupyingVehicle->scriptSpawned = 1;
        }
        break;
    case 2:
        param_1->evadeState = 1;
        Vehicle_ForceVehicleBrake(pOccupyingVehicle);
        param_1->scriptAiMode = AI_MODE_DEACTIVATED;
        param_1->async_search_ticks = 0;
        break;
    case 3:
        v3 = param_1->previousScriptAiMode;
        if (v3)
            param_1->scriptAiMode = v3;
        if (Vehicle_GetIsStopped(pOccupyingVehicle))
        {
            pOccupyingVehicle->currentVelocitySigned = 0;
            pOccupyingVehicle->current_applied_force = 0;
            Vehicle_ForceVehicleBrake(pOccupyingVehicle);
        }
        else
        {
            pOccupyingVehicle->current_applied_force = 0;
            Vehicle_ForceVehicleBrake(pOccupyingVehicle);
        }
        break;
    default:
        return;
    }
}

//----- (00415BE0) --------------------------------------------------------
void TickTrafficJunctionTimers()
{
    int v0; // edx
    int16_t i; // di
    int16_t active_state; // ax
    int16_t v3; // ax
    FILE* v4; // eax
    int grid_y; // ecx

    v0 = g_TrafficDebugLoggingEnabled;
    for (i = 0; i < 88; ++i)
    {
        active_state = g_TrafficJunctions[i].active_state;
        if (active_state > 0)
        {
            v3 = active_state - 1;
            g_TrafficJunctions[i].active_state = v3;
            if (!v3)
            {
                if (v0)
                {
                    v4 = fopen(s_TrafficDiagLogPath, "a");
                    grid_y = g_TrafficJunctions[i].grid_y;
                    g_TrafficLogFileHandle = v4;
                    fprintf(
                        v4,
                        "\njunc_no_to_reset=%d x=%d y=%d",
                        g_TrafficJunctions[i].junction_id,
                        g_TrafficJunctions[i].grid_x,
                        grid_y);
                    fclose(g_TrafficLogFileHandle);
                    v0 = g_TrafficDebugLoggingEnabled;
                }
                g_TrafficJunctions[i].state_flags = -1;
            }
        }
    }
}

//----- (00415C90) --------------------------------------------------------
void UpdateVehicleTrafficLightAI(RoadSegment* pRoad, VehicleEntityMaster* pVehicle)
{
    int16_t steps; // si
    int16_t gridY; // bx
    int16_t gridZ; // ebp
    int16_t junctionIdx;
    int16_t result;
    int16_t tileAttr;
    int16_t stepX;
    int16_t stepY;
    int16_t gridX;
    int32_t junction;
    int32_t newJunction;
    uint8_t flow;
    uint8_t phase;

    stepX = 0;
    stepY = 0;
    steps = 5;
    junctionIdx = 0;
    if (pRoad->lookaheadCeiling < 5)
        steps = pRoad->lookaheadCeiling;
    if (pRoad->evadeState > 0)
        steps = 5;
    else if (!pRoad->target_tile_x)
        steps = -1;
    switch (pVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        stepX = 0;
        stepY = -1;
        break;
    case HEADING_SOUTH:
        stepX = 0;
        stepY = 1;
        break;
    case HEADING_WEST:
        stepX = -1;
        stepY = 0;
        break;
    case HEADING_EAST:
        stepX = 1;
        stepY = 0;
        break;
    default:
        break;
    }
    gridX = pVehicle->physics_state.worldX >> 22;
    gridY = pVehicle->physics_state.worldY >> 22;
    gridZ = pVehicle->physics_state.worldZ >> 22;
    switch ((int8_t)pRoad->junctionTrackingState)
    {
    case 0:
        if (steps < 0)
            break;
        while (Map_QueryTileAttributes(2, gridX, gridY, gridZ) != 1)
        {
            gridX += stepX;
            gridY += stepY;
            if (--steps < 0)
                goto done;
        }
        junctionIdx = Traffic_QueryJunctionSystemState(0x3A, gridX, gridY);
        junction = junctionIdx;
        g_TrafficJunctions[junction].active_state = 60;
        g_TrafficJunctions[junction].flowDirectionOrientation = Traffic_QueryJunctionSystemState(0x32, gridX, gridY);
        g_TrafficJunctions[junction].state_flags = pRoad->segment_id;
        flow = g_TrafficJunctions[junction].flowDirectionOrientation;
        pRoad->trackedJunctionPoolIdx = junctionIdx;
        pRoad->savedSignalPhase = flow;
        pRoad->savedSignalPhase = g_TrafficJunctions[junction].flowDirectionOrientation;
        if (g_TrafficDebugLoggingEnabled)
        {
            g_TrafficLogFileHandle = fopen(s_TrafficDiagLogPath, "a");
            fprintf(g_TrafficLogFileHandle, "\n(%d) found tl junction %d", pRoad->segment_id, junction);
            fclose(g_TrafficLogFileHandle);
        }
        if (!Traffic_QueryJunctionSystemState(0x3B, gridX, gridY))
        {
            if (g_TrafficDebugLoggingEnabled)
            {
                g_TrafficLogFileHandle = fopen(s_TrafficDiagLogPath, "a");
                fprintf(g_TrafficLogFileHandle, "\n(%d) lights to RED", pRoad->segment_id, junction);
                fclose(g_TrafficLogFileHandle);
            }
            pRoad->previousSignalPhase = pRoad->savedSignalPhase;
            pRoad->junctionTrackingState = 1;
            Traffic_SetLightOverrideCommand(0x39, 0, gridX, gridY);
            pRoad->trafficLightTileX = gridX;
            pRoad->trafficLightTileY = gridY;
            pVehicle->is_handbrake_active = 1;
        }
        else
        {
            /* Retail passes the junction index as an extra, unused argument. */
            if (g_TrafficDebugLoggingEnabled)
            {
                g_TrafficLogFileHandle = fopen(s_TrafficDiagLogPath, "a");
                fprintf(g_TrafficLogFileHandle, "\n(%d) lights ARE ALREADY RED", pRoad->segment_id, junction);
                fclose(g_TrafficLogFileHandle);
            }
            pRoad->savedSignalPhase = -1;
            pRoad->junctionTrackingState = 1;
        }
        break;
    case 1:
        for (; steps >= 0; --steps)
        {
            if (Map_QueryTileAttributes(2, gridX, gridY, gridZ) == 1)
                junctionIdx = 1;
            gridX += stepX;
            gridY += stepY;
        }
        if (!junctionIdx)
        {
            Traffic_SetLightOverrideCommand(0x36, 0, pRoad->trafficLightTileX, pRoad->trafficLightTileY);
            pRoad->junctionTrackingState = 0;
            break;
        }
        tileAttr = Map_QueryTileAttributes(2, gridX, gridY, gridZ);
        if (tileAttr != 1)
            break;
        if ((int8_t)pRoad->trafficLightTileX != gridX
            && (int8_t)pRoad->trafficLightTileY != gridY
            && (int8_t)pRoad->savedSignalPhase >= 0)
        {
            junctionIdx = Traffic_QueryJunctionSystemState(0x3A, gridX, gridY);
            newJunction = junctionIdx;
            g_TrafficJunctions[newJunction].active_state = 60;
            g_TrafficJunctions[newJunction].flowDirectionOrientation = Traffic_QueryJunctionSystemState(0x32, gridX, gridY);
            g_TrafficJunctions[newJunction].state_flags = pRoad->segment_id;
            phase = g_TrafficJunctions[newJunction].flowDirectionOrientation;
            pRoad->savedSignalPhase = phase;
            pRoad->previousSignalPhase = phase;
            Traffic_SetLightOverrideCommand(0x39, 0, gridX, gridY);
            pRoad->trafficLightTileX = gridX;
            pRoad->trafficLightTileY = gridY;
            g_TrafficJunctions[pRoad->trackedJunctionPoolIdx].flowDirectionOrientation = -1;
            pRoad->trackedJunctionPoolIdx = junctionIdx;
        }
        pRoad->junctionTrackingState = 2;
        break;
    case 2:
        tileAttr = Map_QueryTileAttributes(2, gridX, gridY, gridZ);
        if (!tileAttr)
            pRoad->junctionTrackingState = 3;
        break;
    case 3:
        tileAttr = Map_QueryTileAttributes(2, gridX, gridY, gridZ);
        if (tileAttr == 1)
            pRoad->junctionTrackingState = 4;
        break;
    case 4:
        tileAttr = Map_QueryTileAttributes(2, gridX, gridY, gridZ);
        if (tileAttr)
            break;
        if ((int8_t)pRoad->savedSignalPhase >= 0)
        {
            if (!pRoad->previousSignalPhase)
                Traffic_SetLightOverrideCommand(0x36, 0, pRoad->trafficLightTileX, pRoad->trafficLightTileY);
            else
                Traffic_SetLightOverrideCommand(0x39, 0, gridX, gridY);
        }
        pRoad->junctionTrackingState = 0;
        pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
        if (g_TrafficDebugLoggingEnabled)
        {
            g_TrafficLogFileHandle = fopen(s_TrafficDiagLogPath, "a");
            fprintf(g_TrafficLogFileHandle, "\ns=%d override OFF", pRoad->segment_id);
            fclose(g_TrafficLogFileHandle);
        }
        break;
    default:
        break;
    }
done:
    if ((int8_t)pRoad->junctionTrackingState > 0
        && pVehicle->currentVelocitySigned < 8
        && !pVehicle->is_emergency_braking
        && !pRoad->recoveryPhaseIndex
        && !pRoad->is_occupant_transitioning)
    {
        result = Traffic_EvaluateLookAheadObstacles(
            pRoad,
            g_CurrentVehicleTileX,
            g_CurrentVehicleTileY,
            g_CurrentVehicleTileZ,
            0);
        if (!result || result > 3)
            ++pVehicle->currentVelocitySigned;
    }
}

//----- (00416200) --------------------------------------------------------
int16_t Traffic_CheckEmergencyBrakeObstacle(
    int16_t tile_x,
    int16_t tile_y,
    int16_t tile_z,
    VehicleEntityMaster* param_4,
    int16_t direction)
{
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    SpatialGridLinkNode* pNeighbor;
    int16_t checkX;
    int16_t checkY;
    int16_t steps;
    int16_t result;
    int16_t blocked;
    int16_t stepX;
    int16_t stepY;
    int16_t headingX;
    int16_t headingY;

    stepX = 0;
    stepY = 0;
    switch (direction)
    {
    case 1:
        stepX = 0;
        stepY = -1;
        break;
    case 2:
        stepX = 0;
        stepY = 1;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        break;
    case 8:
        stepX = 1;
        stepY = 0;
        break;
    }
    switch (param_4->binned_heading_axis)
    {
    case HEADING_NORTH:
        headingX = 0;
        headingY = -1;
        break;
    case HEADING_SOUTH:
        headingX = 0;
        headingY = 1;
        break;
    case HEADING_WEST:
        headingX = -1;
        headingY = 0;
        break;
    case HEADING_EAST:
        headingX = 1;
        headingY = 0;
        break;
    }
    result = 1;
    blocked = 0;
    steps = 0;
    checkX = tile_x + stepX;
    checkY = tile_y + stepY;
    do
    {
        worldX = (checkX << 22) + 0x200000;
        worldY = (checkY << 22) + 0x200000;
        worldZ = param_4->physics_state.worldZ;
        pNeighbor = Collision_QuerySpatialGridNeighbors(
            worldX,
            worldY,
            worldZ,
            SPATIAL_TYPE_VEHICLE,
            param_4->vehicle_id);
        if (pNeighbor)
        {
            if (param_4->vehicle_id != Vehicle_GetFromId(pNeighbor->pEntityStruct.pVehicle->vehicle_id)->vehicle_id)
            {
                blocked = 1;
                SetSpatialQueryMutexLockZero();
                break;
            }
        }
        else
        {
            SetSpatialQueryMutexLockZero();
            if (Collision_QuerySpatialGridNeighbors(
                worldX,
                worldY,
                worldZ,
                SPATIAL_TYPE_TRAIN_CARRIAGE,
                param_4->vehicle_id))
            {
                blocked = 1;
                param_4->currentVelocitySigned = 0;
                param_4->is_emergency_braking = 1;
                param_4->current_applied_force = 0;
            }
        }
        SetSpatialQueryMutexLockZero();
        if (blocked)
            break;
        checkX += stepX;
        checkY += stepY;
    } while (++steps <= 2);
    if (blocked == 1)
        result = 0;
    return result;
}

//----- (004163E0) --------------------------------------------------------
int16_t Traffic_EvaluateLookAheadObstacles(
    RoadSegment* pRoad,
    int16_t tileX,
    int16_t tileY,
    int16_t tileZ,
    int16_t scanModifier)
{
    int16_t speed;
    VehicleEntityMaster* pVehicle;
    VehicleEntityMaster* pOther;
    SpatialGridLinkNode* pNeighbor;
    PlayerVoiceAudioState* pAudio;
    PathStep* pNext;
    CollisionFootprint3D box;
    Coords pos;
    uint8_t z;
    uint8_t tile;
    uint8_t targetTile;
    int16_t range;
    int16_t count;
    int16_t result;
    int16_t stepX;
    int16_t stepY;
    int16_t oppositeHeading;
    int16_t offAxis;
    int16_t newHeading;
    int16_t heading;
    int16_t slope;
    int16_t onRamp;
    int16_t voiceId;
    int16_t nextX;
    int16_t nextY;
    int16_t absX;
    int16_t absY;
    int16_t targetX;
    uint8_t targetY;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;

    newHeading = 0;
    stepX = 0;
    stepY = 0;
    oppositeHeading = 0;
    result = 0;
    offAxis = 0;
    pVehicle = pRoad->pOccupyingVehicle;
    if (pRoad->evadeState == 0)
        speed = pRoad->lookaheadCeiling;
    else
        speed = pVehicle->currentVelocitySigned;
    range = scanModifier + speed;
    if (range < 5)
        range = scanModifier + 5;
    else if (range > 10)
        range = scanModifier + 10;
    pos.x = (uint8_t)tileX;
    pos.y = (uint8_t)tileY;
    z = (uint8_t)tileZ;
    if ((g_WorldGridTileMapArray[z][pos.y][pos.x] & 0xF) == 0)
        return 1;
    /* TU-state: explicit default cases and the nested ped-query if (identical code here) keep
       Vehicle_AI_ScanPathObstacles3D and Traffic_CheckAdaptiveCruiseQueue byte-exact */
    switch (pVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        stepX = 0;
        stepY = -1;
        oppositeHeading = HEADING_SOUTH;
        if (g_CurrentVehicleTileX != pos.x)
            offAxis = 1;
        break;
    case HEADING_SOUTH:
        stepX = 0;
        stepY = 1;
        oppositeHeading = HEADING_NORTH;
        if (g_CurrentVehicleTileX != pos.x)
            offAxis = 1;
        break;
    case HEADING_WEST:
        stepX = -1;
        stepY = 0;
        oppositeHeading = HEADING_EAST;
        if (g_CurrentVehicleTileY != pos.y)
            offAxis = 1;
        break;
    case HEADING_EAST:
        stepY = 0;
        oppositeHeading = HEADING_WEST;
        stepX = 1;
        if (g_CurrentVehicleTileY != pos.y)
            offAxis = 1;
        break;
    default:
        break;
    }
    if (pRoad->target_tile_x || pRoad->evadeState)
    {
        for (count = 1; count < range; count++)
        {
            worldX = (pos.x << 22) + 0x200000;
            worldZ = pVehicle->physics_state.worldZ;
            pos.x += stepX;
            worldY = (pos.y << 22) + 0x200000;
            pos.y += stepY;
            onRamp = (g_WorldGridTileMapArray[z][pos.y][pos.x] & 0x80) != 0;
            slope = 0;
            if (z < 4 && Map_ValidateSlopeAlignment(Map_GetBlockTypeAtXYZ_Wrapped(pos.x, pos.y, z + 1), pVehicle->binned_heading_axis))
                slope = 1;
            else if (onRamp && (g_WorldGridTileMapArray[(uint8_t)(z - 1)][pos.y][pos.x] & 0xF) != 0)
                slope = -1;
            tile = g_WorldGridTileMapArray[z + slope][pos.y][pos.x] & 0xF;
            if (!tile)
            {
                result = 0;
                break;
            }
            pNeighbor = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
            if (pNeighbor)
            {
                Collision_BuildBoundingMatrix(
                    worldX,
                    worldY,
                    worldZ,
                    pVehicle->chassis_half_width,
                    pVehicle->chassis_half_length,
                    pVehicle->visualHeadingAngle,
                    pVehicle->collision_filter_flags,
                    &box);
                if (Collision_TestNarrowPhase(SPATIAL_TYPE_VEHICLE, pNeighbor->pEntityStruct.pRaw, &box) != -1)
                {
                    pOther = Vehicle_GetFromId(pNeighbor->pEntityStruct.pVehicle->vehicle_id);
                    if (pOther->vehicle_id != pVehicle->vehicle_id)
                    {
                        if (scanModifier == -1 && !Vehicle_IsWithinAnyPlayerView(pOther)
                            && (pOther->driverAIClass == VEHICLE_CONTROL_DIRECT
                                || pOther->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03 && !pOther->childAttachmentObject2))
                        {
                            Vehicle_SwapTransforms(pVehicle, pOther);
                            if (Collision_CheckDynamicEntityIntersections(&pVehicle->collision_snapshot, 6, pVehicle) != -1
                                || Collision_CheckDynamicEntityIntersections(&pOther->collision_snapshot, 6, pOther) != -1)
                                Vehicle_SwapTransforms(pOther, pVehicle);
                            SetSpatialQueryMutexLockZero();
                            return 0;
                        }
                        if (pOther->binned_heading_axis == pVehicle->binned_heading_axis
                            && pOther->driverAIClass == VEHICLE_CONTROL_DIRECT && pVehicle->aiActionOverrideState)
                            pVehicle->aiActionOverrideState = 0;
                        if (pOther->driverAIClass == VEHICLE_CONTROL_DIRECT && pVehicle->currentVelocitySigned > 0)
                        {
                            if (offAxis == 1)
                            {
                                if (pOther->binned_heading_axis == pVehicle->binned_heading_axis
                                    && (pRoad->controllerSlotState != 2 || pRoad->scriptAiMode != AI_MODE_CRUISE))
                                    pOther->hasCollision = 4;
                            }
                            else if (pOther->binned_heading_axis == oppositeHeading)
                            {
                                pOther->hasCollision = 4;
                            }
                        }
                        if (pRoad->evadeState > 0)
                        {
                            voiceId = g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId;
                            if (voiceId > -1)
                            {
                                pAudio = Radio_GetAudioState(voiceId);
                                if (!pAudio)
                                    return result;
                                if (!pAudio->eventSourceClass && pAudio->targetVehicleId == pOther->vehicle_id)
                                {
                                    result = 0;
                                    break;
                                }
                            }
                        }
                        speed = pVehicle->currentVelocitySigned;
                        if (!offAxis
                            && (pOther->currentVelocitySigned < speed || pOther->binned_heading_axis == oppositeHeading
                                || pOther->steering_correction_rate || speed <= 5))
                        {
                            if (pOther->binned_heading_axis == oppositeHeading && pOther->currentVelocitySigned)
                            {
                                result = (count >> 1) + 1;
                            }
                            else
                            {
                                result = count;
                                if (result < 1)
                                    result = 1;
                            }
                            break;
                        }
                        else if (offAxis)
                        {
                            result = count - 2;
                            if (result < 1)
                                result = 1;
                            break;
                        }
                    }
                }
            }
            SetSpatialQueryMutexLockZero();
            if (Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_PED, pVehicle->currentDriverEntityHandle))
            {
                if (pRoad->controllerSlotState != 2 || pRoad->scriptAiMode == AI_MODE_CRUISE)
                    result = count;
            }
            SetSpatialQueryMutexLockZero();
            if (result || (pRoad->lookaheadCeiling <= 1 && !pRoad->evadeState))
                break;
            if (!pRoad->evadeState)
            {
                targetX = pRoad->target_tile_x;
            targetY = pRoad->target_tile_y;
                targetTile = g_WorldGridTileMapArray[pRoad->target_tile_z][targetY][targetX] & 0xF;
                if ((pRoad->target_tile_x == pos.x && targetY == pos.y)
                    || (tile == targetTile && abs(pos.x - targetX) + abs(pos.y - targetY) <= 2))
                {
                    pNext = &g_NavigationWaypointGrid[pRoad->segment_id][pVehicle->current_path_index + 1];
                    nextX = pNext->tile_x;
                    nextY = pNext->tile_y;
                    if (!nextX)
                    {
                        switch (targetTile)
                        {
                        case 1:
                            stepX = 0;
                            stepY = -1;
                            oppositeHeading = HEADING_SOUTH;
                            break;
                        case 2:
                            stepX = 0;
                            stepY = 1;
                            oppositeHeading = HEADING_NORTH;
                            break;
                        case 4:
                            stepX = -1;
                            stepY = 0;
                            oppositeHeading = HEADING_EAST;
                            break;
                        case 8:
                            stepX = 1;
                            stepY = 0;
                            oppositeHeading = HEADING_WEST;
                            break;
                        default:
                            break;
                        }
                    }
                    else
                    {
                        g_WaypointDeltaX = nextX - targetX;
                        g_WaypointDeltaY = nextY - targetY;
                        heading = pVehicle->binned_heading_axis;
                        if (heading <= HEADING_SOUTH && abs(g_WaypointDeltaY) < abs(g_WaypointDeltaX))
                        {
                            newHeading = g_WaypointDeltaX > 0 ? HEADING_EAST : HEADING_WEST;
                        }
                        else if ((absY = abs(g_WaypointDeltaY)) > (absX = abs(g_WaypointDeltaX)))
                        {
                            newHeading = (g_WaypointDeltaY > 0) + 1;
                        }
                        else if (absY == absX)
                        {
                            newHeading = heading;
                        }
                        switch (newHeading)
                        {
                        case 1:
                            stepX = 0;
                            stepY = -1;
                            oppositeHeading = HEADING_SOUTH;
                            break;
                        case 2:
                            stepX = 0;
                            stepY = 1;
                            oppositeHeading = HEADING_NORTH;
                            break;
                        case 4:
                            stepX = -1;
                            stepY = 0;
                            oppositeHeading = HEADING_EAST;
                            break;
                        case 8:
                            stepX = 1;
                            stepY = 0;
                            oppositeHeading = HEADING_WEST;
                            break;
                        default:
                            break;
                        }
                    }
                }
            }
            else if (!tile)
            {
                targetTile = g_WorldGridTileMapArray[z][pos.y - stepY][pos.x - stepX] & 0xF;
                switch (targetTile)
                {
                case 1:
                    stepX = 0;
                    stepY = -1;
                    oppositeHeading = HEADING_SOUTH;
                    break;
                case 2:
                    stepX = 0;
                    stepY = 1;
                    oppositeHeading = HEADING_NORTH;
                    break;
                case 4:
                    stepX = -1;
                    stepY = 0;
                    oppositeHeading = HEADING_EAST;
                    break;
                case 8:
                    stepX = 1;
                    stepY = 0;
                    oppositeHeading = HEADING_WEST;
                    break;
                default:
                    break;
                }
            }
        }
        SetSpatialQueryMutexLockZero();
    }
    return result;
}

//----- (00416C90) --------------------------------------------------------
int16_t Vehicle_AI_ScanPathObstacles3D(
    RoadSegment* pRoad,
    int16_t tileX,
    int16_t tileY,
    int16_t tileZ,
    int16_t distanceModifier)
{
    int16_t range;
    int16_t x;
    int16_t stepY;
    int32_t worldY;
    SpatialGridLinkNode* pNeighbor;
    VehicleEntityMaster* pVehicle;
    int16_t slopeUp;
    int16_t stepX;
    int32_t worldZ;
    int16_t slopeDown;
    VehicleEntityMaster* pOther;
    int32_t worldX;
    int16_t result;
    int16_t y;
    int16_t z;
    int16_t count;

    stepX = 0;
    stepY = 0;
    result = 0;
    pVehicle = pRoad->pOccupyingVehicle;
    range = pVehicle->currentVelocitySigned + distanceModifier;
    if (range < 4)
        range = distanceModifier + 4;
    else if (range > 10)
        range = distanceModifier + 10;
    x = tileX;
    y = tileY;
    z = tileZ;
    switch (pVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        stepX = 0;
        stepY = -1;
        break;
    case HEADING_SOUTH:
        stepX = 0;
        stepY = 1;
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
    if ((g_WorldGridTileMapArray[z][y][x] & 0xF) == 0)
        return 1;
    if (pRoad->target_tile_x || pRoad->evadeState)
    {
        for (count = 1; count < range; count++)
        {
            worldX = (x << 22) + 0x200000;
            x += stepX;
            worldZ = pVehicle->physics_state.worldZ;
            worldY = (y << 22) + 0x200000;
            y += stepY;
            if (z < 4)
                slopeUp = Map_ValidateSlopeAlignment(Map_GetBlockTypeAtXYZ_Wrapped(x, y, z + 1), pVehicle->binned_heading_axis);
            else
                slopeUp = 0;
            slopeDown = Map_CheckTileIsDownwardSlope(Map_GetBlockTypeAtXYZ_Wrapped(x, y, z), pVehicle->binned_heading_axis);
            if (slopeUp)
                z++;
            if (slopeDown)
                z--;
            if ((g_WorldGridTileMapArray[z][y][x] & 0xF) == 0)
            {
                result = 0;
                break;
            }
            pNeighbor = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
            if (pNeighbor)
            {
                pOther = Vehicle_GetFromId(pNeighbor->pEntityStruct.pVehicle->vehicle_id);
                if (pOther->vehicle_id != pVehicle->vehicle_id && pOther->currentDriverEntityHandle == -1)
                {
                    result = count;
                    SetSpatialQueryMutexLockZero();
                    break;
                }
            }
            SetSpatialQueryMutexLockZero();
        }
    }
    return result;
}

//todo: objdiff
//----- (00416EE0) --------------------------------------------------------
void Vehicle_HandleEmergencyYield(RoadSegment* pRoad, uint8_t startTileX, uint8_t startTileY, uint8_t startTileZ)
{
    /* TU-state: nine two-term conditions are written as nested ifs (identical codegen here); the
       count shifts MSVC 4.2 label numbering and keeps Traffic_CheckAdaptiveCruiseQueue exact.
       The steering blocks assign laneSteer last: MSVC 4.2 cross-jumps only blocks whose statement
       tails match, and that order reproduces retail's block sharing (00417D46, 0041828D). */
    int32_t targetX;
    int32_t deltaWorldZ;
    int32_t deltaWorldX;
    int8_t deltaGridY;
    int8_t deltaGridX;
    int8_t levelStep;
    uint8_t tileX;
    int8_t laneStepX;
    uint8_t scanX;
    uint8_t tileY;
    uint8_t scanY;
    uint8_t i;
    PedEntityStruct* pPed;
    TrackingTargetContext* pTrain;
    int16_t laneSteer;
    int16_t laneOffset;
    int16_t tileFlags;
    int16_t isHeadOn;
    int16_t aheadTile;
    int16_t diagTile;
    PlayerVoiceAudioState* pAudio;
    VehicleEntityMaster* pTarget;
    int16_t rightDist;
    uint8_t tileZ;
    int16_t oppositeHeadingAxis;
    int16_t rightTile;
    int16_t leftLaneState;
    int16_t rightLaneState;
    int16_t leftDist;
    int16_t direction;
    int32_t deltaWorldY;
    int16_t obstacleDist;
    int32_t targetY;
    int32_t aimX;
    int32_t aimY;
    int32_t aimZ;
    int32_t forwardDist;
    int32_t selfX;
    int32_t selfY;
    int32_t lateralDist;
    int32_t selfZ;
    int32_t heightGap;
    VehicleEntityMaster* pVehicle;
    int16_t leftTile;
    int8_t laneStepY;

    laneSteer = 0;
    oppositeHeadingAxis = 0;
    deltaGridX = 0;
    deltaGridY = 0;
    laneStepX = 0;
    laneStepY = 0;
    deltaWorldX = 0;
    deltaWorldY = 0;
    deltaWorldZ = 0;
    targetX = 0;
    targetY = 0;
    pVehicle = pRoad->pOccupyingVehicle;
    pTarget = NULL;
    pVehicle->braking_deceleration_limit = 6;
    switch (pVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        deltaGridX = 0;
        deltaGridY = -1;
        oppositeHeadingAxis = 2;
        break;
    case HEADING_SOUTH:
        deltaGridX = 0;
        oppositeHeadingAxis = 1;
        deltaGridY = 1;
        break;
    case HEADING_WEST:
        deltaGridX = -1;
        deltaGridY = 0;
        oppositeHeadingAxis = 8;
        break;
    case HEADING_EAST:
        deltaGridX = 1;
        deltaGridY = 0;
        oppositeHeadingAxis = 4;
        break;
    }
    if (g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId > -1)
    {
        pAudio = Radio_GetAudioState(g_PursuitTrackers[pRoad->associatedPursuitTrackerId].voiceAudioStateId);
        if (!pAudio)
            return;
        switch (pAudio->eventSourceClass)
        {
        case 0:
            pTarget = Vehicle_GetFromId(pAudio->targetVehicleId);
            if (pRoad->evadeState == 1)
            {
                targetX = pTarget->physics_state.worldX >> 16;
                targetY = pTarget->physics_state.worldY >> 16;
                deltaWorldX = (pVehicle->physics_state.worldX >> 16) - targetX;
                deltaWorldY = (pVehicle->physics_state.worldY >> 16) - targetY;
            }
            else if (pRoad->evadeState == 3)
            {
                switch (pTarget->binned_heading_axis)
                {
                case HEADING_NORTH:
                    laneStepX = 0;
                    laneStepY = -1;
                    break;
                case HEADING_SOUTH:
                    laneStepX = 0;
                    laneStepY = 1;
                    break;
                case HEADING_WEST:
                    laneStepX = -1;
                    laneStepY = 0;
                    break;
                case HEADING_EAST:
                    laneStepX = 1;
                    laneStepY = 0;
                    break;
                }
                rightDist = 1;
                leftDist = 1;
                tileX = pTarget->physics_state.worldX >> 22;
                tileY = pTarget->physics_state.worldY >> 22;
                tileZ = pTarget->physics_state.worldZ >> 22;
                if ((g_WorldGridTileMapArray[tileZ][tileY - laneStepX][tileX + laneStepY] & 0x70) == 0x20)
                    leftDist = Traffic_EvaluateLookAheadObstacles(pRoad, laneStepY - 2 * laneStepX + tileX,
                        tileY - 2 * laneStepY - laneStepX, tileZ, 1);
                if ((g_WorldGridTileMapArray[tileZ][tileY + laneStepX][tileX - laneStepY] & 0x70) == 0x20)
                    rightDist = Traffic_EvaluateLookAheadObstacles(pRoad, tileX - 2 * laneStepX - laneStepY,
                        laneStepX - 2 * laneStepY + tileY, tileZ, 1);
                laneOffset = 0;
                if (pTarget->binned_heading_axis == pVehicle->binned_heading_axis)
                {
                    if (!leftDist)
                        laneOffset = -64;
                    else if (!rightDist)
                        laneOffset = 64;
                    else if (rightDist < leftDist && leftDist > 3)
                        laneOffset = -64;
                    else if (rightDist > leftDist && rightDist > 3)
                        laneOffset = 64;
                    switch (pVehicle->binned_heading_axis)
                    {
                    case HEADING_NORTH:
                        if (pVehicle->physics_state.worldY < pTarget->physics_state.worldY)
                            laneOffset = 0;
                        break;
                    case HEADING_SOUTH:
                        if (pVehicle->physics_state.worldY > pTarget->physics_state.worldY)
                            laneOffset = 0;
                        break;
                    case HEADING_WEST:
                        if (pVehicle->physics_state.worldX < pTarget->physics_state.worldX)
                            laneOffset = 0;
                        break;
                    case HEADING_EAST:
                        if (pVehicle->physics_state.worldX > pTarget->physics_state.worldX)
                            laneOffset = 0;
                        break;
                    }
                }
                if (pTarget->currentVelocitySigned > 5)
                {
                    aimX = (pTarget->physics_state.worldX >> 16) - laneStepY * laneOffset + 3 * (laneStepX << 6);
                    aimY = laneStepX * laneOffset + (pTarget->physics_state.worldY >> 16) + 3 * (laneStepY << 6);
                }
                else
                {
                    aimX = (pTarget->physics_state.worldX >> 16) - laneStepY * laneOffset + (laneStepX << 6);
                    aimY = laneStepX * laneOffset + (pTarget->physics_state.worldY >> 16) + (laneStepY << 6);
                }
                aimZ = (pTarget->physics_state.worldZ >> 16) - 1;
                selfX = pVehicle->physics_state.worldX >> 16;
                selfZ = pVehicle->physics_state.worldZ >> 16;
                selfY = pVehicle->physics_state.worldY >> 16;
                if (!(g_WorldGridTileMapArray[(uint8_t)(aimZ >> 6)][(uint8_t)(aimY >> 6)][(uint8_t)(aimX >> 6)] & 0xF))
                {
                    aimX = pTarget->physics_state.worldX >> 16;
                    aimY = pTarget->physics_state.worldY >> 16;
                }
                deltaWorldX = selfX - aimX;
                deltaWorldZ = selfZ - aimZ;
                deltaWorldY = selfY - aimY;
                /* 00417402..00417446: the aim point ahead of the vehicle is farther than the vehicle itself. */
                if (max(abs(selfY + (deltaGridY << 6) - aimY), abs(selfX + (deltaGridX << 6) - aimX))
                    > max(abs(deltaWorldY), abs(deltaWorldX)))
                    pRoad->isYieldLockActive = 1;
                targetX = pTarget->physics_state.worldX;
                targetY = pTarget->physics_state.worldY;
            }
            break;
        case 1:
            pPed = Pedestrian_GetFromId(pAudio->incidentSourceId);
            deltaWorldX = (pVehicle->physics_state.worldX >> 16) - (pPed->physics.worldX >> 16);
            deltaWorldY = (pVehicle->physics_state.worldY >> 16) - (pPed->physics.worldY >> 16);
            deltaWorldZ = (pVehicle->physics_state.worldZ >> 16) - (pPed->physics.worldZ >> 16);
            targetX = pPed->physics.worldX;
            targetY = pPed->physics.worldY;
            break;
        case 2:
            pTrain = Train_Vehicle_GetTrackingFromTrain(pAudio->targetTrainId);
            deltaWorldX = (pVehicle->physics_state.worldX >> 16) - (pTrain->world_pos_x >> 16);
            deltaWorldY = (pVehicle->physics_state.worldY >> 16) - (pTrain->world_pos_y >> 16);
            deltaWorldZ = (pVehicle->physics_state.worldZ >> 16) - (pTrain->world_pos_z_delta >> 16);
            targetX = pTrain->world_pos_x;
            targetY = pTrain->world_pos_y;
            break;
        }
        isHeadOn = 0;
        levelStep = 0;
        tileFlags = g_WorldGridTileMapArray[(uint8_t)g_CurrentVehicleTileZ][(uint8_t)g_CurrentVehicleTileY][(uint8_t)g_CurrentVehicleTileX] & 0xF;
        if (g_CurrentVehicleTileZ < 4
            && !(g_WorldGridTileMapArray[startTileZ][(uint8_t)(startTileY + deltaGridY)][(uint8_t)(startTileX + deltaGridX)] & 0xF)
            && (g_WorldGridTileMapArray[(uint8_t)(startTileZ + 1)][(uint8_t)(startTileY + deltaGridY)][(uint8_t)(startTileX + deltaGridX)] & 0xF))
        {
            levelStep = 1;
        }
        else if (g_CurrentVehicleTileZ > 0
            && (g_WorldGridTileMapArray[(uint8_t)(startTileZ - 1)][(uint8_t)(startTileY + deltaGridY)][(uint8_t)(startTileX + deltaGridX)] & 0xF))
        {
            levelStep = -1;
        }
        if (startTileX + deltaGridX <= 0 || startTileX + deltaGridX >= 255
            || startTileY + deltaGridY <= 0 || startTileY + deltaGridY >= 255)
        {
            deltaGridX = 0;
            deltaGridY = 0;
        }
        aheadTile = g_WorldGridTileMapArray[startTileZ + levelStep][startTileY + deltaGridY][startTileX + deltaGridX];
        diagTile = g_WorldGridTileMapArray[(uint8_t)(startTileZ + levelStep)][(uint8_t)(deltaGridY - deltaGridX + startTileY)][(uint8_t)(deltaGridX + deltaGridY + startTileX)] & 0xF;
        leftTile = g_WorldGridTileMapArray[startTileZ][(uint8_t)(startTileY - deltaGridX)][(uint8_t)(deltaGridY + startTileX)] & 0xF;
        rightTile = g_WorldGridTileMapArray[startTileZ][(uint8_t)(deltaGridX + startTileY)][(uint8_t)(startTileX - deltaGridY)] & 0xF;
        rightLaneState = 0;
        leftLaneState = 0;
        if (abs(pVehicle->is_auto_aligning) > 256)
        {
            if (pVehicle->last_cardinal_axis != pVehicle->binned_heading_axis)
            {
                pVehicle->steering_correction_rate = 0;
                pVehicle->is_auto_aligning = 0;
            }
        }
        if (!pVehicle->steering_correction_rate && !pRoad->isYieldLockActive)
        {
            scanX = startTileX;
            scanY = startTileY;
            for (i = 1; i < 9; i++)
            {
                if ((g_WorldGridTileMapArray[startTileZ][scanY][scanX] & 0xF) != pVehicle->binned_heading_axis)
                    break;
                scanX += deltaGridX;
                scanY += deltaGridY;
            }
            pRoad->lookaheadCeiling = i;
            if (pRoad->lookaheadCeiling < 4)
                pRoad->lookaheadCeiling = 4;
            rightDist = 1;
            leftDist = 1;
            if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridX][g_CurrentVehicleTileX + deltaGridY] & 0x70) == 0x20)
                leftDist = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 2 * deltaGridX + deltaGridY,
                    g_CurrentVehicleTileY - 2 * deltaGridY - deltaGridX, g_CurrentVehicleTileZ, 5);
            if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY + deltaGridX][g_CurrentVehicleTileX - deltaGridY] & 0x70) == 0x20)
                rightDist = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 2 * deltaGridX - deltaGridY,
                    g_CurrentVehicleTileY - 2 * deltaGridY + deltaGridX, g_CurrentVehicleTileZ, 5);
            switch (pVehicle->binned_heading_axis)
            {
            case HEADING_NORTH:
                forwardDist = abs(deltaWorldY);
                if (forwardDist < 512)
                {
                    if (abs(deltaWorldX) < 256)
                        isHeadOn = 1;
                }
                if (deltaWorldX > 0
                    && (tileFlags == leftTile || isHeadOn && (pVehicle->binned_heading_axis == leftTile || leftTile == 2))
                    && !leftDist)
                {
                    leftLaneState = 4;
                    rightLaneState = 1;
                }
                else if (deltaWorldX < 0
                    && (tileFlags == rightTile || isHeadOn && (pVehicle->binned_heading_axis == rightTile || rightTile == 2))
                    && !rightDist)
                {
                    rightLaneState = 3;
                    leftLaneState = 2;
                }
                else if (!pVehicle->ai_lane_steering_state)
                {
                    rightLaneState = 1;
                    leftLaneState = 2;
                }
                lateralDist = abs(deltaWorldX);
                if (lateralDist < 256 && deltaWorldY < -512 || lateralDist > 256 || tileFlags == 4 || tileFlags == 8)
                {
                    if (tileFlags >= 4 && forwardDist < lateralDist)
                    {
                        if (deltaWorldX > 128 && leftTile && (tileFlags & 4))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) == 1
                                && !(oppositeHeadingAxis & diagTile))
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 4;
                            }
                        }
                        else if (deltaWorldX < -128 && rightTile && (tileFlags & 8))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) == 1
                                && rightTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 8;
                            }
                        }
                    }
                    if (!laneSteer)
                    {
                        if ((tileFlags & 4) && deltaWorldX > 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 4, 2) == 1
                            || tileFlags == 4)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) == 1)
                            {
                                if (leftTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = 32;
                                    pVehicle->baseSteeringLimit = 32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 4;
                                }
                            }
                            else if (tileFlags == 4)
                            {
                                pVehicle->current_applied_force = 0;
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 4;
                            }
                        }
                        else if ((tileFlags & 8) && deltaWorldX < 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 8, 2) == 1
                            || tileFlags == 8)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) == 1)
                            {
                                if (rightTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = -32;
                                    pVehicle->baseSteeringLimit = -32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 8;
                                }
                            }
                            else if (tileFlags == 8)
                            {
                                pVehicle->current_applied_force = 0;
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 8;
                            }
                        }
                    }
                }
                if (!laneSteer && pVehicle->ai_lane_steering_state <= 2)
                {
                    if (deltaWorldX > 8 && !leftDist && leftTile)
                    {
                        pVehicle->ai_lane_steering_state = leftLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                    else if (deltaWorldX < -8 && !rightDist && rightTile)
                    {
                        pVehicle->ai_lane_steering_state = rightLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                }
                if (!pVehicle->steering_correction_rate && !pRoad->recoveryPhaseIndex && lateralDist <= 256)
                {
                    if (deltaWorldY < 8 && deltaWorldY > -8)
                    {
                        pRoad->isYieldLockActive = 1;
                        ++g_PursuitTrackers[pRoad->associatedPursuitTrackerId].field12_0x38;
                        pRoad->evadeTargetHeading = 768;
                        if (pVehicle->physics_state.worldX <= targetX)
                            pRoad->evadeTargetHeading = 256;
                        if (lateralDist < 64)
                        {
                            pVehicle->current_applied_force = 0;
                            pVehicle->is_emergency_braking = 1;
                        }
                    }
                    else if (lateralDist < 256 && deltaWorldY < -512
                        && (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridY + deltaGridX][g_CurrentVehicleTileX - deltaGridY - deltaGridX] & 0xF))
                    {
                        pRoad->recoveryPhaseIndex = 1;
                    }
                }
                oppositeHeadingAxis = 2;
                break;
            case HEADING_SOUTH:
                forwardDist = abs(deltaWorldY);
                if (forwardDist < 512)
                {
                    if (abs(deltaWorldX) < 256)
                        isHeadOn = 1;
                }
                if (deltaWorldX < 0
                    && (tileFlags == leftTile || isHeadOn && (pVehicle->binned_heading_axis == leftTile || leftTile == 1))
                    && !leftDist)
                {
                    leftLaneState = 4;
                    rightLaneState = 1;
                }
                else if (deltaWorldX > 0
                    && (tileFlags == rightTile || isHeadOn && (pVehicle->binned_heading_axis == rightTile || rightTile == 1))
                    && !rightDist)
                {
                    leftLaneState = 2;
                    rightLaneState = 3;
                }
                else if (!pVehicle->ai_lane_steering_state)
                {
                    rightLaneState = 1;
                    leftLaneState = 2;
                }
                lateralDist = abs(deltaWorldX);
                if (lateralDist < 256 && deltaWorldY > 512 || lateralDist > 256 || tileFlags == 4 || tileFlags == 8)
                {
                    if (tileFlags >= 4 && forwardDist < lateralDist)
                    {
                        if (deltaWorldX > 128 && rightTile && (tileFlags & 4))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) == 1
                                && rightTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 4;
                            }
                        }
                        else if (deltaWorldX < -128 && leftTile && (tileFlags & 8))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) == 1
                                && leftTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 8;
                            }
                        }
                    }
                    if (!laneSteer)
                    {
                        if ((tileFlags & 4) && deltaWorldX > 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 4, 1) == 1
                            || tileFlags == 4)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 4) == 1)
                            {
                                if (rightTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = -32;
                                    pVehicle->baseSteeringLimit = -32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 4;
                                }
                            }
                            else if (tileFlags == 4)
                            {
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->current_applied_force = 0;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 4;
                            }
                        }
                        else if ((tileFlags & 8) && deltaWorldX < 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 8, 1) == 1
                            || tileFlags == 8)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 8) == 1)
                            {
                                if (leftTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = 32;
                                    pVehicle->baseSteeringLimit = 32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 8;
                                }
                            }
                            else if (tileFlags == 8)
                            {
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->current_applied_force = 0;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 8;
                            }
                        }
                    }
                }
                if (!laneSteer && pVehicle->ai_lane_steering_state <= 2)
                {
                    if (deltaWorldX > 8 && !rightDist && rightTile)
                    {
                        pVehicle->ai_lane_steering_state = rightLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                    else if (deltaWorldX < -8 && !leftDist && leftTile)
                    {
                        pVehicle->ai_lane_steering_state = leftLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                }
                if (!pRoad->isYieldLockActive && !pRoad->recoveryPhaseIndex)
                {
                    /* 0041835A..0041836A: retail requires deltaWorldY > 8 and < -8 together, so this never fires. */
                    if (lateralDist <= 256 && deltaWorldY > 8 && deltaWorldY < -8)
                    {
                        pRoad->isYieldLockActive = 1;
                        ++g_PursuitTrackers[pRoad->associatedPursuitTrackerId].field12_0x38;
                        pRoad->evadeTargetHeading = 256;
                        if (pVehicle->physics_state.worldX >= targetX)
                            pRoad->evadeTargetHeading = 768;
                        if (lateralDist < 64)
                        {
                            pVehicle->is_emergency_braking = 1;
                            pVehicle->current_applied_force = 0;
                        }
                    }
                    else if (lateralDist < 256 && deltaWorldY > 512
                        && (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridY + deltaGridX][g_CurrentVehicleTileX - deltaGridY - deltaGridX] & 0xF))
                    {
                        pRoad->recoveryPhaseIndex = 1;
                    }
                }
                oppositeHeadingAxis = 1;
                break;
            case HEADING_WEST:
                forwardDist = abs(deltaWorldX);
                if (forwardDist < 512)
                {
                    if (abs(deltaWorldY) < 256)
                        isHeadOn = 1;
                }
                if (deltaWorldY < 0
                    && (tileFlags == leftTile || isHeadOn && (pVehicle->binned_heading_axis == leftTile || leftTile == 8))
                    && !leftDist)
                {
                    leftLaneState = 4;
                    rightLaneState = 1;
                }
                else if (deltaWorldY > 0
                    && (tileFlags == rightTile || isHeadOn && (pVehicle->binned_heading_axis == rightTile || rightTile == 8))
                    && !rightDist)
                {
                    leftLaneState = 2;
                    rightLaneState = 3;
                }
                else if (!pVehicle->ai_lane_steering_state)
                {
                    rightLaneState = 1;
                    leftLaneState = 2;
                }
                lateralDist = abs(deltaWorldY);
                if (lateralDist < 256 && deltaWorldX < -512 || lateralDist > 256 || tileFlags <= 2)
                {
                    if (tileFlags <= 2 && lateralDist > forwardDist)
                    {
                        if (deltaWorldY > 128 && rightTile && (tileFlags & 1))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) == 1
                                && rightTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 1;
                            }
                        }
                        else if (deltaWorldY < -128 && leftTile && (tileFlags & 2))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) == 1
                                && leftTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 2;
                            }
                        }
                    }
                    if (!laneSteer)
                    {
                        if ((tileFlags & 1) && deltaWorldY > 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 1, 8) == 1
                            || tileFlags == 1)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) == 1)
                            {
                                if (rightTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = -32;
                                    pVehicle->baseSteeringLimit = -32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 1;
                                }
                            }
                            else if (tileFlags == 1)
                            {
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->current_applied_force = 0;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 1;
                            }
                        }
                        else if ((tileFlags & 2) && deltaWorldY < 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 2, 8) == 1
                            || tileFlags == 2)
                        {
                            if ((Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) == 1 || tileFlags == 2)
                                && leftTile != oppositeHeadingAxis)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 2;
                            }
                        }
                    }
                }
                if (!laneSteer && pVehicle->ai_lane_steering_state <= 2)
                {
                    if (deltaWorldY > 8 && rightTile && !rightDist)
                    {
                        pVehicle->ai_lane_steering_state = rightLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                    else if (deltaWorldY < -8 && leftTile && !leftDist)
                    {
                        pVehicle->ai_lane_steering_state = leftLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                }
                if (!pRoad->isYieldLockActive && !pRoad->recoveryPhaseIndex && lateralDist <= 256)
                {
                    if (deltaWorldX < 8 && deltaWorldX > -8)
                    {
                        pRoad->isYieldLockActive = 1;
                        ++g_PursuitTrackers[pRoad->associatedPursuitTrackerId].field12_0x38;
                        pRoad->evadeTargetHeading = 1023;
                        if (pVehicle->physics_state.worldY >= targetY)
                            pRoad->evadeTargetHeading = 512;
                        if (lateralDist < 64)
                        {
                            pVehicle->is_emergency_braking = 1;
                            pVehicle->current_applied_force = 0;
                        }
                    }
                    else if (lateralDist < 256 && deltaWorldX < -512
                        && (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridY + deltaGridX][g_CurrentVehicleTileX - deltaGridY - deltaGridX] & 0xF))
                    {
                        pRoad->recoveryPhaseIndex = 1;
                    }
                }
                oppositeHeadingAxis = 8;
                break;
            case HEADING_EAST:
                forwardDist = abs(deltaWorldX);
                if (forwardDist < 512)
                {
                    if (abs(deltaWorldY) < 256)
                        isHeadOn = 1;
                }
                if (deltaWorldY > 0
                    && (tileFlags == leftTile || isHeadOn && (pVehicle->binned_heading_axis == leftTile || leftTile == 4))
                    && !leftDist)
                {
                    leftLaneState = 4;
                    rightLaneState = 1;
                }
                else if (deltaWorldY < 0
                    && (tileFlags == rightTile || isHeadOn && (pVehicle->binned_heading_axis == rightTile || rightTile == 4))
                    && !rightDist)
                {
                    rightLaneState = 3;
                    leftLaneState = 2;
                }
                else if (!pVehicle->ai_lane_steering_state)
                {
                    rightLaneState = 1;
                    leftLaneState = 2;
                }
                lateralDist = abs(deltaWorldY);
                if (lateralDist < 256 && deltaWorldX > 512 || lateralDist > 256 || tileFlags <= 2)
                {
                    if (tileFlags <= 2 && lateralDist < forwardDist)
                    {
                        if (deltaWorldY < -128 && rightTile && (tileFlags & 2))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) == 1
                                && rightTile != oppositeHeadingAxis && rightTile)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 2;
                            }
                        }
                        else if (deltaWorldY > 128 && leftTile && (tileFlags & 1))
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) == 1
                                && leftTile != oppositeHeadingAxis && leftTile)
                            {
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = 32;
                                pVehicle->baseSteeringLimit = 32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 1;
                            }
                        }
                    }
                    if (!laneSteer)
                    {
                        if ((tileFlags & 1) && deltaWorldY > 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 1, 4) == 1
                            || tileFlags == 1)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 1) == 1)
                            {
                                if (leftTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = 32;
                                    pVehicle->baseSteeringLimit = 32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 1;
                                }
                            }
                            else if (tileFlags == 1)
                            {
                                /* 00418D61: retail steers -32 here, unlike the obstacle-free branch above. */
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->current_applied_force = 0;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 1;
                            }
                        }
                        else if ((tileFlags & 2) && deltaWorldY < 0 && Traffic_IsLaneDiscontinuous(startTileX, startTileY, 2, 4) == 1
                            || tileFlags == 2)
                        {
                            if (Traffic_CheckEmergencyBrakeObstacle(startTileX, startTileY, startTileZ, pVehicle, 2) == 1)
                            {
                                if (rightTile != oppositeHeadingAxis)
                                {
                                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                    pVehicle->is_auto_aligning = 0;
                                    pVehicle->steering_correction_rate = -32;
                                    pVehicle->baseSteeringLimit = -32;
                                    pVehicle->currentVelocitySigned = 5;
                                    pVehicle->ai_lane_steering_state = 0;
                                    laneSteer = 2;
                                }
                            }
                            else if (tileFlags == 2)
                            {
                                pVehicle->current_applied_force = 0;
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                                pVehicle->is_auto_aligning = 0;
                                pVehicle->steering_correction_rate = -32;
                                pVehicle->baseSteeringLimit = -32;
                                pVehicle->currentVelocitySigned = 5;
                                pVehicle->ai_lane_steering_state = 0;
                                laneSteer = 2;
                            }
                        }
                    }
                }
                if (!laneSteer && pVehicle->ai_lane_steering_state <= 2)
                {
                    if (deltaWorldY > 8 && leftTile && !leftDist)
                    {
                        pVehicle->ai_lane_steering_state = leftLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                    else if (deltaWorldY < -8 && rightTile && !rightDist)
                    {
                        pVehicle->ai_lane_steering_state = rightLaneState;
                        pVehicle->alignment_tolerance = 6;
                        pVehicle->previous_world_x = pVehicle->physics_state.worldX;
                        pVehicle->previous_world_y = pVehicle->physics_state.worldY;
                    }
                }
                if (!pRoad->isYieldLockActive && !pRoad->recoveryPhaseIndex && lateralDist <= 256)
                {
                    if (deltaWorldX > -8 && deltaWorldX < 8)
                    {
                        pRoad->isYieldLockActive = 1;
                        ++g_PursuitTrackers[pRoad->associatedPursuitTrackerId].field12_0x38;
                        pRoad->evadeTargetHeading = 512;
                        if (pVehicle->physics_state.worldY <= targetY)
                            pRoad->evadeTargetHeading = 1;
                        if (lateralDist < 64)
                        {
                            pVehicle->is_emergency_braking = 1;
                            pVehicle->current_applied_force = 0;
                            pVehicle->is_handbrake_active = 1;
                        }
                    }
                    else if (lateralDist < 256 && deltaWorldX > 512
                        && (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridY + deltaGridX][g_CurrentVehicleTileX - deltaGridY - deltaGridX] & 0xF))
                    {
                        pRoad->recoveryPhaseIndex = 1;
                    }
                }
                oppositeHeadingAxis = 4;
                break;
            }
        }
        if (!(aheadTile & 0xF) && !pVehicle->steering_correction_rate)
        {
            if (leftTile)
            {
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = 32;
                pVehicle->baseSteeringLimit = 32;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->ai_lane_steering_state = 0;
            }
            else if (rightTile)
            {
                pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = -32;
                pVehicle->baseSteeringLimit = -32;
                pVehicle->currentVelocitySigned = 2;
                pVehicle->ai_lane_steering_state = 0;
            }
        }
        if (laneSteer)
        {
            for (i = 0; i < 10; i++)
            {
                if (pRoad->localPathCheckArray[i].tile_x < startTileX + 4
                    && startTileX - 4 < pRoad->localPathCheckArray[i].tile_x
                    && startTileY + 4 > pRoad->localPathCheckArray[i].tile_y
                    && startTileY - 4 < pRoad->localPathCheckArray[i].tile_y
                    && pRoad->localPathCheckArray[i].lane_heading == laneSteer
                    && (pVehicle->binned_heading_axis & tileFlags))
                {
                    laneSteer = 0;
                    pVehicle->steering_correction_rate = 0;
                    break;
                }
            }
            if (laneSteer)
            {
                if (pVehicle->currentVelocitySigned >= 10)
                    pVehicle->currentVelocitySigned = 10;
                if (++pRoad->evadeHistoryRingIdx == 10)
                    pRoad->evadeHistoryRingIdx = 0;
                pRoad->localPathCheckArray[pRoad->evadeHistoryRingIdx].tile_x = startTileX;
                pRoad->localPathCheckArray[pRoad->evadeHistoryRingIdx].tile_y = startTileY;
                pRoad->localPathCheckArray[pRoad->evadeHistoryRingIdx].lane_heading = laneSteer;
            }
        }
        if (g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY][g_CurrentVehicleTileX] & 0x80)
        {
            if (pVehicle->currentVelocitySigned > 15)
                pVehicle->currentVelocitySigned -= 2;
        }
        if (!pAudio->eventSourceClass && !pRoad->isYieldLockActive && isHeadOn
            && pTarget->binned_heading_axis == oppositeHeadingAxis && pTarget->currentVelocitySigned)
        {
            if (pVehicle->currentVelocitySigned > 8)
            {
                switch (pTarget->binned_heading_axis)
                {
                case HEADING_NORTH:
                    pRoad->isYieldLockActive = 1;
                    pRoad->evadeTargetHeading = 512;
                    break;
                case HEADING_SOUTH:
                    pRoad->isYieldLockActive = 1;
                    pRoad->evadeTargetHeading = 0;
                    break;
                case HEADING_WEST:
                    pRoad->isYieldLockActive = 1;
                    pRoad->evadeTargetHeading = 768;
                    break;
                case HEADING_EAST:
                    pRoad->evadeTargetHeading = 256;
                    /* fall through: any other heading still yields */
                default:
                    pRoad->isYieldLockActive = 1;
                    break;
                }
            }
            else
            {
                pRoad->recoveryPhaseIndex = 1;
            }
        }
        heightGap = deltaWorldZ;
        if (deltaWorldZ < 0)
            heightGap = -deltaWorldZ;
        if (heightGap > 32)
            pRoad->isYieldLockActive = 0;
        if (pRoad->isYieldLockActive > 0)
        {
            if (pVehicle->currentVelocitySigned > 13)
                pVehicle->currentVelocitySigned = 13;
            pVehicle->current_applied_force = -10;
            if (!pVehicle->steering_correction_rate)
            {
                pVehicle->baseSteeringLimit = pVehicle->steering_correction_rate;
                if (!pAudio->eventSourceClass)
                {
                    if (pTarget->binned_heading_axis == oppositeHeadingAxis)
                    {
                        switch (pVehicle->binned_heading_axis)
                        {
                        case HEADING_NORTH:
                            if (deltaWorldX <= 0 && leftTile)
                                pVehicle->steering_correction_rate = 32;
                            else
                                pVehicle->steering_correction_rate = -32;
                            break;
                        case HEADING_SOUTH:
                            if (deltaWorldX <= 0 && rightTile)
                                pVehicle->steering_correction_rate = -32;
                            else
                                pVehicle->steering_correction_rate = 32;
                            break;
                        case HEADING_WEST:
                            if (deltaWorldY <= 0 && rightTile)
                                pVehicle->steering_correction_rate = -32;
                            else
                                pVehicle->steering_correction_rate = 32;
                            break;
                        case HEADING_EAST:
                            if (deltaWorldY <= 0 && leftTile)
                                pVehicle->steering_correction_rate = 32;
                            else
                                pVehicle->steering_correction_rate = -32;
                            break;
                        }
                    }
                    else
                    {
                        switch (pVehicle->binned_heading_axis)
                        {
                        case HEADING_NORTH:
                            if (deltaWorldX >= 0 && leftTile)
                                pVehicle->steering_correction_rate = 32;
                            else
                                pVehicle->steering_correction_rate = -32;
                            break;
                        case HEADING_SOUTH:
                            if (deltaWorldX >= 0 && rightTile)
                                pVehicle->steering_correction_rate = -32;
                            else
                                pVehicle->steering_correction_rate = 32;
                            break;
                        case HEADING_WEST:
                            if (deltaWorldY >= 0 && rightTile)
                                pVehicle->steering_correction_rate = -32;
                            else
                                pVehicle->steering_correction_rate = 32;
                            break;
                        case HEADING_EAST:
                            if (deltaWorldY >= 0 && leftTile)
                                pVehicle->steering_correction_rate = 32;
                            else
                                pVehicle->steering_correction_rate = -32;
                            break;
                        }
                    }
                }
                else
                {
                    switch (pVehicle->binned_heading_axis)
                    {
                    case HEADING_NORTH:
                        if (deltaWorldX >= 0 && leftTile)
                            pVehicle->steering_correction_rate = 32;
                        else
                            pVehicle->steering_correction_rate = -32;
                        break;
                    case HEADING_SOUTH:
                        if (deltaWorldX >= 0 && rightTile)
                            pVehicle->steering_correction_rate = -32;
                        else
                            pVehicle->steering_correction_rate = 32;
                        break;
                    case HEADING_WEST:
                        if (deltaWorldY >= 0 && rightTile)
                            pVehicle->steering_correction_rate = -32;
                        else
                            pVehicle->steering_correction_rate = 32;
                        break;
                    case HEADING_EAST:
                        if (deltaWorldY >= 0 && leftTile)
                            pVehicle->steering_correction_rate = 32;
                        else
                            pVehicle->steering_correction_rate = -32;
                        break;
                    }
                }
                if (pVehicle->is_emergency_braking == 1)
                {
                    if (pVehicle->currentVelocitySigned < 13)
                        pVehicle->currentVelocitySigned = 0;
                    else
                        pVehicle->currentVelocitySigned--;
                }
            }
            pVehicle->is_emergency_braking = 1;
            if (!pVehicle->currentVelocitySigned)
                pRoad->isYieldLockActive = 0;
            if (!pRoad->isYieldLockActive)
            {
                if (max(abs(deltaWorldY), abs(deltaWorldX)) < 256)
                    pRoad->isYieldLockActive = 1;
            }
            return;
        }
        if ((int8_t)pRoad->recoveryPhaseIndex > 0)
        {
            if (pRoad->recoveryPhaseIndex == 1 && tileFlags != 1 && tileFlags != 2 && tileFlags != 4 && tileFlags != 8)
            {
                pRoad->recoveryPhaseIndex = 0;
            }
            else
            {
                pVehicle->is_handbrake_active = 1;
                Vehicle_ExecuteReverseRecovery(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ);
            }
        }
        /* 004193FA: retail pushes the behaviour mode from two call sites sharing one tail. */
        if (pRoad->controllerSlotState == 9)
            SpatialGrid_BroadcastAlertArea(g_CurrentVehicleTileX << 6, g_CurrentVehicleTileY << 6, g_CurrentVehicleTileZ << 6, 2,
                pVehicle->vehicle_id, 0);
        else
            SpatialGrid_BroadcastAlertArea(g_CurrentVehicleTileX << 6, g_CurrentVehicleTileY << 6, g_CurrentVehicleTileZ << 6, 2,
                pVehicle->vehicle_id, 1);
        leftLaneState = 1;
        rightLaneState = 1;
        direction = 0;
        obstacleDist = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, 0);
        if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY - deltaGridX][g_CurrentVehicleTileX + deltaGridY] & 0x70) == 0x20)
            leftLaneState = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - deltaGridX + deltaGridY,
                g_CurrentVehicleTileY - deltaGridY - deltaGridX, g_CurrentVehicleTileZ, 5);
        if ((g_WorldGridTileMapArray[g_CurrentVehicleTileZ][g_CurrentVehicleTileY + deltaGridX][g_CurrentVehicleTileX - deltaGridY] & 0x70) == 0x20)
            rightLaneState = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - deltaGridY - deltaGridX,
                g_CurrentVehicleTileY - deltaGridY + deltaGridX, g_CurrentVehicleTileZ, 5);
        if (obstacleDist)
        {
            SpatialGrid_PurgeLinearCorridor(g_CurrentVehicleTileX << 6, g_CurrentVehicleTileY << 6, g_CurrentVehicleTileZ << 6,
                pVehicle->vehicle_id, obstacleDist, deltaGridX, deltaGridY);
        }
        else if (tileFlags == oppositeHeadingAxis && !rightLaneState)
        {
            pVehicle->previous_world_x = Vehicle_GetWorldX(pVehicle);
            pVehicle->previous_world_y = Vehicle_GetWorldY(pVehicle);
            Vehicle_SetLaneStreetStateThree(pVehicle);
        }
        switch (Vehicle_GetLockedLaneAxis(pVehicle))
        {
        case 1:
            direction = Vehicle_IsSteeringCorrectionRateNonZero(pVehicle) == 0 ? 8 : 4;
            break;
        case 2:
            direction = Vehicle_IsSteeringCorrectionRateNonZero(pVehicle) == 0 ? 4 : 8;
            break;
        case 4:
            direction = Vehicle_IsSteeringCorrectionRateNonZero(pVehicle) == 0 ? 1 : 2;
            break;
        case 8:
            direction = Vehicle_IsSteeringCorrectionRateNonZero(pVehicle) == 0 ? 2 : 1;
            break;
        }
        if (direction & tileFlags)
        {
            if (Traffic_CheckEmergencyBrakeObstacle(g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, pVehicle, direction) == 1)
            {
                obstacleDist = 0;
            }
            else
            {
                if (Vehicle_AI_LookaheadWarp(pVehicle, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ))
                    return;
                if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
                    Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, -1);
                obstacleDist = 3;
            }
        }
        if ((!obstacleDist || obstacleDist > 2 && !Vehicle_GetIsStopped(pVehicle)) && !pRoad->is_occupant_transitioning)
        {
            if (!pRoad->recoveryPhaseIndex)
            {
                if (!Vehicle_IsWithinAnyPlayerView(pVehicle) && !Vehicle_IsSteeringCorrectionRateNonZero(pVehicle))
                {
                    Vehicle_SetCurrentVelocitySigned(pVehicle, Vehicle_GetMaxSpeed(pVehicle));
                }
                else if (!Vehicle_GetIsStopped(pVehicle))
                {
                    pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
                    pVehicle->aiActionOverrideState = 0;
                }
                else if (pVehicle->max_speed > pVehicle->currentVelocitySigned
                    && (!pVehicle->steering_correction_rate || pVehicle->braking_deceleration_limit > pVehicle->currentVelocitySigned))
                {
                    pVehicle->is_handbrake_active = 1;
                    pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
                }
                Vehicle_SetEmergencyBrakingZero(pVehicle);
            }
        }
        else if (Vehicle_GetIsStopped(pVehicle))
        {
            if (tileFlags)
            {
                if (obstacleDist <= 5)
                {
                    if (pVehicle->currentVelocitySigned > 20)
                        Vehicle_SetCurrentAppliedForceZero(pVehicle);
                    Vehicle_ForceVehicleBrake(pVehicle);
                    if (pVehicle->currentVelocitySigned > 3)
                        pVehicle->currentVelocitySigned -= 3;
                }
                if (obstacleDist <= 3)
                {
                    if (pVehicle->currentVelocitySigned > 8)
                    {
                        Vehicle_ForceVehicleBrake(pVehicle);
                        Vehicle_SetCurrentAppliedForceZero(pVehicle);
                        pVehicle->currentVelocitySigned--;
                    }
                    else
                    {
                        Vehicle_SubtractOneToCurrentVelocity(pVehicle);
                    }
                }
                if (obstacleDist <= 2)
                {
                    if (pVehicle->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
                    {
                        if (pVehicle->childAttachmentObject2 == 1)
                            pVehicle->childAttachmentObject2 = 2;
                    }
                    Vehicle_ForceVehicleBrake(pVehicle);
                    Vehicle_SetCurrentAppliedForceZero(pVehicle);
                }
                else if (pVehicle->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03 && pVehicle->childAttachmentObject2 == 2)
                {
                    pVehicle->childAttachmentObject2 = 1;
                }
            }
            if (pRoad->controllerSlotState == 2)
            {
                if (pRoad->scriptAiMode == AI_MODE_CRUISE)
                    obstacleDist = Vehicle_AI_ScanPathObstacles3D(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, 5);
            }
            if (obstacleDist)
            {
                Vehicle_SetPreviousWorldPositionFromCurrent(pVehicle);
                pVehicle->alignment_tolerance = 8;
                if (!leftLaneState && !rightLaneState)
                {
                    if (Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTile)
                        Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                    else if (Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTile)
                        Vehicle_SetLaneStreetStateThree(pVehicle);
                }
                else if (!leftLaneState && Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTile)
                {
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                }
                else if (!rightLaneState && Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTile)
                {
                    Vehicle_SetLaneStreetStateThree(pVehicle);
                }
                else if (rightLaneState < leftLaneState && obstacleDist <= leftLaneState
                    && Vehicle_GetBinnedHeadingAxis(pVehicle) == leftTile)
                {
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                }
                else if (rightLaneState > leftLaneState && obstacleDist + 2 < rightLaneState
                    && Vehicle_GetBinnedHeadingAxis(pVehicle) == rightTile)
                {
                    Vehicle_SetLaneStreetStateThree(pVehicle);
                }
                if ((!leftLaneState && obstacleDist >= rightLaneState || obstacleDist < leftLaneState && rightLaneState < leftLaneState)
                    && pRoad->controllerSlotState != 5
                    && !Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX - 2 * deltaGridX + deltaGridY,
                        g_CurrentVehicleTileY - 2 * deltaGridY - deltaGridX, g_CurrentVehicleTileZ, 10))
                {
                    Vehicle_SetAiLaneStreetingStateFour(pVehicle);
                }
            }
        }
        else
        {
            if (Vehicle_AI_LookaheadWarp(pVehicle, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ) == 1)
                return;
            if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
                obstacleDist = Traffic_EvaluateLookAheadObstacles(pRoad, g_CurrentVehicleTileX, g_CurrentVehicleTileY, g_CurrentVehicleTileZ, -1);
        }
        if (Vehicle_GetAiLaneSteeringState(pVehicle) > 2)
        {
            if (Vehicle_GetCurrentVelocity(pVehicle) < 8 && obstacleDist > 3)
            {
                Vehicle_AddOneToCurrentVelocity(pVehicle);
                Vehicle_SetCurrentAppliedForceFromBaseAccelerationRate(pVehicle);
                Vehicle_SetEmergencyBrakingZero(pVehicle);
            }
        }
        UpdateVehicleTrafficLightAI(pRoad, pVehicle);
    }
    else
    {
        pRoad->evadeState = 0;
    }
}

//----- (00419BD0) --------------------------------------------------------
bool Traffic_IsLaneDiscontinuous(uint8_t startTileX, uint8_t startTileY, uint8_t travelDirBit, uint8_t targetTileBit)
{
    int16_t done;
    int16_t laneBits;
    int16_t steps;
    int16_t stepX;
    int16_t stepY;
    int16_t otherBits;

    stepX = 0;
    stepY = 0;
    switch (travelDirBit)
    {
    case 1:
        stepX = 0;
        stepY = -1;
        break;
    case 2:
        stepX = 0;
        stepY = 1;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        break;
    case 8:
        stepX = 1;
        stepY = 0;
        break;
    }
    laneBits = g_WorldGridTileMapArray[0][(g_CurrentVehicleTileZ << 8) + startTileY][startTileX] & 0xF;
    done = 0;
    steps = 0;
    otherBits = laneBits - targetTileBit - travelDirBit;
    while ((laneBits & travelDirBit) != 0)
    {
        if (laneBits == targetTileBit)
            break;
        if (done)
            break;
        ++steps;
        startTileX += stepX;
        startTileY += stepY;
        laneBits = g_WorldGridTileMapArray[0][(g_CurrentVehicleTileZ << 8) + startTileY][startTileX] & 0xF;
        if (steps > 2 && ((laneBits & otherBits) != 0 || steps > 100))
            done = 1;
    }
    return targetTileBit != laneBits;
}

//----- (00419D50) --------------------------------------------------------
int16_t Vehicle_AI_LookaheadWarp(VehicleEntityMaster* pVehicle, uint8_t tileX, uint8_t tileY, uint8_t tileZ)
{
    uint8_t dir;
    uint8_t laneDir;
    int32_t offsetX;
    int32_t offsetY;
    int16_t startDir;
    int16_t step;
    int16_t found;
    int16_t result;
    int16_t stepX;
    int16_t stepY;
    int32_t worldX;
    int32_t worldY;
    int32_t foundX;
    int32_t foundY;
    int32_t worldZ;
    int32_t savedX;
    int32_t savedY;
    int32_t prevX;
    int32_t prevY;
    SpatialGridLinkNode* pHit;
    int16_t angle;
    uint8_t tile;
    uint8_t* pTile;

    stepX = 0;
    stepY = 0;
    found = 0;
    result = 0;
    foundX = 0;
    foundY = 0;
    worldX = pVehicle->physics_state.worldX;
    worldY = pVehicle->physics_state.worldY;
    worldZ = pVehicle->physics_state.worldZ;
    startDir = g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0xF;
    dir = startDir;
    step = 1;
    do
    {
        if (!dir)
            break;
        laneDir = g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0xF;
        if (!laneDir)
            break;
        if (startDir != laneDir && (laneDir == 1 || laneDir == 2 || laneDir == 4 || laneDir == 8))
        {
            switch (laneDir)
            {
            case 1:
                stepX = 0;
                stepY = -1;
                break;
            case 2:
                stepX = 0;
                stepY = 1;
                break;
            case 4:
                stepX = -1;
                stepY = 0;
                break;
            case 8:
                stepX = 1;
                stepY = 0;
                break;
            default:
                break;
            }
        }
        else
        {
            switch (pVehicle->binned_heading_axis)
            {
            case HEADING_NORTH:
                stepX = 0;
                stepY = -1;
                break;
            case HEADING_SOUTH:
                stepX = 0;
                stepY = 1;
                break;
            case HEADING_WEST:
                stepX = -1;
                stepY = 0;
                break;
            case HEADING_EAST:
                stepX = 1;
                stepY = 0;
                break;
            default:
                break;
            }
        }
        tileX += stepX;
        tileY += stepY;
        savedX = pVehicle->physics_state.worldX;
        offsetX = stepX << 22;
        offsetY = stepY << 22;
        worldX += offsetX;
        worldY += offsetY;
        savedY = pVehicle->physics_state.worldY;
        pVehicle->physics_state.worldX = worldX;
        pVehicle->physics_state.worldY = worldY;
        if (!Vehicle_IsWithinAnyPlayerView(pVehicle))
        {
            dir = g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0xF;
            if (dir)
            {
                pHit = Collision_QuerySpatialGridNeighbors(worldX - offsetX, worldY - offsetY, worldZ, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
                SetSpatialQueryMutexLockZero();
                if (!pHit)
                {
                    pHit = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
                    SetSpatialQueryMutexLockZero();
                    if (!pHit)
                    {
                        pHit = Collision_QuerySpatialGridNeighbors(worldX + offsetX, worldY + offsetY, worldZ, SPATIAL_TYPE_VEHICLE, pVehicle->vehicle_id);
                        SetSpatialQueryMutexLockZero();
                        if (!pHit)
                        {
                            foundX = worldX;
                            foundY = worldY;
                            found = 1;
                        }
                    }
                }
            }
        }
        else
        {
            dir = 0;
        }
        pVehicle->physics_state.worldX = savedX;
        pVehicle->physics_state.worldY = savedY;
    } while (step++ < 10);
    if (found && !Vehicle_IsWithinAnyPlayerView(pVehicle))
    {
        prevX = pVehicle->physics_state.worldX;
        prevY = pVehicle->physics_state.worldY;
        pVehicle->physics_state.worldX = foundX;
        pVehicle->physics_state.worldY = foundY;
        if (!Vehicle_IsWithinAnyPlayerView(pVehicle)
            && (*(pTile = &g_WorldGridTileMapArray[(uint8_t)(pVehicle->physics_state.worldZ >> 22)][(uint8_t)(foundY >> 22)][(uint8_t)(foundX >> 22)]) & 0xF))
        {
            pVehicle->currentVelocitySigned = pVehicle->braking_deceleration_limit;
            tile = *pTile & 0xF;
            switch (tile)
            {
            case 1:
                angle = 512;
                break;
            case 2:
                angle = 0;
                break;
            case 4:
                angle = 768;
                break;
            case 8:
                angle = 256;
                break;
            default:
                pVehicle->currentVelocitySigned = 0;
                angle = pVehicle->physics_state.angle;
                break;
            }
            pVehicle->visualHeadingAngle = angle;
            pVehicle->physics_state.worldX = prevX;
            pVehicle->physics_state.worldY = prevY;
            pVehicle->cached_last_pos_x = foundX;
            result = 1;
            pVehicle->cached_last_pos_y = foundY;
        }
        else
        {
            pVehicle->physics_state.worldX = prevX;
            pVehicle->physics_state.worldY = prevY;
        }
    }
    return result;
}

//----- (0041A1A0) --------------------------------------------------------
int16_t Traffic_CheckAdaptiveCruiseQueue(
    int16_t tile_x,
    int16_t tile_y,
    int16_t tile_z,
    VehicleEntityMaster* param_4,
    int16_t direction)
{
    int16_t stepX;
    int16_t i;
    int16_t x;
    SpatialGridLinkNode* node;
    VehicleEntityMaster* other;
    int16_t y;
    int16_t blocked;
    int16_t result;
    int16_t stepY;
    int32_t worldX;
    int32_t worldY;

    stepX = 0;
    stepY = 0;
    switch (direction)
    {
    case 1:
        stepY = -1;
        stepX = 0;
        break;
    case 2:
        stepY = 1;
        stepX = 0;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        break;
    case 8:
        stepX = 1;
        stepY = 0;
        break;
    }
    i = 0;
    x = tile_x + stepX;
    result = 1;
    blocked = 0;
    y = stepY + tile_y;
    for (;;)
    {
        worldX = (x << 22) + 0x200000;
        x += stepX;
        worldY = (y << 22) + 0x200000;
        y += stepY;
        node = Collision_QuerySpatialGridNeighbors(
            worldX,
            worldY,
            param_4->physics_state.worldZ,
            SPATIAL_TYPE_VEHICLE,
            param_4->vehicle_id);
        if (node)
        {
            other = Vehicle_GetFromId(node->pEntityStruct.pVehicle->vehicle_id);
            if (other->vehicle_id != param_4->vehicle_id)
            {
                if (other->currentVelocitySigned > 0)
                    blocked = 1;
                SetSpatialQueryMutexLockZero();
                break;
            }
        }
        i++;
        SetSpatialQueryMutexLockZero();
        if (i > 3)
            break;
    }
    if (blocked == 1)
        result = 0;
    return result;
}

//----- (0041A2D0) --------------------------------------------------------
void Vehicle_SwapTransforms(VehicleEntityMaster* param_1, VehicleEntityMaster* param_2)
{
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    int16_t angle;
    int16_t otherAngle;

    Collision_UnregisterObjectFromGrid(param_1, &param_1->physics_state);
    Collision_UnregisterObjectFromGrid(param_2, &param_2->physics_state);
    worldX = param_1->physics_state.worldX;
    worldY = param_1->physics_state.worldY;
    worldZ = param_1->physics_state.worldZ;
    angle = param_1->physics_state.angle;
    param_1->cached_last_pos_x = param_2->physics_state.worldX;
    param_1->cached_last_pos_y = param_2->physics_state.worldY;
    param_1->cached_last_pos_z = param_2->physics_state.worldZ;
    otherAngle = param_2->physics_state.angle;
    param_1->visualHeadingAngle = otherAngle;
    param_1->steering_correction_rate = 0;
    param_1->ai_lane_steering_state = 0;
    param_1->front_wheel_angle = otherAngle;
    param_2->cached_last_pos_x = worldX;
    param_2->cached_last_pos_y = worldY;
    param_2->cached_last_pos_z = worldZ;
    param_2->visualHeadingAngle = angle;
    param_2->steering_correction_rate = 0;
    param_2->ai_lane_steering_state = 0;
    param_2->front_wheel_angle = angle;
    Collision_BuildBoundingMatrix(
        param_1->cached_last_pos_x,
        param_1->cached_last_pos_y,
        param_1->cached_last_pos_z - param_1->ground_elevation_baseline,
        param_1->chassis_half_width,
        param_1->chassis_half_length,
        param_1->visualHeadingAngle,
        param_1->collision_filter_flags,
        &param_1->collision_snapshot);
    Collision_BuildBoundingMatrix(
        param_2->cached_last_pos_x,
        param_2->cached_last_pos_y,
        param_2->cached_last_pos_z - param_2->ground_elevation_baseline,
        param_2->chassis_half_width,
        param_2->chassis_half_length,
        param_2->visualHeadingAngle,
        param_2->collision_filter_flags,
        &param_2->collision_snapshot);
    param_1->front_axle_pos_x = param_1->cached_last_pos_x - (param_1->wheelbase_total_length >> 1) * g_SineTable[param_1->visualHeadingAngle];
    param_1->front_axle_pos_y = param_1->cached_last_pos_y - (param_1->wheelbase_total_length >> 1) * g_SineTable[param_1->visualHeadingAngle + 256];
    param_1->rear_axle_pos_x = param_1->cached_last_pos_x + (param_1->wheelbase_total_length >> 1) * g_SineTable[param_1->visualHeadingAngle];
    param_1->rear_axle_pos_y = param_1->cached_last_pos_y + (param_1->wheelbase_total_length >> 1) * g_SineTable[param_1->visualHeadingAngle + 256];
    param_2->front_axle_pos_x = param_2->cached_last_pos_x - (param_2->wheelbase_total_length >> 1) * g_SineTable[param_2->visualHeadingAngle];
    param_2->front_axle_pos_y = param_2->cached_last_pos_y - (param_2->wheelbase_total_length >> 1) * g_SineTable[param_2->visualHeadingAngle + 256];
    param_2->rear_axle_pos_x = param_2->cached_last_pos_x + (param_2->wheelbase_total_length >> 1) * g_SineTable[param_2->visualHeadingAngle];
    param_2->rear_axle_pos_y = param_2->cached_last_pos_y + (param_2->wheelbase_total_length >> 1) * g_SineTable[param_2->visualHeadingAngle + 256];
    param_1->external_impulse_state = 0;
    param_1->impulse_magnitude_x = 0.0;
    param_1->impulse_magnitude_y = 0.0;
    param_2->external_impulse_state = 0;
    param_2->impulse_magnitude_x = 0.0;
    param_2->impulse_magnitude_y = 0.0;
    Vehicle_UpdateGroundAlignment(param_1);
    Vehicle_UpdateGroundAlignment(param_2);
    Vehicle_CommitCachedPosition(param_1);
    Vehicle_CommitCachedPosition(param_2);
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_VEHICLE,
        param_1->vehicle_id,
        param_1,
        &param_1->physics_state,
        param_1->physics_state.worldX,
        param_1->physics_state.worldY);
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_VEHICLE,
        param_2->vehicle_id,
        param_2,
        &param_2->physics_state,
        param_2->physics_state.worldX,
        param_2->physics_state.worldY);
}

//----- (0041A590) --------------------------------------------------------
void Vehicle_ForceInstantUTurn(VehicleEntityMaster* param_1)
{
    int32_t heading;

    param_1->steering_correction_rate = 0;
    param_1->is_auto_aligning = 0;
    switch (param_1->binned_heading_axis)
    {
    case HEADING_NORTH:
        param_1->binned_heading_axis = HEADING_SOUTH;
        heading = 0;
        goto set_heading;
    case HEADING_SOUTH:
        param_1->binned_heading_axis = HEADING_NORTH;
        heading = 512;
        goto set_heading;
    case HEADING_WEST:
        param_1->binned_heading_axis = HEADING_EAST;
        heading = 256;
        goto set_heading;
    case HEADING_EAST:
        param_1->binned_heading_axis = HEADING_WEST;
        heading = 768;
    set_heading:
        param_1->front_wheel_angle = heading;
        param_1->visualHeadingAngle = heading;
        break;
    default:
        break;
    }
    param_1->front_axle_pos_x = param_1->physics_state.worldX - g_SineTable[param_1->physics_state.angle] * (int16_t)(param_1->wheelbase_total_length >> 1);
    param_1->front_axle_pos_y = param_1->physics_state.worldY - g_SineTable[param_1->physics_state.angle + 256] * (int16_t)(param_1->wheelbase_total_length >> 1);
    param_1->rear_axle_pos_x = param_1->physics_state.worldX + g_SineTable[param_1->physics_state.angle] * (int16_t)(param_1->wheelbase_total_length >> 1);
    param_1->rear_axle_pos_y = param_1->physics_state.worldY + g_SineTable[param_1->physics_state.angle + 256] * (int16_t)(param_1->wheelbase_total_length >> 1);
}

