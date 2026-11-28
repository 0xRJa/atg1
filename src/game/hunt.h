#ifndef HUNT_H
#define HUNT_H

#include "compat_stdint.h"
#include "vehicle.h"

#pragma pack(push, 1)

typedef struct active_actor_slot
{
	int16_t tracker_id;
	int16_t target_node;
	int8_t ai_priority_class;
	uint8_t flag_2;
	int16_t linked_slot;
	uint8_t state_byte_1;
	uint8_t state_byte_2;
	uint8_t state_byte_3;
	uint8_t state_byte_4;
	uint32_t entity_timer_1;
	uint32_t entity_timer_2;
	int8_t ai_mode; /* signed: retail tests it with jle at 00422C4A */
	uint8_t is_slot_occupied;
	uint32_t assigned_handle;
} active_actor_slot;

#pragma pack(pop)

void Game_InitializeActiveActorTrackers();
void Vehicle_UpdateAIPathing(VehicleEntityMaster* pVehicle);
void AI_ReleaseActorTracker(int16_t trackerId);
int16_t AI_RegisterActorTracker(int16_t vehiclePoolIdx, int16_t targetNodeId, uint8_t priorityClass);

int16_t ActorTracker_RegisterVehicleDestination(int16_t vehicleHandle, uint8_t targetSectorX, uint8_t targetSectorY, uint8_t targetSectorZ);

int16_t ActorTracker_RegisterEntity_Priority10(int16_t trackerId, uint8_t a2, uint8_t a3, uint8_t a4);

#endif