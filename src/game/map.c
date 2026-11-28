#include "map.h"
#include "system.h"
#include "mempool.h"
#include "player.h"
#include "graphics.h"
#include "nav.h"
#include "gfx.h"
#include "files.h"
#include "fx.h"
#include "objinfo.h"
#include "renderstate.h"
#include "road.h"
#include "netplayer.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "gmath.h"
#include "triggers.h"
#ifdef ATG_ENHANCEMENTS
#include "settings.h"
#include "mgl_video.h"
#endif

/* Defined later in this file. */
void Camera_CalculateWorldFrustum(int32_t playerId);
void Camera_ProcessFollowPhysics(int playerId);
void Camera_CalculateSpeedZoomModifiers(int playerId);

BlockShapeConfig g_BlockShapeTable[45] =
{
  { 0u, 0u, 0u },
  { 1u, 2u, 1u },
  { 1u, 2u, 0u },
  { 2u, 2u, 1u },
  { 2u, 2u, 0u },
  { 3u, 2u, 1u },
  { 3u, 2u, 0u },
  { 4u, 2u, 1u },
  { 4u, 2u, 0u },
  { 1u, 8u, 7u },
  { 1u, 8u, 6u },
  { 1u, 8u, 5u },
  { 1u, 8u, 4u },
  { 1u, 8u, 3u },
  { 1u, 8u, 2u },
  { 1u, 8u, 1u },
  { 1u, 8u, 0u },
  { 2u, 8u, 7u },
  { 2u, 8u, 6u },
  { 2u, 8u, 5u },
  { 2u, 8u, 4u },
  { 2u, 8u, 3u },
  { 2u, 8u, 2u },
  { 2u, 8u, 1u },
  { 2u, 8u, 0u },
  { 3u, 8u, 7u },
  { 3u, 8u, 6u },
  { 3u, 8u, 5u },
  { 3u, 8u, 4u },
  { 3u, 8u, 3u },
  { 3u, 8u, 2u },
  { 3u, 8u, 1u },
  { 3u, 8u, 0u },
  { 4u, 8u, 7u },
  { 4u, 8u, 6u },
  { 4u, 8u, 5u },
  { 4u, 8u, 4u },
  { 4u, 8u, 3u },
  { 4u, 8u, 2u },
  { 4u, 8u, 1u },
  { 4u, 8u, 0u },
  { 1u, 1u, 0u },
  { 2u, 1u, 0u },
  { 3u, 1u, 0u },
  { 4u, 1u, 0u }
};

char g_IsMapLoadedToHeap = '\0';

uint8_t* g_AuxBlockPaletteCache[256][4];
char g_ActiveCityPaletteID;
int g_InitializedSideBlockCount;
uint32_t(*g_MapOffsetTablePtr)[256][256];
int g_TargetDepthOffset;
uint8_t G_ActiveStringPriority;
int g_MapMaxX;
int g_DynamicBlockBytesUsed;
int g_MapMinX;
char g_szCurrentCityCode[16]; // weak
uint8_t* g_LidBlockPaletteCache[256][4];
void* g_MapDataAllocationPtr; // idb
uint8_t* g_VramClutPointerCache[9];
uint8_t* g_DynamicBlockPoolPtr;
col_info* g_ColumnDataStream;

int g_DynamicColumnBytesUsed;
uint8_t* g_DynamicColumnPoolPtr;
uint8_t* g_RuntimeObjectPool;
int g_ActiveDepthOffset;
int g_MapMaxY;
int g_IsLevelStringValid;
uint8_t* g_SideBlockPaletteCache[256][4];
int g_MapMinY;
block_info* g_MasterBlockTable;

//todo: I think this is signed int
uint8_t g_WorldGridTileMapArray[6][256][256];

object_pos_struct g_ObjectPosBuffer[3178];

uint8_t g_RouteAndLocationBuffer[16384];

/* ---- merged from camera.c ---- */

CameraZoomProfile g_CameraProfiles[3] =
{
  { 8, 2, 16, 300, 0, 5, 5, "hizoom" },
  { 7, 2, 34, 400, 0, 10, 0, "lozoom" },
  { 0, 6, 16, 300, -205, 5, 5, "vhizoom" }
};

LayerRenderBounds g_LayerRenderBoundsTable[7];
LayerRenderBounds* g_ViewportState = &g_LayerRenderBoundsTable[6];

TileGeometry g_GridPerspectiveMatrixCache[2][65][65];

int g_UI_ScreenHeight;
int g_UI_ScreenWidth;
int g_CameraWorldX;
int g_CameraWorldY;
int g_CameraWorldZ;
char g_IsWidescreenMode2;
int g_CameraZoomFactor;
int g_ScreenCenterX;
int g_ScreenCenterY;

#define PLAYER_ID_ALL (-1000)

//----- (00427670) --------------------------------------------------------
void Gfx_ActivateStylePalette(int cityIndex)
{
    switch (cityIndex)
    {
    case 1:
        g_ActiveCityPaletteID = -0x3E;
        break;
    case 2:
        g_ActiveCityPaletteID = -0x3F;
        break;
    case 3:
        g_ActiveCityPaletteID = -0x3B;
        break;
    }
}

//----- (004276A0) --------------------------------------------------------
void Gfx_InitializeColorLookupTables(int16_t clutBankOffset)
{
    int i; // edx
    int16_t v2; // ax

    for (i = 0; i < 8; g_VramClutPointerCache[i] = &g_VramTexCacheBasePtr[1024 * (v2 & 0xFFFFFFC0) + 4 * (v2 & 0x3F)])
        v2 = g_pPaletteIndexBuffer[(int16_t)(clutBankOffset + i++)];
}

//----- (004276F0) --------------------------------------------------------
void Font_SetColorStyle(int colorStyleIdx)
{
    g_ActiveColorPalettePtr = g_VramClutPointerCache[colorStyleIdx + 1];
}

//----- (00427710) --------------------------------------------------------
void Gfx_InitializeSidePageTables(int sideBlockCount)
{
    int32_t i;
    int16_t paletteValue;
    int32_t block;

    for (block = 0; block < sideBlockCount; ++block)
    {
        for (i = 0; i < 4; ++i)
        {
            paletteValue = g_pPaletteIndexBuffer[(int16_t)(4 * block + i)];
            g_SideBlockPaletteCache[block][i] = &g_VramTexCacheBasePtr[1024 * (paletteValue & 0xFFFFFFC0) + 4 * (paletteValue & 0x3F)];
        }
    }
}

//----- (00427770) --------------------------------------------------------
void Gfx_InitializeLidPageTables(int lidBlockCount, int sideBlockCount)
{
    int16_t paletteValue;
    int32_t block;
    int32_t i;

    g_InitializedSideBlockCount = sideBlockCount;
    for (block = 0; block < lidBlockCount; ++block)
    {
        for (i = 0; i < 4; ++i)
        {
            paletteValue = g_pPaletteIndexBuffer[(int16_t)(4 * (sideBlockCount + block) + i)];
            g_LidBlockPaletteCache[block][i] = &g_VramTexCacheBasePtr[1024 * (paletteValue & 0xFFFFFFC0) + 4 * (paletteValue & 0x3F)];
        }
    }
}

//----- (004277E0) --------------------------------------------------------
void Gfx_InitializeAuxPageTables(int auxBlockCount, int lidPlusSideBlockCount)
{
    int32_t remaining;
    int32_t slot;
    int16_t paletteValue;
    int32_t i;
    int16_t paletteBase;
    int16_t paletteIndex;
    uint8_t* texturePtr;
    uint8_t** cacheEntry;
    int16_t firstPaletteIndex;
    int32_t cacheIndex;
    uint8_t* vramBase;

    remaining = auxBlockCount;
    if (auxBlockCount > 0)
    {
        slot = 0;
        firstPaletteIndex = 4 * lidPlusSideBlockCount;
        paletteBase = firstPaletteIndex;
        do
        {
            for (i = 0; i < 4; ++i)
            {
                paletteIndex = paletteBase + i;
                paletteValue = g_pPaletteIndexBuffer[paletteIndex];
                cacheIndex = slot + i;
                vramBase = g_VramTexCacheBasePtr;
                texturePtr = &vramBase[1024 * (paletteValue & 0xFFFFFFC0) + 4 * (paletteValue & 0x3F)];
                cacheEntry = &g_AuxBlockPaletteCache[0][cacheIndex];
                *cacheEntry = texturePtr;
            }
            paletteBase += 4;
            slot += 4;
            --remaining;
        } while (remaining);
    }
}

//----- (00427850) --------------------------------------------------------
void Animation_RegisterSideCallback(uint8_t destSideBlockIdx, int32_t sourceProfileType, uint8_t srcBlockIdx)
{
    int32_t paletteSlot;
    int16_t paletteIndex;
    int16_t paletteValue;
    uint16_t destinationIndex;

    switch (sourceProfileType)
    {
    case 0:
        paletteSlot = 0;
        destinationIndex = destSideBlockIdx;
        for (; paletteSlot < 4; ++paletteSlot)
        {
            paletteIndex = paletteSlot + 4 * destinationIndex;
            paletteValue = g_pPaletteIndexBuffer[paletteIndex];
            g_SideBlockPaletteCache[destinationIndex][paletteSlot] = &g_VramTexCacheBasePtr[
                1024 * (paletteValue & 0xFFFFFFC0) + 4 * (paletteValue & 0x3F)];
        }
        return;
    case 1:
        {
            uint8_t* secondPalette = g_LidBlockPaletteCache[srcBlockIdx][1];
            uint8_t* thirdPalette = g_LidBlockPaletteCache[srcBlockIdx][2];
            uint8_t* fourthPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][0] = g_LidBlockPaletteCache[srcBlockIdx][0];
            fourthPalette = g_LidBlockPaletteCache[srcBlockIdx][3];
            g_SideBlockPaletteCache[destSideBlockIdx][1] = secondPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][2] = thirdPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][3] = fourthPalette;
        }
        return;
    case 2:
        {
            uint8_t* secondPalette = g_AuxBlockPaletteCache[srcBlockIdx][1];
            uint8_t* thirdPalette = g_AuxBlockPaletteCache[srcBlockIdx][2];
            uint8_t* fourthPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][0] = g_AuxBlockPaletteCache[srcBlockIdx][0];
            fourthPalette = g_AuxBlockPaletteCache[srcBlockIdx][3];
            g_SideBlockPaletteCache[destSideBlockIdx][1] = secondPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][2] = thirdPalette;
            g_SideBlockPaletteCache[destSideBlockIdx][3] = fourthPalette;
        }
        return;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 215, sourceProfileType);
        return;
    }
}

//----- (00427970) --------------------------------------------------------
void Animation_RegisterLidCallback(uint8_t destLidBlockIdx, uint32_t sourceLayerType, uint8_t srcBlockIdx)
{
    int16_t paletteValue;
    int32_t paletteSlot;
    uint16_t destinationIndex;

    switch (sourceLayerType)
    {
    case 0:
        {
            uint8_t* secondPalette = g_SideBlockPaletteCache[srcBlockIdx][1];
            uint8_t* thirdPalette = g_SideBlockPaletteCache[srcBlockIdx][2];
            uint8_t* fourthPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][0] = g_SideBlockPaletteCache[srcBlockIdx][0];
            fourthPalette = g_SideBlockPaletteCache[srcBlockIdx][3];
            g_LidBlockPaletteCache[destLidBlockIdx][1] = secondPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][2] = thirdPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][3] = fourthPalette;
        }
        return;
    case 1:
        paletteSlot = 0;
        destinationIndex = destLidBlockIdx;
        for (; paletteSlot < 4; ++paletteSlot)
        {

            paletteValue = g_pPaletteIndexBuffer[(int16_t)(paletteSlot + 4 * (int16_t)(g_InitializedSideBlockCount + destinationIndex))];
            g_LidBlockPaletteCache[destinationIndex][paletteSlot] = &g_VramTexCacheBasePtr[
                1024 * (paletteValue & 0xFFFFFFC0) + 4 * (paletteValue & 0x3F)];
        }
        return;
    case 2:
        {
            uint8_t* secondPalette = g_AuxBlockPaletteCache[srcBlockIdx][1];
            uint8_t* thirdPalette = g_AuxBlockPaletteCache[srcBlockIdx][2];
            uint8_t* fourthPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][0] = g_AuxBlockPaletteCache[srcBlockIdx][0];
            fourthPalette = g_AuxBlockPaletteCache[srcBlockIdx][3];
            g_LidBlockPaletteCache[destLidBlockIdx][1] = secondPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][2] = thirdPalette;
            g_LidBlockPaletteCache[destLidBlockIdx][3] = fourthPalette;
        }
        return;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 216, sourceLayerType);
        return;
    }
}

//----- (00427AA0) --------------------------------------------------------
block_info* Map_GetBlockAtCoords(int32_t gridX, int32_t gridY, int32_t layerIndex)
{
    int32_t x;
    int32_t y;
    col_info* column;
    int16_t height;
    uint32_t offset;

    x = gridX;
    if (x < 0)
        x = 0;
    else if (x > 255)
        x = 255;
    y = gridY;
    if (y < 0)
        y = 0;
    else if (y > 255)
        y = 255;
    offset = (*g_MapOffsetTablePtr)[y][x];
    column = (col_info*)((uint8_t*)g_ColumnDataStream + offset);
    height = (int16_t)column->height;
    if (layerIndex >= height)
        return &g_MasterBlockTable[(int16_t)column->blockd[layerIndex - height]];
    return 0;
}

//----- (00427B10) --------------------------------------------------------
void Map_SetBlockType(int x, int y, int z, uint32_t newBlockId)
{
    int height; // ecx
    unsigned int v7; // ebp
    uint8_t* tile;
    col_info* v10; // edi
    block_info* v12; // ecx
    int v15; // [esp+10h] [ebp-4h]
    col_info* v4; // esi
    block_info* v6; // ebx
    int v13; // edx
    int v11; // eax
    uint8_t* v9; // eax
    int v8; // eax

    v15 = (x + (y << 8)) * 4;
    v4 = (col_info*)((char*)g_ColumnDataStream + *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + v15));
    height = (int16_t)v4->height;
    v6 = &g_MasterBlockTable[(int16_t)v4->blockd[z - height]];
    v7 = 2 * (7 - height);
    if ((uint8_t*)v4 < g_RuntimeObjectPool)
    {
        v8 = v7 + g_DynamicColumnBytesUsed;
        g_DynamicColumnBytesUsed = v8;
        if (v8 > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 20, v8 - 0x2000);
        v9 = g_DynamicColumnPoolPtr;
        v10 = (col_info*)g_DynamicColumnPoolPtr;
        g_DynamicColumnPoolPtr += v7;
        memcpy(v10, v4, v7);
        v4 = (col_info*)v9;
    }
    if ((uint8_t*)v6 < g_RuntimeObjectPool)
    {
        v11 = g_DynamicBlockBytesUsed + 8;
        g_DynamicBlockBytesUsed = v11;
        if (v11 > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 24, v11 - 0x2000);
        v12 = (block_info*)g_DynamicBlockPoolPtr;
        g_DynamicBlockPoolPtr += 8;
        *(int*)&v12->type_map = *(int*)&v6->type_map;
        v13 = *(int*)&v6->right;
        v6 = v12;
        *(int*)&v12->right = v13;
    }
    v6->type_map = newBlockId;
    v6->type_map_ext = (int32_t)newBlockId >> 16;
    v4->blockd[z - (int16_t)v4->height] = v6 - g_MasterBlockTable;
    *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + v15) = (char*)v4 - (char*)g_ColumnDataStream;
    tile = &g_WorldGridTileMapArray[z][y][x];
    *tile = newBlockId & 0x7F;
    if ((newBlockId & 0x3F00) != 0)
        *tile |= 0x80;
}

static __inline uint32_t Map_ReadBlockType(int32_t x, int32_t y, int32_t z)
{
    col_info* column;
    int16_t height;
    int32_t blockIdx;

    column = (col_info*)((char*)g_ColumnDataStream + (*g_MapOffsetTablePtr)[y][x]);
    height = (int16_t)column->height;
    if (z >= height)
    {
        blockIdx = (int16_t)column->blockd[z - height];
        return (g_MasterBlockTable[blockIdx].type_map_ext << 16) + g_MasterBlockTable[blockIdx].type_map;
    }
    return 0;
}

//----- (00427C80) --------------------------------------------------------
void Map_ModifyBlockSlope(int x, int y, int z, int32_t newSlopeFlags)
{
    col_info* column;
    int32_t height;
    block_info* block;
    uint32_t columnSize;
    int32_t used;
    uint8_t* newColumn;
    block_info* newBlock;
    uint32_t typeMap;
    uint8_t* tile;
    int32_t offset;

    offset = (x + (y << 8)) * 4;
    column = (col_info*)((char*)g_ColumnDataStream + *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + offset));
    height = (int16_t)column->height;
    block = &g_MasterBlockTable[(int16_t)column->blockd[z - height]];
    columnSize = 2 * (7 - height);
    if (g_RuntimeObjectPool > (uint8_t*)column)
    {
        used = columnSize + g_DynamicColumnBytesUsed;
        g_DynamicColumnBytesUsed = used;
        if (used > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 20, used - 0x2000);
        newColumn = g_DynamicColumnPoolPtr;
        g_DynamicColumnPoolPtr += columnSize;
        memcpy(newColumn, column, columnSize);
        column = (col_info*)newColumn;
    }
    if (g_RuntimeObjectPool > (uint8_t*)block)
    {
        used = g_DynamicBlockBytesUsed + 8;
        g_DynamicBlockBytesUsed = used;
        if (used > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 24, used - 0x2000);
        newBlock = (block_info*)g_DynamicBlockPoolPtr;
        g_DynamicBlockPoolPtr += 8;
        *(int32_t*)&newBlock->type_map = *(int32_t*)&block->type_map;
        *(int32_t*)&newBlock->right = *(int32_t*)&block->right;
    }
    else
    {
        newBlock = block;
    }
    newBlock->type_map = block->type_map & 0xFF8F;
    newBlock->type_map = (newSlopeFlags & 0x70) | block->type_map;
    newBlock->type_map_ext = block->type_map_ext;
    column->blockd[z - (int16_t)column->height] = newBlock - g_MasterBlockTable;
    *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + offset) = (char*)column - (char*)g_ColumnDataStream;
    typeMap = Map_ReadBlockType(x, y, z);
    tile = &g_WorldGridTileMapArray[z][y][x];
    *tile = typeMap & 0x7F;
    if ((typeMap & 0x3F00) != 0)
        *tile |= 0x80;
}

//----- (00427E30) --------------------------------------------------------
void Map_AddBlockFlags(int x, int y, int z, uint32_t flagAttributeMask)
{
    int32_t height;
    block_info* block;
    uint32_t columnSize;
    int32_t used;
    uint8_t* newColumn;
    block_info* newBlock;
    uint32_t typeMap;
    uint8_t* tile;
    int32_t offset;
    col_info* column;

    offset = (x + (y << 8)) * 4;
    column = (col_info*)((char*)g_ColumnDataStream + *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + offset));
    height = (int16_t)column->height;
    block = &g_MasterBlockTable[(int16_t)column->blockd[z - height]];
    columnSize = 2 * (7 - height);
    if (g_RuntimeObjectPool > (uint8_t*)column)
    {
        used = columnSize + g_DynamicColumnBytesUsed;
        g_DynamicColumnBytesUsed = used;
        if (used > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 20, used - 0x2000);
        newColumn = g_DynamicColumnPoolPtr;
        g_DynamicColumnPoolPtr += columnSize;
        memcpy(newColumn, column, columnSize);
        column = (col_info*)newColumn;
    }
    if (g_RuntimeObjectPool > (uint8_t*)block)
    {
        used = g_DynamicBlockBytesUsed + 8;
        g_DynamicBlockBytesUsed = used;
        if (used > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 24, used - 0x2000);
        newBlock = (block_info*)g_DynamicBlockPoolPtr;
        g_DynamicBlockPoolPtr += 8;
        *(int32_t*)&newBlock->type_map = *(int32_t*)&block->type_map;
        *(int32_t*)&newBlock->right = *(int32_t*)&block->right;
    }
    else
    {
        newBlock = block;
    }
    newBlock->type_map = block->type_map | flagAttributeMask;
    newBlock->type_map_ext = block->type_map_ext | ((int32_t)flagAttributeMask >> 16);
    column->blockd[z - (int16_t)column->height] = newBlock - g_MasterBlockTable;
    *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + offset) = (char*)column - (char*)g_ColumnDataStream;
    typeMap = Map_ReadBlockType(x, y, z);
    tile = &g_WorldGridTileMapArray[z][y][x];
    *tile = typeMap & 0x7F;
    if ((typeMap & 0x3F00) != 0)
        *tile |= 0x80;
}

//----- (00427FE0) --------------------------------------------------------
void Map_ModifyBlockFaceTextureId(int32_t x, int32_t y, int32_t z, uint32_t face_index, int8_t new_texture_id)
{
    col_info* v5; // esi
    int32_t height; // ecx
    block_info* v7; // ebx
    uint32_t v8; // ebp
    int32_t v9; // eax
    uint8_t* v10; // eax
    col_info* v11; // edi
    int32_t v12; // eax
    block_info* v13; // ecx
    int32_t v14; // edx
    int32_t v15; // [esp+10h] [ebp-4h]

    v15 = (x + (y << 8)) * 4;
    v5 = (col_info*)((char*)g_ColumnDataStream + *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + v15));
    height = (int16_t)v5->height;
    v7 = &g_MasterBlockTable[(int16_t)v5->blockd[z - height]];
    v8 = 2 * (7 - height);
    if ((uint8_t*)v5 < g_RuntimeObjectPool)
    {
        v9 = v8 + g_DynamicColumnBytesUsed;
        g_DynamicColumnBytesUsed = v9;
        if (v9 > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 20, v9 - 0x2000);
        v10 = g_DynamicColumnPoolPtr;
        v11 = (col_info*)g_DynamicColumnPoolPtr;
        g_DynamicColumnPoolPtr += v8;
        memcpy(v11, v5, v8);
        v5 = (col_info*)v10;
    }
    if ((uint8_t*)v7 < g_RuntimeObjectPool)
    {
        v12 = g_DynamicBlockBytesUsed + 8;
        g_DynamicBlockBytesUsed = v12;
        if (v12 > 0x2000)
            sys_FatalEngineError(ERR_MAP_CHANGE_OVERFLOW, 24, v12 - 0x2000);
        v13 = (block_info*)g_DynamicBlockPoolPtr;
        g_DynamicBlockPoolPtr += 8;
        *(int32_t*)&v13->type_map = *(int32_t*)&v7->type_map;
        v14 = *(int32_t*)&v7->right;
        v7 = v13;
        *(int32_t*)&v13->right = v14;
    }
    switch (face_index)
    {
    case 0u:
        v7->left = new_texture_id;
        break;
    case 1u:
        v7->right = new_texture_id;
        break;
    case 2u:
        v7->top = new_texture_id;
        break;
    case 3u:
        v7->bottom = new_texture_id;
        break;
    case 4u:
        v7->lid = new_texture_id;
        break;
    default:
        break;
    }
    v5->blockd[z - (int16_t)v5->height] = v7 - g_MasterBlockTable;
    *(uint32_t*)((uint8_t*)*g_MapOffsetTablePtr + v15) = (char*)v5 - (char*)g_ColumnDataStream;
}

//----- (00428150) --------------------------------------------------------
void SetStringGlobalsZero()
{
    G_ActiveStringPriority = 0;
    g_IsLevelStringValid = 0;
}

//----- (00428160) --------------------------------------------------------
void Free_AllocatedMapData()
{
    if (g_IsMapLoadedToHeap)
    {
        free(g_MapDataAllocationPtr);
        g_IsMapLoadedToHeap = 0;
    }
}

//----- (00428180) --------------------------------------------------------
void Map_SetGlobalMissionString(char* src, uint8_t priorityLevel)
{
    if (src)
    {
        if (G_ActiveStringPriority <= priorityLevel)
        {
            strcpy(g_szCurrentCityCode, src);
            g_IsLevelStringValid = 1;
            G_ActiveStringPriority = priorityLevel;
        }
    }
}

/* Defined after Map_SetGlobalMissionString (first used by Tile_CheckLaneConnectivity):
   MSVC 4.2 TU state; this position makes Map_SetGlobalMissionString byte-exact. */
static __inline col_info* Map_ColumnForCoordinates(int32_t x, int32_t y)
{
    uint32_t* offsets = (uint32_t*)*g_MapOffsetTablePtr;
    uint8_t* columns = (uint8_t*)g_ColumnDataStream;
    return (col_info*)(columns + offsets[(y << 8) + x]);
}

// TODO: objdiff this one
//----- (004281D0) --------------------------------------------------------
void Map_LoadAndProcessGrid(void)
{
    col_info* column;
    int32_t adjustedRouteSize;
    uint8_t* pDest;
    int32_t height;
    uint32_t style;
    size_t totalMapAllocSize;
    int32_t playerId;
    int32_t rowCount;
    int32_t colHeight;
    map_file_header header;
    int32_t blockType;
    PlayerControlState* control;
    uint8_t* pTile;
    int32_t i;
    uint32_t* pOffset;

    style = 0;
    if (g_IsLevelStringValid)
    {
        sprintf(g_szStringScratchpad, "..\\gtadata\\%s", g_szCurrentCityCode);
        File_SetCurrentGlobalReaderFile(g_szStringScratchpad);
        File_Read(&header, sizeof(header));
        if (header.version_code != 0x14B)
            sys_FatalEngineError(ERR_INCORRECT_FILE_VERSION, 19, (int16_t)header.version_code + 21692416);

        totalMapAllocSize = header.block_size + header.column_size + 0x44000;
        adjustedRouteSize = header.route_size + 108;
        if (header.object_pos_size > 0xADD4)
            sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 29, header.object_pos_size - 0xADD4);
        if (adjustedRouteSize > 0x4000)
            sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 30, adjustedRouteSize - 0x4000);
        if (header.nav_data_size > 0x578)
            sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 106, header.nav_data_size - 0x578);

        g_MapDataAllocationPtr = sys_malloc(totalMapAllocSize);
        g_IsMapLoadedToHeap = 1;
        File_Read(g_MapDataAllocationPtr, totalMapAllocSize - 0x4000);
        if (header.object_pos_size)
            File_Read(g_ObjectPosBuffer, header.object_pos_size);
        File_Read(g_RouteAndLocationBuffer, adjustedRouteSize);
        if (header.nav_data_size != 0)
            File_Read(g_NavDataBuffer, header.nav_data_size);
        File_Close();

        g_MapOffsetTablePtr = g_MapDataAllocationPtr;
        g_ColumnDataStream = (col_info*)((char*)g_MapDataAllocationPtr + 0x40000);
        g_MasterBlockTable = (block_info*)((char*)g_ColumnDataStream + header.column_size);
        Map_CalculateBoundingBox();
        Map_ParseObjectPositions(g_ObjectPosBuffer, header.object_pos_size);

        g_RuntimeObjectPool = (uint8_t*)g_MasterBlockTable + header.block_size;
        g_DynamicBlockPoolPtr = g_RuntimeObjectPool;
        g_DynamicBlockBytesUsed = 0;
        g_DynamicColumnBytesUsed = 0;
        g_DynamicColumnPoolPtr = g_RuntimeObjectPool + 0x2000;
        Route_ParseData(g_RouteAndLocationBuffer, header.route_size);
        Nav_ParseData(g_NavDataBuffer, header.nav_data_size);

        for (i = 0; i < 256; ++i)
        {
            pOffset = &(*g_MapOffsetTablePtr)[0][i];
            pTile = &g_WorldGridTileMapArray[0][0][i];
            for (rowCount = 256; rowCount; --rowCount)
            {
                for (height = 0, pDest = pTile; height <= 5; ++height)
                {
                    column = (col_info*)((char*)g_ColumnDataStream + *pOffset);
                    colHeight = (int16_t)column->height;
                    if (colHeight <= height)
                    {
                        blockType = (g_MasterBlockTable[(int16_t)column->blockd[height - colHeight]].type_map_ext << 16)
                            + g_MasterBlockTable[(int16_t)column->blockd[height - colHeight]].type_map;
                    }
                    else
                    {
                        blockType = 0;
                    }
                    *pDest = blockType & 0x7F;
                    if (blockType & 0x3F00)
                        *pDest |= 0x80;
                    pDest += 0x10000;
                }
                pOffset += 256;
                pTile += 256;
            }
        }

        for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
        {
            control = Player_GetControlStateBuffer(playerId);
            control->xAxis = 0;
            control->yAxis = 0;
            control->secondary = 0;
            control->action = 0;
            Player_SetCameraProfile(playerId, 0);
            if (g_LocalPlayerId != playerId)
                Player_SetupPlayerCamera(playerId, 320, 200);
        }
        style = header.style_number;
    }
    else
    {
        sys_FatalEngineError(ERR_MAP_NAME_NOT_SPECIFIED, 102, 0);
    }
    Game_SetSelectedStyleNumber(style, 1);
    Nav_LocalizeZoneNames();
}

//void Map_LoadAndProcessGrid()
//{
//    size_t v0; // edi
//    signed int v1; // esi
//    void* v2; // eax
//    uint32_t* v3; // esi
//    char* v4; // eax
//    int v5; // edi
//    uint8_t* v6; // edx
//    col_info* v7; // ecx
//    int height; // ebx
//    int v9; // ebx
//    uint16_t type_map; // bx
//    int j; // esi
//    PlayerControlState* ControlStateBuffer; // eax
//    int i; // [esp+10h] [ebp-24h]
//    int v14; // [esp+14h] [ebp-20h]
//    int Buffer; // [esp+18h] [ebp-1Ch] BYREF
//    uint8_t v16; // [esp+1Ch] [ebp-18h]
//    int bufferSize; // [esp+20h] [ebp-14h]
//    size_t ElementSize; // [esp+24h] [ebp-10h]
//    int v19; // [esp+28h] [ebp-Ch]
//    int v20; // [esp+2Ch] [ebp-8h]
//    size_t v21; // [esp+30h] [ebp-4h]
//
//    if (!g_IsLevelStringValid)
//        sys_FatalEngineError(ERR_MAP_NAME_NOT_SPECIFIED, 102, 0);
//    sprintf(g_szStringScratchpad, "..\\gtadata\\%s", g_szCurrentCityCode);
//    File_SetCurrentGlobalReaderFile(g_szStringScratchpad);
//    File_Read(&Buffer, 0x1Cu);
//    if (Buffer != 331)
//        sys_FatalEngineError(ERR_INCORRECT_FILE_VERSION, 19, (int16_t)Buffer + 21692416);
//    v0 = v20 + v19 + 278528;
//    v1 = bufferSize + 108;
//    if (ElementSize > 0xADD4)
//        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 29, ElementSize - 44500);
//    if (v1 > 0x4000)
//        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 30, bufferSize - 16276);
//    if (v21 > 0x578)
//        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 106, v21 - 1400);
//    v2 = sys_malloc(v0);
//    g_IsMapLoadedToHeap = 1;
//    g_MapDataAllocationPtr = v2;
//    File_Read(v2, v0 - 0x4000);
//    if (ElementSize)
//        File_Read(g_ObjectPosBuffer, ElementSize);
//    File_Read(g_RouteAndLocationBuffer, v1);
//    if (v21)
//        File_Read(g_NavDataBuffer, v21);
//    File_Close();
//    g_MapOffsetTablePtr = (uint32_t(*)[256][256])g_MapDataAllocationPtr;
//    g_ColumnDataStream = (col_info*)((char*)g_MapDataAllocationPtr + 0x40000);
//    g_MasterBlockTable = (block_info*)((char*)g_MapDataAllocationPtr + v19 + 0x40000);
//    Map_CalculateBoundingBox();
//    Map_ParseObjectPositions(g_ObjectPosBuffer, ElementSize);
//    g_DynamicBlockBytesUsed = 0;
//    g_RuntimeObjectPool = (int)g_MasterBlockTable + v20;
//    g_DynamicBlockPoolPtr = (int)g_MasterBlockTable + v20;
//    g_DynamicColumnBytesUsed = 0;
//    g_DynamicColumnPoolPtr = (int)&g_MasterBlockTable[1024] + v20;
//    Route_ParseData(g_RouteAndLocationBuffer, bufferSize);
//    Nav_ParseData(g_NavDataBuffer, v21);
//    for (i = 0; i < 256; ++i)
//    {
//        v14 = 256;
//        v3 = &(*g_MapOffsetTablePtr)[0][i];
//        v4 = (char*)g_WorldGridTileMapArray + i;
//        do
//        {
//            v5 = 0;
//            v6 = v4;
//            do
//            {
//                v7 = (col_info*)((char*)g_ColumnDataStream + *v3);
//                height = (int16_t)v7->height;
//                if (height > v5)
//                {
//                    type_map = 0;
//                }
//                else
//                {
//                    v9 = (int16_t)v7->blockd[v5 - height];
//                    g_MasterBlockTable[v9].type_map_ext;
//                    type_map = g_MasterBlockTable[v9].type_map;
//                }
//                *v6 = type_map & 0x7F;
//                if ((type_map & 0x3F00) != 0)
//                    *v6 = type_map & 0x7F | 0x80;
//                v6 += 0x10000;
//                ++v5;
//            } while (v5 <= 5);
//            v3 += 256;
//            v4 += 256;
//            --v14;
//        } while (v14);
//    }
//    for (j = PlayerList_GetFirstId(); j >= 0; j = PlayerList_GetNextId(j))
//    {
//        ControlStateBuffer = Player_GetControlStateBuffer(j);
//        ControlStateBuffer->xAxis = 0;
//        ControlStateBuffer->yAxis = 0;
//        ControlStateBuffer->secondary = 0;
//        ControlStateBuffer->action = 0;
//        Player_SetCameraProfile(j, 0);
//        if (j != g_LocalPlayerId)
//            Player_SetupPlayerCamera(j, 320, 200);
//    }
//    Game_SetSelectedStyleNumber(v16, 1u);
//    Nav_LocalizeZoneNames();
//}

//----- (004284C0) --------------------------------------------------------
void Map_CalculateBoundingBox()
{
    int32_t bottomY;
    int32_t rowsRemaining;
    uint32_t (*rowOffsets)[256];
    int32_t leftX;
    uint32_t* leftOffset;
    int32_t rightX;
    uint32_t* rightOffset;
    uint32_t* columnOffset;
    int32_t scanX;
    uint32_t* topOffset;
    int32_t topY;
    uint32_t* bottomOffset;

    g_MapMaxX = -1;
    g_MapMinX = 256;
    g_MapMinY = 256;
    g_MapMaxY = -1;
    /* Column records have variable lengths; the table stores their byte offsets. */
    rowsRemaining = 256;
    rowOffsets = *g_MapOffsetTablePtr;
    do
    {
        leftX = 0;
        if (g_MapMinX > 0)
        {
            leftOffset = *rowOffsets;
            while ((int16_t)((col_info*)((uint8_t*)g_ColumnDataStream + *leftOffset))->height >= 6)
            {
                ++leftOffset;
                if (++leftX >= g_MapMinX)
                    goto scanRight;
            }
            g_MapMinX = leftX;
        }
    scanRight:
        rightX = 255;
        if (g_MapMaxX < 255)
        {
            rightOffset = &(*rowOffsets)[255];
            while ((int16_t)((col_info*)((uint8_t*)g_ColumnDataStream + *rightOffset))->height >= 6)
            {
                --rightOffset;
                if (--rightX <= g_MapMaxX)
                    goto nextRow;
            }
            g_MapMaxX = rightX;
        }
    nextRow:
        ++rowOffsets;
        --rowsRemaining;
    } while (rowsRemaining);
    if (g_MapMinX > g_MapMaxX)
        sys_FatalEngineError(ERR_EMPTY_MAP, 48, 0);
    for (scanX = g_MapMinX; scanX <= g_MapMaxX; ++scanX)
    {
        columnOffset = &(*g_MapOffsetTablePtr)[0][scanX];
        topY = 0;
        if (g_MapMinY > 0)
        {
            topOffset = columnOffset;
            while ((int16_t)((col_info*)((uint8_t*)g_ColumnDataStream + *topOffset))->height >= 6)
            {
                topOffset += 256;
                if (++topY >= g_MapMinY)
                    goto scanBottom;
            }
            g_MapMinY = topY;
        }
    scanBottom:
        bottomY = 255;
        if (g_MapMaxY < 255)
        {
            bottomOffset = &(*g_MapOffsetTablePtr)[255][scanX];
            while ((int16_t)((col_info*)((uint8_t*)g_ColumnDataStream + *bottomOffset))->height >= 6)
            {
                bottomOffset -= 256;
                if (--bottomY <= g_MapMaxY)
                    goto nextColumn;
            }
            g_MapMaxY = bottomY;
        }
    nextColumn:
        ;
    }
}

//----- (00428620) --------------------------------------------------------
void Gfx_SetActivePalette(int16_t paletteId)
{
    g_ActiveColorPalettePtr = &g_VramTexCacheBasePtr[1024 * (g_pPaletteIndexBuffer[paletteId] & 0xFFFFFFC0)
        + 4 * (g_pPaletteIndexBuffer[paletteId] & 0x3F)];
}

//----- (00428650) --------------------------------------------------------
void Gfx_ResolveSpriteFrame(int32_t spriteId, int32_t currentFrame, int16_t animLookupBase)
{
    int16_t spritePage;
    int16_t framePage;

    if (!currentFrame)
    {
        spritePage = g_pPaletteIndexBuffer[(int16_t)(spriteId + g_TotalStylePagesCount)];
        g_ActiveColorPalettePtr = &g_VramTexCacheBasePtr[1024 * (spritePage & 0xFFFFFFC0) + 4 * (spritePage & 0x3F)];
    }
    else
    {
        framePage = g_pPaletteIndexBuffer[(int16_t)(currentFrame + animLookupBase - 1)];
        g_ActiveColorPalettePtr = &g_VramTexCacheBasePtr[1024 * (framePage & 0xFFFFFFC0) + 4 * (framePage & 0x3F)];
    }
}

//----- (004286D0) --------------------------------------------------------
bool Tile_CheckLaneConnectivity(int worldX, int worldY, int worldZ, int faceDirection)
{
    uint8_t renderMode;
    block_info* block;
    int32_t height;
    col_info* column;

    column = Map_ColumnForCoordinates(worldX, worldY);
    height = (int16_t)column->height;
    if (worldZ >= height)
    {
        block = &g_MasterBlockTable[(int16_t)column->blockd[worldZ - height]];
        if (block->type_map & 0x80)
        {
            switch (faceDirection)
            {
            case 0:
                return block->left != 0;
            case 1:
                return 0;
            case 2:
                return block->top != 0;
            case 3:
                return 0;
            case 4:
                return block->lid != 0;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 373, faceDirection);
                break;
            }
        }
        else if (block->type_map & 0x3F00)
        {
            renderMode = g_BlockShapeTable[(block->type_map & 0x3F00) >> 8].renderMode;
            switch (faceDirection)
            {
            case 0:
                return block->left || renderMode == 4;
            case 1:
                return block->right || renderMode == 3;
            case 2:
                return block->top || renderMode == 1;
            case 3:
                return block->bottom || renderMode == 2;
            case 4:
                return block->lid != 0;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 373, faceDirection);
                break;
            }
        }
        else
        {
            switch (faceDirection)
            {
            case 0:
                return block->left != 0;
            case 1:
                return block->right != 0;
            case 2:
                return block->top != 0;
            case 3:
                return block->bottom != 0;
            case 4:
                return block->lid != 0;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 373, faceDirection);
                break;
            }
        }
    }
    return 0;
}

//----- (004288A0) --------------------------------------------------------
uint8_t Map_GetBlockLidPropertyAtWorldPos(int32_t world_x, int32_t world_y, int32_t world_z)
{
    int32_t height;
    int32_t layer;
    col_info* column;

    layer = (world_z >> 22) + 1;
    column = (col_info*)((char*)g_ColumnDataStream
        + *(uint32_t*)((char*)&(*g_MapOffsetTablePtr)[0][(world_y >> 14) & 0xFFFFFF00]
            + ((world_x >> 20) & 0xFFFFFFFC)));
    height = (int16_t)column->height;
    if (layer >= height)
        return g_MasterBlockTable[(int16_t)column->blockd[layer - height]].lid;
    return 0;
}

//----- (00428900) --------------------------------------------------------
uint8_t Map_CheckVerticalVisibility(int worldX, int worldY, int worldZ)
{
    int16_t z;
    int16_t x;
    int16_t y;
    col_info* column;
    int16_t height;
    block_info* block;
    int16_t layer;
    int32_t blockIndex;
    uint8_t lid;
    block_info* below;

    x = worldX >> 22;
    y = worldY >> 22;
    z = worldZ >> 22;
    column = (col_info*)((char*)g_ColumnDataStream + (*g_MapOffsetTablePtr)[y][x]);
    height = column->height;
    if (height <= z)
    {
        block = &g_MasterBlockTable[(int16_t)column->blockd[z - height]];
        if (block->lid)
        {
            if ((block->type_map & 0x3F80) == 0)
                return 1;
        }
    }
    for (layer = z - 1; layer >= 0; layer--)
    {
        if (height <= layer)
        {
            blockIndex = (int16_t)column->blockd[layer - height];
            below = &g_MasterBlockTable[blockIndex];
            lid = below->lid;
            if (lid && (below->type_map & 0x80) == 0)
                return 1;
        }
    }
    return 0;
}

//----- (004289B0) --------------------------------------------------------
int32_t Map_GetTileMetaData(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    col_info* v3; // eax
    int32_t height; // ecx
    int32_t v5; // eax

    worldZ >>= 22;
    v3 = (col_info*)((uint8_t*)g_ColumnDataStream
        + *(uint32_t*)((uint8_t*)&(*g_MapOffsetTablePtr)[0][(worldY >> 14) & 0xFFFFFF00]
            + ((worldX >> 20) & 0xFFFFFFFC)));
    height = (int16_t)v3->height;
    if (height <= worldZ)
    {
        v5 = (int16_t)v3->blockd[worldZ - height];
        return (g_MasterBlockTable[v5].type_map_ext << 16) + g_MasterBlockTable[v5].type_map;
    }
    return 0;
}

//----- (00428A20) --------------------------------------------------------
uint32_t Map_GetBlockTypeAtXYZ(int32_t tileX, int32_t tileY, int32_t layerZ)
{
    col_info* col;
    int16_t height;
    int32_t blockIdx;

    col = (col_info*)((char*)g_ColumnDataStream + (*g_MapOffsetTablePtr)[tileY][tileX]);
    height = (int16_t)col->height;
    if (layerZ >= height)
    {
        blockIdx = (int16_t)col->blockd[layerZ - height];
        return (g_MasterBlockTable[blockIdx].type_map_ext << 16) + g_MasterBlockTable[blockIdx].type_map;
    }
    return 0;
}

static __inline void Camera_TrackPlayers(int playerId)
{
    int id;

    if (playerId == PLAYER_ID_ALL)
        id = PlayerList_GetFirstId();
    else
        id = playerId;

    do
    {
        CameraFollowState* state;
        CameraFollowState* view;
        PlayerCamera* camera;
        CameraZoomProfile* profile;
        int lagProfile;
        int x, y;
        int depth, scale;
        int extentX, extentY;

        if (g_CinematicMovieMode || g_MultiplayerSplitScreen)
            Camera_ProcessFollowPhysics(id);

        /* Desired camera position = target + base offset + current lag */
        profile = &g_CameraProfiles[Player_GetCameraProfileIndex(id)];
        state = Player_GetWorldTransform(id);
        x = state->camera_base_offset_x + state->camera_target_center_x + state->camera_lag_offset_x;
        y = state->camera_base_offset_y + state->camera_target_center_y + state->camera_lag_offset_y;
        depth = profile->velocity_trigger
            - state->camera_lag_offset_height
            - state->camera_target_height
            - state->camera_link_state;
        scale = state->camera_target_scale - state->camera_lag_offset_scale - state->camera_base_zoom_z;

        view = Player_GetWorldTransform(id);
        Player_GetCameraContext(id); /* result unused in the original */

        if (depth > 716)
            depth = 716;
        else if (depth < 16)
            depth = 16;

        if (scale > 500)
            scale = 500;
        else if (scale < 60)
            scale = 60;

        /* Visible half-extents at this depth, 4:3 aspect */
#ifdef ATG_ENHANCEMENTS
        extentX = Settings_GetSteadierCamExtent() * (depth + view->camera_target_height) / scale;
#else
        extentX = 160 * (depth + view->camera_target_height) / scale;
#endif
        extentY = 3 * extentX / 4;

        /* Keep the camera within the deadzone around the target */
        if ((g_MultiplayerSplitScreen || g_CinematicMovieMode)
            && !view->camera_base_offset_x
            && !view->camera_base_offset_y
            && !view->camera_base_zoom_z
            && view->camera_lock_override != 1)
        {
            int padding = view->camera_deadzone_padding;

            extentX -= padding;
            if (extentX < 0)
                extentX = 0;
            extentY -= padding;
            if (extentY < 0)
                extentY = 0;

            if (x < view->camera_target_center_x - extentX)
                x = view->camera_target_center_x - extentX;
            if (x > view->camera_target_center_x + extentX)
                x = view->camera_target_center_x + extentX;
            if (y < view->camera_target_center_y - extentY)
                y = view->camera_target_center_y - extentY;
            if (y > view->camera_target_center_y + extentY)
                y = view->camera_target_center_y + extentY;
        }

        /* Write the clamped result back as lag */
        lagProfile = Player_GetCameraProfileIndex(id);
        state = Player_GetWorldTransform(id);
        state->camera_lag_offset_x = x - state->camera_target_center_x - state->camera_base_offset_x;
        state->camera_lag_offset_y = y - state->camera_target_center_y - state->camera_base_offset_y;
        state->camera_lag_offset_scale = state->camera_target_scale - state->camera_base_zoom_z - scale;
        state->camera_lag_offset_height = g_CameraProfiles[lagProfile].velocity_trigger
            - state->camera_target_height
            - state->camera_link_state
            - depth;

        camera = Player_GetCameraContext(id);
        camera->camera_offset_x = x;
        camera->camera_offset_y = y;
        camera->base_depth_z = depth;
        camera->camera_target_scale = scale;
        camera->focal_zoom_length = scale * camera->screen_width_px / 320;
        Camera_CalculateWorldFrustum(id);

        if (playerId != PLAYER_ID_ALL)
            break;
        id = PlayerList_GetNextId(id);
    } while (id >= 0);
}

//----- (00428A80) --------------------------------------------------------
int8_t Map_GetBlockFaceTextureIndex(int32_t x, int32_t y, int32_t z, uint32_t faceType)
{
    col_info* column;
    int16_t height;
    block_info* block;
    int8_t result;

    result = 0;
    column = (col_info*)((char*)g_ColumnDataStream + (*g_MapOffsetTablePtr)[y][x]);
    height = (int16_t)column->height;
    if (height <= z)
    {
        block = &g_MasterBlockTable[(int16_t)column->blockd[z - height]];
        switch (faceType)
        {
        case 0u:
            result = block->left;
            break;
        case 1u:
            result = block->right;
            break;
        case 2u:
            result = block->top;
            break;
        case 3u:
            result = block->bottom;
            break;
        case 4u:
            result = block->lid;
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 76, faceType);
        }
    }
    else
        sys_FatalEngineError(ERR_INVALID_BLOCK_FOR_FACE_ACCESS, 76, 0);
    return result;
}

//----- (00428F40) --------------------------------------------------------
void Gfx_RenderFlatOpaqueTile(int gridX, int gridY, block_info* blockInfo, int layerIdx)
{
    int32_t y3;
    int32_t nearNextX;
    TileGeometry* nearCell;
    TileGeometry* farCell;
    int32_t farY;
    int32_t farNextY;
    int32_t x2;
    int32_t farNextX;
    int32_t nearNextY;
    int32_t x0;
    int32_t x1;
    int32_t nearX;
    int32_t y0;
    int32_t farX;
    uint32_t renderFlags;
    int32_t nearY;
    int32_t x3;

    if (blockInfo->left)
    {
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY];
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY];
        farX = farCell[0].screenspace_x;
        nearX = nearCell[0].screenspace_x;
        if (nearX < farX)
        {
            farY = farCell[0].screenspace_y;
            nearY = nearCell[0].screenspace_y;
            nearNextY = nearCell[1].screenspace_y;
            farNextY = farCell[1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)blockInfo->left][2];
            renderFlags = (blockInfo->type_map_ext & 0x40) ? 0xC000 : 0x20C000;
            Gfx_SubmitPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)blockInfo->left],
                farY, nearY, farNextY, nearNextY, farX, nearX);
        }
    }
    if (blockInfo->right)
    {
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY];
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX + 1][gridY];
        farX = farCell[0].screenspace_x;
        nearX = nearCell[0].screenspace_x;
        if (nearX > farX)
        {
            farY = farCell[0].screenspace_y;
            nearY = nearCell[0].screenspace_y;
            nearNextY = nearCell[1].screenspace_y;
            farNextY = farCell[1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)blockInfo->right][3];
            renderFlags = (blockInfo->type_map_ext & 0x40) ? 0x20C000 : 0xC000;
            Gfx_SubmitPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)blockInfo->right],
                farY, nearY, farNextY, nearNextY, farX, nearX);
        }
    }
    if (blockInfo->top)
    {
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY];
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY];
        nearY = nearCell[0].screenspace_y;
        if (farCell[0].screenspace_y > nearY)
        {
            nearX = nearCell[0].screenspace_x;
            farX = farCell[0].screenspace_x;
            nearNextX = nearCell[65].screenspace_x;
            farNextX = farCell[65].screenspace_x;
            farNextY = farCell[65].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)blockInfo->top][0];
            renderFlags = (blockInfo->type_map_ext & 0x20) ? 0x408000 : 0x8000;
            Gfx_SubmitFloorPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)blockInfo->top],
                nearX, nearNextX, farX, farNextX, nearY, farNextY);
        }
    }
    if (blockInfo->bottom)
    {
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY];
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY];
        nearY = nearCell[1].screenspace_y;
        if (farCell[1].screenspace_y < nearY)
        {
            nearX = nearCell[1].screenspace_x;
            farX = farCell[1].screenspace_x;
            nearNextX = nearCell[66].screenspace_x;
            farNextX = farCell[66].screenspace_x;
            farNextY = farCell[66].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)blockInfo->bottom][1];
            renderFlags = (blockInfo->type_map_ext & 0x20) ? 0x8000 : 0x408000;
            Gfx_SubmitFloorPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)blockInfo->bottom],
                nearX, nearNextX, farX, farNextX, nearY, farNextY);
        }
    }
    if (blockInfo->lid)
    {
        x0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_x;
        x1 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY].screenspace_x;
        x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY + 1].screenspace_x;
        x3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY + 1].screenspace_x;
        y0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_y;
        y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY + 1].screenspace_y;
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)blockInfo->lid][(blockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitFloorPrimitive(blockInfo->type_map, g_ActiveLidTexRegistry[(uint8_t)blockInfo->lid], x0, x1, x2, x3, y0, y3);
    }
}

//----- (00429480) --------------------------------------------------------
void Render_BlockWalls_NorthSouth(int gridX, int gridY, block_info* pBlockInfo, int32_t depthOffset)
{
    TileGeometry* farCell;
    TileGeometry* nearCell;
    int32_t farX;
    int32_t farNextY;
    int32_t nearY;
    int32_t farY;
    int32_t nearX;
    int32_t nearNextY;
    uint32_t renderFlags;

    if (pBlockInfo->left || pBlockInfo->right)
    {
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY];
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY];
        farX = farCell[0].screenspace_x;
        farY = farCell[0].screenspace_y;
        farNextY = farCell[1].screenspace_y;
        nearY = nearCell[0].screenspace_y;
        nearX = nearCell[0].screenspace_x;
        nearNextY = nearCell[1].screenspace_y;
        renderFlags = (pBlockInfo->type_map_ext & 0x40) ? 0xC080 : 0x20C080;
        if (nearX < farX && pBlockInfo->left && pBlockInfo->left != g_ActiveCityPaletteID)
        {
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->left][2];
            Gfx_SubmitPrimitive(renderFlags, g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->left],
                farY, nearY, farNextY, nearNextY, farX, nearX);
        }
        else if (pBlockInfo->right && pBlockInfo->right != g_ActiveCityPaletteID)
        {
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->right][3];
            Gfx_SubmitPrimitive(renderFlags, g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->right],
                farY, nearY, farNextY, nearNextY, farX, nearX);
        }
    }
}

//----- (004295D0) --------------------------------------------------------
void Render_BlockWalls_EastWest(int gridX, int gridY, block_info* pBlockInfo, int32_t depthOffset)
{
    TileGeometry* nearCell;
    TileGeometry* farCell;
    int32_t nearY;
    int32_t nearX;
    int32_t farX;
    int32_t farY;
    int32_t nearNextX;
    int32_t farNextY;
    int32_t farNextX;
    uint32_t renderFlags;

    if (pBlockInfo->top || pBlockInfo->bottom)
    {
        nearCell = &g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY];
        nearY = nearCell[0].screenspace_y;
        nearX = nearCell[0].screenspace_x;
        farCell = &g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY];
        farY = farCell[0].screenspace_y;
        farX = farCell[0].screenspace_x;
        nearNextX = nearCell[65].screenspace_x;
        farNextX = farCell[65].screenspace_x;
        farNextY = farCell[65].screenspace_y;
        renderFlags = (pBlockInfo->type_map_ext & 0x20) ? 0x408080 : 0x8080;
        if (farY > nearY && pBlockInfo->top && pBlockInfo->top != g_ActiveCityPaletteID)
        {
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->top][0];
            Gfx_SubmitFloorPrimitive(renderFlags, g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->top],
                nearX, nearNextX, farX, farNextX, nearY, farNextY);
        }
        else if (pBlockInfo->bottom && pBlockInfo->bottom != g_ActiveCityPaletteID)
        {
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->bottom][1];
            Gfx_SubmitFloorPrimitive(renderFlags, g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                nearX, nearNextX, farX, farNextX, nearY, farNextY);
        }
    }
}

//----- (00429820) --------------------------------------------------------
void Gfx_RenderBlockFaces(int32_t gridX, int32_t gridY, int32_t gridZ, block_info* blockInfo, int32_t heightScale, int32_t step)
{
    int32_t worldX;
    int32_t worldYTile;
    int32_t screenspace_y;
    int32_t screenspace_x;
    int32_t v11;
    int32_t left;
    int32_t v14;
    int32_t v15;
    int32_t v16;
    int32_t right;
    int32_t v20;
    int32_t v21;
    int32_t v22;
    int32_t v23;
    int32_t v25;
    int32_t v26;
    int32_t v27;
    int32_t v29;
    int32_t v30;
    int32_t v31;
    int32_t v32;
    int32_t v33;
    int32_t screenX_out;
    int32_t screenY_out;
    int32_t x1;
    int32_t cellX;
    int32_t cellY;
    int32_t x2;
    int32_t y2;
    int32_t u3;
    int32_t sliceZ;
    int32_t y1;
    int32_t u0;
    uint32_t renderFlags;
    int32_t v0_y;
    int32_t v1_y;
    int32_t y3;
    int32_t x3;
    int32_t nextSliceZ;

    cellX = gridX;
    cellY = gridY;
    sliceZ = (step << 22) / heightScale;
    worldX = g_ViewportState->min_visible_tile_x + gridX;
    worldYTile = g_ViewportState->min_visible_tile_y + gridY;
    nextSliceZ = ((step + 1) << 22) / heightScale;
    if (blockInfo->left)
    {
        if (!step)
            screenX_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
        else
            Gfx_ProjectWorldToScreen(worldX << 22, worldYTile << 22, sliceZ + (gridZ << 22), &screenX_out, &screenY_out);
        x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
        if (x1 < screenX_out)
        {
            if (!step)
                screenY_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
            screenspace_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
            screenspace_x = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            v11 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
            y1 = screenspace_y;
            x2 = screenspace_x;
            left = (uint8_t)blockInfo->left;
            y2 = v11;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[left][2];
            renderFlags = (blockInfo->type_map_ext & 0x40) == 0 ? 49152 : 2146304;
            u0 = ((heightScale - step) << 6) / heightScale - 1;
            if (heightScale - step == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)blockInfo->left],
                    screenX_out,
                    x1,
                    x2,
                    -1,
                    screenY_out,
                    y1,
                    y2,
                    -1,
                    ((heightScale - step) << 6) / heightScale - 1,
                    0,
                    0,
                    -1,
                    0,
                    0,
                    63,
                    -1);
            }
            else
            {
                u3 = ((heightScale - step - 1) << 6) / heightScale - 1;
                Gfx_ProjectWorldToScreen(worldX << 22, (worldYTile + 1) << 22, nextSliceZ + (gridZ << 22), &x3, &y3);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)blockInfo->left],
                    screenX_out,
                    x1,
                    x2,
                    x3,
                    screenY_out,
                    y1,
                    y2,
                    y3,
                    u0,
                    0,
                    0,
                    u3,
                    0,
                    0,
                    63,
                    63);
            }
        }
    }
    if (blockInfo->right)
    {
        if (!step)
            screenX_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
        else
            Gfx_ProjectWorldToScreen((worldX + 1) << 22, worldYTile << 22, sliceZ + (gridZ << 22), &screenX_out, &screenY_out);
        x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
        if (x1 > screenX_out)
        {
            if (!step)
                screenY_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_y;
            v14 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
            v15 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            v16 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            y1 = v14;
            x2 = v15;
            right = (uint8_t)blockInfo->right;
            y2 = v16;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[right][3];
            renderFlags = (blockInfo->type_map_ext & 0x40) == 0 ? 49152 : 2146304;
            u0 = ((heightScale - step) << 6) / heightScale - 1;
            if (heightScale - step == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)blockInfo->right],
                    x1,
                    screenX_out,
                    x2,
                    -1,
                    y1,
                    screenY_out,
                    y2,
                    -1,
                    0,
                    ((heightScale - step) << 6) / heightScale - 1,
                    0,
                    -1,
                    0,
                    0,
                    63,
                    -1);
            }
            else
            {
                u3 = ((heightScale - step - 1) << 6) / heightScale - 1;
                Gfx_ProjectWorldToScreen((worldX + 1) << 22, (worldYTile + 1) << 22, nextSliceZ + (gridZ << 22), &x3, &y3);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)blockInfo->right],
                    x1,
                    screenX_out,
                    x3,
                    x2,
                    y1,
                    screenY_out,
                    y3,
                    y2,
                    0,
                    u0,
                    u3,
                    0,
                    0,
                    0,
                    63,
                    63);
            }
        }
    }
    if (blockInfo->top)
    {
        if (!step)
        {
            screenY_out = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
            y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
            if (y2 > screenY_out)
            {
                v20 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
                v21 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
                screenX_out = v20;
                x1 = v21;
                x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
                v22 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
                v23 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_y;
                v1_y = v22;
                v0_y = v23;
                g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)blockInfo->top][0];
                Gfx_SubmitFloorPrimitive(
                    (blockInfo->type_map_ext & 0x20) == 0 ? 0x8000 : 4227072,
                    g_ActiveSideTexRegistry[(uint8_t)blockInfo->top],
                    screenX_out,
                    v21,
                    x2,
                    v22,
                    screenY_out,
                    v23);
            }
        }
    }
    if (blockInfo->lid)
    {
        if (!step)
        {
            v25 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
            v26 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
            v27 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
            screenX_out = v25;
            screenY_out = v26;
            x1 = v27;
        }
        else
        {
            u3 = (gridZ << 22) + sliceZ;
            sliceZ = worldYTile << 22;
            Gfx_ProjectWorldToScreen(worldX << 22, worldYTile << 22, u3, &screenX_out, &screenY_out);
            Gfx_ProjectWorldToScreen((worldX + 1) << 22, sliceZ, u3, &x1, &y1);
        }
        if (heightScale - step == 1)
        {
            v29 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            v30 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            v31 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            x2 = v29;
            v1_y = v30;
            v0_y = v31;
        }
        else
        {
            v32 = (worldYTile + 1) << 22;
            v33 = (gridZ << 22) + nextSliceZ;
            Gfx_ProjectWorldToScreen(worldX << 22, v32, v33, &x2, &y2);
            Gfx_ProjectWorldToScreen((worldX + 1) << 22, v32, v33, &v1_y, &v0_y);
        }
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)blockInfo->lid][(uint8_t)(blockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitFloorPrimitive(
            blockInfo->type_map,
            g_ActiveLidTexRegistry[(uint8_t)blockInfo->lid],
            screenX_out,
            x1,
            x2,
            v1_y,
            screenY_out,
            v0_y);
    }
}

//----- (00429F20) --------------------------------------------------------
void Gfx_RenderSlopedBlockFaces(
    int32_t gridX,
    int32_t gridY,
    int32_t gridZ,
    block_info* pBlockInfo,
    int32_t totalHeightSlices,
    int32_t currentSliceIdx)
{
    int32_t y3;
    int32_t cellX;
    int32_t screenY_out;
    int32_t nextSliceZ;
    int32_t cellY;
    int32_t y1;
    int32_t y0;
    int32_t y2;
    int32_t u0;
    int32_t u3;
    int32_t x3;
    int32_t screenX_out;
    int32_t sliceZ;
    uint32_t renderFlags;
    int32_t x1;
    int32_t x2;
    int32_t x0;

    cellX = gridX;
    cellY = gridY;
    sliceZ = (currentSliceIdx << 22) / totalHeightSlices;
    nextSliceZ = ((currentSliceIdx + 1) << 22) / totalHeightSlices;
    gridX += g_ViewportState->min_visible_tile_x;
    gridY += g_ViewportState->min_visible_tile_y;
    if (pBlockInfo->left)
    {
        if (!currentSliceIdx)
            screenX_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
        else
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, (gridZ << 22) + sliceZ, &screenX_out, &screenY_out);
        x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
        if (x1 < screenX_out)
        {
            if (!currentSliceIdx)
            {
                x3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_x;
                y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
            }
            else
            {
                Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, (gridZ << 22) + sliceZ, &x3, &y3);
            }
            y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
            x2 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            y2 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->left][2];
            renderFlags = (pBlockInfo->type_map_ext & 0x40) == 0 ? 49152 : 2146304;
            u3 = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->left],
                    x1, x2, x3, -1,
                    y1, y2, y3, -1,
                    0, 0, u3, -1,
                    0, 63, 63, -1);
            }
            else
            {
                u0 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, (gridZ << 22) + nextSliceZ, &x0, &y0);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->left],
                    x0, x1, x2, x3,
                    y0, y1, y2, y3,
                    u0, 0, 0, u3,
                    0, 0, 63, 63);
            }
        }
    }
    if (pBlockInfo->right)
    {
        if (!currentSliceIdx)
            screenX_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
        else
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, (gridZ << 22) + sliceZ, &screenX_out, &screenY_out);
        x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
        if (x1 > screenX_out)
        {
            if (!currentSliceIdx)
            {
                x3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_x;
                y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            }
            else
            {
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, (gridZ << 22) + sliceZ, &x3, &y3);
            }
            y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
            x2 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            y2 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->right][3];
            renderFlags = (pBlockInfo->type_map_ext & 0x40) == 0 ? 49152 : 2146304;
            u3 = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->right],
                    x1, x3, x2, -1,
                    y1, y3, y2, -1,
                    0, u3, 0, -1,
                    0, 63, 63, -1);
            }
            else
            {
                u0 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, (gridZ << 22) + nextSliceZ, &x0, &y0);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->right],
                    x1, x0, x3, x2,
                    y1, y0, y3, y2,
                    0, u0, u3, 0,
                    0, 0, 63, 63);
            }
        }
    }
    if (pBlockInfo->bottom && !currentSliceIdx)
    {
        screenY_out = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
        y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
        if (y2 < screenY_out)
        {
            screenX_out = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_x;
            x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            x3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->bottom][1];
            renderFlags = (pBlockInfo->type_map_ext & 0x20) == 0 ? 4227072 : 0x8000;
            Gfx_SubmitFloorPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                screenX_out, x1, x2, x3, screenY_out, y3);
        }
    }
    if (pBlockInfo->lid)
    {
        if (!currentSliceIdx)
        {
            screenX_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_x;
            screenY_out = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
            x1 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_x;
        }
        else
        {
            Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, sliceZ + (gridZ << 22), &screenX_out, &screenY_out);
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, sliceZ + (gridZ << 22), &x1, &y1);
        }
        if (totalHeightSlices - currentSliceIdx == 1)
        {
            x2 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
            x3 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
            y3 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
        }
        else
        {
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, nextSliceZ + (gridZ << 22), &x2, &y2);
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, nextSliceZ + (gridZ << 22), &x3, &y3);
        }
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)pBlockInfo->lid][(pBlockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitFloorPrimitive(
            pBlockInfo->type_map | 0x200000,
            g_ActiveLidTexRegistry[(uint8_t)pBlockInfo->lid],
            screenX_out, x1, x2, x3, screenY_out, y3);
    }
}

//----- (0042A6F0) --------------------------------------------------------
void Gfx_RenderDiagonalBlockFaces(
    int32_t gridX,
    int32_t gridY,
    int32_t gridZ,
    block_info* pBlockInfo,
    int32_t totalHeightSlices,
    int32_t currentSliceIdx)
{
    int32_t face;
    int32_t v3_y;
    int32_t cellX;
    int32_t cellY;
    int32_t v2_x;
    int32_t v0_y;
    int32_t v0_x;
    int32_t v2_y;
    int32_t a4;
    int32_t a3;
    int32_t sliceZ;
    int32_t texV;
    uint32_t renderFlags;
    int32_t v3_x;
    int32_t a9;
    int32_t a5;
    int32_t nextSliceZ;
    int32_t screenX_out;

    /* gridX/gridY become world tile coordinates; cellX/cellY keep the cache indices. */
    cellX = gridX;
    cellY = gridY;
    sliceZ = (currentSliceIdx << 22) / totalHeightSlices;
    nextSliceZ = ((currentSliceIdx + 1) << 22) / totalHeightSlices;
    gridX += g_ViewportState->min_visible_tile_x;
    gridY += g_ViewportState->min_visible_tile_y;
    if (pBlockInfo->left && !currentSliceIdx)
    {
        v0_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
        v0_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
        if (v0_y < v0_x)
        {
            v2_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
            v3_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
            v2_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
            v3_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->left][2];
            renderFlags = (pBlockInfo->type_map_ext & 0x40) == 0 ? 0x20C000 : 0xC000;
            Gfx_SubmitPrimitive(
                renderFlags,
                g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->left],
                v2_x, v2_y, v3_x, v3_y, v0_x, v0_y);
        }
    }
    if (pBlockInfo->top)
    {
        v2_x = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
        if (!currentSliceIdx)
            v3_y = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
        else
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, sliceZ + (gridZ << 22), &a4, &v3_y);
        if (v3_y > v2_x)
        {
            if (!currentSliceIdx)
                a4 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
            v0_x = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
            v0_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
            v2_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
            face = (uint8_t)pBlockInfo->top;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[face][0];
            renderFlags = (pBlockInfo->type_map_ext & 0x20) == 0 ? 0x8000 : 0x408000;
            texV = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->top],
                    v0_x, a4, v0_y, -1,
                    v2_x, v3_y, v2_y, -1,
                    0, 0, 63, -1,
                    63, 64 - texV, 63, -1);
            }
            else
            {
                a3 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, nextSliceZ + (gridZ << 22), &a5, &a9);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->top],
                    v0_x, a4, a5, v0_y,
                    v2_x, v3_y, a9, v2_y,
                    0, 0, 63, 63,
                    63, 64 - texV, 64 - a3, 63);
            }
        }
    }
    if (pBlockInfo->bottom)
    {
        v2_x = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
        if (!currentSliceIdx)
            v3_y = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
        else
            Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, sliceZ + (gridZ << 22), &a4, &v3_y);
        if (v3_y < v2_x)
        {
            if (!currentSliceIdx)
                a4 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_x;
            v0_x = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            v0_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            v2_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            texV = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->bottom][1];
            renderFlags = (pBlockInfo->type_map_ext & 0x20) == 0 ? 0x408000 : 0x8000;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                    v0_x, v0_y, a4, -1,
                    v2_x, v2_y, v3_y, -1,
                    0, 63, 0, -1,
                    63, 63, 64 - texV, -1);
            }
            else
            {
                a3 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, nextSliceZ + (gridZ << 22), &a5, &a9);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                    v0_x, v0_y, a5, a4,
                    v2_x, v2_y, a9, v3_y,
                    0, 63, 63, 0,
                    63, 63, 64 - a3, 64 - texV);
            }
        }
    }
    if (pBlockInfo->lid)
    {
        if (!currentSliceIdx)
        {
            v0_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_x;
            v2_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
            v3_x = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
        }
        else
        {
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, (gridZ << 22) + sliceZ, &v0_x, &v2_x);
            Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, (gridZ << 22) + sliceZ, &screenX_out, &v3_x);
        }
        if (totalHeightSlices - currentSliceIdx == 1)
        {
            v0_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
            v2_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
            v3_y = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
        }
        else
        {
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, (gridZ << 22) + nextSliceZ, &v0_y, &v2_y);
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, (gridZ << 22) + nextSliceZ, &a4, &v3_y);
        }
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)pBlockInfo->lid][(pBlockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitPrimitive(
            pBlockInfo->type_map,
            g_ActiveLidTexRegistry[(uint8_t)pBlockInfo->lid],
            v2_x, v2_y, v3_x, v3_y, v0_x, v0_y);
    }
}

//----- (0042AE50) --------------------------------------------------------
void Gfx_RenderBlockSubdividedFaces(
    int32_t gridX,
    int32_t gridY,
    int32_t gridZ,
    block_info* pBlockInfo,
    int32_t totalHeightSlices,
    int32_t currentSliceIdx)
{
    int32_t y2;
    int32_t x1;
    int32_t nextSliceZ;
    int32_t nextX;
    int32_t y1;
    int32_t x3;
    int32_t y3;
    uint32_t renderFlags;
    int32_t sliceZ;
    int32_t x0;
    int32_t x2;
    int32_t cellX;
    int32_t u0;
    int32_t nextY;
    int32_t y0;
    int32_t u3;
    int32_t cellY;

    cellX = gridX;
    cellY = gridY;
    sliceZ = (currentSliceIdx << 22) / totalHeightSlices;
    nextSliceZ = ((currentSliceIdx + 1) << 22) / totalHeightSlices;
    gridX += g_ViewportState->min_visible_tile_x;
    gridY += g_ViewportState->min_visible_tile_y;
    if (pBlockInfo->right)
    {
        if (!currentSliceIdx)
        {
            x0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
            x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
            if (x1 > x0)
            {
                y0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_y;
                y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
                y3 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
                y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_y;
                g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->right][3];
                renderFlags = (pBlockInfo->type_map_ext & 0x40) == 0 ? 49152 : 2146304;
                Gfx_SubmitPrimitive(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->right],
                    y0, y1, y2, y3, x0, x1);
            }
        }
    }
    if (pBlockInfo->top)
    {
        y0 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
        if (!currentSliceIdx)
            y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY].screenspace_y;
        else
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, (gridZ << 22) + sliceZ, &x3, &y3);
        if (y0 < y3)
        {
            if (!currentSliceIdx)
            {
                x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
                y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_y;
            }
            else
            {
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, (gridZ << 22) + sliceZ, &x2, &y2);
            }
            x0 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
            x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_x;
            y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY].screenspace_y;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->top][0];
            renderFlags = (pBlockInfo->type_map_ext & 0x20) == 0 ? 0x8000 : 4227072;
            u3 = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->top],
                    x1, x0, x2, -1,
                    y1, y0, y2, -1,
                    63, 0, 63, -1,
                    63, 63, 64 - u3, -1);
            }
            else
            {
                u0 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, (gridZ << 22) + nextSliceZ, &nextX, &nextY);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->top],
                    x1, x0, nextX, x2,
                    y1, y0, nextY, y2,
                    63, 0, 0, 63,
                    63, 63, 64 - u0, 64 - u3);
            }
        }
    }
    if (pBlockInfo->bottom)
    {
        y0 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
        if (!currentSliceIdx)
            y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX][cellY + 1].screenspace_y;
        else
            Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, (gridZ << 22) + sliceZ, &x3, &y3);
        if (y0 > y3)
        {
            if (!currentSliceIdx)
            {
                x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_x;
                y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            }
            else
            {
                Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, (gridZ << 22) + sliceZ, &x2, &y2);
            }
            x0 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_x;
            x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_x;
            y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX + 1][cellY + 1].screenspace_y;
            u3 = ((totalHeightSlices - currentSliceIdx) << 6) / totalHeightSlices - 1;
            g_ActiveColorPalettePtr = g_SideBlockPaletteCache[(uint8_t)pBlockInfo->bottom][1];
            renderFlags = (pBlockInfo->type_map_ext & 0x20) == 0 ? 4227072 : 0x8000;
            if (totalHeightSlices - currentSliceIdx == 1)
            {
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                    x0, x1, x2, -1,
                    y0, y1, y2, -1,
                    0, 63, 63, -1,
                    63, 63, 64 - u3, -1);
            }
            else
            {
                u0 = ((totalHeightSlices - currentSliceIdx - 1) << 6) / totalHeightSlices - 1;
                Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, (gridZ << 22) + nextSliceZ, &nextX, &nextY);
                Gfx_RasterizePrimitiveSetup(
                    renderFlags,
                    g_ActiveSideTexRegistry[(uint8_t)pBlockInfo->bottom],
                    x0, x1, x2, nextX,
                    y0, y1, y2, nextY,
                    0, 63, 63, 0,
                    63, 63, 64 - u3, 64 - u0);
            }
        }
    }
    if (pBlockInfo->lid)
    {
        if (!currentSliceIdx)
        {
            x0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_x;
            y0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY].screenspace_y;
            y2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][cellX + 1][cellY + 1].screenspace_y;
        }
        else
        {
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, gridY << 22, sliceZ + (gridZ << 22), &x0, &y0);
            Gfx_ProjectWorldToScreen((gridX + 1) << 22, (gridY + 1) << 22, sliceZ + (gridZ << 22), &x2, &y2);
        }
        if (totalHeightSlices - currentSliceIdx == 1)
        {
            x1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_x;
            y1 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY].screenspace_y;
            y3 = g_GridPerspectiveMatrixCache[g_TargetDepthOffset][cellX][cellY + 1].screenspace_y;
        }
        else
        {
            Gfx_ProjectWorldToScreen(gridX << 22, gridY << 22, nextSliceZ + (gridZ << 22), &x1, &y1);
            Gfx_ProjectWorldToScreen(gridX << 22, (gridY + 1) << 22, nextSliceZ + (gridZ << 22), &x3, &y3);
        }
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)pBlockInfo->lid][(pBlockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitPrimitive(
            pBlockInfo->type_map | 0x400000,
            g_ActiveLidTexRegistry[(uint8_t)pBlockInfo->lid],
            y0, y1, y2, y3, x0, x1);
    }
}
//----- (0042B630) --------------------------------------------------------
void Radar_BakePerspectiveProjectionMatrix(int depthOffset, int viewportLayerId)
{
    PlayerCamera* camera;
    int32_t y;
    int32_t stepX;
    TileGeometry* cell;
    int32_t originY;
    int32_t depth;
    int32_t x;
    int32_t zoom;
    int32_t originX;
    int32_t screenY;
    int32_t screenX;
    int32_t stepY;

    camera = Player_GetCameraContext(g_LocalPlayerId);
    depth = camera->base_depth_z + (depthOffset << 6);
    zoom = camera->focal_zoom_length;
    stepX = ((zoom << 16) / depth) << 6;
    if (camera->is_widescreen_mode)
        stepY = 5 * stepX / 6;
    else
        stepY = stepX;
    originX = (zoom * ((g_ViewportState->min_visible_tile_x << 6) - camera->camera_offset_x) / depth + camera->position_x) << 16;
    if (camera->is_widescreen_mode)
        originY = 5 * (zoom * ((g_ViewportState->min_visible_tile_y << 6) - camera->camera_offset_y) / depth) / 6;
    else
        originY = zoom * ((g_ViewportState->min_visible_tile_y << 6) - camera->camera_offset_y) / depth;
    originY = (originY + camera->position_y) << 16;
    for (x = 0; x <= g_ViewportState->visible_tile_count_x; ++x)
    {
        screenY = originY;
        screenX = originX >> 16;
        cell = g_GridPerspectiveMatrixCache[viewportLayerId][x];
        for (y = 0; y <= g_ViewportState->visible_tile_count_y; ++y)
        {
            cell->screenspace_x = screenX;
            cell->screenspace_y = screenY >> 16;
            screenY += stepY;
            ++cell;
        }
        originX += stepX;
    }
}

//----- (0042B780) --------------------------------------------------------
void Gfx_UpdateCameraState()
{
    PlayerCamera* CameraContext; // eax

    CameraContext = Player_GetCameraContext(g_LocalPlayerId);
    g_CameraWorldX = CameraContext->camera_offset_x;
    g_CameraWorldY = CameraContext->camera_offset_y;
    g_CameraWorldZ = CameraContext->base_depth_z;
    g_IsWidescreenMode2 = CameraContext->is_widescreen_mode;
    g_CameraZoomFactor = CameraContext->focal_zoom_length;
    g_ScreenCenterX = CameraContext->position_x;
    g_ScreenCenterY = CameraContext->position_y;
    g_UI_ScreenWidth = CameraContext->screen_width_px;
    g_UI_ScreenHeight = CameraContext->screen_height_px;
}

//----- (0042B7E0) --------------------------------------------------------
void Camera_UpdateLayerRenderBounds()
{
    LayerRenderBounds* bounds;
    int32_t countY;
    int32_t tileHeight;
    int32_t depth;
    PlayerCamera* camera;
    int32_t tileWidth;
    int32_t countX;
    int32_t start;

    depth = 448;
    camera = Player_GetCameraContext(g_LocalPlayerId);
    bounds = &g_LayerRenderBoundsTable[6];
    do
    {
        tileWidth = ((camera->focal_zoom_length << 16) / (depth + camera->base_depth_z)) << 6;
        tileHeight = tileWidth;
        if (camera->is_widescreen_mode)
            tileHeight = tileWidth * 5 / 6;
        countX = camera->viewport_width / tileWidth + 3;
        bounds->visible_tile_count_x = countX;
        if (countX % 2)
            bounds->visible_tile_count_x = countX + 1;
        countY = camera->viewport_height / tileHeight + 3;
        bounds->visible_tile_count_y = countY;
        if (countY % 2)
            bounds->visible_tile_count_y = countY + 1;
#ifdef ATG_FIXES
        /* Bake writes count+1 samples into each 65-wide side of the cache. */
        if (bounds->visible_tile_count_x > 64)
            bounds->visible_tile_count_x = 64;
        if (bounds->visible_tile_count_y > 64)
            bounds->visible_tile_count_y = 64;
#endif
        bounds->min_visible_tile_x = camera->camera_offset_x / 64 - bounds->visible_tile_count_x / 2;
        bounds->min_visible_tile_y = camera->camera_offset_y / 64 - bounds->visible_tile_count_y / 2;
        start = bounds->min_visible_tile_x - g_ViewportState->min_visible_tile_x;
        bounds->startGridX = start;
        bounds->endGridX = start + bounds->visible_tile_count_x / 2;
        bounds->symmetricCenterX = bounds->visible_tile_count_x + 2 * bounds->startGridX - 1;
        start = bounds->min_visible_tile_y - g_ViewportState->min_visible_tile_y;
        bounds->startGridY = start;
        bounds->endGridY = start + bounds->visible_tile_count_y / 2;
        bounds->symmetricCenterY = bounds->visible_tile_count_y + 2 * bounds->startGridY - 1;
        depth -= 64;
        --bounds;
    } while (bounds >= g_LayerRenderBoundsTable);
}

//----- (0042B910) --------------------------------------------------------
void Camera_UpdateTrackingLoop(int playerId)
{
    Camera_TrackPlayers(playerId);
}

//----- (0042BB40) --------------------------------------------------------
void Camera_CalculateWorldFrustum(int32_t playerId)
{
    int32_t halfHeight;
    int32_t maxY;
    int32_t maxX;
    int32_t minY;
    int32_t minX;
    int32_t halfWidth;
    MapRect* bounds;
    PlayerCamera* camera;

    camera = Player_GetCameraContext(playerId);
    bounds = Player_GetViewBoundsPtr(playerId);
    halfWidth = 32 * (5 * camera->base_depth_z + 1920) / camera->camera_target_scale;
    halfHeight = 3 * halfWidth / 4;
    minX = camera->camera_offset_x - halfWidth;
    bounds->min_x = minX;
    if (minX < 0)
        bounds->min_x = 0;
    maxX = camera->camera_offset_x + halfWidth;
    bounds->max_x = maxX;
    if (maxX < 0)
        bounds->max_x = 0;
    minY = camera->camera_offset_y - halfHeight;
    bounds->min_y = minY;
    if (minY < 0)
        bounds->min_y = 0;
    maxY = camera->camera_offset_y + halfHeight;
    bounds->max_y = maxY;
    if (maxY < 0)
        bounds->max_y = 0;
    bounds->view_scale = halfWidth;
#ifdef ATG_ENHANCEMENTS
    /* Host square-pixel widescreen adaptation of GTA1 0042BB40. */
    MglSdl_ApplyWorldAspect(playerId);
#endif
}

static __inline void Camera_EaseTowards(int32_t* position, int32_t* velocity, int32_t target, int32_t maxRate, int32_t accel, int32_t decel)
{
    int32_t next;

    next = *position + (*velocity >> 1);
    if (*position < target)
    {
        if (target > next)
        {
            if (*velocity < maxRate)
            {
                *velocity += accel;
                if (*velocity > maxRate)
                    *velocity = maxRate;
            }
            *position = next;
            return;
        }
    }
    else if (target < next)
    {
        if (*velocity > -maxRate)
        {
            *velocity -= decel;
            if (*velocity < -maxRate)
                *velocity = -maxRate;
        }
        *position = next;
        return;
    }
    *velocity = 0;
    *position = target;
}

//----- (0042BBD0) --------------------------------------------------------
void Camera_ProcessFollowPhysics(int playerId)
{
    int32_t rotation_heading;
    int32_t vehicleState;
    TrackingTargetContext* target;
    CameraZoomProfile* profile;
    CameraFollowState* cam;
    int16_t skid_threshold;
    int16_t turn_radius_limiter;
    int16_t current_speed;
    int32_t sine;
    int32_t cosine;
    int16_t PedHandle;
    int32_t heightTarget;
    int32_t speed;
    int32_t xTarget;
    int32_t yTarget;
    int32_t scaleTarget;
    int32_t zoomTarget;
    int32_t altitudeTarget;

    target = Player_GetAttachmentData(playerId);
    profile = &g_CameraProfiles[Player_GetCameraProfileIndex(playerId)];
    cam = Player_GetWorldTransform(playerId);
    vehicleState = Player_GetVehicleInteractionState(playerId);
    if (vehicleState == VINTERACTION_STATE_IN_TRAIN)
        target->current_speed *= 10;
    else if (vehicleState == VINTERACTION_STATE_DRIVING
        && Vehicle_IsSlowOrHeavyVehicle(Player_GetTargetVehiclePoolIndex(playerId)))
        target->current_speed *= 3;
    if (target->current_speed > 48)
        target->current_speed = 48;
    cam->camera_target_center_x = target->world_pos_x >> 16;
    cam->camera_target_center_y = target->world_pos_y >> 16;
    skid_threshold = target->skid_threshold;
    if (skid_threshold > 100)
        target->skid_threshold = skid_threshold / 2;
    turn_radius_limiter = target->turn_radius_limiter;
    if (turn_radius_limiter <= target->skid_threshold)
        turn_radius_limiter = target->skid_threshold;
    if (turn_radius_limiter <= 64)
        turn_radius_limiter = 64;
    cam->camera_deadzone_padding = profile->max_altitude * turn_radius_limiter;
    altitudeTarget = target->world_pos_z_delta >> 16;
    zoomTarget = profile->target_grid_x + profile->velocity_trigger + cam->camera_transition_flag;
    switch (cam->camera_lock_override)
    {
    case 0:
        if (vehicleState == VINTERACTION_STATE_ON_FOOT)
        {
            xTarget = 0;
            yTarget = 0;
            if (target->current_speed < 8)
                target->current_speed = 8;
        }
        else
        {
            current_speed = target->current_speed;
            rotation_heading = target->rotation_heading;
            sine = g_SineTable[rotation_heading];
            cosine = g_SineTable[rotation_heading + 256];
            xTarget = (10 * current_speed * sine) >> 16;
            yTarget = (10 * current_speed * cosine) >> 16;
            if (current_speed < 8)
                target->current_speed = 8;
        }
        speed = abs(target->current_speed);
        heightTarget = profile->min_altitude * speed * profile->target_grid_y / -10;
        scaleTarget = profile->matrix_bounds * (profile->min_altitude * speed / 2) / 10;
        PedHandle = Player_GetPedHandle(playerId);
        if (Ped_GetIsAiRole9Arrested(PedHandle) || Ped_IsHealthZero(PedHandle))
        {
            heightTarget = cam->camera_lag_offset_height;
            scaleTarget -= 300;
        }
        else if (vehicleState == VINTERACTION_STATE_ON_FOOT && Ped_GetIsAiRole10Drowning(PedHandle))
        {
            zoomTarget = cam->camera_target_scale;
            altitudeTarget = cam->camera_target_height;
        }
        Camera_EaseTowards(&cam->camera_lag_offset_x, &cam->easing_accel_x, xTarget, profile->interpolation_rate, 4, 4);
        Camera_EaseTowards(&cam->camera_lag_offset_y, &cam->easing_accel_y, yTarget, profile->interpolation_rate, 4, 4);
        Camera_EaseTowards(&cam->camera_lag_offset_height, &cam->easing_accel_height, heightTarget, profile->interpolation_rate, 2, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_scale, &cam->easing_accel_scale, scaleTarget, profile->interpolation_rate, 2, 1);
        Camera_EaseTowards(&cam->camera_target_scale, &cam->easing_target_scale_step, zoomTarget, profile->interpolation_rate, 2, 1);
        Camera_EaseTowards(&cam->camera_target_height, &cam->easing_target_height_step, altitudeTarget, profile->interpolation_rate, 2, 1);
        break;
    case 1:
        if (vehicleState == VINTERACTION_STATE_ON_FOOT)
        {
            if (target->current_speed < 8)
                target->current_speed = 8;
        }
        else if (target->current_speed < 8)
        {
            target->current_speed = 8;
        }
        speed = abs(target->current_speed);
        heightTarget = profile->min_altitude * speed * profile->target_grid_y / -10;
        scaleTarget = profile->matrix_bounds * (profile->min_altitude * speed / 2) / 10;
        Camera_EaseTowards(&cam->camera_lag_offset_x, &cam->easing_accel_x, 0, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_y, &cam->easing_accel_y, 0, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_height, &cam->easing_accel_height, heightTarget, profile->interpolation_rate, 2, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_scale, &cam->easing_accel_scale, scaleTarget, profile->interpolation_rate, 2, 1);
        Camera_EaseTowards(&cam->camera_target_scale, &cam->easing_target_scale_step, zoomTarget, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_target_height, &cam->easing_target_height_step, altitudeTarget, profile->interpolation_rate, 1, 1);
        if (!cam->camera_lag_offset_x && !cam->camera_lag_offset_y)
            cam->camera_lock_override = 0;
        break;
    case 2:
        if (vehicleState == VINTERACTION_STATE_ON_FOOT)
        {
            xTarget = 0;
            yTarget = 0;
            if (target->current_speed < 8)
                target->current_speed = 8;
        }
        else
        {
            current_speed = target->current_speed;
            rotation_heading = target->rotation_heading;
            sine = g_SineTable[rotation_heading];
            cosine = g_SineTable[rotation_heading + 256];
            xTarget = (10 * current_speed * sine) >> 16;
            yTarget = (10 * current_speed * cosine) >> 16;
            if (current_speed < 8)
                target->current_speed = 8;
        }
        heightTarget = profile->min_altitude * abs(target->current_speed) * profile->target_grid_y / -10;
        scaleTarget = profile->matrix_bounds * (profile->min_altitude * abs(target->current_speed) / 2) / 10;
        cam->camera_target_scale = zoomTarget;
        cam->camera_target_height = altitudeTarget;
        Camera_EaseTowards(&cam->camera_lag_offset_x, &cam->easing_accel_x, xTarget, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_y, &cam->easing_accel_y, yTarget, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_height, &cam->easing_accel_height, heightTarget, profile->interpolation_rate, 1, 1);
        Camera_EaseTowards(&cam->camera_lag_offset_scale, &cam->easing_accel_scale, scaleTarget, profile->interpolation_rate, 1, 1);
        cam->camera_lock_override = 0;
        break;
    }
}

//----- (0042C4B0) --------------------------------------------------------
void Camera_ResetToPlayer(int playerId)
{
    CameraFollowState* WorldTransform; // edi
    CameraFollowState* v2; // eax
    CameraFollowState* v3; // eax

    WorldTransform = Player_GetWorldTransform(playerId);
    Camera_CalculateSpeedZoomModifiers(playerId);
    v2 = Player_GetWorldTransform(playerId);
    v2->camera_base_offset_x = 0;
    v2->camera_base_offset_y = 0;
    v2->camera_link_state = 0;
    v2->camera_base_zoom_z = 0;
    WorldTransform->camera_lock_override = 2;
    if (!g_MultiplayerSplitScreen && !g_CinematicMovieMode)
    {
        v3 = Player_GetWorldTransform(playerId);
        v3->camera_base_offset_x += 10;
        v3->camera_base_offset_y += 10;
        v3->camera_base_zoom_z += 336;
    }
}

//----- (0042C520) --------------------------------------------------------
void Camera_CalculateSpeedZoomModifiers(int playerId)
{
    CameraFollowState* WorldTransform; // esi
    CameraZoomProfile* v2; // edi
    TrackingTargetContext* AttachmentData; // ebx

    WorldTransform = Player_GetWorldTransform(playerId);
    v2 = &g_CameraProfiles[Player_GetCameraProfileIndex(playerId)];
    AttachmentData = Player_GetAttachmentData(playerId);
    WorldTransform->camera_target_center_x = 0;
    WorldTransform->camera_target_center_y = 0;
    WorldTransform->camera_target_height = 0;
    WorldTransform->camera_target_scale = 0;
    WorldTransform->camera_lag_offset_x = 0;
    WorldTransform->camera_lag_offset_y = 0;
    WorldTransform->easing_accel_x = 0;
    WorldTransform->easing_accel_y = 0;
    WorldTransform->easing_accel_scale = 0;
    WorldTransform->easing_accel_height = 0;
    WorldTransform->easing_target_scale_step = 0;
    WorldTransform->easing_target_height_step = 0;
    WorldTransform->camera_transition_flag = 0;
    if (AttachmentData->current_speed < 8)
        AttachmentData->current_speed = 8;
    WorldTransform->camera_lag_offset_height = v2->min_altitude
        * v2->target_grid_y
        * abs(AttachmentData->current_speed)
        / -10;
    WorldTransform->camera_lag_offset_scale = v2->matrix_bounds
        * (v2->min_altitude
            * abs(AttachmentData->current_speed)
            / 2)
        / 10;
}

//----- (0042C5D0) --------------------------------------------------------
void Camera_ResetToPlayerPosition(int playerId)
{
    int id;
    CameraFollowState* follow;
    CameraFollowState* state;

    id = (playerId == PLAYER_ID_ALL) ? PlayerList_GetFirstId() : playerId;
    do
    {
        follow = Player_GetWorldTransform(id);
        Camera_CalculateSpeedZoomModifiers(id);

        state = Player_GetWorldTransform(id);
        state->camera_base_offset_x = 0;
        state->camera_base_offset_y = 0;
        state->camera_link_state = 0;
        state->camera_base_zoom_z = 0;
        follow->camera_lock_override = 2;

        if (!g_MultiplayerSplitScreen && !g_CinematicMovieMode)
        {
            state = Player_GetWorldTransform(id);
            state->camera_base_offset_x += 10;
            state->camera_base_offset_y += 10;
            state->camera_base_zoom_z += 336;
        }

        if (!g_IsCameraFrozen)
        {
            follow->camera_transition_flag = -204;
            Camera_TrackPlayers(id);
            follow->camera_transition_flag = 0;
        }

        if (playerId != PLAYER_ID_ALL)
            break;
        id = PlayerList_GetNextId(id);
    } while (id >= 0);
}

//----- (0042C8E0) --------------------------------------------------------
void Player_SnapToVehicle(int playerId)
{
    CameraFollowState* WorldTransform; // esi
    TrackingTargetContext* AttachmentData; // eax

    WorldTransform = Player_GetWorldTransform(playerId);
    AttachmentData = Player_GetAttachmentData(playerId);
    if (WorldTransform->camera_lock_override != 2)
    {
        WorldTransform->camera_lag_offset_x += WorldTransform->camera_target_center_x - (AttachmentData->world_pos_x >> 16);
        WorldTransform->camera_lag_offset_y += WorldTransform->camera_target_center_y - (AttachmentData->world_pos_y >> 16);
        WorldTransform->easing_accel_x = 0;
        WorldTransform->easing_accel_y = 0;
        WorldTransform->easing_accel_height = 0;
        WorldTransform->easing_accel_scale = 0;
        WorldTransform->easing_target_scale_step = 0;
        WorldTransform->easing_target_height_step = 0;
        WorldTransform->camera_lock_override = 1;
    }
}

//----- (0042C950) --------------------------------------------------------
void Player_UpdatePhysicsMomentum(int32_t playerId)
{
    PlayerControlState* controls;
    int32_t xAxis, yAxis, secondary, action;
    CameraFollowState* camera;

    controls = Player_GetControlStateBuffer(playerId);
    if (controls->xAxis > 0)
        ++controls->xAxis;
    else if (controls->xAxis < 0)
        --controls->xAxis;
    if (controls->action > 0)
        ++controls->action;
    else if (controls->action < 0)
        --controls->action;
    if (controls->secondary > 0)
        ++controls->secondary;
    else if (controls->secondary < 0)
        --controls->secondary;
    if (controls->yAxis > 0)
        ++controls->yAxis;
    else if (controls->yAxis < 0)
        --controls->yAxis;
    xAxis = controls->xAxis;
    yAxis = controls->yAxis;
    secondary = controls->secondary;
    action = controls->action;
    camera = Player_GetWorldTransform(playerId);
    camera->camera_base_offset_x += action;
    camera->camera_base_offset_y += secondary;
    camera->camera_link_state += yAxis;
    camera->camera_base_zoom_z += xAxis;
}

//----- (00429330) --------------------------------------------------------
void Render_MapBlock(int gridX, int gridY, block_info* pBlockInfo, int depthOffset, uint8_t showLid)
{
    int32_t x0;
    int32_t x1;
    int32_t x2;
    int32_t x3;
    int32_t y0;
    int32_t y3;

    if (g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY].screenspace_x < g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_x
        && g_GridPerspectiveMatrixCache[g_TargetDepthOffset][gridX][gridY].screenspace_y >= g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_y)
    {
        Render_BlockWalls_EastWest(gridX, gridY, pBlockInfo, depthOffset);
        Render_BlockWalls_NorthSouth(gridX, gridY, pBlockInfo, depthOffset);
    }
    else
    {
        Render_BlockWalls_NorthSouth(gridX, gridY, pBlockInfo, 1);
        Render_BlockWalls_EastWest(gridX, gridY, pBlockInfo, 1);
    }
    if (pBlockInfo->lid && showLid)
    {
        x0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_x;
        x1 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY].screenspace_x;
        x2 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY + 1].screenspace_x;
        x3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY + 1].screenspace_x;
        y0 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX][gridY].screenspace_y;
        y3 = g_GridPerspectiveMatrixCache[g_ActiveDepthOffset][gridX + 1][gridY + 1].screenspace_y;
        g_ActiveColorPalettePtr = g_LidBlockPaletteCache[(uint8_t)pBlockInfo->lid][(pBlockInfo->type_map_ext & 0x18) >> 3];
        Gfx_SubmitFloorPrimitive(pBlockInfo->type_map, g_ActiveLidTexRegistry[(uint8_t)pBlockInfo->lid], x0, x1, x2, x3, y0, y3);
    }
}

//----- (00429730) --------------------------------------------------------
void Render_DispatchBlockGeometry(int32_t gridX, int32_t gridY, int32_t gridZ, block_info* blockInfo)
{
    switch ((int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].renderMode)
    {
    case 1u:
        Gfx_RenderBlockFaces(
            gridX,
            gridY,
            gridZ,
            blockInfo,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].heightScale,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].subStep);
        break;
    case 2u:
        Gfx_RenderSlopedBlockFaces(
            gridX,
            gridY,
            gridZ,
            blockInfo,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].heightScale,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].subStep);
        break;
    case 3u:
        Gfx_RenderDiagonalBlockFaces(
            gridX,
            gridY,
            gridZ,
            blockInfo,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].heightScale,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].subStep);
        break;
    case 4u:
        Gfx_RenderBlockSubdividedFaces(
            gridX,
            gridY,
            gridZ,
            blockInfo,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].heightScale,
            (int8_t)g_BlockShapeTable[(uint16_t)(blockInfo->type_map & 0x3F00) >> 8].subStep);
        break;
    default:
        return;
    }
}

//----- (00428B40) --------------------------------------------------------
void World_TileSectorBatchAndDraw()
{
    int32_t layer;
    int32_t gridX;
    block_info* block;
    block_info* below;
    int32_t mirrorX;
    int32_t mirrorY;
    int32_t gridY;
    LayerRenderBounds* bounds;

    Radar_BakePerspectiveProjectionMatrix(6, 1);
    g_ActiveDepthOffset = 1;
    layer = 5;
    do
    {
        if (g_ActiveDepthOffset)
        {
            g_ActiveDepthOffset = 0;
            g_TargetDepthOffset = 1;
        }
        else
        {
            g_ActiveDepthOffset = 1;
            g_TargetDepthOffset = 0;
        }
        Radar_BakePerspectiveProjectionMatrix(layer, g_ActiveDepthOffset);
        if (g_RenderSpritesEnabled)
            Sprite_DrawCategoryList(layer);
        if (g_RenderMapEnabled)
        {
            bounds = &g_LayerRenderBoundsTable[layer + 1];
            for (gridY = bounds->startGridY; bounds->endGridY > gridY; ++gridY)
            {
                for (gridX = bounds->startGridX; bounds->endGridX > gridX; ++gridX)
                {
                    block = Map_GetBlockAtCoords(gridX + g_ViewportState->min_visible_tile_x, gridY + g_ViewportState->min_visible_tile_y, layer);
                    if (block)
                    {
                        if ((block->type_map & 0x3F00) != 0)
                        {
                            Render_DispatchBlockGeometry(gridX, gridY, layer, block);
                            if (World_GetCurrentStyleIdForCity() == 1 && layer > 0)
                            {
                                below = Map_GetBlockAtCoords(gridX + g_ViewportState->min_visible_tile_x, gridY + g_ViewportState->min_visible_tile_y, layer - 1);
                                if (below && (below->type_map & 0x80))
                                    Render_MapBlock(gridX, gridY, below, layer, 0);
                            }
                        }
                        else if (block->type_map & 0x80)
                            Render_MapBlock(gridX, gridY, block, layer, 1);
                        else
                            Gfx_RenderFlatOpaqueTile(gridX, gridY, block, layer);
                    }
                    mirrorX = bounds->symmetricCenterX - gridX;
                    block = Map_GetBlockAtCoords(mirrorX + g_ViewportState->min_visible_tile_x, gridY + g_ViewportState->min_visible_tile_y, layer);
                    if (block)
                    {
                        if ((block->type_map & 0x3F00) != 0)
                        {
                            Render_DispatchBlockGeometry(mirrorX, gridY, layer, block);
                            if (World_GetCurrentStyleIdForCity() == 1 && layer > 0)
                            {
                                below = Map_GetBlockAtCoords(mirrorX + g_ViewportState->min_visible_tile_x, gridY + g_ViewportState->min_visible_tile_y, layer - 1);
                                if (below && (below->type_map & 0x80))
                                    Render_MapBlock(mirrorX, gridY, below, layer, 0);
                            }
                        }
                        else if (block->type_map & 0x80)
                            Render_MapBlock(mirrorX, gridY, block, layer, 1);
                        else
                            Gfx_RenderFlatOpaqueTile(mirrorX, gridY, block, layer);
                    }
                    mirrorY = bounds->symmetricCenterY - gridY;
                    block = Map_GetBlockAtCoords(gridX + g_ViewportState->min_visible_tile_x, mirrorY + g_ViewportState->min_visible_tile_y, layer);
                    if (block)
                    {
                        if ((block->type_map & 0x3F00) != 0)
                        {
                            Render_DispatchBlockGeometry(gridX, mirrorY, layer, block);
                            if (World_GetCurrentStyleIdForCity() == 1 && layer > 0)
                            {
                                below = Map_GetBlockAtCoords(gridX + g_ViewportState->min_visible_tile_x, mirrorY + g_ViewportState->min_visible_tile_y, layer - 1);
                                if (below && (below->type_map & 0x80))
                                    Render_MapBlock(gridX, mirrorY, below, layer, 0);
                            }
                        }
                        else if (block->type_map & 0x80)
                            Render_MapBlock(gridX, mirrorY, block, layer, 1);
                        else
                            Gfx_RenderFlatOpaqueTile(gridX, mirrorY, block, layer);
                    }
                    mirrorY = bounds->symmetricCenterY - gridY;
                    mirrorX = bounds->symmetricCenterX - gridX;
                    block = Map_GetBlockAtCoords(mirrorX + g_ViewportState->min_visible_tile_x, mirrorY + g_ViewportState->min_visible_tile_y, layer);
                    if (block)
                    {
                        if ((block->type_map & 0x3F00) != 0)
                        {
                            Render_DispatchBlockGeometry(mirrorX, mirrorY, layer, block);
                            if (World_GetCurrentStyleIdForCity() == 1 && layer > 0)
                            {
                                below = Map_GetBlockAtCoords(mirrorX + g_ViewportState->min_visible_tile_x, mirrorY + g_ViewportState->min_visible_tile_y, layer - 1);
                                if (below && (below->type_map & 0x80))
                                    Render_MapBlock(mirrorX, mirrorY, below, layer, 0);
                            }
                        }
                        else if (block->type_map & 0x80)
                            Render_MapBlock(mirrorX, mirrorY, block, layer, 1);
                        else
                            Gfx_RenderFlatOpaqueTile(mirrorX, mirrorY, block, layer);
                    }
                }
            }
        }
        --layer;
    } while (layer >= 0);
}
