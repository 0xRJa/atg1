// src/sdl/stubs.c
// Complete dummy stubs to satisfy legacy dependencies in the SDL3 port.

#include "stubs.h"
#include "debuglog.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "mgl/mgltypes.h"
#include "platform/audio.h"
#include "platform/mglimpl.h"
#include "globals.h"

#define STUB_UNUSED(x) (void)(x)

bool g_DebugInfoLog = false;

void Debug_ToggleInfoLog(void)
{
    g_DebugInfoLog = !g_DebugInfoLog;
    printf("[debug] info log %s\n", g_DebugInfoLog ? "on" : "off");
    fflush(stdout);
}

// DirectPlay / netlobby lives in net_bridge.c.

// ===========================================================================
// 3. INPUT SUBSYSTEM STUBS
// ===========================================================================
void Input_CalibrateJoystick(void) {}
void Input_SetActionState(int32_t actionId) { STUB_UNUSED(actionId); }
void Input_SetModifierBitmask(uint8_t modifierMask) { STUB_UNUSED(modifierMask); }
void Input_ResetSubsystemBuffers(void) {}
void Input_UpdateJoystickAndGamepadState(void) {}

#define MGL_EVT_EMPTY   0

#define EVENT_QUEUE_SIZE 64
static InputEvent g_mgl_event_queue[EVENT_QUEUE_SIZE];
static int32_t g_evt_head = 0;
static int32_t g_evt_tail = 0;
static uint8_t g_key_down[256];
static uint8_t g_key_delivered[256];
static uint8_t g_key_ascii[256];
static bool g_evt_overflow;

static void MakeKeyEvent(InputEvent* evt, int32_t eventType, uint8_t scancode, uint8_t asciiChar)
{
    memset(evt, 0, sizeof(*evt));
    evt->eventType = eventType;
    evt->inputData = ((int32_t)scancode << 8) | (int32_t)asciiChar;
}

void __cdecl InputQueue_FlushEventQueue(int32_t eventFilterMask)
{
    InputEvent evt;
    while (InputQueue_GetNextEvent(&evt, eventFilterMask))
        ;
}


void (*pFnGetEvent)(void) = NULL;
uint32_t __cdecl InputQueue_GetNextEvent(InputEvent* outEvent, int32_t eventFilterMask)
{
    int32_t key;
    (void)eventFilterMask; /* This adapter only produces keyboard events. */

    if (pFnGetEvent != NULL)
        pFnGetEvent();

    if (g_evt_head == g_evt_tail) {
        /* Once the old events drain, repair every transition lost to overflow.
           Keep accepting physical state while repairing, including new releases. */
        if (g_evt_overflow)
        {
            for (key = 0; key < 256; ++key)
            {
                if (g_key_down[key] != g_key_delivered[key])
                {
                    MakeKeyEvent(outEvent, g_key_down[key] ? MGL_EVT_KEYDOWN : MGL_EVT_KEYUP,
                        (uint8_t)key, g_key_ascii[key]);
                    g_key_delivered[key] = g_key_down[key];
                    return 1;
                }
            }
            g_evt_overflow = false;
        }
        memset(outEvent, 0, sizeof(*outEvent));
        return 0; // Queue empty
    }

    *outEvent = g_mgl_event_queue[g_evt_tail];
    g_evt_tail = (g_evt_tail + 1) % EVENT_QUEUE_SIZE;
    key = (outEvent->inputData >> 8) & 255;
    g_key_delivered[key] = outEvent->eventType == MGL_EVT_KEYDOWN;

    return 1;
}

// Pushes SDL keyboard events into the MGL ring buffer
void PushMGLKeyEvent(int32_t eventType, uint8_t ps2Scancode, uint8_t asciiChar)
{
    int32_t next;
    if (eventType != MGL_EVT_KEYDOWN && eventType != MGL_EVT_KEYUP)
        return;
    g_key_down[ps2Scancode] = eventType == MGL_EVT_KEYDOWN;
    g_key_ascii[ps2Scancode] = asciiChar;
    if (g_DebugInfoLog)
        printf("[MGL Queue] Push Event %d | PS2: 0x%02X (%d)\n", eventType, ps2Scancode, ps2Scancode);

    next = (g_evt_head + 1) % EVENT_QUEUE_SIZE;
    if (!g_evt_overflow && next != g_evt_tail) {
        InputEvent* evt = &g_mgl_event_queue[g_evt_head];
        MakeKeyEvent(evt, eventType, ps2Scancode, asciiChar);

        g_evt_head = next;
    }
    else
        g_evt_overflow = true;
}

// Map SDL scancodes -> GTA 1 PS/2 scancodes
uint8_t SDLToPS2Scancode(SDL_Scancode scancode)
{
    switch (scancode)
    {
    case SDL_SCANCODE_ESCAPE:       return 0x01; // 1
    case SDL_SCANCODE_1:            return 0x02; // 2
    case SDL_SCANCODE_2:            return 0x03; // 3
    case SDL_SCANCODE_3:            return 0x04; // 4
    case SDL_SCANCODE_4:            return 0x05; // 5
    case SDL_SCANCODE_5:            return 0x06; // 6
    case SDL_SCANCODE_6:            return 0x07; // 7
    case SDL_SCANCODE_7:            return 0x08; // 8
    case SDL_SCANCODE_8:            return 0x09; // 9
    case SDL_SCANCODE_9:            return 0x0A; // 10
    case SDL_SCANCODE_0:            return 0x0B; // 11
    case SDL_SCANCODE_MINUS:        return 0x0C; // 12
    case SDL_SCANCODE_EQUALS:       return 0x0D; // 13
    case SDL_SCANCODE_BACKSPACE:    return 0x0E; // 14
    case SDL_SCANCODE_TAB:          return 0x0F; // 15
    case SDL_SCANCODE_Q:            return 0x10; // 16
    case SDL_SCANCODE_W:            return 0x11; // 17
    case SDL_SCANCODE_E:            return 0x12; // 18
    case SDL_SCANCODE_R:            return 0x13; // 19
    case SDL_SCANCODE_T:            return 0x14; // 20
    case SDL_SCANCODE_Y:            return 0x15; // 21
    case SDL_SCANCODE_U:            return 0x16; // 22
    case SDL_SCANCODE_I:            return 0x17; // 23
    case SDL_SCANCODE_O:            return 0x18; // 24
    case SDL_SCANCODE_P:            return 0x19; // 25
    case SDL_SCANCODE_LEFTBRACKET:  return 0x1A; // 26
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1B; // 27
    case SDL_SCANCODE_RETURN:       return 0x1C; // 28
    case SDL_SCANCODE_LCTRL:        return 0x1D; // 29
    case SDL_SCANCODE_A:            return 0x1E; // 30
    case SDL_SCANCODE_S:            return 0x1F; // 31
    case SDL_SCANCODE_D:            return 0x20; // 32
    case SDL_SCANCODE_F:            return 0x21; // 33
    case SDL_SCANCODE_G:            return 0x22; // 34
    case SDL_SCANCODE_H:            return 0x23; // 35
    case SDL_SCANCODE_J:            return 0x24; // 36
    case SDL_SCANCODE_K:            return 0x25; // 37
    case SDL_SCANCODE_L:            return 0x26; // 38
    case SDL_SCANCODE_SEMICOLON:    return 0x27; // 39
    case SDL_SCANCODE_APOSTROPHE:   return 0x28; // 40
    case SDL_SCANCODE_GRAVE:        return 0x29; // 41
    case SDL_SCANCODE_LSHIFT:       return 0x2A; // 42
    case SDL_SCANCODE_BACKSLASH:    return 0x2B; // 43
    case SDL_SCANCODE_Z:            return 0x2C; // 44
    case SDL_SCANCODE_X:            return 0x2D; // 45
    case SDL_SCANCODE_C:            return 0x2E; // 46
    case SDL_SCANCODE_V:            return 0x2F; // 47
    case SDL_SCANCODE_B:            return 0x30; // 48
    case SDL_SCANCODE_N:            return 0x31; // 49
    case SDL_SCANCODE_M:            return 0x32; // 50
    case SDL_SCANCODE_COMMA:        return 0x33; // 51
    case SDL_SCANCODE_PERIOD:       return 0x34; // 52
    case SDL_SCANCODE_SLASH:        return 0x35; // 53
    case SDL_SCANCODE_RSHIFT:       return 0x36; // 54
    case SDL_SCANCODE_KP_MULTIPLY:  return 0x37; // 55
    case SDL_SCANCODE_LALT:         return 0x38; // 56
    case SDL_SCANCODE_SPACE:        return 0x39; // 57
    case SDL_SCANCODE_CAPSLOCK:     return 0x3A; // 58

        /* Game F-keys. F7-F11 are taken by the SDL host (debug, pace, stats,
           vsync, fullscreen) before this table. Original F8 (frame governor)
           and F11 (video menu) are left unbound. Per-player chat (original
           F1-F3) is folded into the everyone prompt. */
    case SDL_SCANCODE_F1:           return 0x3E; // game F4: chat to everyone
    case SDL_SCANCODE_F2:           return 0x41; // game F7: dismiss oldest pager line
    case SDL_SCANCODE_F3:           return 0x43; // game F9: redraw location banner
    case SDL_SCANCODE_F4:           return 0x44; // game F10: replay last dispatch
    case SDL_SCANCODE_F5:           return 0x40; // game F6: pause
    case SDL_SCANCODE_F6:           return 0x3F; // game F5: next music track
    case SDL_SCANCODE_F12:          return 0x58; // game F12: dev level reload

        // Extended Navigation Keys (PS/2 Set 1: 0x47 - 0x53)
    case SDL_SCANCODE_UP:           return 0x48; // 72 ('H') -> 72 + 256 = 328
    case SDL_SCANCODE_DOWN:         return 0x50; // 80 ('P') -> 80 + 256 = 336
    case SDL_SCANCODE_LEFT:         return 0x4B; // 75 ('K') -> 75 + 256 = 331
    case SDL_SCANCODE_RIGHT:        return 0x4D; // 77 ('M') -> 77 + 256 = 333
    case SDL_SCANCODE_DELETE:       return 0x53; // 83 ('S') -> 83 + 256 = 339
    case SDL_SCANCODE_HOME:         return 0x47; // 71 ('G')
    case SDL_SCANCODE_END:          return 0x4F; // 79 ('O')
    case SDL_SCANCODE_PAGEUP:       return 0x49; // 73 ('I')
    case SDL_SCANCODE_PAGEDOWN:     return 0x51; // 81 ('Q')
    case SDL_SCANCODE_INSERT:       return 0x52; // 82 ('R')

    default: return 0;
    }
}

// ===========================================================================
// 4. GRAPHICS & VIDEO SUBSYSTEM STUBS
// ===========================================================================
// Engine_SwitchContext / Video_SetDisplayMode / Gfx_FramePresent live in mgl_video.c

/* The SDL host owns window/display modes, so the in-game video menu (original
   0042F9A0) lists a single entry instead of MGL's enumerated modes. hud.c
   dereferences the list and the per-column counts unconditionally. */
static MenuDisplayModeEntry s_sdl_display_mode = { "Window", 0, NULL };
static uint8_t s_sdl_mode_counts[3] = { 1, 0, 0 };

void __cdecl Menu_InitializeVideoOptionsMenu(
    MenuDisplayModeEntry** ppOutModeList,
    uint16_t* pOutTotalOptionsCount,
    uint16_t* pOutCategoryCount,
    uint8_t** ppOutModeCountsPerDepth)
{
    *ppOutModeList = &s_sdl_display_mode;
    *pOutTotalOptionsCount = 1;
    *pOutCategoryCount = 1;
    *ppOutModeCountsPerDepth = s_sdl_mode_counts;
}

uint8_t* (*pFnPresent)(void) = NULL;

// ===========================================================================
// 5. MISCELLANEOUS ENGINE & MAP STUBS
// ===========================================================================
void FreeAllResources(void) {}



void MGL_FatalError_Display(const char* param_1)
{
    if (param_1 && param_1[0] != '\0')
    {
        fprintf(stderr, "\n========================================\n");
        fprintf(stderr, "[MGL FATAL ERROR]: %s\n", param_1);
        fprintf(stderr, "========================================\n\n");
    }
    else
    {
        fprintf(stderr, "\n[MGL FATAL ERROR]: Unknown error triggered.\n\n");
    }

    // Force the console to flush the output buffer right away
    fflush(stderr);
}
