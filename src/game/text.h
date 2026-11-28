#ifndef TEXT_H
#define TEXT_H

#include "compat_stdint.h"
#include "globals.h"

#pragma pack(push, 1)

typedef struct CharacterGlyph
{
	uint8_t width;
	uint8_t* pPixelData;
} CharacterGlyph;

typedef struct FontSpriteSheet
{
	uint8_t numChars;
	uint8_t charHeight;
	uint16_t asciiBaseOffset;
	uint32_t isKanjiFont;
	uint16_t* pConvertedPalette;
	struct CharacterGlyph glyphs[256];
} FontSpriteSheet;

#pragma pack(pop)

extern FontSpriteSheet* g_FontSheet_MHead; // idb
extern FontSpriteSheet* g_FontSheet_CutText; // idb
extern FontSpriteSheet* g_FontSheet_MenuText;
extern FontSpriteSheet* g_FontSheet_MMiss; // idb
extern FontSpriteSheet* g_FontSheet_FKey; // idb
extern FontSpriteSheet* g_FontSheet_JapaneseMaster;
extern FontSpriteSheet* g_FontSheet_CityArray[4];

extern uint8_t G_IsJapaneseFontEnabled;

void UI_DrawTextSegment(FontSpriteSheet* pFont, int32_t drawX, int32_t drawY, char* pGlyphData);
void Font_DrawString(FontSpriteSheet* pFontContext, int32_t screenX, int32_t screenY, int32_t maxLineWidthPixels, char* pText);
void UI_AudioPerf_DrawMenuOptionLine(int32_t lineIndex, int32_t selectedOptionIndex, char* pLineText);
void UI_DrawMenuOptionLine(int32_t lineIndex, int32_t selectedLineIndex, char* menuTextString);
void Renderer_UpdateMenuTextHighlight(int32_t itemIndex, int32_t selectedItemIndex, char* pItemText);
void Font_DrawCenteredToScreenBuffer(int32_t yCoordinate, char* textString);
void Font_InitJapaneseFontIfEnabled();
void Startup_LoadFonts();
void Fonts_DisposeAllLoaded();
void Fonts_ShutdownJapanese();
int32_t UI_GetTextWidth(FontSpriteSheet* param_1, char* text);
int32_t Font_GetStringWidth(FontSpriteSheet* param_1, char* param_2);
char* Font_WordWrapString(char* pInputStr, int32_t maxLineWidthPixels, uint32_t* pOutLineCount);
void UI_DrawText(FontSpriteSheet* pSpriteSheet, int32_t drawX, int32_t drawY, char* pText);
void Font_DrawCenteredString(FontSpriteSheet* pFont, char* pString, int32_t xOffset, int32_t yOffset, int32_t boundingBoxWidth);
void UI_RenderText(FontSpriteSheet* pFont, int32_t renderX, int32_t renderY, char* text);
void UI_DrawHeaderString(int32_t yPosition, char* headerText);

#endif
