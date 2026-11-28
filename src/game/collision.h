#ifndef COLLISION_H
#define COLLISION_H

#include "compat_stdint.h"
#include "globals.h"

typedef struct VehicleEntityMaster      VehicleEntityMaster;
typedef struct PedEntityStruct          PedEntityStruct;
typedef struct RenderableEntry          RenderableEntry;
typedef struct GlobalObjectEntry        GlobalObjectEntry;
typedef struct ScriptGlobalObjectEntry  ScriptGlobalObjectEntry;
typedef struct PhysicalProjectile       PhysicalProjectile;
typedef struct RenderState              RenderState;

#pragma pack(push, 1)

typedef union GameEntityDataPointer
{
	struct VehicleEntityMaster* pVehicle;
	void* pRaw;
	struct PedEntityStruct* pMasterEntity;
	struct RenderableEntry* pRenderable;
	struct GlobalObjectEntry* pGlobalObj;
	struct ScriptGlobalObjectEntry* pScriptObj;
	struct PhysicalProjectile* pProjectile;
	struct RenderState* pRender;
} GameEntityDataPointer;

typedef struct SpatialGridLinkNode
{
	int8_t entityType;
	int16_t entityId;
	uint8_t unknown0x1;
	union GameEntityDataPointer pEntityStruct;
	struct SpatialGridLinkNode* pNextNode;
} SpatialGridLinkNode;

typedef struct CollisionFootprint3D
{
	int32_t corner_x[5];
	int32_t corner_y[5];
	int32_t corner_z[5];
	int16_t rotation_angle;
	int16_t entity_type_flags;
	int32_t bounding_altitude;
} CollisionFootprint3D;

typedef struct entity_pool_slot
{
	int8_t object_type; //enum EntityPoolObjectType object_type;
	int16_t entity_pool_index;
	uint8_t is_allocated;
	union GameEntityDataPointer pGameObject;
	struct entity_pool_slot* pPrevEntity;
} entity_pool_slot;

#pragma pack(pop)

extern entity_pool_slot* g_WorldGridMap[16384];
extern SpatialGridLinkNode g_CollisionHitBuffer[150];
extern SpatialGridLinkNode* g_SpatialQueryResultNode;

extern float g_Collision_ContactX;
extern float g_Collision_ContactY;

extern float g_ScratchCollisionImpulseX;
extern float g_ScratchCollisionImpulseY;

void Entity_InitializeAllPools();
//CollisionFootprint3D* Collision_BuildBoundingMatrix(int32_t centerX, int32_t centerY, int32_t centerZ, int16_t halfWidth, int16_t halfLength, int16_t angle, int16_t filterFlags, CollisionFootprint3D* pBox);
CollisionFootprint3D* Collision_BuildBoundingMatrix(
	int32_t centerX,
	int32_t centerY,
	int32_t centerZ,
	int16_t halfWidth,
	int16_t halfLength,
	int16_t angle,
	int16_t filterFlags,
	CollisionFootprint3D* pBox);

int16_t Vehicle_CheckSurfaceHazardCollision(int32_t tireWorldX, int32_t tireWorldY, int32_t tireWorldZ);
int16_t Collision_IntersectFootprints(CollisionFootprint3D* pFootprintA, CollisionFootprint3D* pFootprintB);

int16_t Collision_TestNarrowPhase(int8_t objectType, void* pEntity, CollisionFootprint3D* pBBox);

void SpatialGrid_ScanCellEntities(int32_t cellWorldX, int32_t cellWorldY, CollisionFootprint3D* pQueryFootprint, int8_t filterMask, char selfType, int16_t selfId, int16_t broadPhaseRadius, int32_t selfWorldX, int32_t selfWorldY);

SpatialGridLinkNode* SpatialGrid_QueryProximityArea(CollisionFootprint3D* pFootprint, int8_t searchFilterMask, int8_t ignoreObjectType, uint16_t ignoreEntityId);

SpatialGridLinkNode* Map_FindInteractiveObjectAtTile(int32_t worldX, int32_t worldY, int32_t);
void SpatialGrid_ScanCellEntities_ForVehicle(int32_t worldX, int32_t worldY, VehicleEntityMaster* pQueryFootprint, uint8_t classFilter, int16_t selfVehicleId, int32_t originalX, int32_t originalY);

SpatialGridLinkNode* SpatialGrid_QueryProximityArea_ForVehicle(
	VehicleEntityMaster* pVehicle,
	int32_t worldX,
	int32_t worldY,
	uint8_t classFilter,
	int16_t selfVehicleId);

void SpatialGrid_ScanCellEntities_FromSelfId(int32_t cellWorldX, int32_t cellWorldY, CollisionFootprint3D* pBBox, char filterMask, int8_t selfType, int16_t selfId, int16_t broadPhaseRadius, int32_t selfWorldX, int32_t selfWorldY);

SpatialGridLinkNode* SpatialGrid_FindNearestEntity(
	CollisionFootprint3D* pFootprint,
	int8_t objectType,
	int8_t selfType,
	int16_t selfId);

int16_t Collision_TestLineBoxIntersection(CollisionFootprint3D* pBoundingMatrix, int16_t tileX, int16_t tileY, uint32_t searchWorldZ);
void Collision_TestCellEntities(int32_t cellWorldX, int32_t cellWorldY, int32_t targetWorldX, int32_t targetWorldY, int32_t searchWorldZ, int8_t filterType, uint8_t queryFlags, int16_t selfIgnoreHandle);
void SpatialGrid_GatherLinkedObjects(int32_t worldX, int32_t worldY, int16_t entityId);
bool Map_CheckSpawnZoneOcclusion(int32_t worldX, int32_t worldY, int16_t mapObjectType);

SpatialGridLinkNode* Collision_QuerySpatialGridNeighbors(
	int32_t worldX,
	int32_t worldY,
	int32_t worldZ,
	int8_t entityQueryType,
	int16_t selfIgnoreHandle);

SpatialGridLinkNode* Collision_GatherEntitiesInArea(
	int32_t cellWorldX,
	int32_t cellWorldY,
	int32_t searchWorldZ,
	int8_t filterType);

SpatialGridLinkNode* SpatialGrid_Query3x3Neighborhood(int32_t worldX, int32_t worldY, int16_t collisionFilter);

void Grid_ClearRuntimeSectors();
void SetSpatialQueryMutexLockZero();
int16_t Game_GetVehicleCountAtCoordinates(int32_t worldX, int32_t worldY);
void Game_IncrementVehicleCount(int32_t worldX, int32_t worldY);
void Game_DecrementTileVehicleCount(int32_t worldX, int32_t worldY);
int16_t Game_GetSkidmarkCountAtCoordinates(int32_t worldX, int32_t worldY);
void Game_IncrementSkidmarksCount(int32_t worldX, int32_t worldY);
void Map_DecrementTileSkidmarkDensity(int32_t worldX, int32_t worldY);
void SpatialGrid_RegisterObject(
    int8_t objectType,
    int16_t objectInstanceID,
    void* pGlobalObject,
    RenderState* pState,
    int32_t worldX,
    int32_t worldY);
void Collision_UnregisterObjectFromGrid(void* pObject, RenderState* pPhysics);
void World_QuerySpatialSector();
void Traffic_UpdateVehicleNavigation_AI2(VehicleEntityMaster* param_1);

int16_t Math_GetRandomShort();

#endif
