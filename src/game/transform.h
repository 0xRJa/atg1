#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct Vector2D
{
	float x;
	float y;
} Vector2D;

typedef struct TransformNode2D
{
	Vector2D output;
	float rotationAngle;
	Vector2D chassisVelocityOffset;
	float chassisAngularVelocityZ;
	Vector2D origin;
	float mass;
	float momentOfInteria;
	Vector2D local;
	Vector2D physics;
	float physicsRotationAngle;
	Vector2D physicsVelocity;
	float physicsAngularVelocityZ;
} TransformNode2D;


#pragma pack(pop)

void Vehicle_UpdateRotationTransforms(int16_t vehicleId);
void Vehicle_ApplyChassisReboundDecay(TransformNode2D* pTransform);
void Vehicle_ReflectVelocityX(TransformNode2D* pTransform);
void Vehicle_ReflectVelocityY(TransformNode2D* pTransform);
void Tansform_RotateAndTranslate2D(TransformNode2D* pTransform);
void Vehicle_ParkEntity(int16_t vehicleId);
void Vehicle_SetIsSleepingZero(int16_t simIndex);
void Vehicle_UpdatePhysicsTransform(int16_t vehicleId);
uint32_t Map_GetBlockTypeAtXYZ_Wrapped(uint8_t x, uint8_t y, uint8_t z);
Vector2D Vehicle_CalculateOffsetPointVelocity(TransformNode2D node, Vector2D offset);
void Transform_ApplyAngularForceVector(
	TransformNode2D* pTransform,
	uint32_t forceMode,
	Vector2D forceWorld,
	Vector2D push);

void Transform_IntegratePhysics(TransformNode2D* pTransform);

struct VehicleEntityMaster;
void Vehicle_UpdatePhysics(struct VehicleEntityMaster*);
void Vehicle_ResolveImpulseMoments(
    struct VehicleEntityMaster*,
    struct VehicleEntityMaster*,
    Vector2D,
    Vector2D);

#endif
