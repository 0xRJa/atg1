#ifndef SCRIPTAI_H
#define SCRIPTAI_H

#include "traffic.h"

void Script_InitializeActionGroups();
int16_t Script_InitializeEscortVehicle(int16_t vehicleId, int32_t worldX, int32_t worldY, int32_t worldZ);
int16_t Script_InitializeConvoyFollowerVehicle(int16_t followerVehicleId, int16_t leaderVehicleId);
int16_t RoadSegment_UpdateScriptAIState(RoadSegment* pSeg);

#endif
