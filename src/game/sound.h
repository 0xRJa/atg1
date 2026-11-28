#ifndef SOUND_H
#define SOUND_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct AudioEvent
{
	int16_t entityHandle;
	int32_t sampleId;
	int32_t playback_rate;
	int32_t distance;
	uint32_t volume;
	int32_t pan;
	uint8_t isMatched;
	uint8_t pitchSlewMode;
} AudioEvent;

typedef struct WorldAudioEmitter
{
	int32_t worldX;
	int32_t worldY;
	int32_t emitterId;
	uint8_t isActive;
} WorldAudioEmitter;

#pragma pack(pop)

extern int32_t g_PlaysAudioSamples;
extern char g_bAudioSubsystemBooted;
extern char G_IsAudioStreamingActive;
extern int32_t g_bUseCdAudio;

extern int32_t g_PlaysAudioSamples;
extern char g_bAudioSubsystemBooted;
extern char G_IsAudioStreamingActive;
extern char g_IsSfxEnabled;

void Audio_ProcessSimulation();
void Audio_ResetAndLoadLevelBuffers(int32_t worldStyleNumber);
void Audio_SuspendGameplayAudio();
void Audio_ResumeGameplayAudio();
void Audio_BeginPlayCutsceneAudio(uint8_t cutsceneId);
void Audio_PlaySpatialWorldSFX(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t sampleId);
void Audio_PlayPedestrianPanicVocal(int32_t worldX, int32_t worldY, int32_t worldZ);
void Player_PerformFartOrBurp(int32_t playerId);
void Audio_SetRedbookDeviceReady(char bReady);
bool Audio_ValidateGameCD();
void Audio_PlaySpatialWorldSFX_IfInitialized(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t sampleId);
void Audio_PlayRandomRadioStatic();
void Audio_RegisterFireAudioEmitter(uint8_t slotIndex, int32_t worldX, int32_t worldY, int32_t emitterId);
void Audio_FreeFireAudioEmitter(uint8_t slotIndex);
void Audio_SetSfxEnabled(uint8_t isSfxEnabled);
void Audio_PlaySpatialWorldSFXWithoutZ(int32_t worldX, int32_t worldY, int32_t sampleId);
void Audio_PlaySpatialSFX(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t sfxId);
void Audio_SetDefaultAmbientVolumes(int32_t vocalId);
void Audio_UpdateAmbientCitySounds();
void Audio_TriggerStaticPagerBeeping();
void Audio_RegisterAmbientEmitter(uint8_t sampleIdx, int32_t worldX, int32_t worldY, int32_t emitterId);
void Audio_UnregisterAmbientEmitter(uint8_t slotIdx);
void Audio_PlayProceduralTextChatterIfBooted(char* textString);
void Audio_SetMuteSystemFlagFalse();
void Audio_SetMuteSystemFlagTrue();
void Audio_ConditionalPlaySoundEffect(int32_t sfxId);
void Audio_SetMusicEnabled(char isMusicEnabled);
void Audio_ResumeSFX();
void Audio_SuspendSFX();
void Audio_Gameplay_Bridge();
void Audio_SetMusicVolumeFromPlayerSettings(uint8_t param_1);
void Audio_SetSfxVolumeFromPlayerSettings(uint8_t userVolumeIndex);
void Audio_PlayLocalizedAmbientSfx(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t baseSfxId, int16_t variationSeed);
void Audio_ProcessAmbientWorldSound(int32_t worldX, int32_t worldY, int32_t worldZ);
void Audio_PlayPedestrianTrafficReactionVocal(int32_t worldX, int32_t worldY, int32_t worldZ);
void Audio_QueueDynamicVoiceover(uint8_t nounId, int32_t actionId, uint8_t modifierId, uint8_t numberId);

void Audio_CloseCutsceneStream_Wrapped();
int32_t Audio_GetCutsceneSyncPosition_Wrapped();
void Audio_CDAndStreamingPoll();

void Audio_BootSubsystem();

void Audio_InitializeGameplay();

void Audio_ShutdownCurrent();

void Audio_StartLevelPlaySound(char playRecordScratch);

#endif