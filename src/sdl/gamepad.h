#ifndef ATG_GAMEPAD_H
#define ATG_GAMEPAD_H

#include "compat_stdint.h"

void AtgGamepad_Init(void);
void AtgGamepad_Shutdown(void);
/* eventType is an SDL_EVENT_* value. joystickId is the device id from that event. */
void AtgGamepad_OnDevice(uint32_t eventType, uint32_t joystickId);

/* Live play. Writes the same packet the keyboard path writes. */
void AtgGamepad_Apply(uint32_t* packet);

/* Menu loop only. Does not push into the gameplay key queue. */
void AtgGamepad_PumpMenu(void);
int32_t AtgGamepad_TakeMenuKey(void);
/* True when key is the one AtgGamepad_TakeMenuKey returned since the last
   AtgGamepad_PumpMenu, so the menu key this frame came from the pad. */
bool AtgGamepad_IsMenuKeyFromPad(int32_t key);

/* False when the open device cannot use a binding for this slot. */
bool AtgGamepad_CanBindSlot(int32_t slot);
void AtgGamepad_BeginCapture(void);
void AtgGamepad_EndCapture(void);
/* Binding code, or 0 when nothing new has passed the capture threshold. */
int32_t AtgGamepad_PollCapture(void);

int32_t AtgGamepad_DefaultBinding(int32_t slot);
/* 0 for "none". -1 when text is not a binding token. */
int32_t AtgGamepad_ParseBinding(const char* text);
void AtgGamepad_FormatToken(int32_t code, char* dst, size_t dstLen);
void AtgGamepad_FormatBinding(int32_t code, char* dst, size_t dstLen);

#endif
