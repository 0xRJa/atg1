#ifndef PICKUP_H
#define PICKUP_H

#include "compat_stdint.h"

#pragma pack(push, 1)
typedef struct MapObjectEntry
{
	int32_t gridX;
	int32_t gridY;
	int32_t gridZ;
	int32_t instanceHandle;
	int32_t state;
	int32_t objectType;
	int32_t pickupPayload;
} MapObjectEntry;

typedef struct WeaponDefaultBalance
{
	const char* pszWeaponName;
	int32_t defaultAmmoCount;
} WeaponDefaultBalance;

#pragma pack(pop)

void MapObject_SetDestroyedState(int32_t gridX, int32_t gridY);
int32_t MapObject_RemoveAtGrid(int32_t gridX, int32_t gridY);
int32_t MapObject_ExistsAtGrid(int32_t tileX, int32_t tileY);
void Player_CollectMapObjectPickup(int32_t playerId, int32_t worldX, int32_t worldY, int32_t pickupSource);
void MapObject_InitializeTable();

int32_t MapObject_Create(int32_t objectType, int32_t unknownAttr, int32_t worldX, int32_t worldY, int32_t worldZ);

#endif
