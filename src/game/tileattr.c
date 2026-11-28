#include "tileattr.h"
#include "map.h"

int16_t g_CachedTileX = 255;
int16_t g_CachedTileY = 255;
int16_t g_CachedTileZ = 255;
uint32_t g_CachedTileMetadata;

//----- (004370C0) --------------------------------------------------------
uint8_t Map_QueryTileAttributes(int16_t queryType, int16_t gridX, int16_t gridY, int16_t zLayer)
{
    uint8_t result;
    uint8_t value;

    result = 0;
    if (gridX < 0 || gridX > 255 || gridY < 0 || gridY > 255 || zLayer < 0 || zLayer > 5)
        return result;
    if (gridX != g_CachedTileX || gridY != g_CachedTileY || zLayer != g_CachedTileZ)
    {
        g_CachedTileMetadata = Map_GetBlockTypeAtXYZ(gridX, gridY, zLayer);
        g_CachedTileX = gridX;
        g_CachedTileY = gridY;
        g_CachedTileZ = zLayer;
    }
    if (zLayer < 6)
    {
        switch (queryType)
        {
        case 1:
            if (g_CachedTileMetadata & 0x800000)
                result = 1;
            break;
        case 2:
            if ((g_CachedTileMetadata & 0x70000) == 0x10000)
                result = 1;
            break;
        case 3:
            value = (g_CachedTileMetadata >> 4) & 7;
            if (value == 2 || value == 6 || value == 7)
                result = 1;
            else
                result = 0;
            break;
        case 4:
            result = g_CachedTileMetadata & 0xF;
            break;
        case 5:
            result = (g_CachedTileMetadata >> 8) & 0x3F;
            break;
        case 6:
            result = (g_CachedTileMetadata >> 16) & 7;
            break;
        case 7:
            result = (g_CachedTileMetadata >> 16) & 7;
            if (result != 5 && result != 4)
                result = 0;
            break;
        case 8:
            if ((g_CachedTileMetadata & 0x70000) == 0x20000)
                result = 1;
            break;
        case 9:
            value = (g_CachedTileMetadata >> 4) & 7;
            result = value == 3;
            break;
        }
    }
    return result;
}
