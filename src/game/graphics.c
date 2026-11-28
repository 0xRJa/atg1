#include "graphics.h"
#include "styleanim.h"
#include "text.h"
#include "system.h"
#include "mempool.h"
#include "carinfo.h"
#include "fx.h"
#include "objinfo.h"
#include "files.h"
#include "gfx.h"
#include "map.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign_game.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int g_SpriteGraphicsDataByteSize = 32768;
char g_IsPaletteBufferAllocated = '\0';
char g_StyleFileReadState = '\0';

int g_SelectedStyleNumberForLevelNumber;
uint8_t G_CurrentSystemPriority;

int g_IsTileBankAllocated = 0;
int g_IsSpriteBankAllocated = 0;
int g_IsInterfaceAllocated = 0;

int g_CanvasTotalPixels;
int g_CanvasWidth;
int g_CanvasHeight;
int g_CanvasTotalDwords;
void* g_CanvasBufferPtr;

int g_EngineViewportWidth = 0;
void* g_EngineViewportBufferPtr = NULL;

void* g_pTileTextureBankRawPtr; // idb

uint8_t* g_TileGraphicsBuffer; // idb
uint8_t* g_pSpriteGraphicsBuffer;
void* g_pRawTextureBufferPool; // idb
int16_t g_SideTexBase1;
int g_HardwareTotalClutPages;

int g_PageCount_LidBlocks; // idb
int g_PageCount_AuxBlocks;

void* g_pInterfaceGraphicsPoolRawPtr; // idb
int g_HardwareBaseClutPages;
int16_t g_SideTexBase0;
int g_TextureBufferByteSize;
int g_TotalStylePagesCount;

int16_t* g_pPaletteIndexBuffer;
void* g_pSpriteTextureBankRawPtr; // idb
int g_PageCount_SideBlocks; // idb

int16_t g_LidTexBase0;

int16_t g_ActiveLidTexRegistry[256];
int16_t g_ActiveSideTexRegistry[256];

int g_VramHardwareMemoryOffset;

uint8_t* g_SpriteBufferMemoryPtr;
uint8_t* g_VramTexCacheBasePtr;

uint8_t* g_pAlignedTileGraphicsBuffer;

//----- (004267F0) --------------------------------------------------------
void Mgl_Engine_SetRenderTargetCanvas(int width, int height, void* pPixelBuffer)
{
    g_CanvasWidth = width;
    g_CanvasHeight = height;
    g_CanvasTotalPixels = width * height;
    g_CanvasTotalDwords = width * height / 4;
    g_CanvasBufferPtr = pPixelBuffer;
    g_EngineViewportWidth = width;
    g_EngineViewportBufferPtr = pPixelBuffer;
}

//----- (00426830) --------------------------------------------------------
void Graphics_PaletteConvertAndReload()
{
    int32_t count;
    uint8_t* p;
    uint32_t pixel;

    if (g_SrcShift_Red != g_Cache_SrcShift_Red
        || g_DstShift_Red != g_Cache_DstShift_Red
        || g_SrcShift_Green != g_Cache_SrcShift_Green
        || g_DstShift_Green != g_Cache_DstShift_Green
        || g_Cache_SrcShift_Blue != g_SrcShift_Blue
        || g_Cache_DstShift_Blue != g_DstShift_Blue)
    {
        if (g_StyleFileReadState)
        {
            style_header_24bit header;

            sprintf(g_szStringScratchpad, "..\\gtadata\\style%03d.g24", g_SelectedStyleNumberForLevelNumber);
            File_SetCurrentGlobalReaderFile(g_szStringScratchpad);
            File_Read(&header, 64);
            File_SkipBytes((header.side_size + header.lid_size + header.aux_size + 0x3FFF) & 0xFFFFC000);
            File_SkipBytes(header.anim_size);
            File_Read(g_pRawTextureBufferPool, g_TextureBufferByteSize);
#ifdef ATG_ENHANCEMENTS
            /* Host reload adaptation: reapply shading from gta_uk.exe 0044B7C0/0044B920 before conversion. */
            Campaign_ApplyStylePaletteShading(header.side_size / 4096, header.lid_size / 4096, header.aux_size / 4096);
#endif
            File_Close();
        }
        count = g_TextureBufferByteSize / 4;
        if (count > 0)
        {
            p = (uint8_t*)g_pRawTextureBufferPool + 2;
            do
            {
                int32_t channel;
                pixel = (uint8_t)(p[-1] >> g_SrcShift_Green) << g_DstShift_Green;
                channel = (uint8_t)(p[0] >> g_SrcShift_Red);
                pixel |= channel <<= g_DstShift_Red;
                channel = (uint8_t)(p[-2] >> g_SrcShift_Blue);
                pixel |= channel <<= g_DstShift_Blue;
                p[-2] = (uint8_t)pixel;
                p[-1] = (uint8_t)(pixel >> 8);
                p[0] = (uint8_t)(pixel >> 16);
                p[1] = (uint8_t)(pixel >> 24);
                p += 4;
            } while (--count);
        }
        g_Cache_SrcShift_Red = g_SrcShift_Red;
        g_Cache_DstShift_Red = g_DstShift_Red;
        g_Cache_SrcShift_Green = g_SrcShift_Green;
        g_Cache_DstShift_Green = g_DstShift_Green;
        g_StyleFileReadState = 1;
        g_Cache_SrcShift_Blue = g_SrcShift_Blue;
        g_Cache_DstShift_Blue = g_DstShift_Blue;
    }
}

//----- (00426A20) --------------------------------------------------------
int World_GetCurrentStyleIdForCity()
{
    return g_SelectedStyleNumberForLevelNumber;
}

//----- (00426A30) --------------------------------------------------------
void Game_SetActiveMissionZero()
{
    G_CurrentSystemPriority = 0;
    g_SelectedStyleNumberForLevelNumber = 0;
}

static __inline void Game_SetSelectedStyleNumberInline(int32_t styleNumber, uint8_t systemPriority)
{
    if (G_CurrentSystemPriority <= systemPriority)
    {
        if (styleNumber)
        {
            g_SelectedStyleNumberForLevelNumber = styleNumber;
            G_CurrentSystemPriority = systemPriority;
        }
    }
}

//----- (00426A40) --------------------------------------------------------
void Game_SetSelectedStyleNumber(int32_t styleNumber, uint8_t systemPriority)
{
    Game_SetSelectedStyleNumberInline(styleNumber, systemPriority);
}

//----- (00426A70) --------------------------------------------------------
uint8_t* Gfx_LoadStyleFile(int32_t cityId)
{
    int32_t blockDataSize;
    uint8_t* pMapGeometryBuffer;
    int32_t i;
    uint8_t* pSpriteAndClutPool;
    uint8_t* pAnimScriptBuffer;
    uint8_t* pGraphicsBlock;
    uint32_t mapDataAlignedSize;
    uint32_t clutAlignedSize;
    uint8_t* pCarInfo;
    style_header_24bit styleHeader;
    uint8_t* pObjectInfo;

    if (!cityId)
        cityId = 1;
    sprintf(g_szStringScratchpad, "..\\gtadata\\style%03d.g24", cityId);
    File_SetCurrentGlobalReaderFile(g_szStringScratchpad);
    File_Read(&styleHeader, 64);
    if (styleHeader.version_code != 336)
        sys_FatalEngineError(ERR_INCORRECT_FILE_VERSION, 103, (int16_t)styleHeader.version_code + 22020096);
    blockDataSize = styleHeader.side_size + styleHeader.lid_size + styleHeader.aux_size;
    if (blockDataSize > 1638400)
        sys_FatalEngineError(ERR_GROUND_BLOCKS_EXCEEDS_MAX, 18, blockDataSize - 1638400);
    mapDataAlignedSize = (styleHeader.side_size + styleHeader.lid_size + styleHeader.aux_size + 0x3FFF) & 0xFFFFC000;
    pGraphicsBlock = Gfx_AllocateGraphicsMemoryBlock(
        styleHeader.anim_size + g_SpriteGraphicsDataByteSize + 0x1A0000,
        &g_pTileTextureBankRawPtr);
    g_TileGraphicsBuffer = pGraphicsBlock;
    g_pSpriteGraphicsBuffer = pGraphicsBlock + 0x1A0000;
    pMapGeometryBuffer = pGraphicsBlock + 0x10000;
    g_IsTileBankAllocated = 1;
    pAnimScriptBuffer = g_pSpriteGraphicsBuffer + g_SpriteGraphicsDataByteSize;
    g_pPaletteIndexBuffer = (int16_t*)sys_malloc(styleHeader.palette_index_size);
    clutAlignedSize = (styleHeader.clut_size + 0xFFFF) & 0xFFFF0000;
    g_IsPaletteBufferAllocated = 1;
    pSpriteAndClutPool = Gfx_AllocateGraphicsMemoryBlock(
        styleHeader.object_info_size + clutAlignedSize + styleHeader.car_size,
        &g_pSpriteTextureBankRawPtr);
    g_VramTexCacheBasePtr = pSpriteAndClutPool;
    g_IsSpriteBankAllocated = 1;
    pObjectInfo = pSpriteAndClutPool + clutAlignedSize;
    pCarInfo = pObjectInfo + styleHeader.object_info_size;
    g_SpriteBufferMemoryPtr = Gfx_AllocateGraphicsMemoryBlock(
        styleHeader.sprite_graphics_size + styleHeader.sprite_numbers_size + styleHeader.sprite_info_size + 0x10000,
        &g_pInterfaceGraphicsPoolRawPtr);
    g_IsInterfaceAllocated = 1;
    File_Read(pMapGeometryBuffer, mapDataAlignedSize);
    File_Read(pAnimScriptBuffer, styleHeader.anim_size);
    File_Read(pSpriteAndClutPool, clutAlignedSize);
    File_Read(g_pPaletteIndexBuffer, styleHeader.palette_index_size);
#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 0044B7C0/0044B920 generate lid and animated-water shade palettes. */
    Campaign_ApplyStylePaletteShading(styleHeader.side_size / 4096,
        styleHeader.lid_size / 4096, styleHeader.aux_size / 4096);
#endif
    File_Read(pObjectInfo, styleHeader.object_info_size);
    File_Read(pCarInfo, styleHeader.car_size);
    g_TextureBufferByteSize = clutAlignedSize;
    g_pRawTextureBufferPool = g_VramTexCacheBasePtr;
    g_Cache_SrcShift_Red = 0;
    g_Cache_DstShift_Red = 0;
    g_Cache_SrcShift_Green = 0;
    g_Cache_DstShift_Green = 0;
    g_Cache_SrcShift_Blue = 0;
    g_Cache_DstShift_Blue = 0;
    g_StyleFileReadState = 0;
    g_PageCount_SideBlocks = styleHeader.side_size / 4096;
    if (styleHeader.side_size % 4096)
        sys_FatalEngineError(ERR_GROUND_BLOCK_DATA_INVALID_SIZE, 103, styleHeader.side_size);
    g_PageCount_LidBlocks = styleHeader.lid_size / 4096;
    if (styleHeader.lid_size % 4096)
        sys_FatalEngineError(ERR_GROUND_BLOCK_DATA_INVALID_SIZE, 103, styleHeader.lid_size);
    g_PageCount_AuxBlocks = styleHeader.aux_size / 4096;
    if (styleHeader.aux_size % 4096)
        sys_FatalEngineError(ERR_GROUND_BLOCK_DATA_INVALID_SIZE, 103, styleHeader.aux_size);
    g_TotalStylePagesCount = 4 * (g_PageCount_AuxBlocks + g_PageCount_LidBlocks + g_PageCount_SideBlocks);
    g_SideTexBase0 = 0;
    g_SideTexBase1 = g_PageCount_SideBlocks;
    g_LidTexBase0 = g_PageCount_SideBlocks + g_PageCount_LidBlocks;
    Gfx_InitializeSidePageTables(g_PageCount_SideBlocks);
    Gfx_InitializeLidPageTables(g_PageCount_LidBlocks, g_PageCount_SideBlocks);
    Gfx_InitializeAuxPageTables(g_PageCount_AuxBlocks, g_PageCount_LidBlocks + g_PageCount_SideBlocks);
    for (i = 0; i < g_PageCount_SideBlocks; i++)
        g_ActiveSideTexRegistry[i] = g_SideTexBase0 + i;
    for (i = 0; i < g_PageCount_LidBlocks; i++)
        g_ActiveLidTexRegistry[i] = g_SideTexBase1 + i;
    Style_ParseAnimations(pAnimScriptBuffer);
    Style_ParseSprites(
        styleHeader.sprite_info_size,
        styleHeader.sprite_graphics_size,
        styleHeader.sprite_numbers_size,
        g_SpriteBufferMemoryPtr);
    Style_ParseObjectInfo((object_info_struct*)pObjectInfo, styleHeader.object_info_size);
    Style_ParseCarInfo((car_info_struct*)pCarInfo, styleHeader.car_size);
    g_HardwareBaseClutPages = (styleHeader.tileclut_size + styleHeader.spriteclut_size) / 1024;
    g_VramHardwareMemoryOffset = g_HardwareBaseClutPages + 12 * g_StyleCarCount;
    g_HardwareTotalClutPages = (styleHeader.tileclut_size + styleHeader.spriteclut_size + styleHeader.newcarclut_size) / 1024;
    Gfx_InitializeColorLookupTables(g_HardwareTotalClutPages);
    File_Close();
    g_pAlignedTileGraphicsBuffer = g_TileGraphicsBuffer;
    Gfx_Vram_RegisterMapTextureArena(g_TileGraphicsBuffer, 0.5);
    Gfx_Vram_LoadTileAnimationFrames(pMapGeometryBuffer, g_pSpriteGraphicsBuffer, g_SpriteGraphicsDataByteSize / 4096, 0);
    Gfx_ActivateStylePalette(cityId);
    return pSpriteAndClutPool;
}

//----- (00426EF0) --------------------------------------------------------
void Gfx_LoadStyleForCurrentMap()
{
    if (!g_SelectedStyleNumberForLevelNumber)
        sys_FatalEngineError(ERR_STYLE_NUMBER_NOT_SPECIFIED, 18, 0);

    Gfx_LoadStyleFile(g_SelectedStyleNumberForLevelNumber);
}

//----- (00426F20) --------------------------------------------------------
void Gfx_FreeLevelGraphics()
{
    if (g_IsTileBankAllocated)
    {
        free(g_pTileTextureBankRawPtr);
        g_IsTileBankAllocated = 0;
    }
    if (g_IsSpriteBankAllocated)
    {
        free(g_pSpriteTextureBankRawPtr);
        g_IsSpriteBankAllocated = 0;
    }
    if (g_IsInterfaceAllocated)
    {
        free(g_pInterfaceGraphicsPoolRawPtr);
        g_IsInterfaceAllocated = 0;
    }
    if (g_IsPaletteBufferAllocated)
    {
        free(g_pPaletteIndexBuffer);
        g_IsPaletteBufferAllocated = 0;
    }
}

//----- (00426FB0) --------------------------------------------------------
void Animation_LinkTextureOffsets(uint8_t dynamicIndex, uint32_t textureAreaType, uint8_t originalTexureId, int32_t animProfile)
{
    switch (textureAreaType)
    {
    case 0:
        switch (animProfile)
        {
        case 0:
            g_ActiveSideTexRegistry[dynamicIndex] = originalTexureId + g_SideTexBase0;
            break;
        case 1:
            g_ActiveSideTexRegistry[dynamicIndex] = originalTexureId + g_SideTexBase1;
            break;
        case 2:
            g_ActiveSideTexRegistry[dynamicIndex] = originalTexureId + g_LidTexBase0;
            break;
        }
        Animation_RegisterSideCallback(dynamicIndex, animProfile, originalTexureId);
        return;
    case 1:
        switch (animProfile)
        {
        case 0:
            g_ActiveLidTexRegistry[dynamicIndex] = originalTexureId + g_SideTexBase0;
            break;
        case 1:
            g_ActiveLidTexRegistry[dynamicIndex] = originalTexureId + g_SideTexBase1;
            break;
        case 2:
            g_ActiveLidTexRegistry[dynamicIndex] = originalTexureId + g_LidTexBase0;
            break;
        }
        Animation_RegisterLidCallback(dynamicIndex, animProfile, originalTexureId);
        return;
    default:
        sys_FatalEngineError(ERR_BAD_AREA, 346, textureAreaType);
        return;
    }
}

//----- (004270B0) --------------------------------------------------------
uint8_t Map_Tiles_GetNextLidIndex()
{
    if (g_PageCount_LidBlocks >= 256)
        sys_FatalEngineError(ERR_OUT_OF_LIDS, 74, 0);
    return g_PageCount_LidBlocks++;
}

//----- (004270E0) --------------------------------------------------------
uint8_t Map_Tiles_GetNextBlockIndex()
{
    if (g_PageCount_SideBlocks >= 256)
        sys_FatalEngineError(ERR_OUT_OF_SIDES, 75, 0);
    return g_PageCount_SideBlocks++;
}

