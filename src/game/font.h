#ifndef FONT_H
#define FONT_H

#include "text.h"

void Font_InitJapaneseFont(FontSpriteSheet** param_1);
void Font_LoadIndexedSpriteSheet(
	FontSpriteSheet** pSheetHandle,
	char* filePathStrAddress,
	uint16_t asciiBaseOffset,
	char bHasEmbeddedPalette);
void Font_PaletteResourceDestructor(FontSpriteSheet** param_1);
void Font_SelectContext(FontSpriteSheet* param_1);
void Font_SetActiveFontContext(FontSpriteSheet* a1);
uint32_t Font_GetGlyphWidth(uint16_t glyph);
uint8_t* Font_GetGlyphBitmap(uint16_t glyph);
int32_t Font_GetLineHeight();
uint8_t Font_IsActiveFontKanji();
FontSpriteSheet* Font_GetActiveFont();

#endif
