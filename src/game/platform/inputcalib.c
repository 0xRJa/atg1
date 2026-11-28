#include "inputcalib.h"
#include "../input.h"
#include <Windows.h>
#include <string.h>

#pragma comment(lib, "winmm.lib")

int g_CalibratedAxesMask;
int g_JoystickEnabled;
int16_t g_RawAxisValues[4];
uint8_t g_InputModifierBitmask;

uint8_t g_AxisMapIndices[4] = { 1u, 2u, 4u, 8u };
int g_JoystickAxisZ_Present = 0;
int g_JoystickAxisR_Present = 0;
int g_JoystickAxisU_Present = 0;
int g_JoystickAxisV_Present = 0;

AxisCalibration g_JoystickCalibrationTable[4];

//----- (00488C50) --------------------------------------------------------
void Input_SetActionState(int32_t actionId)
{
    g_JoystickEnabled = 1;
    g_JoystickCalibrationTable[actionId].isActive = 1;
}

//----- (00488C70) --------------------------------------------------------
void Input_SetModifierBitmask(uint8_t modifierMask)
{
    g_InputModifierBitmask |= modifierMask;
}

//----- (00488F80) --------------------------------------------------------
void Input_RegisterSixthAxisFallback(int axisIndex, int minRawValue, int centerRawValue, int maxRawValue)
{
    g_JoystickCalibrationTable[axisIndex].centerOffset = centerRawValue;
    g_JoystickCalibrationTable[axisIndex].negMaxRange = minRawValue - centerRawValue;
    g_JoystickCalibrationTable[axisIndex].posMaxRange = maxRawValue - g_JoystickCalibrationTable[axisIndex].centerOffset;
    g_JoystickCalibrationTable[axisIndex].negDeadzone = g_JoystickCalibrationTable[axisIndex].negMaxRange / 10;
    g_JoystickCalibrationTable[axisIndex].posDeadzone = g_JoystickCalibrationTable[axisIndex].posMaxRange / 10;

    g_CalibratedAxesMask |= g_AxisMapIndices[axisIndex];
}

//----- (00488C90) --------------------------------------------------------
void Input_CalibrateJoystick(void)
{
    int i;
    JOYCAPSA pjc;

    /* Loop clearing isActive for the 4 table slots */
    for (i = 0; i < 4; ++i)
    {
        g_JoystickCalibrationTable[i].isActive = 0;
    }

    g_InputModifierBitmask = 0;
    g_JoystickEnabled = 0;

    if (joyGetDevCapsA(JOYSTICKID1, &pjc, sizeof(JOYCAPSA)) == JOYERR_NOERROR)
    {
        /* --- X Axis (Index 0) --- */
        g_JoystickCalibrationTable[0].centerOffset = ((pjc.wXmax + pjc.wXmin) >> 9) - 128;
        g_JoystickCalibrationTable[0].negMaxRange = (pjc.wXmin >> 8) - ((pjc.wXmax + pjc.wXmin) >> 9);
        g_JoystickCalibrationTable[0].posMaxRange = (pjc.wXmax >> 8) - ((pjc.wXmax + pjc.wXmin) >> 9);
        g_JoystickCalibrationTable[0].negDeadzone = g_JoystickCalibrationTable[0].negMaxRange / 10;
        g_JoystickCalibrationTable[0].posDeadzone = g_JoystickCalibrationTable[0].posMaxRange / 10;

        /* --- Y Axis (Index 1) --- */
        g_JoystickCalibrationTable[1].centerOffset = ((pjc.wYmax + pjc.wYmin) >> 9) - 128;
        g_JoystickCalibrationTable[1].negMaxRange = (pjc.wYmin >> 8) - ((pjc.wYmax + pjc.wYmin) >> 9);
        g_JoystickCalibrationTable[1].posMaxRange = (pjc.wYmax >> 8) - ((pjc.wYmax + pjc.wYmin) >> 9);
        g_JoystickCalibrationTable[1].negDeadzone = g_JoystickCalibrationTable[1].negMaxRange / 10;
        g_JoystickCalibrationTable[1].posDeadzone = g_JoystickCalibrationTable[1].posMaxRange / 10;

        g_CalibratedAxesMask = g_AxisMapIndices[0] | g_AxisMapIndices[1];

        /* --- Z Axis (Index 2) --- */
        if (pjc.wCaps & JOYCAPS_HASZ)
        {
            g_JoystickAxisZ_Present = 1;
            g_JoystickCalibrationTable[2].centerOffset = ((pjc.wZmax + pjc.wZmin) >> 9) - 128;
            g_JoystickCalibrationTable[2].negMaxRange = (pjc.wZmin >> 8) - ((pjc.wZmax + pjc.wZmin) >> 9);
            g_JoystickCalibrationTable[2].posMaxRange = (pjc.wZmax >> 8) - ((pjc.wZmax + pjc.wZmin) >> 9);
            g_JoystickCalibrationTable[2].negDeadzone = g_JoystickCalibrationTable[2].negMaxRange / 10;
            g_JoystickCalibrationTable[2].posDeadzone = g_JoystickCalibrationTable[2].posMaxRange / 10;

            g_CalibratedAxesMask |= g_AxisMapIndices[2];
        }

        /* --- R Axis (Index 3) --- */
        if (pjc.wCaps & JOYCAPS_HASR)
        {
            g_JoystickAxisR_Present = 1;
            g_JoystickCalibrationTable[3].centerOffset = ((pjc.wRmax + pjc.wRmin) >> 9) - 128;
            g_JoystickCalibrationTable[3].negMaxRange = (pjc.wRmin >> 8) - ((pjc.wRmax + pjc.wRmin) >> 9);
            g_JoystickCalibrationTable[3].posMaxRange = (pjc.wRmax >> 8) - ((pjc.wRmax + pjc.wRmin) >> 9);
            g_JoystickCalibrationTable[3].negDeadzone = g_JoystickCalibrationTable[3].negMaxRange / 10;
            g_JoystickCalibrationTable[3].posDeadzone = g_JoystickCalibrationTable[3].posMaxRange / 10;

            g_CalibratedAxesMask |= g_AxisMapIndices[3];
        }

        /* --- U Axis (Out-of-bounds write to index 4) --- */
        if (pjc.wCaps & JOYCAPS_HASU)
        {
            g_JoystickAxisU_Present = 1;

            /* Original devs wrote index 4 directly, overflowing into memory */
            g_JoystickCalibrationTable[4].centerOffset = ((pjc.wUmax + pjc.wUmin) >> 9) - 128;
            g_JoystickCalibrationTable[4].negMaxRange = (pjc.wUmin >> 8) - ((pjc.wUmax + pjc.wUmin) >> 9);
            g_JoystickCalibrationTable[4].posMaxRange = (pjc.wUmax >> 8) - ((pjc.wUmax + pjc.wUmin) >> 9);
            g_JoystickCalibrationTable[4].negDeadzone = g_JoystickCalibrationTable[4].negMaxRange / 10;
            g_JoystickCalibrationTable[4].posDeadzone = g_JoystickCalibrationTable[4].posMaxRange / 10;

            g_CalibratedAxesMask |= g_JoystickAxisZ_Present;
        }

        /* --- V Axis --- */
        if (pjc.wCaps & JOYCAPS_HASV)
        {
            g_JoystickAxisV_Present = 1;
            Input_RegisterSixthAxisFallback(
                5,
                (pjc.wVmin >> 8) - 128,
                ((pjc.wVmax + pjc.wVmin) >> 9) - 128,
                (pjc.wVmax >> 8) - 128);
        }
    }
}

//----- (00489010) --------------------------------------------------------
void Input_ResetSubsystemBuffers()
{
    memset(g_JoystickPrevLiveAxesPacked, 0, sizeof(g_JoystickPrevLiveAxesPacked));
    memset(g_JoystickLiveX, 0, sizeof(g_JoystickLiveX));
    g_JoystickRawButtons = 0;
    g_JoystickPrevButtons = 0;
}

//----- (00489030) --------------------------------------------------------
void Input_UpdateJoystickAndGamepadState()
{
    int32_t v0; // edi
    AxisCalibration* i; // esi
    int16_t v2; // ax
    int32_t posMaxRange; // ebx
    int32_t v4; // eax
    JOYINFOEX pji; // [esp+Ch] [ebp-34h] BYREF

    memcpy(g_JoystickPrevLiveAxesPacked, g_JoystickLiveX, sizeof(g_JoystickPrevLiveAxesPacked));
    g_JoystickPrevButtons = g_JoystickRawButtons;
    pji.dwSize = 52;                              // TODO: sizeof(JOYINFOEX)
    pji.dwFlags = 143;                            // JOY_RETURNX | JOY_RETURNY | JOY_RETURNZ | JOY_RETURNR | JOY_RETURNBUTTONS
    if (!joyGetPosEx(0, &pji))
    {
        g_RawAxisValues[g_AxisMapIndices[0]] = (pji.dwXpos >> 8) - 128;
        g_RawAxisValues[g_AxisMapIndices[1]] = (pji.dwYpos >> 8) - 128;
        if (g_JoystickAxisZ_Present)
            g_RawAxisValues[g_AxisMapIndices[2]] = (pji.dwZpos >> 8) - 128;
        if (g_JoystickAxisR_Present)
            g_RawAxisValues[g_AxisMapIndices[3]] = (pji.dwZpos >> 8) - 128;
        g_JoystickRawButtons = pji.dwButtons;
    }
    if (g_JoystickEnabled)
    {
        v0 = 0;
        for (i = g_JoystickCalibrationTable; i < (AxisCalibration*)&g_JoystickPrevButtons; ++i)// TODO: iterates g_JoystickCalibrationTable until end
        {
            if (i->isActive)
            {
                v2 = g_RawAxisValues[g_AxisMapIndices[v0]] - LOWORD(i->centerOffset);
                if (v2 > 0)
                {
                    posMaxRange = i->posMaxRange;
                    if (posMaxRange > v2)
                    {
                        if (i->posDeadzone < v2)
                        {
                            v4 = 127 * v2;
                            goto LABEL_21;
                        }
                        g_JoystickLiveX[v0] = 0;
                    }
                    else
                    {
                        g_JoystickLiveX[v0] = 127;
                    }
                }
                else
                {
                    posMaxRange = i->negMaxRange;
                    if (i->negMaxRange < v2)
                    {
                        if (i->negDeadzone > v2)
                        {
                            v4 = -127 * v2;
                        LABEL_21:
                            g_JoystickLiveX[v0] = v4 / posMaxRange;
                            goto LABEL_22;
                        }
                        g_JoystickLiveX[v0] = 0;
                    }
                    else
                    {
                        g_JoystickLiveX[v0] = -127;
                    }
                }
            }
        LABEL_22:
            ++v0;
        }
    }
}
