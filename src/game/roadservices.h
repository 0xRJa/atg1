#ifndef ROADSERVICES_H
#define ROADSERVICES_H

#include "traffic.h"

void RoadNetwork_InjectHazardTrigger(LevelTrigger* param_1);
void Traffic_UnregisterAmbientSegment(RoadSegment* param_1);
int16_t Traffic_UpdateScheduledServiceRouteAI(RoadSegment* param_1);

#endif
