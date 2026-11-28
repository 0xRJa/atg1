#include "crime.h"
/* MSVC 4.2 TU state: time.h makes Audio_ProcessEntitySoundTriggers byte-exact
   without changing any previously exact function in this unit. */
#include <time.h>
#include "vehicle.h"
#include "radio.h"
#include "ped.h"
#include "traffic.h"
#include "road.h"
#include "scriptparse.h"
#include "player.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Traffic_ResetPlayerStreamingZone */
#include "vehiclehit.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#endif

/* One chase record per player. See PlayerTrafficTracker. */
PlayerTrafficTracker g_PursuitTrackers[4];

//----- (0040C530) --------------------------------------------------------
void Traffic_InitializePlayerTrackers()
{
    int16_t player;
    int16_t segment;

    for (player = 0; player < 4; ++player)
    {
        g_PursuitTrackers[player].player_id = player;
        g_PursuitTrackers[player].is_pursuit_active = -1;
        g_PursuitTrackers[player].focalSegmentId = -1;
        g_PursuitTrackers[player].voiceAudioStateId = -1;
        g_PursuitTrackers[player].isFiringOnVehicle = 0;
        g_PursuitTrackers[player].lostSightTimer = 0;
        g_PursuitTrackers[player].field12_0x38 = 0;
        g_PursuitTrackers[player].active_segment_count = 0;
        for (segment = 0; segment < 20; ++segment)
            g_PursuitTrackers[player].tracked_road_segments[segment] = -1;
    }
}

//----- (0040C5C0) --------------------------------------------------------
void Traffic_ResetPlayerStreamingZone(int16_t trafficTrackerId)
{
    int16_t i;
    VehicleEntityMaster* v4;
    RoadSegment* roadSegment;
    int16_t v6;
    int16_t j;
    int16_t* v9;
    RoadSegment* v10;

    i = 0;
    while (i < g_ActiveJunctionCount)
    {
        int16_t* pJunctionId = &g_ActiveJunctionsList[i];
        int16_t junctionIndex = *pJunctionId;
        int16_t connectedLane = g_TrafficJunctions[junctionIndex].connected_lanes[0];

        if (connectedLane == -1)
        {
            g_TrafficJunctions[junctionIndex].junctionDespawnTimer = 0;
        }
        else
        {
            v4 = Vehicle_GetFromId(connectedLane);
            if (v4)
            {
                roadSegment = Game_GetRoadSegment(v4->road_segment_id);
                if (roadSegment)
                {
                    if (roadSegment->associatedPursuitTrackerId == trafficTrackerId)
                        g_TrafficJunctions[*pJunctionId].junctionDespawnTimer = 0;
                }
            }
        }
        ++i;
    }

    g_PursuitTrackers[trafficTrackerId].is_pursuit_active = -1;
    g_PursuitTrackers[trafficTrackerId].focalSegmentId = -1;
    g_PursuitTrackers[trafficTrackerId].voiceAudioStateId = -1;

    v6 = 0;
    g_PursuitTrackers[trafficTrackerId].lostSightTimer = v6;
    g_PursuitTrackers[trafficTrackerId].isFiringOnVehicle = v6;
    g_PursuitTrackers[trafficTrackerId].force_maximum_escalation = v6;
    g_PursuitTrackers[trafficTrackerId].field12_0x38 = v6;

    do
    {
        Audio_ClearPoliceScannerQueue(trafficTrackerId, v6);
        v6++;
    } while (v6 < 3);

    for (j = 0; j < g_PursuitTrackers[trafficTrackerId].active_segment_count; ++j)
    {
        v9 = &g_PursuitTrackers[trafficTrackerId].tracked_road_segments[j];
        v10 = Game_GetRoadSegment(*v9);
        if (v10)
        {
            if (v10->is_occupant_transitioning)
            {
                v10->pOccupyingVehicle->is_law_enforcement_lockable = 0;
                v10->scriptAiMode = AI_MODE_REBOARD_REQUEST;
                v10->previousScriptAiMode = 4;
            }
            else
            {
                v10->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            }
            v10->tile.x = 0;
            v10->tile.y = 0;
            v10->tile.z = 0;
            v10->evadeState = 0;
            *v9 = -1;
        }
    }

    g_PursuitTrackers[trafficTrackerId].active_segment_count = 0;
}

//----- (0040C740) -------------------------------------------------------- 100%
void Pursuit_TickAllPlayerTrackers()
{
    char i; // bl
    int16_t voiceAudioStateId; // ax
    PlayerVoiceAudioState* AudioState; // eax
    int WantedLevelByPedHandle; // eax
    int16_t FarthestChasingUnit; // ax
    RoadSegment* roadSegment; // eax

#ifdef ATG_ENHANCEMENTS
    GameMode_TickPickups();
    GameMode_TickWanted();
#endif
    for (i = 0; i < 4; ++i)
    {
        if (g_PursuitTrackers[i].is_pursuit_active <= 0)
            continue;
        voiceAudioStateId = g_PursuitTrackers[i].voiceAudioStateId;
        if (voiceAudioStateId <= -1)
            continue;
        AudioState = Radio_GetAudioState(voiceAudioStateId);

        if (!AudioState)
            return;
        if (Pedestrian_GetFromId(AudioState->incidentSourceId)->ai_role == PED_AI_ROLE_ARRESTED)
            continue;
        switch (Game_GetOverridenMissionId())
        {
        case 1:
        case 2:
            Radio_UpdateIncidentDistanceTier(AudioState->incidentSourceId, g_PursuitTrackers[i].voiceAudioStateId);
            break;
        case 102:
        case 103:
            Radio_UpdateIndustrialDistrictAudioTier(AudioState->incidentSourceId, g_PursuitTrackers[i].voiceAudioStateId);
            break;
        case 202:
        case 203:
            Radio_UpdateFallbackDistrictAudioTier(AudioState->incidentSourceId, g_PursuitTrackers[i].voiceAudioStateId);
            break;
        default:
            Radio_UpdateFallbackDistrictAudioTier(AudioState->incidentSourceId, g_PursuitTrackers[i].voiceAudioStateId);
            break;
        }
        if (g_PursuitTrackers[i].is_pursuit_active <= 0 || g_PursuitTrackers[i].voiceAudioStateId <= -1)
            continue;
        g_PursuitTrackers[i].focalSegmentId = Pursuit_FindClosestChasingUnit(g_PursuitTrackers[i].player_id);
        WantedLevelByPedHandle = Player_GetWantedLevelByPedHandle(AudioState->incidentSourceId);
        if (g_PursuitTrackers[i].force_maximum_escalation == 1)
            WantedLevelByPedHandle = 4;
        switch (WantedLevelByPedHandle)
        {
        case 0:
        case 1:
        case 2:
            g_PursuitTrackers[i].roadblocks_enabled = 0;
            g_PursuitTrackers[i].spike_strips_enabled = 0;
            break;
        case 3:
            g_PursuitTrackers[i].roadblocks_enabled = 1;
            g_PursuitTrackers[i].spike_strips_enabled = 0;
            break;
        case 4:
            g_PursuitTrackers[i].roadblocks_enabled = 1;
            g_PursuitTrackers[i].spike_strips_enabled = 1;
            break;
        default:
            break;
        }
        FarthestChasingUnit = Pursuit_FindFarthestChasingUnit(i);
        if (FarthestChasingUnit == -1)
            break;
        if (g_PursuitTrackers[i].active_segment_count > AudioState->global_cooldown)
        {
            roadSegment = Game_GetRoadSegment(FarthestChasingUnit);

            if (roadSegment)
            {
                TrafficTracker_RemoveRoadSegment(roadSegment);
                Traffic_CheckBoardingVisibilityShortCircuit(roadSegment);
            }
        }
    }
}

//----- (0040C9D0) --------------------------------------------------------
void Audio_ProcessEntitySoundTriggers()
{
    int16_t segment;
    PedEntityStruct* ped;
    VehicleEntityMaster* vehicle;
    PlayerVoiceAudioState* state;
    int16_t i;
    int16_t tracker;
    int16_t units;
    int16_t queueIndex;

    segment = -1;
    vehicle = 0;
    ped = 0;
    state = Radio_GetAudioState(0);
    if (state == 0 || state->associatedEntityId == 0 || state->isChannelActive != 0)
        return;
    if (--state->is_audio_attenuated > 0)
        return;
    tracker = -1;
    for (i = 0; i < 4; i++)
    {
        if (g_PursuitTrackers[i].is_pursuit_active <= 0)
        {
            tracker = i;
            break;
        }
    }
    if (tracker < 0)
        return;
    units = state->global_cooldown;
    switch (state->eventSourceClass)
    {
    case 0:
    case 1:
        if (g_PursuitTrackers[tracker].is_pursuit_active >= 0)
            return;
        g_PursuitTrackers[tracker].is_pursuit_active = 1;
        g_PursuitTrackers[tracker].voiceAudioStateId = 0;
        g_PursuitTrackers[tracker].force_maximum_escalation = 1;
        if (g_ActiveNetworkPlayerCount <= 1)
            g_PursuitTrackers[tracker].force_maximum_escalation = 0;
        for (i = 0; i < units; i++)
        {
            {
                if (state->eventSourceClass == 0)
                {
                    vehicle = Vehicle_GetFromId(state->targetVehicleId);
                    segment = Mission_FindNearestActiveVehicle(vehicle->physics_state.worldX, vehicle->physics_state.worldY);
                }
                else if (state->eventSourceClass == 1)
                {
                    ped = Pedestrian_GetFromId(state->incidentSourceId);
                    segment = Mission_FindNearestActiveVehicle(ped->physics.worldX, ped->physics.worldY);
                }
                if (segment > -1)
                {
                    g_RoadSegments[segment].scriptAiMode = AI_MODE_IDLE_NOOP_199;
                    g_RoadSegments[segment].associatedPursuitTrackerId = tracker;
                }
                queueIndex = g_PoliceSpawnQueueCount;
                g_PoliceSpawnQueue[queueIndex].status = 1;
                g_PoliceSpawnQueue[queueIndex].spawnSegmentId = segment;
                if (state->eventSourceClass == 0)
                {
                    g_PoliceSpawnQueue[queueIndex].pTargetEntry.pVehicle = vehicle;
                    g_PoliceSpawnQueue[queueIndex].targetType = 0;
                }
                else if (state->eventSourceClass == 1)
                {
                    g_PoliceSpawnQueue[queueIndex].pTargetEntry.pVehicle = (struct VehicleEntityMaster*)ped;
                    g_PoliceSpawnQueue[queueIndex].targetType = 1;
                }
                g_PoliceSpawnQueueCount++;
                g_PoliceSpawnQueue[queueIndex].assignedTrackerId = tracker;
            }
        }
        state->isChannelActive = 1;
        break;
    case 2:
        state->isChannelActive = 1;
        break;
    }
}