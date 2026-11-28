#ifndef INPUTCALIB_H
#define INPUTCALIB_H

#include "compat_stdint.h"

typedef struct AxisCalibration
{
	int32_t negMaxRange;
	int32_t negDeadzone;
	int32_t centerOffset;
	int32_t posDeadzone;
	int32_t posMaxRange;
	int32_t isActive;
} AxisCalibration;

void Input_CalibrateJoystick(void);
void Input_SetActionState(int32_t actionId);
void Input_SetModifierBitmask(uint8_t modifierMask);
void Input_ResetSubsystemBuffers();
void Input_UpdateJoystickAndGamepadState();

#endif