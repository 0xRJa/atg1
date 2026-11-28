#ifndef FX_H
#define FX_H

#include "compat_stdint.h"
#include "renderstate.h"
#include "globals.h"

#pragma pack(push, 1)

typedef struct object_info_struct
{
	Fix32 width;
	Fix32 height;
	Fix32 depth;
	uint16_t spr_num;
	uint16_t weight;
	uint16_t aux;
	//enum OBJECT_INFO_STATUS status : 8;
	uint8_t status;
	uint8_t num_into;
	uint16_t into[];
} object_info_struct;

typedef struct ProjectileControl
{
	int32_t vectorX;
	int32_t vectorY;
	int32_t vectorZ;
	int16_t lifeTimerTicks;
	int16_t homingTargetId;
} ProjectileControl;

typedef struct PhysicalProjectile
{
	struct RenderState physics;
	int16_t animFrameIndex;
	int16_t animFrameDelayClock;
	int16_t ownerPlayerId;
} PhysicalProjectile;
#pragma pack(pop)

extern object_info_struct* g_ObjectInfoTable[256];
extern object_info_struct** g_pObjectInfoTableTrack;

extern object_pos_struct* g_pMapObjectPosArray;

extern int32_t g_StyleObjectCount;
extern int32_t g_MapObjectPosCount;

void FX_SpawnClusterExplosion(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t attackerId);
void Vehicle_SpawnMultipleExplosions(int16_t vehicleId);
void FX_SpawnDirectionalExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t explosionAngle, int32_t attackerId);
void Script_SpawnDirectionalExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId);
void Script_SpawnSingleExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId);
bool Obj_TrySpawnPropOnTileEdge(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t direction, int32_t attackerId);
void FX_CallSpawnClusterExplosion(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t attackerId);
void FX_TickPool();
void FX_InitializePool();
void Weapon_ApplyExplosionBlastRadius(int32_t cellWorldX, int32_t cellWorldY, int32_t searchWorldZ, int32_t playerId);

#endif 
