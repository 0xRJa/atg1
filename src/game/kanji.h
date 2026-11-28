#ifndef KANJI_H
#define KANJI_H

#include "compat_stdint.h"

void Font_InitJapaneseFontRasterizer();
void Font_DestroyJapaneseFonts();
uint8_t* Font_RasterizeKanji(uint16_t glyph);

#endif
