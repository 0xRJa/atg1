#include "transform.h"
#include "system.h"
#include "vehicle.h"
#include "collision.h"
#include "map.h"
#include "gmath.h"
#include "player.h"
#include <math.h>
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Vehicle_CalculateOffsetPointVelocity */
#include <stddef.h> /* TU-state: unused include; enables Vehicle_CalculateOffsetPointVelocity byte-exact */

/* Private vector operations are defined before their callers. */

static __inline Vector2D Vector2D_RotateByBasis(Vector2D basis, Vector2D v)
{
    Vector2D r;
    r.x = basis.x * v.x - basis.y * v.y;
    r.y = basis.x * v.y + basis.y * v.x;
    return r;
}

static __inline Vector2D Vector2D_RotateByAngle(Vector2D v, float angle)
{
    Vector2D trig;
    trig.x = cos(angle);
    trig.y = sin(angle);
    return Vector2D_RotateByBasis(trig, v);
}

static __inline Vector2D Vector2D_AddV(Vector2D a, Vector2D b)
{
    Vector2D r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

static __inline Vector2D Vector2D_SubV(Vector2D a, Vector2D b)
{
    Vector2D r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

static __inline Vector2D Vector2D_FromXY(float x, float y)
{
    Vector2D r;
    r.x = x;
    r.y = y;
    return r;
}

static __inline void Vector2D_Copy(Vector2D* dst, const Vector2D* src)
{
    dst->x = src->x;
    dst->y = src->y;
}

static __inline Vector2D Vector2D_Scale(const Vector2D* v, float k)
{
    Vector2D r;
    r.x = v->x * k;
    r.y = v->y * k;
    return r;
}

static __inline Vector2D Vector2D_Add(const Vector2D* a, Vector2D b)
{
    Vector2D r;
    r.x = a->x + b.x;
    r.y = a->y + b.y;
    return r;
}

static __inline Vector2D Vector2D_InverseRotateByBasis(Vector2D basis, Vector2D v)
{
    Vector2D r;
    r.x = basis.x * v.x + basis.y * v.y;
    r.y = basis.x * v.y - basis.y * v.x;
    return r;
}

int32_t g_FrameScratchpadFlags;
float g_FrameTireSlipIntensity;

//----- (0046A480) --------------------------------------------------------
uint32_t Map_GetBlockTypeAtXYZ_Wrapped(uint8_t x, uint8_t y, uint8_t z)
{
    return Map_GetBlockTypeAtXYZ(x, y, z & 0xFF);
}

//----- (0046A4B0) --------------------------------------------------------
void Transform_ApplyAngularForceVector(TransformNode2D* pTransform, uint32_t forceMode, Vector2D forceWorld, Vector2D push)
{
    Vector2D point;
    forceMode &= 0xFF;
    switch (forceMode) {
    case 0:
        point = forceWorld;
        break;
    case 1:
        {
            Vector2D rotated;
            Vector2D translated;
            rotated = Vector2D_RotateByAngle(forceWorld, pTransform->rotationAngle);
            translated = Vector2D_AddV(pTransform->origin, rotated);
            point = translated;
        }
        break;
    default:
        point = pTransform->output;
        break;
    }
    pTransform->physicsVelocity.x = pTransform->physicsVelocity.x + push.x;
    pTransform->physicsVelocity.y = pTransform->physicsVelocity.y + push.y;
    pTransform->physicsAngularVelocityZ =
        ((point.x - pTransform->output.x) * push.y - (point.y - pTransform->output.y) * push.x) +
        pTransform->physicsAngularVelocityZ;
}

//----- (0046A580) --------------------------------------------------------
void Transform_IntegratePhysics(TransformNode2D* pTransform)
{
    Vector2D trig;
    Vector2D point;
    float velocityX;
    float velocityY;
    float angularVelocity;
    float outputX;
    float outputY;
    float angle;
    float rotatedX;

    velocityX = pTransform->chassisVelocityOffset.x + pTransform->physics.x;
    velocityY = pTransform->chassisVelocityOffset.y + pTransform->physics.y;
    angularVelocity = pTransform->chassisAngularVelocityZ + pTransform->physicsRotationAngle;
    pTransform->chassisVelocityOffset.x = velocityX;
    pTransform->chassisVelocityOffset.y = velocityY;
    pTransform->chassisAngularVelocityZ = angularVelocity;

    outputX = pTransform->chassisVelocityOffset.x + pTransform->output.x;
    outputY = pTransform->chassisVelocityOffset.y + pTransform->output.y;
    angle = pTransform->chassisAngularVelocityZ + pTransform->rotationAngle;
    pTransform->output.x = outputX;
    pTransform->output.y = outputY;
    pTransform->rotationAngle = angle;

    trig.x = cos(pTransform->rotationAngle);
    trig.y = sin(pTransform->rotationAngle);
    point.x = -pTransform->local.x;
    point.y = -pTransform->local.y;
    rotatedX = point.x * trig.x - point.y * trig.y + pTransform->output.x;
    point.y = point.x * trig.y + point.y * trig.x + pTransform->output.y;
    point.x = rotatedX;
    pTransform->origin = point;

    pTransform->physics.x = 0.0;
    pTransform->physics.y = 0.0;
    pTransform->physicsAngularVelocityZ = 0.0;
    pTransform->physicsRotationAngle = 0.0;
    pTransform->physicsVelocity.x = 0.0;
    pTransform->physicsVelocity.y = 0.0;
}

//----- (0046A650) --------------------------------------------------------
Vector2D Vehicle_CalculateOffsetPointVelocity(TransformNode2D node, Vector2D offset)
{
    Vector2D delta;
    Vector2D trig;
    Vector2D trig1;
    Vector2D world0;
    Vector2D world1;
    Vector2D rotated;
    Vector2D moved;
    delta = Vector2D_SubV(offset, node.local);
    trig.x = cos(node.rotationAngle);
    trig.y = sin(node.rotationAngle);
    world0 = Vector2D_AddV(node.output, Vector2D_RotateByBasis(trig, delta));
    trig1.x = cos(node.rotationAngle + node.chassisAngularVelocityZ);
    trig1.y = sin(node.rotationAngle + node.chassisAngularVelocityZ);
    rotated = Vector2D_RotateByBasis(trig1, delta);
    moved = Vector2D_AddV(node.output, node.chassisVelocityOffset);
    world1 = Vector2D_AddV(moved, rotated);
    return Vector2D_SubV(world1, world0);
}

//----- (0046A820) --------------------------------------------------------
void Vehicle_UpdateSpriteFrameFromCarData(VehicleEntityMaster* param_1) //100%
{
    struct car_info_struct* pCarStaticData; // edx

    pCarStaticData = param_1->pCarStaticData;
    param_1->transform_node.local.x = (float)pCarStaticData->cx;
    param_1->transform_node.local.y = (float)pCarStaticData->cy;
    param_1->transform_node.momentOfInteria = (float)pCarStaticData->moment;
    param_1->transform_node.mass = pCarStaticData->rbp_mass;
    param_1->thrust = pCarStaticData->g1_thrust;
    param_1->transform_node.chassisVelocityOffset.x = 0.0;
    param_1->transform_node.chassisVelocityOffset.y = 0.0;
    param_1->transform_node.chassisAngularVelocityZ = 0.0;
    param_1->transform_node.origin.x = (param_1->physics_state.worldX >> 16);
    param_1->transform_node.origin.y = (param_1->physics_state.worldY >> 16);
    param_1->transform_node.physics.x = 0.0;
    param_1->transform_node.physics.y = 0.0;
    param_1->transform_node.physicsRotationAngle = 0.0;
    param_1->transform_node.physicsVelocity.x = 0.0;
    param_1->transform_node.physicsVelocity.y = 0.0;
    param_1->transform_node.physicsAngularVelocityZ = 0.0;
    param_1->throttleGearState = 0;
    param_1->residual_impulse_magnitude = 0.0;
}

//----- (0046A740) --------------------------------------------------------
void Vehicle_UpdatePhysicsTransform(int16_t vehicleId) //100%
{
    VehicleEntityMaster* v1; // esi
    VehicleEntityMaster* v2; // edi
    double v3; // st7

    v1 = Vehicle_GetFromId(vehicleId);
    v2 = Vehicle_GetFromId(vehicleId);
    Vehicle_UpdateSpriteFrameFromCarData(v2);
    v3 = -((double)v2->physics_state.angle * g_HeadingToRadianScale);
    v2->transform_node.rotationAngle = v3;
    v2->rotation_radians_orthogonal = v3 + 1.570796326795;
    v1->is_sleeping_flag = 1;
    v1->rear_axle_pos_x = v1->physics_state.worldX
        + (v1->wheelbase_total_length >> 1) * g_SineTable[v1->physics_state.angle];
    v1->rear_axle_pos_y = v1->physics_state.worldY
        + (v1->wheelbase_total_length >> 1) * g_SineTable[v1->physics_state.angle + 256];
}

//----- (0046A800) --------------------------------------------------------
void Vehicle_SetIsSleepingZero(int16_t simIndex)
{
    Vehicle_GetFromId(simIndex)->is_sleeping_flag = 0;
}

//----- (0046A8F0) --------------------------------------------------------
void Vehicle_UpdateRotationTransforms(int16_t vehicleId)
{
    VehicleEntityMaster* v1; // esi
    double v2; // st7

    v1 = Vehicle_GetFromId(vehicleId);
    Vehicle_UpdateSpriteFrameFromCarData(v1);
    v2 = -((double)v1->physics_state.angle * g_HeadingToRadianScale);
    v1->transform_node.rotationAngle = v2;
    v1->rotation_radians_orthogonal = v2 + 1.570796326795;
}

//----- (0046A940) --------------------------------------------------------
void Vehicle_UpdatePhysics(VehicleEntityMaster* pVehicle)
{
    /* Declaration order is significant: MSVC 4.2 tie-breaks in this function
       (operand order, register choice) follow it. */
    Vector2D localVelocity;
    float residual_impulse_magnitude;
    long double driveAxisHeading;
    Vector2D forceWorldX;
    Vector2D frontForce;
    Vector2D trigComponents;
    Vector2D forceWorldY;
    VehicleEntityMaster* pDst;
    int16_t physicsAngle;
    Vector2D localAxleForces;
    float steeringErrorTrig;
    double headingError;
    double steeringErrorAngle;
    int32_t cardinalAngleIndex;
    struct car_info_struct* pCarStaticData;
    float skidIntensity;
    int16_t* p_visualHeadingAngle;
    double orthogonalHeading;

    /* Stores after integration go through a second pointer: retail reloads the
       vehicle fields after each of them, which MSVC only does for a distinct base. */
    pDst = pVehicle;
    pCarStaticData = pVehicle->pCarStaticData;
    g_FrameTireSlipIntensity = 0.0;
    g_FrameScratchpadFlags = 0;
    steeringErrorAngle = pVehicle->transform_node.rotationAngle;
    headingError = pVehicle->rotation_radians_orthogonal
        - (steeringErrorAngle + 1.570796326795);
    if (cos(headingError) < 0.642)
    {
        if (sin(headingError) > 0.0)
            pVehicle->rotation_radians_orthogonal = steeringErrorAngle + 2.443796326795;
        else
            pVehicle->rotation_radians_orthogonal = steeringErrorAngle + 0.697796326795;
    }
    pVehicle->lateralDirection.x = cos(pVehicle->rotation_radians_orthogonal);
    pVehicle->lateralDirection.y = sin(pVehicle->rotation_radians_orthogonal);
    forceWorldX.x = 0.0;
    forceWorldX.y = pCarStaticData->steering_wheel_offset;
    trigComponents = pVehicle->lateralDirection;
    if (!pVehicle->airborne_frame_counter)
    {
        if (pVehicle->isFootbrakePressed)
        {
            forceWorldY = Vector2D_FromXY(
                pCarStaticData->footbrake_friction * pCarStaticData->front_brake_bias + pCarStaticData->tyre_adhesion_x,
                pCarStaticData->tyre_adhesion_y);
        }
        else
        {
            forceWorldY.x = pCarStaticData->tyre_adhesion_x;
            forceWorldY.y = pCarStaticData->tyre_adhesion_y;
        }
        localVelocity = Vector2D_InverseRotateByBasis(trigComponents, Vehicle_CalculateOffsetPointVelocity(pVehicle->transform_node, forceWorldX));
        frontForce.y = -(forceWorldY.y * localVelocity.y);
        g_FrameTireSlipIntensity = g_FrameTireSlipIntensity + frontForce.y;
        frontForce.x = -(forceWorldY.x * localVelocity.x);
        Transform_ApplyAngularForceVector(
            &pVehicle->transform_node,
            1u,
            forceWorldX,
            Vector2D_RotateByBasis(trigComponents, frontForce));
    }
    driveAxisHeading = pVehicle->transform_node.rotationAngle + 1.570796326795;
    LODWORD(forceWorldY.x) = 0;
    forceWorldY.y = pCarStaticData->drive_wheel_offset;
    trigComponents.x = cos(driveAxisHeading);
    trigComponents.y = sin(driveAxisHeading);
    switch (pVehicle->model_id)
    {
    case 9:
        forceWorldX.x = 3.0;
        localAxleForces.x = 3.0;
        break;
    default:
        forceWorldX.x = 1.5;
        localAxleForces.x = 0.60000002;
        break;
    }
    if (!pVehicle->airborne_frame_counter)
    {
        if (pVehicle->isFootbrakePressed)
        {
            if (pVehicle->isHandbrakePressed)
            {
                forceWorldX = Vector2D_FromXY(
                    ((1.0f - pCarStaticData->front_brake_bias) * pCarStaticData->footbrake_friction
                    + pCarStaticData->handbrake_friction
                    + pCarStaticData->tyre_adhesion_x) * forceWorldX.x,
                    pCarStaticData->tyre_adhesion_y * forceWorldX.x);
            }
            else
            {
                forceWorldX = Vector2D_FromXY(
                    ((1.0f - pCarStaticData->front_brake_bias) * pCarStaticData->footbrake_friction
                    + pCarStaticData->tyre_adhesion_x) * forceWorldX.x,
                    pCarStaticData->tyre_adhesion_y * forceWorldX.x);
            }
        }
        else if (pVehicle->isHandbrakePressed)
        {
            forceWorldX = Vector2D_FromXY(
                (pCarStaticData->handbrake_friction + pCarStaticData->tyre_adhesion_x) * forceWorldX.x,
                pCarStaticData->tyre_adhesion_y * localAxleForces.x);
        }
        else
        {
            forceWorldX = Vector2D_FromXY(
                pCarStaticData->tyre_adhesion_x * forceWorldX.x,
                pCarStaticData->tyre_adhesion_y * forceWorldX.x);
        }
        residual_impulse_magnitude = pVehicle->residual_impulse_magnitude;
        localVelocity = Vector2D_InverseRotateByBasis(trigComponents, Vehicle_CalculateOffsetPointVelocity(pVehicle->transform_node, forceWorldY));
        localAxleForces.x = -(forceWorldX.x * localVelocity.x);
        localAxleForces.y = -(forceWorldX.y * localVelocity.y);
        g_FrameTireSlipIntensity = g_FrameTireSlipIntensity + localAxleForces.y;
        localAxleForces.x = localAxleForces.x + residual_impulse_magnitude;
        Transform_ApplyAngularForceVector(
            &pVehicle->transform_node,
            1u,
            forceWorldY,
            Vector2D_RotateByBasis(trigComponents, localAxleForces));
    }
    pVehicle->transform_node.physics.x = pVehicle->transform_node.physicsVelocity.x / pVehicle->transform_node.mass;
    pVehicle->transform_node.physics.y = pVehicle->transform_node.physicsVelocity.y / pVehicle->transform_node.mass;
    pVehicle->transform_node.physicsRotationAngle = pVehicle->transform_node.physicsAngularVelocityZ
        / pVehicle->transform_node.momentOfInteria;
    Transform_IntegratePhysics(&pVehicle->transform_node);
    if (LODWORD(g_FrameTireSlipIntensity) <= 0x80000000)
        skidIntensity = g_FrameTireSlipIntensity;
    else
        skidIntensity = -g_FrameTireSlipIntensity;
    pDst->tire_skid_intensity = skidIntensity;
    if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
    {
        if (pVehicle->currentDriverEntityHandle > -1 && !Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle))
        {
            orthogonalHeading = pVehicle->rotation_radians_orthogonal;
            steeringErrorAngle = orthogonalHeading - (pVehicle->transform_node.rotationAngle + 1.570796326795);
            steeringErrorTrig = cos(steeringErrorAngle);
            if (steeringErrorTrig > 0.642 || steeringErrorTrig < 0.642)
            {
                steeringErrorTrig = sin(steeringErrorAngle);
                if (steeringErrorTrig >= 0.139)
                    pDst->rotation_radians_orthogonal = orthogonalHeading - 0.139;
                else if (steeringErrorTrig < -0.139)
                    pDst->rotation_radians_orthogonal = orthogonalHeading + 0.139;
                else
                    pDst->rotation_radians_orthogonal = orthogonalHeading;
            }
        }
        if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
        {
            if (pVehicle->currentDriverEntityHandle > -1
                && !Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle)
                && Player_GetThrottleDirectionByPedHandle(pVehicle->currentDriverEntityHandle) != -1
                && pVehicle->currentVelocitySigned > 6
                && (g_WorldGridTileMapArray[pVehicle->physics_state.worldZ >> 22][pVehicle->physics_state.worldY >> 22][pVehicle->physics_state.worldX >> 22]
                    & 0x70) == 0x20)
            {
                physicsAngle = pVehicle->physics_state.angle;
                physicsAngle &= 0xFF;
                if (physicsAngle)
                {
                    if (physicsAngle < 0x20 && physicsAngle > 0)
                    {
                        pDst->rotation_radians_orthogonal = pVehicle->rotation_radians_orthogonal + 0.0278;
                    }
                    else if (physicsAngle > 0xE0 && physicsAngle < 0x100)
                    {
                        pDst->rotation_radians_orthogonal = pVehicle->rotation_radians_orthogonal - 0.0278;
                    }
                }
                else
                {
                    pDst->transform_node.chassisAngularVelocityZ = 0.0;
                    physicsAngle = pVehicle->physics_state.angle;
                    p_visualHeadingAngle = &pVehicle->visualHeadingAngle;
                    *p_visualHeadingAngle &= 0xFF00;
                    cardinalAngleIndex = (physicsAngle >> 8) & 0xFF;
                    switch (cardinalAngleIndex)
                    {
                    case 0:
                        pDst->transform_node.rotationAngle = 0.0;
                        break;
                    case 1:
                        pDst->transform_node.rotationAngle = -1.5707964;
                        break;
                    case 2:
                        pDst->transform_node.rotationAngle = -3.1415927;
                        break;
                    case 3:
                        pDst->transform_node.rotationAngle = -4.712389;
                        break;
                    default:
                        sys_FatalEngineError(ERR_INVALID_CASE, 458, cardinalAngleIndex);
                    }
                    pDst->rotation_radians_orthogonal = pVehicle->transform_node.rotationAngle + 1.570796326795;
                    pDst->transform_node.physicsRotationAngle = 0.0;
                    pDst->transform_node.physics.x = 0.0;
                }
            }
        }
    }
    p_visualHeadingAngle = &pVehicle->visualHeadingAngle;
    pDst->cached_last_pos_x = pVehicle->transform_node.origin.x * 65536.0f;
    pDst->cached_last_pos_y = pVehicle->transform_node.origin.y * 65536.0f;
    pDst->cached_last_pos_z = pVehicle->physics_state.worldZ;
    if (!pVehicle->matrix_sync_flag)
    {
        *p_visualHeadingAngle = (int16_t)(-(pVehicle->transform_node.rotationAngle * g_RadToLUT1024) + 0.5) & 0x3FF;
    }
    else
    {
        *p_visualHeadingAngle = pVehicle->physics_state.angle;
        pDst->transform_node.chassisAngularVelocityZ = 0.0;
    }
    pDst->front_axle_pos_x = pVehicle->cached_last_pos_x
        + pVehicle->chassis_half_length * g_SineTable[*p_visualHeadingAngle];
    pDst->front_axle_pos_y = pVehicle->cached_last_pos_y
        + pVehicle->chassis_half_length * g_SineTable[*p_visualHeadingAngle + 256];
    pDst->rear_axle_pos_x = 2 * pVehicle->cached_last_pos_x - pVehicle->front_axle_pos_x;
    pDst->rear_axle_pos_y = 2 * pVehicle->cached_last_pos_y - pVehicle->front_axle_pos_y;
    if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
        pDst->front_wheel_angle = pVehicle->physics_state.angle;
    Collision_BuildBoundingMatrix(
        pVehicle->cached_last_pos_x,
        pVehicle->cached_last_pos_y,
        pVehicle->cached_last_pos_z,
        pVehicle->chassis_half_width,
        pVehicle->chassis_half_length,
        *p_visualHeadingAngle,
        pVehicle->collision_filter_flags,
        &pVehicle->collision_snapshot);
    if (pVehicle->isHandbrakePressed)
    {
        if (pVehicle->currentVelocitySigned > 2 && pVehicle->throttleGearState == 1)
            pDst->tire_skid_intensity = 21.0;
    }
    Vehicle_UpdateTireTracksAndParticles(pVehicle);
}


//void Vehicle_UpdatePhysics(VehicleEntityMaster* pVehicle)
//{
//    struct car_info_struct* pCarStaticData; // ebp
//    double v2; // st7
//    long double v3; // st7
//    float lateralDirectionCos; // edx
//    bool isGrounded; // zf
//    float lateralDirectionSin; // ecx
//    float frontTireGripY; // eax
//    float rearTireGripY; // ecx
//    Vector2D frontAxleVelocity; // rax
//    double v10; // st7
//    long double v11; // st7
//    float v12; // eax
//    int model_id; // ecx
//    char isHandbrakePressed; // al
//    double rearBrakeFriction; // st7
//    Vector2D v16; // kr00_8
//    double rearHandbrakeGripY; // st7
//    double rearHandbrakeGripX; // st6
//    Vector2D rearAxleVelocity; // rax
//    double rearThrustTotal; // st6
//    double v21; // st7
//    int16_t currentDriverEntityHandle; // ax
//    double v23; // st7
//    uint8_t v25; // c0
//    uint8_t v26; // c3
//    char v28; // c0
//    double adjustedSlideAngle; // st7
//    int16_t v30; // ax
//    int16_t angle; // ax
//    int cardinalAngleIndex; // eax
//    int16_t* p_visualHeadingAngle; // esi
//    TransformNode2D transformNodeCopy; // [esp-50h] [ebp-8Ch] BYREF
//    Vector2D v35; // [esp-8h] [ebp-44h]
//    double slipAngleDelta; // [esp+10h] [ebp-2Ch]
//    Vector2D resultantForce; // [esp+10h] [ebp-2Ch] SPLIT
//    double v38; // [esp+10h] [ebp-2Ch] SPLIT
//    Vector2D forceWorldX; // [esp+18h] [ebp-24h]
//    float cosTrigComponent; // [esp+20h] [ebp-1Ch]
//    float sinTrigComponent; // [esp+24h] [ebp-18h]
//    double rotationAngle; // [esp+28h] [ebp-14h]
//    Vector2D localAxleForces; // [esp+28h] [ebp-14h] SPLIT
//    double steeringErrorAngle; // [esp+28h] [ebp-14h] SPLIT
//    Vector2D forceWorldY; // [esp+30h] [ebp-Ch]
//    double rotation_radians_orthogonal; // [esp+30h] [ebp-Ch] SPLIT
//    float residual_impulse_magnitude; // [esp+38h] [ebp-4h]
//
//    pCarStaticData = pVehicle->pCarStaticData;
//    g_FrameTireSlipIntensity = 0.0;
//    g_FrameScratchpadFlags = 0;
//    rotationAngle = pVehicle->transform_node.rotationAngle;
//    slipAngleDelta = pVehicle->rotation_radians_orthogonal - (rotationAngle + 1.570796326795);
//    if (cos(slipAngleDelta) < 0.642)
//    {
//        if (sin(slipAngleDelta) <= 0.0)
//            v2 = rotationAngle + 0.697796326795;
//        else
//            v2 = rotationAngle + 2.443796326795;
//        pVehicle->rotation_radians_orthogonal = v2;
//    }
//    v3 = cos(pVehicle->rotation_radians_orthogonal);
//    forceWorldX.x = 0.0;
//    pVehicle->lateralDirectionCos = v3;
//    pVehicle->lateralDirectionSin = sin(pVehicle->rotation_radians_orthogonal);
//    lateralDirectionCos = pVehicle->lateralDirectionCos;
//    LODWORD(resultantForce.x) = pCarStaticData->steering_wheel_offset;
//    isGrounded = pVehicle->airborne_frame_counter == 0;
//    lateralDirectionSin = pVehicle->lateralDirectionSin;
//    cosTrigComponent = lateralDirectionCos;
//    forceWorldX.y = (float)SLODWORD(resultantForce.x);
//    sinTrigComponent = lateralDirectionSin;
//    if (isGrounded)
//    {
//        if (pVehicle->isFootbrakePressed)
//        {
//            frontTireGripY = pCarStaticData->tyre_adhesion_y;
//            resultantForce.x = pCarStaticData->footbrake_friction * pCarStaticData->front_brake_bias
//                + pCarStaticData->tyre_adhesion_x;
//            forceWorldY.x = resultantForce.x;
//            forceWorldY.y = frontTireGripY;
//        }
//        else
//        {
//            rearTireGripY = pCarStaticData->tyre_adhesion_y;
//            forceWorldY.x = pCarStaticData->tyre_adhesion_x;
//            forceWorldY.y = rearTireGripY;
//        }
//        v35 = forceWorldX;
//        memcpy(&transformNodeCopy, &pVehicle->transform_node, sizeof(transformNodeCopy));
//
//        frontAxleVelocity = Vehicle_CalculateOffsetPointVelocity(
//            transformNodeCopy.output.x,
//            transformNodeCopy.output.y,
//            transformNodeCopy.rotationAngle,
//            transformNodeCopy.chassisVelocityOffset.x,
//            transformNodeCopy.chassisVelocityOffset.y,
//            transformNodeCopy.chassisAngularVelocityZ,
//            transformNodeCopy.origin.x,
//            transformNodeCopy.origin.y);
//
//        localAxleForces.y = -((frontAxleVelocity.y * cosTrigComponent - frontAxleVelocity.x * sinTrigComponent)
//            * forceWorldY.y);
//        v10 = -((frontAxleVelocity.y * sinTrigComponent + frontAxleVelocity.x * cosTrigComponent) * forceWorldY.x);
//        g_FrameTireSlipIntensity = g_FrameTireSlipIntensity
//            - (frontAxleVelocity.y * cosTrigComponent - frontAxleVelocity.x * sinTrigComponent)
//            * forceWorldY.y;
//        localAxleForces.x = v10;
//        resultantForce.x = v10 * cosTrigComponent - localAxleForces.y * sinTrigComponent;
//        resultantForce.y = localAxleForces.y * cosTrigComponent + localAxleForces.x * sinTrigComponent;
//        Transform_ApplyAngularForceVector(
//            &pVehicle->transform_node,
//            1u,
//            forceWorldX.x,
//            forceWorldX.y,
//            resultantForce.x,
//            resultantForce.y);
//    }
//    v11 = pVehicle->transform_node.rotationAngle + 1.570796326795;
//    LODWORD(v12) = pCarStaticData->drive_wheel_offset;
//    forceWorldY.x = 0.0;
//    resultantForce.x = v12;
//    model_id = pVehicle->model_id;
//    forceWorldY.y = (float)SLODWORD(v12);
//    cosTrigComponent = cos(v11);
//    sinTrigComponent = sin(v11);
//    if (model_id == 9)
//    {
//        forceWorldX.x = 3.0;
//        localAxleForces.x = 3.0;
//    }
//    else
//    {
//        forceWorldX.x = 1.5;
//        localAxleForces.x = 0.60000002;
//    }
//    if (!pVehicle->airborne_frame_counter)
//    {
//        isHandbrakePressed = pVehicle->isHandbrakePressed;
//        if (pVehicle->isFootbrakePressed)
//        {
//            rearBrakeFriction = (1.0 - pCarStaticData->front_brake_bias) * pCarStaticData->footbrake_friction;
//            if (isHandbrakePressed)
//                resultantForce.x = (rearBrakeFriction + pCarStaticData->handbrake_friction + pCarStaticData->tyre_adhesion_x)
//                * forceWorldX.x;
//            else
//                resultantForce.x = (rearBrakeFriction + pCarStaticData->tyre_adhesion_x) * forceWorldX.x;
//            resultantForce.y = pCarStaticData->tyre_adhesion_y * forceWorldX.x;
//            v16 = resultantForce;
//        }
//        else
//        {
//            if (isHandbrakePressed)
//            {
//                rearHandbrakeGripY = pCarStaticData->tyre_adhesion_y * localAxleForces.x;
//                rearHandbrakeGripX = (pCarStaticData->handbrake_friction + pCarStaticData->tyre_adhesion_x) * forceWorldX.x;
//            }
//            else
//            {
//                rearHandbrakeGripX = pCarStaticData->tyre_adhesion_x * forceWorldX.x;
//                rearHandbrakeGripY = pCarStaticData->tyre_adhesion_y * forceWorldX.x;
//            }
//            resultantForce.x = rearHandbrakeGripX;
//            resultantForce.y = rearHandbrakeGripY;
//            v16 = resultantForce;
//        }
//        forceWorldX = v16;
//        residual_impulse_magnitude = pVehicle->residual_impulse_magnitude;
//        v35 = forceWorldY;
//        memcpy(&transformNodeCopy, &pVehicle->transform_node, sizeof(transformNodeCopy));
//
//        rearAxleVelocity = Vehicle_CalculateOffsetPointVelocity(
//            transformNodeCopy.output.x,
//            transformNodeCopy.output.y,
//            transformNodeCopy.rotationAngle,
//            transformNodeCopy.chassisVelocityOffset.x,
//            transformNodeCopy.chassisVelocityOffset.y,
//            transformNodeCopy.chassisAngularVelocityZ,
//            transformNodeCopy.origin.x,
//            transformNodeCopy.origin.y);
//
//        localAxleForces.y = -((rearAxleVelocity.y * cosTrigComponent - rearAxleVelocity.x * sinTrigComponent) * forceWorldX.y);
//        rearThrustTotal = residual_impulse_magnitude
//            - (rearAxleVelocity.y * sinTrigComponent + rearAxleVelocity.x * cosTrigComponent) * forceWorldX.x;
//        localAxleForces.x = rearThrustTotal;
//        g_FrameTireSlipIntensity = g_FrameTireSlipIntensity
//            - (rearAxleVelocity.y * cosTrigComponent - rearAxleVelocity.x * sinTrigComponent)
//            * forceWorldX.y;
//        resultantForce.x = rearThrustTotal * cosTrigComponent - localAxleForces.y * sinTrigComponent;
//        resultantForce.y = localAxleForces.y * cosTrigComponent + localAxleForces.x * sinTrigComponent;
//        Transform_ApplyAngularForceVector(
//            &pVehicle->transform_node,
//            1u,
//            forceWorldY.x,
//            forceWorldY.y,
//            resultantForce.x,
//            resultantForce.y);
//    }
//    pVehicle->transform_node.physics.x = pVehicle->transform_node.physicsVelocity.x / pVehicle->transform_node.mass;
//    v21 = pVehicle->transform_node.physicsVelocity.y / pVehicle->transform_node.mass;
//
//    //LODWORD(v35.y) = &pVehicle->transform_node;
//
//    pVehicle->transform_node.physics.y = v21;
//    pVehicle->transform_node.physicsRotationAngle = pVehicle->transform_node.physicsAngularVelocityZ
//        / pVehicle->transform_node.momentOfInteria;
//
//    //Transform_IntegratePhysics((TransformNode2D*)LODWORD(v35.y));
//    Transform_IntegratePhysics(&pVehicle->transform_node);
//
//    if (LODWORD(g_FrameTireSlipIntensity) > 0x80000000)
//        resultantForce.x = -g_FrameTireSlipIntensity;
//    else
//        resultantForce.x = g_FrameTireSlipIntensity;
//
//    pVehicle->tire_skid_intensity = resultantForce.x;
//    if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
//    {
//        currentDriverEntityHandle = pVehicle->currentDriverEntityHandle;
//        if (currentDriverEntityHandle > -1 && !Player_GetSteeringAxisDirectionByPedHandle(currentDriverEntityHandle))
//        {
//            /* Target heading orthogonal angle (facing angle + 90 degrees) */
//            float targetOrthogonalAngle = pVehicle->transform_node.rotationAngle + 1.570796326795f;
//            float currentOrthogonalAngle = pVehicle->rotation_radians_orthogonal;
//            float steeringErrorAngle = currentOrthogonalAngle - targetOrthogonalAngle;
//
//            /* Check if slide drift angle error exceeds ~50 degrees (cos(50 deg) ≈ 0.642) */
//            float cosError = cosf(steeringErrorAngle);
//            if (cosError < 0.6427876f)
//            {
//                float sinError = sinf(steeringErrorAngle);
//                float adjustedSlideAngle = currentOrthogonalAngle;
//
//                if (sinError < 0.0f)
//                {
//                    /* If sliding left past the -8 degree deadband threshold (-0.139 rad) */
//                    if (sinError < -0.139f)
//                    {
//                        adjustedSlideAngle = currentOrthogonalAngle + 0.139f;
//                    }
//                }
//                else
//                {
//                    /* Sliding right: apply immediate counter-steering correction */
//                    adjustedSlideAngle = currentOrthogonalAngle - 0.139f;
//                }
//
//                pVehicle->rotation_radians_orthogonal = adjustedSlideAngle;
//            }
//        }
//        //currentDriverEntityHandle = pVehicle->currentDriverEntityHandle;
//        //if (currentDriverEntityHandle > -1 && !Player_GetSteeringAxisDirectionByPedHandle(currentDriverEntityHandle))
//        //{
//        //    v23 = pVehicle->transform_node.rotationAngle + 1.570796326795;
//        //    rotation_radians_orthogonal = pVehicle->rotation_radians_orthogonal;
//        //    steeringErrorAngle = rotation_radians_orthogonal - v23;
//        //    v38 = cos(steeringErrorAngle);
//        //    // TODO:
//        //    //        * REVERSE ENGINEERING NOTE:
//        //    //        * The original assembly evaluated `!(v25 | v26)` which checked x87 FPU Condition
//        //    //        * Codes C0 and C3 after computing the cosine. This represents an optimized
//        //    //        * macro boundary check. Safely falls back to checking if the steering drift
//        //    //        * error exceeds roughly 50 degrees (cos(50 deg) ≈ 0.642).
//        //    if (!(v25 | v26) || v38 < 0.642)        // TODO: if ( v38 < 0.642 )
//        //    {
//
//        //        //          * REVERSE ENGINEERING NOTE:
//        //        //          * IDA Variable 'v28' is mapped to the FPU C0 condition code following an FTST.
//        //        //          * This evaluates directly to checking if the sine of the angle is negative.
//        //        v38 = sin(steeringErrorAngle);
//        //        if (v28)                              // // TODO: if ( v38 < 0.0 )
//        //        {
//        //            adjustedSlideAngle = rotation_radians_orthogonal;
//        //            if (v38 < -0.139)
//        //                adjustedSlideAngle = rotation_radians_orthogonal + 0.139;
//        //        }
//        //        else
//        //        {
//        //            adjustedSlideAngle = rotation_radians_orthogonal - 0.139;
//        //        }
//        //        pVehicle->rotation_radians_orthogonal = adjustedSlideAngle;
//        //    }
//        //}
//        if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
//        {
//            v30 = pVehicle->currentDriverEntityHandle;
//            if (v30 > -1
//                && !Player_GetSteeringAxisDirectionByPedHandle(v30)
//                && Player_GetThrottleDirectionByPedHandle(pVehicle->currentDriverEntityHandle) != -1
//                && pVehicle->currentVelocitySigned > 6
//                && (g_WorldGridTileMapArray[0][pVehicle->physics_state.worldY >> 22][((int)(pVehicle->physics_state.worldZ
//                    & 0xFFC0003F) >> 6)
//                    + (pVehicle->physics_state.worldX >> 22)]
//                    & 0x70) == 0x20)
//            {
//                if ((uint8_t)pVehicle->physics_state.angle)
//                {
//                    if ((uint8_t)pVehicle->physics_state.angle < 0x20u
//                        && (pVehicle->physics_state.angle, (uint8_t)pVehicle->physics_state.angle))
//                    {
//                        pVehicle->rotation_radians_orthogonal = pVehicle->rotation_radians_orthogonal + 0.0278;
//                    }
//                    else if ((uint8_t)pVehicle->physics_state.angle > 0xE0u)
//                    {
//                        pVehicle->physics_state.angle;
//                        pVehicle->rotation_radians_orthogonal = pVehicle->rotation_radians_orthogonal - 0.0278;
//                    }
//                }
//                else
//                {
//                    pVehicle->transform_node.chassisAngularVelocityZ = 0.0;
//                    angle = pVehicle->physics_state.angle;
//                    LOBYTE(pVehicle->visualHeadingAngle) = 0;
//                    cardinalAngleIndex = HIBYTE(angle);
//                    switch (cardinalAngleIndex)
//                    {
//                    case 0:
//                        pVehicle->transform_node.rotationAngle = 0.0;
//                        break;
//                    case 1:
//                        pVehicle->transform_node.rotationAngle = -1.5707964;
//                        break;
//                    case 2:
//                        pVehicle->transform_node.rotationAngle = -3.1415927;
//                        break;
//                    case 3:
//                        pVehicle->transform_node.rotationAngle = -4.712389;
//                        break;
//                    default:
//                        sys_FatalEngineError(ERR_INVALID_CASE, 458, cardinalAngleIndex);
//                    }
//                    pVehicle->rotation_radians_orthogonal = pVehicle->transform_node.rotationAngle + 1.570796326795;
//                    pVehicle->transform_node.physicsRotationAngle = 0.0;
//                    pVehicle->transform_node.physics.x = 0.0;
//                }
//            }
//        }
//    }
//    pVehicle->cached_last_pos_x = (int64_t)(pVehicle->transform_node.origin.x * 65536.0);
//    p_visualHeadingAngle = &pVehicle->visualHeadingAngle;
//    pVehicle->cached_last_pos_y = (int64_t)(pVehicle->transform_node.origin.y * 65536.0);
//    pVehicle->cached_last_pos_z = pVehicle->physics_state.worldZ;
//    if (pVehicle->matrix_sync_flag)
//    {
//        *p_visualHeadingAngle = pVehicle->physics_state.angle;
//        pVehicle->transform_node.chassisAngularVelocityZ = 0.0;
//    }
//    else
//    {
//        *p_visualHeadingAngle = (int64_t)(0.5 - pVehicle->transform_node.rotationAngle * g_RadToLUT1024) & 0x3FF;
//    }
//    pVehicle->front_axle_pos_x = pVehicle->cached_last_pos_x
//        + pVehicle->chassis_half_length * g_SineTable[*p_visualHeadingAngle];
//    pVehicle->front_axle_pos_y = pVehicle->cached_last_pos_y
//        + pVehicle->chassis_half_length * g_SineTable[*p_visualHeadingAngle + 256];
//    pVehicle->rear_axle_pos_x = 2 * pVehicle->cached_last_pos_x - pVehicle->front_axle_pos_x;
//    pVehicle->rear_axle_pos_y = 2 * pVehicle->cached_last_pos_y - pVehicle->front_axle_pos_y;
//    if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
//        pVehicle->front_wheel_angle = pVehicle->physics_state.angle;
//    Collision_BuildBoundingMatrix(
//        pVehicle->cached_last_pos_x,
//        pVehicle->cached_last_pos_y,
//        pVehicle->cached_last_pos_z,
//        pVehicle->chassis_half_width,
//        pVehicle->chassis_half_length,
//        *p_visualHeadingAngle,
//        pVehicle->collision_filter_flags,
//        &pVehicle->collision_snapshot);
//    if (pVehicle->isHandbrakePressed)
//    {
//        if (pVehicle->currentVelocitySigned > 2 && pVehicle->throttleGearState == 1)
//            pVehicle->tire_skid_intensity = 21.0;
//    }
//    Vehicle_UpdateTireTracksAndParticles(pVehicle);
//}
// 46ADF8: variable 'v25' is possibly undefined
// 46ADF8: variable 'v26' is possibly undefined
// 46AE23: variable 'v28' is possibly undefined

//----- (0046B140) --------------------------------------------------------
void Vehicle_ApplyChassisReboundDecay(TransformNode2D* pTransform) //100%
{
    float chassisVelocityOffsetX;
    float chassisVelocityOffsetY;

    // Decay & reflect X
    chassisVelocityOffsetX = pTransform->chassisVelocityOffset.x;

    if (fabs(chassisVelocityOffsetX) < 1.0)
        pTransform->chassisVelocityOffset.x = 0.0;
    else
        pTransform->chassisVelocityOffset.x = chassisVelocityOffsetX * 0.625;

    pTransform->chassisVelocityOffset.x = -pTransform->chassisVelocityOffset.x;

    // Decay & reflect Y
    chassisVelocityOffsetY = pTransform->chassisVelocityOffset.y;

    if (fabs(chassisVelocityOffsetY) < 1.0)
        pTransform->chassisVelocityOffset.y = 0.0;
    else
        pTransform->chassisVelocityOffset.y = chassisVelocityOffsetY * 0.625;

    pTransform->chassisVelocityOffset.y = -pTransform->chassisVelocityOffset.y;
}

//----- (0046B1C0) --------------------------------------------------------
void Vehicle_ReflectVelocityX(TransformNode2D* pTransform) //100%
{
    float chassisVelocityOffsetX; // [esp+0h] [ebp-8h]

    chassisVelocityOffsetX = pTransform->chassisVelocityOffset.x;

    if (fabs(chassisVelocityOffsetX) < 1.0)
        pTransform->chassisVelocityOffset.x = 0.0;
    else
        pTransform->chassisVelocityOffset.x = chassisVelocityOffsetX * 0.625;

    pTransform->chassisVelocityOffset.x = -pTransform->chassisVelocityOffset.x;
}

//----- (0046B200) --------------------------------------------------------
void Vehicle_ReflectVelocityY(TransformNode2D* pTransform) //100%
{
    float chassisVelocityOffsetY; // [esp+0h] [ebp-8h]

    chassisVelocityOffsetY = pTransform->chassisVelocityOffset.y;

    if (fabs(chassisVelocityOffsetY) < 1.0)
        pTransform->chassisVelocityOffset.y = 0.0;
    else
        pTransform->chassisVelocityOffset.y = chassisVelocityOffsetY * 0.625;

    pTransform->chassisVelocityOffset.y = -pTransform->chassisVelocityOffset.y;
}

//----- (0046B240) --------------------------------------------------------
void Tansform_RotateAndTranslate2D(TransformNode2D *pTransform)
{
    float rotatedX;
    Vector2D trig;
    Vector2D point;

    /* Vector locals preserve the original float stores and final pair copy. */
    trig.x = cos(pTransform->rotationAngle);
    trig.y = sin(pTransform->rotationAngle);
    point.x = -(-pTransform->local.x);
    point.y = -(-pTransform->local.y);

    rotatedX = point.x * trig.x - point.y * trig.y + pTransform->origin.x;
    point.y = point.x * trig.y + point.y * trig.x + pTransform->origin.y;
    point.x = rotatedX;
    pTransform->output = point;
}

//----- (0046B2C0) --------------------------------------------------------
void Vehicle_ResolveImpulseMoments(
    VehicleEntityMaster* a1,
    VehicleEntityMaster* a2,
    Vector2D contactWorld,
    Vector2D impulseWorld)
{
    VehicleEntityMaster* pTarget;
    Vector2D impulse;
    Vector2D contact;
    Vector2D scaledImpulse;
    Vector2D adjustedImpulse;

    pTarget = a2;
    impulse = impulseWorld;
    contact = contactWorld;
    scaledImpulse = Vector2D_Scale(&a1->transform_node.physicsVelocity, 0.5f);
    adjustedImpulse = Vector2D_Add(&scaledImpulse, impulse);
    pTarget->impulse_offset_x = contact.x;
    pTarget->impulse_offset_y = contact.y;
    Vector2D_Copy((Vector2D*)&pTarget->impulse_magnitude_x, &adjustedImpulse);
    if (!a2->external_impulse_state)
        a2->external_impulse_state = 1;
}

//----- (0046B340) --------------------------------------------------------
void Vehicle_ParkEntity(int16_t vehicleId)
{
    VehicleEntityMaster* pVehicle;
    int16_t resolvedVehicleId;
    VehicleEntityMaster* pParkedVehicle;
    VehicleEntityMaster* pTransformVehicle;

    pVehicle = Vehicle_GetFromId(vehicleId);
    resolvedVehicleId = pVehicle->vehicle_id;

    pParkedVehicle = Vehicle_GetFromId(resolvedVehicleId);
    pTransformVehicle = Vehicle_GetFromId(resolvedVehicleId);

    Vehicle_UpdateSpriteFrameFromCarData(pTransformVehicle);

    pTransformVehicle->transform_node.rotationAngle =
        -((double)pTransformVehicle->physics_state.angle * g_HeadingToRadianScale);
    pTransformVehicle->rotation_radians_orthogonal =
        pTransformVehicle->transform_node.rotationAngle + 1.570796326795;
    pParkedVehicle->is_sleeping_flag = 1;

    pParkedVehicle->rear_axle_pos_x = pParkedVehicle->physics_state.worldX
        + (pParkedVehicle->wheelbase_total_length >> 1)
        * g_SineTable[pParkedVehicle->physics_state.angle];

    pParkedVehicle->rear_axle_pos_y = pParkedVehicle->physics_state.worldY
        + (pParkedVehicle->wheelbase_total_length >> 1)
        * g_SineTable[pParkedVehicle->physics_state.angle + 256];

    pVehicle->rotation_radians_orthogonal = (Math_GetRandomShort() <= 0x3FFF) ?
        pVehicle->transform_node.rotationAngle + 0.697796326795 :
        pVehicle->transform_node.rotationAngle + 2.443796326795;
}
