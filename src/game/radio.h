#ifndef RADIO_H
#define RADIO_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct VoiceIncidentLogEntry
{
	int16_t sourceEntityId;
	int16_t eventClass;
	int16_t incidentCode;
	int32_t notificationStatus;
	int8_t padding;
} VoiceIncidentLogEntry;

typedef struct ScheduledAlert
{
	uint8_t zone_id;
	uint8_t zone_modifier_id;
	int16_t timer;
	int16_t noun_id;
} ScheduledAlert;

typedef struct PlayerVoiceAudioState
{
	int16_t associatedEntityId;
	int16_t incidentType;
	int16_t eventSourceClass;
	int16_t vocalPhraseId;
	int16_t incidentSourceId;
	int16_t targetVehicleId;
	int16_t targetTrainId;
	int16_t isChannelActive;
	int16_t is_audio_attenuated;
	struct ScheduledAlert alerts[3];
	int16_t global_cooldown;
	int16_t unk26;
	int16_t incidentReportTimeout;
	uint8_t incidentTileX;
	uint8_t incidentTileY;
} PlayerVoiceAudioState;

#pragma pack(pop)

extern char g_ForceMuteDispatchAudioOverride;
extern VoiceIncidentLogEntry g_IncidentHistoryLog[4];

void Radio_UpdateFallbackDistrictAudioTier(int16_t param_1, int16_t audioStateId);
void Radio_ReleaseAudioStateChannel(int16_t audioStateId);
int32_t Player_GetThreatResponseTier(int32_t playerId);
void Audio_ClearPoliceScannerQueue(int16_t playerId, int16_t alertIdx);
void Radio_InitializePlayerVoiceState();
PlayerVoiceAudioState* Radio_GetAudioState(int16_t voiceAudioStateId);
int16_t Radio_FindChannelBySourceId(int16_t sourceId);
void Radio_ProcessScheduledAlerts();
void Radio_UpdateIncidentDistanceTier(int16_t targetEntityId, int16_t voiceChannelId);
void Radio_UpdateIndustrialDistrictAudioTier(int16_t targetEntityId, int16_t voiceChannelId);
void Radio_UpdateIncidentVoiceLinkState(
	int16_t oldClassFilter,
	int16_t matchContextId,
	int16_t newClassState,
	int16_t updateContextId);
void Radio_DispatchScannerEvent(
	int16_t eventClass,
	int16_t entityHandle,
	int16_t incidentCode,
	int32_t posX,
	int32_t posY,
	int32_t posZ);

#endif