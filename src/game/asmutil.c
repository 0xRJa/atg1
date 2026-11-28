#include "asmutil.h"
#include <string.h>
#include "gmath.h"

int g_RandomHistory[5] = { 21201, 2442, 11120, 68, 26459 };
int g_DefaultRandomHistory[5] = { 21201, 2442, 11120, 68, 26459 };

//----- (004997AC) --------------------------------------------------------
void Font_BlitGlyph32Bit(uint8_t* srcBuffer, int width, int height, uint8_t* destBuffer)
{
    int v7; // ebx

    do
    {
        v7 = width;
        do
        {
            if (*srcBuffer)
                *destBuffer = *srcBuffer;
            ++destBuffer;
            ++srcBuffer;
            --v7;
        } while (v7);
        destBuffer += 640 - width;
        --height;
    } while (height);
}

//----- (004997E9) --------------------------------------------------------
void Font_BlitClippedGlyph8Bit(
    uint8_t* pSrcPixels,
    int glyphWidth,
    int renderHeight,
    uint8_t* pDestScreen,
    int leftClipOffset,
    int rightClipOffset)
{
    uint8_t* v7; // esi
    int v9; // ebx

    if (glyphWidth - (rightClipOffset + leftClipOffset) > 0)
    {
        v7 = &pSrcPixels[leftClipOffset];
        do
        {
            v9 = glyphWidth - (rightClipOffset + leftClipOffset);
            do
            {
                if (*v7)
                    *pDestScreen = *v7;
                ++pDestScreen;
                ++v7;
                --v9;
            } while (v9);
            pDestScreen += 640 - (glyphWidth - (rightClipOffset + leftClipOffset));
            v7 += rightClipOffset + leftClipOffset;
            --renderHeight;
        } while (renderHeight);
    }
}

//----- (00499844) --------------------------------------------------------
void Font_BlitGlyph16Bit(uint8_t* pSrc, int width, int height, uint16_t* pDest)
{
    int v4; // eax
    uint16_t* v5; // edx
    int v9; // ebx

    v4 = 0;
    v5 = g_FontRenderCurrentConvertedPalette;
    do
    {
        v9 = width;
        do
        {
            if (*pSrc)
            {
                LOBYTE(v4) = *pSrc;
                *pDest = v5[v4];
                v4 = 0;
            }
            ++pDest;
            ++pSrc;
            --v9;
        } while (v9);
        pDest += 640 - width;
        --height;
    } while (height);
}

//----- (0049989C) --------------------------------------------------------
void Font_BlitClippedGlyph16Bit(
    uint8_t* pSrcPixels,
    int glyphWidth,
    int renderHeight,
    uint16_t* pDestScreen,
    int leftClipOffset,
    int rightClipOffset)
{
    int v6; // eax
    uint16_t* v7; // edx
    uint8_t* v9; // esi
    int v11; // ebx

    v6 = 0;
    v7 = g_FontRenderCurrentConvertedPalette;
    if (glyphWidth - (rightClipOffset + leftClipOffset) > 0)
    {
        v9 = &pSrcPixels[leftClipOffset];
        do
        {
            v11 = glyphWidth - (rightClipOffset + leftClipOffset);
            do
            {
                if (*v9)
                {
                    LOBYTE(v6) = *v9;
                    *pDestScreen = v7[v6];
                    v6 = 0;
                }
                ++pDestScreen;
                ++v9;
                --v11;
            } while (v11);
            pDestScreen += 640 - (glyphWidth - (rightClipOffset + leftClipOffset));
            v9 += rightClipOffset + leftClipOffset;
            --renderHeight;
        } while (renderHeight);
    }
}

//----- (00499914) --------------------------------------------------------
int Math_BinarySearchTangentTable(int slopeRatio, const int* pTanTable) //these are handwritten ASM in the original and will never match
{
    int low = 0;
    int high = 255;
    int mid = 0;
    int tableVal;

    while (low <= high)
    {
        mid = (low + high) >> 1;
        tableVal = pTanTable[mid];

        if (slopeRatio >= tableVal)
        {
            if (slopeRatio == tableVal)
                return mid;

            low = mid + 1;
        }
        else
        {
            high = mid - 1; /* When mid = 0, high becomes -1 and loop terminates safely */
        }
    }

    if (mid == 1 && slopeRatio < pTanTable[1])
        return 0;

    if (mid == 255 && slopeRatio > pTanTable[255])
        return 255;

    return low;
}

//----- (00499986) --------------------------------------------------------
int32_t Math_Atan2_FixedPoint(int32_t worldX, int32_t worldY)
{
    /* Every retail exit returns a full EAX value (004999A3-00499A48). */
    int32_t dx = worldX >> 16;
    int32_t dy = worldY >> 16;
    int32_t slopeRatio;
    int32_t index;

    if (dy == 0)
    {
        if (worldX < 0)
        {
            return 0x200;
        }
        return 0;
    }

    if (dx == 0)
    {
        if (dy < 0)
        {
            return 0x300;
        }
        return 0x100;
    }

    slopeRatio = worldX / dy;
    if (slopeRatio < 0)
    {
        slopeRatio = -slopeRatio;
    }

    index = Math_BinarySearchTangentTable(slopeRatio, g_TanTable);

    if (dx >= 0)
    {
        if (dy >= 0)
        {
            /* quadrant 1 */
            return (0x100 - index);
        }
        else
        {
            /* quadrant 4 */
            if (index == 0x100)
            {
                return 0;
            }
            return (index + 0x300);
        }
    }
    else
    {
        if (dy >= 0)
        {
            /* quadrant 2 */
            return (index + 0x100);
        }
        else
        {
            /* quadrant 3 */
            return (0x300 - index);
        }
    }
}

//----- (00499A56) --------------------------------------------------------
int Math_AdvanceRandomSeed() //these are handwritten ASM in the original and will never match
{
    int v0; // ecx
    int v1; // edx

    g_RandomHistory[0] = (g_RandomHistory[3] + g_RandomHistory[2] + g_RandomHistory[1]) & 0x7FFF;
    v0 = 4;
    v1 = 3;
    do
    {
        g_RandomHistory[v1 + 1] = g_RandomHistory[v1];
        --v1;
        --v0;
    } while (v0);
    return g_RandomHistory[0];
}

//----- (00499A8E) --------------------------------------------------------
void Rand_SeedHistoryInit() //these are handwritten ASM in the original and will never match
{
    int v0; // ecx
    int* v1; // ebx
    int* v2; // esi

    v0 = 5;
    v1 = g_DefaultRandomHistory;
    v2 = g_RandomHistory;
    do
    {
        *v2++ = *v1++;
        --v0;
    } while (v0);
}

//----- (00499C45) --------------------------------------------------------
void Gfx_BlitSprite32BPP(
    int32_t screenX,
    int32_t screenY,
    const uint8_t* pSpriteData,
    int32_t spriteWidth,
    int32_t spriteHeight)
{
    int v5; // eax
    uint8_t* v6; // edx
    uint8_t* v7; // edi
    int32_t v10; // ebx
    int v11; // [esp+4h] [ebp-4h]

    v5 = 0;
    v6 = g_ActiveColorPalettePtr;
    v11 = 4 * (g_ScreenWidthPitch - spriteWidth);
    v7 = &g_ScanlineBufferTable[screenY][4 * screenX];
    do
    {
        v10 = spriteWidth;
        do
        {
            if (*pSpriteData)
            {
                BYTE1(v5) = *pSpriteData;
                *(uint32_t*)v7 = *(uint32_t*)&v6[v5];
                v5 = 0;
            }
            v7 += 4;
            ++pSpriteData;
            --v10;
        } while (v10);
        v7 += v11;
        pSpriteData += 256 - spriteWidth;
        --spriteHeight;
    } while (spriteHeight);
}

//----- (00499CBA) --------------------------------------------------------
void Gfx_BlitSprite16BPP(
    int32_t screenX,
    int32_t screenY,
    const uint8_t* pSpriteData,
    int32_t spriteWidth,
    int32_t spriteHeight)
{
    int v5; // eax
    uint8_t* v6; // edx
    uint8_t* v7; // edi
    int32_t v10; // ebx
    int v11; // [esp+4h] [ebp-4h]

    v5 = 0;
    v6 = g_ActiveColorPalettePtr;
    v11 = 2 * (g_ScreenWidthPitch - spriteWidth);
    v7 = &g_ScanlineBufferTable[screenY][2 * screenX];
    do
    {
        v10 = spriteWidth;
        do
        {
            if (*pSpriteData)
            {
                BYTE1(v5) = *pSpriteData;
                *(uint16_t*)v7 = *(uint32_t*)&v6[v5];
                v5 = 0;
            }
            v7 += 2;
            ++pSpriteData;
            --v10;
        } while (v10);
        v7 += v11;
        pSpriteData += 256 - spriteWidth;
        --spriteHeight;
    } while (spriteHeight);
}

//----- (00499D2E) --------------------------------------------------------
void Vram_DecodeSpriteFrame(uint8_t* pDst, uint8_t* pSrc, int data_size)
{
    int v3; // eax
    unsigned int v4; // ecx
    uint8_t* v6; // esi
    uint8_t* v7; // esi
    uint8_t* v8; // edi

    HIWORD(v3) = 0;
    v4 = 0;
    v6 = pSrc;
    do
    {
        LOWORD(v3) = *(uint16_t*)v6;
        v7 = v6 + 2;
        v8 = &pDst[v3];
        LOBYTE(v4) = *v7++;
        memcpy(v8, v7, v4);
        v6 = &v7[v4];
        pDst = &v8[v4];
        v4 = 0;
    } while (v6 != &pSrc[data_size]);
}

//----- (00499D5F) --------------------------------------------------------
void Gfx_BlitGlyph_32Bpp(
    const uint8_t* pGlyphBitmap,
    int32_t width,
    int32_t height,
    uint16_t* pDestBuffer,
    int32_t pitch)
{
    int v5; // eax
    uint8_t* v6; // edx
    int32_t v10; // ebx

    v5 = 0;
    v6 = g_ActiveColorPalettePtr;
    do
    {
        v10 = width;
        do
        {
            if (*pGlyphBitmap)
            {
                BYTE1(v5) = *pGlyphBitmap;
                *(int*)pDestBuffer = *(int*)&v6[v5];
                v5 = 0;
            }
            pDestBuffer += 2;
            ++pGlyphBitmap;
            --v10;
        } while (v10);
        pDestBuffer += 2 * (pitch - width);
        --height;
    } while (height);
}

//----- (00499DB4) --------------------------------------------------------
void Gfx_BlitGlyphPart_32Bpp(
    const uint8_t* pGlyphBitmap,
    int32_t totalWidth,
    int32_t height,
    uint16_t* pDestBuffer,
    int32_t pitch,
    int32_t leftClipOffset,
    int32_t rightClipOffset)
{
    int v7; // eax
    uint8_t* v8; // edx
    const uint8_t* v10; // esi
    int v12; // ebx

    v7 = 0;
    v8 = g_ActiveColorPalettePtr;
    if (totalWidth - (rightClipOffset + leftClipOffset) > 0)
    {
        v10 = &pGlyphBitmap[leftClipOffset];
        do
        {
            v12 = totalWidth - (rightClipOffset + leftClipOffset);
            do
            {
                if (*v10)
                {
                    BYTE1(v7) = *v10;
                    *(int*)pDestBuffer = *(int*)&v8[v7];
                    v7 = 0;
                }
                pDestBuffer += 2;
                ++v10;
                --v12;
            } while (v12);
            pDestBuffer += 2 * (pitch - (totalWidth - (rightClipOffset + leftClipOffset)));
            v10 += rightClipOffset + leftClipOffset;
            --height;
        } while (height);
    }
}

//----- (00499E27) --------------------------------------------------------
void Gfx_BlitGlyph_16Bpp(
    uint8_t* pGlyphBitmap,
    int32_t width,
    int32_t height,
    uint16_t* pDestBuffer,
    int32_t pitch)
{
    int v5; // eax
    uint8_t* v6; // edx
    int32_t v10; // ebx

    v5 = 0;
    v6 = g_ActiveColorPalettePtr;
    do
    {
        v10 = width;
        do
        {
            if (*pGlyphBitmap)
            {
                BYTE1(v5) = *pGlyphBitmap;
                *pDestBuffer = *(int*)&v6[v5];
                v5 = 0;
            }
            ++pDestBuffer;
            ++pGlyphBitmap;
            --v10;
        } while (v10);
        pDestBuffer += pitch - width;
        --height;
    } while (height);
}

//----- (00499E7C) --------------------------------------------------------
void Gfx_BlitGlyphPart_16Bpp(
    uint8_t* pGlyphBitmap,
    int32_t totalWidth,
    int32_t height,
    uint16_t* pDestBuffer,
    int32_t pitch,
    int32_t leftClipOffset,
    int32_t rightClipOffset)
{
    int v7; // eax
    uint8_t* v8; // edx
    uint8_t* v10; // esi
    int v12; // ebx

    v7 = 0;
    v8 = g_ActiveColorPalettePtr;
    if (totalWidth - (rightClipOffset + leftClipOffset) > 0)
    {
        v10 = &pGlyphBitmap[leftClipOffset];
        do
        {
            v12 = totalWidth - (rightClipOffset + leftClipOffset);
            do
            {
                if (*v10)
                {
                    BYTE1(v7) = *v10;
                    *pDestBuffer = *(int*)&v8[v7];
                    v7 = 0;
                }
                ++pDestBuffer;
                ++v10;
                --v12;
            } while (v12);
            pDestBuffer += pitch - (totalWidth - (rightClipOffset + leftClipOffset));
            v10 += rightClipOffset + leftClipOffset;
            --height;
        } while (height);
    }
}

//----- (00499EEF) --------------------------------------------------------
void Gfx_BlitSpriteRouter(int screenX, int screenY, uint8_t* pSourceBytes, int width, int height)
{
    if (g_BytesPerPixel == 2)
        Gfx_BlitSprite16BPP(screenX, screenY, pSourceBytes, width, height);
    else
        Gfx_BlitSprite32BPP(screenX, screenY, pSourceBytes, width, height);
}

//----- (00499F2D) --------------------------------------------------------
void Gfx_BlitGlyphPart(
    uint8_t* pGlyphBitmap,
    int32_t totalWidth,
    int32_t height,
    void* pDestBuffer,
    int32_t pitch,
    int32_t leftClipOffset,
    int32_t rightClipOffset)
{
    if (g_BytesPerPixel == 2)
        Gfx_BlitGlyphPart_16Bpp(
            pGlyphBitmap,
            totalWidth,
            height,
            (uint16_t*)pDestBuffer,
            pitch,
            leftClipOffset,
            rightClipOffset);
    else
        Gfx_BlitGlyphPart_32Bpp(
            pGlyphBitmap,
            totalWidth,
            height,
            (uint16_t*)pDestBuffer,
            pitch,
            leftClipOffset,
            rightClipOffset);
}

//----- (00499F77) --------------------------------------------------------
void Gfx_BlitGlyph(uint8_t* pGlyphBitmap, int32_t width, int32_t height, uint8_t* pDestBuffer, int32_t pitch)
{
    if (g_BytesPerPixel == 2)
        Gfx_BlitGlyph_16Bpp(pGlyphBitmap, width, height, (uint16_t*)pDestBuffer, pitch);
    else
        Gfx_BlitGlyph_32Bpp(pGlyphBitmap, width, height, (uint16_t*)pDestBuffer, pitch);
}
