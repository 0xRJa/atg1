#include "scriptparse.h"
#include "system.h"
#include "mempool.h"
#include "traffic.h"
#include "vehicle.h"
#include "pathing.h"
#include "player.h"
#include "files.h"
#include "map.h"
#include "graphics.h"
#include "hunt.h"
#include <string.h>

char s_GtaDataMissionIni[23] = "..\\gtadata\\mission.ini";

char g_MissionBufferInitialized = '\0';
char aLevel001Cmp[13] = "level001.cmp"; // weak
char aDefaultMission[16] = "default mission"; // weak

int g_OverrideCurrentMissionId;
char g_LevelDisplayName[81]; // weak
int g_LevelStringIdentifier;
char g_LevelMapFileName[13]; // idb
int g_TilesetStyleNumber; // idb
char* g_MissionRawDataBuffer;
char* g_ActiveScriptPtr; // idb

//----- (00434AE0) --------------------------------------------------------
void Game_OverrideCurrentMissionId(int32_t missionId)
{
    if (missionId >= 0 && missionId <= 0x7D0)
    {
        g_OverrideCurrentMissionId = missionId;
        return;
    }
    sys_FatalEngineError(ERR_MISSION_NOT_AVAILABLE, 99, missionId);
}

//----- (00434B10) --------------------------------------------------------
int Game_GetOverridenMissionId()
{
    return g_OverrideCurrentMissionId;
}

//----- (00488340) --------------------------------------------------------
void Mission_LoadCurrent_Noop(int32_t missionId) {}

//----- (00434B20) --------------------------------------------------------
void Mission_LoadCurrent()
{
    int32_t missionId;
    char sectionName[12];

    if (!g_MissionBufferInitialized)
    {
        g_MissionRawDataBuffer = (char*)sys_malloc(0x37001u);
        g_MissionBufferInitialized = 1;
    }
    if (!g_OverrideCurrentMissionId)
    {
        Mission_LoadCurrent_Noop(0);
        strcpy(g_LevelDisplayName, aDefaultMission);
        g_LevelStringIdentifier = 0;
        strcpy(g_LevelMapFileName, aLevel001Cmp);
        g_TilesetStyleNumber = 0;
        *g_MissionRawDataBuffer = 0;
    }
    else
    {
        missionId = g_OverrideCurrentMissionId;
        File_SetCurrentGlobalReaderFile(s_GtaDataMissionIni);
        sprintf(sectionName, "[%d]", missionId);
        File_ScanUntilMatch(sectionName);
        File_ReadStringToken(g_LevelDisplayName, 81, 44);
        g_LevelStringIdentifier = Mission_ParseIntegerToken();
        File_ReadStringToken(g_LevelMapFileName, 13, 44);
        g_TilesetStyleNumber = Mission_ParseIntegerToken();
        File_ReadStringToken(g_MissionRawDataBuffer, 0x37001, 91);
        File_Close();
        Mission_LoadCurrent_Noop(g_LevelStringIdentifier);
    }
    Map_SetGlobalMissionString(g_LevelMapFileName, 1u);
    Game_SetSelectedStyleNumber(g_TilesetStyleNumber, 2u);
    g_ActiveScriptPtr = g_MissionRawDataBuffer;
}

//----- (00434C90) --------------------------------------------------------
void Mission_FreeRawDataBuffer()
{
    if (g_MissionBufferInitialized)
    {
        free(g_MissionRawDataBuffer);
        g_MissionBufferInitialized = 0;
    }
}

//----- (00434CB0) --------------------------------------------------------
int8_t Script_SkipWhitespaceAndValidate()
{
    bool numericPrefix;
    char character;
    numericPrefix = false;
    while (*g_ActiveScriptPtr)
    {
        character = *g_ActiveScriptPtr;
        if (character != ' ')
            break;
        /* Retail 00434CC6 keeps this prefix test on the space path. */
        if (character == '-' || (character >= '0' && character <= '9'))
            numericPrefix = true;
        if (*++g_ActiveScriptPtr == '{')
        {
            while (*g_ActiveScriptPtr != '}')
                ++g_ActiveScriptPtr;
            ++g_ActiveScriptPtr;
        }
    }
    character = *++g_ActiveScriptPtr;
    if (character == '\n' || character == '\r' || character == '\t' || g_ActiveScriptPtr[-1] == '(')
    {
        --g_ActiveScriptPtr;
        return numericPrefix ? 0 : -1;
    }
    --g_ActiveScriptPtr;
    return 0;
}

//----- (00434D50) --------------------------------------------------------
int32_t Mission_TextParseIntegerToken()
{
    int32_t value; // ecx
    char character; // al
    int32_t sign; // eax
    char digit; // dl

    value = 0;
    while (*g_ActiveScriptPtr)
    {
        character = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr != ' ' && character != '\n' && character != '\r' && character != '\t')
            break;
        if (*++g_ActiveScriptPtr == '{')
        {
            while (*g_ActiveScriptPtr != '}')
                ++g_ActiveScriptPtr;
            ++g_ActiveScriptPtr;
        }
    }
    if (*g_ActiveScriptPtr == '-')
    {
        ++g_ActiveScriptPtr;
        sign = -1;
    }
    else
    {
        sign = 1;
    }
    for (; *g_ActiveScriptPtr; ++g_ActiveScriptPtr)
    {
        digit = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr < '0')
            break;
        if (digit > '9')
            break;
        value = digit + 10 * value - '0';
    }
    return value * sign;
}

//----- (00434E10) --------------------------------------------------------
void Script_GetNextToken(char* outBuffer)
{
    char* out;
    char c;

    out = outBuffer;
    while (*g_ActiveScriptPtr)
    {
        c = *g_ActiveScriptPtr;
        if (c != ' ' && c != '\n' && c != '\r' && c != '\t')
            break;
        if (*++g_ActiveScriptPtr == '{')
        {
            while (*g_ActiveScriptPtr != '}')
                ++g_ActiveScriptPtr;
            ++g_ActiveScriptPtr;
        }
    }
    while (*g_ActiveScriptPtr != ' ' && *g_ActiveScriptPtr != '\n' && *g_ActiveScriptPtr != '\r' && *g_ActiveScriptPtr != '\t')
        *out++ = *g_ActiveScriptPtr++;
    *out = 0;
}

//----- (00434EA0) --------------------------------------------------------
int Script_ParseInt(uint32_t currentCommandId)
{
    int32_t sign;
    int32_t value;
    char c;

    value = 0;
    if (Script_SkipWhitespaceAndValidate() == -1)
    {
        c = *g_ActiveScriptPtr;
        if (c != '-' && (c < '0' || c > '9'))
            sys_FatalEngineError(ERR_MISSING_PARAMETER_FOR_MISSION_LINE, 224, currentCommandId);
    }
    if (*g_ActiveScriptPtr == '-')
    {
        ++g_ActiveScriptPtr;
        sign = -1;
    }
    else
        sign = 1;
    for (; *g_ActiveScriptPtr; ++g_ActiveScriptPtr)
    {
        c = *g_ActiveScriptPtr;
        if (c < '0' || c > '9')
            break;
        value = c + 10 * value - '0';
    }
    return value * sign;
}

/* Inlined copy of Mission_TextParseIntegerToken; retail expands it for X and Z, Y is written out. */
static __inline int32_t Script_ParseIntegerInline(void)
{
    int32_t value;
    char character;
    int32_t sign;
    char digit;

    value = 0;
    while (*g_ActiveScriptPtr)
    {
        character = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr != ' ' && character != '\n' && character != '\r' && character != '\t')
            break;
        if (*++g_ActiveScriptPtr == '{')
        {
            while (*g_ActiveScriptPtr != '}')
                ++g_ActiveScriptPtr;
            ++g_ActiveScriptPtr;
        }
    }
    if (*g_ActiveScriptPtr == '-')
    {
        ++g_ActiveScriptPtr;
        sign = -1;
    }
    else
    {
        sign = 1;
    }
    for (; *g_ActiveScriptPtr; ++g_ActiveScriptPtr)
    {
        digit = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr < '0')
            break;
        if (digit > '9')
            break;
        value = digit + 10 * value - '0';
    }
    return value * sign;
}

//----- (00434F30) --------------------------------------------------------
void Script_ParseVector3D(int* outX, int* outY, int* outZ)
{
    int32_t sign;
    int32_t value;
    char character;
    char digit;

    g_ActiveScriptPtr = strchr(g_ActiveScriptPtr, '(');
    if (!g_ActiveScriptPtr)
        sys_FatalEngineError(ERR_MISSING_CHARACTER_IN_FILE, 104, '(');
    ++g_ActiveScriptPtr;
    *outX = Script_ParseIntegerInline();
    g_ActiveScriptPtr = strchr(g_ActiveScriptPtr, ',');
    if (!g_ActiveScriptPtr)
        sys_FatalEngineError(ERR_MISSING_CHARACTER_IN_FILE, 104, ',');
    ++g_ActiveScriptPtr;
    value = 0;
    while (*g_ActiveScriptPtr)
    {
        character = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr != ' ' && character != '\n' && character != '\r' && character != '\t')
            break;
        if (*++g_ActiveScriptPtr == '{')
        {
            while (*g_ActiveScriptPtr != '}')
                ++g_ActiveScriptPtr;
            ++g_ActiveScriptPtr;
        }
    }
    if (*g_ActiveScriptPtr == '-')
    {
        ++g_ActiveScriptPtr;
        sign = -1;
    }
    else
    {
        sign = 1;
    }
    for (; *g_ActiveScriptPtr; ++g_ActiveScriptPtr)
    {
        digit = *g_ActiveScriptPtr;
        if (*g_ActiveScriptPtr < '0')
            break;
        if (digit > '9')
            break;
        value = digit + 10 * value - '0';
    }
    *outY = value * sign;
    g_ActiveScriptPtr = strchr(g_ActiveScriptPtr, ',');
    if (!g_ActiveScriptPtr)
        sys_FatalEngineError(ERR_MISSING_CHARACTER_IN_FILE, 104, ',');
    ++g_ActiveScriptPtr;
    *outZ = Script_ParseIntegerInline();
    g_ActiveScriptPtr = strchr(g_ActiveScriptPtr, ')');
    if (!g_ActiveScriptPtr)
        sys_FatalEngineError(ERR_MISSING_CHARACTER_IN_FILE, 104, ')');
    ++g_ActiveScriptPtr;
}

//----- (00435200) --------------------------------------------------------
int Script_ParseOptionalDigit()
{
    while (*g_ActiveScriptPtr != 40)
    {
        if (*++g_ActiveScriptPtr != 32 && *g_ActiveScriptPtr != 40)
            return *g_ActiveScriptPtr - 48;
    }
    return -1;
}
