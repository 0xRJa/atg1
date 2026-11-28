#ifndef GARBAGE_H
#define GARBAGE_H

#include "vehicle.h"

void Garbage_QueueCleanupEvent(int16_t vehicleEntityId, VehicleEntityMaster* param_2);

int16_t Vehicle_TryGarbageCollect(LevelTrigger* param_1);

#endif
