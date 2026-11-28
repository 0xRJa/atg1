#ifndef LANGUAGE_H
#define LANGUAGE_H

#include "compat_stdint.h"

void Game_SetLanguage(uint32_t languageId);
void InitLanguageSettings();
void Text_ShutdownFreeTextResources();
char* GetLanguageTextString(const char* stringTokenKey);
bool Engine_CheckIsNormalLanguage();
bool String_IsJapaneseText(char* param_1);

uint16_t Font_CharacterToUppercase(uint16_t characterCode);

#endif
