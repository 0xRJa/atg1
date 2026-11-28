#ifndef AUDIO_H
#define AUDIO_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct SoundHeader
{
	uint32_t sampleOffset;
	uint32_t sampleLength;
	uint32_t defaultRateHz;
} SoundHeader;

#pragma pack(pop)

extern void* g_DigitalDriverHandle;
extern char g_IsAudioSystemReady;
extern void* g_CutsceneActiveAudioStream;

//extern int g_AudioTimerTickCounter;

void Audio_DestroyStreamBuffer();
void Audio_MasterInitializeSystem();
void Audio_MSS_ReleaseAll();
void Audio_InitStreamingMixer(void);
void Audio_MuteAllSfxChannels();
void Audio_RestoreAllSfxVolumes();
void Audio_PlayCutsceneAudioTrack(uint8_t cutsceneId);
void Audio_SetCutsceneSystemVolume(uint8_t volume);
void Audio_EndHSampleCityAmbient();
void Audio_PlayRadioStaticSample(int sampleId);
void Audio_PlayProceduralTextChatter(char* textString);
bool Audio_Special_IsSamplePlaying(int sfxChannelId);
void Audio_Special_StartSample(int param_1);
void Audio_Special_EndSample(int param_1);
void Audio_EndAllVoiceSamples();
void Audio_EndAllSpecialSamples();
void Audio_StopOneShot();
void Audio_PlaySoundEffect(int sfxId);

char Audio_IsAnySoundPlaying();

bool Audio_IsOneShotChannelPlaying();

void Audio_CloseVocalStream();

uint32_t Audio_ScaleThrottleToFrequency(int throttle);

uint32_t Audio_ScaleVelocityToLinearPitch(int velocity);

int Audio_CalculateEnginePitchIndex(int vehicleVelocity);

uint32_t Audio_ScaleVelocityToExplicitGearPitch(int signedVelocity);

uint32_t Audio_ScaleVelocityToSteepLinearPitch(uint32_t signedVehicleVelocity);

uint32_t Audio_CalculateEngineVolumeScalar(int vehicleVelocity);

int Audio_CalculatePitchDelta(int current, int target);

int Audio_CalculateDistanceAttenuation(int distance);

int Map_QuantizeDeltaToGrid(int value);

void Audio_SetVoicePlaybackRate(int voiceIndex, int sampleRate);

void Audio_SetVoicePan(int voiceIndex, int32_t pan);

void Audio_SetVoiceVolume(int voiceIndex, int volume);

void Audio_BindVoiceToSample(int voiceIndex, int sfxID);

void Audio_StartVoicePlayback(int param_1);

void Audio_StopVoice(int voiceIndex);

void Audio_Speical_SetSamplePan(int param_1, int samplePan);

void Audio_Special_SetSampleVolume(int index, int volume);

void Audio_Special_BindSFXToChannel(uint32_t channelIdx, int sfxId);

void Audio_ReleaseAllAndShutdown();

void Audio_SetSFXMasterVolume(char param_1);

uint32_t Audio_GetSampleRateHzFromSampleId(int sampleId);

void LoadLevelAudioBuffers(uint8_t levelId);

void InitVocalDialogueAudio();

void Audio_Play3DSoundEffect(int worldX, int worldY, int worldZ, int sfxId);

void Audio_PlayOneShotFixed(int sfxId);

void Audio_SetCityAmbientChannelPan(int pan);

void Audio_SetCityAmbientChannelVolume(int param_1);

uint8_t Audio_IsAmbientChannelPlaying();

void Audio_StreamVocalDialogue(int vocalId);

void Audio_PlayOneShot(int sfxId);

#endif

