#ifndef SCRIPTPARSE_H
#define SCRIPTPARSE_H

#include "compat_stdint.h"
#include "traffic.h"

#pragma pack(push, 1)

typedef struct ScriptActionGroup
{
	int16_t memberCount;
	int16_t memberIds[4];
} ScriptActionGroup;

#pragma pack(pop)





void Game_OverrideCurrentMissionId(int32_t missionId);
void Mission_LoadCurrent();
void Mission_FreeRawDataBuffer();
int32_t Mission_TextParseIntegerToken();
void Script_GetNextToken(char* outBuffer);
int32_t Script_ParseInt(uint32_t currentCommandId);
void Script_ParseVector3D(int32_t* outX, int32_t* outY, int32_t* outZ);
int32_t Script_ParseOptionalDigit();
int32_t Game_GetOverridenMissionId();

#endif