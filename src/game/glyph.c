#include "glyph.h"
#include "language.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Font_GetNextGlyph */
#include "font.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */

//----- (00455870) --------------------------------------------------------
uint16_t Font_GetNextGlyph(char** textCursor)
{
    char* cursor = *textCursor;
    uint16_t glyph = *cursor;
    int8_t byte;
    uint16_t tail;

    if (glyph & 0x80)
    {
        byte = cursor[1];
        if (glyph & 0x20)
        {
            cursor += 3;
            glyph = (byte & 0x3F) + (glyph << 6);
            byte = cursor[-1];
            glyph <<= 6;
            *textCursor = cursor;
            tail = byte & 0x3F;
        }
        else
        {
            tail = byte & 0x3F;
            cursor += 2;
            *textCursor = cursor;
            glyph = (glyph & 0x1F) << 6;
        }
        return tail + glyph;
    }
    *textCursor = cursor + 1;
    return glyph;
}

//----- (004558D0) --------------------------------------------------------
uint16_t Font_PeekNextGlyph(char* pTextCursor)
{
    int16_t result; // ax

    result = *pTextCursor;
    if ((result & 0x80) != 0)
    {
        if ((result & 0x20) != 0)
            return (pTextCursor[2] & 0x3F) + (((pTextCursor[1] & 0x3F) + (result << 6)) << 6);
        else
            return (pTextCursor[1] & 0x3F) + ((result & 0x1F) << 6);
    }
    return result;
}

//----- (00455910) --------------------------------------------------------
void Font_AdvanceStringCursor(char** ppTextCursor)
{
    char* v1; // ecx
    int8_t v2; // dl
    char* v3; // ecx

    v1 = *ppTextCursor;
    v2 = **ppTextCursor;
    if ((v2 & 0x80) != 0)
    {
        if ((v2 & 0x20) != 0)
            v3 = v1 + 3;
        else
            v3 = v1 + 2;
        *ppTextCursor = v3;
    }
    else
    {
        *ppTextCursor = v1 + 1;
    }
}

//----- (00455940) --------------------------------------------------------
char* Font_RewindStringCursor(char** ppTextCursor)
{
    char* v1 = *ppTextCursor;
    char* result = v1 - 1;
    if ((*(v1 - 1) & 0x80) != 0)
    {
        result = v1 - 2;
        if ((*(v1 - 2) & 0x40) != 0)
        {
            *ppTextCursor = result;
            return result;
        }
        *ppTextCursor = v1 - 3;
        return result;
    }
    *ppTextCursor = result;
    return result;
}

static __inline void String_TranslateNonEmptyUTF8Inline(char* dest, char* src)
{
    char* destinationCursor = dest;
    char* sourceCursor = src;
    uint16_t characterCode; // ax
    char continuationByte; // cl
    int16_t leadBits;
    int16_t continuationBits;
    uint16_t upperCharacter; // ax

    do
    {
        characterCode = *sourceCursor;
        if ((characterCode & 0x80) != 0)
        {
            continuationByte = sourceCursor[1];
            if ((characterCode & 0x20) != 0)
            {
                sourceCursor += 3;
                leadBits = ((continuationByte & 0x3F) + (characterCode << 6)) << 6;
                continuationBits = sourceCursor[-1] & 0x3F;
            }
            else
            {
                continuationBits = continuationByte & 0x3F;
                sourceCursor += 2;
                leadBits = (characterCode & 0x1F) << 6;
            }
            characterCode = continuationBits + leadBits;
        }
        else
        {
            ++sourceCursor;
        }
        upperCharacter = Font_CharacterToUppercase(characterCode);
        if (upperCharacter >= 0x80u)
        {
            if (upperCharacter >= 0x800u)
            {
                destinationCursor[0] = ((upperCharacter >> 12) & 0xF) - 32;
                destinationCursor[1] = ((upperCharacter >> 6) & 0x3F) + 0x80;
                destinationCursor[2] = (upperCharacter & 0x3F) + 0x80;
                destinationCursor += 3;
            }
            else
            {
                destinationCursor[0] = ((upperCharacter >> 6) & 0x1F) - 64;
                destinationCursor[1] = (upperCharacter & 0x3F) + 0x80;
                destinationCursor += 2;
            }
        }
        else
        {
            *destinationCursor++ = upperCharacter;
        }
    } while (*sourceCursor);
    *destinationCursor = 0;
}

//----- (00455970) --------------------------------------------------------
void String_TranslateUTF8(char* dest, char* src)
{
    if (*src)
        String_TranslateNonEmptyUTF8Inline(dest, src);
    else
        *dest = 0;
}
