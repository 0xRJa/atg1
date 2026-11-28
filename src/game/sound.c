#include "sound.h"
#include "vehicle.h"
#include "train.h"
#include "triggers.h"
#include "prop.h"
#include "player.h"
#include "map.h"
#include "game.h"
#include "scriptobj.h"
#include "platform/audio.h"
#include "platform/cutscene.h"
#include "platform/cdaudio.h"
#include <stdlib.h>
#include <string.h>
#include "ail/mss.h"
#include <time.h> /* TU-state: include shifts MSVC 4.2 tie-breaks; keeps Audio_PlayLocalizedAmbientSfx exact */

/* Defined in platform/cdaudio.c. */
extern int g_CDAudioEngineState;
extern int g_CDAudioHandle;
extern char G_RedbookTrackSelector;
extern int g_StartTrack1;
extern int g_EndTrack1;

uint8_t g_HornRhythmPatterns[10][50] =
{
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, 1u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
};

int g_RandomSeed;

uint32_t g_GlobalScriptAudioFreq = 22000u;
char g_RadioTunnelStaticLevel = '\0';
int8_t g_RadioStaticTickCounter = 0;
int g_CurrentActiveLocalizedSfxId = 0;
uint8_t g_LocalizedSfxCooldowns[3] = { 0u, 0u, 0u };
char g_AmbientSoundCooldown = '\x03';
char g_TrafficReactionVocalThrottle = '\x02';
char g_AmbientAudioThrottleTimer = '\x01';

char g_IsMusicEnabled = '\x01';
char g_IsSfxEnabled = '\x01';
uint8_t g_CDPlaybackDriveId = 0;
uint8_t g_CurrentSystemCDVolume = 127u;
uint8_t g_CurrentSystemMasterVolume = 127u;
char g_IsNTSC = '\x01';
char g_AudioMuteSystemFlag = '\0';
uint8_t g_PlayerToMusicVolumeLUT[8] = { 0u, 18u, 36u, 54u, 73u, 91u, 109u, 127u };
char g_PlayerToSystemVolumeLUT[8] = { '\0', '\x12', '$', '6', 'I', '[', 'm', '\x7F' }; // weak
char g_bRedbookDeviceReady = '\x01';

char g_bAudioSubsystemBooted = '\0';
char G_IsAudioStreamingActive = '\0';

int g_bUseCdAudio = 0;

AudioEvent g_AudioPool[10];
WorldAudioEmitter g_AmbientEmitters[4];

char g_AudioBridgeFlags;
int g_AudioOneShotQueue[100];
char g_AudioShadowSfxFlag;
WorldAudioEmitter g_FireAudioEmitters[5];
AudioEvent g_AudioScratchpad[10];
uint8_t g_CachedUserMusicVolume;
uint32_t g_AudioOneShotQueue_Head;
uint32_t g_AudioOneShotQueue_Tail;

int g_SpatialAudioDistancePool[3];

//----- (00455A40) --------------------------------------------------------
void Audio_Ghost_SyncSfxState()
{
    g_AudioShadowSfxFlag = g_IsSfxEnabled;        // TODO: static constructor
}

//----- (00455A50) --------------------------------------------------------
void Audio_SetSfxEnabled(uint8_t isSfxEnabled)
{
    g_IsSfxEnabled = isSfxEnabled;
}

//----- (00455A60) --------------------------------------------------------
void Audio_SetMusicEnabled(char isMusicEnabled)
{
    g_IsMusicEnabled = isMusicEnabled;
}

//----- (00455A70) --------------------------------------------------------
void Audio_ResumeSFX()
{
    g_IsSfxEnabled = g_AudioShadowSfxFlag;
}

//----- (00455A80) --------------------------------------------------------
void Audio_SuspendSFX()
{
    char v0; // al

    v0 = g_IsSfxEnabled;
    g_IsSfxEnabled = 0;
    g_AudioShadowSfxFlag = v0;
}

static __inline void Audio_InsertPoolEventInline(const AudioEvent* pEvent)
{
    int32_t slot;
    int32_t i;

    for (slot = 0; slot < 10; ++slot)
    {
        if (g_AudioPool[slot].distance <= pEvent->distance)
            break;
    }
    if (slot)
    {
        --slot;
        for (i = 0; i < slot; i++)
            g_AudioPool[i] = g_AudioPool[i + 1];
        memcpy(&g_AudioPool[slot], pEvent, sizeof(AudioEvent));
    }
}

/* 00457D30 Audio_PlaySpatialWorldSFX_IfInitialized, inlined into the bridge: the
 * position arguments are loaded before the enable flags are tested. */
static __inline void Audio_PlaySpatialWorldSFX_IfInitializedInline(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t sampleId)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_PlaySpatialWorldSFX(worldX, worldY, worldZ, sampleId);
    }
}

//----- (00455AA0) --------------------------------------------------------
void Audio_Gameplay_Bridge()
{
    TrackingTargetContext* listener;
    VehicleEntityMaster* vehicle;
    int32_t vehicleDistance;
    uint8_t hornId;
    uint8_t alarmVariant;
    int16_t damage;
    int16_t brakeSpeed;
    int16_t hornTick;
    int8_t hornPattern;
    uint8_t soundFunction;
    uint32_t skidIntensity;
    uint8_t cdVolume;
    uint32_t sampleRate;
    TrainState* train;
    int32_t trainDistance;
    uint16_t idx;
    LevelCrane* crane;
    GlobalObjectEntry* craneObject;
    int32_t craneDistance;
    int32_t emitterDistance;
    int32_t scriptDistance;
    int32_t squadDistance;
    uint8_t nearestEmitter;
    bool isPlayerVehicle;
    bool isUnderCover;
    int16_t vehicleIdx;
    int16_t speed;
    AudioEvent event;
    int32_t listenerX;
    uint32_t baseVolume;
    int32_t listenerY;
    int32_t hornSampleId;
    int32_t hornRate;
    int32_t random;
    uint32_t nearestEmitterDistance;
    int32_t vehicleCount;
    int32_t squadX;
    int32_t squadY;

    nearestEmitterDistance = 0x3FFFFFF;
    nearestEmitter = 0;
    if ((g_AudioBridgeFlags & 1) == 0)
    {
        g_AudioBridgeFlags |= 1u;
        g_CachedUserMusicVolume = g_CurrentSystemCDVolume;
    }
    g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    random = g_RandomSeed;
    vehicleCount = Vehicle_GetNextAvailableId();
    listener = Player_GetAttachmentData(g_LocalPlayerId);
    listenerX = listener->world_pos_x;
    listenerY = listener->world_pos_y;

    if (Player_GetLastVehicleInteractionState(g_LocalPlayerId) == VINTERACTION_STATE_ON_FOOT)
        g_RadioTunnelStaticLevel = 0;

    vehicleIdx = 0;
    if (vehicleCount > 0)
    {
        do
        {
            vehicle = Vehicle_GetFromId(vehicleIdx);
            if (vehicle->status == VEHICLE_STATUS_UNASSIGNED)
                continue;
            vehicleDistance = abs(vehicle->physics_state.worldY - listenerY) + abs(vehicle->physics_state.worldX - listenerX);
            if (vehicleDistance >= 0x3FFFFFF)
                continue;
            isPlayerVehicle = Player_GetLastVehicleInteractionState(g_LocalPlayerId) == VINTERACTION_STATE_DRIVING
                && Player_GetLastVehiclePoolIndex(g_LocalPlayerId) == vehicle->vehicle_id;
            event.entityHandle = vehicleIdx;
            event.distance = vehicleDistance;
            event.volume = Audio_CalculateDistanceAttenuation(vehicleDistance);
            if (Map_CheckVerticalVisibility(vehicle->physics_state.worldX, vehicle->physics_state.worldY, vehicle->physics_state.worldZ))
            {
                isUnderCover = 1;
                event.volume >>= 1;
            }
            else
            {
                isUnderCover = 0;
            }
            baseVolume = event.volume;
            event.pan = Map_QuantizeDeltaToGrid(listenerX - vehicle->physics_state.worldX);

            /* towing / carrying something: chain rattle */
            if (vehicle->attachedChildCount)
            {
                event.volume = (int64_t)((double)event.volume * 0.3);
                event.sampleId = 75;
                event.playback_rate = random % 2000u + Audio_GetSampleRateHzFromSampleId(75);
                Audio_InsertPoolEventInline(&event);
                event.volume = baseVolume;
            }

            hornId = vehicle->pCarStaticData->horn;
            hornSampleId = hornId / 10u + 58;
            hornRate = ((hornId % 10u) << 9) + Audio_GetSampleRateHzFromSampleId(hornSampleId);
            if (vehicle->damagePercent > 100)
                continue;

            /* siren / alarm */
            if (vehicle->childAttachmentObject2 == 2)
            {
                if (vehicle->pCarStaticData->horn < 60u)
                {
                    event.playback_rate = hornRate;
                    event.sampleId = hornSampleId;
                    event.volume = (int64_t)((double)event.volume * 0.5);
                    Audio_InsertPoolEventInline(&event);
                    event.sampleId = 67;
                    event.playback_rate = Audio_GetSampleRateHzFromSampleId(67);
                    Audio_InsertPoolEventInline(&event);
                }
                else
                {
                    event.sampleId = 66;
                    event.playback_rate = Audio_GetSampleRateHzFromSampleId(66);
                    event.volume = (int64_t)((double)event.volume * 0.5);
                    Audio_InsertPoolEventInline(&event);
                }
                event.volume = baseVolume;
            }
            else if (vehicle->childAttachmentObject2 == 1)
            {
                hornId = vehicle->pCarStaticData->horn;
                if (hornId != 33 && hornId < 60u)
                {
                    alarmVariant = vehicle->vehicle_id % 3;
                    event.volume = (int64_t)((double)event.volume * 0.5);
                    switch (alarmVariant)
                    {
                    case 0:
                        event.sampleId = 64;
                        event.playback_rate = (int64_t)((double)(int32_t)Audio_GetSampleRateHzFromSampleId(64) * 1.7);
                        break;
                    case 1:
                        event.sampleId = hornSampleId;
                        event.playback_rate = hornRate;
                        break;
                    case 2:
                        event.sampleId = 64;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(64);
                        break;
                    }
                    Audio_InsertPoolEventInline(&event);
                }
                else
                {
                    event.sampleId = 67;
                    event.playback_rate = Audio_GetSampleRateHzFromSampleId(67);
                    event.volume = (int64_t)((double)event.volume * 0.5);
                    Audio_InsertPoolEventInline(&event);
                }
                event.volume = baseVolume;
            }

            if (vehicle->scriptSpawned != 1 || vehicle->despawn_countdown_timer)
                continue;

            /* engine */
            speed = vehicle->currentVelocitySigned;
            event.sampleId = vehicle->pCarStaticData->engine + 45;
            event.pitchSlewMode = vehicle->pCarStaticData->fast_change_flag;
            switch (vehicle->pCarStaticData->sound_function)
            {
            case 0u:
                if (event.sampleId == 54)
                    event.playback_rate = 2 * Audio_CalculateEnginePitchIndex(speed);
                else
                    event.playback_rate = Audio_CalculateEnginePitchIndex(speed);
                event.pitchSlewMode = 1;
                if (isPlayerVehicle)
                {
                    event.volume = (int64_t)((double)(int32_t)Audio_CalculateEngineVolumeScalar(speed) * 0.8);
                    if (isUnderCover)
                        event.volume >>= 1;
                }
                else
                {
                    event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                    event.volume = (int64_t)((double)event.volume * 0.6);
                }
                break;
            case 1u:
                event.playback_rate = Audio_CalculateEnginePitchIndex(speed) >> 1;
                if (isPlayerVehicle)
                {
                    event.volume = (int64_t)((double)(int32_t)Audio_CalculateEngineVolumeScalar(speed) * 0.8);
                    if (isUnderCover)
                        event.volume >>= 1;
                }
                else
                {
                    event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                    event.volume = (int64_t)((double)event.volume * 0.6);
                }
                break;
            case 2u:
                event.playback_rate = Audio_ScaleVelocityToLinearPitch(speed);
                event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                event.volume = (int64_t)((double)event.volume * 0.6);
                break;
            case 3u:
                event.playback_rate = 3 * Audio_ScaleVelocityToLinearPitch(speed);
                event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                event.volume = (int64_t)((double)event.volume * 0.6);
                break;
            case 4u:
                event.playback_rate = Audio_ScaleVelocityToSteepLinearPitch(speed);
                if (isPlayerVehicle)
                {
                    event.volume = Audio_CalculateEngineVolumeScalar(speed);
                    if (isUnderCover)
                        event.volume >>= 1;
                }
                else
                {
                    event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                    event.volume = (int64_t)((double)event.volume * 0.6);
                }
                break;
            case 5u:
                event.playback_rate = Audio_ScaleVelocityToExplicitGearPitch(speed);
                if (isPlayerVehicle)
                {
                    event.volume = (int64_t)((double)(int32_t)Audio_CalculateEngineVolumeScalar(speed) * 0.8);
                    if (isUnderCover)
                        event.volume >>= 1;
                }
                else
                {
                    event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                    event.volume = (int64_t)((double)event.volume * 0.6);
                }
                break;
            default:
                event.sampleId = 132;
                event.playback_rate = 4000;
                event.volume = 0;
                break;
            }
            if (vehicle->airborne_frame_counter)
                event.playback_rate *= 3;
            Audio_InsertPoolEventInline(&event);
            event.pitchSlewMode = 0;
            event.volume = baseVolume;

            /* reversing beeper */
            if (vehicle->throttleGearState == -1 && vehicle->currentVelocitySigned > 0 && vehicle->pCarStaticData->engine == 6)
            {
                event.volume = (int64_t)((double)baseVolume * 0.4);
                event.sampleId = 69;
                event.playback_rate = Audio_GetSampleRateHzFromSampleId(69);
                Audio_InsertPoolEventInline(&event);
                event.volume = baseVolume;
            }

            /* brake squeal when a fast vehicle comes to a stop */
            if (vehicle->pCarStaticData->sound_function == 5)
            {
                brakeSpeed = vehicle->currentVelocitySigned;
                if (vehicle->brakeSquealTracker < brakeSpeed)
                    vehicle->brakeSquealTracker = brakeSpeed;
                if (!vehicle->currentVelocitySigned && vehicle->brakeSquealTracker >= 5)
                {
                    Audio_PlaySpatialWorldSFX_IfInitializedInline(vehicle->physics_state.worldX, vehicle->physics_state.worldY, 0, 41);
                    vehicle->brakeSquealTracker = 0;
                }
            }

            /* tyre skid */
            soundFunction = vehicle->pCarStaticData->sound_function;
            if (soundFunction != 4)
            {
                skidIntensity = (uint32_t)vehicle->tire_skid_intensity;
                if (soundFunction == 5)
                {
                    if ((speed > 14 && (double)skidIntensity > 40.0)
                        || (vehicle->isHandbrakePressed == 1 && vehicle->currentVelocitySigned > 1))
                    {
                        event.sampleId = 65;
                        event.playback_rate = 75 * (skidIntensity & 0xFFFFFFFE) + 8000;
                        if (isPlayerVehicle)
                        {
                            event.volume = Audio_CalculateEngineVolumeScalar(speed);
                            if (isUnderCover)
                                event.volume >>= 1;
                        }
                        else
                        {
                            event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                            event.volume = (int64_t)((double)event.volume * 0.6);
                        }
                        Audio_InsertPoolEventInline(&event);
                    }
                }
                else if (skidIntensity > 12
                    || (vehicle->isHandbrakePressed == 1 && vehicle->currentVelocitySigned > 1))
                {
                    event.sampleId = 65;
                    event.playback_rate = 150 * skidIntensity + 8000;
                    if (isPlayerVehicle)
                    {
                        event.volume = Audio_CalculateEngineVolumeScalar(speed);
                        if (isUnderCover)
                            event.volume >>= 1;
                    }
                    else
                    {
                        event.volume = event.volume * Audio_CalculateEngineVolumeScalar(speed) / 100u;
                        event.volume = (int64_t)((double)event.volume * 0.6);
                    }
                    Audio_InsertPoolEventInline(&event);
                }
            }
            event.volume = baseVolume;

            /* horn */
            if (vehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
            {
                hornTick = vehicle->is_horn_emitting;
                if (hornTick > 0 && vehicle->pCarStaticData->horn < 60u)
                {
                    hornPattern = vehicle->hornAudioVariationId;
                    if (hornPattern != -1 && g_HornRhythmPatterns[0][50 * hornPattern - hornTick + 49])
                    {
                        event.sampleId = hornSampleId;
                        event.playback_rate = hornRate;
                        event.volume = (int64_t)((double)baseVolume * 0.4);
                        Audio_InsertPoolEventInline(&event);
                        event.volume = baseVolume;
                    }
                }
            }
            else if (!isPlayerVehicle && vehicle->is_horn_emitting > 0 && vehicle->pCarStaticData->horn < 60u)
            {
                event.sampleId = hornSampleId;
                event.playback_rate = hornRate;
                event.volume = (int64_t)((double)baseVolume * 0.4);
                Audio_InsertPoolEventInline(&event);
                event.volume = baseVolume;
            }

            if (!isPlayerVehicle)
            {
                /* other convertibles play their radio station */
                if (Vehicle_GetIsConvertible(vehicleIdx))
                {
                    event.volume = (int64_t)((double)event.volume * 0.8);
                    switch (vehicle->pCarStaticData->radio)
                    {
                    case 0u:
                        event.sampleId = 126;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(126);
                        Audio_InsertPoolEventInline(&event);
                        break;
                    case 1u:
                        event.sampleId = 127;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(127);
                        Audio_InsertPoolEventInline(&event);
                        break;
                    case 3u:
                        event.sampleId = 128;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(128);
                        Audio_InsertPoolEventInline(&event);
                        break;
                    case 4u:
                        event.sampleId = 129;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(129);
                        Audio_InsertPoolEventInline(&event);
                        break;
                    case 5u:
                        event.sampleId = 130;
                        event.playback_rate = Audio_GetSampleRateHzFromSampleId(130);
                        Audio_InsertPoolEventInline(&event);
                        break;
                    }
                }
            }
            else
            {
                /* the player's own vehicle: sampled radio when CD music is unavailable */
                if (!g_bRedbookDeviceReady || !g_IsMusicEnabled)
                {
                    if (Vehicle_GetIsConvertible(vehicleIdx))
                    {
                        event.volume = (int64_t)((double)event.volume * 0.8);
                        switch (vehicle->pCarStaticData->radio)
                        {
                        case 0u:
                            event.sampleId = 126;
                            event.playback_rate = Audio_GetSampleRateHzFromSampleId(126);
                            Audio_InsertPoolEventInline(&event);
                            break;
                        case 1u:
                            event.sampleId = 127;
                            event.playback_rate = Audio_GetSampleRateHzFromSampleId(127);
                            Audio_InsertPoolEventInline(&event);
                            break;
                        case 3u:
                            event.sampleId = 128;
                            event.playback_rate = Audio_GetSampleRateHzFromSampleId(128);
                            Audio_InsertPoolEventInline(&event);
                            break;
                        case 4u:
                            event.sampleId = 129;
                            event.playback_rate = Audio_GetSampleRateHzFromSampleId(129);
                            Audio_InsertPoolEventInline(&event);
                            break;
                        case 5u:
                            event.sampleId = 130;
                            event.playback_rate = Audio_GetSampleRateHzFromSampleId(130);
                            Audio_InsertPoolEventInline(&event);
                            break;
                        default:
                            break;
                        }
                    }
                }
                if (vehicle->is_horn_emitting > 0 && vehicle->pCarStaticData->horn < 60u)
                {
                    event.sampleId = hornSampleId;
                    event.playback_rate = hornRate;
                    event.volume = 40;
                    if (!isUnderCover)
                        event.volume = 80;
                    Audio_InsertPoolEventInline(&event);
                }
                event.pitchSlewMode = 1;

                /* CD radio: static and halved music volume while under cover */
                if (g_IsMusicEnabled && g_bRedbookDeviceReady && !g_bUseCdAudio && vehicle->pCarStaticData->radio < 8u)
                {
                    if (isUnderCover)
                    {
                        event.sampleId = 74;
                        if (g_RadioTunnelStaticLevel < 100)
                            g_RadioTunnelStaticLevel += 10;
                        else
                            g_RadioTunnelStaticLevel = random % 40u + 60;
                        event.volume = g_RadioTunnelStaticLevel >> 1;
                        sampleRate = Audio_GetSampleRateHzFromSampleId(74);
                        event.pan = 64;
                        event.playback_rate = sampleRate + (event.volume << 7);
                        Audio_InsertPoolEventInline(&event);
                        if (g_CurrentSystemCDVolume != g_CachedUserMusicVolume)
                            goto music_done;
                        cdVolume = g_CurrentSystemCDVolume >> 1;
                    }
                    else
                    {
                        if (g_RadioTunnelStaticLevel > 0)
                        {
                            event.sampleId = 74;
                            g_RadioTunnelStaticLevel -= 10;
                            event.volume = g_RadioTunnelStaticLevel;
                            sampleRate = Audio_GetSampleRateHzFromSampleId(74);
                            event.pan = 64;
                            event.playback_rate = sampleRate + (event.volume << 7);
                            Audio_InsertPoolEventInline(&event);
                        }
                        if (g_RadioTunnelStaticLevel < 0)
                            g_RadioTunnelStaticLevel = 0;
                        if (g_CurrentSystemCDVolume == g_CachedUserMusicVolume)
                            goto music_done;
                        cdVolume = g_CurrentSystemCDVolume;
                    }
                    g_CachedUserMusicVolume = cdVolume;
                    Audio_SetCDMusicVolume(cdVolume, g_CDPlaybackDriveId);
                }
            }
        music_done:
            event.volume = baseVolume;

            /* damaged engine */
            if (!vehicle->despawn_countdown_timer)
            {
                damage = vehicle->damagePercent;
                if (damage > 50 && damage < 100)
                {
                    event.sampleId = 53;
                    event.playback_rate = Audio_CalculateEnginePitchIndex(speed);
                    event.volume = event.volume * (vehicle->damagePercent - 50) / 50u;
                    event.volume = (int64_t)((double)event.volume * 0.5);
                    Audio_InsertPoolEventInline(&event);
                }
            }
        } while ((uint16_t)++vehicleIdx < vehicleCount);
    }

    /* trains */
    event.pitchSlewMode = 0;
    idx = 0;
    random = Train_GetMaxSpawnTrainCount();
    if (random > 0)
    {
        do
        {
            train = Train_GetStateForIndex(idx);
            if (train->current_throttle)
            {
                trainDistance = abs(train->carriages[3].chassis_physics.worldY - listenerY)
                    + abs(train->carriages[3].chassis_physics.worldX - listenerX);
                if (trainDistance < 0x3FFFFFF)
                {
                    event.entityHandle = idx;
                    event.distance = trainDistance;
                    event.volume = Audio_CalculateDistanceAttenuation(trainDistance);
                    event.volume = (int64_t)((double)event.volume * 0.7);
                    if (Map_CheckVerticalVisibility(
                        train->carriages[3].chassis_physics.worldX,
                        train->carriages[3].chassis_physics.worldY,
                        train->carriages[3].chassis_physics.worldZ))
                    {
                        event.volume >>= 1;
                    }
                    event.pan = Map_QuantizeDeltaToGrid(listenerX - train->carriages[0].chassis_physics.worldX);
                    event.sampleId = 55;
                    event.playback_rate = Audio_ScaleThrottleToFrequency(train->current_throttle);
                    Audio_InsertPoolEventInline(&event);
                }
            }
            ++idx;
        } while (idx < random);
    }

    /* cranes */
    for (idx = 0; idx < 4u; ++idx)
    {
        crane = Crane_GetCrane(idx);
        if (crane->craneState != 9 && crane->craneState != 8)
        {
            craneObject = Game_GetGlobalObjectById(crane->entityHandle);
            craneDistance = abs(craneObject->physics.worldY - listenerY) + abs(craneObject->physics.worldX - listenerX);
            if (craneDistance < 0x3FFFFFF)
            {
                event.entityHandle = idx;
                event.distance = craneDistance;
                event.volume = Audio_CalculateDistanceAttenuation(craneDistance);
                event.volume = (int64_t)((double)event.volume * 0.7);
                event.pan = Map_QuantizeDeltaToGrid(listenerX - craneObject->physics.worldX);
                event.sampleId = 68;
                if (!crane->craneState || crane->craneState == 6)
                {
                    event.playback_rate = 12000;
                    event.volume >>= 1;
                }
                else
                {
                    event.playback_rate = 14000;
                }
                Audio_InsertPoolEventInline(&event);
            }
        }
    }

    /* fires */
    for (idx = 0; idx < 5u; ++idx)
    {
        if (g_FireAudioEmitters[idx].isActive)
        {
            emitterDistance = abs(g_FireAudioEmitters[idx].worldY - listenerY) + abs(g_FireAudioEmitters[idx].worldX - listenerX);
            if (emitterDistance < 0x3FFFFFF)
            {
                event.entityHandle = idx;
                event.distance = emitterDistance;
                event.volume = Audio_CalculateDistanceAttenuation(emitterDistance);
                event.volume = (int64_t)((double)event.volume * 0.7);
                event.pan = Map_QuantizeDeltaToGrid(listenerX - g_FireAudioEmitters[idx].worldX);
                event.sampleId = 70;
                event.playback_rate = Audio_GetSampleRateHzFromSampleId(70);
                Audio_InsertPoolEventInline(&event);
            }
        }
    }

    if (g_AudioMuteSystemFlag)
    {
        event.entityHandle = 0;
        event.distance = 0;
        event.volume = 80;
        event.pan = 63;
        event.sampleId = 71;
        event.playback_rate = Audio_GetSampleRateHzFromSampleId(71);
        Audio_InsertPoolEventInline(&event);
    }

    /* nearest ambient emitter */
    for (idx = 0; idx < 4u; ++idx)
    {
        if (g_AmbientEmitters[idx].isActive)
        {
            emitterDistance = abs(g_AmbientEmitters[idx].worldY - listenerY) + abs(g_AmbientEmitters[idx].worldX - listenerX);
            if (emitterDistance < (int32_t)nearestEmitterDistance)
            {
                nearestEmitterDistance = emitterDistance;
                nearestEmitter = idx;
            }
        }
    }
    event.entityHandle = 0;
    event.distance = nearestEmitterDistance;
    event.volume = Audio_CalculateDistanceAttenuation(nearestEmitterDistance);
    event.volume = (int64_t)((double)event.volume * 0.2);
    event.pan = Map_QuantizeDeltaToGrid(listenerX - g_AmbientEmitters[nearestEmitter].worldX);
    event.sampleId = 28;
    event.playback_rate = Audio_GetSampleRateHzFromSampleId(28);
    Audio_InsertPoolEventInline(&event);

    /* active script object (e.g. a crusher or lift) */
    if (g_ActiveScriptObject.currentPhaseState != 0 && g_ActiveScriptObject.currentPhaseState != 1)
    {
        scriptDistance = abs(g_ActiveScriptObject.physics.worldX - listenerX) + abs(g_ActiveScriptObject.physics.worldY - listenerY);
        if (scriptDistance < 0x3FFFFFF)
        {
            event.entityHandle = 0;
            event.distance = scriptDistance;
            event.volume = Audio_CalculateDistanceAttenuation(scriptDistance);
            event.volume = (int64_t)((double)event.volume * 0.7);
            event.pan = Map_QuantizeDeltaToGrid(listenerX - g_ActiveScriptObject.physics.worldX);
            event.sampleId = 72;
            switch (g_ActiveScriptObject.currentPhaseState)
            {
            case 2:
                g_GlobalScriptAudioFreq = 22000;
                break;
            case 3:
            case 4:
            case 7:
                if (g_GlobalScriptAudioFreq > 16000)
                    g_GlobalScriptAudioFreq -= 100;
                break;
            case 5:
            case 6:
                if (g_GlobalScriptAudioFreq < 22000)
                    g_GlobalScriptAudioFreq += 100;
                break;
            default:
                break;
            }
            event.playback_rate = g_GlobalScriptAudioFreq;
            Audio_InsertPoolEventInline(&event);
        }
    }

    /* special squad leader */
    if (SpecialSquad_GetLeaderPosition(&squadX, &squadY))
    {
        squadDistance = abs(squadX - listenerX) + abs(squadY - listenerY);
        if (squadDistance < 0x3FFFFFF)
        {
            event.entityHandle = 0;
            event.distance = squadDistance;
            event.volume = Audio_CalculateDistanceAttenuation(squadDistance);
            event.volume = (int64_t)((double)event.volume * 0.7);
            event.pan = Map_QuantizeDeltaToGrid(listenerX - squadX);
            event.sampleId = 73;
            event.playback_rate = Audio_GetSampleRateHzFromSampleId(73);
            Audio_InsertPoolEventInline(&event);
        }
    }
}

//----- (00457960) --------------------------------------------------------
void Audio_PlayProceduralTextChatterIfBooted(char* textString)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_PlayProceduralTextChatter(textString);
    }
}

static __inline int32_t Audio_StepTowards(int32_t current, int32_t target, int32_t step)
{
    if (current != target)
    {
        if (current < target)
        {
            current += step;
            if (current >= target)
                current = target;
        }
        else
        {
            current -= step;
            if (current <= target)
                current = target;
        }
    }
    return current;
}

//----- (00457980) --------------------------------------------------------
void Audio_UpdateActiveVoices(void)
{
    int32_t volume;
    int32_t pan;
    int32_t voice;
    uint32_t i;
    int32_t oldDistance;
    int32_t newDistance;
    int32_t rateTarget;
    int32_t rate;
    int32_t volumeTarget;
    int32_t panTarget;
    int32_t freeVoice;

    for (i = 0; i < 10; i++)
    {
        g_AudioPool[i].isMatched = 0;
        g_AudioScratchpad[i].isMatched = 0;
    }

    for (i = 0; i < 10; i++)
    {
        if (g_AudioPool[i].sampleId == 132)
            continue;
        for (voice = 0; voice < 10; voice++)
        {
            if (g_AudioScratchpad[voice].entityHandle == g_AudioPool[i].entityHandle && g_AudioScratchpad[voice].sampleId == g_AudioPool[i].sampleId)
            {
                g_AudioPool[i].isMatched = 1;
                g_AudioScratchpad[voice].isMatched = 1;

                oldDistance = g_AudioScratchpad[voice].distance;
                newDistance = g_AudioPool[i].distance;
                g_AudioScratchpad[voice].distance = newDistance;
                g_AudioPool[i].playback_rate += Audio_CalculatePitchDelta(oldDistance, newDistance);
                rate = g_AudioScratchpad[voice].playback_rate;
                rateTarget = g_AudioPool[i].playback_rate;
                if (rate != rateTarget)
                {
                    if (g_AudioScratchpad[voice].pitchSlewMode)
                    {
                        if (rate < rateTarget)
                        {
                            rate += 3000;
                            if (rate >= rateTarget)
                                rate = rateTarget;
                        }
                        else
                        {
                            rate -= 3000;
                            if (rate <= rateTarget)
                                rate = rateTarget;
                        }
                    }
                    else
                    {
                        if (rate < rateTarget)
                        {
                            rate += 500;
                            if (rate >= rateTarget)
                                rate = rateTarget;
                        }
                        else
                        {
                            rate -= 500;
                            if (rate <= rateTarget)
                                rate = rateTarget;
                        }
                    }
                }
                Audio_SetVoicePlaybackRate(voice, rate);
                g_AudioScratchpad[voice].playback_rate = rate;

                volumeTarget = g_AudioPool[i].volume;
                volume = Audio_StepTowards(g_AudioScratchpad[voice].volume, volumeTarget, 5);
                Audio_SetVoiceVolume(voice, volume);
                g_AudioScratchpad[voice].volume = volume;

                panTarget = g_AudioPool[i].pan;
                pan = Audio_StepTowards(g_AudioScratchpad[voice].pan, panTarget, 5);
                Audio_SetVoicePan(voice, pan);
                g_AudioScratchpad[voice].pan = pan;
            }
        }
    }

    for (voice = 0; voice < 10; voice++)
    {
        if (!g_AudioScratchpad[voice].isMatched)
        {
            Audio_StopVoice(voice);
            g_AudioScratchpad[voice].sampleId = 132;
            g_AudioScratchpad[voice].entityHandle = 0;
        }
    }

    for (i = 0; i < 10; i++)
    {
        if (!g_AudioPool[i].isMatched && g_AudioPool[i].sampleId != 132)
        {
            for (freeVoice = 0; freeVoice < 10; freeVoice++)
            {
                if (!g_AudioScratchpad[freeVoice].isMatched)
                {
                    g_AudioScratchpad[freeVoice] = g_AudioPool[i];
                    Audio_SetVoicePlaybackRate(freeVoice, g_AudioScratchpad[freeVoice].playback_rate);
                    Audio_SetVoicePan(freeVoice, g_AudioScratchpad[freeVoice].pan);
                    Audio_SetVoiceVolume(freeVoice, g_AudioScratchpad[freeVoice].volume);
                    Audio_BindVoiceToSample(freeVoice, g_AudioScratchpad[freeVoice].sampleId);
                    Audio_StartVoicePlayback(freeVoice);
                    g_AudioScratchpad[freeVoice].isMatched = 1;
                    g_AudioPool[i].isMatched = 1;
                    break;
                }
            }
        }
    }
}

static __inline void Audio_BindSpatialSampleInline(uint32_t channel, int32_t distance, int32_t pan, uint32_t volume, int32_t sampleId)
{
    g_SpatialAudioDistancePool[channel] = distance;
    Audio_Special_EndSample(channel);
    Audio_Speical_SetSamplePan(channel, pan);
    Audio_Special_SetSampleVolume(channel, volume);
    Audio_Special_BindSFXToChannel(channel, sampleId);
    Audio_Special_StartSample(channel);
}

//----- (00457BD0) --------------------------------------------------------
void Audio_PlaySpatialWorldSFX(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t sampleId)
{
    uint32_t candidateChannel;
    TrackingTargetContext* listener;
    int32_t listenerX;
    uint32_t distanceY;
    uint32_t distanceX;
    int32_t distance;
    uint32_t attenuation;
    uint32_t volume;
    uint32_t channel;
    int32_t farthestDistance;
    int32_t samplePan;

    listener = Player_GetAttachmentData(g_LocalPlayerId);
    listenerX = listener->world_pos_x;
    distanceY = abs(worldY - listener->world_pos_y);
    distanceX = abs(worldX - listener->world_pos_x);
    distance = distanceY + distanceX;
    if (distance < 0x3FFFFFF)
    {
        attenuation = Audio_CalculateDistanceAttenuation(distance);
        volume = attenuation;
        if (sampleId != 39)
            volume = attenuation >> 1;
        if (Map_CheckVerticalVisibility(worldX, worldY, worldZ))
            volume >>= 1;
        samplePan = Map_QuantizeDeltaToGrid(listenerX - worldX);
        for (channel = 0; channel < 3; ++channel)
        {
            if (!Audio_Special_IsSamplePlaying(channel))
                break;
        }
        if (channel == 3)
        {
            farthestDistance = g_SpatialAudioDistancePool[0];
            channel = 0;
            for (candidateChannel = 1; candidateChannel < 3; ++candidateChannel)
            {
                if (g_SpatialAudioDistancePool[candidateChannel] > farthestDistance)
                {
                    farthestDistance = g_SpatialAudioDistancePool[candidateChannel];
                    channel = candidateChannel;
                }
            }
            if (sampleId == 39 || distance <= farthestDistance)
                Audio_BindSpatialSampleInline(channel, distance, samplePan, volume, sampleId);
        }
        else
            Audio_BindSpatialSampleInline(channel, distance, samplePan, volume, sampleId);
    }
}

//----- (00457D30) --------------------------------------------------------
void Audio_PlaySpatialWorldSFX_IfInitialized(int worldX, int worldY, int worldZ, int sampleId)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_PlaySpatialWorldSFX(worldX, worldY, worldZ, sampleId);
    }
}

//----- (00457D60) --------------------------------------------------------
void Audio_PlaySpatialWorldSFXWithoutZ(int worldX, int worldY, int sampleId)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_PlaySpatialWorldSFX(worldX, worldY, 0, sampleId);
    }
}

//----- (00457D90) --------------------------------------------------------
void Audio_PlaySpatialSFX(int worldX, int worldY, int worldZ, int sfxId)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_Play3DSoundEffect(worldX, worldY, 0, sfxId);
    }
}

//----- (00457DC0) --------------------------------------------------------
void Audio_ConditionalPlaySoundEffect(int sfxId)
{
    if (g_IsSfxEnabled)
    {
        if (g_bAudioSubsystemBooted)
            Audio_PlaySoundEffect(sfxId);
    }
}

static __inline void Audio_QueueOneShot(int32_t sampleId)
{
    g_AudioOneShotQueue[g_AudioOneShotQueue_Head++] = sampleId;
    g_AudioOneShotQueue_Head %= 100;
}

//----- (00457DE0) --------------------------------------------------------
void Audio_QueueDynamicVoiceover(uint8_t nounId, int32_t actionId, uint8_t modifierId, uint8_t numberId)
{
    if (!g_IsSfxEnabled || !g_bAudioSubsystemBooted || !numberId)
        return;

    Audio_StopOneShot();
    g_AudioOneShotQueue_Head = 0;
    g_AudioOneShotQueue_Tail = 0;
    g_IsNTSC = 1;

    g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    switch ((uint8_t)(g_RandomSeed % 3))
    {
    case 0:
        Audio_QueueOneShot(79);
        break;
    case 1:
        Audio_QueueOneShot(80);
        break;
    default:
        Audio_QueueOneShot(81);
        break;
    }
    Audio_QueueOneShot(82);

    switch (nounId)
    {
    case 9: Audio_QueueOneShot(84); break;
    case 12: Audio_QueueOneShot(85); break;
    case 14: Audio_QueueOneShot(86); break;
    case 24: Audio_QueueOneShot(87); break;
    case 28: Audio_QueueOneShot(88); break;
    case 32: Audio_QueueOneShot(89); break;
    case 34: Audio_QueueOneShot(90); break;
    case 35: Audio_QueueOneShot(91); break;
    case 42: Audio_QueueOneShot(92); break;
    case 71: Audio_QueueOneShot(93); break;
    case 90: Audio_QueueOneShot(94); break;
    case 91: Audio_QueueOneShot(95); break;
    case 96: Audio_QueueOneShot(96); break;
    default: Audio_QueueOneShot(83); break;
    }

    switch (actionId)
    {
    case 0: Audio_QueueOneShot(97); break;
    case 2: Audio_QueueOneShot(99); break;
    default: Audio_QueueOneShot(98); break;
    }

    switch (modifierId)
    {
    case 1: Audio_QueueOneShot(123); break;
    case 2: Audio_QueueOneShot(121); break;
    case 3: Audio_QueueOneShot(122); break;
    case 4: Audio_QueueOneShot(124); break;
    case 5: Audio_QueueOneShot(125); break;
    case 6: Audio_QueueOneShot(123); Audio_QueueOneShot(122); break;
    case 7: Audio_QueueOneShot(121); Audio_QueueOneShot(122); break;
    case 8: Audio_QueueOneShot(123); Audio_QueueOneShot(124); break;
    case 9: Audio_QueueOneShot(121); Audio_QueueOneShot(124); break;
    }

    Audio_QueueOneShot((uint8_t)(numberId - 1) % 20 + 100);
    Audio_QueueOneShot(78);
}

//----- (00458200) --------------------------------------------------------
void Audio_SetMusicVolumeFromPlayerSettings(uint8_t param_1)
{
    uint8_t v1; // al

    v1 = param_1;
    if (param_1 > 7u)
        v1 = 7;
    g_CurrentSystemCDVolume = g_PlayerToMusicVolumeLUT[v1];
    Audio_SetCDMusicVolume(g_CurrentSystemCDVolume, g_CDPlaybackDriveId);
}

//----- (00458230) --------------------------------------------------------
void Audio_SetSfxVolumeFromPlayerSettings(uint8_t userVolumeIndex)
{
    uint8_t v1; // al

    v1 = userVolumeIndex;
    if (userVolumeIndex > 7u)
        v1 = 7;
    g_CurrentSystemMasterVolume = g_PlayerToSystemVolumeLUT[v1];
    Audio_SetSFXMasterVolume(g_CurrentSystemMasterVolume);
}

//----- (00458270) --------------------------------------------------------
void Audio_PlayRandomRadioStatic()
{
    if (g_bAudioSubsystemBooted && g_IsSfxEnabled)
    {
        int8_t tick = g_RadioStaticTickCounter;
        g_RadioStaticTickCounter = tick + 1;
        Audio_PlayRadioStaticSample((tick & 3) + 29);
    }
}

//----- (004582B0) --------------------------------------------------------
void Audio_RegisterFireAudioEmitter(uint8_t slotIndex, int32_t worldX, int32_t worldY, int32_t emitterId)
{
    uint8_t index; // ecx

    if (slotIndex < 5u)
    {
        g_FireAudioEmitters[slotIndex].worldX = worldX;
        index = slotIndex;
        g_FireAudioEmitters[index].worldY = worldY;
        g_FireAudioEmitters[index].emitterId = emitterId;
        g_FireAudioEmitters[index].isActive = 1;
    }
}

//----- (004582F0) --------------------------------------------------------
void Audio_FreeFireAudioEmitter(uint8_t slotIndex)
{
    if (slotIndex < 5u)
        g_FireAudioEmitters[slotIndex].isActive = 0;
}

//----- (00458310) --------------------------------------------------------
void Audio_SetMuteSystemFlagTrue()
{
    g_AudioMuteSystemFlag = 1;
}

//----- (00458320) --------------------------------------------------------
void Audio_SetMuteSystemFlagFalse()
{
    g_AudioMuteSystemFlag = 0;
}

//----- (00458330) --------------------------------------------------------
void Audio_TriggerStaticPagerBeeping()
{
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
            Audio_PlayRadioStaticSample(40);
    }
}

//----- (00458350) --------------------------------------------------------
void Audio_RegisterAmbientEmitter(uint8_t sampleIdx, int32_t worldX, int32_t worldY, int32_t emitterId)
{
    uint8_t v4; // ecx

    if (sampleIdx < 4u)
    {
        g_AmbientEmitters[sampleIdx].worldX = worldX;
        v4 = sampleIdx;
        g_AmbientEmitters[v4].worldY = worldY;
        g_AmbientEmitters[v4].emitterId = emitterId;
        g_AmbientEmitters[v4].isActive = 1;
    }
}

//----- (00458390) --------------------------------------------------------
void Audio_UnregisterAmbientEmitter(uint8_t slotIdx)
{
    if (slotIdx < 4u)
        g_AmbientEmitters[slotIdx].isActive = 0;
}

//----- (004583B0) --------------------------------------------------------
void Audio_SuspendGameplayAudio()
{
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            Audio_PlayRadioStaticSample(44);
            Audio_MuteAllSfxChannels();
        }
        Audio_StopMusic();
    }
}

//----- (004583E0) --------------------------------------------------------
void Audio_ResumeGameplayAudio()
{
    if (g_bAudioSubsystemBooted)
    {
        Audio_StopMusic();
        if (g_IsSfxEnabled)
            Audio_RestoreAllSfxVolumes();
    }
}

//----- (00458400) --------------------------------------------------------
void Audio_BeginPlayCutsceneAudio(uint8_t cutsceneId)
{
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (cutsceneId <= 5u)
            {
                G_IsAudioStreamingActive = 1;
                Audio_IfCdPlayingSetStopped();
                Audio_SetCutsceneSystemVolume(g_CurrentSystemMasterVolume);
                Audio_PlayCutsceneAudioTrack(cutsceneId);
            }
        }
    }
}

//----- (00458450) --------------------------------------------------------
void Audio_CloseCutsceneStream_Wrapped()
{
    if (g_bAudioSubsystemBooted && g_IsSfxEnabled)
    {
        G_IsAudioStreamingActive = 0;
        Audio_CloseCutsceneStream();
    }
}

//----- (00458470) --------------------------------------------------------
int32_t Audio_GetCutsceneSyncPosition_Wrapped()
{
    if (!g_bAudioSubsystemBooted || !g_IsSfxEnabled || !G_IsAudioStreamingActive)
        return -2;
    return Audio_GetCutsceneTimeIndex();
}

//----- (004584A0) --------------------------------------------------------
void Audio_SetDefaultAmbientVolumes(int vocalId)
{
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            Audio_SetCityAmbientChannelPan(63);
            Audio_SetCityAmbientChannelVolume(127);
            if (vocalId < 71)
                Audio_StreamVocalDialogue(vocalId);
        }
    }
}

//----- (004584E0) --------------------------------------------------------
void Audio_UpdateAmbientCitySounds()
{
    uint32_t v0; // esi
    int32_t v1; // edx
    int32_t v2; // esi

    v0 = g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (!Audio_IsAmbientChannelPlaying())
            {
                Audio_SetCityAmbientChannelPan(63);
                v1 = v0 % 0x28 + 60;
                Audio_SetCityAmbientChannelVolume(v1);
                v2 = (v0 & 3) + 7;
                if (v2 < 71)
                    Audio_StreamVocalDialogue(v2);
            }
        }
    }
}

//----- (00458560) --------------------------------------------------------
void Audio_PlayLocalizedAmbientSfx(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t baseSfxId, int16_t variationSeed)
{
    uint8_t v5; // bl
    int8_t v6; // eax
    TrackingTargetContext* AttachmentData; // eax
    int32_t world_pos_x; // ebp
    int32_t v9; // eax
    uint8_t v11; // [esp+13h] [ebp-1h]

    v5 = 0;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (!Audio_IsAmbientChannelPlaying() && g_CurrentActiveLocalizedSfxId != baseSfxId)
            {
                if (baseSfxId == 21
                    || (v5 = baseSfxId - 18, (uint8_t)(baseSfxId - 18) <= 2u)
                    && (v6 = g_LocalizedSfxCooldowns[v5], g_LocalizedSfxCooldowns[v5] = v6 - 1, v6 <= 0))
                {
                    AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
                    world_pos_x = AttachmentData->world_pos_x;
                    v9 = abs(worldY - AttachmentData->world_pos_y) + abs(worldX - AttachmentData->world_pos_x);

                    if (v9 < 0x3FFFFFF)
                    {
                        v11 = Audio_CalculateDistanceAttenuation(v9);

                        if (Map_CheckVerticalVisibility(worldX, worldY, worldZ))
                            v11 >>= 1;

                        Audio_SetCityAmbientChannelPan(Map_QuantizeDeltaToGrid(world_pos_x - worldX));
                        Audio_SetCityAmbientChannelVolume(v11);
                        g_CurrentActiveLocalizedSfxId = baseSfxId;
                        if (baseSfxId != 21)
                            g_LocalizedSfxCooldowns[v5] = 50;
                        if (baseSfxId + 4 * (variationSeed % 3) < 71)
                            Audio_StreamVocalDialogue(baseSfxId + 4 * (variationSeed % 3));
                    }
                }
            }
        }
    }
}

//----- (004586A0) --------------------------------------------------------
void Audio_ProcessAmbientWorldSound(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    uint32_t v3; // edi
    TrackingTargetContext* AttachmentData; // eax
    int32_t world_pos_x; // ebp
    int32_t v7; // eax
    uint8_t v8; // bl
    int32_t v9; // eax

    v3 = g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (!Audio_IsAmbientChannelPlaying() && g_AmbientSoundCooldown-- < 0)
            {
                AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
                world_pos_x = AttachmentData->world_pos_x;
                v7 = abs(worldY - AttachmentData->world_pos_y) + abs(worldX - AttachmentData->world_pos_x);
                if (v7 < 0x3FFFFFF)
                {
                    v8 = Audio_CalculateDistanceAttenuation(v7);
                    if (Map_CheckVerticalVisibility(worldX, worldY, worldZ))
                        v8 >>= 1;
                    v9 = Map_QuantizeDeltaToGrid(world_pos_x - worldX);
                    Audio_SetCityAmbientChannelPan(v9);
                    Audio_SetCityAmbientChannelVolume(v8);
                    if ((int32_t)(v3 % 0x15 + 30) < 71)
                        Audio_StreamVocalDialogue(v3 % 0x15 + 30);
                    g_AmbientSoundCooldown = v3 % 6 + 4;
                }
            }
        }
    }
}

//----- (004587C0) --------------------------------------------------------
void Audio_PlayPedestrianTrafficReactionVocal(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    uint32_t v3; // edi
    TrackingTargetContext* AttachmentData; // eax
    int32_t v7; // eax
    uint8_t v8; // bl
    int32_t v9; // eax
    int32_t world_pos_x; // esi

    v3 = g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (!Audio_IsAmbientChannelPlaying() && g_TrafficReactionVocalThrottle-- < 0)
            {
                AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
                world_pos_x = AttachmentData->world_pos_x;
                v7 = abs(worldY - AttachmentData->world_pos_y) + abs(worldX - AttachmentData->world_pos_x);
                if (v7 < 0x3FFFFFF)
                {
                    v8 = Audio_CalculateDistanceAttenuation(v7);
                    if (Map_CheckVerticalVisibility(worldX, worldY, worldZ))
                        v8 >>= 1;
                    v9 = Map_QuantizeDeltaToGrid(world_pos_x - worldX);
                    Audio_SetCityAmbientChannelPan(v9);
                    Audio_SetCityAmbientChannelVolume(v8);
                    if ((int32_t)(v3 % 9 + 52) < 71)
                        Audio_StreamVocalDialogue(v3 % 9 + 52);
                    g_TrafficReactionVocalThrottle = 2;
                }
            }
        }
    }
}

//----- (004588D0) --------------------------------------------------------
void Audio_PlayPedestrianPanicVocal(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    int32_t v3; // edi
    TrackingTargetContext* AttachmentData; // eax
    int32_t world_pos_x; // ebp
    int32_t v7; // eax
    uint8_t v8; // bl
    int32_t v9; // eax
    int32_t v10; // edi

    v3 = g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            if (!Audio_IsAmbientChannelPlaying() && g_AmbientAudioThrottleTimer-- < 0)
            {
                AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
                world_pos_x = AttachmentData->world_pos_x;
                v7 = abs(worldY - AttachmentData->world_pos_y) + abs(worldX - AttachmentData->world_pos_x);
                if (v7 < 0x3FFFFFF)
                {
                    v8 = Audio_CalculateDistanceAttenuation(v7);
                    if (Map_CheckVerticalVisibility(worldX, worldY, worldZ))
                        v8 >>= 1;
                    v9 = Map_QuantizeDeltaToGrid(world_pos_x - worldX);
                    Audio_SetCityAmbientChannelPan(v9);
                    Audio_SetCityAmbientChannelVolume(v8);
                    v10 = (v3 & 7) + 62;
                    if (v10 < 71)
                        Audio_StreamVocalDialogue(v10);
                    g_AmbientAudioThrottleTimer = 3;
                }
            }
        }
    }
}

//----- (004589E0) --------------------------------------------------------
void Player_PerformFartOrBurp(int32_t playerId)
{
    int32_t v1; // esi
    TrackingTargetContext* AttachmentData; // eax
    int32_t world_pos_z_delta; // ecx
    int32_t world_pos_y; // edx
    int32_t world_pos_x; // eax

    v1 = g_RandomSeed = (121 * g_RandomSeed + 1) % 2048;
    if (g_bAudioSubsystemBooted)
    {
        if (g_IsSfxEnabled)
        {
            AttachmentData = Player_GetAttachmentData(playerId);
            world_pos_z_delta = AttachmentData->world_pos_z_delta;
            world_pos_y = AttachmentData->world_pos_y;
            world_pos_x = AttachmentData->world_pos_x;
            if (g_IsSfxEnabled)
            {
                if (g_bAudioSubsystemBooted)
                    Audio_PlaySpatialWorldSFX(world_pos_x, world_pos_y, world_pos_z_delta, (v1 & 1) + 76);
            }
        }
    }
}

//----- (00458A60) --------------------------------------------------------
void Audio_SetRedbookDeviceReady(char bReady)
{
    g_bRedbookDeviceReady = bReady;
}

//----- (00458A70) --------------------------------------------------------
bool Audio_ValidateGameCD()
{
    if (!g_bRedbookDeviceReady)
        return 0;
    return Game_CDCheck59Minutes() != 0;
}

//----- (00458A90) --------------------------------------------------------
void Audio_InitializeGameplay()
{
    if (!g_bAudioSubsystemBooted)
    {
        g_bAudioSubsystemBooted = 1;
        G_IsAudioStreamingActive = 0;
        Audio_InitStreamingMixer();
        LoadLevelAudioBuffers(0);
        if (!g_IsDemoTimeLimitActive || g_bDemoTimerOverride)
            Audio_EnsureMusicInitialized();
    }
}

//----- (00458AD0) --------------------------------------------------------
void Audio_StartLevelPlaySound(char playRecordScratch)
{
    if (g_bAudioSubsystemBooted)
    {
        g_bAudioSubsystemBooted = 0;
        G_IsAudioStreamingActive = 0;
        Audio_StopRedbook();
        if (g_IsMusicEnabled)
        {
            if (g_bRedbookDeviceReady)
            {
                if (!playRecordScratch)
                {
                    Audio_PlaySoundEffect(15);
                    while (Audio_IsAnySoundPlaying())
                        ;
                }
            }
        }
        Audio_ReleaseAllAndShutdown();
    }
}

// Original entry 00421E20, shared tail of Audio_CDAndStreamingPoll.
static void Audio_ServiceStream()
{
    if (g_IsAudioSystemReady && g_CutsceneActiveAudioStream)
        AIL_service_stream(g_CutsceneActiveAudioStream, 0);
}

// Original entry 004714C0, shared tail of Audio_CDAndStreamingPoll.
static void Audio_ServiceRedbook()
{
    if (g_CDAudioEngineState && AIL_redbook_status(g_CDAudioHandle) == 3)
    {
        if (G_RedbookTrackSelector)
        {
            if (!AIL_redbook_play(
                g_CDAudioHandle,
                g_LiveRedbookPlaylistPool[0].startSector,
                g_LiveRedbookPlaylistPool[0].endSector))
            {
                g_CDAudioEngineState = 0;
                return;
            }
        }
        else if (!AIL_redbook_play(g_CDAudioHandle, g_StartTrack1, g_EndTrack1))
        {
            g_CDAudioEngineState = 0;
            return;
        }
        g_CDAudioEngineState = 2;
    }
}

//----- (00458B20) --------------------------------------------------------
void Audio_CDAndStreamingPoll()
{
    if (G_IsAudioStreamingActive)
        Audio_ServiceStream();
    else
        Audio_ServiceRedbook();
}

//----- (00458B40) --------------------------------------------------------
void Audio_ProcessSimulation()
{
    bool isPaused; // bl
    AudioEvent* event;
    int32_t queueHead;

    if (g_bAudioSubsystemBooted)
    {
        isPaused = Game_CheckPauseMenuState();
        if (g_IsSfxEnabled)
        {
            if (!isPaused)
            {
                for (event = g_AudioPool; event < g_AudioPool + 10; ++event)
                {
                    event->entityHandle = 0;
                    event->sampleId = 132;
                    event->distance = 0x3FFFFFF;
                }

                Audio_Gameplay_Bridge();
                Audio_UpdateActiveVoices();

                queueHead = g_AudioOneShotQueue_Head;
                if (queueHead != g_AudioOneShotQueue_Tail && !Audio_IsOneShotChannelPlaying())
                {
                    if (g_IsNTSC)
                        Audio_PlayOneShotFixed(g_AudioOneShotQueue[g_AudioOneShotQueue_Tail]);
                    else
                        Audio_PlayOneShot(g_AudioOneShotQueue[g_AudioOneShotQueue_Tail]);
                    ++g_AudioOneShotQueue_Tail;
                    g_AudioOneShotQueue_Tail %= 100u;
                }
            }
        }
        if (g_IsMusicEnabled)
        {
            if (g_bRedbookDeviceReady)
            {
                if (isPaused)
                    Audio_RestartRedbook();
                else
                    Audio_SequenceRedbookTracks();
            }
        }
    }
}

//----- (00458C20) --------------------------------------------------------
void Audio_BootSubsystem()
{
    int32_t i;

    g_RandomSeed = 0;
    if (!g_bAudioSubsystemBooted)
    {
        g_bAudioSubsystemBooted = 1;
        for (i = 0; i < 10; ++i)
        {
            g_AudioScratchpad[i].entityHandle = 1;
            g_AudioScratchpad[i].sampleId = 132;
            g_AudioScratchpad[i].distance = 0x3FFFFFF;
        }
        Audio_MasterInitializeSystem();
        for (i = 0; i < 5; ++i)
            g_FireAudioEmitters[i].isActive = 0;
        LoadLevelAudioBuffers(1u);
        InitVocalDialogueAudio();
        if (!g_IsDemoTimeLimitActive || g_bDemoTimerOverride)
            Audio_EnsureMusicInitialized();
        g_AudioMuteSystemFlag = 0;
        Audio_SetSFXMasterVolume(g_CurrentSystemMasterVolume);
        if (!g_IsDemoTimeLimitActive || g_bDemoTimerOverride)
        {
            int32_t volume = g_CurrentSystemCDVolume;
            g_CurrentSystemCDVolume = (uint8_t)(volume * 0.8);
            Audio_SetCDMusicVolume(g_CurrentSystemCDVolume, g_CDPlaybackDriveId);
        }
    }
}

//----- (00458D00) --------------------------------------------------------
void Audio_ShutdownCurrent()
{
    if (g_bAudioSubsystemBooted)
    {
        g_bAudioSubsystemBooted = 0;
        Audio_CloseVocalStream();
        Audio_MSS_ReleaseAll();
        Audio_StopRedbook();
    }
}

//----- (00458D20) --------------------------------------------------------
void Audio_ResetAndLoadLevelBuffers(int32_t worldStyleNumber)
{
    AudioEvent* v1; // eax
    AudioEvent* v2; // eax
    int i;

    if (g_bAudioSubsystemBooted)
    {
        for (i = 0; i < 10; ++i)
        {
            g_AudioPool[i].entityHandle = 0;
            g_AudioPool[i].sampleId = 132;
            g_AudioPool[i].distance = 0x3FFFFFF;
        }

        Audio_StopOneShot();
        g_AudioOneShotQueue_Tail = 0;
        g_AudioOneShotQueue_Head = 0;

        for (i = 0; i < 10; ++i)
        {
            g_AudioScratchpad[i].entityHandle = 1;
            g_AudioScratchpad[i].sampleId = 132;
            g_AudioScratchpad[i].distance = 0x3FFFFFF;
        }

        LoadLevelAudioBuffers(worldStyleNumber);
    }
}

