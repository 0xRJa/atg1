#ifndef NAV_H
#define NAV_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct nav_data_struct
{
	uint8_t x;
	uint8_t y;
	uint8_t w;
	uint8_t h;
	uint8_t sam;
	char name[30];
} nav_data_struct;

#pragma pack(pop)

extern nav_data_struct g_NavDataBuffer[40];

void Text_LoadDistrictDirectionPrefixes();
uint8_t Map_CalculateZoneDirectionModifier(uint8_t offsetX, uint8_t offsetY, uint8_t zoneW, uint8_t zoneH);
void Map_QueryZoneAttributesAtCoordinates(uint8_t tileX, uint8_t tileY, uint8_t* outZoneId, uint8_t* outPrefixId);
void Nav_ParseData(nav_data_struct* pNavData, int32_t navDataBytes);
void Nav_LocalizeZoneNames();
int32_t Map_GetLocationNameAtCoordinates(uint8_t tileX, uint8_t tileY, char* pOutBuffer);

#endif