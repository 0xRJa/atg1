#ifndef ATG_CAMPAIGN_DRIVEBY_H
#define ATG_CAMPAIGN_DRIVEBY_H
#include "compat_stdint.h"
void Campaign_SetPlayerDriveBy(bool enabled);
void Campaign_SetVehicleDriveBy(int16_t vehicleId, bool enabled);
void Campaign_ResetVehicleDriveBy(int16_t vehicleId);
void Campaign_ResetDriveBy(void);
void Campaign_SetDriveByFireHeld(int32_t playerId, bool pressed);
/* One call per simulation tick, including ticks with no input packet. */
void Campaign_ProcessDriveBy(int32_t playerId);
#endif
