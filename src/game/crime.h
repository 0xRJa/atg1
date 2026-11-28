#ifndef CRIME_H
#define CRIME_H

#include "compat_stdint.h"

#pragma pack(push, 1)

/* One player's live car chase. is_pursuit_active is -1 when idle.
   tracked_road_segments are the cop cars currently driving the route,
   voiceAudioStateId is their radio channel, and focalSegmentId is the
   closest of those cars. Roadblocks and spikes are flags for this chase.
   Separate from the four dispatch slots in g_ActivePursuitGroups. */
typedef struct PlayerTrafficTracker
{
	int16_t player_id;
	int16_t is_pursuit_active;
	int16_t focalSegmentId;
	int16_t lostSightTimer;
	uint8_t field4_0x8;
	uint8_t field5_0x9;
	int16_t voiceAudioStateId;
	int16_t tracked_road_segments[20];
	uint8_t isFiringOnVehicle;
	uint8_t spike_strips_enabled;
	uint8_t roadblocks_enabled;
	int8_t active_segment_count;
	uint8_t field12_0x38;
	uint8_t force_maximum_escalation;
} PlayerTrafficTracker;

#pragma pack(pop)

extern PlayerTrafficTracker g_PursuitTrackers[4];

void Traffic_InitializePlayerTrackers();

void Traffic_ResetPlayerStreamingZone(int16_t trafficTrackerId);

void Pursuit_TickAllPlayerTrackers();

void Audio_ProcessEntitySoundTriggers();


#endif

