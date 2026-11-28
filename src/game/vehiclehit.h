#ifndef VEHICLEHIT_H
#define VEHICLEHIT_H

#include "compat_stdint.h"
#include "vehicle.h"
#include "collision.h"
#include "traffic.h"

#pragma pack(push, 1)

typedef struct TrackedWallFace
{
	int16_t subGridX;
	int16_t subGridY;
	int16_t wallType;
} TrackedWallFace;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t type;
} BuildingFace;

#pragma pack(pop)

extern int16_t g_BypassHeadingInterpolation;

void Vehicle_UpdateGroundAlignment(VehicleEntityMaster* param_1);
void Vehicle_RouteToHospital(RoadSegment* a1);
void Vehicle_HandleCollisionImpact(int8_t collisionPhase, VehicleEntityMaster* param_2);
int16_t Collision_QueryBroadPhaseGrid3x3(int32_t worldX, int32_t worldY, CollisionFootprint3D* param_3);
void Vehicle_ResolveCollisionImpulse(int8_t collisionPhase, VehicleEntityMaster* pVehicle);
void Collision_UpdateActiveAABB(CollisionFootprint3D* orientedBoundingBox);
int32_t Collision_UpdateFootprintMinZ(CollisionFootprint3D* a1);
int16_t Collision_CheckMapObjectIntersection(CollisionFootprint3D* param_1, int16_t checkPartialWalls);
int16_t Collision_CheckOBBAgainstTilemap(CollisionFootprint3D* pCollision);
int16_t Collision_QueryAllFootprintObstacles(CollisionFootprint3D* param_1, int8_t checkPartialWalls);
int16_t Collision_CheckBuildingBlockIntersection(CollisionFootprint3D* a1);
void Vehicle_ResolveVehicleCollision(VehicleEntityMaster* param_1, VehicleEntityMaster* param_2);
int16_t Collision_CheckCircleVsFootprintBroadphase(
    int32_t circleWorldX,
    int32_t circleWorldY,
    int16_t circleRadius,
    CollisionFootprint3D* param_4);
int16_t Collision_TestWallsWithTileOutput(
    CollisionFootprint3D* pFootprint,
    int16_t checkSlopedWalls,
    int32_t* outTileX,
    FixedUnion* outTileY,
    int32_t* outLayer);
int16_t Collision_TestFootprintAgainstWalls(
    CollisionFootprint3D* pEntityFootprint,
    int16_t checkSpecialFeatures);
int16_t Collision_CheckDynamicEntityIntersections(
    CollisionFootprint3D* pBBox,
    uint8_t collisionPhase,
    VehicleEntityMaster* pVehicle);

#endif