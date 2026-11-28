#include "text.h"
#include "font.h"
#include "glyph.h"
#include "system.h"
#include "graphics.h"
#include "image.h"
#include "hud.h"
#include "gfx.h"
#include "asmutil.h"
#include "files.h"
#include <stdio.h>
#include <string.h>

FontSpriteSheet* g_FontSheet_MHead; // idb
FontSpriteSheet* g_FontSheet_CutText; // idb
FontSpriteSheet* g_FontSheet_MenuText;
FontSpriteSheet* g_FontSheet_MMiss; // idb
FontSpriteSheet* g_FontSheet_FKey; // idb
FontSpriteSheet* g_FontSheet_JapaneseMaster;
FontSpriteSheet* g_FontSheet_CityArray[4];

uint8_t G_IsJapaneseFontEnabled;

char g_IsFontsLoaded = '\0';

char g_FontWrapScratchpad[1024];

int g_MenuHighlightCursorAnimFrame = 0;

int g_MenuOptionCursorFrame = 0;
int g_MenuArrowAnimTimer = 0;

static __inline int32_t Font_AdvanceCharInline(uint8_t** cursor)
{
    if (**cursor & 0x80)
    {
        if (**cursor & 0x20)
        {
            *cursor += 3;
            return 3;
        }
        *cursor += 2;
        return 2;
    }
    ++*cursor;
    return 1;
}
static __inline uint16_t Font_DecodeGlyphInline(char* text)
{
    if (*text & 0x80)
    {
        if (*text & 0x20)
            return (((int16_t)(*text << 6) + (text[1] & 0x3F)) << 6) + (text[2] & 0x3F);
        return (text[1] & 0x3F) + ((*text & 0x1F) << 6);
    }
    return *text;
}
//----- (0041E050) --------------------------------------------------------
char* Font_WordWrapString(char* pInputStr, int maxLineWidthPixels, uint32_t* pOutLineCount)
{
    int32_t lineWidth;
    char* lastSpaceDest;
    char* lastSpaceSrc;
    char* src;
    char* dest;
    int32_t length;

    *pOutLineCount = 1;
    src = pInputStr;
    dest = g_FontWrapScratchpad;
    lastSpaceSrc = 0;
    lastSpaceDest = 0;
    lineWidth = 0;
    length = 0;
    while (Font_DecodeGlyphInline(src))
    {
        if (*src & 0x80)
        {
            if (*src & 0x20)
                dest[2] = src[2];
            dest[1] = src[1];
        }
        *dest = *src;
        switch (Font_DecodeGlyphInline(src))
        {
        case ' ':
            lineWidth += Font_GetGlyphWidth('n');
            lastSpaceSrc = src;
            lastSpaceDest = dest;
            break;
        case '@':
            *dest = '\n';
        case '\n':
            lineWidth = 0;
            ++*pOutLineCount;
            lastSpaceSrc = 0;
            lastSpaceDest = 0;
            break;
        default:
            lineWidth += Font_GetGlyphWidth(Font_DecodeGlyphInline(src));
            break;
        }
        if (lineWidth > maxLineWidthPixels)
        {
            lineWidth = 0;
            if (lastSpaceSrc && lastSpaceDest)
            {
                src = lastSpaceSrc;
                dest = lastSpaceDest;
                lastSpaceSrc = 0;
                *lastSpaceDest = '\n';
                lastSpaceDest = 0;
            }
            else
            {
                *dest++ = '\n';
                ++length;
                lineWidth = Font_GetGlyphWidth(Font_DecodeGlyphInline(src));
                if (*src & 0x80)
                {
                    if (*src & 0x20)
                        dest[2] = src[2];
                    dest[1] = src[1];
                }
                *dest = *src;
            }
            ++*pOutLineCount;
        }
        Font_AdvanceCharInline((uint8_t**)&src);
        length += Font_AdvanceCharInline((uint8_t**)&dest);
        if (length >= 1024)
            sys_FatalEngineError(ERR_TEXT_WRAPPER_STRING_TOO_LONG, 481, 0);
    }
    *dest = 0;
    return g_FontWrapScratchpad;
}

static __inline void Font_DrawTextToBufferInline(FontSpriteSheet* font, uint8_t* dest, char* text)
{
    /* x declared first: MSVC 4.2 then emits retail's lea operand order for &dest[x] in UI_DrawHeaderString. */
    int32_t x;
    char* cursor;
    int32_t height;
    int32_t glyph;
    uint32_t width;

    g_FontRenderCurrentConvertedPalette = font->pConvertedPalette;
    Font_SelectContext(font);
    cursor = text;
    x = 0;
    height = Font_GetLineHeight();
    while (*cursor)
    {
        glyph = Font_GetNextGlyph(&cursor);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ')
        {
            if (g_CurrentBitDepth == 257)
                Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph), width, height, &dest[x]);
            else
                Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph), width, height, (uint16_t*)&dest[2 * x]);
        }
        x += width;
    }
}

static __inline void Font_DrawText8BitInline(FontSpriteSheet* font, int32_t x, int32_t y, char* text)
{
    uint8_t* dest;
    dest = &g_VisibleScreenBuffer[y * g_CanvasWidth + x];
    Font_DrawTextToBufferInline(font, dest, text);
}

static __inline void Font_DrawText16BitInline(FontSpriteSheet* font, int32_t x, int32_t y, char* text)
{
    uint8_t* dest;
    dest = &g_VisibleScreenBuffer[2 * (y * g_CanvasWidth + x)];
    Font_DrawTextToBufferInline(font, dest, text);
}

//----- (0041E370) --------------------------------------------------------
void UI_DrawText(FontSpriteSheet* pSpriteSheet, int32_t drawX, int32_t drawY, char* pText)
{
    if (g_CurrentBitDepth == 257)
        Font_DrawText8BitInline(pSpriteSheet, drawX, drawY, pText);
    else
        Font_DrawText16BitInline(pSpriteSheet, drawX, drawY, pText);
}

//----- (0041E520) --------------------------------------------------------
void UI_RenderText(FontSpriteSheet* pFont, int renderX, int renderY, char* text)
{
    char* textCursor;

    if (g_CurrentBitDepth == 257)
    {
        uint8_t* dest;
        int32_t x;
        int32_t glyph;
        uint32_t width;
        int32_t height;

        dest = &g_VisibleScreenBuffer[renderY * g_CanvasWidth + renderX];
        g_FontRenderCurrentConvertedPalette = pFont->pConvertedPalette;
        Font_SetActiveFontContext(pFont);
        textCursor = text;
        x = 0;
        height = Font_GetLineHeight();
        while (*textCursor)
        {
            glyph = Font_GetNextGlyph(&textCursor);
            width = Font_GetGlyphWidth(glyph);
            if (glyph != ' ')
            {
                if (g_CurrentBitDepth == 257)
                    Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph), width, height, &dest[x]);
                else
                    Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph), width, height, (uint16_t*)&dest[2 * x]);
            }
            x += width;
        }
    }
    else
    {
        uint8_t* dest;
        int32_t x;
        int32_t glyph;
        uint32_t width;
        int32_t height;

        dest = &g_VisibleScreenBuffer[2 * (renderY * g_CanvasWidth + renderX)];
        g_FontRenderCurrentConvertedPalette = pFont->pConvertedPalette;
        Font_SetActiveFontContext(pFont);
        textCursor = text;
        x = 0;
        height = Font_GetLineHeight();
        while (*textCursor)
        {
            glyph = Font_GetNextGlyph(&textCursor);
            width = Font_GetGlyphWidth(glyph);
            if (glyph != ' ')
            {
                if (g_CurrentBitDepth == 257)
                    Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph), width, height, &dest[x]);
                else
                    Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph), width, height, (uint16_t*)&dest[2 * x]);
            }
            x += width;
        }
    }
}

static __inline void Font_BlitClippedGlyphInline(int32_t glyph, int32_t width, int32_t height, int32_t srcY,
    uint8_t* dest, int32_t x, int32_t leftClip, int32_t rightClip)
{
    if (g_CurrentBitDepth == 257)
        Font_BlitClippedGlyph8Bit(Font_GetGlyphBitmap(glyph) + srcY * width, width, height, &dest[x], leftClip, rightClip);
    else
        Font_BlitClippedGlyph16Bit(Font_GetGlyphBitmap(glyph) + srcY * width, width, height, (uint16_t*)&dest[2 * x],
            leftClip, rightClip);
}

//----- (0041E6D0) --------------------------------------------------------
void Font_RenderStringClipped(
    char* pText,
    uint8_t* pDestScreen,
    int leftClipOffset,
    int clipWidthLimit,
    int renderHeight,
    int srcYTextureOffset)
{
    int32_t skipped;
    int32_t x;
    int32_t glyph;
    int32_t visible;
    int32_t overflow;
    int32_t width;

    skipped = 0;
    x = 0;
    if (!*pText)
        return;

    /* skip the glyphs left of the clip edge */
    while (leftClipOffset >= skipped && *pText)
        skipped += Font_GetGlyphWidth(Font_GetNextGlyph(&pText));
    Font_RewindStringCursor(&pText);

    /* the first glyph may be cut by the left edge */
    glyph = Font_PeekNextGlyph(pText);
    width = Font_GetGlyphWidth(glyph);
    visible = leftClipOffset - skipped + width;
    if (width <= visible)
        return;
    if (visible)
    {
        if (glyph != ' ')
        {
            Font_BlitClippedGlyphInline(glyph, width, renderHeight, srcYTextureOffset, pDestScreen, 0, visible, 0);
        }
        x = width - visible;
        Font_AdvanceStringCursor(&pText);
    }

    while (*pText)
    {
        glyph = Font_GetNextGlyph(&pText);
        width = Font_GetGlyphWidth(glyph);
        if (clipWidthLimit < x + width)
        {
            /* the last glyph may be cut by the right edge */
            overflow = x + width - clipWidthLimit;
            if (width != overflow && glyph != ' ')
            {
                Font_BlitClippedGlyphInline(glyph, width, renderHeight, srcYTextureOffset, pDestScreen, x, 0, overflow);
            }
            return;
        }
        if (glyph != ' ')
        {
            if (g_CurrentBitDepth == 257)
                Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph) + srcYTextureOffset * width, width, renderHeight,
                    &pDestScreen[x]);
            else
                Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph) + srcYTextureOffset * width, width, renderHeight,
                    (uint16_t*)&pDestScreen[2 * x]);
        }
        x += width;
    }
}

static __inline uint8_t* Text_GetScreenDestinationInline(int32_t x, int32_t y, int32_t bytesPerPixel)
{
    return &g_VisibleScreenBuffer[bytesPerPixel * (y * g_CanvasWidth + x)];
}

//----- (0041E900) --------------------------------------------------------
void UI_DrawTextSegment(FontSpriteSheet* pFont, int32_t drawX, int32_t drawY, char* pGlyphData)
{
    int32_t LineHeight; // eax
    int32_t v6; // ecx

    Font_SetActiveFontContext(pFont);
    g_FontRenderCurrentConvertedPalette = pFont->pConvertedPalette;
    LineHeight = Font_GetLineHeight();
    if (g_Menu_ClipRect_TopY < LineHeight + drawY && drawY <= g_Menu_ClipRect_BottomY)
    {
        if (g_Menu_ClipRect_BottomY + 1 < LineHeight + drawY)
            LineHeight = g_Menu_ClipRect_BottomY - drawY + 1;
        if (drawY < g_Menu_ClipRect_TopY)
        {
            v6 = g_Menu_ClipRect_TopY - drawY;
            drawY = g_Menu_ClipRect_TopY;
            LineHeight -= v6;
        }
        else
        {
            v6 = 0;
        }
        if (g_CurrentBitDepth != 257)
            Font_RenderStringClipped(
                pGlyphData,
                Text_GetScreenDestinationInline(drawX, drawY, 2),
                0,
                g_CanvasWidth,
                LineHeight,
                v6);
        else
            Font_RenderStringClipped(
                pGlyphData,
                Text_GetScreenDestinationInline(drawX, drawY, 1),
                0,
                g_CanvasWidth,
                LineHeight,
                v6);
    }
}

//----- (0041E9C0) --------------------------------------------------------
int UI_GetTextWidth(FontSpriteSheet* param_1, char* text)
{
    int v2; // esi
    uint16_t NextGlyph; // ax

    v2 = 0;
    Font_SelectContext(param_1);
    for (; *text; v2 += Font_GetGlyphWidth(NextGlyph))
        NextGlyph = Font_GetNextGlyph(&text);
    return v2;
}

//----- (0041EA00) --------------------------------------------------------
int Font_GetStringWidth(FontSpriteSheet* param_1, char* param_2)
{
    int v2; // esi
    uint16_t NextGlyph; // ax

    v2 = 0;
    Font_SetActiveFontContext(param_1);
    for (; *param_2; v2 += Font_GetGlyphWidth(NextGlyph))
        NextGlyph = Font_GetNextGlyph(&param_2);
    return v2;
}

static __inline int32_t UI_GetTextWidthInline(FontSpriteSheet* font, char* text)
{
    int32_t width;

    width = 0;
    Font_SelectContext(font);
    while (*text)
        width += Font_GetGlyphWidth(Font_GetNextGlyph(&text));
    return width;
}

static __inline void UI_DrawTextInline(FontSpriteSheet* font, int32_t x, int32_t y, char* text)
{
    if (g_CurrentBitDepth == 257)
        Font_DrawText8BitInline(font, x, y, text);
    else
        Font_DrawText16BitInline(font, x, y, text);
}

//----- (0041EA40) --------------------------------------------------------
void Font_DrawCenteredString(FontSpriteSheet* pFont, char* pString, int xOffset, int yOffset, int boundingBoxWidth)
{
    int32_t x;

    x = (boundingBoxWidth - UI_GetTextWidthInline(pFont, pString)) / 2;
    if (x < 0)
        x = 0;
    UI_DrawTextInline(pFont, x + xOffset, yOffset, pString);
}

/* Font path placement shifts MSVC 4.2 TU state: these four before the menu text
 * helpers enable UI_AudioPerf_DrawMenuOptionLine and UI_DrawMenuOptionLine. */
char aGtadataFCity4F[] = "..\\gtadata\\f_city4.fon"; // idb
char aGtadataFCity3F[] = "..\\gtadata\\f_city3.fon"; // idb
char s_FileCity2Font[23] = "..\\gtadata\\f_city2.fon";
char s_FileCity1Font[23] = "..\\gtadata\\f_city1.fon";

//----- (0041EC30) --------------------------------------------------------
void Renderer_UpdateMenuTextHighlight(int32_t itemIndex, int32_t selectedItemIndex, char* pItemText)
{
    int32_t y;
    char cursor[2];

    y = (itemIndex - 1) * g_FontSheet_MHead->charHeight + 216;
    UI_DrawTextInline(g_FontSheet_MHead, 196, y, pItemText);
    if (itemIndex == selectedItemIndex)
    {
        if (++g_MenuHighlightCursorAnimFrame > 12)
            g_MenuHighlightCursorAnimFrame = 0;
        cursor[0] = g_MenuHighlightCursorAnimFrame + 1;
        cursor[1] = 0;
        UI_DrawTextInline(g_FontSheet_FKey, 116, y - 16, cursor);
    }
}

//----- (0041EFC0) --------------------------------------------------------
void UI_AudioPerf_DrawMenuOptionLine(int32_t lineIndex, int32_t selectedOptionIndex, char* pLineText)
{
    char cursor[2];
    int32_t y;

    y = (lineIndex - 1) * g_FontSheet_MenuText->charHeight + 224;
    UI_DrawTextInline(g_FontSheet_MenuText, 196, y, pLineText);
    if (lineIndex == selectedOptionIndex)
    {
        if (++g_MenuOptionCursorFrame > 12)
            g_MenuOptionCursorFrame = 0;
        cursor[0] = g_MenuOptionCursorFrame + 1;
        cursor[1] = 0;
        UI_DrawTextInline(g_FontSheet_FKey, 116, y - 24, cursor);
    }
}

static __inline void Font_RenderTextToBufferInline(FontSpriteSheet* font, uint8_t* dest, char* text)
{
    char* cursor;
    int32_t x;
    int32_t height;
    int32_t glyph;
    uint32_t width;

    g_FontRenderCurrentConvertedPalette = font->pConvertedPalette;
    Font_SetActiveFontContext(font);
    cursor = text;
    x = 0;
    height = Font_GetLineHeight();
    while (*cursor)
    {
        glyph = Font_GetNextGlyph(&cursor);
        width = Font_GetGlyphWidth(glyph);
        if (glyph != ' ')
        {
            if (g_CurrentBitDepth == 257)
                Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph), width, height, &dest[x]);
            else
                Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph), width, height, (uint16_t*)&dest[2 * x]);
        }
        x += width;
    }
}
static __inline void UI_RenderTextInline(FontSpriteSheet* font, int32_t x, int32_t y, char* text)
{
    if (g_CurrentBitDepth == 257)
        Font_RenderTextToBufferInline(font, &g_VisibleScreenBuffer[y * g_CanvasWidth + x], text);
    else
        Font_RenderTextToBufferInline(font, &g_VisibleScreenBuffer[2 * (y * g_CanvasWidth + x)], text);
}

//----- (0041F350) --------------------------------------------------------
void UI_DrawMenuOptionLine(int lineIndex, int selectedLineIndex, char* menuTextString)
{
    int32_t y;
    char arrow[2];

    y = (lineIndex - 1) * g_FontSheet_MenuText->charHeight + 224;
    UI_RenderTextInline(g_FontSheet_MenuText, 196, y, menuTextString);
    if (lineIndex == selectedLineIndex)
    {
        if (++g_MenuArrowAnimTimer > 12)
            g_MenuArrowAnimTimer = 0;
        arrow[0] = g_MenuArrowAnimTimer + 1;
        arrow[1] = 0;
        UI_DrawTextInline(g_FontSheet_FKey, 116, y - 24, arrow);
    }
}

//----- (0041F6E0) --------------------------------------------------------
void UI_DrawHeaderString(int yPosition, char* headerText)
{
    UI_DrawTextInline(g_FontSheet_MHead, 320 - UI_GetTextWidthInline(g_FontSheet_MHead, headerText) / 2, yPosition, headerText);
}

//----- (0041F8D0) --------------------------------------------------------
void Font_DrawCenteredToScreenBuffer(int yCoordinate, char* textString)
{
    UI_DrawTextInline(g_FontSheet_MenuText, 320 - UI_GetTextWidthInline(g_FontSheet_MenuText, textString) / 2, yCoordinate, textString);
}

/* Placed before Font_RenderTextBuffer for MSVC 4.2 TU state (enables it, keeps Font_DrawString). */
char aGtadataF8City4[] = "..\\gtadata\\f8_city4.fon"; // idb
char aGtadataF8City3[] = "..\\gtadata\\f8_city3.fon"; // idb
char aGtadataF8City2[] = "..\\gtadata\\f8_city2.fon"; // idb
char aGtadataF8City1[] = "..\\gtadata\\f8_city1.fon"; // idb
char aGtadataFKeyFon[] = "..\\gtadata\\f_key.fon"; // idb
char aGtadataFMtextF[] = "..\\gtadata\\f_mtext.fon"; // idb
char aGtadataFMmissF[] = "..\\gtadata\\f_mmiss.fon"; // idb
char aGtadataFMheadF[] = "..\\gtadata\\f_mhead.fon"; // idb

//----- (0041FB30) --------------------------------------------------------
void Font_RenderTextBuffer(char* pText, FontSpriteSheet* pFontContext, void* destBufferAddress, int maxLineWidthPixels)
{
    int32_t lineOffset;
    int32_t x;
    uint16_t glyph;
    uint32_t width;
    int32_t height;
    char* textCursor;
    uint32_t lineCount;
    uint8_t* dest8;
    uint16_t* dest16;

    dest8 = (uint8_t*)destBufferAddress;
    dest16 = (uint16_t*)destBufferAddress;
    x = 0;
    lineOffset = 0;
    g_FontRenderCurrentConvertedPalette = pFontContext->pConvertedPalette;
    Font_SelectContext(pFontContext);
    height = Font_GetLineHeight();
    textCursor = Font_WordWrapString(pText, maxLineWidthPixels, &lineCount);
    while (*textCursor)
    {
        glyph = Font_GetNextGlyph(&textCursor);
        width = Font_GetGlyphWidth(glyph);
        switch (glyph)
        {
        case '\n':
            x = 0;
            lineOffset += g_CanvasWidth * height;
            break;
        case ' ':
            x += Font_GetGlyphWidth('n');
            break;
        default:
            if (g_CurrentBitDepth == 257)
                Font_BlitGlyph32Bit(Font_GetGlyphBitmap(glyph), width, height,
                    dest8 + lineOffset + x);
            else
                Font_BlitGlyph16Bit(Font_GetGlyphBitmap(glyph), width, height,
                    dest16 + (x + lineOffset));
            x += width;
            break;
        }
    }
}

static __inline void Font_DrawStringInline(FontSpriteSheet* pFontContext, int32_t screenX, int32_t screenY, int32_t maxLineWidthPixels, char* pText)
{
    if (g_CurrentBitDepth == 257)
        Font_RenderTextBuffer(pText, pFontContext, &g_VisibleScreenBuffer[screenY * g_CanvasWidth + screenX], maxLineWidthPixels);
    else
        Font_RenderTextBuffer(pText, pFontContext, &g_VisibleScreenBuffer[2 * (screenY * g_CanvasWidth + screenX)], maxLineWidthPixels);
}

//----- (0041FC40) --------------------------------------------------------
void Font_InitJapaneseFontIfEnabled()
{
    if (G_IsJapaneseFontEnabled)
    {
        Font_InitJapaneseFont(&g_FontSheet_JapaneseMaster);
        g_IsFontsLoaded = 1;
    }
}

char filePathStrAddress[] = "..\\gtadata\\cuttext.fon"; // idb

/* Keep this wrapper here, after the inline helpers it expands: its position
 * changes MSVC 4.2 register allocation in neighbouring matched methods. */
//----- (0041FAC0) --------------------------------------------------------
void Font_DrawString(FontSpriteSheet* pFontContext, int32_t screenX, int32_t screenY, int32_t maxLineWidthPixels, char* pText)
{
    Font_DrawStringInline(pFontContext, screenX, screenY, maxLineWidthPixels, pText);
}

//----- (0041FC60) --------------------------------------------------------
void Startup_LoadFonts()
{
    if (G_IsJapaneseFontEnabled)
    {
        Font_InitJapaneseFont(&g_FontSheet_JapaneseMaster);
        g_IsFontsLoaded = 1;
    }
    Font_LoadIndexedSpriteSheet(&g_FontSheet_CutText, filePathStrAddress, 0x21u, 1);
    Font_LoadIndexedSpriteSheet(&g_FontSheet_MHead, aGtadataFMheadF, 0x21u, 1);
    Font_LoadIndexedSpriteSheet(&g_FontSheet_MMiss, aGtadataFMmissF, 0x21u, 1);
    Font_LoadIndexedSpriteSheet(&g_FontSheet_MenuText, aGtadataFMtextF, 0x21u, 1);
    Font_LoadIndexedSpriteSheet(&g_FontSheet_FKey, aGtadataFKeyFon, 1u, 1);
    if (g_CurrentBitDepth == 257)
    {
        Font_LoadIndexedSpriteSheet(g_FontSheet_CityArray, aGtadataF8City1, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[1], aGtadataF8City2, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[2], aGtadataF8City3, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[3], aGtadataF8City4, 1u, 1);
    }
    else
    {
        Font_LoadIndexedSpriteSheet(g_FontSheet_CityArray, s_FileCity1Font, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[1], s_FileCity2Font, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[2], aGtadataFCity3F, 1u, 1);
        Font_LoadIndexedSpriteSheet(&g_FontSheet_CityArray[3], aGtadataFCity4F, 1u, 1);
    }
}

//----- (0041FDB0) --------------------------------------------------------
void Fonts_DisposeAllLoaded()
{
    Font_PaletteResourceDestructor(&g_FontSheet_CutText);
    Font_PaletteResourceDestructor(&g_FontSheet_MHead);
    Font_PaletteResourceDestructor(&g_FontSheet_MMiss);
    Font_PaletteResourceDestructor(&g_FontSheet_MenuText);
    Font_PaletteResourceDestructor(&g_FontSheet_FKey);
    Font_PaletteResourceDestructor(g_FontSheet_CityArray);
    Font_PaletteResourceDestructor(&g_FontSheet_CityArray[1]);
    Font_PaletteResourceDestructor(&g_FontSheet_CityArray[2]);
    Font_PaletteResourceDestructor(&g_FontSheet_CityArray[3]);
}

//----- (0041FE30) --------------------------------------------------------
void Fonts_ShutdownJapanese()
{
    if (g_IsFontsLoaded)
    {
        g_IsFontsLoaded = 0;
        Font_PaletteResourceDestructor(&g_FontSheet_JapaneseMaster);
    }
}



