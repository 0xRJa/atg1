#include "hunt.h"
#include "system.h"
#include "gmath.h"
#include "asmutil.h"
#include "vehicle.h"
#include "carinfo.h"
#include "traffic.h"
#include "ped.h"
#include "map.h"
#include "road.h"
#include "transform.h"
#include "pathing.h"
#include "player.h"
#include "triggers.h"
#include "vehicleai.h"
#include <stdlib.h>

active_actor_slot g_ActiveActorTrackerList[20];

//----- (004220C0) --------------------------------------------------------
void Game_InitializeActiveActorTrackers()
{
    int16_t i;

    for (i = 0; i < 20; ++i)
    {
        g_ActiveActorTrackerList[i].tracker_id = -1;
        g_ActiveActorTrackerList[i].target_node = -1;
        g_ActiveActorTrackerList[i].ai_priority_class = -1;
        g_ActiveActorTrackerList[i].flag_2 = 0;
        g_ActiveActorTrackerList[i].linked_slot = -1;
        g_ActiveActorTrackerList[i].state_byte_1 = 0;
        g_ActiveActorTrackerList[i].state_byte_2 = 0;
        g_ActiveActorTrackerList[i].state_byte_3 = 0;
        g_ActiveActorTrackerList[i].state_byte_4 = 0;
        g_ActiveActorTrackerList[i].ai_mode = 0;
        g_ActiveActorTrackerList[i].assigned_handle = 0;
        g_ActiveActorTrackerList[i].is_slot_occupied = 0;
        g_ActiveActorTrackerList[i].entity_timer_1 = -1;
        g_ActiveActorTrackerList[i].entity_timer_2 = -1;
    }
}

//----- (00422140) --------------------------------------------------------
void AI_ReleaseActorTracker(int16_t trackerId)
{
    int16_t v1; // di
    active_actor_slot* v2; // edi
    VehicleEntityMaster* v3; // eax

    v1 = 0;
    while (g_ActiveActorTrackerList[v1].tracker_id != trackerId)
    {
        if (++v1 >= 20)
        {
            v1 = -1;
            break;
        }
    }
    if (v1 != -1)
    {
        if (v1 < 0 || v1 >= 20)
            sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, v1);
        v2 = &g_ActiveActorTrackerList[v1];
        v3 = Vehicle_GetFromId(trackerId);
        v2->tracker_id = -1;
        v2->target_node = -1;
        v2->ai_priority_class = -1;
        v2->flag_2 = 0;
        v2->linked_slot = -1;
        v2->state_byte_1 = 0;
        v2->state_byte_2 = 0;
        v2->state_byte_3 = 0;
        v2->state_byte_4 = 0;
        v2->ai_mode = 0;
        v3->driverAIClass = VEHICLE_CONTROL_DIRECT;
    }
}

//----- (004221E0) --------------------------------------------------------
int16_t AI_RegisterActorTracker(int16_t vehiclePoolIdx, int16_t targetNodeId, uint8_t priorityClass)
{
    int16_t v3; // ax
    int16_t v4; // di
    active_actor_slot* v5; // ecx

    v3 = 0;
    while (g_ActiveActorTrackerList[v3].tracker_id != vehiclePoolIdx)
    {
        if (++v3 >= 20)
        {
            v3 = -1;
            break;
        }
    }
    if (v3 != -1)
        return -1;

    v4 = 0;
    while (g_ActiveActorTrackerList[v4].tracker_id != -1)
    {
        if (++v4 >= 20)
        {
            v4 = -1;
            break;
        }
    }
    if (v4 == -1)
        return -1;

    if (v4 < 0 || v4 >= 20)
        sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, v4);
    g_ActiveActorTrackerList[v4].tracker_id = vehiclePoolIdx;
    v5 = &g_ActiveActorTrackerList[v4];
    v5->target_node = targetNodeId;
    v5->ai_priority_class = priorityClass;
    v5->is_slot_occupied = 1;
    Vehicle_GetFromId(vehiclePoolIdx)->driverAIClass = VEHICLE_CONTROL_PATH_TRACKING;

    return v4;
}

/* The retail entry above keeps its direct failure returns. The destination
 * wrappers at 004222C0 and 004223F0 share the inlined 004221E0 registration
 * scope, whose result joins before the final checked slot access. */
static __inline int16_t AI_RegisterActorTrackerInline(int16_t vehiclePoolIdx, int16_t targetNodeId, uint8_t priorityClass)
{
    int16_t v3; // ax
    int16_t v4; // di
    active_actor_slot* v5; // ecx

    v3 = 0;
    while (g_ActiveActorTrackerList[v3].tracker_id != vehiclePoolIdx)
    {
        if (++v3 >= 20)
        {
            v3 = -1;
            break;
        }
    }
    if (v3 != -1)
        return -1;

    v4 = 0;
    while (g_ActiveActorTrackerList[v4].tracker_id != -1)
    {
        if (++v4 >= 20)
        {
            v4 = -1;
            break;
        }
    }
    if (v4 == -1)
        return -1;

    if (v4 < 0 || v4 >= 20)
        sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, v4);
    g_ActiveActorTrackerList[v4].tracker_id = vehiclePoolIdx;
    v5 = &g_ActiveActorTrackerList[v4];
    v5->target_node = targetNodeId;
    v5->ai_priority_class = priorityClass;
    v5->is_slot_occupied = 1;
    Vehicle_GetFromId(vehiclePoolIdx)->driverAIClass = VEHICLE_CONTROL_PATH_TRACKING;

    return v4;
}

//----- (004222C0) --------------------------------------------------------
int16_t ActorTracker_RegisterVehicleDestination(
    int16_t vehicleHandle,
    uint8_t targetSectorX,
    uint8_t targetSectorY,
    uint8_t targetSectorZ)
{
    int16_t v5;
    active_actor_slot* v8;

    v5 = AI_RegisterActorTrackerInline(vehicleHandle, -1, 4u);
    if (v5 == -1)
        return -1;
    if (v5 < 0 || v5 >= 20)
        sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, v5);
    v8 = &g_ActiveActorTrackerList[v5];
    v8->state_byte_1 = targetSectorX;
    v8->state_byte_2 = targetSectorY;
    v8->state_byte_3 = targetSectorZ;
    v8->is_slot_occupied = 1;
    return v5;
}

//----- (004223F0) --------------------------------------------------------
int16_t ActorTracker_RegisterEntity_Priority10(int16_t trackerId, uint8_t a2, uint8_t a3, uint8_t a4)
{
    int16_t v5;
    active_actor_slot* v8;

    v5 = AI_RegisterActorTrackerInline(trackerId, -1, 10u);
    if (v5 == -1)
        return -1;
    if (v5 < 0 || v5 >= 20)
        sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, v5);
    v8 = &g_ActiveActorTrackerList[v5];
    v8->state_byte_1 = a2;
    v8->state_byte_2 = a3;
    v8->state_byte_3 = a4;
    v8->is_slot_occupied = 1;
    return v5;
}

//----- (00422520) --------------------------------------------------------
int16_t Vehicle_AI_SteerToTargetAngle(VehicleEntityMaster* pVehicle, int16_t targetAngle)
{
    car_info_struct* v2; // esi
    int16_t v4; // di
    int16_t angle; // bx
    int16_t result; // ax
    int32_t steering_correction_rate; // ecx
    int32_t target; // ebp
    int16_t acceleration; // cx

    v2 = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]];
    v4 = targetAngle;
    angle = pVehicle->physics_state.angle;
    v4 -= angle;
    v4 &= 0x3FF;
    if (v4 > 0x200)
        v4 = -v4;
    result = 1;
    if (pVehicle->max_speed - v2->handling > pVehicle->currentVelocitySigned)
    {
        if (!pVehicle->steering_correction_rate)
        {
            if (v4 > 0)
            {
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = v4;
                return 0;
            }
            if (v4 < 0)
            {
                pVehicle->is_auto_aligning = 0;
                pVehicle->steering_correction_rate = -v4;
            }
        }
        result = 0;
    }
    else
    {
        target = targetAngle;
        steering_correction_rate = pVehicle->steering_correction_rate;
        if (target - steering_correction_rate <= angle && target + steering_correction_rate >= angle)
        {
            pVehicle->is_emergency_braking = 0;
            pVehicle->steering_correction_rate = 0;
            pVehicle->physics_state.angle = targetAngle;
            pVehicle->current_applied_force = 0;
            result = 0;
        }
        else if (v4 > 0)
        {
            pVehicle->steering_correction_rate = 32;
            pVehicle->is_auto_aligning = 0;
            pVehicle->current_applied_force = v2->acceleration;
            pVehicle->baseSteeringLimit = 32;
        }
        else if (v4 < 0)
        {
            pVehicle->steering_correction_rate = -32;
            pVehicle->is_auto_aligning = 0;
            acceleration = v2->acceleration;
            pVehicle->baseSteeringLimit = -32;
            pVehicle->current_applied_force = acceleration;
        }
    }
    return result;
}

static __inline uint8_t Hunt_GetGridTile(uint8_t x, uint8_t y, uint8_t z)
{
    return g_WorldGridTileMapArray[z][y][x];
}

//----- (00422670) --------------------------------------------------------
uint32_t Vehicle_AI_PredictNextRoadDirection(VehicleEntityMaster* pVehicle, int32_t* outPredictedX, int32_t* outPredictedY)
{
    int32_t worldZ;
    int32_t row;
    int32_t col;
    int32_t tile;
    uint32_t direction;
    int8_t dx;
    int8_t dy;
    int32_t tileX;
    int32_t tileY;
    int32_t z;
    int32_t zOffset;
    bool onSlope;
    uint8_t aligned;

    *outPredictedX = pVehicle->physics_state.worldX + pVehicle->currentVelocitySigned * g_SineTable[pVehicle->front_wheel_angle];
    *outPredictedY = pVehicle->physics_state.worldY + pVehicle->currentVelocitySigned * g_SineTable[pVehicle->front_wheel_angle + 256];

    /* the road tile under the predicted position, searching down from just above the car */
    worldZ = pVehicle->physics_state.worldZ;
    row = *outPredictedY >> 22;
    col = *outPredictedX >> 22;
    tile = g_WorldGridTileMapArray[(worldZ - 0x140000) >> 22][row][col];
    if (!tile)
    {
        tile = g_WorldGridTileMapArray[(worldZ - 0x40000) >> 22][row][col];
        if (!tile)
            tile = g_WorldGridTileMapArray[worldZ >> 22][row][col];
    }
    direction = tile & 0xF;
    if (tile || direction)
        return direction;

    /* nothing there: look at the next tile along the current heading */
    switch (pVehicle->binned_heading_axis)
    {
    default:
        dy = 0;
        dx = 0;
        break;
    case HEADING_NORTH:
        dy = -1;
        dx = 0;
        break;
    case HEADING_SOUTH:
        dy = 1;
        dx = 0;
        break;
    case HEADING_WEST:
        dx = -1;
        dy = 0;
        break;
    case HEADING_EAST:
        dx = 1;
        dy = 0;
        break;
    }

    tileX = pVehicle->physics_state.worldX >> 22;
    tileY = pVehicle->physics_state.worldY >> 22;
    tile = g_WorldGridTileMapArray[worldZ >> 22][tileY + dy][tileX + dx];
    direction = tile & 0xF;
    if (!direction)
    {
        if (tile)
            return direction;

        z = Map_GetTerrainHeightAt(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, worldZ - 256) >> 22;
        if (g_WorldGridTileMapArray[z][tileY + dy][tileX + dx] & 0x80)
        {
            if (pVehicle->currentVelocitySigned > 15)
                pVehicle->currentVelocitySigned--;
            onSlope = 1;
        }
        else
        {
            onSlope = 0;
        }

        if (z < 5)
            aligned = Map_ValidateSlopeAlignment(Map_GetBlockTypeAtXYZ_Wrapped(tileX + dx, tileY + dy, z + 1), pVehicle->binned_heading_axis);
        else
            aligned = 0;

        if (z < 4 && aligned)
            zOffset = 1;
        else if (onSlope && (Hunt_GetGridTile(tileX + dx, tileY + dy, z - 1) & 0xF))
            zOffset = -1;
        else
            zOffset = 0;

        tile = g_WorldGridTileMapArray[z + zOffset][tileY + dy][tileX + dx];
        direction = tile & 0xF;
    }
    if (!tile)
        return pVehicle->binned_heading_axis;
    return direction;
}

static __inline int32_t Hunt_FindTrackerSlot(int16_t vehicleId)
{
    int16_t i;

    for (i = 0; i < 20; i++)
    {
        if (g_ActiveActorTrackerList[i].tracker_id == vehicleId)
            return i;
    }
    return -1;
}
static __inline int32_t Hunt_GetVehicleSpeedAtTile(uint8_t tileX, uint8_t tileY, int32_t selfId)
{
    SpatialGridLinkNode* node;
    VehicleEntityMaster* other;

    for (node = SpatialGrid_Query3x3Neighborhood(tileX << 22, tileY << 22, selfId); node; node = node->pNextNode)
    {
        other = node->pEntityStruct.pVehicle;
        if (other->vehicle_id != selfId && other->physics_state.worldX >> 22 == tileX && other->physics_state.worldY >> 22 == tileY)
        {
            SetSpatialQueryMutexLockZero();
            return other->currentVelocitySigned;
        }
    }
    SetSpatialQueryMutexLockZero();
    return -1;
}

//----- (00422920) --------------------------------------------------------
void Vehicle_UpdateAIPathing(VehicleEntityMaster* pVehicle)
{
    int32_t dy;
    uint8_t canAhead;
    int32_t dx;
    PedEntityStruct* target;
    uint8_t goalY;
    int32_t index;
    uint8_t x;
    uint8_t goalX;
    int16_t aheadAngle;
    uint8_t canLeft;
    uint32_t exits;
    int16_t maxSpeed;
    int32_t tileType;
    uint8_t y;
    VehicleInteractionState state;
    int32_t distance;
    int16_t heading;
    uint8_t canRight;
    int32_t predictedX;
    active_actor_slot* slot;
    int16_t turn;
    int32_t speed;
    int16_t rightAngle;
    int32_t movementSpeed;
    uint8_t z;
    int16_t leftAngle;
    int16_t offset;
    int32_t predictedY;
    VehicleEntityMaster* targetVehicle;

    leftAngle = -1;
    rightAngle = -1;
    aheadAngle = -1;
    if (pVehicle->driverAIClass != VEHICLE_CONTROL_PATH_TRACKING)
        return;
    if (pVehicle->currentDriverEntityHandle == -1 || !Pedestrian_GetFromId(pVehicle->currentDriverEntityHandle)->healthPercent)
        return;
    pVehicle->hasCollision = 1;

    index = Hunt_FindTrackerSlot(pVehicle->vehicle_id);
    if (index == -1)
        return;
    if (index < 0 || index >= 20)
        sys_FatalEngineError(ERR_INVALID_HUNT_ACCESS, 167, index);
    pVehicle->is_sleeping_flag = 0;
    pVehicle->scriptSpawned = 1;
    pVehicle->braking_deceleration_limit = 5;
    slot = &g_ActiveActorTrackerList[index];

    if (slot->ai_priority_class != 4 && slot->ai_priority_class != 10)
    {
        target = Pedestrian_GetFromId(slot->target_node);
        state = Player_GetLastVehicleInteractionState(Player_FindWithPedHandle(target->entity_id));
    }
    else
    {
        target = 0;
        state = VINTERACTION_STATE_COORDINATES_03;
    }

    if (slot->ai_priority_class != 4 && slot->ai_priority_class != 10)
    {
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            targetVehicle = Vehicle_GetFromId(target->targetVehicleHandle);
            movementSpeed = targetVehicle->currentVelocitySigned;
            goalX = targetVehicle->physics_state.worldX >> 22;
            goalY = targetVehicle->physics_state.worldY >> 22;
            break;
        case VINTERACTION_STATE_ON_FOOT:
            goalX = target->physics.worldX >> 22;
            goalY = target->physics.worldY >> 22;
            movementSpeed = target->movementSpeed;
            break;
        default:
            goalX = target->physics.worldX >> 22;
            goalY = target->physics.worldY >> 22;
            movementSpeed = target->movementSpeed;
            break;
        }
    }
    else
    {
        goalX = slot->state_byte_1;
        goalY = slot->state_byte_2;
        movementSpeed = 0;
    }

    if (state)
    {
        if (Vehicle_GetCurrentVelocity(pVehicle) >= 8)
            Vehicle_SubtractOneToCurrentVelocity(pVehicle);
    }
    else
    {
        switch (pVehicle->model_id)
        {
        case 3:
        case 41:
            maxSpeed = Vehicle_GetMaxSpeed(pVehicle);
            if (Vehicle_GetCurrentVelocity(pVehicle) < maxSpeed)
                Vehicle_AddOneToCurrentVelocity(pVehicle);
            break;
        case 47:
            speed = Vehicle_GetMaxSpeed(pVehicle) - 20;
            if (speed > Vehicle_GetCurrentVelocity(pVehicle))
            {
                Vehicle_AddOneToCurrentVelocity(pVehicle);
                Vehicle_AddOneToCurrentVelocity(pVehicle);
                Vehicle_AddOneToCurrentVelocity(pVehicle);
            }
            break;
        default:
            maxSpeed = Vehicle_GetMaxSpeed(pVehicle);
            if (Vehicle_GetCurrentVelocity(pVehicle) < maxSpeed && movementSpeed != -1
                && Vehicle_GetCurrentVelocity(pVehicle) <= movementSpeed + 10)
            {
                Vehicle_AddOneToCurrentVelocity(pVehicle);
            }
            break;
        }
    }

    x = pVehicle->physics_state.worldX >> 22;
    y = pVehicle->physics_state.worldY >> 22;
    z = pVehicle->physics_state.worldZ >> 22;
    tileType = g_WorldGridTileMapArray[z][y][x] & 0x70;
    if (tileType != 0x20 && tileType != 0x60 && tileType != 0x70 && !Vehicle_IsWithinAnyPlayerView(pVehicle))
    {
        TileCoord coord;

        coord.tile.x = x;
        coord.tile.y = y;
        coord.tile.z = z;
        if (Map_AnchorCoordinateToRoad(&coord))
        {
            Vehicle_WarpToTile(pVehicle, coord.tile.x << 22, coord.tile.y << 22, coord.tile.z << 22);
            return;
        }
    }

    if (slot->ai_mode > 0)
        slot->ai_mode++;
    if (slot->ai_mode == 30 && !Vehicle_IsDestroyed(pVehicle->vehicle_id))
        Vehicle_SetDamageFull(pVehicle->vehicle_id);

    dx = abs(goalX - x);
    dy = abs(goalY - y);
    distance = (dx > dy) ? dx : dy;
    if (slot->ai_priority_class == 3 && distance == 0 && slot->ai_mode == 0)
        slot->ai_mode++;

    if (slot->assigned_handle)
    {
        if (slot->linked_slot > -1 && slot->linked_slot - 32 <= pVehicle->physics_state.angle
            && slot->linked_slot + 32 >= pVehicle->physics_state.angle)
        {
            pVehicle->steering_correction_rate = 0;
            pVehicle->physics_state.angle = slot->linked_slot;
            slot->linked_slot = -1;
        }
        else if (slot->assigned_handle == 1 || slot->assigned_handle == 2)
        {
            Vehicle_Steering_CheckAlignmentSnap(pVehicle);
        }
        if (pVehicle->steering_correction_rate)
        {
            if (pVehicle->physics_state.worldX != slot->entity_timer_1 || slot->entity_timer_2 != pVehicle->physics_state.worldY
                || slot->ai_priority_class != 3)
                return;
            slot->assigned_handle = 0;
        }
        slot->assigned_handle = 0;
    }

    if (distance <= 2)
    {
        heading = pVehicle->physics_state.angle;
        turn = (-heading & 0x3FF) + Math_Atan2_FixedPoint((goalY << 22) - pVehicle->physics_state.worldY + 0x200000,
                   (goalX << 22) - pVehicle->physics_state.worldX + 0x200000);
        turn &= 0x3FF;
        heading = pVehicle->physics_state.angle;
        offset = (-heading & 0x3FF) + Math_Atan2_FixedPoint((goalY << 22) - pVehicle->physics_state.worldY + 0x200000,
                     (goalX << 22) - pVehicle->physics_state.worldX + 0x200000);
        offset &= 0x3FF;
        if (offset > 0x200)
            offset = -offset & 0x3FF;
        pVehicle->last_cardinal_axis = Traffic_GetRoadDirectionFromAngle(pVehicle->physics_state.angle);
        if (offset > 128)
        {
            if (turn < 512)
            {
                if (!Vehicle_AI_SteerToTargetAngle(pVehicle, (pVehicle->physics_state.angle + 64) & 0x3FF))
                {
                    slot->assigned_handle = 3;
                    slot->linked_slot = (pVehicle->physics_state.angle + 96) & 0x3FF;
                }
            }
            else
            {
                if (!Vehicle_AI_SteerToTargetAngle(pVehicle, (pVehicle->physics_state.angle - 64) & 0x3FF))
                {
                    slot->assigned_handle = 4;
                    slot->linked_slot = (pVehicle->physics_state.angle - 96) & 0x3FF;
                }
            }
        }
        return;
    }

    exits = Vehicle_AI_PredictNextRoadDirection(pVehicle, &predictedX, &predictedY);
    if (slot->ai_priority_class != 4 && slot->ai_priority_class != 10)
    {
        int32_t nextX;
        int32_t nextY;

        if (slot->ai_priority_class != 3
            && (!Vehicle_AI_PredictNextRoadDirection(pVehicle, &nextX, &nextY)
                || !SpatialGrid_BroadcastAlertToNeighbors(nextX >> 16, nextY >> 16, pVehicle->vehicle_id, 1, 1)))
        {
            speed = Hunt_GetVehicleSpeedAtTile((uint8_t)(predictedX >> 22), (uint8_t)(predictedY >> 22), pVehicle->vehicle_id);
            if (speed > -1)
                pVehicle->currentVelocitySigned = speed;
        }
    }
    else if (slot->ai_priority_class != 3)
    {
        pVehicle->currentVelocitySigned = 5;
    }

    canAhead = 0;
    canLeft = 0;
    canRight = 0;
    switch (Traffic_GetRoadDirectionFromAngle(pVehicle->physics_state.angle))
    {
    case 1:
        if (exits & 8)
            canRight = 1;
        if (exits & 4)
            canLeft = 1;
        if (exits & 1)
            canAhead = 1;
        break;
    case 2:
        if (exits & 8)
            canLeft = 1;
        if (exits & 4)
            canRight = 1;
        if (exits & 2)
            canAhead = 1;
        break;
    case 4:
        if (exits & 4)
            canAhead = 1;
        if (exits & 1)
            canRight = 1;
        if (exits & 2)
            canLeft = 1;
        break;
    case 8:
        if (exits & 8)
            canAhead = 1;
        if (exits & 1)
            canLeft = 1;
        if (exits & 2)
            canRight = 1;
        break;
    }

    if (!canLeft || !canRight || !canAhead)
    {
        if (canLeft)
        {
            heading = pVehicle->physics_state.angle + 256;
            offset = (-heading & 0x3FF) + Math_Atan2_FixedPoint((goalY << 22) - predictedY, (goalX << 22) - predictedX);
            offset &= 0x3FF;
            if (offset > 512)
                offset = -offset & 0x3FF;
            leftAngle = offset;
        }
        if (canRight)
        {
            heading = pVehicle->physics_state.angle - 256;
            offset = (-heading & 0x3FF) + Math_Atan2_FixedPoint((goalY << 22) - predictedY, (goalX << 22) - predictedX);
            offset &= 0x3FF;
            if (offset > 512)
                offset = -offset & 0x3FF;
            rightAngle = offset;
        }
        if (canAhead)
        {
            heading = pVehicle->physics_state.angle;
            offset = (-heading & 0x3FF) + Math_Atan2_FixedPoint((goalY << 22) - predictedY, (goalX << 22) - predictedX);
            offset &= 0x3FF;
            if (offset > 512)
                offset = -offset & 0x3FF;
            aheadAngle = offset;
        }
    }

    if (aheadAngle > -1 && leftAngle == -1 && rightAngle == -1)
    {
        pVehicle->is_emergency_braking = 0;
    }
    else if (leftAngle > -1 && rightAngle == -1 && aheadAngle == -1)
    {
        pVehicle->last_cardinal_axis = Traffic_GetRoadDirectionFromAngle(pVehicle->physics_state.angle);
        Vehicle_AI_UpdateSteeringServo(pVehicle, (pVehicle->physics_state.angle + 256) & 0x3FF);
        slot->assigned_handle = 1;
    }
    else if (rightAngle > -1 && leftAngle == -1 && aheadAngle == -1)
    {
        pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
        Vehicle_AI_UpdateSteeringServo(pVehicle, pVehicle->physics_state.angle - 256);
        slot->assigned_handle = 2;
    }
    else if (canLeft && canRight && !canAhead)
    {
        if (rightAngle > leftAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            Vehicle_AI_UpdateSteeringServo(pVehicle, (pVehicle->physics_state.angle + 256) & 0x3FF);
            slot->assigned_handle = 1;
        }
        else if (rightAngle < leftAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            Vehicle_AI_UpdateSteeringServo(pVehicle, pVehicle->physics_state.angle - 256);
            slot->assigned_handle = 2;
        }
    }
    else if (!canLeft && canRight && canAhead)
    {
        if (aheadAngle > rightAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            Vehicle_AI_UpdateSteeringServo(pVehicle, (pVehicle->physics_state.angle - 256) & 0x3FF);
            slot->assigned_handle = 2;
        }
        else if (aheadAngle < rightAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            pVehicle->is_handbrake_active = 0;
            pVehicle->is_emergency_braking = 0;
            slot->assigned_handle = 0;
        }
    }
    else if (canLeft && !canRight && canAhead)
    {
        if (aheadAngle > leftAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            Vehicle_AI_UpdateSteeringServo(pVehicle, pVehicle->physics_state.angle + 256);
            slot->assigned_handle = 1;
        }
        else if (aheadAngle < leftAngle)
        {
            pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
            pVehicle->is_emergency_braking = 0;
            slot->assigned_handle = 0;
        }
    }
    else if (rightAngle > leftAngle && aheadAngle > leftAngle && leftAngle > -1)
    {
        pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
        Vehicle_AI_UpdateSteeringServo(pVehicle, pVehicle->physics_state.angle + 256);
        slot->assigned_handle = 1;
    }
    else if (aheadAngle > rightAngle && rightAngle < leftAngle && rightAngle > -1)
    {
        pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
        Vehicle_AI_UpdateSteeringServo(pVehicle, pVehicle->physics_state.angle - 256);
        slot->assigned_handle = 2;
    }
    else if (aheadAngle < leftAngle && aheadAngle < rightAngle && aheadAngle > -1)
    {
        pVehicle->is_emergency_braking = 0;
        slot->assigned_handle = 0;
    }

    pVehicle->braking_deceleration_limit = 5;
    if (slot->is_slot_occupied == 1)
        slot->is_slot_occupied = 0;

    /* stalled in place with the road ahead blocked: stop */
    {
        int32_t nextX;
        int32_t nextY;

        if (pVehicle->physics_state.worldX == slot->entity_timer_1 && slot->entity_timer_2 == pVehicle->physics_state.worldY
            && slot->ai_priority_class != 4 && slot->ai_priority_class != 10 && slot->ai_priority_class != 3
            && (!Vehicle_AI_PredictNextRoadDirection(pVehicle, &nextX, &nextY)
                || !SpatialGrid_BroadcastAlertToNeighbors(nextX >> 16, nextY >> 16, pVehicle->vehicle_id, 1, 1)))
        {
            pVehicle->currentVelocitySigned = 0;
        }
    }
    slot->entity_timer_1 = pVehicle->physics_state.worldX;
    slot->entity_timer_2 = pVehicle->physics_state.worldY;
}
