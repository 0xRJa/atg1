#include "pursuit.h"
#include "traffic.h"
#include "map.h"
#include "prop.h"
#include "ped.h"
#include "pathing.h"
#include "gmath.h"
#include "asmutil.h"
#include "sound.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Squad_RegistryReset in plain form */
#include <stdlib.h>
#include <math.h>

/* Dispatch allows g_ActivePursuitUnitCount to reach 3, and the fire-engine
   spawn stores both tables at that index. The segment table is 4 words in
   the original image (005F3A20, dw 4 dup). The type table was only 3 dwords,
   so the fourth store spilled into g_TotalActiveSquads; the extra slot keeps
   that counter intact. Scan loops still stop at 3. */
int g_ActivePursuitType[4];
int16_t g_TotalActiveSquads;
/* Four police calls. See PursuitSquadGroup. */
PursuitSquadGroup g_ActivePursuitGroups[4];
int16_t g_ActivePursuitUnitCount;
int16_t g_ActivePursuitCount;
int16_t g_ActivePursuitRoadSegmentId[4];

VehicleEntityMaster* g_pActivePursuitTargetVehicle;

//----- (0042C9D0) --------------------------------------------------------
void Squad_RegistryReset()
{
    int16_t i;
    int16_t j;

    for (i = 0; i < 4; ++i)
    {
        g_ActivePursuitGroups[i].global_obj_idx = -1;
        g_ActivePursuitGroups[i].center_x = 0;
        g_ActivePursuitGroups[i].center_y = 0;
        g_ActivePursuitGroups[i].center_z = 0;
        g_ActivePursuitGroups[i].target_vehicle_handle = -1;
        g_ActivePursuitGroups[i].tracking_status = -1;
        for (j = 0; j < 10; ++j)
            g_ActivePursuitGroups[i].squad_members[j] = -1;
    }
    for (i = 0; i < 3; ++i)
    {
        g_ActivePursuitType[i] = 0;
        g_ActivePursuitRoadSegmentId[i] = -1;
    }
    g_ActivePursuitUnitCount = 0;
    g_TotalActiveSquads = 0;
    g_ActivePursuitCount = 0;
}

//----- (0042CA80) --------------------------------------------------------
int16_t Squad_IsObjectWithinRange(int32_t globalObjectIdx)
{
    PursuitSquadGroup* pGroup;
    GlobalObjectEntry* pObj;
    int32_t dx;
    int32_t groupGridY;
    int32_t objGridY;
    int32_t dy;
    int32_t objGridX;
    int32_t groupGridX;

    pObj = Game_GetGlobalObjectById(globalObjectIdx);

    /* Convert world coordinates to coarse grid/block coordinates */
    objGridX = pObj->physics.worldX >> 22;
    objGridY = pObj->physics.worldY >> 22;

    for (pGroup = g_ActivePursuitGroups; ; ++pGroup)
    {
        if (pGroup >= &g_ActivePursuitGroups[4])
            return 0;

        if (pGroup->target_vehicle_handle > 0)
        {
            groupGridX = pGroup->center_x >> 6;

            /* Calculate Manhattan distance (|dx| + |dy|) */
            dx = objGridX - groupGridX;
            if (dx < 0)
                dx = -dx;
            groupGridY = pGroup->center_y >> 6;
            dy = objGridY - groupGridY;
            if (dy < 0)
                dy = -dy;

            dx += dy;
            if (dx < 40 && dx > -40)
            {
                break;
            }
        }
    }

    return 1;
}

//----- (0042CB00) --------------------------------------------------------
int16_t Pursuit_TerminateGroupChase(int16_t vehicleEntityHandleId)
{
    int16_t i; // ax
    int32_t v2; // edi
    GlobalObjectEntry* GlobalObjectById; // eax
    int16_t ownerHandle; // ax
    int16_t tracking_status; // ax

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == vehicleEntityHandleId)
            break;
    }
    if (i == 4)
        return -1;

    v2 = i;
    GlobalObjectById = Game_GetGlobalObjectById(g_ActivePursuitGroups[v2].global_obj_idx);
    if (GlobalObjectById->ownerType == 1)
    {
        ownerHandle = GlobalObjectById->ownerHandle;
        if (ownerHandle != -1)
            Garbage_FlagCruiserForRetirement(ownerHandle);
    }
    tracking_status = g_ActivePursuitGroups[v2].tracking_status;
    if (tracking_status > -1)
        GlobalObj_DestroyInstance(tracking_status);
    g_ActivePursuitGroups[v2].global_obj_idx = -1;
    --g_TotalActiveSquads;
    g_ActivePursuitGroups[v2].center_x = 0;
    g_ActivePursuitGroups[v2].center_y = 0;
    g_ActivePursuitGroups[v2].center_z = 0;
    g_ActivePursuitGroups[v2].target_vehicle_handle = -1;
    g_ActivePursuitGroups[v2].tracking_status = -1;

    return vehicleEntityHandleId;
}

//----- (0042CBC0) --------------------------------------------------------
int16_t Squad_FindClosestAvailableGroup(RoadSegment* pSeg)
{
    int16_t v1; // si
    int16_t v2; // di
    struct VehicleEntityMaster* pOccupyingVehicle; // eax
    int v4; // ecx
    int16_t center_x; // dx
    int16_t v6; // ax
    int16_t v7; // bx
    int16_t v8; // ax
    int16_t v9; // ax
    int16_t v11; // [esp+10h] [ebp-4h]
    int16_t v12; // [esp+12h] [ebp-2h]

    v12 = -1;
    v1 = 10000;
    v2 = 0;
    pOccupyingVehicle = pSeg->pOccupyingVehicle;
    v11 = pOccupyingVehicle->physics_state.worldX >> 22;
    v4 = pOccupyingVehicle->physics_state.worldY >> 22;
    do
    {
        if (g_ActivePursuitGroups[v2].global_obj_idx != -1 && g_ActivePursuitGroups[v2].target_vehicle_handle == -1)
        {
            center_x = g_ActivePursuitGroups[v2].center_x;
            if (center_x > 0)
            {
                v6 = abs(v11 - (center_x >> 6));
                v7 = v6 * v6;
                v8 = abs((int16_t)v4 - (g_ActivePursuitGroups[v2].center_y >> 6));
                v9 = v7 + v8 * v8;
                if (v1 > v9)
                {
                    v1 = v9;
                    v12 = v2;
                }
            }
        }
        ++v2;
    } while (v2 < 4);
    return v12;
}

//----- (0042CC80) --------------------------------------------------------
void Traffic_UpdateVehicleNavigation_AI9(VehicleEntityMaster* param_1)
{
    Traffic_UpdateVehicleNavigation(param_1);
}

//----- (0042CC90) --------------------------------------------------------
void Pursuit_UnregisterTargetSegment(RoadSegment* param_1)
{
    int16_t i; // cx
    bool v2; // cc
    VehicleEntityMaster* v3; // edi

    for (i = 0; i < 3; ++i)
    {
        if (g_ActivePursuitRoadSegmentId[i] == param_1->segment_id)
            break;
    }
    if (i < 3)
    {
        v2 = g_ActivePursuitUnitCount <= 0;
        g_ActivePursuitRoadSegmentId[i] = -1;
        if (!v2)
            --g_ActivePursuitUnitCount;
        if (param_1->attached_pursuit_vehicle_id > -1)
        {
            v3 = Vehicle_GetFromId(param_1->masterVehicleId);
            GlobalObject_DestroyInstance(param_1->attached_pursuit_vehicle_id);
            v3->childAttachmentObject1 = 0;
        }
        Vehicle_Teardown(param_1->masterVehicleId);
        if (param_1->segment_id == g_ActiveProcessingSlotId)
            g_ActiveProcessingSlotId = -1;
        RoadSegment_Clear(param_1);
        --g_ActivePursuitCount;
    }
}

//----- (0042CD40) --------------------------------------------------------
int16_t Entity_SpawnFireAndInitializeRole(int16_t roadSegmentId, int16_t fireStationId)
{
    RoadSegment* RoadSegment; // edi
    VehicleEntityMaster* v4; // esi
    int16_t PoolSlot; // bx
    int16_t v5; // ax
    int16_t segment_id; // dx
    int v7; // eax
    int16_t v8; // ax

    PoolSlot = Entity_AllocatePoolSlot(
        (g_GameSpawnPointTable->fire_station[fireStationId].x << 22) + 0x200000,
        (g_GameSpawnPointTable->fire_station[fireStationId].y << 22) + 0x200000,
        (g_GameSpawnPointTable->fire_station[fireStationId].z << 22) + 0x3E0000,
        42,
        1);
    if (PoolSlot <= -1)
        return PoolSlot;
    RoadSegment = Game_GetRoadSegment(roadSegmentId);
    if (RoadSegment)
    {
        v4 = Vehicle_GetFromId(PoolSlot);
        v5 = v4->vehicle_id + 200;
        v4->currentDriverEntityHandle = v5;
        Pedestrian_GetFromId(v5)->persistenceTier = 6;
        v4->hasCollision = 1;
        v4->current_path_index = 1;
        v4->road_segment_id = roadSegmentId;
        v4->braking_deceleration_limit = 6;
        v4->driverAIClass = VEHICLE_CONTROL_PURSUIT_AI_09;
        v4->trafficPacifierSpeedLimit = 10;
        v4->entity_type = 0;
        RoadSegment->baseConnectionIndex = 0;
        RoadSegment->activeConnectionCount = 0;
        RoadSegment->scriptAiMode = AI_MODE_CRUISE;
        RoadSegment->pathfind_origin_segment_id = RoadSegment->segment_id;
        RoadSegment->masterVehicleId = PoolSlot;
        RoadSegment->async_search_ticks = 0;
        RoadSegment->pOccupyingVehicle = v4;
        RoadSegment->controllerSlotState = 6;
        segment_id = RoadSegment->segment_id;
        ++g_ActivePursuitCount;
        v7 = g_ActivePursuitUnitCount;
        g_ActivePursuitRoadSegmentId[g_ActivePursuitUnitCount] = segment_id;
        g_ActivePursuitType[v7] = 2500;
        ++g_ActivePursuitUnitCount;
        v8 = GlobalObject_SpawnAttached(v4->vehicle_id, 5, -1, -6, 0x32u);
        RoadSegment->attached_pursuit_vehicle_id = v8;
        v4->childAttachmentObject1 = v8;
        if (RoadSegment->attached_pursuit_vehicle_id == -1)
        {
            Vehicle_Teardown(RoadSegment->masterVehicleId);
            PoolSlot = -1;
        }
        return PoolSlot;
    }
    return -1;
}

//----- (0042CEB0) --------------------------------------------------------
void Pursuit_LinkCruiserToPathfinder(RoadSegment* param_1, PursuitSquadGroup* param_2)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // ebx
    int32_t v3; // ebp
    int16_t center_z; // ax
    int16_t center_y; // dx
    int16_t v6; // cx
    int16_t v7; // di
    int32_t AIPathfinderStatus; // eax
    int16_t srcY; // [esp+10h] [ebp-4h]
    int16_t srcY_2; // [esp+12h] [ebp-2h]

    pOccupyingVehicle = param_1->pOccupyingVehicle;
    g_pActivePursuitTargetVehicle = pOccupyingVehicle;
    v3 = pOccupyingVehicle->physics_state.worldX >> 22;
    srcY_2 = pOccupyingVehicle->physics_state.worldY >> 22;
    srcY = pOccupyingVehicle->physics_state.worldZ >> 22;
    param_1->tile.x = param_2->center_x >> 6;
    param_1->tile.y = param_2->center_y >> 6;
    center_z = param_2->center_z;
    param_1->isRoadblockActive = 0;
    param_1->tile.z = center_z >> 6;
    Vehicle_IfModel37_SetChildAttachment1(pOccupyingVehicle);
    pOccupyingVehicle->childAttachmentObject2 = 1;
    if (g_ActiveProcessingSlotId < 0)
    {
        param_1->async_search_ticks = 0;
        g_pActivePursuitTargetVehicle = pOccupyingVehicle;
        pOccupyingVehicle->current_path_index = 1;
        if ((g_WorldGridTileMapArray[0][srcY_2 + (srcY << 8)][(int16_t)v3] & 0xF) != 0
            && (center_y = param_2->center_y,
                v6 = param_2->center_z,
                v7 = param_2->center_x >> 6,
                (g_WorldGridTileMapArray[0][4 * (int16_t)(v6 & 0xFFC0)][4 * (int16_t)(center_y & 0xFFC0) + v7] & 0xF) != 0))
        {
            AIPathfinderStatus = Path_QueryAIPathfinderStatus(
                v3,
                srcY_2,
                srcY,
                v7,
                center_y >> 6,
                v6 >> 6,
                5u,
                param_1->segment_id);
        }
        else
        {
            AIPathfinderStatus = 0;
        }
        if (!AIPathfinderStatus)
            param_1->scriptAiMode = ROAD_MODE_27;
        if (AIPathfinderStatus == 3)
        {
            param_1->previousScriptAiMode = 2;
            param_1->scriptAiMode = ROAD_MODE_02;
        }
    }
    else
    {
        param_1->scriptAiMode = ROAD_MODE_05;
        param_1->previousScriptAiMode = 5;
        pOccupyingVehicle->is_handbrake_active = 1;
        pOccupyingVehicle->is_emergency_braking = 1;
        pOccupyingVehicle->currentVelocitySigned = 0;
    }
}

//----- (0042D020) --------------------------------------------------------
void Pursuit_UpdateInterceptVehicleState(RoadSegment* pSegment, int16_t pursuitSlotIdx)
{
    struct VehicleEntityMaster* pOccupyingVehicle; // edi
    PursuitSquadGroup* v3; // esi
    int32_t v4; // rax
    int16_t v5; // bx
    int32_t v6; // rax
    int16_t masterVehicleId; // ax

    pOccupyingVehicle = pSegment->pOccupyingVehicle;
    v3 = &g_ActivePursuitGroups[pursuitSlotIdx];
    v4 = (int16_t)(pOccupyingVehicle->physics_state.worldY >> 22) - (v3->center_y >> 6);
    v5 = abs(v4);
    v6 = (int16_t)(pOccupyingVehicle->physics_state.worldX >> 22) - (v3->center_x >> 6);
    if ((int16_t)(v5 + abs(v6)) > 2)
    {
        v3->target_vehicle_handle = pOccupyingVehicle->vehicle_id;
        pSegment->scriptAiMode = AI_MODE_CRUISE;
        Pursuit_LinkCruiserToPathfinder(pSegment, v3);
    }
    else
    {
        masterVehicleId = pSegment->masterVehicleId;
        pSegment->scriptAiMode = AI_MODE_TRAFFIC_LIGHT_WAIT;
        v3->target_vehicle_handle = masterVehicleId;
        pSegment->isRoadblockActive = 0;
    }
}

static __inline PursuitSquadGroup* PursuitGroups_GetByVehicleId(int16_t vehicleId)
{
    int16_t i;

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == vehicleId)
            break;
    }
    if (i >= 4 || i < 0 || vehicleId < 0)
        return NULL;
    return &g_ActivePursuitGroups[i];
}
static __inline void PursuitGroups_DestroyCallObject(int16_t vehicleId)
{
    int16_t i;

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == vehicleId)
            break;
    }
    if (i != 4)
        GlobalObj_DestroyInstance(g_ActivePursuitGroups[i].global_obj_idx);
}
static __inline int16_t PursuitGroups_FindUnassignedCall(void)
{
    int16_t i;

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == -1 && g_ActivePursuitGroups[i].global_obj_idx != -1)
            return i;
    }
    return -1;
}
static __inline int16_t Pursuit_GetObjectDistance(int16_t fromObject, int16_t toObject)
{
    GlobalObjectEntry* pFrom;
    GlobalObjectEntry* pTo;
    int16_t dx;
    int16_t dy;

    pFrom = Game_GetGlobalObjectById(fromObject);
    pTo = Game_GetGlobalObjectById(toObject);
    dx = abs((int16_t)(pTo->physics.worldX >> 16) - (int16_t)(pFrom->physics.worldX >> 16));
    dy = abs((int16_t)(pTo->physics.worldY >> 16) - (int16_t)(pFrom->physics.worldY >> 16));
    return (int16_t)sqrt((double)(dx * dx + dy * dy));
}

static __inline int32_t Pursuit_FindClosestFireStation(PursuitSquadGroup* pursuitParams)
{
    int32_t distance;
    int32_t bestDistance;
    int16_t i;
    int32_t bestStation;
    int16_t x;
    int16_t y;

    bestDistance = 65355;
    bestStation = -1;
    x = pursuitParams->center_x >> 6;
    y = pursuitParams->center_y >> 6;
    for (i = 0; i < 4; ++i)
    {
        distance = abs(g_LaneNodes[i].y - y) + abs(g_LaneNodes[i].x - x);
        if (bestDistance > distance)
        {
            bestDistance = distance;
            bestStation = i;
        }
    }
    return bestStation;
}

//----- (0042D0C0) --------------------------------------------------------
int16_t Pursuit_SpawnOrRedirectSquad(PursuitSquadGroup* pursuitParams, int16_t pursuitSlotIdx)
{
    int16_t slot;
    int16_t i;
    RoadSegment* segment;
    int16_t segmentId;
    int16_t station;
    int16_t result;
    VehicleEntityMaster* vehicle;

    if (g_ActivePursuitCount < 3)
    {
        slot = -1;
    }
    else
    {
        for (i = 0; i < 3; ++i)
        {
            if (g_ActivePursuitRoadSegmentId[i] == -1)
            {
                slot = -1;
                goto found;
            }
        }
        for (slot = 0; slot < 3; ++slot)
        {
            segment = Game_GetRoadSegment(slot);
            if (segment && segment->isRoadblockActive == 1 && g_ActivePursuitRoadSegmentId[slot] == segment->segment_id)
                goto found;
        }
        slot = -2;
    }
found:
    if (slot == -2)
        return -1;
    if (slot == -1)
    {
        segmentId = RoadSegments_FindFreeDynamicSlot();
        if (segmentId > -1)
        {
            segment = Game_GetRoadSegment(segmentId);
            if (Entity_SpawnFireAndInitializeRole(segmentId, Pursuit_FindClosestFireStation(pursuitParams)) > -1)
            {
                Pursuit_LinkCruiserToPathfinder(segment, pursuitParams);
                return segment->pOccupyingVehicle->vehicle_id;
            }
            for (station = 0; station < 4; ++station)
            {
                result = Entity_SpawnFireAndInitializeRole(segmentId, station);
                if (result > -1)
                {
                    Pursuit_LinkCruiserToPathfinder(segment, pursuitParams);
                    return segment->pOccupyingVehicle->vehicle_id;
                }
            }
            if (result == -1)
                return -1;
        }
        else
            return -1;
    }
    else
    {
        segment = Game_GetRoadSegment(g_ActivePursuitRoadSegmentId[slot]);
        if (segment)
        {
            Pursuit_UpdateInterceptVehicleState(segment, pursuitSlotIdx);
            vehicle = segment->pOccupyingVehicle;
            vehicle->is_emergency_braking = 1;
            vehicle->is_handbrake_active = 1;
            vehicle->currentVelocitySigned = 0;
            return vehicle->vehicle_id;
        }
    }
    return -1;
}

//----- (0042D2F0) --------------------------------------------------------
void Pursuit_InitializeTargetRoute(RoadSegment* pRoad)
{
    VehicleEntityMaster* vehicle;
    int16_t srcX;
    int16_t srcY;
    int16_t srcZ;

    vehicle = pRoad->pOccupyingVehicle;
    if (vehicle)
    {
        g_pActivePursuitTargetVehicle = pRoad->pOccupyingVehicle;
        srcX = vehicle->physics_state.worldX >> 22;
        srcY = vehicle->physics_state.worldY >> 22;
        srcZ = vehicle->physics_state.worldZ >> 22;
        g_LevelTriggerPool[pRoad->node_connections[pRoad->baseConnectionIndex]].linkedSegmentId = pRoad->segment_id;
        if (vehicle) /* retail tests the vehicle a second time here */
        {
            Player_FindClosestSpawnPoint(pRoad);
            Vehicle_ResetAttachedObjects(vehicle);
            vehicle->childAttachmentObject2 = 0;
            pRoad->isRoadblockActive = 1;
            if (g_ActiveProcessingSlotId < 0)
            {
                pRoad->async_search_ticks = 0;
                g_pActivePursuitTargetVehicle = vehicle;
                vehicle->current_path_index = 1;
                if ((g_WorldGridTileMapArray[srcZ][srcY][srcX] & 0xF) > 0
                    && (g_WorldGridTileMapArray[pRoad->tile.z][pRoad->tile.y][pRoad->tile.x] & 0xF) != 0)
                {
                    G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                        srcX, srcY, srcZ,
                        pRoad->tile.x, pRoad->tile.y, pRoad->tile.z,
                        5, pRoad->segment_id);
                }
                else
                {
                    pRoad->scriptAiMode = AI_MODE_DEACTIVATED;
                }
                pRoad->previousScriptAiMode = 40;
                pRoad->scriptAiMode = 40;
                if (!G_LastPathfindRecallStatus)
                {
                    pRoad->scriptAiMode = ROAD_MODE_27;
                }
                else if (G_LastPathfindRecallStatus == 3)
                {
                    pRoad->scriptAiMode = ROAD_MODE_23;
                    pRoad->previousScriptAiMode = 35;
                }
            }
        }
    }
}

//----- (0042D440) --------------------------------------------------------
void Pursuit_EvaluateCrimeNodeDispatch(int16_t objectInstanceId)
{
    int16_t pursuitSlotIdx;
    GlobalObjectEntry* object;
    int16_t vehicleId;
    int16_t i;
    int16_t model;
    LevelTrigger anchor;
    uint16_t tileY;
    uint16_t tileX;
    uint16_t tileZ;
    int32_t dx;
    int32_t dy;
    int16_t result;
    PursuitSquadGroup pursuitParams;

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].global_obj_idx == objectInstanceId
            || g_ActivePursuitGroups[i].tracking_status == objectInstanceId)
            return;
    }
    pursuitSlotIdx = -1;
    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].global_obj_idx == -1)
        {
            pursuitSlotIdx = i;
            break;
        }
    }
    if (pursuitSlotIdx <= -1 || g_TotalActiveSquads >= 4 || g_ActivePursuitUnitCount >= 4)
        return;
    object = Game_GetGlobalObjectById(objectInstanceId);
    if (object->objectTypeId != 18 || Squad_IsObjectWithinRange(objectInstanceId) == 1)
        return;
    vehicleId = object->ownerHandle;
    if (vehicleId > -1 && object->ownerType == 1)
    {
        model = Vehicle_GetFromId(vehicleId)->model_id;
        if (model == 11 || model == 13)
            return;
    }
    pursuitParams.global_obj_idx = objectInstanceId;
    pursuitParams.center_x = object->physics.worldX >> 16;
    pursuitParams.center_y = object->physics.worldY >> 16;
    pursuitParams.center_z = object->physics.worldZ >> 16;
    for (i = 0; i < 4; ++i)
    {
        if ((int16_t)(abs((pursuitParams.center_y >> 6) - (g_ActivePursuitGroups[i].center_y >> 6))
            + abs((pursuitParams.center_x >> 6) - (g_ActivePursuitGroups[i].center_x >> 6))) <= 2)
        {
            GlobalObject_SetUnknown0x12To1(objectInstanceId);
            g_ActivePursuitGroups[i].tracking_status = objectInstanceId;
            return;
        }
    }
    anchor.coord.tile.x = object->physics.worldX >> 22;
    anchor.coord.tile.y = object->physics.worldY >> 22;
    anchor.coord.tile.z = object->physics.worldZ >> 22;
    if (!Map_AnchorCoordinateToRoad(&anchor.coord))
        return;
    tileZ = anchor.coord.tile.z;
    if ((pursuitParams.center_z >> 6) != tileZ)
        return;
    tileX = anchor.coord.tile.x;
    tileY = anchor.coord.tile.y;
    dx = abs((pursuitParams.center_x >> 6) - tileX);
    dy = abs((pursuitParams.center_y >> 6) - tileY);
    if (dx <= dy)
        dx = dy;
    if (dx >= 5)
        return;
    pursuitParams.center_x = tileX << 6;
    pursuitParams.center_y = tileY << 6;
    pursuitParams.center_z = tileZ << 6;
    GlobalObject_SetUnknown0x12To1(objectInstanceId);
    g_ActivePursuitGroups[pursuitSlotIdx].global_obj_idx = objectInstanceId;
    g_ActivePursuitGroups[pursuitSlotIdx].center_x = pursuitParams.center_x;
    g_ActivePursuitGroups[pursuitSlotIdx].center_y = pursuitParams.center_y;
    g_ActivePursuitGroups[pursuitSlotIdx].center_z = pursuitParams.center_z;
    ++g_TotalActiveSquads;
    result = Pursuit_SpawnOrRedirectSquad(&pursuitParams, pursuitSlotIdx);
    if (result == -1)
    {
        g_ActivePursuitGroups[pursuitSlotIdx].global_obj_idx = -1;
        g_ActivePursuitGroups[pursuitSlotIdx].center_x = -1;
        g_ActivePursuitGroups[pursuitSlotIdx].center_y = -1;
        g_ActivePursuitGroups[pursuitSlotIdx].center_z = -1;
        --g_TotalActiveSquads;
    }
    g_ActivePursuitGroups[pursuitSlotIdx].target_vehicle_handle = result;
}

//----- (0042D760) --------------------------------------------------------
int16_t Vehicle_TurnTowardsTarget(RoadSegment* param_1, PursuitSquadGroup* param_2)
{
    GlobalObjectEntry* GlobalObjectById;
    GlobalObjectEntry* v3;
    int16_t v6;

    GlobalObjectById = Game_GetGlobalObjectById(param_2->global_obj_idx);
    v3 = Game_GetGlobalObjectById(param_1->attached_pursuit_vehicle_id);
    v6 = Math_Atan2_FixedPoint(
        GlobalObjectById->physics.worldY - v3->physics.worldY,
        GlobalObjectById->physics.worldX - v3->physics.worldX);
    v6 -= v3->physics.angle;
    v6 += 1024;
    v6 &= 0x3FF;
    if (v6)
    {
        if (v6 <= 512)
            v3->physics.angle = v3->physics.angle + 3;
        else
            v3->physics.angle = v3->physics.angle - 3;
        if (v6 <= 3 && v6 >= -3)
            v6 = 0;
        v3->physics.angle &= 0x3FF;
        return v6 == 0 ? 1 : -1;
    }
    return 1;
}

//----- (0042D7F0) --------------------------------------------------------
int16_t AI_InterpolatePursuitSteering(RoadSegment* pSegment, PursuitSquadGroup* pGroup)
{
    struct VehicleEntityMaster* pTargetCar;
    GlobalObjectEntry* pPursuitCar;
    int16_t v5;

    pTargetCar = pSegment->pOccupyingVehicle;
    pPursuitCar = Game_GetGlobalObjectById(pSegment->attached_pursuit_vehicle_id);
    v5 = Math_Atan2_FixedPoint(
        pTargetCar->physics_state.worldY - pPursuitCar->physics.worldY,
        pTargetCar->physics_state.worldX - pPursuitCar->physics.worldX);
    v5 -= pPursuitCar->physics.angle;
    v5 += 1024;
    v5 &= 0x3FF;
    if (v5 <= 512)
        pPursuitCar->physics.angle = pPursuitCar->physics.angle + 3;
    else
        pPursuitCar->physics.angle = pPursuitCar->physics.angle - 3;
    pPursuitCar->physics.angle &= 0x3FF;
    if (v5 <= 3 && v5 >= -3)
        v5 = 0;
    return v5 == 0 ? 1 : -1;
}

//----- (0042D870) --------------------------------------------------------
int16_t Pursuit_IsVehicleTargetedByActiveSquad(int16_t vehicleId)
{
    int16_t i; // dx
    int16_t v2; // ax

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == vehicleId)
            break;
    }
    v2 = i == 4 ? -1 : i;
    if (v2 < 0)
        return 0;
    return g_ActivePursuitGroups[v2].squad_members[0] > -1;
}

static __inline int16_t PursuitGroups_FindByVehicleId(int16_t vehicleId)
{
    int16_t i;

    for (i = 0; i < 4; ++i)
    {
        if (g_ActivePursuitGroups[i].target_vehicle_handle == vehicleId)
            break;
    }
    if (i == 4)
        return -1;
    return i;
}
static __inline int16_t PursuitGroups_HasSquad(int16_t vehicleId)
{
    int16_t group;
    int16_t result;

    group = PursuitGroups_FindByVehicleId(vehicleId);
    if (group < 0)
        result = 0;
    else
        result = g_ActivePursuitGroups[group].squad_members[0] > -1;
    return result;
}

//----- (0042D8C0) --------------------------------------------------------
void PursuitGroups_RemoveVehicleId(int16_t vehicleId)
{
    int32_t group;
    int32_t count;
    int32_t k;
    int16_t* squad;

    group = PursuitGroups_FindByVehicleId(vehicleId);
    if (PursuitGroups_HasSquad(vehicleId))
    {
        count = 0;
        squad = g_ActivePursuitGroups[group].squad_members;
        while (count < 9 && squad[count] != -1)
            ++count;
        if (count > 0)
        {
            for (k = count - 1; k > -1; --k)
                GlobalObject_DestroyInstance(g_ActivePursuitGroups[group].squad_members[k]);
        }
        memset(squad, 0xFF, sizeof(g_ActivePursuitGroups[group].squad_members));
    }
}

//----- (0042D9A0) --------------------------------------------------------
int16_t AI_ProcessTacticalAmbush(RoadSegment* roadSegment)
{
    int32_t curDist;
    int16_t headingX;
    int16_t dist;
    int16_t member;
    GlobalObjectEntry* pCar;
    GlobalObjectEntry* pTarget;
    VehicleEntityMaster* pVehicle;
    int32_t i;
    int16_t remainder;
    int16_t squadSlot;
    int32_t spawnSlot;
    int32_t destX;
    int32_t tileZ;
    int16_t closest;
    int16_t result;
    int16_t angle;
    int32_t tileY;
    int16_t count;
    int16_t* pSegmentId;
    int16_t groupIdx;
    int16_t nextDist;
    int16_t headingY;
    int32_t destY;
    PursuitSquadGroup* pGroup;
    int16_t n;
    int32_t tileX;

    remainder = 0;
    pVehicle = roadSegment->pOccupyingVehicle;
    switch (pVehicle->binned_heading_axis)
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
    default:
        headingX = 0;
        headingY = 0;
        break;
    }
    result = 0;
    tileX = pVehicle->physics_state.worldX >> 22;
    tileY = pVehicle->physics_state.worldY >> 22;
    tileZ = pVehicle->physics_state.worldZ >> 22;
    if (pVehicle->damagePercent >= 100)
    {
        if (PursuitGroups_HasSquad(pVehicle->vehicle_id) == 1)
        {
            roadSegment->scriptAiMode = ROAD_MODE_97;
        }
        else
        {
            if (roadSegment->scriptAiMode < AI_MODE_COMMAND_EXIT_VEHICLE)
            {
                PursuitGroups_DestroyCallObject(roadSegment->masterVehicleId);
                Pursuit_TerminateGroupChase(pVehicle->vehicle_id);
            }
            roadSegment->scriptAiMode = AI_MODE_DEACTIVATED;
        }
    }
    else
    {
        for (i = 0, pSegmentId = g_ActivePursuitRoadSegmentId; pSegmentId < &g_ActivePursuitRoadSegmentId[3]; ++pSegmentId, ++i)
        {
            if (*pSegmentId == roadSegment->segment_id)
            {
                if (--g_ActivePursuitType[i] == 0)
                {
                    if (PursuitGroups_HasSquad(pVehicle->vehicle_id) == 1)
                    {
                        roadSegment->scriptAiMode = ROAD_MODE_97;
                    }
                    else
                    {
                        if (roadSegment->scriptAiMode < AI_MODE_COMMAND_EXIT_VEHICLE)
                        {
                            PursuitGroups_DestroyCallObject(roadSegment->masterVehicleId);
                            Pursuit_TerminateGroupChase(pVehicle->vehicle_id);
                        }
                        roadSegment->scriptAiMode = AI_MODE_DEACTIVATED;
                    }
                }
                break;
            }
        }
    }

    switch (roadSegment->scriptAiMode)
    {
    case AI_MODE_CRUISE:
        destY = roadSegment->tile.y;
        destX = roadSegment->tile.x;
        nextDist = abs(headingY - destY + tileY) > abs(headingX - destX + tileX)
            ? abs(headingY - destY + tileY) : abs(headingX - destX + tileX);
        curDist = abs(tileY - destY) > abs(tileX - destX) ? abs(tileY - destY) : abs(tileX - destX);
        if (abs(tileZ - roadSegment->tile.z))
            nextDist = curDist + 500;
        if (roadSegment->target_tile_x
            && (curDist >= 5 || (pVehicle->currentVelocitySigned && nextDist < curDist) || nextDist >= 500))
        {
            result = 1;
        }
        else
        {
            pVehicle->is_emergency_braking = 1;
            pVehicle->is_handbrake_active = 1;
            roadSegment->scriptAiMode = AI_MODE_TRAFFIC_LIGHT_WAIT;
        }
        break;
    case ROAD_MODE_02:
        if (g_ActiveProcessingSlotId == -1)
        {
            if (G_LastPathfindRecallStatus == 1)
            {
                roadSegment->scriptAiMode = AI_MODE_CRUISE;
                pVehicle->is_handbrake_active = 0;
                pVehicle->is_emergency_braking = 0;
            }
            else if (G_LastPathfindRecallStatus == 0)
            {
                roadSegment->scriptAiMode = ROAD_MODE_27;
            }
            result = 1;
        }
        else if (pVehicle->currentVelocitySigned > 0)
        {
            pVehicle->current_applied_force = 0;
            pVehicle->is_handbrake_active = 1;
            pVehicle->is_emergency_braking = 1;
        }
        break;
    case ROAD_MODE_05:
        if (g_ActiveProcessingSlotId == -1)
        {
            if ((g_WorldGridTileMapArray[tileZ][tileY][tileX] & 0xF)
                && (g_WorldGridTileMapArray[roadSegment->tile.z][roadSegment->tile.y][roadSegment->tile.x] & 0xF))
            {
                G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                    tileX, tileY, tileZ,
                    roadSegment->tile.x, roadSegment->tile.y, roadSegment->tile.z,
                    5, roadSegment->segment_id);
                roadSegment->scriptAiMode = ROAD_MODE_02;
                roadSegment->previousScriptAiMode = ROAD_MODE_02;
            }
            else
            {
                roadSegment->scriptAiMode = ROAD_MODE_27;
            }
        }
        else
        {
            roadSegment->scriptAiMode = ROAD_MODE_05;
        }
        break;
    case 8:
        destY = roadSegment->tile.y;
        destX = roadSegment->tile.x;
        nextDist = abs(headingY - destY + tileY) > abs(headingX - destX + tileX)
            ? abs(headingY - destY + tileY) : abs(headingX - destX + tileX);
        curDist = abs(tileY - destY) > abs(tileX - destX) ? abs(tileY - destY) : abs(tileX - destX);
        if (roadSegment->target_tile_x && (curDist >= 5 || (pVehicle->currentVelocitySigned && nextDist < curDist)))
        {
            pVehicle->is_emergency_braking = 1;
            pVehicle->is_handbrake_active = 1;
            result = 1;
        }
        else
        {
            pVehicle->is_emergency_braking = 1;
            pVehicle->is_handbrake_active = 1;
            roadSegment->scriptAiMode = AI_MODE_TRAFFIC_LIGHT_WAIT;
        }
        break;
    case AI_MODE_TRAFFIC_LIGHT_WAIT:
        pVehicle->is_handbrake_active = 1;
        pVehicle->is_emergency_braking = 1;
        pVehicle->current_applied_force = 0;
        if (pVehicle->currentVelocitySigned == 0)
            roadSegment->scriptAiMode = 20;
        else if (pVehicle->currentVelocitySigned > 0)
            --pVehicle->currentVelocitySigned;
        result = 0;
        break;
    case 20:
        pVehicle->is_handbrake_active = 1;
        pVehicle->is_emergency_braking = 1;
        roadSegment->scriptAiMode = ROAD_MODE_64;
        Game_GetGlobalObjectById(roadSegment->attached_pursuit_vehicle_id)->ownerType = 1;
        break;
    case ROAD_MODE_1E:
        closest = Squad_FindClosestAvailableGroup(roadSegment);
        if (closest == -1)
            Pursuit_InitializeTargetRoute(roadSegment);
        else
            Pursuit_UpdateInterceptVehicleState(roadSegment, closest);
        break;
    case ROAD_MODE_23:
        if (g_ActiveProcessingSlotId == -1)
        {
            if (G_LastPathfindRecallStatus == 1)
            {
                pVehicle->is_handbrake_active = 0;
                pVehicle->is_emergency_braking = 0;
                roadSegment->scriptAiMode = 40;
                roadSegment->previousScriptAiMode = 40;
            }
            else if (G_LastPathfindRecallStatus == 0)
            {
                roadSegment->scriptAiMode = ROAD_MODE_27;
            }
        }
        else if (pVehicle->currentVelocitySigned > 0)
        {
            pVehicle->current_applied_force = 0;
            pVehicle->is_handbrake_active = 1;
            pVehicle->is_emergency_braking = 1;
            result = 1;
        }
        break;
    case ROAD_MODE_27:
        groupIdx = PursuitGroups_FindByVehicleId(roadSegment->masterVehicleId);
        if (groupIdx > -1)
        {
            PursuitGroups_DestroyCallObject(roadSegment->masterVehicleId);
            Pursuit_TerminateGroupChase(pVehicle->vehicle_id);
        }
        roadSegment->scriptAiMode = AI_MODE_DEACTIVATED;
        break;
    case 40:
        if (roadSegment->target_tile_x || pVehicle->steering_correction_rate)
        {
            closest = PursuitGroups_FindUnassignedCall();
            if (closest > -1)
                Pursuit_UpdateInterceptVehicleState(roadSegment, closest);
            result = 1;
        }
        else
        {
            roadSegment->scriptAiMode = AI_MODE_DEACTIVATED;
        }
        break;
    case ROAD_MODE_64:
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (!pGroup)
            roadSegment->scriptAiMode = ROAD_MODE_27;
        else if (Vehicle_TurnTowardsTarget(roadSegment, pGroup) == 1)
            roadSegment->scriptAiMode = AI_MODE_COMMAND_EXIT_VEHICLE;
        break;
    case AI_MODE_COMMAND_EXIT_VEHICLE:
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (!pGroup)
        {
            roadSegment->scriptAiMode = ROAD_MODE_27;
            break;
        }
        squadSlot = PursuitGroups_FindByVehicleId(pVehicle->vehicle_id);
        pTarget = Game_GetGlobalObjectById(pGroup->global_obj_idx);
        g_ActivePursuitGroups[squadSlot].center_x = pTarget->physics.worldX >> 16;
        g_ActivePursuitGroups[squadSlot].center_y = pTarget->physics.worldY >> 16;
        g_ActivePursuitGroups[squadSlot].center_z = pTarget->physics.worldZ >> 16;
        dist = Pursuit_GetObjectDistance(pGroup->global_obj_idx, roadSegment->attached_pursuit_vehicle_id);
        if (dist > 320)
        {
            count = -2;
        }
        else
        {
            dist -= 52;
            count = dist / 32 + 1;
            remainder = dist % 32;
            if (remainder > 16)
                remainder = 0;
        }
        if (count == -2 || count >= 9)
        {
            roadSegment->scriptAiMode = 0xAA;
            result = 0;
            break;
        }
        if (count == -1)
        {
            roadSegment->scriptAiMode = 120;
            result = 0;
            break;
        }
        pCar = Game_GetGlobalObjectById(roadSegment->attached_pursuit_vehicle_id);
        angle = Math_Atan2_FixedPoint(
            pCar->physics.worldY - pTarget->physics.worldY,
            pCar->physics.worldX - pTarget->physics.worldX);
        for (n = 0; n < count; ++n)
        {
            if ((g_WorldGridTileMapArray[2]
                    [(pCar->physics.worldY + ((g_SineTable[angle + 256] * n) << 6)) >> 22]
                    [(pCar->physics.worldX + ((g_SineTable[angle] * n) << 6)) >> 22] & 0x70) == 0x50)
            {
                roadSegment->scriptAiMode = 0xAA;
                result = 0;
                break;
            }
        }
        Game_GetGlobalObjectById(pGroup->global_obj_idx);
        member = GlobalObject_SpawnAttached(roadSegment->attached_pursuit_vehicle_id, 0, 0, 36, 0x30);
        g_ActivePursuitGroups[squadSlot].squad_members[0] = member;
        if (member != -1)
        {
            for (n = 1; n < count; ++n)
            {
                member = GlobalObject_SpawnAttached(g_ActivePursuitGroups[squadSlot].squad_members[n - 1], 0, 0, 30, 0x30);
                g_ActivePursuitGroups[squadSlot].squad_members[n] = member;
                if (member == -1)
                    break;
            }
            if (g_ActivePursuitGroups[squadSlot].squad_members[n - 1] == -1)
            {
                for (--n; n > -1; --n)
                    GlobalObject_DestroyInstance(g_ActivePursuitGroups[squadSlot].squad_members[n]);
                roadSegment->scriptAiMode = 0xA0;
                break;
            }
            member = GlobalObject_SpawnAttached(g_ActivePursuitGroups[squadSlot].squad_members[n - 1], 0, 0, (20 - count) * 2 - remainder, 0x31);
            g_ActivePursuitGroups[squadSlot].squad_members[n] = member;
            if (member == -1)
            {
                for (--n; n > -1; --n)
                    GlobalObject_DestroyInstance(g_ActivePursuitGroups[squadSlot].squad_members[n]);
                roadSegment->scriptAiMode = 0xA0;
                break;
            }
            g_ActivePursuitGroups[squadSlot].squad_members[9] = -1;
            roadSegment->scriptAiMode = 0x82;
        }
        else
        {
            g_ActivePursuitGroups[squadSlot].squad_members[0] = -1;
        }
        PursuitGroups_DestroyCallObject(pVehicle->vehicle_id);
        break;
    case 120:
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (!pGroup)
        {
            roadSegment->scriptAiMode = ROAD_MODE_27;
            break;
        }
        spawnSlot = PursuitGroups_FindByVehicleId(pVehicle->vehicle_id);
        member = GlobalObject_SpawnAttached(roadSegment->attached_pursuit_vehicle_id, 0, 0, 36, 0x31);
        g_ActivePursuitGroups[spawnSlot].squad_members[0] = member;
        if (member != -1)
        {
            g_ActivePursuitGroups[spawnSlot].squad_members[9] = -1;
            roadSegment->scriptAiMode = 0x82;
        }
        PursuitGroups_DestroyCallObject(pVehicle->vehicle_id);
        break;
    case 0x82:
        groupIdx = PursuitGroups_FindByVehicleId(pVehicle->vehicle_id);
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (!pGroup)
        {
            roadSegment->scriptAiMode = ROAD_MODE_27;
            break;
        }
        pTarget = Game_GetGlobalObjectById(pGroup->global_obj_idx);
        if (pTarget->physics.worldX >> 16 == pGroup->center_x
            && pGroup->center_y == pTarget->physics.worldY >> 16
            && pGroup->center_z == pTarget->physics.worldZ >> 16
            && g_ActivePursuitGroups[groupIdx].squad_members[9] < 260)
        {
            ++g_ActivePursuitGroups[groupIdx].squad_members[9];
        }
        else
        {
            roadSegment->scriptAiMode = ROAD_MODE_97;
        }
        break;
    case ROAD_MODE_97:
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (!pGroup)
        {
            roadSegment->scriptAiMode = ROAD_MODE_27;
            break;
        }
        groupIdx = PursuitGroups_FindByVehicleId(pVehicle->vehicle_id);
        for (n = 0; n < 9; ++n)
        {
            if (g_ActivePursuitGroups[groupIdx].squad_members[n] == -1)
                break;
        }
        if (n > 0)
        {
            for (--n; n > -1; --n)
                GlobalObject_DestroyInstance(g_ActivePursuitGroups[groupIdx].squad_members[n]);
        }
        for (n = 0; n < 10; ++n)
            g_ActivePursuitGroups[groupIdx].squad_members[n] = -1;
        roadSegment->scriptAiMode = 0xA0;
        break;
    case 0xA0:
        pGroup = PursuitGroups_GetByVehicleId(pVehicle->vehicle_id);
        if (pGroup && AI_InterpolatePursuitSteering(roadSegment, pGroup) == 1)
        {
            PursuitGroups_FindByVehicleId(pVehicle->vehicle_id);
            roadSegment->scriptAiMode = ROAD_MODE_1E;
            Game_GetGlobalObjectById(roadSegment->attached_pursuit_vehicle_id)->ownerType = 5;
            Pursuit_TerminateGroupChase(pVehicle->vehicle_id);
        }
        break;
    case 0xAA:
        roadSegment->scriptAiMode = ROAD_MODE_97;
        break;
    }
    if (pVehicle->damagePercent >= 100)
    {
        GlobalObject_DestroyInstance(roadSegment->attached_pursuit_vehicle_id);
        roadSegment->attached_pursuit_vehicle_id = -1;
        pVehicle->childAttachmentObject1 = 0;
        Pursuit_TerminateGroupChase(pVehicle->vehicle_id);
    }
    return result;
}
