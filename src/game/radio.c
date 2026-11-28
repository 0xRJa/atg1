#include "radio.h"
#include "system.h"
#include "ped.h"
#include "nav.h"
#include "player.h"
#include "vehicle.h"
#include "scriptparse.h"
#include "pursuit.h"
#include "netplayer.h"
#include "sound.h"
#include "crime.h"

PlayerVoiceAudioState g_ActiveDispatches[4];
VoiceIncidentLogEntry g_IncidentHistoryLog[4];

char g_ForceMuteDispatchAudioOverride;

//----- (004246D0) --------------------------------------------------------
void Radio_ReleaseAudioStateChannel(int16_t audioStateId)
{
    int16_t v1; // ax

    if (Pedestrian_GetFromId(g_ActiveDispatches[audioStateId].incidentSourceId)->ai_role != PED_AI_ROLE_ARRESTED)
    {
        v1 = 0;
        while (g_PursuitTrackers[v1].voiceAudioStateId != audioStateId)
        {
            if (++v1 >= 4)
                goto LABEL_7;
        }
        Traffic_ResetPlayerStreamingZone(v1);
    LABEL_7:
        g_ActiveDispatches[audioStateId].is_audio_attenuated = -1;
        g_ActiveDispatches[audioStateId].isChannelActive = -1;
        g_ActiveDispatches[audioStateId].eventSourceClass = -1;
        g_ActiveDispatches[audioStateId].associatedEntityId = -1;
        g_ActiveDispatches[audioStateId].incidentSourceId = -1;
        g_ActiveDispatches[audioStateId].targetVehicleId = -1;
        g_ActiveDispatches[audioStateId].global_cooldown = 0;
    }
}

//----- (00423580) --------------------------------------------------------
int Player_GetThreatResponseTier(int playerId)
{
    int result; // eax

    switch (Player_GetWantedLevel(playerId))
    {
    case 0:
        result = 0;
        break;
    case 1:
    case 2:
        result = 1;
        break;
    case 3:
    case 4:
        result = 2;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

static __inline void Radio_ClearScheduledAlertInline(ScheduledAlert* alert)
{
    alert->zone_id = 0;
    alert->zone_modifier_id = 0;
    alert->noun_id = -1;
    alert->timer = -1;
}

//----- (004235C0) --------------------------------------------------------
void Audio_ClearPoliceScannerQueue(int16_t playerId, int16_t alertIdx)
{
    Radio_ClearScheduledAlertInline(&g_ActiveDispatches[playerId].alerts[alertIdx]);
}

static __inline void Radio_ResetVoiceMetadataInline(PlayerVoiceAudioState* state)
{
    state->is_audio_attenuated = -1;
    state->isChannelActive = -1;
    state->vocalPhraseId = -1;
    state->incidentType = -1;
    state->eventSourceClass = -1;
    state->associatedEntityId = -1;
    state->incidentSourceId = -1;
    state->targetVehicleId = -1;
    state->incidentReportTimeout = 0;
    state->incidentTileX = 0;
    state->incidentTileY = 0;
}

//----- (00423600) --------------------------------------------------------
void Radio_InitializePlayerVoiceState()
{
    int16_t playerId;
    int16_t alertId;
    for (playerId = 0; playerId < 4; ++playerId)
    {
        Radio_ResetVoiceMetadataInline(&g_ActiveDispatches[playerId]);
        alertId = 0;
        do
        {
            int32_t currentAlert = alertId++;
            Radio_ClearScheduledAlertInline(&g_ActiveDispatches[playerId].alerts[currentAlert]);
        } while (alertId < 3);
        g_ActiveDispatches[playerId].global_cooldown = 0;
    }
}

//----- (004236B0) --------------------------------------------------------
void Radio_UpdateIncidentVoiceLinkState(
    int16_t oldClassFilter,
    int16_t matchContextId,
    int16_t newClassState,
    int16_t updateContextId)
{
    int16_t v4; // bx
    int16_t i; // dx
    int16_t v6; // di

    if (oldClassFilter == 1)
    {
        v4 = matchContextId;
        if (Pedestrian_GetFromId(matchContextId)->isPlayerControlled != 1)
            return;
        for (i = 0; i < 4; ++i)
        {
            if (g_ActiveDispatches[i].incidentSourceId == matchContextId)
                break;
        }
        if (i == 4)
            i = -1;
        v6 = updateContextId;
    }
    else
    {
        v6 = updateContextId;
        if (Pedestrian_GetFromId(updateContextId)->isPlayerControlled != 1)
            return;
        for (i = 0; i < 4; ++i)
        {
            if (g_ActiveDispatches[i].incidentSourceId == updateContextId)
                break;
        }
        if (i == 4)
            i = -1;
        v4 = matchContextId;
    }
    if (i != -1
        && g_ActiveDispatches[i].eventSourceClass == oldClassFilter
        && (oldClassFilter == 1 && g_ActiveDispatches[i].incidentSourceId == v4
            || !oldClassFilter && g_ActiveDispatches[i].targetVehicleId == v4
            || oldClassFilter == 2 && g_ActiveDispatches[i].targetTrainId == v4))
    {
        g_ActiveDispatches[i].eventSourceClass = newClassState;
        if (!newClassState)
        {
            g_ActiveDispatches[i].targetVehicleId = v6;
        }
        else
        {
            if (newClassState == 2)
                g_ActiveDispatches[i].targetTrainId = v6;
        }
    }
}

//----- (004237D0) --------------------------------------------------------
void Radio_UpdateIncidentDistanceTier(int16_t targetEntityId, int16_t voiceChannelId)
{
    int16_t WantedPointsByPedHandle; // ax
    int32_t v3; // ebx

    WantedPointsByPedHandle = Player_GetWantedPointsByPedHandle(targetEntityId);
    if (WantedPointsByPedHandle < 151)
        v3 = 0;
    else if (WantedPointsByPedHandle < 251)
        v3 = 1;
    else
    {
        v3 = 2;
        if (WantedPointsByPedHandle >= 351)
            v3 = (WantedPointsByPedHandle >= 501) + 3;
    }
    if (g_ForceMuteDispatchAudioOverride)
        v3 = 0;
    Player_SetWantedLevelByPedHandle(targetEntityId, v3);
    if (v3 > 0)
        g_ActiveDispatches[voiceChannelId].is_audio_attenuated = 1;
    switch (v3)
    {
    case 0:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 0;
        Radio_ReleaseAudioStateChannel(voiceChannelId);
        break;
    case 1:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 1;
        break;
    case 2:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 2;
        break;
    case 3:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 3;
        break;
    case 4:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 4;
        break;
    default:
        return;
    }
}

//----- (00423900) --------------------------------------------------------
void Radio_UpdateIndustrialDistrictAudioTier(int16_t targetEntityId, int16_t voiceChannelId)
{
    int16_t WantedPointsByPedHandle; // ax
    int32_t v3; // ebx

    WantedPointsByPedHandle = Player_GetWantedPointsByPedHandle(targetEntityId);
    if (WantedPointsByPedHandle < 101)
        v3 = 0;
    else if (WantedPointsByPedHandle < 201)
        v3 = 1;
    else
    {
        v3 = 2;
        if (WantedPointsByPedHandle >= 251)
            v3 = (WantedPointsByPedHandle >= 376) + 3;
    }
    if (g_ForceMuteDispatchAudioOverride)
        v3 = 0;
    Player_SetWantedLevelByPedHandle(targetEntityId, v3);
    if (v3 > 0)
        g_ActiveDispatches[voiceChannelId].is_audio_attenuated = 1;
    switch (v3)
    {
    case 0:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 0;
        Radio_ReleaseAudioStateChannel(voiceChannelId);
        break;
    case 1:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 1;
        break;
    case 2:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 2;
        break;
    case 3:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 4;
        break;
    case 4:
        g_ActiveDispatches[voiceChannelId].global_cooldown = 6;
        break;
    default:
        return;
    }
}

//----- (00423A30) --------------------------------------------------------
void Radio_UpdateFallbackDistrictAudioTier(int16_t param_1, int16_t audioStateId)
{
    int16_t WantedPointsByPedHandle; // ax
    int32_t v3; // ebx

    WantedPointsByPedHandle = Player_GetWantedPointsByPedHandle(param_1);
    if (WantedPointsByPedHandle < 101)
        v3 = 0;
    else if (WantedPointsByPedHandle < 176)
        v3 = 1;
    else
    {
        v3 = 2;
        if (WantedPointsByPedHandle >= 251)
            v3 = (WantedPointsByPedHandle >= 351) + 3;
    }
    if (g_ForceMuteDispatchAudioOverride)
        v3 = 0;
    Player_SetWantedLevelByPedHandle(param_1, v3);
    if (v3 > 0)
        g_ActiveDispatches[audioStateId].is_audio_attenuated = 1;
    switch (v3)
    {
    case 0:
        g_ActiveDispatches[audioStateId].global_cooldown = 0;
        Radio_ReleaseAudioStateChannel(audioStateId);
        break;
    case 1:
        g_ActiveDispatches[audioStateId].global_cooldown = 1;
        break;
    case 2:
        g_ActiveDispatches[audioStateId].global_cooldown = 1;
        break;
    case 3:
        g_ActiveDispatches[audioStateId].global_cooldown = 1;
        break;
    case 4:
        g_ActiveDispatches[audioStateId].global_cooldown = 1;
        break;
    default:
        return;
    }
}

//----- (00423B60) --------------------------------------------------------
void Radio_DispatchScannerEvent(
    int16_t eventClass,
    int16_t entityHandle,
    int16_t incidentCode,
    int posX,
    int posY,
    int posZ)
{
    int16_t i;
    int16_t id;
    int32_t worldY;
    PedEntityStruct* suspect;
    int32_t zoneX;
    int32_t wantedPoints;
    int16_t speed;
    uint8_t prefixId;
    int32_t zoneY;
    int16_t found;
    PedEntityStruct* ped;
    int16_t noun;
    int16_t isNew;
    int32_t worldX;
    int32_t playerIdx;
    VehicleEntityMaster* vehicle;
    int16_t timer;
    int32_t worldZ;
    int16_t k;
    uint8_t zoneId;

    ped = 0;
    worldX = 0;
    worldY = 0;
    worldZ = 0;
    playerIdx = 0;
    vehicle = 0;
    if (entityHandle < 0)
        return;

    switch (eventClass)
    {
    case 0:
        vehicle = Vehicle_GetFromId(entityHandle);
        if (vehicle->currentDriverEntityHandle <= -1)
            return;
        playerIdx = Player_FindWithPedHandle(vehicle->currentDriverEntityHandle);
        if (playerIdx == -1)
            return;
        if (vehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
            return;
        if (vehicle->model_id == 47)
            return;
        if (!posX)
        {
            worldX = vehicle->physics_state.worldX;
            worldY = vehicle->physics_state.worldY;
            worldZ = vehicle->physics_state.worldZ;
        }
        else
        {
            worldX = posX;
            worldY = posY;
            worldZ = posZ;
        }
        if (incidentCode == 2)
        {
            speed = vehicle->currentVelocitySigned;
            if (speed > -6 && speed < 12)
                return;
        }
        if (vehicle->currentDriverEntityHandle == -1)
            return;
        ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
        id = PlayerList_GetFirstId();
        while (id >= 0)
        {
            if (g_IncidentHistoryLog[id].notificationStatus == 0
                && g_IncidentHistoryLog[id].sourceEntityId == entityHandle
                && g_IncidentHistoryLog[id].incidentCode == incidentCode
                && g_IncidentHistoryLog[id].eventClass == eventClass)
            {
                g_IncidentHistoryLog[id].notificationStatus = 1;
                return;
            }
            if (g_IncidentHistoryLog[id].notificationStatus == 1
                && g_IncidentHistoryLog[id].sourceEntityId == entityHandle
                && g_IncidentHistoryLog[id].incidentCode == incidentCode
                && g_IncidentHistoryLog[id].eventClass == eventClass)
            {
                return;
            }
            id = PlayerList_GetNextId(id);
        }
        break;
    case 1:
    case 2:
        ped = Pedestrian_GetFromId(entityHandle);
        playerIdx = Player_FindWithPedHandle(entityHandle);
        if (playerIdx == -1)
            return;
        if (!posX)
        {
            worldX = ped->physics.worldX;
            worldY = ped->physics.worldY;
            worldZ = ped->physics.worldZ;
        }
        else
        {
            worldX = posX;
            worldY = posY;
            worldZ = posZ;
        }
        if (ped->isPlayerControlled != 1)
            return;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 455, eventClass);
        break;
    }

    found = -1;
    for (i = 0; i < 4; i++)
    {
        if (g_ActiveDispatches[i].incidentSourceId == ped->entity_id)
        {
            g_ActiveDispatches[i].associatedEntityId = incidentCode;
            found = i;
            break;
        }
    }
    if (found == -1)
    {
        for (i = 0; i < 4; i++)
        {
            if (g_ActiveDispatches[i].associatedEntityId == -1)
                break;
        }
    }
    if (i < 0 || i == 4)
        return;

    g_ActiveDispatches[i].associatedEntityId = incidentCode;
    g_ActiveDispatches[i].eventSourceClass = eventClass;
    g_ActiveDispatches[i].incidentType = incidentCode;
    if (eventClass == 1 || eventClass == 2)
    {
        g_ActiveDispatches[i].incidentSourceId = entityHandle;
    }
    else if (eventClass == 0)
    {
        g_ActiveDispatches[i].targetVehicleId = entityHandle;
        g_ActiveDispatches[i].incidentSourceId = ped->entity_id;
    }

    if (eventClass == 0)
    {
        if (vehicle->sim_table_index > -1)
        {
            if (Vehicle_GetFromId(vehicle->sim_table_index)->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
            {
                timer = 1;
                if (g_ActiveDispatches[i].isChannelActive == -1)
                {
                    g_ActiveDispatches[i].is_audio_attenuated = 1;
                    g_ActiveDispatches[i].isChannelActive = 0;
                    suspect = Pedestrian_GetFromId(g_ActiveDispatches[i].incidentSourceId);
                    if (!Player_GetWantedLevel(Player_FindWithPedHandle(g_ActiveDispatches[i].incidentSourceId)))
                    {
                        wantedPoints = Player_GetWantedPoints(Player_FindWithPedHandle(g_ActiveDispatches[i].incidentSourceId));
                        switch (Game_GetOverridenMissionId())
                        {
                        case 1:
                        case 2:
                            if (wantedPoints <= 151)
                            {
                                Player_SetWantedLevelByPedHandle(suspect->entity_id, 1);
                                Player_ResetWantedPointsByPedHandle(suspect->entity_id);
                                Player_AddWantedPointsByPedHandle(suspect->entity_id, 152);
                            }
                            break;
                        case 102:
                        case 103:
                            if (wantedPoints <= 101)
                            {
                                Player_SetWantedLevelByPedHandle(suspect->entity_id, 1);
                                Player_ResetWantedPointsByPedHandle(suspect->entity_id);
                                Player_AddWantedPointsByPedHandle(suspect->entity_id, 102);
                            }
                            break;
                        default:
                            if (wantedPoints <= 101)
                            {
                                Player_SetWantedLevelByPedHandle(suspect->entity_id, 1);
                                Player_ResetWantedPointsByPedHandle(suspect->entity_id);
                                Player_AddWantedPointsByPedHandle(suspect->entity_id, 102);
                            }
                            break;
                        }
                    }
                }
            }
            else
            {
                timer = 100;
                if (g_ActiveDispatches[i].isChannelActive == -1)
                {
                    g_ActiveDispatches[i].isChannelActive = 0;
                    g_ActiveDispatches[i].is_audio_attenuated = 100;
                }
            }
        }
        else
        {
            timer = 100;
            if (g_ActiveDispatches[i].isChannelActive == -1)
            {
                g_ActiveDispatches[i].isChannelActive = 0;
                g_ActiveDispatches[i].is_audio_attenuated = 100;
            }
        }
    }
    else
    {
        timer = 100;
        if (g_ActiveDispatches[i].isChannelActive == -1)
        {
            g_ActiveDispatches[i].isChannelActive = 0;
            g_ActiveDispatches[i].is_audio_attenuated = 200;
        }
    }

    switch (g_ActiveDispatches[i].associatedEntityId)
    {
    case 2:
        g_ActiveDispatches[i].incidentReportTimeout = 30;
        noun = 14;
        g_ActiveDispatches[i].incidentTileX = worldX >> 22;
        g_ActiveDispatches[i].incidentTileY = worldY >> 22;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 2);
        if (g_ActiveDispatches[i].global_cooldown < 3)
            g_ActiveDispatches[i].global_cooldown = 3;
        Player_AwardScoreEvent(playerIdx, SCORE_EVENT_18, worldX, worldY, worldZ, 1, 0);
        Player_IncrementCrimeStatistics(playerIdx, CRIME_RTA);
        break;
    case 3:
        noun = 24;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 50);
        if (g_ActiveDispatches[i].global_cooldown < 3)
            g_ActiveDispatches[i].global_cooldown = 3;
        Player_IncrementCrimeStatistics(playerIdx, CRIME_HAR);
        break;
    case 4:
        noun = 28;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 10);
        if (g_ActiveDispatches[i].global_cooldown < 3)
            g_ActiveDispatches[i].global_cooldown = 3;
        Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_DEFAULT, worldX, worldY, worldZ, 1, 0);
        Player_IncrementCrimeStatistics(playerIdx, CRIME_HIJ);
        break;
    case 5:
        switch (Vehicle_GetFromId(entityHandle)->model_id)
        {
        case 3:
        case 41:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODELS_03_29, worldX, worldY, worldZ, 1, 0);
            break;
        case 4:
        case 32:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODELS_04_20, worldX, worldY, worldZ, 1, 0);
            break;
        case 5:
        case 15:
        case 16:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODELS_05_0F_10, worldX, worldY, worldZ, 1, 0);
            break;
        case 9:
        case 11:
        case 12:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODELS_09_0B_0C, worldX, worldY, worldZ, 1, 0);
            break;
        case 35:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODEL_23, worldX, worldY, worldZ, 1, 0);
            break;
        case 42:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODEL_2A, worldX, worldY, worldZ, 1, 0);
            break;
        case 43:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_MODEL_2B, worldX, worldY, worldZ, 1, 0);
            break;
        default:
            Player_AwardScoreEvent(playerIdx, SCORE_VEHICLE_ACQUIRE_DEFAULT, worldX, worldY, worldZ, 1, 0);
            break;
        }
        noun = 28;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 15);
        if (g_ActiveDispatches[i].global_cooldown < 3)
            g_ActiveDispatches[i].global_cooldown = 3;
        Player_IncrementCrimeStatistics(playerIdx, CRIME_CAR);
        break;
    case 6:
        noun = 32;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 50);
        if (g_ActiveDispatches[i].global_cooldown < 3)
            g_ActiveDispatches[i].global_cooldown = 3;
        Player_AwardScoreEvent(playerIdx, SCORE_SCANNER_INCIDENT_06, worldX, worldY, worldZ, 1, 0);
        Player_IncrementCrimeStatistics(playerIdx, CRIME_UNKNOWN_6);
        break;
    case 7:
        noun = 34;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 1);
        if (g_ActiveDispatches[i].global_cooldown < 6)
            g_ActiveDispatches[i].global_cooldown = 6;
        Player_IncrementCrimeStatistics(playerIdx, CRIME_SHO);
        break;
    case 8:
        noun = 35;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 100);
        if (g_ActiveDispatches[i].global_cooldown < 6)
            g_ActiveDispatches[i].global_cooldown = 6;
        Player_IncrementCrimeStatistics(playerIdx, CRIME_MUR);
        break;
    case 9:
        noun = 42;
        Player_AddWantedPointsByPedHandle(ped->entity_id, 100);
        if (g_ActiveDispatches[i].global_cooldown < 6)
            g_ActiveDispatches[i].global_cooldown = 6;
        Player_IncrementCrimeStatistics(playerIdx, CRIME_BAN);
        break;
    default:
        noun = 0;
        break;
    }

    if (g_ActiveDispatches[i].eventSourceClass == 0)
    {
        vehicle = Vehicle_GetFromId(g_ActiveDispatches[i].targetVehicleId);
        zoneX = vehicle->physics_state.worldX;
        zoneY = vehicle->physics_state.worldY;
    }
    else
    {
        suspect = Pedestrian_GetFromId(g_ActiveDispatches[i].incidentSourceId);
        zoneX = suspect->physics.worldX;
        zoneY = suspect->physics.worldY;
    }
    Map_QueryZoneAttributesAtCoordinates(zoneX >> 22, zoneY >> 22, &zoneId, &prefixId);
    isNew = 1;
    for (k = 0; k < 3; k++)
    {
        if (g_ActiveDispatches[i].alerts[k].zone_id == zoneId
            && g_ActiveDispatches[i].alerts[k].zone_modifier_id == prefixId
            && g_ActiveDispatches[i].alerts[k].noun_id == noun)
        {
            isNew = 0;
            break;
        }
    }
    if (isNew == 1)
    {
        for (k = 0; k < 3; k++)
        {
            if (g_ActiveDispatches[i].alerts[k].noun_id == -1)
                break;
        }
        if (k < 3)
        {
            g_ActiveDispatches[i].alerts[k].zone_id = zoneId;
            g_ActiveDispatches[i].alerts[k].zone_modifier_id = prefixId;
            g_ActiveDispatches[i].alerts[k].noun_id = noun;
            g_ActiveDispatches[i].alerts[k].timer = timer;
        }
    }

    switch (Game_GetOverridenMissionId())
    {
    case 1:
    case 2:
        Radio_UpdateIncidentDistanceTier(g_ActiveDispatches[i].incidentSourceId, i);
        break;
    case 102:
    case 103:
        Radio_UpdateIndustrialDistrictAudioTier(g_ActiveDispatches[i].incidentSourceId, i);
        break;
    case 202:
    case 203:
        Radio_UpdateFallbackDistrictAudioTier(g_ActiveDispatches[i].incidentSourceId, i);
        break;
    default:
        Radio_UpdateFallbackDistrictAudioTier(g_ActiveDispatches[i].incidentSourceId, i);
        break;
    }
}

//----- (00424770) --------------------------------------------------------
PlayerVoiceAudioState* Radio_GetAudioState(int16_t voiceAudioStateId)
{
    if (voiceAudioStateId < 0)
        return 0;
    return &g_ActiveDispatches[voiceAudioStateId];
}

//----- (00424790) --------------------------------------------------------
int16_t Radio_FindChannelBySourceId(int16_t sourceId)
{
    int16_t result; // ax

    for (result = 0; result < 4; ++result)
    {
        if (g_ActiveDispatches[result].incidentSourceId == sourceId)
            break;
    }
    if (result == 4)
        result = -1;
    return result;
}

//----- (004247D0) --------------------------------------------------------
void Radio_ProcessScheduledAlerts()
{
    int16_t i; // bp
    int16_t v1; // di
    int v2; // ebx
    int16_t v3; // ax
    int v4; // esi
    int16_t v5; // ax

    for (i = 0; i < 4; ++i)
    {
        v1 = 0;
        v2 = 44 * i;
        do
        {
            v3 = *(int16_t*)((char*)&g_ActiveDispatches[0].alerts[v1].timer + v2);
            v4 = v2 + 6 * v1;
            if (v3 > -1)
            {
                v5 = v3 - 1;
                *(int16_t*)((char*)&g_ActiveDispatches[0].alerts[0].timer + v4) = v5;
                if (v5 == -1)
                {
                    if (!g_ForceMuteDispatchAudioOverride)
                        Audio_QueueDynamicVoiceover(
                            *(int16_t*)((char*)&g_ActiveDispatches[0].alerts[0].noun_id + v4),
                            0,
                            *(&g_ActiveDispatches[0].alerts[0].zone_modifier_id + v4),
                            *(&g_ActiveDispatches[0].alerts[0].zone_id + v4));
                    *(&g_ActiveDispatches[0].alerts[0].zone_id + v4) = 0;
                    *(&g_ActiveDispatches[0].alerts[0].zone_modifier_id + v4) = 0;
                    *(int16_t*)((char*)&g_ActiveDispatches[0].alerts[0].noun_id + v4) = -1;
                    *(int16_t*)((char*)&g_ActiveDispatches[0].alerts[0].timer + v4) = -1;
                }
            }
            ++v1;
        } while (v1 < 3);
    }
}

