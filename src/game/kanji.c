#include "kanji.h"
#include "graphics.h"
#include "text.h"
#include "mempool.h"
#include "files.h"
#include "system.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Font_ScaleKanjiHighRes */
#include <string.h>

/* Defined later in this file. */
uint8_t* Font_ScaleKanjiHighRes(uint8_t* pBitmapBuffer);

char G_IsJapaneseFontInitialized = '\0';
int16_t* G_KanjiIndexBuffer;
uint8_t* G_KanjiBitmapBuffer;
uint8_t* G_KanjiRenderBufferB;
uint8_t* G_KanjiRenderBufferA;
char aGtadataKanjiBi[] = "..\\gtadata\\kanji.bit"; // idb
char aGtadataKanjiIdx[] = "..\\gtadata\\kanji.idx"; // idb

//----- (00426400) --------------------------------------------------------
void Font_InitJapaneseFontRasterizer()
{
    int32_t v1; // [esp+4h] [ebp-8h] BYREF
    int32_t a2; // [esp+8h] [ebp-4h] BYREF

    if (!G_IsJapaneseFontInitialized)
    {
        G_KanjiIndexBuffer = (int16_t*)LoadRawTextFileToBuffer(aGtadataKanjiIdx, &a2);
        G_KanjiBitmapBuffer = (uint8_t*)LoadRawTextFileToBuffer(aGtadataKanjiBi, &v1);
        G_IsJapaneseFontInitialized = 1;
        g_JapaneseFontGlyphScaleOverride = -1;
        G_FontRenderMask = 0;
        G_KanjiRenderBufferA = (uint8_t*)sys_malloc(0x440u);
        G_KanjiRenderBufferB = (uint8_t*)sys_malloc(0x110u);
        memset(G_KanjiRenderBufferA, 0, 0x440u);
        memset(G_KanjiRenderBufferB, 0, 0x110u);
    }
}

//----- (004264A0) --------------------------------------------------------
void Font_DestroyJapaneseFonts()
{
    if (G_IsJapaneseFontInitialized)
    {
        G_IsJapaneseFontInitialized = 0;
        free(G_KanjiBitmapBuffer);
        free(G_KanjiIndexBuffer);
        free(G_KanjiRenderBufferA);
        free(G_KanjiRenderBufferB);
    }
}

//----- (004264F0) --------------------------------------------------------
uint8_t* Font_RasterizeKanji(uint16_t glyph)
{
    uint16_t index;
    int32_t row;
    uint8_t* dst;
    uint8_t* src;
    uint8_t bits;

    if (glyph < 0x100u)
        glyph <<= 8;
    index = G_KanjiIndexBuffer[glyph];
    if (index == 0xFFFF)
        index = G_KanjiIndexBuffer[8448];
    if (G_FontRenderMask)
        return Font_ScaleKanjiHighRes(&G_KanjiBitmapBuffer[32 * index]);
    src = &G_KanjiBitmapBuffer[32 * index];
    dst = G_KanjiRenderBufferB;
    row = 32;
    do
    {
        bits = *src++;
        if (bits & 0x80)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x40)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x20)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x10)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x08)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x04)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x02)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
        if (bits & 0x01)
            *dst = g_JapaneseFontGlyphScaleOverride;
        else
            *dst = 0;
        dst++;
    } while (--row);
    return G_KanjiRenderBufferB;
}

//----- (00426610) --------------------------------------------------------
uint8_t* Font_ScaleKanjiHighRes(uint8_t* pBitmapBuffer)
{
    uint8_t* dst;
    int32_t row;
    uint8_t value;
    uint8_t bits;

    dst = G_KanjiRenderBufferA;
    row = 16;
    do
    {
        bits = *pBitmapBuffer++;
        value = (bits & 0x80) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x40) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x20) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x10) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x08) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x04) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x02) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x01) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        bits = *pBitmapBuffer++;
        value = (bits & 0x80) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x40) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x20) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x10) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x08) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x04) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x02) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        value = (bits & 0x01) ? g_JapaneseFontGlyphScaleOverride : 0;
        dst[0] = value;
        dst[1] = value;
        dst[32] = value;
        dst[33] = value;
        dst += 2;
        dst += 32;
    } while (--row);
    return G_KanjiRenderBufferA;
}
