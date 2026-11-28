#ifndef INPUT_H
#define INPUT_H

#include "compat_stdint.h"

#pragma pack(push, 1)
typedef struct ReplayEventFrame
{
	int32_t timestampTicks;
	int32_t inputBitmask;
} ReplayEventFrame;


#pragma pack(pop)

extern int32_t g_ReplaySystemMode;
extern char g_AllowReplayInterruption;

extern int32_t g_JoystickPrevButtons;
extern int32_t g_JoystickRawButtons;

extern int8_t g_JoystickLiveX[4];
extern int8_t g_JoystickPrevLiveAxesPacked[4];


void Replay_ResolveDataFilePath(char* filename);
void Input_JoystickInitializeSystem();
void Replay_ShutdownAndWrite();
uint32_t Input_TickReplayManager();
void Replay_StopRecordingAndSave();
void Engine_ResetInputBuffers();

void InputPacket_SetActionFlag(uint32_t action, uint32_t* pOutControlPacket);
void InputPacket_ClearActionFlag(uint32_t actionIndex, uint32_t* pOutControlPacket);
void Input_PollGamepadAndJoystick(uint32_t* pOutControlPacket);
void InputPacket_ApplyAnalogAxis(uint32_t actionIndex, int32_t rawDeflection, uint32_t* pOutControlPacket);

void Game_IncrementCurrentFrameTick();

bool Game_IsReplaySystemMode1();

#endif