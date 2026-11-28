#include "font.h"
#include "system.h"
#include "mempool.h"
#include "kanji.h"
#include "hud.h"
#include <stdio.h>

uint16_t g_ExtendedCharRemapTable[128] =
{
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
  128u,
  129u,
  130u,
  0u,
  131u,
  0u,
  132u,
  133u,
  134u,
  135u,
  136u,
  137u,
  138u,
  139u,
  140u,
  141u,
  0u,
  0u,
  142u,
  143u,
  144u,
  0u,
  145u,
  0u,
  0u,
  146u,
  147u,
  148u,
  149u,
  0u,
  0u,
  150u,
  151u,
  152u,
  153u,
  0u,
  154u,
  0u,
  155u,
  156u,
  157u,
  158u,
  159u,
  160u,
  161u,
  162u,
  163u,
  164u,
  0u,
  0u,
  165u,
  166u,
  167u,
  0u,
  168u,
  0u,
  0u,
  169u,
  170u,
  171u,
  172u,
  0u,
  0u,
  0u
};
uint8_t g_JapaneseFontGlyphScaleOverride;
FontSpriteSheet* g_ActiveFontContext;

//----- (00458DC0) --------------------------------------------------------
void Font_InitJapaneseFont(FontSpriteSheet** param_1)
{
    FontSpriteSheet* v1; // eax

    v1 = (FontSpriteSheet*)sys_malloc(0xCu);
    *param_1 = v1;
    v1->isKanjiFont = 1;
    (*param_1)->charHeight = 16;
    (*param_1)->pConvertedPalette = 0;
    Font_InitJapaneseFontRasterizer();
}

//----- (00458DF0) --------------------------------------------------------
void Font_LoadIndexedSpriteSheet(
    FontSpriteSheet** pSheetHandle,
    char* filePathStrAddress,
    uint16_t asciiBaseOffset,
    char bHasEmbeddedPalette)
{
    FILE* file;
    uint8_t* palette;
    int32_t i;
    int32_t j;
    int32_t k;

    palette = 0;
    *pSheetHandle = (FontSpriteSheet*)sys_malloc(sizeof(FontSpriteSheet));
    if (bHasEmbeddedPalette)
    {
        (*pSheetHandle)->pConvertedPalette = (uint16_t*)sys_malloc(0x200u);
        palette = (uint8_t*)sys_malloc(0x300u);
    }
    else
    {
        (*pSheetHandle)->pConvertedPalette = 0;
    }
    (*pSheetHandle)->isKanjiFont = 0;
    (*pSheetHandle)->asciiBaseOffset = asciiBaseOffset;
    file = fopen(filePathStrAddress, "rb");
    if (!file)
        sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 482, filePathStrAddress);
    if (fread(*pSheetHandle, 1, 1, file) != 1)
        sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, filePathStrAddress);
    if (fread(&(*pSheetHandle)->charHeight, 1, 1, file) != 1)
        sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, filePathStrAddress);
    for (i = 0; i < (*pSheetHandle)->numChars; i++)
    {
        int32_t size;

        if (fread(&(*pSheetHandle)->glyphs[i], 1, 1, file) != 1)
            sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, filePathStrAddress);
        size = (*pSheetHandle)->glyphs[i].width * (*pSheetHandle)->charHeight;
        (*pSheetHandle)->glyphs[i].pPixelData = (uint8_t*)sys_malloc(size);
        if (fread((*pSheetHandle)->glyphs[i].pPixelData, 1, size, file) != size)
            sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, filePathStrAddress);
    }
    if (bHasEmbeddedPalette && palette && fread(palette, 1, 0x300, file) != 0x300)
        sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, filePathStrAddress);
    fclose(file);
    if (bHasEmbeddedPalette && palette)
    {
        if (g_CurrentBitDepth == 257)
        {
            (*pSheetHandle)->pConvertedPalette[i] = palette[i] >> 2;
            /* Retail keeps this empty per-pixel loop nest (its body was optimised away). */
            for (i = 0; i < (*pSheetHandle)->numChars; i++)
            {
                for (j = 0; j < (*pSheetHandle)->charHeight; j++)
                {
                    for (k = 0; k < (*pSheetHandle)->glyphs[i].width; k++)
                        ;
                }
            }
        }
        else
        {
            for (i = 0; i < 256; i++)
            {
                (*pSheetHandle)->pConvertedPalette[i] = ((uint8_t)(palette[i * 3 + 1] >> g_SrcShift_Green) << g_DstShift_Green)
                    + ((uint8_t)(palette[i * 3] >> g_SrcShift_Red) << g_DstShift_Red)
                    + ((uint8_t)(palette[i * 3 + 2] >> g_SrcShift_Blue) << g_DstShift_Blue);
            }
        }
        free(palette);
    }
}

//----- (004590F0) --------------------------------------------------------
void Font_PaletteResourceDestructor(FontSpriteSheet** param_1)
{
    int v1; // ebx

    if ((*param_1)->isKanjiFont == 1)
    {
        free(*param_1);
        Font_DestroyJapaneseFonts();
    }
    else
    {
        v1 = 0;
        if ((*param_1)->numChars)
        {
            do
            {
                free((*param_1)->glyphs[v1].pPixelData);
                ++v1;
            } while ((*param_1)->numChars > v1);
        }
        if ((*param_1)->pConvertedPalette)
            free((*param_1)->pConvertedPalette);
        free(*param_1);
        *param_1 = 0;
    }
}

//----- (00459170) --------------------------------------------------------
void Font_SelectContext(FontSpriteSheet* param_1)
{
    if (G_IsJapaneseFontEnabled && param_1->asciiBaseOffset == 33)
    {
        g_ActiveFontContext = g_FontSheet_JapaneseMaster;
        if (param_1 == g_FontSheet_MHead)
        {
            G_FontRenderMask = 1;
            g_JapaneseFontGlyphScaleOverride = -1;
        }
        else if (param_1 == g_pFontPager)
        {
            G_FontRenderMask = 0;
            g_JapaneseFontGlyphScaleOverride = 104;
        }
        else if (param_1 == g_pFontBig)
        {
            G_FontRenderMask = 1;
            g_JapaneseFontGlyphScaleOverride = 55;
        }
        else
        {
            G_FontRenderMask = 0;
            g_JapaneseFontGlyphScaleOverride = -1;
        }
    }
    else
    {
        g_ActiveFontContext = param_1;
    }
}

//----- (004591F0) --------------------------------------------------------
void Font_SetActiveFontContext(FontSpriteSheet* a1)
{
    g_ActiveFontContext = a1;
}

//----- (00459200) --------------------------------------------------------
uint32_t Font_GetGlyphWidth(uint16_t glyph)
{
    int32_t index;

    if (g_ActiveFontContext->isKanjiFont == 1)
        return G_FontRenderMask == 0 ? 16 : 32;
    if (glyph >= 0x80u)
    {
        index = g_ExtendedCharRemapTable[glyph - 128] - g_ActiveFontContext->asciiBaseOffset;
    }
    else
    {
        if (g_ActiveFontContext->asciiBaseOffset == 1 || glyph != 32)
            index = glyph - g_ActiveFontContext->asciiBaseOffset;
        else
            index = 110 - g_ActiveFontContext->asciiBaseOffset;
    }
    if (index < 0 || g_ActiveFontContext->numChars <= index)
        index = 0;
    return g_ActiveFontContext->glyphs[index].width;
}

static __inline int32_t Font_GetBitmapIndexInline(uint16_t glyph)
{
    int32_t mapped;
    int32_t index;

    if (glyph >= 0x80u)
    {
        index = g_ExtendedCharRemapTable[glyph - 128] - g_ActiveFontContext->asciiBaseOffset;
    }
    else
    {
        mapped = glyph;
        index = mapped - g_ActiveFontContext->asciiBaseOffset;
    }
    if (index < 0 || g_ActiveFontContext->numChars <= index)
        index = 0;
    return index;
}

//----- (004592A0) --------------------------------------------------------
uint8_t* Font_GetGlyphBitmap(uint16_t glyph)
{
    int32_t index;

    if (g_ActiveFontContext->isKanjiFont == 1)
        return Font_RasterizeKanji(glyph);
    index = Font_GetBitmapIndexInline(glyph);
    return g_ActiveFontContext->glyphs[index].pPixelData;
}

//----- (00459310) --------------------------------------------------------
int Font_GetLineHeight()
{
    if (g_ActiveFontContext->isKanjiFont == 1)
        return G_FontRenderMask == 0 ? 17 : 34;
    else
        return g_ActiveFontContext->charHeight;
}

//----- (00459340) --------------------------------------------------------
uint8_t Font_IsActiveFontKanji()
{
    return g_ActiveFontContext->isKanjiFont == 1;
}

//----- (00459350) --------------------------------------------------------
FontSpriteSheet* Font_GetActiveFont()
{
    return g_ActiveFontContext;
}
