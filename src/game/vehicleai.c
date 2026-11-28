#include "vehicleai.h"
#include "system.h"
#include "vehicle.h"
#include "ped.h"
#include "map.h"
#include "tileattr.h"
#include "gmath.h"
#include "graphics.h"
#include "junction.h"
#include "player.h"
#include "radio.h"
#include "netplayer.h"
#include "prop.h"
#include "triggers.h"
#include "sound.h"
#include "road.h"
#include "vehiclehit.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; makes Traffic_ProbeEastEdge, Vehicle_UpdateLaneTracking and Vehicle_UpdatePhysicsVelocity byte-exact */
#include "scriptobj.h"
#include <string.h>

int16_t G_TrafficProfileTemplate[300] =
{
  18,
  18,
  18,
  18,
  18,
  18,
  18,
  18,
  19,
  19,
  19,
  19,
  19,
  1,
  1,
  1,
  1,
  1,
  27,
  27,
  27,
  27,
  27,
  34,
  34,
  34,
  34,
  58,
  58,
  58,
  58,
  6,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  70,
  70,
  70,
  70,
  14,
  14,
  17,
  17,
  18,
  21,
  25,
  25,
  26,
  26,
  31,
  28,
  31,
  31,
  72,
  72,
  80,
  18,
  76,
  76,
  2,
  0,
  29,
  45,
  45,
  46,
  46,
  9,
  9,
  9,
  9,
  35,
  44,
  44,
  43,
  43,
  3,
  3,
  3,
  3,
  3,
  3,
  41,
  41,
  18,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  1,
  1,
  1,
  1,
  1,
  1,
  1,
  1,
  19,
  19,
  19,
  19,
  19,
  19,
  19,
  22,
  22,
  58,
  58,
  58,
  64,
  64,
  64,
  64,
  64,
  22,
  65,
  65,
  65,
  65,
  70,
  70,
  70,
  70,
  70,
  31,
  31,
  31,
  31,
  31,
  79,
  79,
  79,
  79,
  79,
  50,
  50,
  55,
  55,
  61,
  61,
  62,
  62,
  22,
  66,
  53,
  63,
  74,
  76,
  45,
  6,
  46,
  9,
  9,
  9,
  35,
  44,
  43,
  43,
  86,
  22,
  22,
  3,
  3,
  3,
  3,
  41,
  41,
  7,
  7,
  70,
  70,
  70,
  70,
  70,
  70,
  75,
  75,
  75,
  75,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  54,
  1,
  1,
  1,
  1,
  1,
  1,
  1,
  1,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  22,
  81,
  19,
  19,
  19,
  19,
  19,
  19,
  45,
  22,
  65,
  65,
  65,
  87,
  87,
  72,
  72,
  22,
  73,
  76,
  76,
  78,
  78,
  79,
  79,
  80,
  80,
  22,
  82,
  22,
  83,
  26,
  26,
  62,
  62,
  74,
  77,
  29,
  46,
  46,
  9,
  9,
  9,
  35,
  44,
  44,
  43,
  43,
  43,
  6,
  6,
  7,
  7,
  3,
  3,
  3,
  3,
  3,
  3,
  3,
  3,
  41,
  41,
  41
};

int16_t g_TrafficProfilePool[300];
int16_t g_TrafficProfileIndex;
uint8_t g_VehicleSearchStrategy[4];
char g_TrafficProfileCounter;

//----- (00459360) --------------------------------------------------------
int16_t Vehicle_IsPositionClear(int32_t worldX, int32_t worldY, int32_t worldZ, VehicleEntityMaster* pVehicle)
{
    SpatialGridLinkNode* pedNode;
    PedEntityStruct* pedestrian;
    SpatialGridLinkNode* objectNode;
    SpatialGridLinkNode* bogieNode;
    SpatialGridLinkNode* carriageNode;
    int16_t clear;

    clear = 1;
    pedNode = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_PED, pVehicle->vehicle_id);
    if (pedNode)
    {
        pedestrian = pedNode->pEntityStruct.pMasterEntity;
        if (pVehicle->currentDriverEntityHandle != pedestrian->entity_id
            && pedestrian->healthPercent > 0)
            clear = 0;
    }
    else
    {
        SetSpatialQueryMutexLockZero();
        objectNode = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_OBJECT, pVehicle->vehicle_id);
        if (objectNode)
        {
            if (objectNode->pEntityStruct.pGlobalObj->objectType == 3)
                clear = 0;
        }
        else
        {
            SetSpatialQueryMutexLockZero();
            bogieNode = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_TRAIN_BOGIE, pVehicle->vehicle_id);
            if (bogieNode)
                clear = 0;
            else
            {
                SetSpatialQueryMutexLockZero();
                carriageNode = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_TRAIN_CARRIAGE, pVehicle->vehicle_id);
                if (carriageNode)
                    clear = 0;
            }
        }
    }
    SetSpatialQueryMutexLockZero();
    return clear;
}

//----- (00459420) --------------------------------------------------------
void Vehicle_UpdateTireTractionEffects(VehicleEntityMaster* pVehicle)
{
    int16_t braking;
    int16_t slip;
    int16_t drift;
    int32_t worldZ;
    int32_t smokeX;
    int32_t smokeY;

    braking = pVehicle->is_emergency_braking;
    if (braking == 1
        && pVehicle->current_applied_force > 0
        && !pVehicle->currentVelocitySigned
        && !pVehicle->bForceSimActive
        && pVehicle->damagePercent < 100
        && pVehicle->scriptSpawned)
    {
        slip = pVehicle->tireSlipCounter;
        if (pVehicle->max_speed >> 1 > slip)
        {
            pVehicle->tireSlipCounter = ++slip;
            if (slip > 5 && Math_GetRandomShort() > 28000)
            {
                if (pVehicle->car_vtype == V_MOTORCYCLE)
                {
                    GlobalObject_SpawnAmbientEntity(pVehicle->rear_axle_pos_x, pVehicle->rear_axle_pos_y,
                        pVehicle->physics_state.worldZ, 67, pVehicle->physics_state.angle);
                }
                else
                {
                    worldZ = pVehicle->physics_state.worldZ;
                    smokeX = pVehicle->rear_axle_pos_x + (pVehicle->width >> 2) * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF];
                    smokeY = pVehicle->rear_axle_pos_y + (pVehicle->width >> 2) * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 67, pVehicle->physics_state.angle);
                    smokeX = pVehicle->rear_axle_pos_x + (pVehicle->width >> 2) * g_SineTable[(pVehicle->physics_state.angle - 256) & 0x3FF];
                    smokeY = pVehicle->rear_axle_pos_y + (pVehicle->width >> 2) * g_SineTable[((pVehicle->physics_state.angle - 256) & 0x3FF) + 256];
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 67, pVehicle->physics_state.angle);
                }
            }
            if (Math_GetRandomShort() > 16000)
            {
                if (pVehicle->physics_state.angle && pVehicle->front_wheel_angle + 5 > pVehicle->physics_state.angle + 2)
                    pVehicle->visualHeadingAngle = (pVehicle->physics_state.angle + 2) & 0x3FF;
            }
            else if (pVehicle->physics_state.angle && pVehicle->front_wheel_angle - 5 < pVehicle->physics_state.angle - 2)
            {
                pVehicle->visualHeadingAngle = (pVehicle->physics_state.angle - 2) & 0x3FF;
            }
        }
        else
        {
            pVehicle->current_applied_force = 0;
        }
    }
    else
    {
        slip = pVehicle->tireSlipCounter;
        if (slip > 0 && !braking && !pVehicle->bForceSimActive)
        {
            pVehicle->tireSlipCounter = slip - 1;
            if (pVehicle->car_vtype == V_MOTORCYCLE)
            {
                drift = pVehicle->motorcycle_drift_offset;
                if (drift < 60 && pVehicle->status < VEHICLE_STATUS_WRECKED_SLIDING)
                {
                    if (drift < 12)
                        Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, (drift >> 2) + pVehicle->sprite_number + 10);
                    ++pVehicle->motorcycle_drift_offset;
                }
            }
            if (pVehicle->tireSlipCounter > 5)
            {
                if (pVehicle->car_vtype == V_MOTORCYCLE)
                {
                    GlobalObject_SpawnAmbientEntity(pVehicle->rear_axle_pos_x, pVehicle->rear_axle_pos_y,
                        pVehicle->physics_state.worldZ, 10, pVehicle->physics_state.angle);
                    GlobalObject_SpawnAmbientEntity(pVehicle->rear_axle_pos_x, pVehicle->rear_axle_pos_y,
                        pVehicle->physics_state.worldZ, 11, pVehicle->physics_state.angle);
                }
                else
                {
                    worldZ = pVehicle->physics_state.worldZ;
                    smokeX = pVehicle->rear_axle_pos_x + (pVehicle->width >> 2) * g_SineTable[(pVehicle->physics_state.angle + 256) & 0x3FF];
                    smokeY = pVehicle->rear_axle_pos_y + (pVehicle->width >> 2) * g_SineTable[((pVehicle->physics_state.angle + 256) & 0x3FF) + 256];
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 10, pVehicle->physics_state.angle);
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 11, pVehicle->physics_state.angle);
                    smokeX = pVehicle->rear_axle_pos_x + (pVehicle->width >> 2) * g_SineTable[(pVehicle->physics_state.angle - 256) & 0x3FF];
                    smokeY = pVehicle->rear_axle_pos_y + (pVehicle->width >> 2) * g_SineTable[((pVehicle->physics_state.angle - 256) & 0x3FF) + 256];
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 10, pVehicle->physics_state.angle);
                    GlobalObject_SpawnAmbientEntity(smokeX, smokeY, worldZ, 11, pVehicle->physics_state.angle);
                }
            }
        }
        else if (!slip && !braking && pVehicle->status < VEHICLE_STATUS_WRECKED_SLIDING && !pVehicle->bForceSimActive)
        {
            if (pVehicle->car_vtype != V_MOTORCYCLE)
                goto check_wreck;
            drift = pVehicle->motorcycle_drift_offset;
            if (drift > 0
                && (pVehicle->max_speed - 3 < pVehicle->currentVelocitySigned
                    || pVehicle->max_speed - 6 > pVehicle->currentVelocitySigned))
            {
                pVehicle->motorcycle_drift_offset = --drift;
                if (drift < 12)
                    Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, (drift >> 2) + pVehicle->sprite_number + 10);
            }
        }
    }
    if (pVehicle->car_vtype == V_MOTORCYCLE
        && (pVehicle->motorcycle_drift_offset > 0
            && pVehicle->is_emergency_braking == 1
            && pVehicle->currentVelocitySigned > 0
            && pVehicle->status < VEHICLE_STATUS_WRECKED_SLIDING
            || pVehicle->status < VEHICLE_STATUS_WRECKED_SLIDING && pVehicle->currentVelocitySigned < 3))
    {
        pVehicle->motorcycle_drift_offset = 0;
        Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, pVehicle->sprite_number);
    }
check_wreck:
    if (pVehicle->motorcycle_drift_offset > 12
        && !pVehicle->is_emergency_braking
        && pVehicle->max_speed == pVehicle->currentVelocitySigned
        && pVehicle->status < VEHICLE_STATUS_WRECKED_SLIDING)
    {
        pVehicle->motorcycle_drift_offset = 0;
        pVehicle->status = VEHICLE_STATUS_WRECKED_SLIDING;
        Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, pVehicle->sprite_number + 7);
        pVehicle->visualHeadingAngle = (pVehicle->physics_state.angle + 256) & 0x3FF;
        Vehicle_ExitDriver(pVehicle);
    }
}

//----- (00459CD0) --------------------------------------------------------
void Vehicle_UpdateLaneTracking(VehicleEntityMaster* pVehicle, int16_t binned_heading_axis)
{
    int16_t pixelX;
    int16_t pixelY;

    pixelX = pVehicle->physics_state.worldX >> 16;
    pixelY = pVehicle->physics_state.worldY >> 16;
    if (pVehicle->ai_lane_steering_state == 0)
    {
        if (pVehicle->hasCollision == 1)
            pVehicle->alignment_tolerance = 3;
        switch (binned_heading_axis)
        {
        case 1:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance - 1 > pixelX % 64)
                pVehicle->ai_lane_steering_state = 1;
            else if (pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance + 1 < pixelX % 64)
                pVehicle->ai_lane_steering_state = 2;
            break;
        case 2:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance - 1 > pixelX % 64)
                pVehicle->ai_lane_steering_state = 2;
            else if (pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance + 1 < pixelX % 64)
                pVehicle->ai_lane_steering_state = 1;
            break;
        case 4:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance - 1 > pixelY % 64)
                pVehicle->ai_lane_steering_state = 2;
            else if (pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance + 1 < pixelY % 64)
                pVehicle->ai_lane_steering_state = 1;
            break;
        case 8:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance - 1 > pixelY % 64)
                pVehicle->ai_lane_steering_state = 1;
            else if (pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance + 1 < pixelY % 64)
                pVehicle->ai_lane_steering_state = 2;
            break;
        }
    }
    else if (pVehicle->ai_lane_steering_state < 3
        || ((pVehicle->physics_state.worldX ^ pVehicle->previous_world_x) & 0xFFC00000) != 0
        || ((pVehicle->physics_state.worldY ^ pVehicle->previous_world_y) & 0xFFC00000) != 0)
    {
        switch (binned_heading_axis)
        {
        case 1:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance <= pixelX % 64
                && pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance >= pixelX % 64)
            {
                if (pVehicle->hasCollision == 2)
                {
                    pVehicle->hasCollision = 3;
                    pVehicle->target_lane_pixel_offset = 31;
                }
                pVehicle->ai_lane_steering_state = 0;
            }
            break;
        case 2:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance <= pixelX % 64
                && pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance >= pixelX % 64)
            {
                if (pVehicle->hasCollision == 2)
                {
                    pVehicle->hasCollision = 3;
                    pVehicle->target_lane_pixel_offset = 31;
                }
                pVehicle->ai_lane_steering_state = 0;
            }
            break;
        case 4:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance <= pixelY % 64
                && pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance >= pixelY % 64)
            {
                if (pVehicle->hasCollision == 2)
                {
                    pVehicle->hasCollision = 3;
                    pVehicle->target_lane_pixel_offset = 31;
                }
                pVehicle->ai_lane_steering_state = 0;
            }
            break;
        case 8:
            if (pVehicle->target_lane_pixel_offset - pVehicle->alignment_tolerance <= pixelY % 64
                && pVehicle->target_lane_pixel_offset + pVehicle->alignment_tolerance >= pixelY % 64)
            {
                if (pVehicle->hasCollision == 2)
                {
                    pVehicle->hasCollision = 3;
                    pVehicle->target_lane_pixel_offset = 31;
                }
                pVehicle->ai_lane_steering_state = 0;
            }
            break;
        }
    }
}

//----- (00459920) --------------------------------------------------------
void Vehicle_ProcessSteeringLookahead(VehicleEntityMaster* param_1)
{
    int16_t ai_lane_steering_state; // ax
    int16_t binned_heading_axis; // [esp+12h] [ebp-2h]
    int32_t rearX; // ecx
    uint8_t v16; // al
    int16_t front_wheel_angle; // ax
    int32_t v13; // edx
    int16_t v9; // ax
    uint8_t v15; // bl
    int32_t v14; // ecx
    int32_t v10; // edx
    int16_t currentVelocitySigned; // ax
    uint16_t v4; // edi
    int32_t rearY; // edx
    int32_t v11; // ecx
    int16_t alignment_tolerance; // bp

    if (param_1->driverAIClass != VEHICLE_CONTROL_PARKED)
    {
        if (!param_1->steering_correction_rate
            || (front_wheel_angle = param_1->front_wheel_angle, !(uint8_t)front_wheel_angle)
            && param_1->physics_state.angle != front_wheel_angle
            && param_1->chassis_half_length <= 32)
        {
            Vehicle_UpdateLaneTracking(param_1, param_1->binned_heading_axis);
        }
        if (param_1->currentVelocitySigned > 0)
        {
            ai_lane_steering_state = param_1->ai_lane_steering_state;
            if (ai_lane_steering_state == 3 || ai_lane_steering_state == 1)
            {
                binned_heading_axis = param_1->binned_heading_axis;
                rearY = param_1->rear_axle_pos_y;
                v4 = (param_1->front_wheel_angle - 256) & 0x3FF;
                alignment_tolerance = param_1->alignment_tolerance;
                rearX = param_1->rear_axle_pos_x;
                v13 = rearX + ((param_1->front_axle_pos_x + 52 * g_SineTable[v4] - rearX) >> 1);
                v14 = rearY + ((param_1->front_axle_pos_y + 52 * g_SineTable[v4 + 256] - rearY) >> 1);
                v15 = g_WorldGridTileMapArray[0][v14 >> 22][((int32_t)(param_1->physics_state.worldZ & 0xFFC0003F) >> 6)
                    + (v13 >> 22)];
                v16 = v15 & 0x70;
                if ((v15 & 0x70) == 0x50 && param_1->hasCollision == 2)
                {
                    param_1->hasCollision = 3;
                    param_1->ai_lane_steering_state = 0;
                    param_1->target_lane_pixel_offset = 31;
                }
                if (v16 != 32 && v16 != 96 && v16 != 112)
                {
                    param_1->ai_lane_steering_state = 0;
                    v15 = 0;
                }
                if (((v13 ^ param_1->physics_state.worldX) & 0xFFC00000) == 0
                    && ((v14 ^ param_1->physics_state.worldY) & 0xFFC00000) == 0)
                {
                    v15 = 15;
                }
                if (!Traffic_ResolveSpatialOverlap(v13, v14, param_1))
                {
                    currentVelocitySigned = param_1->currentVelocitySigned;
                    if (currentVelocitySigned > 0)
                        param_1->currentVelocitySigned = currentVelocitySigned - 1;
                }
                if (((v15 & binned_heading_axis) != 0 || param_1->hasCollision == 2) && param_1->hasCollision != 3)
                {
                    v10 = param_1->front_axle_pos_x + alignment_tolerance * g_SineTable[v4];
                    v11 = param_1->front_axle_pos_y + alignment_tolerance * g_SineTable[v4 + 256];
                    param_1->cached_last_pos_x = (param_1->rear_axle_pos_x + v10) >> 1;
                    param_1->cached_last_pos_y = (param_1->rear_axle_pos_y + v11) >> 1;
                    param_1->front_axle_pos_x = v10;
                    param_1->front_axle_pos_y = v11;
                    return;
                }
                param_1->ai_lane_steering_state = 0;
            }
            else if (ai_lane_steering_state == 2 || ai_lane_steering_state == 4)
            {
                binned_heading_axis = param_1->binned_heading_axis;
                rearY = param_1->rear_axle_pos_y;
                v4 = (param_1->front_wheel_angle + 256) & 0x3FF;
                alignment_tolerance = param_1->alignment_tolerance;
                rearX = param_1->rear_axle_pos_x;
                v13 = rearX + ((param_1->front_axle_pos_x + 52 * g_SineTable[v4] - rearX) >> 1);
                v14 = rearY + ((param_1->front_axle_pos_y + 52 * g_SineTable[v4 + 256] - rearY) >> 1);
                v15 = g_WorldGridTileMapArray[0][v14 >> 22][((int32_t)(param_1->physics_state.worldZ & 0xFFC0003F) >> 6) + (v13 >> 22)];
                v16 = v15 & 0x70;
                if ((v15 & 0x70) == 0x50 && param_1->hasCollision == 2)
                {
                    param_1->hasCollision = 3;
                    param_1->ai_lane_steering_state = 0;
                    param_1->target_lane_pixel_offset = 31;
                }
                if (v16 != 32 && v16 != 96 && v16 != 112)
                {
                    param_1->ai_lane_steering_state = 0;
                    v15 = 0;
                }
                if (((v13 ^ param_1->physics_state.worldX) & 0xFFC00000) == 0
                    && ((v14 ^ param_1->physics_state.worldY) & 0xFFC00000) == 0)
                {
                    v15 = 15;
                }
                if (!Traffic_ResolveSpatialOverlap(v13, v14, param_1))
                {
                    v9 = param_1->currentVelocitySigned;
                    if (v9 > 0)
                        param_1->currentVelocitySigned = v9 - 1;
                }
                if (((v15 & binned_heading_axis) != 0 || param_1->hasCollision == 2) && param_1->hasCollision != 3)
                {
                    v10 = param_1->front_axle_pos_x + alignment_tolerance * g_SineTable[v4];
                    v11 = param_1->front_axle_pos_y + alignment_tolerance * g_SineTable[v4 + 256];
                    param_1->cached_last_pos_x = (param_1->rear_axle_pos_x + v10) >> 1;
                    param_1->cached_last_pos_y = (param_1->rear_axle_pos_y + v11) >> 1;
                    param_1->front_axle_pos_x = v10;
                    param_1->front_axle_pos_y = v11;
                    return;
                }
                param_1->ai_lane_steering_state = 0;
            }
        }
    }
}

//----- (0045B400) --------------------------------------------------------
void Vehicle_AI_ScanIntersectionClearance(VehicleEntityMaster* pVehicle)
{
    uint8_t scanX;
    int8_t leftX;
    int32_t rayX;
    int32_t rayY;
    uint8_t tile;
    uint8_t sideTile;
    uint8_t tileX;
    int16_t clear;
    uint8_t tileY;
    int32_t levelRow;
    int8_t leftY;
    uint8_t scanY;
    int16_t rightMask;
    int16_t leftMask;
    uint8_t scan;
    int8_t rightX;
    int8_t aheadX;
    int8_t rightY;
    uint8_t step;
    int8_t aheadY;

    switch (pVehicle->binned_heading_axis)
    {
    case HEADING_NORTH:
        aheadX = 0;
        aheadY = -1;
        leftX = -1;
        leftY = 0;
        rightX = 1;
        rightY = 0;
        leftMask = 8;
        rightMask = 4;
        break;
    case HEADING_SOUTH:
        aheadX = 0;
        aheadY = 1;
        leftX = 1;
        leftY = 0;
        rightX = -1;
        rightY = 0;
        leftMask = 4;
        rightMask = 8;
        break;
    case HEADING_WEST:
        aheadX = -1;
        aheadY = 0;
        leftX = 0;
        leftY = 1;
        rightX = 0;
        rightY = -1;
        leftMask = 1;
        rightMask = 2;
        break;
    case HEADING_EAST:
        aheadX = 1;
        aheadY = 0;
        leftX = 0;
        leftY = -1;
        rightX = 0;
        rightY = 1;
        leftMask = 2;
        rightMask = 1;
        break;
    default:
        aheadX = 0;
        aheadY = 0;
        leftX = 0;
        leftY = 0;
        rightX = 0;
        rightY = 0;
        leftMask = 15;
        rightMask = 15;
        break;
    }
    clear = 1;
    tileX = pVehicle->physics_state.worldX >> 22;
    tileY = pVehicle->physics_state.worldY >> 22;
    levelRow = (uint8_t)(pVehicle->physics_state.worldZ >> 22) << 8;
    for (step = 0; step < 4; step++)
    {
        tileX += aheadX;
        tileY += aheadY;
        tile = g_WorldGridTileMapArray[0][levelRow + tileY][tileX];
        if ((tile & 0x70) == 0x20)
        {
            scanX = tileX;
            scanY = tileY;
            scan = 0;
            if (!(tile & rightMask))
            {
                do
                {
                    scanX += leftX;
                    scanY += leftY;
                    sideTile = g_WorldGridTileMapArray[0][levelRow + scanY][scanX];
                    if ((sideTile & 0x70) == 0x20 && (sideTile & leftMask))
                    {
                        rayX = (scanX << 22) + 0x200000;
                        rayY = (scanY << 22) + 0x200000;
                        clear = Collision_RaycastObstacleCheck(rayX, rayY, pVehicle->physics_state.worldZ, &pVehicle->vehicle_id);
                    }
                    if (!clear)
                        break;
                } while (++scan < 4);
            }
            else
            {
                do
                {
                    scanX += rightX;
                    scanY += rightY;
                    sideTile = g_WorldGridTileMapArray[0][levelRow + scanY][scanX];
                    if ((sideTile & 0x70) == 0x20 && (sideTile & rightMask))
                    {
                        rayX = (scanX << 22) + 0x200000;
                        rayY = (scanY << 22) + 0x200000;
                        clear = Collision_RaycastObstacleCheck(rayX, rayY, pVehicle->physics_state.worldZ, &pVehicle->vehicle_id);
                    }
                    if (!clear)
                        break;
                } while (++scan < 4);
                step = 4;
            }
            if (!clear)
                break;
        }
    }
    if (clear == 1)
    {
        pVehicle->aiActionOverrideState = 0;
        if (pVehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
            pVehicle->current_applied_force = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->acceleration;
        pVehicle->is_emergency_braking = 0;
        pVehicle->skidmark_distance_counter = 0;
    }
}

//----- (0045B0E0) --------------------------------------------------------
void Vehicle_UpdatePhysicsVelocity(VehicleEntityMaster* a1)
{
    int16_t model_id; // ax
    car_info_struct* v2; // ecx
    int16_t v3; // di
    int16_t currentDriverEntityHandle; // ax
    int16_t activeState; // ax
    int16_t* v6; // edx
    int16_t current_applied_force; // di
    int16_t* p_currentVelocitySigned; // ecx
    int16_t v10; // di
    int16_t accelAccumulator; // ax
    int16_t v12; // ax
    int16_t v13; // ax
    int32_t vehicle_id; // eax
    int16_t currentVelocitySigned; // cx
    int16_t trafficPacifierSpeedLimit; // cx

    if (a1->driverAIClass != VEHICLE_CONTROL_PARKED)
    {
        model_id = a1->model_id;
        if (model_id != 4)
        {
            v2 = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[model_id]];
            a1->baseAccelerationRate = v2->acceleration;
            a1->braking = v2->braking;
            a1->max_speed = v2->max_speed;
            a1->min_speed = v2->min_speed;
        }
    }
    v3 = 0;
    currentDriverEntityHandle = a1->currentDriverEntityHandle;
    if (currentDriverEntityHandle != -1)
    {
        activeState = Pedestrian_GetFromId(currentDriverEntityHandle)->activeState;
        if (activeState == PED_STATE_INACTIVE
            || activeState == PED_STATE_SEATED_DRIVER_7F
            || activeState == PED_STATE_CONVERTIBLE_SEATED)
        {
            v3 = 1;
        }
    }
    if (a1->scriptControlState == 2)
        a1->is_emergency_braking = 1;
    v6 = &g_VehicleThrottleInputs[a1->vehicle_id];
    if (*v6)
    {
        if (!a1->current_applied_force)
            a1->current_applied_force = *v6;
    }
    if (!a1->is_emergency_braking
        && v3 == 1
        && !a1->bForceSimActive
        && a1->scriptSpawned
        && !a1->is_sleeping_flag
        && a1->damagePercent < 99)
    {
        current_applied_force = a1->current_applied_force;
        if (!current_applied_force || a1->aiActionOverrideState || a1->gearShiftTimer <= 3)
            goto LABEL_49;
        if (current_applied_force > 0)
        {
            p_currentVelocitySigned = &a1->currentVelocitySigned;
            if (a1->speedModifier + a1->max_speed > a1->currentVelocitySigned)
                goto LABEL_28;
        }
        if (current_applied_force >= 0)
            goto LABEL_49;
        p_currentVelocitySigned = &a1->currentVelocitySigned;
        if (a1->min_speed >= a1->currentVelocitySigned)
            goto LABEL_49;
    LABEL_28:
        if (a1->airborne_frame_counter)
        {
        LABEL_48:
            a1->gearShiftTimer = 0;
        LABEL_49:
            currentVelocitySigned = a1->currentVelocitySigned;
            if (a1->min_speed >= currentVelocitySigned && !a1->accelAccumulator && a1->current_applied_force < 0)
                a1->current_applied_force = 0;
            if (a1->speedModifier + a1->max_speed <= currentVelocitySigned
                && !a1->accelAccumulator
                && a1->current_applied_force > 0)
            {
                a1->current_applied_force = 0;
            }
            if (a1->driverAIClass == VEHICLE_CONTROL_DIRECT && currentVelocitySigned < 0)
                a1->currentVelocitySigned = 0;
            goto update_speed_and_traction;
        }
        if (a1->driverAIClass || *p_currentVelocitySigned - a1->speedModifier <= a1->trafficPacifierSpeedLimit + 15)
            a1->accelAccumulator += current_applied_force;
        v10 = *p_currentVelocitySigned;
        accelAccumulator = a1->accelAccumulator;
        if (accelAccumulator > 0)
        {
            if (v10 < 0)
            {
                v12 = accelAccumulator >> 4;
                *p_currentVelocitySigned = v10 + v12;
                if ((int16_t)(v10 + v12) >= 0)
                    goto LABEL_39;
                goto LABEL_41;
            }
        }
        else if (accelAccumulator < 0)
        {
            if (v10 > 0)
            {
                v13 = v10 + (accelAccumulator >> 4);
                *p_currentVelocitySigned = v13;
                if (v13 <= 0)
                    goto LABEL_39;
                goto LABEL_41;
            }
        }
        else
            goto LABEL_41;
        *p_currentVelocitySigned = v10 + (accelAccumulator >> 4);
        goto LABEL_41;
    LABEL_39:
        a1->accelAccumulator = 0;
        a1->current_applied_force = 0;
        *p_currentVelocitySigned = 0;
        *v6 = 0;
    LABEL_41:
        if (a1->accelAccumulator > 16)
            a1->accelAccumulator &= 0xFu;
        if (a1->accelAccumulator < -16)
            a1->accelAccumulator &= 0xFu;
        if (!*p_currentVelocitySigned && v10)
        {
            a1->accelAccumulator = 0;
            vehicle_id = a1->vehicle_id;
            a1->current_applied_force = 0;
            g_VehicleThrottleInputs[vehicle_id] = 0;
        }
        goto LABEL_48;
    }
update_speed_and_traction:
    {
        int16_t gearTicks;
        int16_t speed;
        int16_t maxSpeed = a1->max_speed;
        if (a1->currentVelocitySigned > maxSpeed && !a1->speedModifier)
            a1->currentVelocitySigned = maxSpeed;
        gearTicks = a1->gearShiftTimer + 1;
        a1->gearShiftTimer = gearTicks;
        if (gearTicks > 8)
            a1->gearShiftTimer = 4;
        speed = a1->currentVelocitySigned;
        if (maxSpeed + a1->speedModifier < speed)
            a1->currentVelocitySigned = speed - 1;
        Vehicle_UpdateTireTractionEffects(a1);
        if (a1->driverAIClass == VEHICLE_CONTROL_DIRECT)
        {
            trafficPacifierSpeedLimit = a1->trafficPacifierSpeedLimit;
            if (a1->currentVelocitySigned - a1->speedModifier > trafficPacifierSpeedLimit + 15)
                a1->currentVelocitySigned = trafficPacifierSpeedLimit + 15;
        }
    }
}

//----- (0045A950) --------------------------------------------------------
void Vehicle_AI_ProcessPathLookahead(VehicleEntityMaster* pVehicle)
{
    int16_t canAccelerate;
    int16_t throttleAllowed;
    int16_t wasBlocked;
    int16_t junctionStop;
    int16_t angle;
    int16_t distance;
    int16_t vehiclesClear;
    int16_t mapClear;
    int16_t step;
    int16_t roll;
    int16_t speed;
    int16_t tileY;
    int32_t tileX;
    int32_t probeX;
    int32_t probeY;
    int32_t probeZ;
    uint8_t startLid;
    uint8_t currentLid;
    int16_t lightState;
    uint8_t signalPhase;

    wasBlocked = 0;
    junctionStop = 0;
    canAccelerate = 1;
    throttleAllowed = 1;
    angle = pVehicle->front_wheel_angle & 0x3FF;
    distance = pVehicle->chassis_half_length;
    if (distance >= 64)
        distance = 64;
    probeX = pVehicle->physics_state.worldX + distance * g_SineTable[angle];
    probeY = pVehicle->physics_state.worldY + distance * g_SineTable[angle + 256];
    probeZ = Map_GetTerrainHeightAt(probeX, probeY, pVehicle->physics_state.worldZ - 0x200000);
    if (probeZ < 0)
        probeZ = 0x10000;
    startLid = Map_GetBlockLidPropertyAtWorldPos(probeX, probeY, probeZ);
    Collision_BuildBoundingMatrix(
        probeX,
        probeY,
        probeZ,
        pVehicle->chassis_half_width,
        pVehicle->chassis_half_length,
        angle,
        pVehicle->collision_filter_flags,
        &pVehicle->collision_snapshot);
    vehiclesClear = Traffic_ResolveSpatialOverlap(probeX, probeY, pVehicle);
    if (!vehiclesClear && pVehicle->model_id == 9 && pVehicle->is_engine_burning && Math_GetRandomShort() > 12000)
        pVehicle->is_horn_emitting = 40;
    mapClear = Vehicle_IsPositionClear(probeX, probeY, probeZ, pVehicle);
    if (pVehicle->model_id == 47)
    {
        vehiclesClear = 1;
        mapClear = 1;
    }
    if (!vehiclesClear || !mapClear)
    {
        if (pVehicle->currentVelocitySigned > 0)
            pVehicle->currentVelocitySigned--;
        if (pVehicle->driverAIClass == VEHICLE_CONTROL_UNKNOWN_08)
        {
            if (!pVehicle->currentVelocitySigned)
                pVehicle->hasCollision = 0;
            else if (pVehicle->currentVelocitySigned < 0)
                pVehicle->currentVelocitySigned = 0;
        }
        wasBlocked = 1;
        canAccelerate = 0;
        pVehicle->current_applied_force = 0;
    }
    if (pVehicle->driverAIClass != VEHICLE_CONTROL_UNKNOWN_08)
    {
        if (pVehicle->model_id != 47)
        {
        if (canAccelerate == 1)
        {
            distance += pVehicle->aiLookaheadStep << 6;
            probeX = pVehicle->physics_state.worldX + distance * g_SineTable[angle];
            probeY = pVehicle->physics_state.worldY + distance * g_SineTable[angle + 256];
            if (probeX < 0 || probeY < 0 || probeX > 0x3FC00000 || probeY > 0x40000000)
            {
                canAccelerate = 0;
                pVehicle->aiLookaheadStep = 0;
            }
            else
            {
                probeZ = Map_GetTerrainHeightAt(probeX, probeY, pVehicle->physics_state.worldZ - 0x200000);
                if (probeZ < 0)
                    probeZ = 0x10000;
                Collision_BuildBoundingMatrix(
                    probeX,
                    probeY,
                    probeZ,
                    pVehicle->chassis_half_width,
                    pVehicle->chassis_half_length,
                    angle,
                    pVehicle->collision_filter_flags,
                    &pVehicle->collision_snapshot);
                if (vehiclesClear)
                    vehiclesClear = Vehicle_IsPositionClearOfVehicles(probeX, probeY, probeZ, pVehicle);
                if (mapClear)
                    mapClear = Vehicle_IsPositionClear(probeX, probeY, probeZ, pVehicle);
                if (vehiclesClear && mapClear)
                {
                    pVehicle->is_emergency_braking = 0;
                    if (pVehicle->aiLookaheadStep < 3)
                        pVehicle->aiLookaheadStep++;
                    else
                        pVehicle->aiLookaheadStep = 1;
                }
                else
                {
                    step = pVehicle->aiLookaheadStep;
                    if (step * 2 < pVehicle->currentVelocitySigned)
                        pVehicle->currentVelocitySigned--;
                    if (step <= 1)
                    {
                        canAccelerate = 0;
                        if (pVehicle->currentVelocitySigned >= 6 && pVehicle->skidmark_distance_counter > 0)
                            pVehicle->currentVelocitySigned -= 2;
                    }
                    if (step > 1)
                        pVehicle->aiLookaheadStep = step - 1;
                    speed = pVehicle->currentVelocitySigned;
                    if (speed < 0)
                    {
                        pVehicle->currentVelocitySigned = 0;
                    }
                    else if (speed > 10 && pVehicle->aiLookaheadStep <= 3
                        || speed > 4 && pVehicle->aiLookaheadStep < 2
                        || speed > 0 && !pVehicle->aiLookaheadStep)
                    {
                        roll = Math_GetRandomShort() % 100;
                        if (roll > 25)
                        {
                            if (roll > 50)
                            {
                                pVehicle->is_emergency_braking = 1;
                                pVehicle->is_horn_emitting = 40;
                            }
                            else
                            {
                                Audio_ProcessAmbientWorldSound(
                                    pVehicle->physics_state.worldX,
                                    pVehicle->physics_state.worldY,
                                    pVehicle->physics_state.worldZ);
                            }
                        }
                    }
                    pVehicle->current_applied_force = 0;
                    wasBlocked = 1;
                }
                distance = (pVehicle->chassis_half_length <= 32 ? 0 : 32) + pVehicle->currentVelocitySigned;
                probeX = pVehicle->physics_state.worldX + distance * g_SineTable[angle];
                probeY = pVehicle->physics_state.worldY + distance * g_SineTable[angle + 256];
                tileY = probeY >> 22;
                tileX = probeX >> 22;
                probeZ = Map_GetTerrainHeightAt(probeX, probeY, pVehicle->physics_state.worldZ - 0x200000);
                if (Map_QueryTileAttributes(2, tileX, tileY, probeZ >> 22))
                {
                    lightState = Traffic_QueryJunctionSystemState(0x3A, tileX, tileY);
                    if (pVehicle->traffic_light_state != lightState)
                    {
                        pVehicle->traffic_light_state = lightState;
                        signalPhase = Traffic_QueryJunctionSystemState(0x34, tileX, tileY);
                        if (signalPhase == 0 || signalPhase == 1)
                            junctionStop = 2;
                    }
                }
                currentLid = Map_GetBlockLidPropertyAtWorldPos(
                    pVehicle->physics_state.worldX,
                    pVehicle->physics_state.worldY,
                    pVehicle->physics_state.worldZ);
                if ((!pVehicle->steering_correction_rate
                        && (startLid == 81 || startLid == 82 || startLid == 77)
                        && (currentLid == 81 || currentLid == 82 || currentLid == 77)
                        || junctionStop == 2)
                    && Vehicle_IsWithinAnyPlayerView(pVehicle) == 1)
                {
                    if (junctionStop == 2)
                    {
                        pVehicle->aiActionOverrideState = 1;
                        junctionStop = 1;
                    }
                    else
                    {
                        pVehicle->aiActionOverrideState = 2;
                    }
                    pVehicle->current_applied_force = 0;
                    g_VehicleThrottleInputs[pVehicle->vehicle_id] = 0;
                }
                if (pVehicle->aiActionOverrideState
                    && (startLid != 81 && startLid != 82 && startLid != 77 || junctionStop == 1))
                {
                    speed = pVehicle->currentVelocitySigned;
                    if (speed > 0)
                    {
                        speed--;
                        pVehicle->currentVelocitySigned = speed;
                        pVehicle->current_applied_force = -g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->braking;
                        if (speed > 8)
                            pVehicle->currentVelocitySigned = 8;
                    }
                    else
                    {
                        pVehicle->currentVelocitySigned = 0;
                        pVehicle->current_applied_force = 0;
                    }
                    canAccelerate = 0;
                    throttleAllowed = 0;
                }
                else if (pVehicle->aiActionOverrideState == 2)
                {
                    if (pVehicle->currentVelocitySigned > 10)
                        pVehicle->is_emergency_braking = 1;
                    if (pVehicle->currentVelocitySigned > 0)
                        pVehicle->currentVelocitySigned--;
                }
                if (!canAccelerate && pVehicle->max_speed <= pVehicle->currentVelocitySigned && !pVehicle->ai_lane_steering_state)
                {
                    pVehicle->is_horn_emitting = 40;
                    pVehicle->is_emergency_braking = 1;
                }
            }
        }
        if (pVehicle->aiLookaheadStep > 3 || pVehicle->aiLookaheadStep < 0)
            pVehicle->aiLookaheadStep = 0;
        }
    }
    else if (pVehicle->model_id != 47)
    {
        canAccelerate = 1;
        throttleAllowed = 1;
        junctionStop = 0;
        pVehicle->aiActionOverrideState = 0;
        pVehicle->is_handbrake_active = 0;
    }
    if (pVehicle->car_vtype == V_BACK_OF_JUGGERNAUT)
    {
        canAccelerate = 0;
        pVehicle->aiActionOverrideState = 0;
    }
    if (!throttleAllowed)
        canAccelerate = 1;
    if (!canAccelerate && !pVehicle->is_handbrake_active)
    {
        if (!pVehicle->steering_correction_rate)
        {
            if (pVehicle->currentVelocitySigned < 0)
                pVehicle->current_applied_force = 0;
        }
        else
        {
            if (pVehicle->currentVelocitySigned > 0)
                pVehicle->currentVelocitySigned--;
            pVehicle->current_applied_force = 0;
        }
    }
    else if (!pVehicle->aiActionOverrideState && junctionStop != 1 && !pVehicle->is_handbrake_active && pVehicle->hasCollision == 1)
    {
        if (!pVehicle->steering_correction_rate)
        {
            if (pVehicle->max_speed + pVehicle->speedModifier <= pVehicle->currentVelocitySigned)
            {
                pVehicle->currentVelocitySigned--;
                pVehicle->current_applied_force = 0;
                pVehicle->is_emergency_braking = 0;
            }
            else if (!wasBlocked)
            {
                pVehicle->current_applied_force = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->acceleration;
                pVehicle->is_emergency_braking = 0;
            }
        }
        else
        {
            if (pVehicle->currentVelocitySigned > pVehicle->braking_deceleration_limit)
            {
                pVehicle->currentVelocitySigned = pVehicle->braking_deceleration_limit;
                pVehicle->currentVelocitySigned = pVehicle->braking_deceleration_limit - 1;
                pVehicle->current_applied_force = 0;
                pVehicle->is_emergency_braking = 0;
            }
            else if (!wasBlocked)
            {
                pVehicle->current_applied_force = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->acceleration;
                pVehicle->is_emergency_braking = 0;
            }
        }
    }
}

//----- (0045A060) --------------------------------------------------------
void Traffic_ManageJunctionFlow(VehicleEntityMaster* pVehicle)
{
    int16_t aiState;
    int16_t offset;
    int16_t junctionState;
    uint8_t signalState;
    int16_t gridX;
    int16_t gridY;
    int16_t step;
    int16_t angle;
    int32_t x;
    uint8_t tile;
    int32_t y;
    uint8_t kind;
    int16_t exits;
    int16_t heading;
    int16_t i;
    int16_t hit;
    int16_t rowOffset;
    int16_t colOffset;
    int16_t exitMask;
    int16_t mask;
    int8_t scanDX;
    int8_t scanDY;
    int8_t stepDX;
    int8_t stepDY;
    uint8_t scanX;
    uint8_t scanY;
    uint8_t found;
    uint8_t pass;
    int32_t zBase;
    uint8_t laneX;
    uint8_t laneY;
    uint8_t k;
    uint8_t laneTile;
    int32_t probeX;
    int32_t probeY;
    uint8_t frontLid;
    uint8_t lid;
    int16_t velocity;
    int16_t driverAIClass;

    pVehicle->skid_friction_coefficient = 0;
    if (!pVehicle->is_input_locked)
    {
        if ((pVehicle->driverAIClass == VEHICLE_CONTROL_UNKNOWN_08 || pVehicle->driverAIClass == VEHICLE_CONTROL_DIRECT)
            && pVehicle->currentVelocitySigned < 0)
        {
            pVehicle->currentVelocitySigned = 0;
            pVehicle->accelAccumulator = 0;
        }
    }
    if (pVehicle->car_vtype == V_MOTORCYCLE)
    {
        if (pVehicle->status == VEHICLE_STATUS_BIKE_RIDER_TRANSITION)
        {
            Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, pVehicle->sprite_number + 9);
            pVehicle->motorcycle_drift_offset = 0;
        }
        if (pVehicle->damagePercent == 99
            && pVehicle->status != VEHICLE_STATUS_WRECKED_SLIDING
            && !pVehicle->airborne_frame_counter)
        {
            if (pVehicle->currentVelocitySigned < 6)
                Vehicle_ExitDriver(pVehicle);
            else
                Vehicle_ExitDriver(pVehicle);
            pVehicle->status = VEHICLE_STATUS_WRECKED_SLIDING;
            Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, pVehicle->sprite_number + 7);
            pVehicle->motorcycle_drift_offset = 0;
            pVehicle->current_applied_force = -g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->braking;
            if (!pVehicle->scriptControlState)
                pVehicle->damagePercent++;
        }
    }
    if (pVehicle->currentDriverEntityHandle == -1)
        return;
    if ((!pVehicle->is_handbrake_active && !pVehicle->driverAIClass)
        || ((driverAIClass = pVehicle->driverAIClass) == VEHICLE_CONTROL_ROAD_AI_03 && !pVehicle->childAttachmentObject2))
    {
        if (pVehicle->childAttachmentObject2 != 2 && pVehicle->status != VEHICLE_STATUS_WRECKED_SLIDING)
            Vehicle_AI_ProcessPathLookahead(pVehicle);
        if (pVehicle->aiActionOverrideState && pVehicle->currentVelocitySigned < 4)
        {
            pVehicle->currentVelocitySigned = 0;
            pVehicle->current_applied_force = 0;
            g_VehicleThrottleInputs[pVehicle->vehicle_id] = 0;
        }
        aiState = pVehicle->aiActionOverrideState;
        if (aiState == 1)
        {
            offset = 0;
            junctionState = 0;
            signalState = 3;
            gridY = pVehicle->physics_state.worldY >> 22;
            gridX = pVehicle->physics_state.worldX >> 22;
            if (Map_QueryTileAttributes(2, gridX, gridY, pVehicle->physics_state.worldZ >> 22))
            {
                junctionState = Traffic_QueryJunctionSystemState(0x3A, gridX, gridY);
                signalState = Traffic_QueryJunctionSystemState(0x34, gridX, gridY);
            }
            if (signalState == 3 && !pVehicle->currentVelocitySigned)
            {
                hit = 1;
                step = 1;
                do
                {
                    angle = pVehicle->front_wheel_angle;
                    x = (pVehicle->physics_state.worldX + 48 * step * g_SineTable[angle]) & 0xFFC00000;
                    y = (pVehicle->physics_state.worldY + 48 * step * g_SineTable[angle + 256]) & 0xFFC00000;
                    tile = g_WorldGridTileMapArray[pVehicle->physics_state.worldZ >> 22][y >> 22][x >> 22];
                    kind = tile & 0x70;
                    exits = tile & 0xF;
                    if (kind != 0x20 && kind != 0x60 && kind != 0x70)
                        break;
                    heading = pVehicle->binned_heading_axis;
                    if (heading == HEADING_SOUTH)
                    {
                        if (exits & 8)
                            offset = -256;
                        if (exits & 4)
                            offset = 256;
                    }
                    else if (heading == HEADING_WEST)
                    {
                        if (exits & 1)
                            offset = 256;
                        if (exits & 2)
                            offset = -256;
                    }
                    else if (heading == HEADING_NORTH)
                    {
                        if (exits & 8)
                            offset = 256;
                        if (exits & 4)
                            offset = -256;
                    }
                    else
                    {
                        if (exits & 1)
                            offset = -256;
                        if (exits & 2)
                            offset = 256;
                    }
                    offset = (offset + angle) & 0x3FF;
                    for (i = 0; i < 12; i++)
                    {
                        hit = Collision_RaycastObstacleCheck(
                            x + ((g_SineTable[offset] * i) << 6),
                            y + ((g_SineTable[offset + 256] * i) << 6),
                            pVehicle->physics_state.worldZ,
                            &pVehicle->vehicle_id);
                        if (!hit)
                            break;
                    }
                } while (hit && ++step < 13);
                if (signalState == 3 || signalState == 2)
                {
                    pVehicle->wheel_rotation_odometer = 260;
                    hit = 1;
                    pVehicle->traffic_light_state = junctionState;
                }
                if (hit == 1 && signalState == 3 && !pVehicle->currentVelocitySigned)
                {
                    pVehicle->aiActionOverrideState = 0;
                    pVehicle->currentVelocitySigned++;
                    pVehicle->current_applied_force = pVehicle->baseAccelerationRate;
                    if (pVehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
                        pVehicle->current_applied_force = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->acceleration;
                    pVehicle->is_emergency_braking = 0;
                    pVehicle->skidmark_distance_counter = 0;
                }
            }
        }
        else if (aiState == 2)
        {
            heading = pVehicle->binned_heading_axis;
            switch (heading)
            {
            case HEADING_NORTH:
                exitMask = 8;
                colOffset = 0;
                rowOffset = 1;
                break;
            case HEADING_SOUTH:
                exitMask = 4;
                colOffset = 0;
                rowOffset = -1;
                break;
            case HEADING_WEST:
                exitMask = 1;
                colOffset = -1;
                rowOffset = 0;
                break;
            case HEADING_EAST:
                exitMask = 2;
                colOffset = 1;
                rowOffset = 0;
                break;
            default:
                rowOffset = 0;
                colOffset = 0;
                exitMask = 16;
                break;
            }
            /* Stagger the intersection raycasts across frames by vehicle id. */
            if ((pVehicle->vehicle_id & heading)
                && (g_WorldGridTileMapArray[pVehicle->physics_state.worldZ >> 22]
                        [(pVehicle->physics_state.worldY >> 22) + rowOffset][(pVehicle->physics_state.worldX >> 22) + colOffset]
                    & 0xF) == exitMask)
            {
                switch (heading)
                {
                case HEADING_NORTH:
                    scanDY = -1;
                    stepDX = 1;
                    mask = 8;
                    stepDY = scanDX = 0;
                    break;
                case HEADING_SOUTH:
                    scanDY = 1;
                    stepDX = -1;
                    mask = 4;
                    stepDY = scanDX = 0;
                    break;
                case HEADING_WEST:
                    scanDY = 0;
                    stepDX = 0;
                    mask = 1;
                    stepDY = scanDX = -1;
                    break;
                case HEADING_EAST:
                    scanDY = 0;
                    stepDX = 0;
                    mask = 2;
                    stepDY = scanDX = 1;
                    break;
                default:
                    mask = 15;
                    stepDY = stepDX = scanDY = scanDX = 0;
                    break;
                }
                hit = 1;
                scanX = pVehicle->physics_state.worldX >> 22;
                scanY = pVehicle->physics_state.worldY >> 22;
                found = 0;
                pass = 0;
                zBase = (uint8_t)(pVehicle->physics_state.worldZ >> 22) << 8;
                do
                {
                    scanX += scanDX;
                    scanY += scanDY;
                    tile = g_WorldGridTileMapArray[0][zBase + scanY][scanX];
                    if ((tile & 0x70) == 0x20)
                    {
                        laneX = scanX;
                        laneY = scanY;
                        if (tile & mask)
                        {
                            found = 1;
                            k = 0;
                            do
                            {
                                laneTile = g_WorldGridTileMapArray[0][zBase + laneY][laneX];
                                if ((laneTile & 0x70) == 0x20 && (laneTile & mask))
                                {
                                    probeX = (laneX << 22) + 0x200000;
                                    probeY = (laneY << 22) + 0x200000;
                                    hit = Collision_RaycastObstacleCheck(probeX, probeY, pVehicle->physics_state.worldZ, &pVehicle->vehicle_id);
                                }
                                laneX += stepDX;
                                laneY += stepDY;
                            } while (hit && ++k < 5);
                        }
                        if (!hit)
                            break;
                    }
                } while (!found && ++pass < 3);
                if (hit == 1)
                {
                    pVehicle->aiActionOverrideState = 0;
                    if (pVehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
                        pVehicle->current_applied_force = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[pVehicle->model_id]]->acceleration;
                    pVehicle->is_emergency_braking = 0;
                    pVehicle->skidmark_distance_counter = 0;
                }
            }
            else
            {
                Vehicle_AI_ScanIntersectionClearance(pVehicle);
            }
        }
    }
    else if (driverAIClass == VEHICLE_CONTROL_SCRIPT_AI_0A
        || driverAIClass == VEHICLE_CONTROL_SERVICE_ROUTE
        || driverAIClass == VEHICLE_CONTROL_PURSUIT_AI_09)
    {
        angle = pVehicle->front_wheel_angle;
        probeX = pVehicle->physics_state.worldX + pVehicle->chassis_half_length * g_SineTable[angle];
        probeY = pVehicle->physics_state.worldY + pVehicle->chassis_half_length * g_SineTable[angle + 256];
        frontLid = Map_GetBlockLidPropertyAtWorldPos(probeX, probeY,
            Map_GetTerrainHeightAt(probeX, probeY, pVehicle->physics_state.worldZ - 0x200000));
        lid = Map_GetBlockLidPropertyAtWorldPos(
            pVehicle->physics_state.worldX,
            pVehicle->physics_state.worldY,
            pVehicle->physics_state.worldZ);
        if ((frontLid == 81 || frontLid == 82 || frontLid == 77 || lid == 81 || lid == 82 || lid == 77)
            && !pVehicle->steering_correction_rate
            && Vehicle_IsWithinAnyPlayerView(pVehicle) == 1)
        {
            pVehicle->aiActionOverrideState = 2;
            pVehicle->current_applied_force = 0;
            g_VehicleThrottleInputs[pVehicle->vehicle_id] = 0;
        }
        if (pVehicle->aiActionOverrideState == 2)
        {
            Vehicle_AI_ScanIntersectionClearance(pVehicle);
            if (pVehicle->aiActionOverrideState == 2 && !pVehicle->steering_correction_rate)
            {
                velocity = pVehicle->currentVelocitySigned;
                if (velocity > 0)
                    pVehicle->is_emergency_braking = 1;
                if ((lid == 81 || lid == 82 || lid == 77) && velocity > 0)
                    pVehicle->currentVelocitySigned = velocity - 1;
            }
        }
    }
    if (pVehicle->current_applied_force)
        Vehicle_UpdatePhysicsVelocity(pVehicle);
    if (pVehicle->damagePercent >= 99 && pVehicle->gearShiftTimer > 3)
    {
        velocity = pVehicle->currentVelocitySigned;
        if (velocity > 0)
            pVehicle->currentVelocitySigned = velocity - 1;
        else if (velocity < 0)
            pVehicle->currentVelocitySigned = velocity + 1;
    }
}

//----- (0045B760) --------------------------------------------------------
int16_t Traffic_FindDespawnCandidate()
{
    int16_t i;
    bool exempt;
    PedEntityStruct* ped;

    for (i = g_TrafficProfileIndex; i < 400; i++)
    {
        exempt = VehicleModel_IsExemptFromDespawn(g_VehicleEntryPool[i].model_id);
        if (g_VehicleEntryPool[i].stateResetTimer > 0
            && g_VehicleEntryPool[i].stateResetTimer + 10 <= g_EngineTickCounter)
        {
            g_VehicleEntryPool[i].entity_type = 1;
            g_VehicleEntryPool[i].stateResetTimer = 0;
        }
        if (exempt
            || g_VehicleEntryPool[i].entity_type != 1
            || g_VehicleEntryPool[i].model_id == 11
            || g_VehicleEntryPool[i].model_id == 12)
            continue;
        if ((g_VehicleEntryPool[i].status != VEHICLE_STATUS_UNASSIGNED
                && g_VehicleEntryPool[i].driverAIClass == VEHICLE_CONTROL_DIRECT
                && g_VehicleEntryPool[i].scriptObjectType == -1
                && g_VehicleEntryPool[i].currentDriverEntityHandle != -1
                && !Vehicle_IsWithinAnyPlayerView(&g_VehicleEntryPool[i])
                && !Vehicle_HasNoAttachedChildren(&g_VehicleEntryPool[i]))
            || (g_VehicleEntryPool[i].status == VEHICLE_STATUS_UNASSIGNED
                && g_VehicleEntryPool[i].scriptObjectType == -1
                && !Vehicle_HasNoAttachedChildren(&g_VehicleEntryPool[i])
                && g_VehicleEntryPool[i].damagePercent >= 100
                && g_VehicleEntryPool[i].driverAIClass == VEHICLE_CONTROL_DIRECT)
            || (g_VehicleEntryPool[i].status == VEHICLE_STATUS_UNASSIGNED
                && g_VehicleEntryPool[i].scriptObjectType == -1
                && !g_VehicleEntryPool[i].is_engine_burning
                && !g_VehicleEntryPool[i].is_visible_to_player
                && !g_VehicleEntryPool[i].waterImmersionState
                && !Vehicle_HasNoAttachedChildren(&g_VehicleEntryPool[i])
                && !Player_IsEnteringVehicle(i)))
        {
            if (g_VehicleEntryPool[i].status == VEHICLE_STATUS_UNASSIGNED)
            {
                if (g_VehicleEntryPool[i].currentDriverEntityHandle == -1)
                {
                    ped = Pedestrian_GetFromId(i + 200);
                    if (ped->ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                        continue;
                    if (!ped->healthPercent)
                        return i;
                    if (!Entity_CheckCameraVisibility(ped))
                        return i;
                }
                else if (Pedestrian_GetFromId(g_VehicleEntryPool[i].currentDriverEntityHandle)->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                {
                    return i;
                }
            }
            else
            {
                ped = Pedestrian_GetFromId(g_VehicleEntryPool[i].currentDriverEntityHandle);
                if (ped->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C && !Entity_CheckCameraVisibility(ped))
                    return i;
            }
        }
    }
    g_TrafficProfileIndex = 0;
    return -1;
}

//----- (0045B9B0) --------------------------------------------------------
bool Traffic_InitializeVehicleOnTile(int16_t vehicleId, int32_t worldX, int32_t worldY, int32_t worldZ, int16_t compassDirection)
{
    sprite_info_struct* v6; // eax
    uint8_t h; // cl
    uint8_t w; // al
    int32_t radius;
    int32_t playerId;
    int32_t centerX;
    MapRect* bounds;
    CollisionFootprint3D* v22; // eax
    int16_t driverId;
    PedEntityStruct* v23; // eax
    PedEntityStruct* v24; // eax
    PedEntityStruct* v26; // ebx
    PedEntityStruct* v31; // eax
    int8_t v35; // [esp+11h] [ebp-53h]
    int8_t v34; // [esp+10h] [ebp-54h]
    int16_t angle; // [esp+12h] [ebp-52h]
    uint8_t tileX; // bl
    uint8_t tileY; // [esp+12h]
    uint8_t tileZ; // [esp+18h]
    uint16_t gridX; // edi
    uint16_t gridZ; // [esp+14h]
    int16_t v39; // [esp+1Ch] [ebp-48h]
    uint16_t gridY; // ebp
    CollisionFootprint3D pBox; // [esp+20h] [ebp-44h] BYREF

    angle = 0;
    v34 = 0;
    v35 = 0;
    switch (compassDirection)
    {
    case 1:
        v34 = 0;
        v35 = 1;
        angle = 512;
        break;
    case 2:
        v35 = -1;
        angle = 0;
        v34 = 0;
        break;
    case 4:
        v34 = 1;
        angle = 768;
        goto LABEL_6;
    case 8:
        v34 = -1;
        angle = 256;
    LABEL_6:
        v35 = 0;
        break;
    default:
        break;
    }
    worldX = (worldX & 0xFFC00000) + 0x200000;
    worldY = (worldY & 0xFFC00000) + 0x200000;
    v6 = g_VehicleEntryPool[vehicleId].physics_state.pSpriteInfo;
    h = v6->h;
    w = v6->w;
    if (h <= w)
        h = w;
    radius = h >> 1;
    centerX = worldX >> 16;
    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        bounds = Player_GetViewBoundsPtr(playerId);
        if ((centerX - radius < bounds->min_x
                ? radius + centerX > bounds->min_x
                : bounds->max_x > centerX - radius)
            && ((worldY >> 16) - radius < bounds->min_y
                ? radius + (worldY >> 16) > bounds->min_y
                : bounds->max_y > (worldY >> 16) - radius))
            goto blocked;
    }
    v22 = Collision_BuildBoundingMatrix(
        worldX,
        worldY,
        worldZ - g_VehicleEntryPool[vehicleId].ground_elevation_baseline,
        g_VehicleEntryPool[vehicleId].chassis_half_width + 4,
        g_VehicleEntryPool[vehicleId].chassis_half_length + 4,
        angle,
        g_VehicleEntryPool[vehicleId].collision_filter_flags,
        &pBox);
    if (Collision_QueryBroadPhaseGrid3x3(worldX, worldY, v22) == -1)
    {
        if (g_VehicleEntryPool[vehicleId].status != VEHICLE_STATUS_UNASSIGNED)
        {
            Collision_UnregisterObjectFromGrid(&g_VehicleEntryPool[vehicleId], &g_VehicleEntryPool[vehicleId].physics_state);
            v23 = Pedestrian_GetFromId(g_VehicleEntryPool[vehicleId].currentDriverEntityHandle);
            v23->attachmentType = 0;
            if (v23->activeState)
                Ped_DeactivatePoolEntry(v23->entity_id);
        }
        else if (g_VehicleEntryPool[vehicleId].currentDriverEntityHandle == -1)
        {
            driverId = vehicleId + 200;
            v24 = Pedestrian_GetFromId(driverId);
            if (v24->activeState > PED_STATE_INACTIVE && v24->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                Collision_UnregisterObjectFromGrid(v24, &v24->physics);
            g_VehicleEntryPool[vehicleId].currentDriverEntityHandle = driverId;
            Trigger_CancelRoadblockPursuit(v24->entity_id);
            if (!g_VehicleEntryPool[vehicleId].scriptSpawned)
                g_VehicleEntryPool[vehicleId].scriptSpawned = 1;
        }
        else if (g_VehicleEntryPool[vehicleId].car_vtype == V_MOTORCYCLE || Vehicle_GetIsConvertible(vehicleId) == 1)
        {
            v26 = Pedestrian_GetFromId(g_VehicleEntryPool[vehicleId].currentDriverEntityHandle);
            if (v26->healthPercent > 0)
                Collision_UnregisterObjectFromGrid(v26, &v26->physics);
            Trigger_CancelRoadblockPursuit(v26->entity_id);
        }
        g_VehicleEntryPool[vehicleId].scriptObjectType = -1;
        g_VehicleEntryPool[vehicleId].binned_heading_axis = compassDirection;
        g_VehicleEntryPool[vehicleId].physics_state.worldX = worldX;
        g_VehicleEntryPool[vehicleId].physics_state.worldY = worldY;
        g_VehicleEntryPool[vehicleId].steering_correction_rate = 0;
        g_VehicleEntryPool[vehicleId].is_auto_aligning = 0;
        g_VehicleEntryPool[vehicleId].physics_state.worldZ = worldZ;
        g_VehicleEntryPool[vehicleId].physics_state.groundZ = worldZ - g_VehicleEntryPool[vehicleId].ground_elevation_baseline;
        g_VehicleEntryPool[vehicleId].physics_state.angle = angle;
        g_VehicleEntryPool[vehicleId].front_wheel_angle = angle;
        g_VehicleEntryPool[vehicleId].front_axle_pos_x = worldX - g_SineTable[angle] * (int16_t)(g_VehicleEntryPool[vehicleId].wheelbase_total_length >> 1);
        g_VehicleEntryPool[vehicleId].front_axle_pos_y = worldY - g_SineTable[angle + 256] * (int16_t)(g_VehicleEntryPool[vehicleId].wheelbase_total_length >> 1);
        g_VehicleEntryPool[vehicleId].rear_axle_pos_x = worldX + g_SineTable[angle] * (int16_t)(g_VehicleEntryPool[vehicleId].wheelbase_total_length >> 1);
        g_VehicleEntryPool[vehicleId].rear_axle_pos_y = worldY + g_SineTable[angle + 256] * (int16_t)(g_VehicleEntryPool[vehicleId].wheelbase_total_length >> 1);
        g_VehicleEntryPool[vehicleId].status = VEHICLE_STATUS_INITIALIZED;
        g_VehicleEntryPool[vehicleId].hasCollision = 1;
        g_VehicleEntryPool[vehicleId].driverAIClass = VEHICLE_CONTROL_DIRECT;
        g_VehicleEntryPool[vehicleId].skidmark_distance_counter = 0;
        g_VehicleEntryPool[vehicleId].doors_locked = 0;
        g_VehicleEntryPool[vehicleId].is_law_enforcement_lockable = 0;
        Vehicle_ResetState(Vehicle_GetFromId(vehicleId));
        v31 = Pedestrian_GetFromId(g_VehicleEntryPool[vehicleId].currentDriverEntityHandle);
        v31->healthPercent = 100;
        v31->activeState = PED_STATE_INACTIVE;
        v31->targetVehicleHandle = vehicleId;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_VEHICLE,
            vehicleId,
            &g_VehicleEntryPool[vehicleId],
            &g_VehicleEntryPool[vehicleId].physics_state,
            g_VehicleEntryPool[vehicleId].physics_state.worldX,
            g_VehicleEntryPool[vehicleId].physics_state.worldY);
        if (g_VehicleEntryPool[vehicleId].car_vtype == V_MOTORCYCLE || Vehicle_GetIsConvertible(vehicleId) == 1)
            Driver_SpawnForVehicle(&g_VehicleEntryPool[vehicleId]);
        else if (g_VehicleEntryPool[vehicleId].car_vtype == V_CAR)
            Vehicle_AssignNextAmbientColor(vehicleId);
        Collision_BuildBoundingMatrix(
            worldX,
            worldY,
            worldZ - g_VehicleEntryPool[vehicleId].ground_elevation_baseline,
            g_VehicleEntryPool[vehicleId].chassis_half_width,
            g_VehicleEntryPool[vehicleId].chassis_half_length,
            angle,
            g_VehicleEntryPool[vehicleId].collision_filter_flags,
            &g_VehicleEntryPool[vehicleId].collision_footprint);
        Vehicle_SyncTransformAndMatrix(&g_VehicleEntryPool[vehicleId]);
        Vehicle_InitializeAxlePositions(&g_VehicleEntryPool[vehicleId]);
        g_VehicleEntryPool[vehicleId].external_impulse_state = 0;
        g_VehicleEntryPool[vehicleId].impulse_magnitude_x = 0.0;
        g_VehicleEntryPool[vehicleId].impulse_magnitude_y = 0.0;
        Vehicle_UpdateGroundAlignment(&g_VehicleEntryPool[vehicleId]);
        Vehicle_CommitCachedPosition(&g_VehicleEntryPool[vehicleId]);
        g_VehicleEntryPool[vehicleId].traffic_light_state = -1;
        tileX = g_VehicleEntryPool[vehicleId].physics_state.worldX >> 22;
        v39 = 0;
        tileY = g_VehicleEntryPool[vehicleId].physics_state.worldY >> 22;
        tileZ = g_VehicleEntryPool[vehicleId].physics_state.worldZ >> 22;
        do
        {
            if (!tileX)
                break;
            gridX = tileX;
            if (gridX >= 256)
                break;
            if (!tileY)
                break;
            gridY = tileY;
            if (gridY >= 256)
                break;
            gridZ = tileZ;
            if ((g_WorldGridTileMapArray[gridZ][gridY][gridX] & 0xF) == 0)
                break;
            if (Map_QueryTileAttributes(2, gridX, gridY, gridZ))
                g_VehicleEntryPool[vehicleId].traffic_light_state = Traffic_QueryJunctionSystemState(0x3Au, tileX, tileY);
            ++v39;
            tileX += v34;
            tileY += v35;
        } while (v39 < 10);
        return 1;
    }
blocked:
    return 0;
}

//----- (0045BFF0) --------------------------------------------------------
int16_t Traffic_GetRoadDirectionFromAngle(int16_t angle)
{
    if (angle >= 896 || angle <= 127)
        return 2;
    if (angle >= 128 && angle <= 383)
        return 8;
    if (angle < 384 || angle > 639)
        return 4;
    return 1;
}

//----- (0045C760) --------------------------------------------------------
bool Traffic_Verify3x3RoadClearance(int tileX, int tileY, int tileZ)
{
    int v3; // ecx

    v3 = tileX + ((tileY + (tileZ << 8)) << 8);
    return (g_WorldGridTileMapArray[0][0][v3 + 1] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[-1][255][v3 + 255] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[0][1][v3] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[-1][255][v3] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[-1][254][v3 + 255] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[0][0][v3 + 255] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[-1][255][v3 + 1] & 0x70) == 0x20
        && (g_WorldGridTileMapArray[0][1][v3 + 1] & 0x70) == 0x20;
}

//----- (0045C620) --------------------------------------------------------
bool Traffic_ProbeSouthEdge(MapRect* pRect, int16_t vehiclePoolIdx, int16_t desiredHeading, int16_t playerViewHeading)
{
    int32_t worldY;
    int32_t worldZ;
    int32_t worldX;
    uint8_t tileFlags;

    if (playerViewHeading == desiredHeading)
        return false;
    worldX = (pRect->min_x + 64) << 16;
    worldY = (pRect->min_y - 64) << 16;
    do
    {
        if (worldX <= 0 || worldY <= 0 || (int32_t)(worldX & 0xFFC00000) >= 1069547520 || (int32_t)(worldY & 0xFFC00000) >= 1069547520)
            break;
        worldZ = Map_GetTerrainHeightAt(worldX, worldY, 0x10000);
        if (worldZ < 0)
            worldZ = 0x10000;
        tileFlags = g_WorldGridTileMapArray[worldZ >> 22][worldY >> 22][worldX >> 22];
        if ((tileFlags & 0x70) == 0x20
            && ((desiredHeading == 2 && (tileFlags & 2) != 0)
                || (desiredHeading == 1 && (tileFlags & 1) != 0))
            && (tileFlags & 0xC) == 0
            && (g_VehicleEntryPool[vehiclePoolIdx].physics_state.pSpriteInfo->h <= 0x40u
                || Traffic_Verify3x3RoadClearance(worldX >> 22, worldY >> 22, worldZ >> 22))
            && Traffic_InitializeVehicleOnTile(vehiclePoolIdx, worldX, worldY, worldZ, desiredHeading))
        {
            return true;
        }
        worldX += 0x400000;
    } while ((pRect->max_x - 64) << 16 > worldX);
    return false;
}

//----- (0045C7E0) --------------------------------------------------------
bool Traffic_ProbeNorthEdge(MapRect* pRect, int16_t vehiclePoolIdx, int16_t desiredHeading, int16_t playerViewHeading)
{
    int32_t v5; // esi
    int32_t v6; // ebx
    int32_t TerrainHeightAt; // edi
    uint8_t v8; // al

    if (playerViewHeading == desiredHeading)
        return 0;
    v5 = (pRect->min_x + 64) << 16;
    v6 = (pRect->max_y + 64) << 16;
    while (1)
    {
        if (v5 < 0 || v6 < 0 || (int32_t)(v5 & 0xFFC00000) > 1069547520 || (int32_t)(v6 & 0xFFC00000) > 1069547520)
            break;
        TerrainHeightAt = Map_GetTerrainHeightAt(v5, v6, 0x10000);
        if (TerrainHeightAt < 0)
            TerrainHeightAt = 0x10000;
        v8 = g_WorldGridTileMapArray[0][v6 >> 22][((int32_t)(TerrainHeightAt & 0xFFC0003F) >> 6) + (v5 >> 22)];
        if ((v8 & 0x70) == 0x20
            && (desiredHeading == 2 && (v8 & 2) != 0 || desiredHeading == 1 && (v8 & 1) != 0)
            && (v8 & 0xC) == 0
            && (g_VehicleEntryPool[vehiclePoolIdx].physics_state.pSpriteInfo->h <= 0x40u
                || Traffic_Verify3x3RoadClearance(v5 >> 22, v6 >> 22, TerrainHeightAt >> 22))
            && Traffic_InitializeVehicleOnTile(vehiclePoolIdx, v5, v6, TerrainHeightAt, desiredHeading))
        {
            return 1;
        }
        v5 += 0x400000;
        if ((pRect->max_x - 64) << 16 <= v5)
            break;
    }
    return 0;
}

//----- (0045C920) --------------------------------------------------------
bool Traffic_ProbeWestEdge(MapRect* pRect, int16_t vehiclePoolIdx, int16_t desiredHeading, int16_t playerViewHeading)
{
    int32_t v5; // ebx
    int32_t v6; // esi
    int32_t TerrainHeightAt; // edi
    uint8_t v8; // al

    if (playerViewHeading == desiredHeading)
        return 0;
    v5 = (pRect->min_x - 64) << 16;
    v6 = (pRect->min_y + 64) << 16;
    while (1)
    {
        if (v5 < 0 || v6 < 0 || (int32_t)(v5 & 0xFFC00000) > 1069547520 || (int32_t)(v6 & 0xFFC00000) > 1069547520)
            break;
        TerrainHeightAt = Map_GetTerrainHeightAt(v5, v6, 0x10000);
        if (TerrainHeightAt < 0)
            TerrainHeightAt = 0x10000;
        v8 = g_WorldGridTileMapArray[0][v6 >> 22][((int32_t)(TerrainHeightAt & 0xFFC0003F) >> 6) + (v5 >> 22)];
        if ((v8 & 0x70) == 0x20
            && (desiredHeading == 4 && (v8 & 4) != 0 || desiredHeading == 8 && (v8 & 8) != 0)
            && (v8 & 3) == 0
            && (g_VehicleEntryPool[vehiclePoolIdx].physics_state.pSpriteInfo->h <= 0x40u
                || Traffic_Verify3x3RoadClearance(v5 >> 22, v6 >> 22, TerrainHeightAt >> 22))
            && Traffic_InitializeVehicleOnTile(vehiclePoolIdx, v5, v6, TerrainHeightAt, desiredHeading))
        {
            return 1;
        }
        v6 += 0x400000;
        if ((pRect->max_y - 64) << 16 <= v6)
            break;
    }
    return 0;
}

//----- (0045CA60) --------------------------------------------------------
bool Traffic_ProbeEastEdge(MapRect* pRect, int16_t vehiclePoolIdx, int16_t desiredHeading, int16_t playerViewHeading)
{
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    uint8_t tileFlags;

    if (playerViewHeading == desiredHeading)
        return false;
    worldX = (pRect->max_x + 64) << 16;
    worldY = (pRect->min_y + 64) << 16;
    while (1)
    {
        if (worldX < 0 || worldY < 0 || (int32_t)(worldX & 0xFFC00000) > 1069547520 || (int32_t)(worldY & 0xFFC00000) > 1069547520)
            break;
        worldZ = Map_GetTerrainHeightAt(worldX, worldY, 0x10000);
        if (worldZ < 0)
            worldZ = 0x10000;
        tileFlags = g_WorldGridTileMapArray[worldZ >> 22][worldY >> 22][worldX >> 22];
        if ((tileFlags & 0x70) == 0x20
            && (desiredHeading == 4 && (tileFlags & 4) != 0 || desiredHeading == 8 && (tileFlags & 8) != 0)
            && (tileFlags & 3) == 0
            && (g_VehicleEntryPool[vehiclePoolIdx].physics_state.pSpriteInfo->h <= 0x40u
                || Traffic_Verify3x3RoadClearance(worldX >> 22, worldY >> 22, worldZ >> 22))
            && Traffic_InitializeVehicleOnTile(vehiclePoolIdx, worldX, worldY, worldZ, desiredHeading))
        {
            return true;
        }
        worldY += 0x400000;
        if ((pRect->max_y - 64) << 16 <= worldY)
            break;
    }
    return false;
}

//----- (0045CBA0) --------------------------------------------------------
void Traffic_BatchAllocateEntities(int16_t maxTraffic)
{
    int32_t start;
    int16_t trafficId;
    int16_t modelLookup;

    start = g_NextAvailableTrafficId;
    Audio_SuspendSFX();
    for (trafficId = start; trafficId < maxTraffic + start; )
    {
        modelLookup = g_TrafficProfilePool[100 * World_GetCurrentStyleIdForCity() - 100 + g_TrafficProfileCounter++];
        if (g_TrafficProfileCounter >= 100)
            g_TrafficProfileCounter = 0;
        trafficId++;
        /* Retail 0045CBA0 pushes a fifth argument (0) that the callee never reads. */
        Vehicle_Teardown(Entity_AllocatePoolMemory(0x400000, 0x400000, 0x400000, modelLookup, 0));
    }
    Audio_ResumeSFX();
}

//----- (0045CC30) --------------------------------------------------------
void Traffic_InitializePool()
{
    int16_t temp;
    int32_t base;
    int32_t count;
    int32_t i;
    int16_t* other;
    int16_t* entry;

    for (i = 0; i < 300; i += 100)
        memcpy(&g_TrafficProfilePool[i], &G_TrafficProfileTemplate[i], 200u);
    base = 0;
    entry = g_TrafficProfilePool;
    do
    {
        count = 100;
        do
        {
            other = &g_TrafficProfilePool[base + Math_GetRandomShort() % 100];
            temp = *entry;
            *entry++ = *other;
            *other = temp;
        } while (--count);
        base += 100;
    } while (base < 300);
    g_TrafficProfileIndex = 0;
    g_TrafficProfileCounter = 0;
    memset(g_VehicleSearchStrategy, 0, sizeof(g_VehicleSearchStrategy));
}

/* Inlined into Traffic_Director_ProcessSpawning: probe the screen edge the
 * player is looking toward, ignoring the view-heading mask. */
static __inline bool Traffic_ProbeTowardHeading(MapRect* bounds, int16_t candidate, int16_t heading)
{
    bool spawned;

    switch (heading)
    {
    case 1:
        spawned = Traffic_ProbeSouthEdge(bounds, candidate, 1, -1);
        break;
    case 2:
        spawned = Traffic_ProbeNorthEdge(bounds, candidate, 2, -1);
        break;
    case 4:
        spawned = Traffic_ProbeWestEdge(bounds, candidate, 4, -1);
        break;
    case 8:
        spawned = Traffic_ProbeEastEdge(bounds, candidate, 8, -1);
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 376, heading);
        spawned = false;
        break;
    }
    return spawned;
}

//----- (0045C030) --------------------------------------------------------
void Traffic_Director_ProcessSpawning(int32_t playerId, int32_t currentTrafficDensity)
{
    int32_t wantedLevel;
    int32_t threatTier;
    int16_t candidate;
    MapRect* bounds;
    int16_t rotation;
    int16_t heading;
    int16_t viewHeadingMask;

    wantedLevel = Player_GetWantedLevel(playerId);
    switch (wantedLevel)
    {
    case 1:
        if (currentTrafficDensity >= 6)
            return;
        break;
    case 2:
        if (currentTrafficDensity >= 4)
            return;
        break;
    case 3:
        if (currentTrafficDensity > 2)
            return;
        break;
    case 4:
        if (currentTrafficDensity > 1)
            return;
        break;
    default:
        if (currentTrafficDensity >= 7)
            return;
        break;
    }
    threatTier = Player_GetThreatResponseTier(playerId);
    candidate = Traffic_FindDespawnCandidate();
    if (candidate == -1)
        return;
    g_TrafficProfileIndex = candidate + 1;
    if (++g_VehicleSearchStrategy[playerId] == 5)
        g_VehicleSearchStrategy[playerId] = 0;
    bounds = Player_GetViewBoundsPtr(playerId);
    rotation = Player_GetAttachmentData(playerId)->rotation_heading;
    if (rotation >= 896 || rotation <= 127)
        heading = 2;
    else if (rotation >= 128 && rotation <= 383)
        heading = 8;
    else if (rotation >= 384 && rotation <= 639)
        heading = 1;
    else
        heading = 4;
    viewHeadingMask = threatTier == 0 ? -1 : heading;
    switch (g_VehicleSearchStrategy[playerId])
    {
    case 0:
        if (!Traffic_ProbeSouthEdge(bounds, candidate, 2, viewHeadingMask)
            && !Traffic_ProbeNorthEdge(bounds, candidate, 1, viewHeadingMask)
            && !Traffic_ProbeWestEdge(bounds, candidate, 8, viewHeadingMask)
            && !Traffic_ProbeEastEdge(bounds, candidate, 4, viewHeadingMask)
            && wantedLevel < 4)
        {
            if (Traffic_ProbeTowardHeading(bounds, candidate, heading))
                return;
        }
        break;
    case 1:
        if (!Traffic_ProbeNorthEdge(bounds, candidate, 1, viewHeadingMask)
            && !Traffic_ProbeWestEdge(bounds, candidate, 8, viewHeadingMask)
            && !Traffic_ProbeEastEdge(bounds, candidate, 4, viewHeadingMask))
        {
            if (wantedLevel >= 3 || !Traffic_ProbeTowardHeading(bounds, candidate, heading))
                Traffic_ProbeSouthEdge(bounds, candidate, 2, viewHeadingMask);
        }
        break;
    case 2:
        if (!Traffic_ProbeWestEdge(bounds, candidate, 8, viewHeadingMask)
            && !Traffic_ProbeEastEdge(bounds, candidate, 4, viewHeadingMask))
        {
            if (wantedLevel >= 2 || !Traffic_ProbeTowardHeading(bounds, candidate, heading))
            {
                if (!Traffic_ProbeSouthEdge(bounds, candidate, 2, viewHeadingMask))
                    Traffic_ProbeNorthEdge(bounds, candidate, 1, viewHeadingMask);
            }
        }
        break;
    case 3:
        if (!Traffic_ProbeEastEdge(bounds, candidate, 4, viewHeadingMask)
            && !Traffic_ProbeTowardHeading(bounds, candidate, heading)
            && !Traffic_ProbeSouthEdge(bounds, candidate, 2, viewHeadingMask)
            && !Traffic_ProbeNorthEdge(bounds, candidate, 1, viewHeadingMask))
        {
            Traffic_ProbeWestEdge(bounds, candidate, 8, viewHeadingMask);
        }
        break;
    case 4:
        if (wantedLevel >= 3 || !Traffic_ProbeTowardHeading(bounds, candidate, heading))
        {
            if (!Traffic_ProbeSouthEdge(bounds, candidate, 2, viewHeadingMask)
                && !Traffic_ProbeNorthEdge(bounds, candidate, 1, viewHeadingMask)
                && !Traffic_ProbeWestEdge(bounds, candidate, 8, viewHeadingMask))
            {
                Traffic_ProbeEastEdge(bounds, candidate, 4, viewHeadingMask);
            }
        }
        break;
    }
}