#ifndef GAME_H
#define GAME_H

#include "compat_stdint.h"
#include "globals.h"

#pragma pack(push, 1)

#pragma pack(pop)

void Replay_SetExitLevel();
void Input_ClearAll();
int32_t Input_GetNextKeyPress();
void Game_SetLevelExit(int32_t missionStatus);
bool Game_IsFreezeTimerActive();
bool Game_CheckPauseMenuState();
void Game_EnableDebugFrameStep();
void Game_Draw();
void Game_ProcessLogic();

void Game_SetFreezeIfSinglePlayer(int32_t freezeTimer);

extern int32_t g_FrameSkipMode;
extern int32_t g_RenderTickCounter;

void Game_InitializeLevelRuntimeState();

void Game_LevelStopAndFreeMemory();

void Gfx_SyncFramePresentation();

int32_t Player_DispatchCommand(int32_t rawScancode);

#endif
