#ifndef PURSUIT_H
#define PURSUIT_H

#include "compat_stdint.h"
#include "traffic.h"

#pragma pack(push, 1)

/* One open police call. Four of these exist. target_vehicle_handle is the
   car the call is assigned to (-1 if the slot is idle). squad_members holds
   up to ten spawned unit handles; squad_members[0] set means the squad is
   live. center_* is where the call was raised. This is the dispatch roster,
   not line of sight and not a cop who got out on foot. */
typedef struct PursuitSquadGroup
{
	int16_t global_obj_idx;
	int16_t center_x;
	int16_t center_y;
	int16_t center_z;
	int16_t target_vehicle_handle;
	int16_t squad_members[10];
	int16_t tracking_status;
	uint8_t field7_0x20;
	uint8_t field8_0x21;
	uint8_t field9_0x22;
	uint8_t field10_0x23;
} PursuitSquadGroup;

#pragma pack(pop)


void Pursuit_EvaluateCrimeNodeDispatch(int16_t objectInstanceId);
int16_t Pursuit_IsVehicleTargetedByActiveSquad(int16_t vehicleId);
void PursuitGroups_RemoveVehicleId(int16_t vehicleId);
void Squad_RegistryReset();
void Traffic_UpdateVehicleNavigation_AI9(VehicleEntityMaster* param_1);
void Pursuit_UnregisterTargetSegment(RoadSegment* param_1);

extern VehicleEntityMaster* g_pActivePursuitTargetVehicle;

#endif
