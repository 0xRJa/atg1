#ifndef ATG_SETTINGS_H
#define ATG_SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

/* Port settings in atg.ini. Created with defaults if the file is missing. */

/* The gameplay loop runs one logic tick per Audio_WaitMixerTick(3) of the
   70 Hz Miles timer (globals.c), so 70/3 ticks (about 23.3) per second. */
#define SETTINGS_LOGIC_TICKS(seconds) ((int32_t)(seconds) * 70 / 3)

void Settings_Load(void);
void Settings_Save(void);

bool Settings_GetRendererIsHardware(void);
void Settings_SetRendererIsHardware(bool hardware);

bool Settings_GetWidescreen(void);
void Settings_SetWidescreen(bool enabled);

/* Hardware opaque tiles only. Sprites, HUD, and the world target stay put. */
bool Settings_GetTilesUseNearest(void);
void Settings_SetTilesUseNearest(bool nearest);

int32_t Settings_GetLanguage(void);
const char* Settings_GetLanguageLabel(void);
void Settings_SetLanguage(int32_t languageId);

/* false = classic, true = modern. Network sessions ignore this and stay classic. */
bool Settings_GetGameModeIsModern(void);
void Settings_SetGameModeIsModern(bool modern);
const char* Settings_GetGameModeLabel(void);

/* A network session or more than one local player. */
bool Settings_IsMultiplayerSession(void);

/* 0 = off (160), 1 = half (80), 2 = full (20). */
int32_t Settings_GetSteadierCam(void);
int32_t Settings_GetSteadierCamExtent(void);
const char* Settings_GetSteadierCamLabel(void);
void Settings_CycleSteadierCam(int32_t direction);

/* 0, 10, 20, or 30 seconds added to mission countdowns. 0 is off. */
int32_t Settings_GetExtendTimersSeconds(void);
const char* Settings_GetExtendTimersLabel(void);
void Settings_CycleExtendTimers(int32_t direction);

/* Bonus for one countdown. 0 = pager seconds, 1 = GOTO/STEAL frames, 2 = dropoff steps.
   Always 0 in a multiplayer session. */
#define SETTINGS_EXTEND_TIMER_SECONDS 0
#define SETTINGS_EXTEND_TIMER_FRAMES 1
#define SETTINGS_EXTEND_TIMER_DROPOFF 2
int32_t Settings_ExtendMissionTimer(int32_t unit);

/* Step to the next language whose .fxt exists. direction is -1 or +1.
   Returns true if the language changed. */
bool Settings_CycleLanguage(int32_t direction);

/* After the game has loaded strings, make atg.ini the language that sticks. */
void Settings_ApplyLanguage(void);

#define SETTINGS_BINDING_COUNT 10

int32_t Settings_GetBinding(int32_t index);
void Settings_SetBinding(int32_t index, int32_t storedScancode);

/* Copy bindings into g_ControlKeyMappings. Does not rebuild the live table. */
void Settings_ApplyBindings(void);

/* Apply, rebuild the live action table, and write atg.ini. */
void Settings_CommitBindings(void);

/* 0-50. Separate from the keyboard bindings above. */
int32_t Settings_GetGamepadDeadzone(void);
void Settings_SetGamepadDeadzone(int32_t percent);

int32_t Settings_GetPadBinding(int32_t index);
void Settings_SetPadBinding(int32_t index, int32_t code);

#endif
