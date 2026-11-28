#include "scriptai.h"
#include "scriptparse.h"
#include "system.h"
#include "pathing.h"
#include "player.h"
#include "hunt.h"
#include "gmath.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Script_InitializeEscortVehicle */

ScriptActionGroup g_ScriptActionGroups[8];

//----- (004343C0) --------------------------------------------------------
void Script_InitializeActionGroups()
{
    int16_t i; // ax
    int v1; // edx

    for (i = 0; i < 8; ++i)
    {
        v1 = i;
        g_ScriptActionGroups[v1].memberCount = 0;
    }
}

//----- (004343E0) --------------------------------------------------------
int16_t Script_InitializeEscortVehicle(int16_t vehicleId, int worldX, int worldY, int worldZ)
{
    int32_t slot;
    RoadSegment* segment;
    VehicleEntityMaster* vehicle;
    int16_t group;

    slot = RoadSegments_FindFreeDynamicSlot();
    if (slot == -1)
        return -1;
    segment = Game_GetRoadSegment(slot);
    vehicle = Vehicle_GetFromId(vehicleId);
    vehicle->hasCollision = 1;
    vehicle->driverAIClass = VEHICLE_CONTROL_SCRIPT_AI_0A;
    vehicle->current_path_index = 1;
    vehicle->road_segment_id = slot;
    vehicle->is_emergency_braking = 0;
    vehicle->is_handbrake_active = 0;
    vehicle->bIsMissionCritical = 2;
    segment->baseConnectionIndex = 0;
    segment->activeConnectionCount = 0;
    segment->scriptAiMode = SCRIPT_ROUTE_PATHFIND_250;
    segment->pathfind_origin_segment_id = segment->segment_id;
    segment->masterVehicleId = vehicleId;
    segment->async_search_ticks = 0;
    segment->pOccupyingVehicle = vehicle;
    segment->controllerSlotState = 9;
    segment->tile.x = worldX >> 6;
    segment->tile.y = worldY >> 6;
    segment->tile.z = worldZ >> 6;
    for (group = 0; group < 8; group++)
    {
        if (!g_ScriptActionGroups[group].memberCount)
            break;
    }
    if (group == 8)
        sys_FatalEngineError(ERR_INVALID_ESCORT_VEHICLE, 190, 0);
    segment->scriptActionGroupIdx = group;
    g_ScriptActionGroups[group].memberIds[g_ScriptActionGroups[group].memberCount] = slot;
    ++g_ScriptActionGroups[segment->scriptActionGroupIdx].memberCount;
    return slot;
}

//----- (00434500) --------------------------------------------------------
int16_t Script_InitializeConvoyFollowerVehicle(int16_t followerVehicleId, int16_t leaderVehicleId)
{
    int16_t segmentId;
    RoadSegment* segment;
    VehicleEntityMaster* follower;
    VehicleEntityMaster* leader;
    RoadSegment* leaderSegment;
    int16_t scriptActionGroupIdx;
    int32_t groupIndex;
    ScriptActionGroup* group;

    segmentId = RoadSegments_FindFreeDynamicSlot();
    if (segmentId == -1)
        return -1;
    segment = Game_GetRoadSegment(segmentId);
    follower = Vehicle_GetFromId(followerVehicleId);
    follower->hasCollision = 1;
    follower->driverAIClass = VEHICLE_CONTROL_SCRIPT_AI_0A;
    follower->current_path_index = 1;
    follower->road_segment_id = segmentId;
    follower->is_emergency_braking = 0;
    follower->is_handbrake_active = 0;
    leader = Vehicle_GetFromId(leaderVehicleId);
    leaderSegment = Game_GetRoadSegment(leader->road_segment_id);
    follower->max_speed = leader->max_speed;
    segment->baseConnectionIndex = 0;
    segment->activeConnectionCount = 0;
    scriptActionGroupIdx = leaderSegment->scriptActionGroupIdx;
    segment->scriptActionGroupIdx = scriptActionGroupIdx;
    segment->scriptAiMode = SCRIPT_ROUTE_PATHFIND_250;
    segment->pathfind_origin_segment_id = leaderSegment->segment_id;
    segment->masterVehicleId = followerVehicleId;
    segment->async_search_ticks = 0;
    segment->pOccupyingVehicle = follower;
    segment->controllerSlotState = 9;
    {
        uint8_t tileX;
        uint8_t tileY;
        uint8_t tileZ;

        tileX = leaderSegment->tile.x;
        segment->tile.x = tileX;
        tileY = leaderSegment->tile.y;
        segment->tile.y = tileY;
        tileZ = leaderSegment->tile.z;
        segment->tile.z = tileZ;
    }
    groupIndex = scriptActionGroupIdx;
    group = &g_ScriptActionGroups[scriptActionGroupIdx];
    g_ScriptActionGroups[groupIndex].memberIds[group->memberCount++] = segmentId;
    return segmentId;
}

//----- (00434600) --------------------------------------------------------
int16_t RoadSegment_UpdateScriptAIState(RoadSegment* pSeg)
{
    VehicleEntityMaster* vehicle;
    VehicleEntityMaster* member;
    RoadSegment* road;
    LevelTrigger anchor; /* retail frame reserves 12 bytes here (TileCoord alone is 5) */
    int32_t result;
    int32_t i;
    int32_t anchored;
    int32_t group;
    int32_t index;
    int32_t target;
    int32_t memberId;
    int16_t status;

    result = 0;
    vehicle = pSeg->pOccupyingVehicle;
    switch (pSeg->scriptAiMode)
    {
    case AI_MODE_CRUISE:
        UpdateVehicleTrafficLightAI(pSeg, vehicle);
        if (pSeg->target_tile_x == 0)
        {
            group = pSeg->scriptActionGroupIdx;
            if (g_ScriptActionGroups[group].memberCount == 0)
            {
                vehicle->currentVelocitySigned = 0;
                vehicle->is_handbrake_active = 1;
                vehicle->current_applied_force = 0;
                vehicle->is_emergency_braking = 1;
                vehicle->hasCollision = 0;
                vehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
                vehicle->hasCollision = 1;
                vehicle->road_segment_id = 0;
                pSeg->controllerSlotState = 0;
            }
            else
            {
                for (i = 0; i < g_ScriptActionGroups[group].memberCount; i++)
                {
                    road = Game_GetRoadSegment(g_ScriptActionGroups[group].memberIds[i]);
                    member = pSeg->pOccupyingVehicle;
                    member->currentVelocitySigned = 0;
                    member->is_handbrake_active = 1;
                    member->current_applied_force = 0;
                    member->is_emergency_braking = 1;
                    member->hasCollision = 0;
                    member->driverAIClass = VEHICLE_CONTROL_DIRECT;
                    member->hasCollision = 1;
                    member->road_segment_id = -1;
                    road->controllerSlotState = 0;
                }
            }
            g_ScriptActionGroups[group].memberCount = 0;
        }
        else
        {
            result = 1;
        }
        break;
    case SCRIPT_ROUTE_WAIT_PATH_RESULT:
        if (g_ActiveProcessingSlotId == -1)
        {
            if (G_LastPathfindRecallStatus == ASTAR_STATUS_SUCCESS)
            {
                pSeg->scriptAiMode = AI_MODE_CRUISE;
                vehicle->is_handbrake_active = 0;
                vehicle->is_emergency_braking = 0;
                vehicle->scriptSpawned = 1;
            }
            else if (G_LastPathfindRecallStatus == ASTAR_STATUS_BLOCKED)
            {
                pSeg->scriptAiMode = ROAD_MODE_27;
            }
            result = 1;
        }
        else if (vehicle->currentVelocitySigned > 0)
        {
            vehicle->current_applied_force = 0;
            vehicle->is_handbrake_active = 1;
            vehicle->is_emergency_braking = 1;
        }
        break;
    case SCRIPT_ROUTE_START_PATHFIND:
        if (g_ActiveProcessingSlotId == -1)
        {
            if (Map_AnchorCoordinateToRoad(&anchor.coord))
                G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                    anchor.coord.tile.x,
                    anchor.coord.tile.y,
                    anchor.coord.tile.z,
                    pSeg->tile.x,
                    pSeg->tile.y,
                    pSeg->tile.z,
                    5,
                    pSeg->segment_id);
            else
                G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                    vehicle->physics_state.worldX >> 22,
                    vehicle->physics_state.worldY >> 22,
                    vehicle->physics_state.worldZ >> 22,
                    pSeg->tile.x,
                    pSeg->tile.y,
                    pSeg->tile.z,
                    5,
                    pSeg->segment_id);
            pSeg->scriptAiMode = SCRIPT_ROUTE_WAIT_PATH_RESULT;
            pSeg->previousScriptAiMode = SCRIPT_ROUTE_WAIT_PATH_RESULT;
        }
        else
        {
            pSeg->scriptAiMode = SCRIPT_ROUTE_START_PATHFIND;
        }
        break;
    case ROAD_MODE_64:
    case ROAD_MODE_65:
    case ROAD_MODE_66:
    case ROAD_MODE_67:
        target = Player_GetLastVehiclePoolIndex(pSeg->scriptAiMode - 100);
        index = pSeg->scriptActionGroupIdx;
        for (i = 0; i < g_ScriptActionGroups[index].memberCount; i++)
        {
            member = Vehicle_GetFromId(g_ScriptActionGroups[index].memberIds[i]);
            memberId = member->vehicle_id;
            Game_GetRoadSegment(member->road_segment_id)->controllerSlotState = 0;
            switch (member->bIsMissionCritical)
            {
            case 1:
                AI_RegisterActorTracker(memberId, target, 1);
                break;
            case 2:
                AI_RegisterActorTracker(memberId, target, 4);
                break;
            }
        }
        break;
    case SCRIPT_ROUTE_PATHFIND_250:
        if (g_ActiveProcessingSlotId == -1)
        {
            anchor.coord.tile.x = vehicle->physics_state.worldX >> 22;
            anchor.coord.tile.y = vehicle->physics_state.worldY >> 22;
            anchor.coord.tile.z = vehicle->physics_state.worldZ >> 22;
            if ((g_WorldGridTileMapArray[anchor.coord.tile.z][anchor.coord.tile.y][anchor.coord.tile.x] & 0xF) != 0)
                anchored = 1;
            else
                anchored = Map_AnchorCoordinateToRoad(&anchor.coord);
            if (anchored)
                status = Path_QueryAIPathfinderStatus(
                    anchor.coord.tile.x,
                    anchor.coord.tile.y,
                    anchor.coord.tile.z,
                    pSeg->tile.x,
                    pSeg->tile.y,
                    pSeg->tile.z,
                    5,
                    pSeg->segment_id);
            else
                status = Path_QueryAIPathfinderStatus(
                    vehicle->physics_state.worldX >> 22,
                    vehicle->physics_state.worldY >> 22,
                    vehicle->physics_state.worldZ >> 22,
                    pSeg->tile.x,
                    pSeg->tile.y,
                    pSeg->tile.z,
                    5,
                    pSeg->segment_id);
            switch (status)
            {
            case ASTAR_STATUS_BLOCKED:
            case ASTAR_STATUS_NODE_LIMIT_REACHED:
                vehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
                break;
            case ASTAR_STATUS_SUCCESS:
                pSeg->scriptAiMode = AI_MODE_CRUISE;
                vehicle->scriptSpawned = 1;
                break;
            case ASTAR_STATUS_ASYNC_PROCESSING:
                pSeg->previousScriptAiMode = SCRIPT_ROUTE_WAIT_PATH_RESULT;
                pSeg->scriptAiMode = SCRIPT_ROUTE_WAIT_PATH_RESULT;
                break;
            }
        }
        break;
    }
    return result;
}
