#include "gfx.h"
#include "graphics.h"
#include "globals.h"
#include <string.h>
#include <stdio.h>

#ifdef ATG_ENHANCEMENTS
#include "hw_render.h"
#endif

/* Wall spans look up a scanline before Y-clip. Off-screen interpolators can be
   negative or past the canvas; keep the table access in range. The clip test
   still uses the unclamped Y so the column is skipped rather than drawn. */
static uint8_t* Gfx_GetScanline(int y)
{
    if ((unsigned)y >= (unsigned)SCANLINE_TABLE_SIZE)
        y = 0;
    return g_ScanlineBufferTable[y];
}

GfxRenderState g_GfxRenderState =
{
  0,
  NULL,
  0,
  NULL,
  { 0, 0, 0, 0 },
  0,
  0,
  0,
  0,
  0u,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0u,
  0u,
  0u
};

GlobalRenderState g_RenderState =
{
  0,
  0,
  0,
  0,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0,
  0,
  0,
  0,
  0,
  0,
  { 0 },
  0u,
  0,
  0,
  0,
  0,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0u,
  0,
  0,
  0,
  0,
  NULL,
  NULL,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0,
  0u,
  0u,
  0u,
  0u,
  0u,
  0,
  0,
  0,
  0
};

int g_TotalVramAnimCount;
int g_DepthScaleTable[4096];

ActivePrimitiveBuffer2* g_ActivePrimitiveBuffer;

int16_t g_PrimBounds_MinY_Idx;
uint16_t g_Rasterizer_RightEdgeIdx;
uint16_t g_Rasterizer_LeftEdgeIdx;
int16_t g_Rasterizer_EdgeDirection;
int16_t g_ClipMinX = 0;
int16_t g_ClipMaxX = 319;
int16_t g_ClipMinY = 0;
int16_t g_ClipMaxY = 199;
int g_Accum_LeftEdge_Y = 0;
int g_Accum_RightEdge_Y = 0;
int g_LeftEdge_dYdX = 0;
int g_RightEdge_dYdX = 0;
int g_Accum_LeftEdge_V = 0;
int g_Accum_LeftEdge_U = 0;
Fixed16Shifted g_Accum_RightEdge_V = { { 0, 0u } };
Fixed16Shifted g_Accum_RightEdge_U = { { 0, 0u } };
int g_LeftEdge_dUdX = 0;
int g_RightEdge_dUdX = 0;
int g_LeftEdge_dVdX = 0;
int g_RightEdge_dVdX = 0;
int g_Accum_LeftEdge_V2 = 0;
int g_Accum_LeftEdge_U2 = 0;
int g_Accum_RightEdge_V2 = 0;
int g_Accum_RightEdge_U2 = 0;
int g_LeftEdge_dUdX2 = 0;
int g_RightEdge_dUdX2 = 0;
int g_LeftEdge_dVdX2 = 0;
int g_RightEdge_dVdX2 = 0;
int g_Accum_LeftEdge_Y2 = 0;
int g_Accum_RightEdge_Y2 = 0;
int g_LeftEdge_dYdX2 = 0;
int g_RightEdge_dYdX2 = 0;
FixedUnion g_Column_CurrentU = { 0 };
FixedUnion g_Column_CurrentV = { 0 };
Fixed16Shifted g_Column_dUdY = { { 0, 0u } };
Fixed16Shifted g_Column_dVdY = { { 0, 0u } };
uint8_t* g_ActivePaletteBuffer16 = NULL;
int g_RightEdge_TargetX = 0;
int g_LeftEdge_TargetX = 0;
int g_RasterizerCurrentX = 0;
int g_Rasterizer_ClampBoundX = 0;
int g_Column_HeightCounter = 0;

uint8_t* g_ActiveTexturePtr;
int32_t g_ActiveTexOriginU;
int32_t g_ActiveTexOriginV;

uint8_t* g_VramStyleGraphicsOffset;
vram_anim_node* g_VramAnimPoolTail;
vram_anim_node* g_VramAnimCacheTable[384];
vram_anim_node* g_VramAnimPoolHead;
int16_t g_PrimBounds_MaxY_Idx;
vram_anim_node g_VramAnimNodes[384];
int g_VramAnimCacheHitCounters[384];
int32_t g_RenderingViewportClipLeft;
int32_t g_RenderingViewportClipRight;
int32_t g_RenderingViewportClipTop;
int32_t g_RenderingViewportClipBottom;
PrimitiveRecord g_UnusedPrimitiveRecord[32];
char g_UnusedPrimitiveParam2;
char g_UnusedPrimitiveParam3;
int g_UnusedPrimitiveParam1;
int16_t g_PrimBounds_MinX_Idx;
int g_VramGlobalCacheMisses;
int g_VramGlobalCacheHits;
int16_t g_PrimBounds_MaxX_Idx;
uint8_t g_UnusedPrimitiveRecordCurIndex;
int g_VramAnimCacheMissCounters[384];

//----- (004AB304) --------------------------------------------------------
void Gfx_BlitAndRotate64x64Tile()
{
    uint8_t* pPixelSource; // edi
    uint8_t* pSourceRightEdge; // esi
    int v2; // ecx
    unsigned int v3; // eax
    unsigned int v4; // eax
    unsigned int v5; // eax
    unsigned int v6; // eax
    unsigned int v7; // eax
    unsigned int v8; // eax
    unsigned int v9; // eax
    unsigned int v10; // eax
    unsigned int v11; // eax
    unsigned int v12; // eax
    unsigned int v13; // eax
    unsigned int v14; // eax
    unsigned int v15; // eax
    unsigned int v16; // eax
    unsigned int v17; // eax
    unsigned int v18; // eax

    pPixelSource = g_RenderState.pPixelSource;
    pSourceRightEdge = g_RenderState.pSourceRightEdge;
    v2 = 64;
    // TODO:
    // // Process 64 pixels per row in blocks of 4 pixels (16 dwords)
    //         for (int i = 0; i < 16; i++)
    //         {
    //             uint32_t pixels = *pSrc32++;

    //             // Write 4 horizontal pixels vertically down the 256-byte pitched destination
    //             pDest[0]   = (uint8_t)(pixels);
    //             pDest[256] = (uint8_t)(pixels >> 8);
    //             pDest[512] = (uint8_t)(pixels >> 16);
    //             pDest[768] = (uint8_t)(pixels >> 24);

    //             pDest += 1024; // Advance down by 4 rows (4 * 256 bytes)
    //         }
    do
    {
        v3 = *(int*)pPixelSource;
        *pSourceRightEdge = *(int*)pPixelSource;
        pSourceRightEdge[256] = BYTE1(v3);
        v3 >>= 16;
        pSourceRightEdge[512] = v3;
        pSourceRightEdge[768] = BYTE1(v3);
        v4 = *((int*)pPixelSource + 1);
        pSourceRightEdge[1024] = v4;
        pSourceRightEdge[1280] = BYTE1(v4);
        v4 >>= 16;
        pSourceRightEdge[1536] = v4;
        pSourceRightEdge[1792] = BYTE1(v4);
        v5 = *((int*)pPixelSource + 2);
        pSourceRightEdge[2048] = v5;
        pSourceRightEdge[2304] = BYTE1(v5);
        v5 >>= 16;
        pSourceRightEdge[2560] = v5;
        pSourceRightEdge[2816] = BYTE1(v5);
        v6 = *((int*)pPixelSource + 3);
        pSourceRightEdge[3072] = v6;
        pSourceRightEdge[3328] = BYTE1(v6);
        v6 >>= 16;
        pSourceRightEdge[3584] = v6;
        pSourceRightEdge[3840] = BYTE1(v6);
        v7 = *((int*)pPixelSource + 4);
        pSourceRightEdge[4096] = v7;
        pSourceRightEdge[4352] = BYTE1(v7);
        v7 >>= 16;
        pSourceRightEdge[4608] = v7;
        pSourceRightEdge[4864] = BYTE1(v7);
        v8 = *((int*)pPixelSource + 5);
        pSourceRightEdge[5120] = v8;
        pSourceRightEdge[5376] = BYTE1(v8);
        v8 >>= 16;
        pSourceRightEdge[5632] = v8;
        pSourceRightEdge[5888] = BYTE1(v8);
        v9 = *((int*)pPixelSource + 6);
        pSourceRightEdge[6144] = v9;
        pSourceRightEdge[6400] = BYTE1(v9);
        v9 >>= 16;
        pSourceRightEdge[6656] = v9;
        pSourceRightEdge[6912] = BYTE1(v9);
        v10 = *((int*)pPixelSource + 7);
        pSourceRightEdge[7168] = v10;
        pSourceRightEdge[7424] = BYTE1(v10);
        v10 >>= 16;
        pSourceRightEdge[7680] = v10;
        pSourceRightEdge[7936] = BYTE1(v10);
        v11 = *((int*)pPixelSource + 8);
        pSourceRightEdge[0x2000] = v11;
        pSourceRightEdge[8448] = BYTE1(v11);
        v11 >>= 16;
        pSourceRightEdge[8704] = v11;
        pSourceRightEdge[8960] = BYTE1(v11);
        v12 = *((int*)pPixelSource + 9);
        pSourceRightEdge[9216] = v12;
        pSourceRightEdge[9472] = BYTE1(v12);
        v12 >>= 16;
        pSourceRightEdge[9728] = v12;
        pSourceRightEdge[9984] = BYTE1(v12);
        v13 = *((int*)pPixelSource + 10);
        pSourceRightEdge[10240] = v13;
        pSourceRightEdge[10496] = BYTE1(v13);
        v13 >>= 16;
        pSourceRightEdge[10752] = v13;
        pSourceRightEdge[11008] = BYTE1(v13);
        v14 = *((int*)pPixelSource + 11);
        pSourceRightEdge[11264] = v14;
        pSourceRightEdge[11520] = BYTE1(v14);
        v14 >>= 16;
        pSourceRightEdge[11776] = v14;
        pSourceRightEdge[12032] = BYTE1(v14);
        v15 = *((int*)pPixelSource + 12);
        pSourceRightEdge[12288] = v15;
        pSourceRightEdge[12544] = BYTE1(v15);
        v15 >>= 16;
        pSourceRightEdge[12800] = v15;
        pSourceRightEdge[13056] = BYTE1(v15);
        v16 = *((int*)pPixelSource + 13);
        pSourceRightEdge[13312] = v16;
        pSourceRightEdge[13568] = BYTE1(v16);
        v16 >>= 16;
        pSourceRightEdge[13824] = v16;
        pSourceRightEdge[14080] = BYTE1(v16);
        v17 = *((int*)pPixelSource + 14);
        pSourceRightEdge[14336] = v17;
        pSourceRightEdge[14592] = BYTE1(v17);
        v17 >>= 16;
        pSourceRightEdge[14848] = v17;
        pSourceRightEdge[15104] = BYTE1(v17);
        v18 = *((int*)pPixelSource + 15);
        pSourceRightEdge[15360] = v18;
        pSourceRightEdge[15616] = BYTE1(v18);
        v18 >>= 16;
        pSourceRightEdge[15872] = v18;
        pSourceRightEdge[16128] = BYTE1(v18);
        --pSourceRightEdge;
        pPixelSource += 256;
        --v2;
    } while (v2);
}

//----- (004AA5A8) --------------------------------------------------------
void Gfx_RasterizeGlyphPrimitive16BPP()
{
    int v0; // eax
    int v1; // ebx
    int x; // eax
    int v3; // ecx
    int y; // eax
    int v5; // eax
    int v6; // edx
    int v7; // ecx
    int fixedAccumulatorY; // eax
    int v9; // eax
    int v10; // edx
    int textureWidth; // ecx
    int v12; // eax
    int v13; // edx
    int v14; // ebx
    int textureHeight; // ecx
    uint8_t* v16; // ebx
    int fixedStepY; // edx
    unsigned int v18; // esi
    int v19; // ecx
    uint8_t* v20; // edi
    uint8_t* v21; // eax
    int v22; // ebp

    LOWORD(v0) = g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedAccumulatorY = (v0 << 16) + 0x8000;
    g_GfxRenderState.baseLight = g_ActivePrimitiveBuffer->vertex_light[0];
    g_GfxRenderState.textureWidth = g_ActivePrimitiveBuffer->tex1[1].u - g_ActivePrimitiveBuffer->tex1[0].u + 1;
    g_Column_HeightCounter = g_GfxRenderState.textureWidth;
    x = (uint16_t)g_ActivePrimitiveBuffer->coords[1].x;
    LOWORD(x) = x - g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedStepY = (x << 16) / g_GfxRenderState.textureWidth;
    g_GfxRenderState.textureHeight = g_ActivePrimitiveBuffer->tex1[1].v - g_ActivePrimitiveBuffer->tex1[0].v;
    v3 = g_GfxRenderState.textureHeight++;
    y = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    LOWORD(y) = y - g_ActivePrimitiveBuffer->coords[0].y;
    g_GfxRenderState.fixedStepX = (y << 16) / v3;
    v5 = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    if ((int16_t)v5 > g_ClipMaxY)
        LOWORD(v5) = g_ClipMaxY;
    g_Rasterizer_ClampBoundX = (v5 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[1].x > g_ClipMaxX)
    {
        v6 = 1;
        LOWORD(v1) = g_ClipMaxX + 1;
        v1 <<= 16;
        v7 = g_Column_HeightCounter;
        fixedAccumulatorY = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            fixedAccumulatorY += g_GfxRenderState.fixedStepY;
            if (fixedAccumulatorY >= v1)
                break;
            ++v6;
            --v7;
        } while (v7);
        g_Column_HeightCounter = v6;
    }
    g_RasterizerCurrentX = 0;
    HIWORD(v9) = 0;
    if (g_ActivePrimitiveBuffer->coords[0].x < g_ClipMinX)
    {
        v10 = 1;
        LOWORD(v1) = g_ClipMinX;
        v1 <<= 16;
        textureWidth = g_GfxRenderState.textureWidth;
        v9 = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            v9 += g_GfxRenderState.fixedStepY;
            if (v9 >= v1)
                break;
            ++v10;
            --textureWidth;
        } while (textureWidth);
        g_Column_HeightCounter -= v10;
        g_GfxRenderState.fixedAccumulatorY = v9;
        g_RasterizerCurrentX = v10;
    }
    LOWORD(v9) = g_ActivePrimitiveBuffer->coords[0].y;
    v12 = (v9 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[0].y < g_ClipMinY)
    {
        v13 = 1;
        LOWORD(v1) = g_ClipMinY;
        v14 = v1 << 16;
        textureHeight = g_GfxRenderState.textureHeight;
        do
        {
            g_RasterizerCurrentX += g_GfxRenderState.textureWidth;
            v12 += g_GfxRenderState.fixedStepX;
            if (v12 >= v14)
                break;
            ++v13;
            --textureHeight;
        } while (textureHeight);
    }
    g_GfxRenderState.fixedAccumulatorX = v12;
    g_GfxRenderState.textelStridePadding = g_GfxRenderState.textureWidth - g_Column_HeightCounter;
    v16 = &g_ActivePrimitiveBuffer->srcTexelPtr[g_RasterizerCurrentX];
    g_GfxRenderState.currentPixelY = HIWORD(g_GfxRenderState.fixedAccumulatorY);
    fixedStepY = g_GfxRenderState.fixedStepY;
    if (v12 < g_Rasterizer_ClampBoundX && g_Column_HeightCounter > 0)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        do
        {
            v18 = g_GfxRenderState.currentPixelY << 16;
            v19 = g_Column_HeightCounter;
            v20 = g_ScanlineBufferTable[HIWORD(g_GfxRenderState.fixedAccumulatorX)];
            v21 = g_ActivePaletteBuffer16;
            v22 = 2 * LOWORD(g_GfxRenderState.currentPixelY);
            do
            {
                if (*v16)
                {
                    BYTE1(v21) = *v16;
                    *(short*)&v20[v22] = *(short*)v21;
                }
                v18 += fixedStepY;
                ++v16;
                v22 = 2 * HIWORD(v18);
                v21 = g_ActivePaletteBuffer16;
            } while (v19-- > 1);
            v16 += g_GfxRenderState.textelStridePadding;
            g_GfxRenderState.fixedAccumulatorX += g_GfxRenderState.fixedStepX;
        } while (g_GfxRenderState.fixedAccumulatorX <= g_Rasterizer_ClampBoundX);
    }
}
// 4AA5B9: variable 'v0' is possibly undefined
// 4AA678: variable 'v1' is possibly undefined

//----- (004AA7F9) --------------------------------------------------------
void Gfx_RasterizeGlyphPrimitive32BPP()
{
    int v0; // eax
    int v1; // ebx
    int x; // eax
    int v3; // ecx
    int y; // eax
    int v5; // eax
    int v6; // edx
    int v7; // ecx
    int fixedAccumulatorY; // eax
    int v9; // eax
    int v10; // edx
    int textureWidth; // ecx
    int v12; // eax
    int v13; // edx
    int v14; // ebx
    int textureHeight; // ecx
    uint8_t* v16; // ebx
    int fixedStepY; // edx
    unsigned int v18; // esi
    int v19; // ecx
    uint8_t* v20; // edi
    uint8_t* v21; // eax
    int v22; // ebp

    LOWORD(v0) = g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedAccumulatorY = (v0 << 16) + 0x8000;
    g_GfxRenderState.baseLight = g_ActivePrimitiveBuffer->vertex_light[0];
    g_GfxRenderState.textureWidth = g_ActivePrimitiveBuffer->tex1[1].u - g_ActivePrimitiveBuffer->tex1[0].u + 1;
    g_Column_HeightCounter = g_GfxRenderState.textureWidth;
    x = (uint16_t)g_ActivePrimitiveBuffer->coords[1].x;
    LOWORD(x) = x - g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedStepY = (x << 16) / g_GfxRenderState.textureWidth;
    g_GfxRenderState.textureHeight = g_ActivePrimitiveBuffer->tex1[1].v - g_ActivePrimitiveBuffer->tex1[0].v;
    v3 = g_GfxRenderState.textureHeight++;
    y = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    LOWORD(y) = y - g_ActivePrimitiveBuffer->coords[0].y;
    g_GfxRenderState.fixedStepX = (y << 16) / v3;
    v5 = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    if ((int16_t)v5 > g_ClipMaxY)
        LOWORD(v5) = g_ClipMaxY;
    g_Rasterizer_ClampBoundX = (v5 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[1].x > g_ClipMaxX)
    {
        v6 = 1;
        LOWORD(v1) = g_ClipMaxX + 1;
        v1 <<= 16;
        v7 = g_Column_HeightCounter;
        fixedAccumulatorY = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            fixedAccumulatorY += g_GfxRenderState.fixedStepY;
            if (fixedAccumulatorY >= v1)
                break;
            ++v6;
            --v7;
        } while (v7);
        g_Column_HeightCounter = v6;
    }
    g_RasterizerCurrentX = 0;
    HIWORD(v9) = 0;
    if (g_ActivePrimitiveBuffer->coords[0].x < g_ClipMinX)
    {
        v10 = 1;
        LOWORD(v1) = g_ClipMinX;
        v1 <<= 16;
        textureWidth = g_GfxRenderState.textureWidth;
        v9 = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            v9 += g_GfxRenderState.fixedStepY;
            if (v9 >= v1)
                break;
            ++v10;
            --textureWidth;
        } while (textureWidth);
        g_Column_HeightCounter -= v10;
        g_GfxRenderState.fixedAccumulatorY = v9;
        g_RasterizerCurrentX = v10;
    }
    LOWORD(v9) = g_ActivePrimitiveBuffer->coords[0].y;
    v12 = (v9 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[0].y < g_ClipMinY)
    {
        v13 = 1;
        LOWORD(v1) = g_ClipMinY;
        v14 = v1 << 16;
        textureHeight = g_GfxRenderState.textureHeight;
        do
        {
            g_RasterizerCurrentX += g_GfxRenderState.textureWidth;
            v12 += g_GfxRenderState.fixedStepX;
            if (v12 >= v14)
                break;
            ++v13;
            --textureHeight;
        } while (textureHeight);
    }
    g_GfxRenderState.fixedAccumulatorX = v12;
    g_GfxRenderState.textelStridePadding = g_GfxRenderState.textureWidth - g_Column_HeightCounter;
    v16 = &g_ActivePrimitiveBuffer->srcTexelPtr[g_RasterizerCurrentX];
    g_GfxRenderState.currentPixelY = HIWORD(g_GfxRenderState.fixedAccumulatorY);
    fixedStepY = g_GfxRenderState.fixedStepY;
    if (v12 < g_Rasterizer_ClampBoundX && g_Column_HeightCounter > 0)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        do
        {
            v18 = g_GfxRenderState.currentPixelY << 16;
            v19 = g_Column_HeightCounter;
            v20 = g_ScanlineBufferTable[HIWORD(g_GfxRenderState.fixedAccumulatorX)];
            v21 = g_ActivePaletteBuffer16;
            v22 = 4 * LOWORD(g_GfxRenderState.currentPixelY);
            do
            {
                if (*v16)
                {
                    BYTE1(v21) = *v16;
                    *(int*)&v20[v22] = *(int*)v21;
                }
                v18 += fixedStepY;
                ++v16;
                v22 = 4 * HIWORD(v18);
                v21 = g_ActivePaletteBuffer16;
            } while (v19-- > 1);
            v16 += g_GfxRenderState.textelStridePadding;
            g_GfxRenderState.fixedAccumulatorX += g_GfxRenderState.fixedStepX;
        } while (g_GfxRenderState.fixedAccumulatorX <= g_Rasterizer_ClampBoundX);
    }
}
// 4AA80A: variable 'v0' is possibly undefined
// 4AA8C9: variable 'v1' is possibly undefined

//----- (004AB5E8) --------------------------------------------------------
void Gfx_RasterizeFloorSpan16Bit()
{
    int v0; // eax
    uint8_t* v1; // edx
    int clipStartY; // esi
    uint8_t* v3; // ebx
    uint8_t* v4; // edi
    int v5; // ecx
    int v6; // ebp
    int32_t v7; // eax
    int v8; // ebp
    uint8_t* v9; // edi
    int v10; // eax
    int v11; // ecx
    bool v12; // cf
    bool v13; // cc
    uint8_t* v14; // edi
    int v15; // ecx
    int v16; // ebp
    int32_t v17; // eax
    int v18; // ebp
    uint8_t* v19; // edi
    int v20; // eax
    int v21; // ecx

    if ((g_RenderState.v2_x >= g_RenderingViewportClipTop || g_RenderState.v2_y >= g_RenderingViewportClipTop)
        && (g_RenderState.v2_x <= g_RenderingViewportClipBottom || g_RenderState.v2_y <= g_RenderingViewportClipBottom)
        && (g_RenderState.v0_x <= g_RenderingViewportClipRight || g_RenderState.v1_x <= g_RenderingViewportClipRight)
        && (g_RenderState.v0_y >= g_RenderingViewportClipLeft || g_RenderState.v1_y >= g_RenderingViewportClipLeft))
    {
        g_RenderState.clipStartY = g_RenderState.v2_x;
        g_RenderState.clipEndY = g_RenderState.v2_y;
        v0 = g_RenderState.v2_y - g_RenderState.v2_x;
        if (g_RenderState.v2_y - g_RenderState.v2_x <= 0)
        {
            if (g_RenderState.v2_y == g_RenderState.v2_x)
            {
                g_RenderState.spanDirection1 = 0;
                v0 = 1;
            }
            else
            {
                g_RenderState.spanDirection1 = -1;
                v0 = g_RenderState.v2_x - g_RenderState.v2_y;
            }
        }
        else
        {
            g_RenderState.spanDirection1 = 1;
        }
        g_RenderState.depthScale = g_DepthScaleTable[v0];
        g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderState.clipEndY;
        g_RenderState.floorUStep = ((g_RenderState.v0_x - g_RenderState.v1_x) << 16) / v0;
        g_RenderState.floorVStep = ((g_RenderState.v1_y - g_RenderState.v0_y) << 16) / v0;
        g_RenderState.floorUAccum = (g_RenderState.v0_x << 16) + 0x8000;
        g_RenderState.floorVAccum = (g_RenderState.v0_y << 16) + 0x8000;
        g_RenderState.currentDepth = 0x8000;
        if (g_RenderState.v2_y < g_RenderingViewportClipTop)
            g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderingViewportClipTop;
        if (g_RenderState.v2_y > g_RenderingViewportClipBottom)
            g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderingViewportClipBottom;
        if (g_RenderState.v2_x < g_RenderingViewportClipTop)
        {
            g_RenderState.floorUAccum -= (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.floorUStep;
            g_RenderState.floorVAccum += (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.floorVStep;
            g_RenderState.currentDepth += (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.depthScale;
            g_RenderState.clipStartY = g_RenderingViewportClipTop;
        }
        if (g_RenderState.v2_x > g_RenderingViewportClipBottom)
        {
            g_RenderState.floorUAccum -= (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.floorUStep;
            g_RenderState.floorVAccum += (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.floorVStep;
            g_RenderState.currentDepth += (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.depthScale;
            g_RenderState.clipStartY = g_RenderingViewportClipBottom;
        }
        g_RenderState.currentDepth += g_RenderState.texOriginV;
        v1 = g_ActiveColorPalettePtr;
        clipStartY = g_RenderState.clipStartY;
        v3 = (uint8_t*)((uintptr_t)g_RenderState.pPixelSource & ~(uintptr_t)0xFFFF);
        HIWORD(v3) = HIWORD(g_RenderState.pPixelSource);
        if ((g_RenderState.renderFlags & 0x80) != 0)
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v14 = g_ScanlineBufferTable[clipStartY];
                v15 = g_RenderState.floorUAccum >> 16;
                v16 = g_RenderState.floorVAccum >> 16;
                v17 = g_DepthScaleTable[(g_RenderState.floorVAccum >> 16) - (g_RenderState.floorUAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v17 = -v17;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v17;
                if (v15 <= g_RenderingViewportClipRight && v16 >= g_RenderingViewportClipLeft)
                {
                    if (v15 < g_RenderingViewportClipLeft)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipLeft - v15) * v17;
                        v15 = g_RenderingViewportClipLeft;
                    }
                    if (v16 > g_RenderingViewportClipRight)
                        v16 = g_RenderingViewportClipRight;
                    v18 = v16 - v15;
                    v19 = &v14[2 * v15];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v20 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v21 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        v12 = __CFADD__(v20, v21);
                        v21 += v20;
                        BYTE1(v1) = *v3;
                        LOBYTE(v3) = v20 + v12 + (uint8_t)v3;
                        if (BYTE1(v1))
                            *(short*)v19 = *(short*)v1;
                        v19 += 2;
                        v13 = v18-- < 1;
                    } while (!v13);
                }
                clipStartY += g_RenderState.spanDirection1;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.floorUAccum -= g_RenderState.floorUStep;
                g_RenderState.floorVAccum += g_RenderState.floorVStep;
            } while (clipStartY != g_RenderState.floorLoopTarget);
        }
        else
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v4 = g_ScanlineBufferTable[clipStartY];
                v5 = g_RenderState.floorUAccum >> 16;
                v6 = g_RenderState.floorVAccum >> 16;
                v7 = g_DepthScaleTable[(g_RenderState.floorVAccum >> 16) - (g_RenderState.floorUAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v7 = -v7;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v7;
                if (v5 <= g_RenderingViewportClipRight && v6 >= g_RenderingViewportClipLeft)
                {
                    if (v5 < g_RenderingViewportClipLeft)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipLeft - v5) * v7;
                        v5 = g_RenderingViewportClipLeft;
                    }
                    if (v6 > g_RenderingViewportClipRight)
                        v6 = g_RenderingViewportClipRight;
                    v8 = v6 - v5;
                    v9 = &v4[2 * v5];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v10 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v11 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        v9 += 2;
                        BYTE1(v1) = *v3;
                        v12 = __CFADD__(v10, v11);
                        v11 += v10;
                        LOBYTE(v3) = v10 + v12 + (uint8_t)v3;
                        v13 = v8-- < 1;
                        *((short*)v9 - 1) = *(short*)v1;
                    } while (!v13);
                }
                clipStartY += g_RenderState.spanDirection1;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.floorUAccum -= g_RenderState.floorUStep;
                g_RenderState.floorVAccum += g_RenderState.floorVStep;
            } while (clipStartY != g_RenderState.floorLoopTarget);
        }
    }
}

//----- (004ABA38) --------------------------------------------------------
void Gfx_RasterizeSpan16Bit()
{
    int v0; // eax
    uint8_t* v1; // edx
    int clipStart; // esi
    uint8_t* v3; // ebx
    int v4; // ecx
    uint8_t* v5; // edi
    int v6; // ebp
    int32_t v7; // eax
    int v8; // ebp
    uint8_t* v9; // edi
    int v10; // eax
    int v11; // ecx
    bool v12; // cf
    bool v13; // cc
    int v14; // ecx
    uint8_t* v15; // edi
    int v16; // ebp
    int32_t v17; // eax
    int v18; // ebp
    uint8_t* v19; // edi
    int v20; // eax
    int v21; // ecx

    //todo: fix?
    int32_t scanlineIdx;

    if ((g_RenderState.v0_x >= g_RenderingViewportClipLeft || g_RenderState.v0_y >= g_RenderingViewportClipLeft)
        && (g_RenderState.v0_x <= g_RenderingViewportClipRight || g_RenderState.v0_y <= g_RenderingViewportClipRight)
        && (g_RenderState.v2_x <= g_RenderingViewportClipBottom || g_RenderState.v2_y <= g_RenderingViewportClipBottom)
        && (g_RenderState.v3_x >= g_RenderingViewportClipTop || g_RenderState.v3_y >= g_RenderingViewportClipTop))
    {
        g_RenderState.clipStart = g_RenderState.v0_x;
        g_RenderState.clipEnd = g_RenderState.v0_y;
        v0 = g_RenderState.v0_y - g_RenderState.v0_x;
        if (g_RenderState.v0_y - g_RenderState.v0_x <= 0)
        {
            if (g_RenderState.v0_y == g_RenderState.v0_x)
            {
                g_RenderState.spanDirection2 = 0;
                v0 = 1;
            }
            else
            {
                g_RenderState.spanDirection2 = -1;
                v0 = g_RenderState.v0_x - g_RenderState.v0_y;
            }
        }
        else
        {
            g_RenderState.spanDirection2 = 1;
        }
        g_RenderState.depthScale = g_DepthScaleTable[v0];
        g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderState.clipEnd;
        g_RenderState.uStep = ((g_RenderState.v2_y - g_RenderState.v2_x) << 16) / v0;
        g_RenderState.vStep = ((g_RenderState.v3_x - g_RenderState.v3_y) << 16) / v0;
        g_RenderState.uAccum = (g_RenderState.v2_x << 16) + 0x8000;
        g_RenderState.vAccum = (g_RenderState.v3_x << 16) + 0x8000;
        g_RenderState.currentDepth = 0x8000;
        if (g_RenderState.v0_y < g_RenderingViewportClipLeft)
            g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderingViewportClipLeft;
        if (g_RenderState.v0_y > g_RenderingViewportClipRight)
            g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderingViewportClipRight;
        if (g_RenderState.v0_x < g_RenderingViewportClipLeft)
        {
            g_RenderState.uAccum += (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.uStep;
            g_RenderState.vAccum -= (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.vStep;
            g_RenderState.currentDepth += (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.depthScale;
            g_RenderState.clipStart = g_RenderingViewportClipLeft;
        }
        if (g_RenderState.v0_x > g_RenderingViewportClipRight)
        {
            g_RenderState.uAccum += (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.uStep;
            g_RenderState.vAccum -= (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.vStep;
            g_RenderState.currentDepth += (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.depthScale;
            g_RenderState.clipStart = g_RenderingViewportClipRight;
        }
        g_RenderState.currentDepth += g_RenderState.texOriginV;
        v1 = g_ActiveColorPalettePtr;
        clipStart = g_RenderState.clipStart;
        v3 = (uint8_t*)((uintptr_t)g_RenderState.pPixelSource & ~(uintptr_t)0xFFFF);
        HIWORD(v3) = HIWORD(g_RenderState.pPixelSource);
        if ((g_RenderState.renderFlags & 0x80) != 0)
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v14 = g_RenderState.uAccum >> 16;

                //todo: fix
                scanlineIdx = g_RenderState.uAccum >> 16;
                v15 = Gfx_GetScanline(scanlineIdx);
                v16 = g_RenderState.vAccum >> 16;
                v17 = g_DepthScaleTable[(g_RenderState.vAccum >> 16) - (g_RenderState.uAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v17 = -v17;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v17;
                if (v14 <= g_RenderingViewportClipBottom && v16 >= g_RenderingViewportClipTop)
                {
                    if (v14 < g_RenderingViewportClipTop)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipTop - v14) * v17;
                        v14 = g_RenderingViewportClipTop;
                        v15 = g_ScanlineBufferTable[g_RenderingViewportClipTop];
                    }
                    if (v16 > g_RenderingViewportClipBottom)
                        v16 = g_RenderingViewportClipBottom;
                    v18 = v16 - v14;
                    v19 = &v15[2 * clipStart];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v20 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v21 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        v12 = __CFADD__(v20, v21);
                        v21 += v20;
                        BYTE1(v1) = *v3;
                        LOBYTE(v3) = v20 + v12 + (uint8_t)v3;
                        if (BYTE1(v1))
                            *(short*)v19 = *(short*)v1;
                        v19 += g_MglStrideBytes;
                        v13 = v18-- < 1;
                    } while (!v13);
                }
                clipStart += g_RenderState.spanDirection2;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.uAccum += g_RenderState.uStep;
                g_RenderState.vAccum -= g_RenderState.vStep;
            } while (clipStart != g_RenderState.loopTarget);
        }
        else
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v4 = g_RenderState.uAccum >> 16;

                //todo: fix
                scanlineIdx = g_RenderState.uAccum >> 16;
                v5 = Gfx_GetScanline(scanlineIdx);
                v6 = g_RenderState.vAccum >> 16;
                v7 = g_DepthScaleTable[(g_RenderState.vAccum >> 16) - (g_RenderState.uAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v7 = -v7;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v7;
                if (v4 <= g_RenderingViewportClipBottom && v6 >= g_RenderingViewportClipTop)
                {
                    if (v4 < g_RenderingViewportClipTop)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipTop - v4) * v7;
                        v4 = g_RenderingViewportClipTop;
                        v5 = g_ScanlineBufferTable[g_RenderingViewportClipTop];
                    }
                    if (v6 > g_RenderingViewportClipBottom)
                        v6 = g_RenderingViewportClipBottom;
                    v8 = v6 - v4;
                    v9 = &v5[2 * clipStart];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v10 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v11 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        BYTE1(v1) = *v3;
                        v12 = __CFADD__(v10, v11);
                        v11 += v10;
                        LOBYTE(v3) = v10 + v12 + (uint8_t)v3;
                        *(short*)v9 = *(short*)v1;
                        v9 += g_MglStrideBytes;
                        v13 = v8-- < 1;
                    } while (!v13);
                }
                clipStart += g_RenderState.spanDirection2;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.uAccum += g_RenderState.uStep;
                g_RenderState.vAccum -= g_RenderState.vStep;
            } while (clipStart != g_RenderState.loopTarget);
        }
    }
}

//----- (004AAA4C) --------------------------------------------------------
void Gfx_RasterizeFloorSpan32Bit()
{
    int deltaY; // eax
    uint32_t* pPaletteRegister; // edx
    int clipStartY; // esi
    uint8_t* pTexPixelSource; // ebx
    uint8_t* pScanlineRowBase; // edi
    int spanStartX; // ecx
    int spanEndX; // ebp
    int32_t calculatedTexStep; // eax
    int spanWidth; // ebp
    uint32_t* pDestPixel; // edi
    int fixedPointStepRotated; // eax
    int fixedPointAccum; // ecx
    bool v12; // cf
    bool v13; // cc
    uint8_t* pScanlineRowBase_Alpha; // edi
    int spanStartX_Alpha; // ecx
    int spanEndX_Alpha; // ebp
    int32_t calculatedTexStep_Alpha; // eax
    int spanWidth_Alpha; // ebp
    uint32_t* pDestPixel_Alpha; // edi
    int v20; // eax
    int v21; // ecx

    if ((g_RenderState.v2_x >= g_RenderingViewportClipTop || g_RenderState.v2_y >= g_RenderingViewportClipTop)
        && (g_RenderState.v2_x <= g_RenderingViewportClipBottom || g_RenderState.v2_y <= g_RenderingViewportClipBottom)
        && (g_RenderState.v0_x <= g_RenderingViewportClipRight || g_RenderState.v1_x <= g_RenderingViewportClipRight)
        && (g_RenderState.v0_y >= g_RenderingViewportClipLeft || g_RenderState.v1_y >= g_RenderingViewportClipLeft))
    {
        g_RenderState.clipStartY = g_RenderState.v2_x;
        g_RenderState.clipEndY = g_RenderState.v2_y;
        deltaY = g_RenderState.v2_y - g_RenderState.v2_x;
        if (g_RenderState.v2_y - g_RenderState.v2_x <= 0)
        {
            if (g_RenderState.v2_y == g_RenderState.v2_x)
            {
                g_RenderState.spanDirection1 = 0;
                deltaY = 1;
            }
            else
            {
                g_RenderState.spanDirection1 = -1;
                deltaY = g_RenderState.v2_x - g_RenderState.v2_y;
            }
        }
        else
        {
            g_RenderState.spanDirection1 = 1;
        }
        g_RenderState.depthScale = g_DepthScaleTable[deltaY];
        g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderState.clipEndY;
        g_RenderState.floorUStep = ((g_RenderState.v0_x - g_RenderState.v1_x) << 16) / deltaY;
        g_RenderState.floorVStep = ((g_RenderState.v1_y - g_RenderState.v0_y) << 16) / deltaY;
        g_RenderState.floorUAccum = (g_RenderState.v0_x << 16) + 0x8000;
        g_RenderState.floorVAccum = (g_RenderState.v0_y << 16) + 0x8000;
        g_RenderState.currentDepth = 0x8000;
        if (g_RenderState.v2_y < g_RenderingViewportClipTop)
            g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderingViewportClipTop;
        if (g_RenderState.v2_y > g_RenderingViewportClipBottom)
            g_RenderState.floorLoopTarget = g_RenderState.spanDirection1 + g_RenderingViewportClipBottom;
        if (g_RenderState.v2_x < g_RenderingViewportClipTop)
        {
            g_RenderState.floorUAccum -= (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.floorUStep;
            g_RenderState.floorVAccum += (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.floorVStep;
            g_RenderState.currentDepth += (g_RenderingViewportClipTop - g_RenderState.v2_x) * g_RenderState.depthScale;
            g_RenderState.clipStartY = g_RenderingViewportClipTop;
        }
        if (g_RenderState.v2_x > g_RenderingViewportClipBottom)
        {
            g_RenderState.floorUAccum -= (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.floorUStep;
            g_RenderState.floorVAccum += (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.floorVStep;
            g_RenderState.currentDepth += (g_RenderState.v2_x - g_RenderingViewportClipBottom) * g_RenderState.depthScale;
            g_RenderState.clipStartY = g_RenderingViewportClipBottom;
        }
        g_RenderState.currentDepth += g_RenderState.texOriginV;
        pPaletteRegister = (uint32_t*)g_ActiveColorPalettePtr;
        clipStartY = g_RenderState.clipStartY;
        pTexPixelSource = (uint8_t*)((uintptr_t)g_RenderState.pPixelSource & ~(uintptr_t)0xFFFF);
        HIWORD(pTexPixelSource) = HIWORD(g_RenderState.pPixelSource);
        if ((g_RenderState.renderFlags & 0x80) != 0)
        {
            do
            {
                BYTE1(pTexPixelSource) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                pScanlineRowBase_Alpha = g_ScanlineBufferTable[clipStartY];
                spanStartX_Alpha = g_RenderState.floorUAccum >> 16;
                spanEndX_Alpha = g_RenderState.floorVAccum >> 16;
                calculatedTexStep_Alpha = g_DepthScaleTable[(g_RenderState.floorVAccum >> 16)
                    - (g_RenderState.floorUAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    calculatedTexStep_Alpha = -calculatedTexStep_Alpha;
                    g_RenderState.texCoordAccum1.fpAsInt += 0x3F0000;
                }
                g_RenderState.texCoordStep = calculatedTexStep_Alpha;
                if (spanStartX_Alpha <= g_RenderingViewportClipRight && spanEndX_Alpha >= g_RenderingViewportClipLeft)
                {
                    if (spanStartX_Alpha < g_RenderingViewportClipLeft)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipLeft - spanStartX_Alpha)
                            * calculatedTexStep_Alpha;
                        spanStartX_Alpha = g_RenderingViewportClipLeft;
                    }
                    if (spanEndX_Alpha > g_RenderingViewportClipRight)
                        spanEndX_Alpha = g_RenderingViewportClipRight;
                    spanWidth_Alpha = spanEndX_Alpha - spanStartX_Alpha;
                    pDestPixel_Alpha = (uint32_t*)&pScanlineRowBase_Alpha[4 * spanStartX_Alpha];
                    LOBYTE(pTexPixelSource) = g_RenderState.texCoordAccum1.fp8.b3;
                    v20 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v21 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        v12 = __CFADD__(v20, v21);
                        v21 += v20;
                        BYTE1(pPaletteRegister) = *pTexPixelSource;
                        LOBYTE(pTexPixelSource) = v20 + v12 + (uint8_t)pTexPixelSource;
                        if (BYTE1(pPaletteRegister))
                            *pDestPixel_Alpha = *pPaletteRegister;
                        ++pDestPixel_Alpha;
                        v13 = spanWidth_Alpha-- < 1;
                    } while (!v13);
                }
                clipStartY += g_RenderState.spanDirection1;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.floorUAccum -= g_RenderState.floorUStep;
                g_RenderState.floorVAccum += g_RenderState.floorVStep;
            } while (clipStartY != g_RenderState.floorLoopTarget);
        }
        else
        {
            do
            {
                BYTE1(pTexPixelSource) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                pScanlineRowBase = g_ScanlineBufferTable[clipStartY];
                spanStartX = g_RenderState.floorUAccum >> 16;
                spanEndX = g_RenderState.floorVAccum >> 16;
                calculatedTexStep = g_DepthScaleTable[(g_RenderState.floorVAccum >> 16) - (g_RenderState.floorUAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    calculatedTexStep = -calculatedTexStep;
                    g_RenderState.texCoordAccum1.fpAsInt += 0x3F0000;
                }
                g_RenderState.texCoordStep = calculatedTexStep;
                if (spanStartX <= g_RenderingViewportClipRight && spanEndX >= g_RenderingViewportClipLeft)
                {
                    if (spanStartX < g_RenderingViewportClipLeft)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipLeft - spanStartX) * calculatedTexStep;
                        spanStartX = g_RenderingViewportClipLeft;
                    }
                    if (spanEndX > g_RenderingViewportClipRight)
                        spanEndX = g_RenderingViewportClipRight;
                    spanWidth = spanEndX - spanStartX;
                    pDestPixel = (uint32_t*)&pScanlineRowBase[4 * spanStartX];
                    LOBYTE(pTexPixelSource) = g_RenderState.texCoordAccum1.fp8.b3;
                    fixedPointStepRotated = __ROR4__(g_RenderState.texCoordStep, 16);
                    fixedPointAccum = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        ++pDestPixel;
                        BYTE1(pPaletteRegister) = *pTexPixelSource;
                        v12 = __CFADD__(fixedPointStepRotated, fixedPointAccum);
                        fixedPointAccum += fixedPointStepRotated;
                        LOBYTE(pTexPixelSource) = fixedPointStepRotated + v12 + (uint8_t)pTexPixelSource;
                        v13 = spanWidth-- < 1;
                        *(pDestPixel - 1) = *pPaletteRegister;
                    } while (!v13);
                }
                clipStartY += g_RenderState.spanDirection1;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.floorUAccum -= g_RenderState.floorUStep;
                g_RenderState.floorVAccum += g_RenderState.floorVStep;
            } while (clipStartY != g_RenderState.floorLoopTarget);
        }
    }
}

//----- (004AAE9C) --------------------------------------------------------
void Gfx_RasterizeSpan32Bit()
{
    int v0; // eax
    uint8_t* v1; // edx
    int clipStart; // esi
    uint8_t* v3; // ebx
    int v4; // ecx
    uint8_t* v5; // edi
    int v6; // ebp
    int32_t v7; // eax
    int v8; // ebp
    uint8_t* v9; // edi
    int v10; // eax
    int v11; // ecx
    bool v12; // cf
    bool v13; // cc
    int v14; // ecx
    uint8_t* v15; // edi
    int v16; // ebp
    int32_t v17; // eax
    int v18; // ebp
    uint8_t* v19; // edi
    int v20; // eax
    int v21; // ecx
    int32_t scanlineIdx;

    if ((g_RenderState.v0_x >= g_RenderingViewportClipLeft || g_RenderState.v0_y >= g_RenderingViewportClipLeft)
        && (g_RenderState.v0_x <= g_RenderingViewportClipRight || g_RenderState.v0_y <= g_RenderingViewportClipRight)
        && (g_RenderState.v2_x <= g_RenderingViewportClipBottom || g_RenderState.v2_y <= g_RenderingViewportClipBottom)
        && (g_RenderState.v3_x >= g_RenderingViewportClipTop || g_RenderState.v3_y >= g_RenderingViewportClipTop))
    {
        g_RenderState.clipStart = g_RenderState.v0_x;
        g_RenderState.clipEnd = g_RenderState.v0_y;
        v0 = g_RenderState.v0_y - g_RenderState.v0_x;
        if (g_RenderState.v0_y - g_RenderState.v0_x <= 0)
        {
            if (g_RenderState.v0_y == g_RenderState.v0_x)
            {
                g_RenderState.spanDirection2 = 0;
                v0 = 1;
            }
            else
            {
                g_RenderState.spanDirection2 = -1;
                v0 = g_RenderState.v0_x - g_RenderState.v0_y;
            }
        }
        else
        {
            g_RenderState.spanDirection2 = 1;
        }
        g_RenderState.depthScale = g_DepthScaleTable[v0];
        g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderState.clipEnd;
        g_RenderState.uStep = ((g_RenderState.v2_y - g_RenderState.v2_x) << 16) / v0;
        g_RenderState.vStep = ((g_RenderState.v3_x - g_RenderState.v3_y) << 16) / v0;
        g_RenderState.uAccum = (g_RenderState.v2_x << 16) + 0x8000;
        g_RenderState.vAccum = (g_RenderState.v3_x << 16) + 0x8000;
        g_RenderState.currentDepth = 0x8000;
        if (g_RenderState.v0_y < g_RenderingViewportClipLeft)
            g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderingViewportClipLeft;
        if (g_RenderState.v0_y > g_RenderingViewportClipRight)
            g_RenderState.loopTarget = g_RenderState.spanDirection2 + g_RenderingViewportClipRight;
        if (g_RenderState.v0_x < g_RenderingViewportClipLeft)
        {
            g_RenderState.uAccum += (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.uStep;
            g_RenderState.vAccum -= (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.vStep;
            g_RenderState.currentDepth += (g_RenderingViewportClipLeft - g_RenderState.v0_x) * g_RenderState.depthScale;
            g_RenderState.clipStart = g_RenderingViewportClipLeft;
        }
        if (g_RenderState.v0_x > g_RenderingViewportClipRight)
        {
            g_RenderState.uAccum += (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.uStep;
            g_RenderState.vAccum -= (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.vStep;
            g_RenderState.currentDepth += (g_RenderState.v0_x - g_RenderingViewportClipRight) * g_RenderState.depthScale;
            g_RenderState.clipStart = g_RenderingViewportClipRight;
        }
        g_RenderState.currentDepth += g_RenderState.texOriginV;
        v1 = g_ActiveColorPalettePtr;
        clipStart = g_RenderState.clipStart;
        v3 = (uint8_t*)((uintptr_t)g_RenderState.pPixelSource & ~(uintptr_t)0xFFFF);
        HIWORD(v3) = HIWORD(g_RenderState.pPixelSource);
        if ((g_RenderState.renderFlags & 0x80) != 0)
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v14 = g_RenderState.uAccum >> 16;
                scanlineIdx = g_RenderState.uAccum >> 16;
                v15 = Gfx_GetScanline(scanlineIdx);
                v16 = g_RenderState.vAccum >> 16;
                v17 = g_DepthScaleTable[(g_RenderState.vAccum >> 16) - (g_RenderState.uAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v17 = -v17;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v17;
                if (v14 <= g_RenderingViewportClipBottom && v16 >= g_RenderingViewportClipTop)
                {
                    if (v14 < g_RenderingViewportClipTop)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipTop - v14) * v17;
                        v14 = g_RenderingViewportClipTop;
                        v15 = g_ScanlineBufferTable[g_RenderingViewportClipTop];
                    }
                    if (v16 > g_RenderingViewportClipBottom)
                        v16 = g_RenderingViewportClipBottom;
                    v18 = v16 - v14;
                    v19 = &v15[4 * clipStart];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v20 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v21 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        v12 = __CFADD__(v20, v21);
                        v21 += v20;
                        BYTE1(v1) = *v3;
                        LOBYTE(v3) = v20 + v12 + (uint8_t)v3;
                        if (BYTE1(v1))
                            *(int*)v19 = *(int*)v1;
                        v19 += g_MglStrideBytes;
                        v13 = v18-- < 1;
                    } while (!v13);
                }
                clipStart += g_RenderState.spanDirection2;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.uAccum += g_RenderState.uStep;
                g_RenderState.vAccum -= g_RenderState.vStep;
            } while (clipStart != g_RenderState.loopTarget);
        }
        else
        {
            do
            {
                BYTE1(v3) = BYTE2(g_RenderState.currentDepth);
                g_RenderState.texCoordAccum1.fpAsInt = g_RenderState.texOriginU + 0x8000;
                v4 = g_RenderState.uAccum >> 16;
                scanlineIdx = g_RenderState.uAccum >> 16;
                v5 = Gfx_GetScanline(scanlineIdx);
                v6 = g_RenderState.vAccum >> 16;
                v7 = g_DepthScaleTable[(g_RenderState.vAccum >> 16) - (g_RenderState.uAccum >> 16)];
                if ((g_RenderState.renderFlags & 0x400000) != 0)
                {
                    v7 = -v7;
                    g_RenderState.texCoordAccum1.fpAsInt += 4128768;
                }
                g_RenderState.texCoordStep = v7;
                if (v4 <= g_RenderingViewportClipBottom && v6 >= g_RenderingViewportClipTop)
                {
                    if (v4 < g_RenderingViewportClipTop)
                    {
                        g_RenderState.texCoordAccum1.fpAsInt += (g_RenderingViewportClipTop - v4) * v7;
                        v4 = g_RenderingViewportClipTop;
                        v5 = g_ScanlineBufferTable[g_RenderingViewportClipTop];
                    }
                    if (v6 > g_RenderingViewportClipBottom)
                        v6 = g_RenderingViewportClipBottom;
                    v8 = v6 - v4;
                    v9 = &v5[4 * clipStart];
                    LOBYTE(v3) = g_RenderState.texCoordAccum1.fp8.b3;
                    v10 = __ROR4__(g_RenderState.texCoordStep, 16);
                    v11 = g_RenderState.texCoordAccum1.fpAsInt << 16;
                    do
                    {
                        BYTE1(v1) = *v3;
                        v12 = __CFADD__(v10, v11);
                        v11 += v10;
                        LOBYTE(v3) = v10 + v12 + (uint8_t)v3;
                        *(int*)v9 = *(int*)v1;
                        v9 += g_MglStrideBytes;
                        v13 = v8-- < 1;
                    } while (!v13);
                }
                clipStart += g_RenderState.spanDirection2;
                g_RenderState.currentDepth += g_RenderState.depthScale;
                g_RenderState.uAccum += g_RenderState.uStep;
                g_RenderState.vAccum -= g_RenderState.vStep;
            } while (clipStart != g_RenderState.loopTarget);
        }
    }
}

//----- (004AA292) --------------------------------------------------------
void Gfx_ComputePrimitiveBounds()
{
    int v0; // ebx
    int16_t x; // dx
    int16_t y; // ax
    int16_t v3; // dx

    v0 = 0;
    g_PrimBounds_MaxY_Idx = 0;
    g_PrimBounds_MaxX_Idx = 0;
    g_PrimBounds_MinY_Idx = 0;
    g_PrimBounds_MinX_Idx = 0;
    x = g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.unclampedBounds.top = g_ActivePrimitiveBuffer->coords[0].y;
    g_GfxRenderState.unclampedBounds.bottom = x;
    g_GfxRenderState.unclampedBounds.left = g_GfxRenderState.unclampedBounds.top;
    g_GfxRenderState.unclampedBounds.right = x;
    do
    {
        y = g_ActivePrimitiveBuffer->coords[v0].y;
        v3 = g_ActivePrimitiveBuffer->coords[v0].x;
        if (y > g_GfxRenderState.unclampedBounds.top)
        {
            g_PrimBounds_MaxY_Idx = v0;
            g_GfxRenderState.unclampedBounds.top = y;
        }
        if (y < g_GfxRenderState.unclampedBounds.left)
        {
            g_PrimBounds_MinY_Idx = v0;
            g_GfxRenderState.unclampedBounds.left = y;
        }
        if (v3 > g_GfxRenderState.unclampedBounds.bottom)
        {
            g_PrimBounds_MaxX_Idx = v0;
            g_GfxRenderState.unclampedBounds.bottom = v3;
        }
        if (v3 < g_GfxRenderState.unclampedBounds.right)
        {
            g_PrimBounds_MinX_Idx = v0;
            g_GfxRenderState.unclampedBounds.right = v3;
        }
        LOWORD(v0) = v0 + 1;
    } while ((int16_t)v0 < (int16_t)g_ActivePrimitiveBuffer->num_verts);
}

//----- (004A80BC) --------------------------------------------------------
void Gfx_Cache_LoadAnimFrame(uint32_t primitiveData, uint32_t primitiveFlags)
{
    uint32_t v2; // [esp+10h] [ebp-8h]
    int32_t v3; // [esp+10h] [ebp-8h]
    vram_anim_node* v4; // [esp+14h] [ebp-4h]

    v2 = primitiveFlags & 0xC000;
    v3 = v2 == 0x4000 || v2 == 0xC000;
    if (g_TotalVramAnimCount && v3)
    {
        v4 = g_VramAnimCacheTable[primitiveData];
        if (v4)
        {
            if (v4 != g_VramAnimPoolTail)
            {
                v4->pNext->pPrev = v4->pPrev;
                if (v4 == g_VramAnimPoolHead)
                    g_VramAnimPoolHead = v4->pNext;
                else
                    v4->pPrev->pNext = v4->pNext;
                g_VramAnimPoolTail->pNext = v4;
                v4->pNext = 0;
                v4->pPrev = g_VramAnimPoolTail;
                g_VramAnimPoolTail = v4;
            }
            ++g_VramAnimCacheHitCounters[primitiveData];
            ++g_VramGlobalCacheHits;
        }
        else
        {
            ++g_VramAnimCacheMissCounters[primitiveData];
            ++g_VramGlobalCacheMisses;
            v4 = g_VramAnimPoolHead;
            if (g_VramAnimPoolHead->flags != -1)
                g_VramAnimCacheTable[g_VramAnimPoolHead->flags] = 0;
            v4->pNext->pPrev = v4->pPrev;
            g_VramAnimPoolHead = v4->pNext;
            g_VramAnimPoolTail->pNext = v4;
            v4->pNext = 0;
            v4->pPrev = g_VramAnimPoolTail;
            v4->flags = primitiveData;
            g_VramAnimPoolTail = v4;
            g_VramAnimCacheTable[primitiveData] = v4;
            g_ActiveTexturePtr = &g_VramStyleGraphicsOffset[0x10000 * (primitiveData >> 4)];
            g_ActiveTexOriginU = (primitiveData & 3) << 6;
            g_ActiveTexOriginV = ((primitiveData >> 2) & 3) << 6;
            g_RenderState.pPixelSource = &g_ActiveTexturePtr[0x4000 * ((primitiveData >> 2) & 3) + g_ActiveTexOriginU];
            g_RenderState.pSourceRightEdge = &v4->pPixelSource[256 * v4->v_offset + 63 + v4->u_offset];
            Gfx_BlitAndRotate64x64Tile();
        }
        g_ActiveTexturePtr = v4->pPixelSource;
        g_ActiveTexOriginU = v4->u_offset;
        g_ActiveTexOriginV = v4->v_offset;
    }
    else
    {
        g_ActiveTexturePtr = &g_VramStyleGraphicsOffset[0x10000 * (primitiveData >> 4)];
        g_ActiveTexOriginU = (primitiveData & 3) << 6;
        g_ActiveTexOriginV = ((primitiveData >> 2) & 3) << 6;
    }
}

//----- (004A72F5) --------------------------------------------------------
void Gfx_SubmitFloorPrimitive(
    uint32_t renderFlags,
    uint32_t textureId,
    int16_t v2_x,
    int16_t v2_y,
    int16_t v1_x,
    int16_t v1_y,
    int16_t v0_x,
    int16_t v0_y)
{
#ifdef ATG_ENHANCEMENTS
    if (Hw_IsActive() && !Hw_IsHudPass())
    {
        Hw_SubmitFloorPrimitive(renderFlags, textureId, v2_x, v2_y, v1_x, v1_y, v0_x, v0_y);
        return;
    }
#endif
    Gfx_Cache_LoadAnimFrame(textureId, renderFlags);
    g_RenderState.pPixelSource = g_ActiveTexturePtr;
    g_RenderState.texOriginU = g_ActiveTexOriginU << 16;
    g_RenderState.texOriginV = g_ActiveTexOriginV << 16;
    g_RenderState.renderFlags = renderFlags;
    switch (BYTE1(renderFlags) & 0xC0)
    {
    case 192:
        g_RenderState.renderFlags ^= 0x400000u;
        if ((renderFlags & 0x200000) != 0)
        {
            g_RenderState.v2_x = v0_x;
            g_RenderState.v2_y = v0_y;
            g_RenderState.v1_x = v1_x;
            g_RenderState.v1_y = v1_y;
            g_RenderState.v0_x = v2_x;
            g_RenderState.v0_y = v2_y;
        }
        else
        {
            g_RenderState.v2_x = v0_y;
            g_RenderState.v2_y = v0_x;
            g_RenderState.v1_x = v2_x;
            g_RenderState.v1_y = v2_y;
            g_RenderState.v0_x = v1_x;
            g_RenderState.v0_y = v1_y;
        }
        if (g_RenderColorDepth == 32)
        {
        LABEL_24:
            Gfx_RasterizeFloorSpan32Bit();
            return;
        }
        break;
    case 128:
        g_RenderState.renderFlags ^= 0x400000u;
        if ((renderFlags & 0x200000) != 0)
        {
            g_RenderState.v2_x = v0_x;
            g_RenderState.v2_y = v0_y;
            g_RenderState.v1_x = v1_x;
            g_RenderState.v1_y = v1_y;
            g_RenderState.v0_x = v2_x;
            g_RenderState.v0_y = v2_y;
        }
        else
        {
            g_RenderState.v2_x = v0_y;
            g_RenderState.v2_y = v0_x;
            g_RenderState.v1_x = v2_x;
            g_RenderState.v1_y = v2_y;
            g_RenderState.v0_x = v1_x;
            g_RenderState.v0_y = v1_y;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_24;
        break;
    case 64:
        if ((renderFlags & 0x200000) != 0)
        {
            g_RenderState.v2_x = v0_y;
            g_RenderState.v2_y = v0_x;
            g_RenderState.v1_x = v2_x;
            g_RenderState.v1_y = v2_y;
            g_RenderState.v0_x = v1_x;
            g_RenderState.v0_y = v1_y;
        }
        else
        {
            g_RenderState.v2_x = v0_x;
            g_RenderState.v2_y = v0_y;
            g_RenderState.v1_x = v1_x;
            g_RenderState.v1_y = v1_y;
            g_RenderState.v0_x = v2_x;
            g_RenderState.v0_y = v2_y;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_24;
        break;
    default:
        if ((renderFlags & 0x200000) != 0)
        {
            g_RenderState.v2_x = v0_y;
            g_RenderState.v2_y = v0_x;
            g_RenderState.v1_x = v2_x;
            g_RenderState.v1_y = v2_y;
            g_RenderState.v0_x = v1_x;
            g_RenderState.v0_y = v1_y;
        }
        else
        {
            g_RenderState.v2_x = v0_x;
            g_RenderState.v2_y = v0_y;
            g_RenderState.v0_x = v2_x;
            g_RenderState.v0_y = v2_y;
            g_RenderState.v1_x = v1_x;
            g_RenderState.v1_y = v1_y;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_24;
        break;
    }
    Gfx_RasterizeFloorSpan16Bit();
}

//----- (004A75F2) --------------------------------------------------------
void Gfx_SubmitPrimitive(
    uint32_t primitiveFlags,
    uint32_t primitiveData,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    int16_t x2,
    int16_t y2)
{
    uint32_t v8; // [esp+Ch] [ebp-58h]
    uint32_t v9; // [esp+10h] [ebp-54h]
    uint32_t v10; // [esp+60h] [ebp-4h]
    uint32_t primitiveFlagsa; // [esp+6Ch] [ebp+8h]
    int primitiveFlagsb; // [esp+6Ch] [ebp+8h]

#ifdef ATG_ENHANCEMENTS
    if (Hw_IsActive() && !Hw_IsHudPass())
    {
        Hw_SubmitPrimitive(primitiveFlags, primitiveData, x0, y0, x1, y1, x2, y2);
        return;
    }
#endif

    v8 = primitiveFlags & 0xC000;
    if (v8 > 0x4000)
    {
        if (v8 == 0x8000)
        {
            primitiveFlags = primitiveFlags & 0xFFFF3FFF | 0xC000;
        }
        else if (v8 == 49152)
        {
            primitiveFlags &= 0xFFFF3FFF;
        }
    }
    else if (v8 == 0x4000)
    {
        primitiveFlags = primitiveFlags & 0xFFFF3FFF | 0x8000;
    }
    else if ((primitiveFlags & 0xC000) == 0)
    {
        primitiveFlags = primitiveFlags & 0xFFFF3FFF | 0x4000;
    }
    Gfx_Cache_LoadAnimFrame(primitiveData, primitiveFlags);
    g_RenderState.pPixelSource = g_ActiveTexturePtr;
    g_RenderState.texOriginU = g_ActiveTexOriginU << 16;
    g_RenderState.texOriginV = g_ActiveTexOriginV << 16;
    v9 = primitiveFlags & 0x400000;
    v10 = primitiveFlags & 0x200000;
    primitiveFlagsa = primitiveFlags & 0xFF9FFFFF;
    if (v9)
        primitiveFlagsa |= 0x200000u;
    if (v10)
        primitiveFlagsa |= 0x400000u;
    primitiveFlagsb = primitiveFlagsa ^ 0x400000;
    g_RenderState.renderFlags = primitiveFlagsb;
    switch (BYTE1(primitiveFlagsb) & 0xC0)
    {
    case 192:
        g_RenderState.renderFlags ^= 0x400000u;
        if ((primitiveFlagsb & 0x200000) != 0)
        {
            g_RenderState.v0_x = x2;
            g_RenderState.v0_y = y2;
            g_RenderState.v2_x = x0;
            g_RenderState.v2_y = y0;
            g_RenderState.v3_x = x1;
            g_RenderState.v3_y = y1;
        }
        else
        {
            g_RenderState.v0_x = y2;
            g_RenderState.v0_y = x2;
            g_RenderState.v2_x = y0;
            g_RenderState.v2_y = x0;
            g_RenderState.v3_x = y1;
            g_RenderState.v3_y = x1;
        }
        if (g_RenderColorDepth == 32)
        {
        LABEL_39:
            Gfx_RasterizeSpan32Bit();
            return;
        }
        break;
    case 128:
        g_RenderState.renderFlags ^= 0x400000u;
        if ((primitiveFlagsb & 0x200000) != 0)
        {
            g_RenderState.v0_x = x2;
            g_RenderState.v0_y = y2;
            g_RenderState.v2_x = x0;
            g_RenderState.v2_y = y0;
            g_RenderState.v3_x = x1;
            g_RenderState.v3_y = y1;
        }
        else
        {
            g_RenderState.v0_x = y2;
            g_RenderState.v0_y = x2;
            g_RenderState.v2_x = y0;
            g_RenderState.v2_y = x0;
            g_RenderState.v3_x = y1;
            g_RenderState.v3_y = x1;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_39;
        break;
    case 64:
        if ((primitiveFlagsb & 0x200000) != 0)
        {
            g_RenderState.v0_x = y2;
            g_RenderState.v0_y = x2;
            g_RenderState.v2_x = y0;
            g_RenderState.v2_y = x0;
            g_RenderState.v3_x = y1;
            g_RenderState.v3_y = x1;
        }
        else
        {
            g_RenderState.v0_x = x2;
            g_RenderState.v0_y = y2;
            g_RenderState.v2_x = x0;
            g_RenderState.v2_y = y0;
            g_RenderState.v3_x = x1;
            g_RenderState.v3_y = y1;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_39;
        break;
    default:
        if ((primitiveFlagsb & 0x200000) != 0)
        {
            g_RenderState.v0_x = y2;
            g_RenderState.v0_y = x2;
            g_RenderState.v2_x = y0;
            g_RenderState.v2_y = x0;
            g_RenderState.v3_x = y1;
            g_RenderState.v3_y = x1;
        }
        else
        {
            g_RenderState.v0_x = x2;
            g_RenderState.v0_y = y2;
            g_RenderState.v2_x = x0;
            g_RenderState.v2_y = y0;
            g_RenderState.v3_x = x1;
            g_RenderState.v3_y = y1;
        }
        if (g_RenderColorDepth == 32)
            goto LABEL_39;
        break;
    }
    Gfx_RasterizeSpan16Bit();
}

//----- (004A7DD6) --------------------------------------------------------
void Gfx_Vram_RegisterMapTextureArena(uint8_t* pTextureScratchBuffer, float blendFactor)
{
    int16_t i; // [esp+14h] [ebp-10h]
    float v3; // [esp+1Ch] [ebp-8h]
    int16_t j; // [esp+20h] [ebp-4h]

    for (i = 0; i < 256; ++i)
    {
        for (j = 0; j < 256; ++j)
        {
            v3 = (double)i * blendFactor;
            pTextureScratchBuffer[256 * i + j] = (int64_t)((1.0 - blendFactor) * (double)j + v3);
        }
    }
}

//----- (004A7E6B) --------------------------------------------------------
void Gfx_SetViewportClipRect(int minX, int minY, int maxX, int maxY)
{
    g_ClipMinX = minX;
    g_RenderingViewportClipLeft = minX;
    g_ClipMaxX = maxX;
    g_RenderingViewportClipRight = maxX;
    g_ClipMinY = minY;
    g_RenderingViewportClipTop = minY;
    g_ClipMaxY = maxY;
    g_RenderingViewportClipBottom = maxY;
}

//----- (004A7EBA) --------------------------------------------------------
// modified to support higher res, will never match the original
void Gfx_UpdateScanlineTable(uint8_t* pBaseBits, int pitchBytes, uint32_t screenHeight)
{
    uint32_t i;
    uint8_t* lastRow;

    if (!pBaseBits)
        return;

    if (screenHeight > SCANLINE_TABLE_SIZE)
        screenHeight = SCANLINE_TABLE_SIZE;
    if (screenHeight == 0)
        screenHeight = 1;

    lastRow = pBaseBits;
    for (i = 0; i < screenHeight; ++i)
    {
        g_ScanlineBufferTable[i] = pBaseBits;
        lastRow = pBaseBits;
        pBaseBits += pitchBytes;
    }
    for (; i < SCANLINE_TABLE_SIZE; ++i)
        g_ScanlineBufferTable[i] = lastRow;
}

//----- (004A7EFB) --------------------------------------------------------
/* The retail function was compiled without optimization - probably due to being compiled differently as most graphics routines were hand rolled ASM */
#ifndef ATG_ENHANCEMENTS
#pragma optimize("", off)
#endif
void Gfx_Vram_LoadTileAnimationFrames(
    void* pSpriteOffset,
    uint8_t* pTileGraphicsBuffer,
    uint32_t totalAnims,
    uint32_t baseFrameOffset)
{
    uint32_t pixelOffset;
    int32_t entryIndex;
    uint32_t frameOffset;
    vram_anim_node* previous;

    g_VramStyleGraphicsOffset = (uint8_t*)pSpriteOffset;
    g_DepthScaleTable[0] = 0;

    for (entryIndex = 1; entryIndex < 4096; ++entryIndex)
        g_DepthScaleTable[entryIndex] = 0x3F0000 / entryIndex;

    frameOffset = baseFrameOffset;
    if (totalAnims > 0)
    {
        previous = 0;
        for (entryIndex = 0; (uint32_t)entryIndex < totalAnims; ++entryIndex)
        {
            g_VramAnimNodes[entryIndex].pPrev = previous;
            g_VramAnimNodes[entryIndex].pNext = &g_VramAnimNodes[entryIndex + 1];
            g_VramAnimNodes[entryIndex].flags = -1;
            g_VramAnimNodes[entryIndex].u_offset = (frameOffset & 3) << 6;
            g_VramAnimNodes[entryIndex].v_offset = ((frameOffset >> 2) & 3) << 6;
            pixelOffset = 4096 * (frameOffset & 0xFFFFFFF0);
            g_VramAnimNodes[entryIndex].pPixelSource = &pTileGraphicsBuffer[pixelOffset];
            previous = &g_VramAnimNodes[entryIndex];
            ++frameOffset;
        }
        previous->pNext = 0;
        g_VramAnimPoolHead = g_VramAnimNodes;
        g_VramAnimPoolTail = previous;

        for (entryIndex = 0; entryIndex < 384; ++entryIndex)
            g_VramAnimCacheTable[entryIndex] = 0;
    }

    g_TotalVramAnimCount = totalAnims;
    for (entryIndex = 0; entryIndex < 384; ++entryIndex)
    {
        g_VramAnimCacheHitCounters[entryIndex] = 0;
        g_VramAnimCacheMissCounters[entryIndex] = 0;
    }

    g_VramGlobalCacheHits = 0;
    g_VramGlobalCacheMisses = 0;
}
#ifndef ATG_ENHANCEMENTS
#pragma optimize("", on)
#endif

//----- (004A832A) --------------------------------------------------------
void Gfx_SubmitGlyphPrimitive(
    int16_t topY,
    int16_t bottomY,
    int16_t leftX,
    int16_t rightX,
    int16_t widthU,
    int16_t heightV,
    uint8_t* pSrcTexels)
{
    ActivePrimitiveBuffer2 v7; // [esp+10h] [ebp-34h] BYREF

    g_ActivePrimitiveBuffer = &v7;
    v7.srcTexelPtr = pSrcTexels;
    v7.coords[0].x = topY;
    v7.coords[0].y = leftX;
    v7.coords[1].x = bottomY;
    v7.coords[1].y = rightX;
    v7.tex1[0].u = 0;
    v7.tex1[0].v = 0;
    v7.tex1[1].u = (uint8_t)widthU;
    v7.tex1[1].v = (uint8_t)heightV;
    if (bottomY >= g_ClipMinX && topY <= g_ClipMaxX && rightX >= g_ClipMinY && leftX <= g_ClipMaxY)
    {
        if (g_RenderColorDepth == 32)
            Gfx_RasterizeGlyphPrimitive32BPP();
        else
            Gfx_RasterizeGlyphPrimitive16BPP();
    }
}

//----- (004A83F3) --------------------------------------------------------
void Gfx_InitPrimitiveSlot(int param_1, uint8_t param_2, uint8_t param_3)
{
    int i; // [esp+Ch] [ebp-4h]

    g_UnusedPrimitiveParam1 = param_1;
    g_UnusedPrimitiveParam2 = param_2;
    g_UnusedPrimitiveParam3 = param_3;
    for (i = 0; i < 32; ++i)
        g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].active_count = 0;
}

//----- (004A8449) --------------------------------------------------------
void Gfx_PushPrimitiveToQueue(int param_1, int param_2, int param_3)
{
    if (g_UnusedPrimitiveRecordCurIndex >= 0x20u)
        g_UnusedPrimitiveRecordCurIndex = 0;
    sprintf((char* const)&g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].string1, "%d", param_3);
    for (g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].active_count = 0;
        *((uint8_t*)&g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].string1
            + g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].active_count);
        ++g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].active_count)
    {
        ;
    }
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].unknown2 = g_UnusedPrimitiveParam1;
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].type_flags = g_UnusedPrimitiveParam2;
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].attributes = g_UnusedPrimitiveParam3;
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].unknown1 = 0;
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex].data_param1 = param_1;
    g_UnusedPrimitiveRecord[g_UnusedPrimitiveRecordCurIndex++].data_param2 = param_2;
}

//----- (004A8800) --------------------------------------------------------
//void __usercall Gfx_Rasterize_AdvanceLeftEdge(int currentX@<eax>)
void Gfx_Rasterize_AdvanceLeftEdge(int currentX)
{
    int v1; // esi
    int v2; // eax
    int v3; // ecx
    int v4; // eax
    int v5; // eax
    int v6; // eax

    v1 = (uint16_t)(g_Rasterizer_EdgeDirection + g_Rasterizer_LeftEdgeIdx);
    if ((int16_t)(g_Rasterizer_EdgeDirection + g_Rasterizer_LeftEdgeIdx) < (int16_t)g_ActivePrimitiveBuffer->num_verts)
    {
        if ((int16_t)v1 < 0)
            LOWORD(v1) = g_ActivePrimitiveBuffer->num_verts - 1;
    }
    else
    {
        LOWORD(v1) = 0;
    }
    LOWORD(currentX) = g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].x;
    g_Accum_LeftEdge_Y = (currentX << 16) + 0x7FFF;
    v2 = (int16_t)(g_ActivePrimitiveBuffer->coords[v1].y - g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].y);
    v3 = v2;
    if (g_ActivePrimitiveBuffer->coords[v1].y == g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].y)
    {
        g_LeftEdge_dYdX = 0;
        g_LeftEdge_dUdX = 0;
        g_LeftEdge_dVdX = 0;
        g_LeftEdge_dYdX2 = 0;
        g_LeftEdge_dUdX2 = 0;
        g_LeftEdge_dVdX2 = 0;
    }
    else
    {
        LOWORD(v2) = g_ActivePrimitiveBuffer->coords[v1].x - g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].x;
        v4 = (v2 << 16) / v3;
        g_LeftEdge_dYdX = v4;
        if (g_GfxRenderState.hasPrimaryTexture)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->tex1[v1].u - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].u;
            v5 = (v4 << 16) / v3;
            g_LeftEdge_dUdX = v5;
            LOWORD(v5) = g_ActivePrimitiveBuffer->tex1[v1].v - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].v;
            v4 = (v5 << 16) / v3;
            g_LeftEdge_dVdX = v4;
        }
        if (g_GfxRenderState.hasSecondaryTexture)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->tex2[v1].u - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].u;
            v6 = (v4 << 16) / v3;
            g_LeftEdge_dUdX2 = v6;
            LOWORD(v6) = g_ActivePrimitiveBuffer->tex2[v1].v - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].v;
            v4 = (v6 << 16) / v3;
            g_LeftEdge_dVdX2 = v4;
        }
        if (g_GfxRenderState.hasGouraudShading)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->vertex_light[v1]
                - g_ActivePrimitiveBuffer->vertex_light[g_Rasterizer_LeftEdgeIdx];
            g_LeftEdge_dYdX2 = ((v4 << 16) + 0x8000) / v3;
        }
    }
    g_Rasterizer_LeftEdgeIdx = v1;
    g_LeftEdge_TargetX = g_ActivePrimitiveBuffer->coords[v1].y;
}

//----- (004A8969) --------------------------------------------------------
//void __usercall Gfx_Rasterize_AdvanceRightEdge(int currentX@<eax>)
void Gfx_Rasterize_AdvanceRightEdge(int currentX)
{
    int v1; // esi
    int v2; // eax
    int v3; // ecx
    int v4; // eax
    int v5; // eax
    int v6; // eax

    v1 = (uint16_t)(g_Rasterizer_RightEdgeIdx - g_Rasterizer_EdgeDirection);
    if ((int16_t)(g_Rasterizer_RightEdgeIdx - g_Rasterizer_EdgeDirection) < (int16_t)g_ActivePrimitiveBuffer->num_verts)
    {
        if ((int16_t)v1 < 0)
            LOWORD(v1) = g_ActivePrimitiveBuffer->num_verts - 1;
    }
    else
    {
        LOWORD(v1) = 0;
    }
    LOWORD(currentX) = g_ActivePrimitiveBuffer->coords[g_Rasterizer_RightEdgeIdx].x;
    g_Accum_RightEdge_Y = currentX << 16;
    v2 = (int16_t)(g_ActivePrimitiveBuffer->coords[v1].y - g_ActivePrimitiveBuffer->coords[g_Rasterizer_RightEdgeIdx].y);
    v3 = v2;
    if (g_ActivePrimitiveBuffer->coords[v1].y == g_ActivePrimitiveBuffer->coords[g_Rasterizer_RightEdgeIdx].y)
    {
        g_RightEdge_dYdX = 0;
        g_RightEdge_dUdX = 0;
        g_RightEdge_dVdX = 0;
        g_RightEdge_dUdX2 = 0;
        g_RightEdge_dVdX2 = 0;
    }
    else
    {
        LOWORD(v2) = g_ActivePrimitiveBuffer->coords[v1].x - g_ActivePrimitiveBuffer->coords[g_Rasterizer_RightEdgeIdx].x;
        v4 = (v2 << 16) / v3;
        g_RightEdge_dYdX = v4;
        if (g_GfxRenderState.hasPrimaryTexture)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->tex1[v1].u - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_RightEdgeIdx].u;
            v5 = (v4 << 16) / v3;
            g_RightEdge_dUdX = v5;
            LOWORD(v5) = g_ActivePrimitiveBuffer->tex1[v1].v - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_RightEdgeIdx].v;
            v4 = (v5 << 16) / v3;
            g_RightEdge_dVdX = v4;
        }
        if (g_GfxRenderState.hasSecondaryTexture)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->tex2[v1].u - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_RightEdgeIdx].u;
            v6 = (v4 << 16) / v3;
            g_RightEdge_dUdX2 = v6;
            LOWORD(v6) = g_ActivePrimitiveBuffer->tex2[v1].v - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_RightEdgeIdx].v;
            v4 = (v6 << 16) / v3;
            g_RightEdge_dVdX2 = v4;
        }
        if (g_GfxRenderState.hasGouraudShading)
        {
            LOWORD(v4) = g_ActivePrimitiveBuffer->vertex_light[v1]
                - g_ActivePrimitiveBuffer->vertex_light[g_Rasterizer_RightEdgeIdx];
            g_RightEdge_dYdX2 = (v4 << 16) / v3;
        }
    }
    g_Rasterizer_RightEdgeIdx = v1;
    g_RightEdge_TargetX = g_ActivePrimitiveBuffer->coords[v1].y;
}

//----- (004A8AC0) --------------------------------------------------------
void Gfx_Rasterize_SetupLeftAndRightEdges()
{
    ActivePrimitiveBuffer2* v0; // edi
    int16_t draw_mode; // ax
    int16_t flags; // bx
    uint8_t v3; // cl
    void* ext_buffer; // eax
    int v5; // ebp
    int v6; // esi
    int v7; // eax
    int v8; // ebx
    int v9; // eax
    int v10; // eax
    int v11; // eax
    int v12; // eax
    int v13; // eax
    int v14; // eax
    int v15; // esi
    int v16; // eax
    int v17; // ebx
    int v18; // eax
    int32_t v19; // eax
    int v20; // eax
    int v21; // eax
    int v22; // eax
    int v23; // eax
    int y; // eax

    v0 = g_ActivePrimitiveBuffer;
    draw_mode = g_ActivePrimitiveBuffer->draw_mode;
    g_GfxRenderState.hasGouraudShading = draw_mode & 1;
    g_GfxRenderState.hasPrimaryTexture = draw_mode & 0x22;
    g_GfxRenderState.hasSecondaryTexture = draw_mode & 0x10;
    flags = g_ActivePrimitiveBuffer->flags;
    g_GfxRenderState.zDepth = g_ActivePrimitiveBuffer->srcTexelPtr;
    v3 = g_ActivePrimitiveBuffer->vertex_light[0];
    g_GfxRenderState.primitiveFlags = flags;
    ext_buffer = (void*)g_ActivePrimitiveBuffer->ext_buffer;
    g_GfxRenderState.baseLight = v3;
    g_GfxRenderState.pExtBuffer = ext_buffer;
    v5 = g_Rasterizer_LeftEdgeIdx;
    v6 = (uint16_t)(g_Rasterizer_EdgeDirection + g_Rasterizer_LeftEdgeIdx);
    if ((int16_t)(g_Rasterizer_EdgeDirection + g_Rasterizer_LeftEdgeIdx) >= 0)
    {
        if ((int16_t)v6 >= (int16_t)g_ActivePrimitiveBuffer->num_verts)
            LOWORD(v6) = 0;
    }
    else
    {
        LOWORD(v6) = g_ActivePrimitiveBuffer->num_verts - 1;
    }
    v7 = (int16_t)(g_ActivePrimitiveBuffer->coords[v6].y - g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].y);
    v8 = v7;
    LOWORD(v7) = g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].x;
    v9 = (v7 << 16) + 0x8000;
    g_Accum_LeftEdge_Y = v9;
    g_LeftEdge_dYdX2 = 0;
    g_LeftEdge_dVdX = 0;
    g_LeftEdge_dUdX = 0;
    g_LeftEdge_dVdX2 = 0;
    g_LeftEdge_dUdX2 = 0;
    g_LeftEdge_dYdX = 0;
    if (v8)
    {
        LOWORD(v9) = g_ActivePrimitiveBuffer->coords[v6].x - g_ActivePrimitiveBuffer->coords[g_Rasterizer_LeftEdgeIdx].x;
        v9 = (v9 << 16) / v8;
        g_LeftEdge_dYdX = v9;
    }
    if (g_GfxRenderState.hasGouraudShading)
    {
        LOWORD(v9) = g_ActivePrimitiveBuffer->vertex_light[g_Rasterizer_LeftEdgeIdx];
        v9 = (v9 << 16) + 0x8000;
        g_Accum_LeftEdge_Y2 = v9;
        if (v8)
        {
            LOWORD(v9) = g_ActivePrimitiveBuffer->vertex_light[v6]
                - g_ActivePrimitiveBuffer->vertex_light[g_Rasterizer_LeftEdgeIdx];
            v9 = (v9 << 16) / v8;
            g_LeftEdge_dYdX2 = v9;
        }
    }
    if (g_GfxRenderState.hasPrimaryTexture)
    {
        LOWORD(v9) = g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].u;
        v10 = (v9 << 16) + 0x8000;
        g_Accum_LeftEdge_U = v10;
        LOWORD(v10) = g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].v;
        v9 = (v10 << 16) + 0x8000;
        g_Accum_LeftEdge_V = v9;
        if (v8)
        {
            LOWORD(v9) = g_ActivePrimitiveBuffer->tex1[v6].u - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].u;
            v11 = (v9 << 16) / v8;
            g_LeftEdge_dUdX = v11;
            LOWORD(v11) = g_ActivePrimitiveBuffer->tex1[v6].v - g_ActivePrimitiveBuffer->tex1[g_Rasterizer_LeftEdgeIdx].v;
            v9 = (v11 << 16) / v8;
            g_LeftEdge_dVdX = v9;
        }
    }
    if (g_GfxRenderState.hasSecondaryTexture)
    {
        LOWORD(v9) = g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].u;
        v12 = (v9 << 16) + 0x8000;
        g_Accum_LeftEdge_U2 = v12;
        LOWORD(v12) = g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].v;
        v13 = (v12 << 16) + 0x8000;
        g_Accum_LeftEdge_V2 = v13;
        if (v8)
        {
            LOWORD(v13) = g_ActivePrimitiveBuffer->tex2[v6].u - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].u;
            v14 = (v13 << 16) / v8;
            g_LeftEdge_dUdX2 = v14;
            LOWORD(v14) = g_ActivePrimitiveBuffer->tex2[v6].v - g_ActivePrimitiveBuffer->tex2[g_Rasterizer_LeftEdgeIdx].v;
            g_LeftEdge_dVdX2 = (v14 << 16) / v8;
        }
    }
    g_Rasterizer_LeftEdgeIdx = v6;
    g_LeftEdge_TargetX = g_ActivePrimitiveBuffer->coords[v6].y;
    LOWORD(v5) = g_Rasterizer_RightEdgeIdx;
    v15 = (uint16_t)(g_Rasterizer_RightEdgeIdx - g_Rasterizer_EdgeDirection);
    if ((int16_t)(g_Rasterizer_RightEdgeIdx - g_Rasterizer_EdgeDirection) >= 0)
    {
        if ((int16_t)v15 >= (int16_t)g_ActivePrimitiveBuffer->num_verts)
            LOWORD(v15) = 0;
    }
    else
    {
        LOWORD(v15) = g_ActivePrimitiveBuffer->num_verts - 1;
    }
    v16 = (int16_t)(g_ActivePrimitiveBuffer->coords[v15].y - g_ActivePrimitiveBuffer->coords[v5].y);
    v17 = v16;
    LOWORD(v16) = g_ActivePrimitiveBuffer->coords[v5].x;
    v18 = v16 << 16;
    g_Accum_RightEdge_Y = v18;
    g_RightEdge_dYdX2 = 0;
    g_RightEdge_dVdX = 0;
    g_RightEdge_dUdX = 0;
    g_RightEdge_dVdX2 = 0;
    g_RightEdge_dUdX2 = 0;
    g_RightEdge_dYdX = 0;
    if (v17)
    {
        LOWORD(v18) = g_ActivePrimitiveBuffer->coords[v15].x - g_ActivePrimitiveBuffer->coords[v5].x;
        v18 = (v18 << 16) / v17;
        g_RightEdge_dYdX = v18;
    }
    if (g_GfxRenderState.hasGouraudShading)
    {
        LOWORD(v18) = g_ActivePrimitiveBuffer->vertex_light[v5];
        v18 = (v18 << 16) + 0x8000;
        g_Accum_RightEdge_Y2 = v18;
        if (v17)
        {
            LOWORD(v18) = g_ActivePrimitiveBuffer->vertex_light[v15] - g_ActivePrimitiveBuffer->vertex_light[v5];
            v18 = (v18 << 16) / v17;
            g_RightEdge_dYdX2 = v18;
        }
    }
    if (g_GfxRenderState.hasPrimaryTexture)
    {
        LOWORD(v18) = g_ActivePrimitiveBuffer->tex1[v5].u;
        v19 = (v18 << 16) + 0x8000;
        g_Accum_RightEdge_U.shifted.integer_part = v19;
        LOWORD(v19) = g_ActivePrimitiveBuffer->tex1[v5].v;
        v18 = (v19 << 16) + 0x8000;
        g_Accum_RightEdge_V.shifted.integer_part = v18;
        if (v17)
        {
            LOWORD(v18) = g_ActivePrimitiveBuffer->tex1[v15].u - g_ActivePrimitiveBuffer->tex1[v5].u;
            v20 = (v18 << 16) / v17;
            g_RightEdge_dUdX = v20;
            LOWORD(v20) = g_ActivePrimitiveBuffer->tex1[v15].v - g_ActivePrimitiveBuffer->tex1[v5].v;
            v18 = (v20 << 16) / v17;
            g_RightEdge_dVdX = v18;
        }
    }
    if (g_GfxRenderState.hasSecondaryTexture)
    {
        LOWORD(v18) = g_ActivePrimitiveBuffer->tex2[v5].u;
        v21 = (v18 << 16) + 0x8000;
        g_Accum_RightEdge_U2 = v21;
        LOWORD(v21) = g_ActivePrimitiveBuffer->tex2[v5].v;
        v22 = (v21 << 16) + 0x8000;
        g_Accum_RightEdge_V2 = v22;
        if (v17)
        {
            LOWORD(v22) = g_ActivePrimitiveBuffer->tex2[v15].u - g_ActivePrimitiveBuffer->tex2[v5].u;
            v23 = (v22 << 16) / v17;
            g_RightEdge_dUdX2 = v23;
            LOWORD(v23) = g_ActivePrimitiveBuffer->tex2[v15].v - g_ActivePrimitiveBuffer->tex2[v5].v;
            g_RightEdge_dVdX2 = (v23 << 16) / v17;
        }
    }
    g_Rasterizer_RightEdgeIdx = v15;
    g_RightEdge_TargetX = g_ActivePrimitiveBuffer->coords[v15].y;
    g_RasterizerCurrentX = g_ActivePrimitiveBuffer->coords[(uint16_t)g_PrimBounds_MinY_Idx].y;
    if (g_RasterizerCurrentX < (uint16_t)g_ClipMinY)
    {
        g_Rasterizer_ClampBoundX = (uint16_t)g_ClipMinY;
        do
        {
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            g_Accum_LeftEdge_Y2 += g_LeftEdge_dYdX2;
            g_Accum_RightEdge_Y2 += g_RightEdge_dYdX2;
            g_Accum_LeftEdge_U2 += g_LeftEdge_dUdX2;
            g_Accum_LeftEdge_V2 += g_LeftEdge_dVdX2;
            g_Accum_RightEdge_U2 += g_RightEdge_dUdX2;
            g_Accum_RightEdge_V2 += g_RightEdge_dVdX2;
            if (++g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        } while (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX);
    }
    y = (uint16_t)v0->coords[(uint16_t)g_PrimBounds_MaxY_Idx].y;
    if ((int16_t)y > g_ClipMaxY)
    {
        LOWORD(y) = g_ClipMaxY;
        ++y;
    }
    g_Rasterizer_ClampBoundX = y;
}

//----- (004A8FAA) --------------------------------------------------------
void Gfx_RasterizeColumn_Opaque_8bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_13;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_13;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_13;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    LOBYTE(v9) = *v8;
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    *v5 = *v9;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    v9 = g_ActivePaletteBuffer16;
                    ++v5;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_13:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9195) --------------------------------------------------------
void Gfx_RasterizeColumn_Opaque_16bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_13;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_13;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_13;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][2 * v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    BYTE1(v9) = *v8;
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    *(short*)v5 = *(short*)v9;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    v9 = g_ActivePaletteBuffer16;
                    v5 += 2;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_13:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9386) --------------------------------------------------------
void Gfx_RasterizeColumn_Opaque_32bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_13;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_13;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_13;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][4 * v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    BYTE1(v9) = *v8;
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    *(int*)v5 = *(int*)v9;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    v9 = g_ActivePaletteBuffer16;
                    v5 += 4;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_13:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9576) --------------------------------------------------------
void Gfx_RasterizeColumn_Translucent_8bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    while (1)
                    {
                        LOBYTE(v9) = *v8;
                        if (!*v8)
                            break;
                        v12 = __CFADD__(v7, v10);
                        v10 += v7;
                        LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                        v12 = __CFADD__(v6, v11);
                        v11 += v6;
                        *v5 = *v9;
                        BYTE1(v8) += BYTE1(v6) + v12;
                        v9 = g_ActivePaletteBuffer16;
                        ++v5;
                        LOWORD(v10) = v10 - 1;
                        if (!(short)v10)
                            goto LABEL_16;
                    }
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    ++v5;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9779) --------------------------------------------------------
void Gfx_RasterizeColumn_Translucent_16bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][2 * v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    while (1)
                    {
                        BYTE1(v9) = *v8;
                        if (!*v8)
                            break;
                        v12 = __CFADD__(v7, v10);
                        v10 += v7;
                        LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                        v12 = __CFADD__(v6, v11);
                        v11 += v6;
                        *(short*)v5 = *(short*)v9;
                        BYTE1(v8) += BYTE1(v6) + v12;
                        v9 = g_ActivePaletteBuffer16;
                        v5 += 2;
                        LOWORD(v10) = v10 - 1;
                        if (!(short)v10)
                            goto LABEL_16;
                    }
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    v5 += 2;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9984) --------------------------------------------------------
void Gfx_RasterizeColumn_32bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    int32_t v6; // ecx
    int32_t v7; // esi
    uint8_t* v8; // ebx
    uint8_t* v9; // edx
    int v10; // eax
    int v11; // ebp
    bool v12; // cf

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][4 * v1];
                v6 = g_Column_dVdY.shifted.integer_part << 16;
                LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part);
                BYTE1(v6) = BYTE2(g_Column_dVdY.shifted.integer_part);
                v7 = g_Column_dUdY.shifted.integer_part << 16;
                v8 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v8) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v8) = g_Column_CurrentU.fp8.b3;
                BYTE1(v8) = g_Column_CurrentV.fp8.b3;
                v9 = g_ActivePaletteBuffer16;
                v10 = g_Column_CurrentU.fpAsInt << 16;
                LOWORD(v10) = v4;
                v11 = g_Column_CurrentV.fpAsInt << 16;
                do
                {
                    while (1)
                    {
                        BYTE1(v9) = *v8;
                        if (!*v8)
                            break;
                        v12 = __CFADD__(v7, v10);
                        v10 += v7;
                        LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                        v12 = __CFADD__(v6, v11);
                        v11 += v6;
                        *(int*)v5 = *(int*)v9;
                        BYTE1(v8) += BYTE1(v6) + v12;
                        v9 = g_ActivePaletteBuffer16;
                        v5 += 4;
                        LOWORD(v10) = v10 - 1;
                        if (!(short)v10)
                            goto LABEL_16;
                    }
                    v12 = __CFADD__(v7, v10);
                    v10 += v7;
                    LOBYTE(v8) = v6 + v12 + (uint8_t)v8;
                    v5 += 4;
                    v12 = __CFADD__(v6, v11);
                    v11 += v6;
                    BYTE1(v8) += BYTE1(v6) + v12;
                    LOWORD(v10) = v10 - 1;
                } while ((short)v10);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9B8E) --------------------------------------------------------
void Gfx_RasterizeColumn_Translucent_555()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    uint8_t* v6; // ebx
    int32_t fp32; // esi
    int32_t v8; // ebp
    uint8_t* v9; // ecx
    uint8_t* v10; // edx
    uint8_t* v11; // ebx
    bool v12; // cf
    int16_t v13; // ax
    int16_t v14; // bx

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                g_Column_HeightCounter = v4;
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][2 * v1];
                v6 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v6) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v6) = g_Column_CurrentU.fp8.b3;
                BYTE1(v6) = g_Column_CurrentV.fp8.b3;
                g_GfxRenderState.pTextelLookAhead = v6;
                fp32 = g_Accum_RightEdge_U.main.fp32;
                v8 = g_Accum_RightEdge_V.main.fp32;
                v9 = (uint8_t*)((uintptr_t)g_pAlignedTileGraphicsBuffer & ~(uintptr_t)0xFFFF);
                HIWORD(v9) = HIWORD(g_pAlignedTileGraphicsBuffer);
                v10 = g_ActivePaletteBuffer16;
                do
                {
                    while (1)
                    {
                        v11 = (uint8_t*)((uintptr_t)g_GfxRenderState.pTextelLookAhead & ~(uintptr_t)0xFFFF);
                        HIWORD(v11) = HIWORD(g_GfxRenderState.pTextelLookAhead);
                        BYTE1(v10) = *g_GfxRenderState.pTextelLookAhead;
                        if (!*g_GfxRenderState.pTextelLookAhead)
                            break;
                        v12 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                        fp32 += g_Column_dUdY.main.fp32;
                        LOBYTE(v11) = BYTE2(g_Column_dUdY.shifted.integer_part) + v12 + LOBYTE(g_GfxRenderState.pTextelLookAhead);
                        v12 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                        v8 += g_Column_dVdY.main.fp32;
                        BYTE1(v11) = BYTE2(g_Column_dVdY.shifted.integer_part) + v12 + BYTE1(g_GfxRenderState.pTextelLookAhead);
                        g_GfxRenderState.pTextelLookAhead = v11;
                        LOBYTE(v9) = *(short*)v5;
                        BYTE1(v9) = *v10;
                        LOWORD(v9) = (uint16_t)v9 & 0x1F1F;
                        LOBYTE(v13) = *v9;
                        LOBYTE(v9) = (uint8_t)HIBYTE(*(short*)v5) >> 2;
                        BYTE1(v9) = v10[1] >> 2;
                        HIBYTE(v13) = 4 * *v9;
                        LOBYTE(v9) = (*(short*)v5 >> 5) & 0x1F;
                        v14 = (*(short*)v10 >> 5) & 0x1F;
                        BYTE1(v9) = (*(short*)v10 >> 5) & 0x1F;
                        LOBYTE(v14) = *v9;
                        *(short*)v5 = 32 * v14 + v13;
                        v5 += 2;
                        if (!--g_Column_HeightCounter)
                            goto LABEL_16;
                    }
                    v12 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                    fp32 += g_Column_dUdY.main.fp32;
                    LOBYTE(v11) = BYTE2(g_Column_dUdY.shifted.integer_part) + v12 + LOBYTE(g_GfxRenderState.pTextelLookAhead);
                    v12 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                    v8 += g_Column_dVdY.main.fp32;
                    BYTE1(v11) = BYTE2(g_Column_dVdY.shifted.integer_part) + v12 + BYTE1(g_GfxRenderState.pTextelLookAhead);
                    g_GfxRenderState.pTextelLookAhead = v11;
                    v5 += 2;
                    --g_Column_HeightCounter;
                } while (g_Column_HeightCounter);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004A9DF9) --------------------------------------------------------
void Gfx_RasterizeColumn_Translucent_565()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    uint8_t* v5; // edi
    uint8_t* v6; // ebx
    int32_t fp32; // esi
    int32_t v8; // ebp
    uint8_t* v9; // ecx
    uint8_t* v10; // edx
    uint8_t* v11; // ebx
    bool v12; // cf
    int16_t v13; // ax
    int16_t v14; // bx

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                g_Column_HeightCounter = v4;
                v5 = &g_ScanlineBufferTable[g_RasterizerCurrentX][2 * v1];
                v6 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v6) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v6) = g_Column_CurrentU.fp8.b3;
                BYTE1(v6) = g_Column_CurrentV.fp8.b3;
                g_GfxRenderState.pTextelLookAhead = v6;
                fp32 = g_Accum_RightEdge_U.main.fp32;
                v8 = g_Accum_RightEdge_V.main.fp32;
                v9 = (uint8_t*)((uintptr_t)g_pAlignedTileGraphicsBuffer & ~(uintptr_t)0xFFFF);
                HIWORD(v9) = HIWORD(g_pAlignedTileGraphicsBuffer);
                v10 = g_ActivePaletteBuffer16;
                do
                {
                    while (1)
                    {
                        v11 = (uint8_t*)((uintptr_t)g_GfxRenderState.pTextelLookAhead & ~(uintptr_t)0xFFFF);
                        HIWORD(v11) = HIWORD(g_GfxRenderState.pTextelLookAhead);
                        BYTE1(v10) = *g_GfxRenderState.pTextelLookAhead;
                        if (!*g_GfxRenderState.pTextelLookAhead)
                            break;
                        v12 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                        fp32 += g_Column_dUdY.main.fp32;
                        LOBYTE(v11) = BYTE2(g_Column_dUdY.shifted.integer_part) + v12 + LOBYTE(g_GfxRenderState.pTextelLookAhead);
                        v12 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                        v8 += g_Column_dVdY.main.fp32;
                        BYTE1(v11) = BYTE2(g_Column_dVdY.shifted.integer_part) + v12 + BYTE1(g_GfxRenderState.pTextelLookAhead);
                        g_GfxRenderState.pTextelLookAhead = v11;
                        LOBYTE(v9) = *(short*)v5;
                        BYTE1(v9) = *v10;
                        LOWORD(v9) = (uint16_t)v9 & 0x1F1F;
                        LOBYTE(v13) = *v9;
                        LOBYTE(v9) = (uint8_t)HIBYTE(*(short*)v5) >> 3;
                        BYTE1(v9) = v10[1] >> 3;
                        HIBYTE(v13) = 8 * *v9;
                        LOBYTE(v9) = (*(short*)v5 >> 5) & 0x3F;
                        v14 = (*(short*)v10 >> 5) & 0x3F;
                        BYTE1(v9) = (*(short*)v10 >> 5) & 0x3F;
                        LOBYTE(v14) = *v9;
                        *(short*)v5 = 32 * v14 + v13;
                        v5 += 2;
                        if (!--g_Column_HeightCounter)
                            goto LABEL_16;
                    }
                    v12 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                    fp32 += g_Column_dUdY.main.fp32;
                    LOBYTE(v11) = BYTE2(g_Column_dUdY.shifted.integer_part) + v12 + LOBYTE(g_GfxRenderState.pTextelLookAhead);
                    v12 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                    v8 += g_Column_dVdY.main.fp32;
                    BYTE1(v11) = BYTE2(g_Column_dVdY.shifted.integer_part) + v12 + BYTE1(g_GfxRenderState.pTextelLookAhead);
                    g_GfxRenderState.pTextelLookAhead = v11;
                    v5 += 2;
                    --g_Column_HeightCounter;
                } while (g_Column_HeightCounter);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004AA064) --------------------------------------------------------
void Gfx_RasterizeColumn_Translucent_32bit()
{
    int v0; // ebp
    int v1; // edi
    int v2; // ebx
    int v3; // esi
    int v4; // ebp
    int* v5; // edi
    uint8_t* v6; // ebx
    int32_t fp32; // esi
    int32_t v8; // ebp
    uint8_t* v9; // ecx
    uint8_t* v10; // edx
    bool v11; // cf
    int v12; // eax
    int v13; // eax

    Gfx_Rasterize_SetupLeftAndRightEdges();
    if (g_RasterizerCurrentX < g_Rasterizer_ClampBoundX)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        while (1)
        {
            v0 = g_Accum_LeftEdge_Y >> 16;
            v1 = g_Accum_RightEdge_Y >> 16;
            v2 = (g_Accum_LeftEdge_Y >> 16) - (g_Accum_RightEdge_Y >> 16);
            if (v2 <= 0)
                goto LABEL_16;
            g_Column_CurrentV.fpAsInt = g_Accum_RightEdge_V.shifted.integer_part;
            g_Column_CurrentU.fpAsInt = g_Accum_RightEdge_U.shifted.integer_part;
            g_Column_dVdY.shifted.integer_part = (g_Accum_LeftEdge_V - g_Accum_RightEdge_V.shifted.integer_part) / v2;
            g_Column_dUdY.shifted.integer_part = (g_Accum_LeftEdge_U - g_Accum_RightEdge_U.shifted.integer_part) / v2;
            if (SHIWORD(g_Accum_LeftEdge_Y) > g_ClipMaxX)
            {
                if (SHIWORD(g_Accum_RightEdge_Y) > g_ClipMaxX)
                    goto LABEL_16;
                LOWORD(v0) = g_ClipMaxX;
                ++v0;
            }
            if (SHIWORD(g_Accum_RightEdge_Y) < g_ClipMinX)
            {
                if ((int16_t)v0 < g_ClipMinX)
                    goto LABEL_16;
                v3 = (uint16_t)g_ClipMinX - v1;
                g_Column_CurrentU.fpAsInt += v3 * g_Column_dUdY.shifted.integer_part;
                g_Column_CurrentV.fpAsInt += v3 * g_Column_dVdY.shifted.integer_part;
                v1 = (uint16_t)g_ClipMinX;
            }
            v4 = v0 - v1;
            if (v4 > 0)
            {
                g_Column_HeightCounter = v4;
                v5 = (int*)&g_ScanlineBufferTable[g_RasterizerCurrentX][4 * v1];
                v6 = (uint8_t*)((uintptr_t)g_GfxRenderState.zDepth & ~(uintptr_t)0xFFFF);
                HIWORD(v6) = HIWORD(g_GfxRenderState.zDepth);
                LOBYTE(v6) = g_Column_CurrentU.fp8.b3;
                BYTE1(v6) = g_Column_CurrentV.fp8.b3;
                fp32 = g_Accum_RightEdge_U.main.fp32;
                v8 = g_Accum_RightEdge_V.main.fp32;
                v9 = (uint8_t*)((uintptr_t)g_pAlignedTileGraphicsBuffer & ~(uintptr_t)0xFFFF);
                HIWORD(v9) = HIWORD(g_pAlignedTileGraphicsBuffer);
                v10 = g_ActivePaletteBuffer16;
                do
                {
                    while (1)
                    {
                        BYTE1(v10) = *v6;
                        if (!*v6)
                            break;
                        v11 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                        fp32 += g_Column_dUdY.main.fp32;
                        LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part) + v11 + (uint8_t)v6;
                        v11 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                        v8 += g_Column_dVdY.main.fp32;
                        BYTE1(v6) += BYTE2(g_Column_dVdY.shifted.integer_part) + v11;
                        v12 = *v5;
                        LOBYTE(v9) = *v5;
                        BYTE1(v9) = *v10;
                        LOBYTE(v12) = *v9;
                        LOBYTE(v9) = BYTE1(*v5);
                        BYTE1(v9) = v10[1];
                        BYTE1(v12) = *v9;
                        v13 = __ROR4__(v12, 16);
                        LOBYTE(v9) = v13;
                        BYTE1(v9) = v10[2];
                        LOWORD(v13) = (uint8_t)*v9;
                        *v5++ = __ROR4__(v13, 16);
                        if (!--g_Column_HeightCounter)
                            goto LABEL_16;
                    }
                    v11 = __CFADD__(g_Column_dUdY.main.fp32, fp32);
                    fp32 += g_Column_dUdY.main.fp32;
                    LOBYTE(v6) = BYTE2(g_Column_dUdY.shifted.integer_part) + v11 + (uint8_t)v6;
                    v11 = __CFADD__(g_Column_dVdY.main.fp32, v8);
                    v8 += g_Column_dVdY.main.fp32;
                    BYTE1(v6) += BYTE2(g_Column_dVdY.shifted.integer_part) + v11;
                    ++v5;
                    --g_Column_HeightCounter;
                } while (g_Column_HeightCounter);
            }
        LABEL_16:
            g_Accum_LeftEdge_Y += g_LeftEdge_dYdX;
            g_Accum_RightEdge_Y += g_RightEdge_dYdX;
            g_Accum_LeftEdge_U += g_LeftEdge_dUdX;
            g_Accum_LeftEdge_V += g_LeftEdge_dVdX;
            g_Accum_RightEdge_U.shifted.integer_part += g_RightEdge_dUdX;
            g_Accum_RightEdge_V.shifted.integer_part += g_RightEdge_dVdX;
            if (++g_RasterizerCurrentX >= g_Rasterizer_ClampBoundX)
                return;
            if (g_RasterizerCurrentX == g_LeftEdge_TargetX)
                Gfx_Rasterize_AdvanceLeftEdge(g_LeftEdge_TargetX);
            if (g_RasterizerCurrentX == g_RightEdge_TargetX)
                Gfx_Rasterize_AdvanceRightEdge(g_RightEdge_TargetX);
        }
    }
}

//----- (004AA35E) --------------------------------------------------------
void Gfx_RasterizeGlyphPrimitive8BPP()
{
    int v0; // eax
    int v1; // ebx
    int x; // eax
    int v3; // ecx
    int y; // eax
    int v5; // eax
    int v6; // edx
    int v7; // ecx
    int fixedAccumulatorY; // eax
    int v9; // eax
    int v10; // edx
    int textureWidth; // ecx
    int v12; // eax
    int v13; // edx
    int v14; // ebx
    int textureHeight; // ecx
    uint8_t* v16; // ebx
    int fixedStepY; // edx
    unsigned int v18; // esi
    int v19; // ecx
    uint8_t* v20; // edi
    uint8_t* v21; // eax
    unsigned int currentPixelY_low; // ebp

    LOWORD(v0) = g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedAccumulatorY = (v0 << 16) + 0x8000;
    g_GfxRenderState.baseLight = g_ActivePrimitiveBuffer->vertex_light[0];
    g_GfxRenderState.textureWidth = g_ActivePrimitiveBuffer->tex1[1].u - g_ActivePrimitiveBuffer->tex1[0].u + 1;
    g_Column_HeightCounter = g_GfxRenderState.textureWidth;
    x = (uint16_t)g_ActivePrimitiveBuffer->coords[1].x;
    LOWORD(x) = x - g_ActivePrimitiveBuffer->coords[0].x;
    g_GfxRenderState.fixedStepY = (x << 16) / g_GfxRenderState.textureWidth;
    g_GfxRenderState.textureHeight = g_ActivePrimitiveBuffer->tex1[1].v - g_ActivePrimitiveBuffer->tex1[0].v;
    v3 = g_GfxRenderState.textureHeight++;
    y = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    LOWORD(y) = y - g_ActivePrimitiveBuffer->coords[0].y;
    g_GfxRenderState.fixedStepX = (y << 16) / v3;
    v5 = (uint16_t)g_ActivePrimitiveBuffer->coords[1].y;
    if ((int16_t)v5 > g_ClipMaxY)
        LOWORD(v5) = g_ClipMaxY;
    g_Rasterizer_ClampBoundX = (v5 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[1].x > g_ClipMaxX)
    {
        v6 = 1;
        LOWORD(v1) = g_ClipMaxX + 1;
        v1 <<= 16;
        v7 = g_Column_HeightCounter;
        fixedAccumulatorY = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            fixedAccumulatorY += g_GfxRenderState.fixedStepY;
            if (fixedAccumulatorY >= v1)
                break;
            ++v6;
            --v7;
        } while (v7);
        g_Column_HeightCounter = v6;
    }
    g_RasterizerCurrentX = 0;
    HIWORD(v9) = 0;
    if (g_ActivePrimitiveBuffer->coords[0].x < g_ClipMinX)
    {
        v10 = 1;
        LOWORD(v1) = g_ClipMinX;
        v1 <<= 16;
        textureWidth = g_GfxRenderState.textureWidth;
        v9 = g_GfxRenderState.fixedAccumulatorY;
        do
        {
            v9 += g_GfxRenderState.fixedStepY;
            if (v9 >= v1)
                break;
            ++v10;
            --textureWidth;
        } while (textureWidth);
        g_Column_HeightCounter -= v10;
        g_GfxRenderState.fixedAccumulatorY = v9;
        g_RasterizerCurrentX = v10;
    }
    LOWORD(v9) = g_ActivePrimitiveBuffer->coords[0].y;
    v12 = (v9 << 16) + 0x8000;
    if (g_ActivePrimitiveBuffer->coords[0].y < g_ClipMinY)
    {
        v13 = 1;
        LOWORD(v1) = g_ClipMinY;
        v14 = v1 << 16;
        textureHeight = g_GfxRenderState.textureHeight;
        do
        {
            g_RasterizerCurrentX += g_GfxRenderState.textureWidth;
            v12 += g_GfxRenderState.fixedStepX;
            if (v12 >= v14)
                break;
            ++v13;
            --textureHeight;
        } while (textureHeight);
    }
    g_GfxRenderState.fixedAccumulatorX = v12;
    g_GfxRenderState.textelStridePadding = g_GfxRenderState.textureWidth - g_Column_HeightCounter;
    v16 = &g_ActivePrimitiveBuffer->srcTexelPtr[g_RasterizerCurrentX];
    g_GfxRenderState.currentPixelY = HIWORD(g_GfxRenderState.fixedAccumulatorY);
    fixedStepY = g_GfxRenderState.fixedStepY;
    if (v12 < g_Rasterizer_ClampBoundX && g_Column_HeightCounter > 0)
    {
        g_ActivePaletteBuffer16 = g_ActiveColorPalettePtr;
        do
        {
            v18 = g_GfxRenderState.currentPixelY << 16;
            v19 = g_Column_HeightCounter;
            v20 = g_ScanlineBufferTable[HIWORD(g_GfxRenderState.fixedAccumulatorX)];
            v21 = g_ActivePaletteBuffer16;
            currentPixelY_low = LOWORD(g_GfxRenderState.currentPixelY);
            do
            {
                if (*v16)
                {
                    LOBYTE(v21) = *v16;
                    v20[currentPixelY_low] = *v21;
                }
                v18 += fixedStepY;
                ++v16;
                currentPixelY_low = HIWORD(v18);
                v21 = g_ActivePaletteBuffer16;
            } while (v19-- > 1);
            v16 += g_GfxRenderState.textelStridePadding;
            g_GfxRenderState.fixedAccumulatorX += g_GfxRenderState.fixedStepX;
        } while (g_GfxRenderState.fixedAccumulatorX <= g_Rasterizer_ClampBoundX);
    }
}
// 4AA36F: variable 'v0' is possibly undefined
// 4AA42E: variable 'v1' is possibly undefined

//----- (004AB5CC) --------------------------------------------------------
void Gfx_Unknown_DisableEnable()
{
    //only applies for DOS
    //int v0; // ecx
    //_disable();
    //v0 = 2;
    //do
    //    --v0;
    //while (v0);
    //_enable();
}

//----- (004A6FB0) --------------------------------------------------------
void Gfx_RasterizePrimitive()
{
    uint16_t v0; // [esp+Ch] [ebp-4h]

    Gfx_ComputePrimitiveBounds();
    g_Rasterizer_RightEdgeIdx = g_PrimBounds_MinY_Idx + 1;
    if (g_ActivePrimitiveBuffer->num_verts <= (int16_t)(g_PrimBounds_MinY_Idx + 1))
        g_Rasterizer_RightEdgeIdx -= g_ActivePrimitiveBuffer->num_verts;
    while (g_ActivePrimitiveBuffer->coords[(int16_t)g_Rasterizer_RightEdgeIdx].y == g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
    {
        if (g_ActivePrimitiveBuffer->num_verts <= (int16_t)++g_Rasterizer_RightEdgeIdx)
            g_Rasterizer_RightEdgeIdx -= g_ActivePrimitiveBuffer->num_verts;
    }
    if ((int16_t)--g_Rasterizer_RightEdgeIdx < 0)
        g_Rasterizer_RightEdgeIdx += g_ActivePrimitiveBuffer->num_verts;
    g_Rasterizer_LeftEdgeIdx = g_PrimBounds_MinY_Idx - 1;
    if ((int16_t)(g_PrimBounds_MinY_Idx - 1) < 0)
        g_Rasterizer_LeftEdgeIdx += g_ActivePrimitiveBuffer->num_verts;
    while (g_ActivePrimitiveBuffer->coords[(int16_t)g_Rasterizer_LeftEdgeIdx].y == g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
    {
        if ((int16_t)--g_Rasterizer_LeftEdgeIdx < 0)
            g_Rasterizer_LeftEdgeIdx += g_ActivePrimitiveBuffer->num_verts;
    }
    if (g_ActivePrimitiveBuffer->num_verts <= (int16_t)++g_Rasterizer_LeftEdgeIdx)
        g_Rasterizer_LeftEdgeIdx -= g_ActivePrimitiveBuffer->num_verts;
    if (g_Rasterizer_EdgeDirection == 1)
    {
        v0 = g_Rasterizer_LeftEdgeIdx;
        g_Rasterizer_LeftEdgeIdx = g_Rasterizer_RightEdgeIdx;
        g_Rasterizer_RightEdgeIdx = v0;
    }
    if (g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxX_Idx].x >= g_ClipMinX
        && g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinX_Idx].x <= g_ClipMaxX
        && g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxY_Idx].y >= g_ClipMinY
        && g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y <= g_ClipMaxY
        && g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxX_Idx].x > g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinX_Idx].x
        && g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxY_Idx].y > g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
    {
        if (g_ActivePrimitiveBuffer->draw_mode == 2)
        {
            if (g_RenderColorDepth == 32)
                Gfx_RasterizeColumn_32bit();
            else
                Gfx_RasterizeColumn_Translucent_16bit();
        }
        else if (g_RenderColorDepth == 32)
        {
            Gfx_RasterizeColumn_Translucent_32bit();
        }
        else if (g_RenderColorDepth == 16)
        {
            Gfx_RasterizeColumn_Translucent_565();
        }
        else
        {
            Gfx_RasterizeColumn_Translucent_555();
        }
    }
}

//----- (004A7C89) --------------------------------------------------------
void Gfx_SetupOverlayPolygon(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight)
{
    ActivePrimitiveBuffer2 v11; // [esp+24h] [ebp-4Ch] BYREF
    uint32_t v12; // [esp+6Ch] [ebp-4h]

#ifdef ATG_ENHANCEMENTS
    if (Hw_IsActive())
    {
        Hw_SetupOverlayPolygon(
            packedTextureHandle, x0, x1, x2, x3, y0, y1, y2, y3, textureWidth, textureHeight);
        return;
    }
#endif

    g_ActivePrimitiveBuffer = &v11;
    v11.draw_mode = 66;
    v11.vertex_light[0] = 0;
    v11.coords[0].x = x0;
    v11.coords[0].y = y0;
    v11.coords[1].x = x1;
    v11.coords[1].y = y1;
    v11.coords[2].x = x2;
    v11.coords[2].y = y2;
    v11.coords[3].x = x3;
    v11.coords[3].y = y3;
    v11.num_verts = 4;
    v11.srcTexelPtr = (uint8_t*)(packedTextureHandle & ~(uintptr_t)0xFFFF);
    v12 = (uint32_t)(packedTextureHandle & 0xFF00);
    v12 >>= 8;
    v11.tex1[0].u = packedTextureHandle + textureWidth - 1;
    v11.tex1[0].v = v12;
    v11.tex1[1].u = packedTextureHandle;
    v11.tex1[1].v = v12;
    v11.tex1[2].u = packedTextureHandle;
    v11.tex1[2].v = v12 + textureHeight - 1;
    v11.tex1[3].u = v11.tex1[0].u;
    v11.tex1[3].v = v11.tex1[2].v;
    g_Rasterizer_EdgeDirection = -1;
    Gfx_ComputePrimitiveBounds();
    if (g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxY_Idx].y != g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
        Gfx_RasterizePrimitive();
}

//----- (004A79D0) --------------------------------------------------------
void Gfx_RasterizePrimitiveSetup(
    uint32_t renderFlags,
    uint32_t textureId,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t u0,
    int16_t u1,
    int16_t u2,
    int16_t u3,
    int16_t v0,
    int16_t v1,
    int16_t v2,
    int16_t v3)
{
    ActivePrimitiveBuffer2 v18; // [esp+1Ch] [ebp-40h] BYREF
    uint8_t* v19; // [esp+54h] [ebp-8h]
    int v20; // [esp+58h] [ebp-4h]

#ifdef ATG_ENHANCEMENTS
    if (Hw_IsActive() && !Hw_IsHudPass())
    {
        Hw_RasterizePrimitiveSetup(
            renderFlags, textureId, x0, x1, x2, x3, y0, y1, y2, y3, u0, u1, u2, u3, v0, v1, v2, v3);
        return;
    }
#endif

    Gfx_Cache_LoadAnimFrame(textureId, renderFlags);
    v19 = g_ActiveTexturePtr;
    v20 = g_ActiveTexOriginU;
    g_ActivePrimitiveBuffer = &v18;
    if ((int8_t)renderFlags >= 0)
        v18.draw_mode = 2;
    else
        v18.draw_mode = 6;
    v18.srcTexelPtr = v19;
    v18.vertex_light[0] = 0;
    v18.coords[0].x = x0;
    v18.coords[0].y = y0;
    v18.coords[1].x = x1;
    v18.coords[1].y = y1;
    v18.coords[2].x = x2;
    v18.coords[2].y = y2;
    v18.coords[3].x = x3;
    v18.coords[3].y = y3;
    if (u3 >= 0)
        v18.num_verts = 4;
    else
        v18.num_verts = 3;
    v18.tex1[0].u = v20 + u0;
    v18.tex1[0].v = g_ActiveTexOriginV + v0;
    v18.tex1[1].u = v20 + u1;
    v18.tex1[1].v = g_ActiveTexOriginV + v1;
    v18.tex1[2].u = v20 + u2;
    v18.tex1[2].v = g_ActiveTexOriginV + v2;
    v18.tex1[3].u = v20 + u3;
    v18.tex1[3].v = g_ActiveTexOriginV + v3;
    g_Rasterizer_EdgeDirection = -1;
    Gfx_ComputePrimitiveBounds();
    if (g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxY_Idx].y != g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
        Gfx_RasterizePrimitive();
}

//----- (004A7B3C) --------------------------------------------------------
void Gfx_SetupSolidPolygon(
    uintptr_t packedTextureHandle,
    int16_t x0,
    int16_t x1,
    int16_t x2,
    int16_t x3,
    int16_t y0,
    int16_t y1,
    int16_t y2,
    int16_t y3,
    int16_t textureWidth,
    int16_t textureHeight)
{
    ActivePrimitiveBuffer2 v11; // [esp+24h] [ebp-4Ch] BYREF
    uint32_t v12; // [esp+6Ch] [ebp-4h]

#ifdef ATG_ENHANCEMENTS
    if (Hw_IsActive() && !Hw_IsHudPass())
    {
        Hw_SetupSolidPolygon(
            packedTextureHandle, x0, x1, x2, x3, y0, y1, y2, y3, textureWidth, textureHeight);
        return;
    }
#endif

    g_ActivePrimitiveBuffer = &v11;
    v11.draw_mode = 2;
    v11.vertex_light[0] = 0;
    v11.coords[0].x = x0;
    v11.coords[0].y = y0;
    v11.coords[1].x = x1;
    v11.coords[1].y = y1;
    v11.coords[2].x = x2;
    v11.coords[2].y = y2;
    v11.coords[3].x = x3;
    v11.coords[3].y = y3;
    v11.num_verts = 4;
    v11.srcTexelPtr = (uint8_t*)(packedTextureHandle & ~(uintptr_t)0xFFFF);
    v12 = (uint32_t)(packedTextureHandle & 0xFF00);
    v12 >>= 8;
    v11.tex1[0].u = textureWidth + packedTextureHandle - 1;
    v11.tex1[0].v = v12;
    v11.tex1[1].u = packedTextureHandle;
    v11.tex1[1].v = v12;
    v11.tex1[2].u = packedTextureHandle;
    v11.tex1[2].v = textureHeight + v12 - 1;
    v11.tex1[3].u = v11.tex1[0].u;
    v11.tex1[3].v = v11.tex1[2].v;
    g_Rasterizer_EdgeDirection = -1;
    Gfx_ComputePrimitiveBounds();
    if (g_ActivePrimitiveBuffer->coords[g_PrimBounds_MaxY_Idx].y != g_ActivePrimitiveBuffer->coords[g_PrimBounds_MinY_Idx].y)
        Gfx_RasterizePrimitive();
}

