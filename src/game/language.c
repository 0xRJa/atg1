#include "language.h"
#include "text.h"
#include "glyph.h"
#include "system.h"
#include "files.h"
#include <string.h>
#include "registry.h"

/* Defined before the other language globals: definition order sets MSVC 4.2 load order in
   GetLanguageTextString's [fileSize - 2] check (retail loads fileSize, then the buffer). */
char* G_DecryptedLanguageFileBuffer;

int16_t g_ExtendedAsciiUpperTable[128] =
{
  128,
  129,
  130,
  131,
  132,
  133,
  134,
  135,
  136,
  137,
  138,
  139,
  140,
  141,
  142,
  143,
  144,
  145,
  146,
  147,
  148,
  149,
  150,
  151,
  152,
  153,
  154,
  155,
  156,
  157,
  158,
  159,
  160,
  161,
  162,
  163,
  164,
  165,
  166,
  167,
  168,
  169,
  170,
  171,
  172,
  173,
  174,
  175,
  176,
  177,
  178,
  179,
  180,
  181,
  182,
  183,
  184,
  185,
  186,
  187,
  188,
  189,
  190,
  191,
  192,
  193,
  194,
  195,
  196,
  197,
  198,
  199,
  200,
  201,
  202,
  203,
  204,
  205,
  206,
  207,
  208,
  209,
  210,
  211,
  212,
  213,
  214,
  215,
  216,
  217,
  218,
  219,
  220,
  221,
  222,
  223,
  192,
  193,
  194,
  227,
  196,
  229,
  198,
  199,
  200,
  201,
  202,
  203,
  204,
  205,
  206,
  207,
  240,
  241,
  210,
  211,
  212,
  245,
  214,
  247,
  248,
  217,
  218,
  219,
  220,
  253,
  254,
  255
};
char g_LanguageSpecial[23] = "..\\gtadata\\special.fxt";
char s_LanguageJapanese[24] = "..\\gtadata\\japanese.fxt";
char s_LanguageItalian[23] = "..\\gtadata\\italian.fxt";
char s_LanguageGerman[22] = "..\\gtadata\\german.fxt";
char s_LanguageFrench[22] = "..\\gtadata\\french.fxt";
char s_LanguageEnglish[23] = "..\\gtadata\\english.fxt";
int g_HasLanguageFileLoaded;
int g_LanguageId;
char G_LanguageFilePathBuffer[28]; // idb

//----- (0041FE50) --------------------------------------------------------
void Game_SetLanguage(uint32_t languageId)
{
    char* v1; // edi

    g_LanguageId = languageId;
    switch (languageId)
    {
    case 0u:
        v1 = s_LanguageEnglish;
        break;
    case 1u:
        v1 = s_LanguageFrench;
        break;
    case 2u:
        v1 = s_LanguageGerman;
        break;
    case 3u:
        v1 = s_LanguageItalian;
        break;
    case 4u:
        v1 = s_LanguageJapanese;
        break;
    case 99u:
        v1 = g_LanguageSpecial;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 95, languageId);
        goto font_state;
    }
    strcpy(G_LanguageFilePathBuffer, v1);
font_state:
    if (languageId == 4)
        G_IsJapaneseFontEnabled = 1;
    else
        G_IsJapaneseFontEnabled = 0;
}

//----- (0041FF70) --------------------------------------------------------
void InitLanguageSettings()
{
    int32_t v0; // ebx
    char* LanguageStringWrapper; // eax
    char* v2; // edi

    v0 = 0;
    g_HasLanguageFileLoaded = 0;
    LanguageStringWrapper = Config_GetLanguageStringWrapper();
    if (LanguageStringWrapper)
        v0 = *LanguageStringWrapper - 48;
    g_LanguageId = v0;
    switch (v0)
    {
    case 0:
        v2 = s_LanguageEnglish;
        break;
    case 1:
        v2 = s_LanguageFrench;
        break;
    case 2:
        v2 = s_LanguageGerman;
        break;
    case 3:
        v2 = s_LanguageItalian;
        break;
    case 4:
        v2 = s_LanguageJapanese;
        break;
    case 99:
        v2 = g_LanguageSpecial;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 95, v0);
        goto font_state;
    }
    strcpy(G_LanguageFilePathBuffer, v2);
font_state:
    if (v0 == 4)
        G_IsJapaneseFontEnabled = 1;
    else
        G_IsJapaneseFontEnabled = 0;
}

//----- (004200A0) --------------------------------------------------------
void Text_ShutdownFreeTextResources()
{
    if (g_HasLanguageFileLoaded)
    {
        free(G_DecryptedLanguageFileBuffer);
        g_HasLanguageFileLoaded = 0;
    }
}

//----- (004200D0) --------------------------------------------------------
char* GetLanguageTextString(const char* stringTokenKey)
{
    char* text;
    const char* key;
    int32_t fileSize;

    if (!g_HasLanguageFileLoaded)
    {
        int32_t size;
        uint8_t delta;
        uint8_t step;
        char* buffer;
        int32_t i;

        G_DecryptedLanguageFileBuffer = LoadRawTextFileToBuffer(G_LanguageFilePathBuffer, &fileSize);
        size = fileSize;
        buffer = G_DecryptedLanguageFileBuffer;
        step = 99;
        delta = 100;
        for (i = 0; i < size; i++)
        {
            buffer[i] -= delta;
            delta += step;
            step *= 2;
        }
        g_HasLanguageFileLoaded = 1;
        if (G_DecryptedLanguageFileBuffer[fileSize - 2] != '[' || G_DecryptedLanguageFileBuffer[fileSize - 1] != ']')
            sys_FatalEngineError(ERR_INVALID_FORMAT_IN_TEXT_FILE, 97, 0);
    }
    text = G_DecryptedLanguageFileBuffer;
    while (1)
    {
        while (*text != '[')
            text++;
        if (*++text == ']')
        {
            text = 0;
            break;
        }
        key = stringTokenKey;
        do
        {
            if (*text != *key)
                break;
            text++;
            key++;
        } while (*text != ']');
        if (!*key && *text == ']')
        {
            text++;
            break;
        }
    }
    if (!text)
        sys_FatalEngineError(ERR_TEXT_IDENTIFIER_NOT_FOUND, 96, stringTokenKey);
    return text;
}

//----- (004201B0) --------------------------------------------------------
bool Engine_CheckIsNormalLanguage()
{
    return g_LanguageId && g_LanguageId != 99;
}

//----- (004201D0) --------------------------------------------------------
uint16_t Font_CharacterToUppercase(uint16_t characterCode)
{
    switch (g_LanguageId)
    {
    case 0:
        if (characterCode >= 'a' && characterCode <= 'z')
            return characterCode - 32;
        break;
    case 1:
        if (characterCode >= 'a' && characterCode <= 'z')
            return characterCode - 32;
        if (characterCode >= 0x80u && characterCode <= 0x100u)
            return g_ExtendedAsciiUpperTable[characterCode - 128];
        break;
    case 2:
        if (characterCode >= 'a' && characterCode <= 'z')
            return characterCode - 32;
        if (characterCode >= 0x80u && characterCode <= 0x100u)
            return g_ExtendedAsciiUpperTable[characterCode - 128];
        break;
    case 3:
        if (characterCode >= 'a' && characterCode <= 'z')
            return characterCode - 32;
        if (characterCode >= 0x80u && characterCode <= 0xFFu)
            return g_ExtendedAsciiUpperTable[characterCode - 128];
        break;
    case 4:
        break;
    case 99:
        if (characterCode >= 'a' && characterCode <= 'z')
            return characterCode - 32;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 517, g_LanguageId);
        break;
    }
    return characterCode;
}

//----- (00420360) --------------------------------------------------------
bool String_IsJapaneseText(char* param_1)
{
    int* textCursor; // [esp+0h] [ebp-4h] BYREF

    textCursor = (int*)param_1;
    while (*(uint8_t*)textCursor)
    {
        if (Font_GetNextGlyph((char**)&textCursor) >= 0x100u)
            return 1;
    }
    return 0;
}
