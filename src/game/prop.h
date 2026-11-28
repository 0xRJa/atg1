#ifndef PROP_H
#define PROP_H

#include "compat_stdint.h"
#include "renderstate.h"

#pragma pack(push, 1)

typedef struct GlobalObjectEntry GlobalObjectEntry;

typedef struct GlobalObjectEntry
{
	int16_t entityId;
	int16_t currentSpeed;
	int16_t actionTimer;
	int16_t movementAngle;
	int16_t objectType;
	int16_t objectTypeId;
	int16_t spriteOffsetIndex;
	int16_t animTickCount;
	int16_t animFrameIndex;
	int16_t unk_12;
	int16_t ownerHandle;
	int16_t angle;
	int16_t ownerType;
	int16_t jointOffsetX;
	int16_t jointOffsetY;
	int16_t parent_entity_id;
	uint8_t isLinkedToActiveList;
	uint8_t hasAirborneDecoupledFlag;
	GlobalObjectEntry* pNextActiveObject;
	void* pPrevActivePed;
	struct RenderState physics;
} GlobalObjectEntry;

#pragma pack(pop)

void GlobalObj_DestroyInstance(int16_t param_1);
GlobalObjectEntry* Game_GetGlobalObjectById(int16_t globalObjectIndex);
int16_t GlobalObject_IsStrictlyOnScreen(GlobalObjectEntry* param_1);
void Object_SetSpriteOffsetAndUpdateFrame(int16_t objectId, int16_t spiteOffsetIndex);
int16_t GlobalObject_SpawnAttached(int16_t gameEntityId, int16_t ownerType, int16_t localOffsetX, int16_t localOffsetY, int16_t objectTypeId);
int16_t GlobalObject_SpawnAmbientEntity(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t objectTypeId_1, int16_t angle);
void GlobalObject_FreeAllByOwner(int16_t vehicleId);
int16_t Object_SpawnDynamicEventDrop(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t objectTypeId, int16_t angle, int16_t ownerType);
void Object_ApplyExplosionImpulse(int32_t worldX, int32_t worldY, int16_t poolIndex, int16_t blastForce, int16_t blastAngle);
void World_TickGameObjects();
void GlobalObject_UnlinkAndCleanupActiveActor(int16_t poolIndex);
void Projectile_DestroyEntity(int16_t projectileId);
void GlobalObject_DestroyInstance(int16_t poolIndex);
void Vehicle_DestroySubComponents(int16_t vehicleId);
void GlobalObject_SetUnknown0x12To1(int16_t objectId);
void GlobalObject_DestroyInstance(int16_t poolIndex);
void Map_InitializeLevelEntities();
void GlobalObject_SwapHeadWithNext();

#endif