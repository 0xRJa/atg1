#ifndef SCRIPTOBJ_H
#define SCRIPTOBJ_H

#include "compat_stdint.h"
#include "renderstate.h"
#include "globals.h"

#pragma pack(push, 1)

typedef struct ScriptGlobalObjectEntry
{
	int16_t poolIndex;
	int32_t target1X;
	int32_t target1Y;
	int32_t target1Z;
	int16_t animTickCount;
	int16_t animFrameIndex;
	uint16_t animFrameReserved;
	int32_t currentPhaseState;
	int8_t unknown0x18;
	int16_t unknown0x19;
	int16_t currentSpeed;
	int32_t attachedObjectId;
	int16_t stateDelayTimer;
	int32_t target2X;
	int32_t target2Y;
	struct RenderState physics;
} ScriptGlobalObjectEntry;

#pragma pack(pop)

extern ScriptGlobalObjectEntry g_ActiveScriptObject;

void Script_UpdateAnimatedMoverPlatform();
TrackingTargetContext* ActiveScript_GetTrackingFromScript();
void Multiplayer_ResetMissionObjectProxy();

void ActiveScript_SetTarget2(int32_t targetX, int32_t targetY);

void ActiveScript_SpawnHelicopter(int32_t tileX, int32_t tileY, uint32_t tileZ, int16_t heading, int32_t parsedCoordX, int32_t parsedCoordY, int32_t parsedCoordZ);

#endif