#include "input.h"
#include "radio.h"
/* TU-state: these real headers keep replay tick and both save entries byte-exact. */
#include "pathing.h"
#include "system.h"
#include "platform/inputcalib.h"
#include "game.h"
#include "files.h"
#include "hud.h"
#include <stdio.h>
#include <string.h>
#include "registry.h"
#ifdef ATG_ENHANCEMENTS
#include "debuglog.h"
#include "gamepad.h"
#endif

char g_AuxAxisStateZ;
char g_ButtonHeld_D;
int g_InputButtonHeldStates[10];
char g_ButtonHeld_E;
int g_ActiveInputTable[10];
int g_IsJoystickActive;

char g_ButtonHeld_B;
char g_AuxAxisStateX;
char g_ButtonHeld_A;
int g_ReplayBufferIndex;

char G_ActiveDataFilePath[256];
int g_ReplayModeState;

int G_LoadedDataCount;
char g_AxisAccumulatorY;
char g_ButtonHeld_F;
char g_ButtonHeld_C;
int g_GamepadHardwareDetected;

int g_JoystickPrevButtons;
int g_JoystickRawButtons;

int8_t g_JoystickLiveX[4];
/* Four signed history bytes, copied together by the input backend. */
int8_t g_JoystickPrevLiveAxesPacked[4];

ReplayEventFrame G_PersistentBuffer[16384];

ReplayEventFrame* g_pReplayBufferPool;

// Original filename data at 004BFAD0.
char aReplayRep[] = "replay.rep";

int32_t g_ReplaySystemMode = 2;
char g_AllowReplayInterruption = '\0';

//----- (00489000) --------------------------------------------------------
void Input_JoystickInitializeSystem_NullSub() {}

//----- (004362F0) --------------------------------------------------------
void Input_JoystickInitializeSystem(void)
{
    int32_t i;
    int32_t keyCode;

    Input_CalibrateJoystick();
    Input_RemapKeysToActions(g_ActiveInputTable);

    g_IsJoystickActive = 0;
    g_GamepadHardwareDetected = 0;

    for (i = 0; i < 10; ++i)
    {
        keyCode = g_ActiveInputTable[i];

        if (keyCode > 1000)
        {
            /* Joystick / Gamepad hardware input detected */
            g_GamepadHardwareDetected = 1;

            switch (keyCode)
            {
            case 1001:
            case 1002:
                Input_SetActionState(0);
                break;

            case 1003:
            case 1004:
                Input_SetActionState(1);
                break;

            case 1005:
            case 1006:
                Input_SetActionState(2);
                break;

            case 1007:
            case 1008:
                Input_SetActionState(3);
                break;

            case 1009:
                Input_SetModifierBitmask(0x10);
                break;

            case 1010:
                Input_SetModifierBitmask(0x20);
                break;

            case 1011:
                Input_SetModifierBitmask(0x40);
                break;

            case 1012:
                Input_SetModifierBitmask(0x80);
                break;

            default:
                break;
            }
        }
        else
        {
            /* Standard keyboard scancode: enables action mapping table */
            g_IsJoystickActive = 1;
        }
    }

    if (g_GamepadHardwareDetected)
    {
        Input_JoystickInitializeSystem_NullSub();
    }
}
//void Input_JoystickInitializeSystem()
//{
//    int* v0; // esi
//    int v1; // eax
//
//    Input_CalibrateJoystick();
//    v0 = g_ActiveInputTable;
//    Input_RemapKeysToActions(g_ActiveInputTable);
//    g_IsJoystickActive = 0;
//    g_GamepadHardwareDetected = 0;
//    do
//    {
//        v1 = *v0;
//        if (*v0 <= 1000)
//        {
//            g_IsJoystickActive = 1;
//        }
//        else
//        {
//            g_GamepadHardwareDetected = 1;
//            switch (v1)
//            {
//            case 1001:
//            case 1002:
//                Input_SetActionState(0);
//                break;
//            case 1003:
//            case 1004:
//                Input_SetActionState(1);
//                break;
//            case 1005:
//            case 1006:
//                Input_SetActionState(2);
//                break;
//            case 1007:
//            case 1008:
//                Input_SetActionState(3);
//                break;
//            case 1009:
//                Input_SetModifierBitmask(0x10u);
//                break;
//            case 1010:
//                Input_SetModifierBitmask(0x20u);
//                break;
//            case 1011:
//                Input_SetModifierBitmask(0x40u);
//                break;
//            case 1012:
//                Input_SetModifierBitmask(0x80u);
//                break;
//            default:
//                break;
//            }
//        }
//        ++v0;
//    } while (v0 < (int*)&g_pReplayBufferPool);   // TODO: loop < g_ActiveInputTable[max]
//
//    if (g_GamepadHardwareDetected)
//        Input_JoystickInitializeSystem_NullSub();
//}

//----- (00436400) --------------------------------------------------------
void Replay_ResolveDataFilePath(char* filename)
{
    sprintf(G_ActiveDataFilePath, "..\\gtadata\\%s", filename);
    if (!strcmp(filename, aReplayRep))
        g_ReplayModeState = 0;
    else
        g_ReplayModeState = -1;
}

//----- (00436460) --------------------------------------------------------
void Engine_ResetInputBuffers()
{
    uint32_t bytesRead;

    Input_ClearAll();
    g_AxisAccumulatorY = 0;
    g_AuxAxisStateX = 0;
    g_AuxAxisStateZ = 0;
    g_ButtonHeld_A = 0;
    g_ButtonHeld_B = 0;
    g_ButtonHeld_C = 0;
    g_ButtonHeld_E = 0;
    g_ButtonHeld_D = 0;
    g_ButtonHeld_F = 0;
    memset(g_InputButtonHeldStates, 0, sizeof(g_InputButtonHeldStates));
    Input_ResetSubsystemBuffers();
    g_CurrentFrameTick = 0;
    g_ReplayBufferIndex = 0;
    g_pReplayBufferPool = G_PersistentBuffer;
    if (g_bReplayPlaybackRequested)
    {
        g_ReplaySystemMode = 1;
        bytesRead = LoadFileToFixedBuffer(G_ActiveDataFilePath, G_PersistentBuffer, 0x20000);
        G_LoadedDataCount = bytesRead >> 3;
        if (8 * G_LoadedDataCount != bytesRead)
            sys_FatalEngineError(ERR_REPLAY_FILE_INVALID_SIZE, 54, bytesRead);
        if (!G_LoadedDataCount)
            g_ReplaySystemMode = 0;
    }
    else
    {
        if (g_IsDemoAttractModeActive)
            TruncateOrTouchFile(G_ActiveDataFilePath);
        g_ReplaySystemMode = 0;
    }
}

//----- (00436560) --------------------------------------------------------
void Replay_StopRecordingAndSave()
{
    if (g_ReplaySystemMode)
    {
        g_ReplaySystemMode = 2;
    }
    else
    {
        g_ReplaySystemMode = 2;
        if (g_ReplayBufferIndex)
        {
            if (!g_IsDemoAttractModeActive)
                WriteBufferToFile(G_ActiveDataFilePath, g_pReplayBufferPool, g_ReplayBufferIndex * sizeof(ReplayEventFrame));
        }
    }
}

//----- (004365A0) --------------------------------------------------------
void Replay_ShutdownAndWrite()
{
    if (g_ReplaySystemMode)
    {
        g_ReplaySystemMode = 2;
    }
    else
    {
        g_ReplaySystemMode = 2;
        if (g_ReplayBufferIndex)
        {
            if (!g_IsDemoAttractModeActive)
                WriteBufferToFile(G_ActiveDataFilePath, g_pReplayBufferPool, g_ReplayBufferIndex * sizeof(ReplayEventFrame));
        }
    }
}

//----- (004365E0) --------------------------------------------------------
uint32_t Input_TickReplayManager(void)
{
    int32_t nextKey;
    int32_t key;
    uint32_t pOutControlPacket;
    uint32_t recordedPacket;
    uint32_t keyGroup;
    int32_t intercepted;
    int32_t targetKey;
    uint32_t actionIdx;
    int32_t i;
    int32_t matched;

    pOutControlPacket = 0;
    switch (g_ReplaySystemMode)
    {
    case 0:
    {
        key = Input_GetNextKeyPress();

#ifdef ATG_ENHANCEMENTS
        if (g_DebugInfoLog && key) {
            printf("[Input Tick] Key: %d | IsJoystickActive: %d\n", key, g_IsJoystickActive);
        }
#endif

        if (key)
        {
            do
            {
                if (Input_IsKeyInterceptedByUI(key))
                {
#ifdef ATG_ENHANCEMENTS
                    if (g_DebugInfoLog)
                        printf("[Input Tick] Key %d swallowed by UI\n", key);
#endif

                    pOutControlPacket |= 0x40u;
                    pOutControlPacket |= (uint32_t)key << 23;
                    intercepted = 1;
                }
                else
                    intercepted = 0;
                if (!intercepted)
                {

                    if (g_IsJoystickActive)
                    {
                        matched = 0;
                        actionIdx = 0;
                        for (i = 0; i < 10; ++i, ++actionIdx)
                        {
                            targetKey = g_ActiveInputTable[i];

                            /* Key Down */
                            if (key == targetKey)
                            {
                                g_InputButtonHeldStates[i] = 1;
                                InputPacket_SetActionFlag(actionIdx, &pOutControlPacket);
                                matched = 1;

#ifdef ATG_ENHANCEMENTS
                                if (g_DebugInfoLog)
                                    printf("[Input Tick] MATCH SET: action=%d key=%d packet=0x%08X\n",
                                        actionIdx, key, pOutControlPacket);
#endif
                            }
                            /* Key Up (KeyUp code = KeyDown code + 128) */
                            else if (targetKey - key == -128 && g_InputButtonHeldStates[i])
                            {
                                g_InputButtonHeldStates[i] = 0;
                                InputPacket_ClearActionFlag(actionIdx, &pOutControlPacket);
                                matched = 1;

#ifdef ATG_ENHANCEMENTS
                                if (g_DebugInfoLog)
                                    printf("[Input Tick] MATCH CLEAR: action=%d key=%d packet=0x%08X\n",
                                        actionIdx, key, pOutControlPacket);
#endif
                            }

                        }
                    }

                    else
                        goto rawKey;

                    /* Only tag raw key if action table failed to match */
                    if (!matched)
                    {
                    rawKey:

#ifdef ATG_ENHANCEMENTS
                        if (g_DebugInfoLog)
                            printf("[Input Tick] Key %d unmatched in ActionTable\n", key);
#endif

                        key = (int32_t)((uint32_t)key << 23);
                        pOutControlPacket |= 0x40u;
                        pOutControlPacket |= (uint32_t)key;
                    }
                }

                /* Stop loop if raw UI key was pushed */
                if ((pOutControlPacket & 0x40) != 0)
                    break;

                key = Input_GetNextKeyPress();
            } while (key);
        }

#ifdef ATG_ENHANCEMENTS
        AtgGamepad_Apply(&pOutControlPacket);
#endif

        /* ------------------------------------------------------------------
         * 3. Gamepad Hardware Polling & Recording
         * ------------------------------------------------------------------ */
        if (g_GamepadHardwareDetected)
            Input_PollGamepadAndJoystick(&pOutControlPacket);

        if (pOutControlPacket)
        {
            recordedPacket = pOutControlPacket;

            if ((pOutControlPacket & 0x40) != 0 && g_ReplaySystemMode == 1)
            {
                keyGroup = pOutControlPacket & 0xFF800000;
                if (keyGroup == 0x1C000000 || keyGroup == 0x20000000 || keyGroup == 0x27000000 ||
                    keyGroup == 0x00800000 || keyGroup == 0x2C000000 || keyGroup == 0x09800000 ||
                    keyGroup == 0x5C000000 || keyGroup == 0x60000000 || keyGroup == 0x67000000 ||
                    keyGroup == 0x40800000 || keyGroup == 0x6C000000 || keyGroup == 0x49800000)
                {
                    recordedPacket = pOutControlPacket & 0x7FFFBF;
                }
            }

            if (recordedPacket)
            {
                if ((uint32_t)g_ReplayBufferIndex < 0x4000)
                {
                    g_pReplayBufferPool[g_ReplayBufferIndex].inputBitmask = recordedPacket;
                    g_pReplayBufferPool[g_ReplayBufferIndex].timestampTicks = g_CurrentFrameTick;
                    if (g_IsDemoAttractModeActive)
                        AppendBufferToFile(G_ActiveDataFilePath, &g_pReplayBufferPool[g_ReplayBufferIndex], 8u);
                    ++g_ReplayBufferIndex;
                }
            }
        }

        break;
    }
    case 1:
    {
        if (g_pReplayBufferPool[g_ReplayBufferIndex].timestampTicks <= g_CurrentFrameTick)
        {
            pOutControlPacket = g_pReplayBufferPool[g_ReplayBufferIndex++].inputBitmask;
            if ((uint32_t)g_ReplayBufferIndex >= G_LoadedDataCount)
            {
                g_ReplaySystemMode = 0;
                if (g_GamePlayerCount != 1)
                    g_ReplaySystemMode = 2;
            }

            if ((pOutControlPacket & 0x40) != 0)
                goto done;

            nextKey = Input_GetNextKeyPress();
            if (nextKey && g_AllowReplayInterruption)
            {
                Replay_SetExitLevel();
                goto done;
            }

            if (g_ReplaySystemMode != 1)
                goto done;
            if (nextKey == 56 || nextKey == 64 || nextKey == 78 || nextKey == 1 ||
                nextKey == 88 || nextKey == 19 || nextKey == 184 || nextKey == 192 ||
                nextKey == 206 || nextKey == 129 || nextKey == 216 || nextKey == 147)
                goto replayKey;
            goto done;
        }
        else
        {
            nextKey = Input_GetNextKeyPress();
            if (nextKey && g_AllowReplayInterruption)
            {
                Replay_SetExitLevel();
                goto done;
            }

            if (g_ReplaySystemMode != 1)
                goto done;
            if (nextKey == 56 || nextKey == 64 || nextKey == 78 || nextKey == 1 ||
                nextKey == 88 || nextKey == 19 || nextKey == 184 || nextKey == 192 ||
                nextKey == 206 || nextKey == 129 || nextKey == 216 || nextKey == 147)
                goto replayKey;
            goto done;
        }
    replayKey:
        nextKey = (int32_t)((uint32_t)nextKey << 23);
        pOutControlPacket |= 0x40u;
        pOutControlPacket |= (uint32_t)nextKey;
        break;
    }
    }
done:
    return pOutControlPacket;
}

//----- (00436980) --------------------------------------------------------
void InputPacket_SetActionFlag(uint32_t action, uint32_t* pOutControlPacket)
{
    uint32_t v2; // eax
    uint32_t v3; // eax
    uint32_t v4; // eax
    uint32_t v5; // eax
    uint32_t v6; // eax
    uint32_t v7; // eax
    uint32_t v8; // eax
    uint32_t v9; // eax
    uint32_t v10; // eax

    switch (action)
    {
    case 0u:
        if (g_AxisAccumulatorY > -7)
        {
            g_AxisAccumulatorY -= 7;
            v2 = *pOutControlPacket | 1;
            *pOutControlPacket = v2;
            v2 &= 0xFFFFE1FF;
            *pOutControlPacket = v2;
            *pOutControlPacket = v2 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 1u:
        if (g_AxisAccumulatorY < 7)
        {
            g_AxisAccumulatorY += 7;
            v3 = *pOutControlPacket | 1;
            *pOutControlPacket = v3;
            v3 &= 0xFFFFE1FF;
            *pOutControlPacket = v3;
            *pOutControlPacket = v3 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 2u:
        if (g_AuxAxisStateX < 3)
        {
            g_AuxAxisStateX = 3;
            v4 = *pOutControlPacket | 2;
            *pOutControlPacket = v4;
            v4 &= 0xFFFE7FFF;
            *pOutControlPacket = v4;
            *pOutControlPacket = v4 | ((g_AuxAxisStateX & 3) << 15);
        }
        break;
    case 3u:
        if (g_AuxAxisStateZ < 3)
        {
            g_AuxAxisStateZ = 3;
            v5 = *pOutControlPacket | 0x80;
            *pOutControlPacket = v5;
            v5 &= 0xFFFF9FFF;
            *pOutControlPacket = v5;
            *pOutControlPacket = v5 | ((g_AuxAxisStateZ & 3) << 13);
        }
        break;
    case 4u:
        if (g_ButtonHeld_A != 1)
        {
            g_ButtonHeld_A = 1;
            v6 = *pOutControlPacket | 4;
            *pOutControlPacket = v6;
            *pOutControlPacket = v6 | 0x100000;
        }
        break;
    case 5u:
        if (g_ButtonHeld_B != 1)
        {
            g_ButtonHeld_B = 1;
            v7 = *pOutControlPacket | 8;
            *pOutControlPacket = v7;
            *pOutControlPacket = v7 | 0x200000;
        }
        break;
    case 6u:
        if (g_ButtonHeld_C != 1)
        {
            g_ButtonHeld_C = 1;
            *pOutControlPacket |= 0x400000u;
        }
        break;
    case 7u:
        if (g_ButtonHeld_D != 1)
        {
            g_ButtonHeld_D = 1;
            v8 = *pOutControlPacket | 0x20;
            *pOutControlPacket = v8;
            *pOutControlPacket = v8 | 0x80000;
        }
        break;
    case 8u:
        if (g_ButtonHeld_E != 1)
        {
            g_ButtonHeld_E = 1;
            v9 = *pOutControlPacket | 0x10;
            *pOutControlPacket = v9;
            *pOutControlPacket = v9 | 0x40000;
        }
        break;
    case 9u:
        if (g_ButtonHeld_F != 1)
        {
            g_ButtonHeld_F = 1;
            v10 = *pOutControlPacket | 0x100;
            *pOutControlPacket = v10;
            *pOutControlPacket = v10 | 0x20000;
        }
        break;
    default:
        return;
    }
}

//----- (00436B70) --------------------------------------------------------
void InputPacket_ClearActionFlag(uint32_t actionIndex, uint32_t* pOutControlPacket)
{
    uint32_t v2; // eax
    uint32_t v3; // eax
    uint32_t v4; // eax
    uint32_t v5; // eax
    uint32_t v6; // eax
    uint32_t v7; // eax
    uint32_t v8; // eax
    uint32_t v9; // eax
    uint32_t v10; // eax

    switch (actionIndex)
    {
    case 0u:
        if (g_AxisAccumulatorY < 7)
        {
            g_AxisAccumulatorY += 7;
            v2 = *pOutControlPacket | 1;
            *pOutControlPacket = v2;
            v2 &= 0xFFFFE1FF;
            *pOutControlPacket = v2;
            *pOutControlPacket = v2 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 1u:
        if (g_AxisAccumulatorY > -7)
        {
            g_AxisAccumulatorY -= 7;
            v3 = *pOutControlPacket | 1;
            *pOutControlPacket = v3;
            v3 &= 0xFFFFE1FF;
            *pOutControlPacket = v3;
            *pOutControlPacket = v3 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 2u:
        if (g_AuxAxisStateX > 0)
        {
            g_AuxAxisStateX = 0;
            v4 = *pOutControlPacket | 2;
            *pOutControlPacket = v4;
            v4 &= 0xFFFE7FFF;
            *pOutControlPacket = v4;
            *pOutControlPacket = v4 | ((g_AuxAxisStateX & 3) << 15);
        }
        break;
    case 3u:
        if (g_AuxAxisStateZ > 0)
        {
            g_AuxAxisStateZ = 0;
            v5 = *pOutControlPacket | 0x80;
            *pOutControlPacket = v5;
            v5 &= 0xFFFF9FFF;
            *pOutControlPacket = v5;
            *pOutControlPacket = v5 | ((g_AuxAxisStateZ & 3) << 13);
        }
        break;
    case 4u:
        if (g_ButtonHeld_A)
        {
            g_ButtonHeld_A = 0;
            v6 = *pOutControlPacket | 4;
            *pOutControlPacket = v6;
            *pOutControlPacket = v6 & 0xFFEFFFFF;
        }
        break;
    case 5u:
        if (g_ButtonHeld_B)
        {
            g_ButtonHeld_B = 0;
            v7 = *pOutControlPacket | 8;
            *pOutControlPacket = v7;
            *pOutControlPacket = v7 & 0xFFDFFFFF;
        }
        break;
    case 6u:
        if (g_ButtonHeld_C)
            g_ButtonHeld_C = 0;
        break;
    case 7u:
        if (g_ButtonHeld_D)
        {
            g_ButtonHeld_D = 0;
            v8 = *pOutControlPacket | 0x20;
            *pOutControlPacket = v8;
            *pOutControlPacket = v8 & 0xFFF7FFFF;
        }
        break;
    case 8u:
        if (g_ButtonHeld_E)
        {
            g_ButtonHeld_E = 0;
            v9 = *pOutControlPacket | 0x10;
            *pOutControlPacket = v9;
            *pOutControlPacket = v9 & 0xFFFBFFFF;
        }
        break;
    case 9u:
        if (g_ButtonHeld_F)
        {
            g_ButtonHeld_F = 0;
            v10 = *pOutControlPacket | 0x100;
            *pOutControlPacket = v10;
            *pOutControlPacket = v10 & 0xFFFDFFFF;
        }
        break;
    default:
        return;
    }
}

static __inline void Input_ApplyJoystickAxisBindingInline(uint32_t actionIndex, int32_t key, uint32_t* packet)
{
    int8_t axis;

    switch (key)
    {
    case 1001:
        axis = g_JoystickLiveX[0];
        if (g_JoystickPrevLiveAxesPacked[0] != axis && axis <= 0)
            InputPacket_ApplyAnalogAxis(actionIndex, -axis, packet);
        return;
    case 1002:
        axis = g_JoystickLiveX[0];
        if (g_JoystickPrevLiveAxesPacked[0] != axis && axis >= 0)
            break;
        return;
    case 1003:
        axis = g_JoystickLiveX[1];
        if (g_JoystickPrevLiveAxesPacked[1] != axis && axis <= 0)
            InputPacket_ApplyAnalogAxis(actionIndex, -axis, packet);
        return;
    case 1004:
        axis = g_JoystickLiveX[1];
        if (g_JoystickPrevLiveAxesPacked[1] != axis && axis >= 0)
            break;
        return;
    case 1005:
        axis = g_JoystickLiveX[2];
        if (g_JoystickPrevLiveAxesPacked[2] != axis && axis <= 0)
            InputPacket_ApplyAnalogAxis(actionIndex, -axis, packet);
        return;
    case 1006:
        axis = g_JoystickLiveX[2];
        if (g_JoystickPrevLiveAxesPacked[2] != axis && axis >= 0)
            break;
        return;
    case 1007:
        axis = g_JoystickLiveX[3];
        if (g_JoystickPrevLiveAxesPacked[3] != axis && axis <= 0)
            InputPacket_ApplyAnalogAxis(actionIndex, -axis, packet);
        return;
    case 1008:
        axis = g_JoystickLiveX[3];
        if (g_JoystickPrevLiveAxesPacked[3] != axis && axis >= 0)
            break;
        return;
    default:
        return;
    }
    InputPacket_ApplyAnalogAxis(actionIndex, axis, packet);
}

//----- (00436D60) --------------------------------------------------------
void Input_PollGamepadAndJoystick(uint32_t* pOutControlPacket)
{
    int32_t* binding;
    uint32_t actionIndex;
    int32_t key;
    int32_t buttons;

    binding = g_ActiveInputTable;
    actionIndex = 0;
    Input_UpdateJoystickAndGamepadState();
    do
    {
        key = *binding;
        if (*binding <= 1008 || key > 1040)
        {
            if (key > 1000 && key <= 1008)
            {
                Input_ApplyJoystickAxisBindingInline(actionIndex, key, pOutControlPacket);
            }
        }
        else
        {
            buttons = g_JoystickRawButtons & (1 << (key + 15));
            if ((g_JoystickPrevButtons & (1 << (key + 15))) != buttons)
            {
                if (buttons)
                    InputPacket_SetActionFlag(actionIndex, pOutControlPacket);
                else
                    InputPacket_ClearActionFlag(actionIndex, pOutControlPacket);
            }
        }
        ++binding;
        ++actionIndex;
    } while (binding < &g_ActiveInputTable[10]);
}

//----- (00436F20) --------------------------------------------------------
void InputPacket_ApplyAnalogAxis(uint32_t actionIndex, int32_t rawDeflection, uint32_t* pOutControlPacket)
{
    int32_t deflection;
    uint32_t v3; // eax
    uint32_t v4; // eax
    uint32_t v5; // eax
    uint32_t v6; // eax

    switch (actionIndex)
    {
    case 0u:
        deflection = 7 * (rawDeflection + 9) / 127;
        if (deflection + g_AxisAccumulatorY)
        {
            g_AxisAccumulatorY = -deflection;
            v3 = *pOutControlPacket | 1;
            *pOutControlPacket = v3;
            v3 &= 0xFFFFE1FF;
            *pOutControlPacket = v3;
            *pOutControlPacket = v3 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 1u:
        if (g_AxisAccumulatorY != 7 * (rawDeflection + 9) / 127)
        {
            g_AxisAccumulatorY = 7 * (rawDeflection + 9) / 127;
            v4 = *pOutControlPacket | 1;
            *pOutControlPacket = v4;
            v4 &= 0xFFFFE1FF;
            *pOutControlPacket = v4;
            *pOutControlPacket = v4 | ((g_AxisAccumulatorY & 0xF) << 9);
        }
        break;
    case 2u:
        if (g_AuxAxisStateX != (3 * rawDeflection + 63) / 127)
        {
            g_AuxAxisStateX = (3 * rawDeflection + 63) / 127;
            v5 = *pOutControlPacket | 2;
            *pOutControlPacket = v5;
            v5 &= 0xFFFE7FFF;
            *pOutControlPacket = v5;
            *pOutControlPacket = v5 | ((g_AuxAxisStateX & 3) << 15);
        }
        break;
    case 3u:
        if (g_AuxAxisStateZ != (3 * rawDeflection + 63) / 127)
        {
            g_AuxAxisStateZ = (3 * rawDeflection + 63) / 127;
            v6 = *pOutControlPacket | 0x80;
            *pOutControlPacket = v6;
            v6 &= 0xFFFF9FFF;
            *pOutControlPacket = v6;
            *pOutControlPacket = v6 | ((g_AuxAxisStateZ & 3) << 13);
        }
        break;
    case 4u:
    case 5u:
    case 6u:
    case 7u:
        if (rawDeflection)
            InputPacket_SetActionFlag(actionIndex, pOutControlPacket);
        else
            InputPacket_ClearActionFlag(actionIndex, pOutControlPacket);
        break;
    default:
        return;
    }
}
//----- (004370A0) --------------------------------------------------------
void Game_IncrementCurrentFrameTick()
{
    ++g_CurrentFrameTick;
}

//----- (004370B0) --------------------------------------------------------
bool Game_IsReplaySystemMode1()
{
    return g_ReplaySystemMode == 1;
}

