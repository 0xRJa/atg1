#ifndef GLYPH_H
#define GLYPH_H

#include "compat_stdint.h"

uint16_t Font_GetNextGlyph(char** textCursor);
uint16_t Font_PeekNextGlyph(char* pTextCursor);
void Font_AdvanceStringCursor(char** ppTextCursor);
char* Font_RewindStringCursor(char** ppTextCursor);
void String_TranslateUTF8(char* dest, char* src);

#endif
