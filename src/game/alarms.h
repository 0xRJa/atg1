#ifndef ALARMS_H
#define ALARMS_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct AlarmNode AlarmNode;

typedef struct AlarmEvent
{
	int32_t alarmType;
	int32_t userData;
} AlarmEvent;

typedef struct AlarmNode
{
	int32_t trigerTime;
	AlarmEvent event;
	struct AlarmNode* pNext;
	struct AlarmNode* pPrev;
} AlarmNode;

#pragma pack(pop)

void Alarm_Register(int32_t tickDelay, int32_t alarmType, int32_t userData);
void Alarm_ScheduleEvent(int32_t tickDelay, int32_t eventUserData);
void Engine_RouteCallback(uint32_t eventType, int32_t command);
void Alarm_DispatchActiveFrameAlarms();
void Alarm_InitializeSubsystem();

#endif
