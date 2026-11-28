#ifndef VEHICLEAI_H
#define VEHICLEAI_H

#include "compat_stdint.h"
#include "vehicle.h"

int16_t Traffic_GetRoadDirectionFromAngle(int16_t angle);
void Traffic_BatchAllocateEntities(int16_t maxTraffic);
void Traffic_InitializePool();
void Traffic_Director_ProcessSpawning(int32_t playerId, int32_t currentTrafficDensity);
void Vehicle_ProcessSteeringLookahead(VehicleEntityMaster* param_1);
void Vehicle_UpdatePhysicsVelocity(VehicleEntityMaster* a1);

void Traffic_ManageJunctionFlow(VehicleEntityMaster* pVehicle);

#endif