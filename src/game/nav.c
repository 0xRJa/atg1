#include "nav.h"
#include "system.h"
#include "text.h"
#include "language.h"
#include "graphics.h"
#include <stdio.h>
#include <string.h>
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Map_GetLocationNameAtCoordinates */
#include "menu.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */

char* g_UIDirectionNamesTable[9] = { "s", "n", "e", "w", "c", "se", "ne", "sw", "nw" };
char g_IsDirectionNamesLoaded = '\0';

char str_UnknownArea[13] = "unknown area"; // weak

uint8_t g_ZonePrefixTranslationTable[16] = { 0u, 1u, 2u, 5u, 3u, 6u, 7u, 3u, 4u, 8u, 9u, 4u, 5u, 1u, 2u, 5u };

char g_ZonePrefixStrings[10][22];

int g_NavZoneCount;
nav_data_struct* g_pNavDataArray;
nav_data_struct g_NavDataBuffer[40];

//----- (0045D240) --------------------------------------------------------
void Nav_LocalizeZoneNames()
{
    int32_t v0; // ebx
    int32_t v1; // ebp
    int32_t CurrentStyleIdForCity; // [esp+10h] [ebp-10h]
    char Buffer[12]; // [esp+14h] [ebp-Ch] BYREF

    v0 = 0;
    v1 = 0;
    CurrentStyleIdForCity = World_GetCurrentStyleIdForCity();
    while (g_NavZoneCount > v0)
    {
        sprintf(Buffer, "%03darea%03d", CurrentStyleIdForCity, ((nav_data_struct*)((uint8_t*)g_pNavDataArray + v1))->sam);
        strcpy(((nav_data_struct*)((uint8_t*)g_pNavDataArray + v1))->name, GetLanguageTextString(Buffer));
        v1 += sizeof(nav_data_struct);
        ++v0;
    }
}

//----- (0045D2D0) --------------------------------------------------------
void Text_LoadDistrictDirectionPrefixes(void)
{
    int i;
    const char* pLocalizedRaw;

    if (!g_IsDirectionNamesLoaded)
    {
        for (i = 0; i < 9; i++)
        {
            pLocalizedRaw = GetLanguageTextString(g_UIDirectionNamesTable[i]);

            // 0x14 = 20 characters max (leaving room for ' ' and '\0' in the 22-byte buffer)
            if (strlen(pLocalizedRaw) > 20)
            {
                sys_FatalEngineError(ERR_TEXT_TOO_LONG, 143, pLocalizedRaw);
            }

            // Note: Direction strings fill g_ZonePrefixStrings starting at index 1 (1 to 9)
            sprintf(g_ZonePrefixStrings[i + 1], "%s ", pLocalizedRaw);
        }

        g_IsDirectionNamesLoaded = 1;
    }
}

//----- (0045D350) --------------------------------------------------------
void Nav_ParseData(nav_data_struct* pNavData, int navDataBytes)
{
    g_pNavDataArray = pNavData;
    g_NavZoneCount = navDataBytes / 0x23;
}

//----- (0045D370) --------------------------------------------------------
int Map_GetLocationNameAtCoordinates(uint8_t tileX, uint8_t tileY, char* pOutBuffer)
{
    int v3; // esi
    int CurrentStyleIdForCity; // eax
    nav_data_struct* v5; // edi
    int v7; // ebx

    v3 = 0;
    CurrentStyleIdForCity = World_GetCurrentStyleIdForCity();
    if (g_NavZoneCount <= 0)
    {
    LABEL_12:
        strcpy(pOutBuffer, str_UnknownArea);
        return -1;
    }
    else
    {
        v5 = g_pNavDataArray;
        while (tileX < v5->x
            || tileY < v5->y
            || v5->x + v5->w <= tileX
            || v5->y + v5->h <= tileY
            || CurrentStyleIdForCity == 1 && v5->sam == 1
            || CurrentStyleIdForCity == 3 && v5->sam == 11)
        {
            ++v5;
            if (g_NavZoneCount <= ++v3)
                goto LABEL_12;
        }
        v7 = g_ZonePrefixTranslationTable[Map_CalculateZoneDirectionModifier(tileX - v5->x, tileY - v5->y, v5->w, v5->h)];
        sprintf(pOutBuffer, "%s%s", g_ZonePrefixStrings[v7], v5->name);
        return (v3 << 8) + v7;
    }
}

//----- (0045D480) --------------------------------------------------------
uint8_t Map_CalculateZoneDirectionModifier(uint8_t offsetX, uint8_t offsetY, uint8_t zoneW, uint8_t zoneH)
{
    uint8_t row;
    uint8_t column;
    uint8_t half;
    uint8_t third;
    int32_t twoThirds;

    if (zoneH <= 6u)
        row = 0;
    else if (zoneH <= 0xCu)
    {
        half = zoneH >> 1;
        row = offsetY < half ? 2 : 1;
    }
    else
    {
        third = zoneH / 3u;
        if (third > offsetY)
            row = 2;
        else
        {
            twoThirds = 2 * zoneH / 3;
            row = offsetY < twoThirds ? 3 : 1;
        }
    }

    if (zoneW <= 6u)
        column = 0;
    else if (zoneW <= 0xCu)
    {
        half = zoneW >> 1;
        column = offsetX < half ? 8 : 4;
    }
    else
    {
        third = zoneW / 3u;
        if (third > offsetX)
            column = 8;
        else
        {
            twoThirds = 2 * zoneW / 3;
            column = offsetX < twoThirds ? 12 : 4;
        }
    }
    return row + column;
}

//----- (0045D540) --------------------------------------------------------
void Map_QueryZoneAttributesAtCoordinates(uint8_t tileX, uint8_t tileY, uint8_t* outZoneId, uint8_t* outPrefixId)
{
    int32_t styleId;
    int32_t i;
    nav_data_struct* zone;

    styleId = World_GetCurrentStyleIdForCity();
    for (i = 0; i < g_NavZoneCount; i++)
    {
        zone = &g_pNavDataArray[i];
        if (zone->sam
            && tileX >= zone->x
            && tileY >= zone->y
            && zone->x + zone->w > tileX
            && zone->y + zone->h > tileY
            && !(styleId == 1 && zone->sam == 1)
            && !(styleId == 3 && zone->sam == 11))
        {
            *outPrefixId = g_ZonePrefixTranslationTable[Map_CalculateZoneDirectionModifier(tileX - zone->x, tileY - zone->y, zone->w, zone->h)];
            *outZoneId = zone->sam;
            return;
        }
    }
    *outPrefixId = 0;
    *outZoneId = 0;
}
