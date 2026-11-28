#include "audio.h"
#include "cutscene.h"
#include "ail/mss.h"
#include <stdio.h>
#include "system.h"
#include "../sound.h"
#include <stdlib.h>
#include "../player.h"
#include "../map.h"

/* Original Miles link. Leave ATG_COMP_ALL unset for the SDL host and msvc42 objects. */
#ifdef ATG_COMP_ALL
#pragma comment(lib, "../../../src/game/ail/mss32.lib")
#endif

int g_EnginePitchFreqTable[13] =
{
  18000,
  33000,
  41000,
  48000,
  53000,
  58000,
  62000,
  66000,
  69500,
  72000,
  74000,
  76500,
  77000
};

char s_Sound_DriverEmulated[9] = "Emulated";

char g_hasFileExt_RAW[5] = ".RAW";
char s_VocalCom_BasePath[26] = "..\\GTADATA\\AUDIO\\VOCALCOM";
char g_hasFileExtension_SDT[5] = ".SDT";

char g_bAudioBufferAllocated = '\0';
void* g_AudioVoiceChannelsTable[10];
char* g_AudioStreamBuffer;
char g_IsAudioSystemReady = '\0';
void* g_LoadAudioStreamPlaybackBuffer;

char* g_AudioBlockBaseAddress;

uint8_t g_ActiveVoiceChannelIdx = 0u;
uint8_t g_ActiveSFXChannelIdx = 0u;

void* g_DigitalDriverHandle;

uint8_t G_CutSceneSystemVolume = 100u;

char G_VocalRawFilePathStr[80]; // idb

void* g_SFXSpecialHSampleList[3];
void* g_SFXChannelList[4];
void* g_VoiceChannelList[4];

void* g_ChannelRadioStatic;
void* g_HsampleChannelOneShot;
void* g_HsampleChannelCityAmbient;
void* g_HSampleChannelSirenLoop;

FILE* G_VocalRawFileHandle;

char g_PitchToggleFlag = '\x01';

char* g_VocalStreamBufferOffset;
void* g_VocalStreamBufferWritePtr; // idb

SoundHeader G_VocalAudioIndexTable[71];
SoundHeader G_SFX_Registry[131];

int g_CutsceneDurationMs;
void* g_CutsceneActiveAudioStream;
int g_CutsceneStartTimeMs;

uint8_t g_ChannelRadioStaticVolume;
uint8_t g_CachedSpecialSFXVolumes[3];
uint8_t g_ChannelCityAmbientVolume;
uint8_t g_ChannelOneShotVolume;
uint8_t g_CachedVoiceVolumes[10];

//----- (00420690) --------------------------------------------------------
void Audio_DestroyStreamBuffer()
{
    if (g_bAudioBufferAllocated)
    {
        AIL_mem_free_lock(g_AudioStreamBuffer);
        g_bAudioBufferAllocated = 0;
    }
}
// 78757C: using guessed type int __stdcall AIL_mem_free_lock(_DWORD);

//----- (004206B0) --------------------------------------------------------
void Audio_MasterInitializeSystem()
{
    int i;
    int* v0; // edi
    int sample_handle; // eax
    int* v2; // edi
    int v3; // eax
    PCMWAVEFORMAT v4; // [esp+10h] [ebp-60h] BYREF
    char String1[80]; // [esp+20h] [ebp-50h] BYREF

    if (!g_bAudioBufferAllocated)
    {
        g_AudioStreamBuffer = (char*)AIL_mem_alloc_lock(1113576);
        if (!g_AudioStreamBuffer)
            sys_FatalEngineError(ERR_OUT_OF_MEMORY, 91, 1113576);
        g_bAudioBufferAllocated = 1;
    }
    if (!g_IsAudioSystemReady)
    {
        g_IsAudioSystemReady = 1;
        Audio_SetSfxEnabled(1u);
        AIL_startup();
        v4.wBitsPerSample = 8;
        v4.wf.wFormatTag = 1;
        v4.wf.nBlockAlign = 2;
        v4.wf.nChannels = 2;
        v4.wf.nSamplesPerSec = 22050;
        v4.wf.nAvgBytesPerSec = 44100;
        AIL_set_preference(0, 17);
        AIL_set_preference(15, 0);
        if (AIL_waveOutOpen(&g_DigitalDriverHandle, 0, -1, &v4)
            || (AIL_digital_configuration(g_DigitalDriverHandle, 0, 0, String1),
                !_strnicmp(String1, "Emulated", 8u))
            && (AIL_waveOutClose(g_DigitalDriverHandle),
                AIL_set_preference(15, 1),
                AIL_waveOutOpen(&g_DigitalDriverHandle, 0, -1, &v4)))
        {
            g_IsAudioSystemReady = 0;
            Audio_SetSfxEnabled(0);
        }
        else
        {
            g_LoadAudioStreamPlaybackBuffer = g_AudioStreamBuffer;
            g_AudioBlockBaseAddress = g_AudioStreamBuffer;

            //v0 = g_AudioVoiceChannelsTable;
            //do
            //{
            //    ++v0;
            //    sample_handle = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            //    *(v0 - 1) = sample_handle;
            //    AIL_init_sample(sample_handle);
            //    AIL_set_sample_type(*(v0 - 1), 0, 0);
            //} while (v0 < (int*)&g_AudioStreamBuffer);// // TODO: convert to explicit bound: for (int i = 0; i < 10; ++i)

            //v2 = g_SFXSpecialHSampleList;
            //do
            //{
            //    ++v2;
            //    v3 = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            //    *(v2 - 1) = v3;
            //    AIL_init_sample(v3);
            //    AIL_set_sample_type(*(v2 - 1), 0, 0);
            //} while (v2 < &g_DigitalDriverHandle);    // // TODO: convert to explicit bound: for (int i = 0; i < 3; ++i)

            for (i = 0; i < 10; i++)
            {
                HSAMPLE sample = AIL_allocate_sample_handle(g_DigitalDriverHandle);
                g_AudioVoiceChannelsTable[i] = sample;

                AIL_init_sample(sample);
                AIL_set_sample_type(sample, 0, 0);
            }

            // 2. Initialize Special SFX Sample Handles (3 Channels)
            for (i = 0; i < 3; i++)
            {
                HSAMPLE sample = AIL_allocate_sample_handle(g_DigitalDriverHandle);
                g_SFXSpecialHSampleList[i] = sample;

                AIL_init_sample(sample);
                AIL_set_sample_type(sample, 0, 0);
            }

            g_ChannelRadioStatic = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            AIL_init_sample(g_ChannelRadioStatic);
            AIL_set_sample_type(g_ChannelRadioStatic, 0, 0);
            g_HsampleChannelOneShot = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            AIL_init_sample(g_HsampleChannelOneShot);
            AIL_set_sample_type(g_HsampleChannelOneShot, 0, 0);
            AIL_set_sample_volume(g_HsampleChannelOneShot, 90);
            g_HsampleChannelCityAmbient = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            AIL_init_sample(g_HsampleChannelCityAmbient);
            AIL_set_sample_type(g_HsampleChannelCityAmbient, 0, 0);
            AIL_set_sample_volume(g_HsampleChannelCityAmbient, 127);
            g_HSampleChannelSirenLoop = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            AIL_init_sample(g_HSampleChannelSirenLoop);
            AIL_set_sample_type(g_HSampleChannelSirenLoop, 0, 0);
            AIL_set_sample_volume(g_HSampleChannelSirenLoop, 110);
            AIL_set_sample_loop_count(g_HSampleChannelSirenLoop, 1);
        }
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);
// 787588: using guessed type int __stdcall AIL_set_sample_type(_DWORD, _DWORD, _DWORD);
// 78758C: using guessed type int __stdcall AIL_init_sample(_DWORD);
// 787590: using guessed type int __stdcall AIL_allocate_sample_handle(_DWORD);
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 7875D0: using guessed type int __stdcall AIL_mem_alloc_lock(_DWORD);
// 7875D8: using guessed type int __stdcall AIL_digital_configuration(_DWORD, _DWORD, _DWORD, _DWORD);
// 787618: using guessed type _DWORD __stdcall AIL_startup();
// 78761C: using guessed type int __stdcall AIL_set_preference(_DWORD, _DWORD);

//----- (00420910) --------------------------------------------------------
void Audio_MSS_ReleaseAll()
{
    uint8_t v0; // bl
    int v1; // eax
    uint8_t i; // bl
    int v3; // eax

    v0 = 0;
    if (g_IsAudioSystemReady)
    {
        g_IsAudioSystemReady = 0;
        do
        {
            v1 = v0++;
            AIL_release_sample_handle(g_AudioVoiceChannelsTable[v1]);
        } while (v0 < 0xAu);
        for (i = 0; i < 3u; ++i)
        {
            v3 = i;
            AIL_release_sample_handle(g_SFXSpecialHSampleList[v3]);
        }
        AIL_release_sample_handle(g_ChannelRadioStatic);
        AIL_release_sample_handle(g_HsampleChannelOneShot);
        AIL_release_sample_handle(g_HsampleChannelCityAmbient);
        AIL_release_sample_handle(g_HSampleChannelSirenLoop);
        AIL_waveOutClose(g_DigitalDriverHandle);
    }
    AIL_shutdown();
}
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 787600: using guessed type int __stdcall AIL_release_sample_handle(_DWORD);
// 787614: using guessed type _DWORD __stdcall AIL_shutdown();

//----- (00420990) --------------------------------------------------------
void Audio_InitStreamingMixer(void)
{
    PCMWAVEFORMAT waveFormat;
    char driverName[80];
    int i;

    // 1. Allocate Master Stream Buffer (1.1 MB)
    if (!g_bAudioBufferAllocated)
    {
        g_AudioStreamBuffer = (char*)AIL_mem_alloc_lock(1113576);
        if (!g_AudioStreamBuffer)
        {
            sys_FatalEngineError(ERR_OUT_OF_MEMORY, 91, 1113576);
        }
        g_bAudioBufferAllocated = TRUE;
    }

    if (!g_IsAudioSystemReady)
    {
        g_IsAudioSystemReady = TRUE;
        Audio_SetSfxEnabled(TRUE);

        AIL_startup();

        // 2. Configure Output PCM Format (44.1kHz 16-Bit)
        waveFormat.wf.wFormatTag = 1; // WAVE_FORMAT_PCM
        waveFormat.wf.nChannels = 4;
        waveFormat.wf.nSamplesPerSec = 44100;
        waveFormat.wf.nAvgBytesPerSec = 176400;
        waveFormat.wf.nBlockAlign = 2;
        waveFormat.wBitsPerSample = 16;

        AIL_set_preference(0, 10);  // DIG_MIXER_CHANNELS
        AIL_set_preference(15, 0); // DIG_USE_WAVEOUT preference flag

        // 3. Attempt Primary DirectSound Open
        if (AIL_waveOutOpen(&g_DigitalDriverHandle, NULL, (uint32_t)-1, &waveFormat) != 0)
        {
            g_IsAudioSystemReady = FALSE;
            Audio_SetSfxEnabled(FALSE);
            return;
        }

        // 4. Fallback: Check if DirectSound is using high-latency Emulated mode
        AIL_digital_configuration(g_DigitalDriverHandle, NULL, NULL, driverName);
        if (_strnicmp(driverName, "Emulated", 8) == 0)
        {
            // Close DirectSound and force legacy waveOut
            AIL_waveOutClose(g_DigitalDriverHandle);
            AIL_set_preference(15, 1);

            if (AIL_waveOutOpen(&g_DigitalDriverHandle, NULL, (uint32_t)-1, &waveFormat) != 0)
            {
                g_IsAudioSystemReady = FALSE;
                Audio_SetSfxEnabled(FALSE);
                return;
            }
        }

        // Set base buffer address pointers
        g_LoadAudioStreamPlaybackBuffer = g_AudioStreamBuffer;
        g_AudioBlockBaseAddress = g_AudioStreamBuffer;

        // 5. Initialize 4 SFX Hardware Channels
        for (i = 0; i < 4; i++)
        {
            HSAMPLE sample = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            g_SFXChannelList[i] = sample;

            AIL_init_sample(sample);
            AIL_set_sample_type(sample, 3, 1);
            AIL_set_sample_loop_count(sample, 1);
            AIL_set_sample_volume(sample, 100);
        }

        // 6. Initialize 4 Voice Hardware Channels
        for (i = 0; i < 4; i++)
        {
            HSAMPLE sample = AIL_allocate_sample_handle(g_DigitalDriverHandle);
            g_VoiceChannelList[i] = sample;

            AIL_init_sample(sample);
            AIL_set_sample_type(sample, 1, 1);
            AIL_set_sample_loop_count(sample, 1);
            AIL_set_sample_volume(sample, 100);
        }
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);
// 787588: using guessed type int __stdcall AIL_set_sample_type(_DWORD, _DWORD, _DWORD);
// 78758C: using guessed type int __stdcall AIL_init_sample(_DWORD);
// 787590: using guessed type int __stdcall AIL_allocate_sample_handle(_DWORD);
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 7875D0: using guessed type int __stdcall AIL_mem_alloc_lock(_DWORD);
// 7875D8: using guessed type int __stdcall AIL_digital_configuration(_DWORD, _DWORD, _DWORD, _DWORD);
// 787618: using guessed type _DWORD __stdcall AIL_startup();
// 78761C: using guessed type int __stdcall AIL_set_preference(_DWORD, _DWORD);

//----- (00420B80) --------------------------------------------------------
void Audio_ReleaseAllAndShutdown()
{
    int v0; // eax
    unsigned int v1; // esi
    uint8_t v2; // bl
    int v3; // eax
    uint8_t i; // bl
    int v5; // eax

    v0 = AIL_ms_count();
    if (g_IsAudioSystemReady)
    {
        v1 = v0 + 1000;
        while (AIL_ms_count() < v1)
            ;
        v2 = 0;
        g_IsAudioSystemReady = 0;
        do
        {
            v3 = v2++;
            AIL_release_sample_handle(g_SFXChannelList[v3]);
        } while (v2 < 4u);
        for (i = 0; i < 4u; ++i)
        {
            v5 = i;
            AIL_release_sample_handle(g_VoiceChannelList[v5]);
        }
        AIL_waveOutClose(g_DigitalDriverHandle);
    }
    AIL_shutdown();
}
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 787600: using guessed type int __stdcall AIL_release_sample_handle(_DWORD);
// 787610: using guessed type _DWORD __stdcall AIL_ms_count();
// 787614: using guessed type _DWORD __stdcall AIL_shutdown();

//----- (00420C00) --------------------------------------------------------
char Audio_InitializeDigitalDriver()
{
    PCMWAVEFORMAT v1; // [esp+Ch] [ebp-60h] BYREF
    char String1[80]; // [esp+1Ch] [ebp-50h] BYREF

    AIL_startup();
    v1.wf.nChannels = 2;
    v1.wf.nSamplesPerSec = 22050;
    v1.wf.nAvgBytesPerSec = 44100;
    v1.wf.wFormatTag = 1;
    v1.wf.nBlockAlign = 1;
    v1.wBitsPerSample = 16;
    AIL_set_preference(0, 1);
    AIL_set_preference(15, 0);
    if (!AIL_waveOutOpen(&g_DigitalDriverHandle, 0, -1, &v1))
    {
        AIL_digital_configuration(g_DigitalDriverHandle, 0, 0, String1);
        if (_strnicmp(String1, s_Sound_DriverEmulated, 8u))
            return 1;
        AIL_waveOutClose(g_DigitalDriverHandle);
        AIL_set_preference(15, 1);
        if (!AIL_waveOutOpen(&g_DigitalDriverHandle, 0, -1, &v1))
            return 1;
    }
    g_IsAudioSystemReady = 0;
    Audio_SetSfxEnabled(0);
    return 0;
}
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 7875D8: using guessed type int __stdcall AIL_digital_configuration(_DWORD, _DWORD, _DWORD, _DWORD);
// 787618: using guessed type _DWORD __stdcall AIL_startup();
// 78761C: using guessed type int __stdcall AIL_set_preference(_DWORD, _DWORD);

//----- (00420D00) --------------------------------------------------------
void Video_ShutdownAIL()
{
    AIL_waveOutClose(g_DigitalDriverHandle);
    AIL_shutdown();
}
// 787594: using guessed type int __stdcall AIL_waveOutClose(_DWORD);
// 787614: using guessed type _DWORD __stdcall AIL_shutdown();

//----- (00420D20) --------------------------------------------------------
void Audio_SetSFXMasterVolume(char param_1)
{
    if (g_IsAudioSystemReady)
        AIL_set_digital_master_volume(g_DigitalDriverHandle, param_1);
}
// 78760C: using guessed type int __stdcall AIL_set_digital_master_volume(_DWORD, _DWORD);

//----- (00420D40) --------------------------------------------------------
uint32_t Audio_GetSampleRateHzFromSampleId(int sampleId)
{
    return G_SFX_Registry[sampleId].defaultRateHz;
}

//----- (00420D50) --------------------------------------------------------
void LoadLevelAudioBuffers(uint8_t levelId)
{
    FILE* v1; // eax
    FILE* v2; // esi
    size_t v3; // edi
    FILE* v4; // eax
    FILE* v5; // esi
    char FileName[80]; // [esp+8h] [ebp-F0h] BYREF
    char param_1[80]; // [esp+58h] [ebp-A0h] BYREF
    char Buffer[80]; // [esp+A8h] [ebp-50h] BYREF

    if (g_IsAudioSystemReady)
    {
        sprintf(Buffer, "..\\GTADATA\\AUDIO\\LEVEL%03d", levelId);
        strcpy(FileName, Buffer);
        strcat(FileName, g_hasFileExt_RAW);
        strcpy(param_1, Buffer);
        strcat(param_1, g_hasFileExtension_SDT);
        v1 = fopen(FileName, "rb");
        v2 = v1;
        if (!v1)
        {
            sys_strcpy_to_global_buffer(FileName);
            sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 91, 0);
        }
        fseek(v1, 0, 2);
        v3 = ftell(v2);
        if (v3 > 0x100000)
        {
            sys_strcpy_to_global_buffer(FileName);
            sys_FatalEngineError(ERR_FILE_TOO_LARGE, 91, v3 - 0x100000);
        }
        rewind(v2);
        fread(g_LoadAudioStreamPlaybackBuffer, 1u, v3, v2);
        fclose(v2);
        v4 = fopen(param_1, "rb");
        v5 = v4;
        if (!v4)
        {
            sys_strcpy_to_global_buffer(param_1);
            sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 91, 0);
        }
        fread(G_SFX_Registry, 0xCu, 131u, v4);
        fclose(v5);
    }
}

//----- (00420F30) --------------------------------------------------------
void InitVocalDialogueAudio()
{
    FILE* v0; // eax
    FILE* v1; // esi
    char FileName[80]; // [esp+8h] [ebp-A0h] BYREF
    char Buffer[80]; // [esp+58h] [ebp-50h] BYREF

    if (g_IsAudioSystemReady)
    {
        g_VocalStreamBufferWritePtr = g_AudioStreamBuffer + 0x100000;
        g_VocalStreamBufferOffset = g_AudioStreamBuffer + 0x100000;
        sprintf(Buffer, s_VocalCom_BasePath);
        strcpy(G_VocalRawFilePathStr, Buffer);
        strcat(G_VocalRawFilePathStr, g_hasFileExt_RAW);
        strcpy(FileName, Buffer);
        strcat(FileName, g_hasFileExtension_SDT);
        G_VocalRawFileHandle = fopen(G_VocalRawFilePathStr, "rb");
        if (!G_VocalRawFileHandle)
        {
            sys_strcpy_to_global_buffer(G_VocalRawFilePathStr);
            sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 91, 0);
        }
        v0 = fopen(FileName, "rb");
        v1 = v0;
        if (!v0)
        {
            fclose(G_VocalRawFileHandle);
            sys_strcpy_to_global_buffer(FileName);
            sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 91, 0);
        }
        fread(G_VocalAudioIndexTable, 12u, 71u, v0);
        fclose(v1);
    }
}

//----- (004210C0) --------------------------------------------------------
void Audio_CloseVocalStream()
{
    if (g_IsAudioSystemReady)
        fclose(G_VocalRawFileHandle);
}

//----- (004210E0) --------------------------------------------------------
uint32_t Audio_ScaleThrottleToFrequency(int throttle)
{
    return 25 * (4 * abs(throttle) + 240);
}

//----- (00421100) --------------------------------------------------------
uint32_t Audio_ScaleVelocityToLinearPitch(int velocity)
{
    if (velocity >= 0)
        return 1400 * velocity + 22050;
    else
        return -400 * velocity + 22050;
}

//----- (00421130) --------------------------------------------------------
int Audio_CalculateEnginePitchIndex(int vehicleVelocity)
{
    int v2; // edi
    int v3; // ecx

    if (!vehicleVelocity)
        return g_EnginePitchFreqTable[0];
    if (vehicleVelocity >= 0)
    {
        v3 = vehicleVelocity % 10 + vehicleVelocity / 10 + 1;
        if (v3 >= 12)
            v3 = 12;
        return g_EnginePitchFreqTable[v3];
    }
    else
    {
        v2 = -vehicleVelocity;
        if (-vehicleVelocity >= 12)
            v2 = 12;
        return g_EnginePitchFreqTable[v2];
    }
}

//----- (00421190) --------------------------------------------------------
uint32_t Audio_ScaleVelocityToExplicitGearPitch(int signedVelocity)
{
    if (signedVelocity < 0)
        return 500 * (12 - signedVelocity);
    if (signedVelocity < 8)
        return 333 * signedVelocity + 6000;
    if (signedVelocity < 12)
        return 750 * signedVelocity;
    if (signedVelocity >= 18)
        return 333 * signedVelocity;
    return 500 * signedVelocity;
}

//----- (004211F0) --------------------------------------------------------
uint32_t Audio_ScaleVelocityToSteepLinearPitch(uint32_t signedVehicleVelocity)
{
    return 400 * (5 * abs(signedVehicleVelocity) + 10);
}

//----- (00421210) --------------------------------------------------------
uint32_t Audio_CalculateEngineVolumeScalar(int vehicleVelocity)
{
    int64_t v1; // rax
    double v2; // st7

    if (vehicleVelocity > 0)
    {
        v2 = (double)vehicleVelocity * 1.5 + 40.0;
        if (v2 >= 100.0)
            return (int64_t)100.0;
        return (int64_t)v2;
    }
    else
    {
        LODWORD(v1) = 40;
    }
    return v1;
}

//----- (00421260) --------------------------------------------------------
int Audio_CalculatePitchDelta(int current, int target)
{
    int v2; // eax

    v2 = current - target;
    if (current - target >= 0)
        return v2 / 3000;
    else
        return (int)abs(v2) / -3000;
}

//----- (00421290) --------------------------------------------------------
int Audio_CalculateDistanceAttenuation(int distance)
{
    int v1; // ecx

    v1 = (int)(0x3FFFFFF - abs(distance)) >> 19;
    if (v1 >= 127)
        return 127;
    return v1;
}

//----- (004212B0) --------------------------------------------------------
int Map_QuantizeDeltaToGrid(int value)
{
    return (0x3FFFFFF - value) >> 20;
}

//----- (004212C0) --------------------------------------------------------
void Audio_SetVoicePlaybackRate(int voiceIndex, int sampleRate)
{
    AIL_set_sample_playback_rate(g_AudioVoiceChannelsTable[voiceIndex], sampleRate);
}
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (004212E0) --------------------------------------------------------
void Audio_SetVoicePan(int voiceIndex, int32_t pan)
{
    AIL_set_sample_pan(g_AudioVoiceChannelsTable[voiceIndex], pan);
}
// 787604: using guessed type int __stdcall AIL_set_sample_pan(_DWORD, _DWORD);

//----- (00421300) --------------------------------------------------------
void Audio_SetVoiceVolume(int voiceIndex, int volume)
{
    AIL_set_sample_volume(g_AudioVoiceChannelsTable[voiceIndex], volume);
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);

//----- (00421320) --------------------------------------------------------
void Audio_BindVoiceToSample(int voiceIndex, int sfxID)
{
    AIL_set_sample_address(
        g_AudioVoiceChannelsTable[voiceIndex],
        &g_AudioBlockBaseAddress[G_SFX_Registry[sfxID].sampleOffset],
        G_SFX_Registry[sfxID].sampleLength);
    AIL_set_sample_loop_count(g_AudioVoiceChannelsTable[voiceIndex], 0);
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);

//----- (00421370) --------------------------------------------------------
void Audio_StartVoicePlayback(int param_1)
{
    AIL_start_sample(g_AudioVoiceChannelsTable[param_1]);
}
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);

//----- (00421390) --------------------------------------------------------
void Audio_StopVoice(int voiceIndex)
{
    AIL_end_sample(g_AudioVoiceChannelsTable[voiceIndex]);
}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

//----- (004213B0) --------------------------------------------------------
void Audio_Speical_SetSamplePan(int param_1, int samplePan)
{
    AIL_set_sample_pan(g_SFXSpecialHSampleList[param_1], samplePan);
}
// 787604: using guessed type int __stdcall AIL_set_sample_pan(_DWORD, _DWORD);

//----- (004213D0) --------------------------------------------------------
void Audio_Special_SetSampleVolume(int index, int volume)
{
    AIL_set_sample_volume(g_SFXSpecialHSampleList[index], volume);
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);

//----- (004213F0) --------------------------------------------------------
void Audio_Special_BindSFXToChannel(uint32_t channelIdx, int sfxId)
{
    uint32_t defaultRateHz; // ebx
    int v3; // edx
    char v4; // zf

    AIL_set_sample_address(
        g_SFXSpecialHSampleList[channelIdx],
        &g_AudioBlockBaseAddress[G_SFX_Registry[sfxId].sampleOffset],
        G_SFX_Registry[sfxId].sampleLength);
    AIL_set_sample_loop_count(g_SFXSpecialHSampleList[channelIdx], 1);
    if (channelIdx >= 0x4E)
    {
        AIL_set_sample_playback_rate(g_SFXSpecialHSampleList[channelIdx], G_SFX_Registry[sfxId].defaultRateHz);
    }
    else
    {
        defaultRateHz = G_SFX_Registry[sfxId].defaultRateHz;
        if (defaultRateHz)
        {
            v3 = rand() % (defaultRateHz >> 3);
            v4 = g_PitchToggleFlag == 0;
            if (!g_PitchToggleFlag)
            {
                v3 = -v3;
                v4 = 1;
            }
            g_PitchToggleFlag = v4;
        }
        else
        {
            v3 = 0;
        }
        AIL_set_sample_playback_rate(g_SFXSpecialHSampleList[channelIdx], v3 + G_SFX_Registry[sfxId].defaultRateHz);
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (004214A0) --------------------------------------------------------
bool Audio_Special_IsSamplePlaying(int sfxChannelId)
{
    return AIL_sample_status(g_SFXSpecialHSampleList[sfxChannelId]) == 4;
}
// 7875F4: using guessed type int __stdcall AIL_sample_status(_DWORD);

//----- (004214C0) --------------------------------------------------------
void Audio_Special_StartSample(int param_1)
{
    AIL_start_sample(g_SFXSpecialHSampleList[param_1]);
}
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);

//----- (004214E0) --------------------------------------------------------
void Audio_Special_EndSample(int param_1)
{
    AIL_end_sample(g_SFXSpecialHSampleList[param_1]);
}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

//----- (00421500) --------------------------------------------------------
void Audio_EndAllVoiceSamples(void)
{
    int i;

    for (i = 0; i < 10; ++i)
    {
        AIL_end_sample(g_AudioVoiceChannelsTable[i]);
    }
}
//void Audio_EndAllVoiceSamples()
//{
//    int* v0; // esi
//    int v1; // eax
//
//    v0 = g_AudioVoiceChannelsTable;
//    do
//    {
//        v1 = *v0++;
//        AIL_end_sample(v1);
//    } while (v0 < (int*)&g_AudioStreamBuffer);   // TODO: bounds g_AudioVoiceChannelsTable [10]
//}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

//----- (00421520) --------------------------------------------------------
void Audio_EndAllSpecialSamples(void)
{
    int i;

    for (i = 0; i < 3; ++i)
    {
        AIL_end_sample(g_SFXSpecialHSampleList[i]);
    }
}
//void Audio_EndAllSpecialSamples()
//{
//    int* v0; // esi
//    int v1; // eax
//
//    v0 = g_SFXSpecialHSampleList;
//    do
//    {
//        v1 = *v0++;
//        AIL_end_sample(v1);
//    } while (v0 < &g_DigitalDriverHandle);        // TODO: g_SFXSpecialHSampleList [3]
//}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

//----- (00421540) --------------------------------------------------------
void Audio_Play3DSoundEffect(int worldX, int worldY, int worldZ, int sfxId)
{
    TrackingTargetContext* AttachmentData; // ebp
    int v5; // edi
    int v6; // eax
    int v7; // ecx
    unsigned int v8; // esi
    int v9; // edi
    uint32_t defaultRateHz; // ebp
    int v11; // edx
    char v12; // zf
    uint32_t v13; // ebp

    AttachmentData = Player_GetAttachmentData(g_LocalPlayerId);
    v5 = worldX - AttachmentData->world_pos_x;
    v6 = abs(worldY - AttachmentData->world_pos_y) + abs(v5);
    if (v6 < 0x3FFFFFF)
    {
        v7 = (int)(0x3FFFFFF - abs(v6)) >> 19;
        if (v7 >= 127)
            v7 = 127;
        v8 = (int64_t)((double)(unsigned int)v7 * 0.5);
        if (Map_CheckVerticalVisibility(worldX, worldY, AttachmentData->world_pos_z_delta))
            v8 >>= 1;
        v9 = (v5 + 0x3FFFFFF) >> 20;
        defaultRateHz = G_SFX_Registry[sfxId].defaultRateHz;
        if (defaultRateHz)
        {
            v11 = rand() % (defaultRateHz >> 3);
            v12 = g_PitchToggleFlag == 0;
            if (!g_PitchToggleFlag)
            {
                v11 = -v11;
                v12 = 1;
            }
            v13 = G_SFX_Registry[sfxId].defaultRateHz;
            g_PitchToggleFlag = v12;
            defaultRateHz = v11 + v13;
        }
        AIL_set_sample_address(
            g_ChannelRadioStatic,
            &g_AudioBlockBaseAddress[G_SFX_Registry[sfxId].sampleOffset],
            G_SFX_Registry[sfxId].sampleLength);
        AIL_set_sample_loop_count(g_ChannelRadioStatic, 1);
        AIL_set_sample_playback_rate(g_ChannelRadioStatic, defaultRateHz);
        AIL_set_sample_pan(g_ChannelRadioStatic, v9);
        AIL_set_sample_volume(g_ChannelRadioStatic, v8);
        AIL_start_sample(g_ChannelRadioStatic);
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787604: using guessed type int __stdcall AIL_set_sample_pan(_DWORD, _DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (004216A0) --------------------------------------------------------
void Audio_PlayOneShotFixed(int sfxId)
{
    AIL_set_sample_address(
        g_HsampleChannelOneShot,
        &g_AudioBlockBaseAddress[G_SFX_Registry[sfxId].sampleOffset],
        G_SFX_Registry[sfxId].sampleLength);
    AIL_set_sample_loop_count(g_HsampleChannelOneShot, 1);
    AIL_set_sample_playback_rate(g_HsampleChannelOneShot, 6000);
    AIL_start_sample(g_HsampleChannelOneShot);
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421710) --------------------------------------------------------
void Audio_SetCityAmbientChannelPan(int pan)
{
    AIL_set_sample_pan(g_HsampleChannelCityAmbient, pan);
}
// 787604: using guessed type int __stdcall AIL_set_sample_pan(_DWORD, _DWORD);

//----- (00421730) --------------------------------------------------------
void Audio_SetCityAmbientChannelVolume(int param_1)
{
    AIL_set_sample_volume(g_HsampleChannelCityAmbient, param_1);
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);

//----- (00421750) --------------------------------------------------------
uint8_t Audio_IsAmbientChannelPlaying()
{
    return AIL_sample_status(g_HsampleChannelCityAmbient) == 4;
}
// 7875F4: using guessed type int __stdcall AIL_sample_status(_DWORD);

//----- (00421770) --------------------------------------------------------
void Audio_StreamVocalDialogue(int vocalId)
{
    uint32_t sampleLength; // edi
    uint32_t v2; // esi
    int v3; // edx
    char v4; // zf
    uint32_t defaultRateHz; // eax

    if (g_IsAudioSystemReady)
    {
        sampleLength = G_VocalAudioIndexTable[vocalId].sampleLength;
        if (fseek(G_VocalRawFileHandle, G_VocalAudioIndexTable[vocalId].sampleOffset, 0))
        {
            sys_strcpy_to_global_buffer(G_VocalRawFilePathStr);
            sys_FatalEngineError(ERR_FILE_TOO_LARGE, 91, 0);
        }
        if (fread(g_VocalStreamBufferWritePtr, 1u, sampleLength, G_VocalRawFileHandle) != sampleLength)
        {
            sys_strcpy_to_global_buffer(G_VocalRawFilePathStr);
            sys_FatalEngineError(ERR_FILE_TOO_LARGE, 91, 0);
        }
    }
    AIL_set_sample_address(
        g_HsampleChannelCityAmbient,
        g_VocalStreamBufferOffset,
        G_VocalAudioIndexTable[vocalId].sampleLength);
    AIL_set_sample_loop_count(g_HsampleChannelCityAmbient, 1);
    if (vocalId <= 29)
    {
        defaultRateHz = G_VocalAudioIndexTable[vocalId].defaultRateHz;
    }
    else
    {
        v2 = G_VocalAudioIndexTable[vocalId].defaultRateHz;
        if (v2)
        {
            v3 = rand() % (v2 >> 3);
            v4 = g_PitchToggleFlag == 0;
            if (!g_PitchToggleFlag)
            {
                v3 = -v3;
                v4 = 1;
            }
            g_PitchToggleFlag = v4;
        }
        else
        {
            v3 = 0;
        }
        defaultRateHz = v3 + G_VocalAudioIndexTable[vocalId].defaultRateHz;
    }
    AIL_set_sample_playback_rate(g_HsampleChannelCityAmbient, defaultRateHz);
    AIL_start_sample(g_HsampleChannelCityAmbient);
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421890) --------------------------------------------------------
void Audio_PlayOneShot(int sfxId)
{
    AIL_set_sample_address(
        g_HsampleChannelOneShot,
        &g_AudioBlockBaseAddress[G_SFX_Registry[sfxId].sampleOffset],
        G_SFX_Registry[sfxId].sampleLength);
    AIL_set_sample_loop_count(g_HsampleChannelOneShot, 1);
    AIL_set_sample_playback_rate(g_HsampleChannelOneShot, 5000);
    AIL_start_sample(g_HsampleChannelOneShot);
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421900) --------------------------------------------------------
void Audio_PlaySoundEffect(int sfxId)
{
    uint32_t defaultRateHz; // ebp
    char* v2; // esi
    int v3; // edx
    char v4; // zf
    uint32_t v5; // ebp
    int v6; // eax
    uint32_t sampleLength; // [esp-4h] [ebp-14h]

    defaultRateHz = G_SFX_Registry[sfxId].defaultRateHz;
    v2 = &g_AudioBlockBaseAddress[G_SFX_Registry[sfxId].sampleOffset];
    if (defaultRateHz)
    {
        v3 = rand() % (defaultRateHz >> 3);
        v4 = g_PitchToggleFlag == 0;
        if (!g_PitchToggleFlag)
        {
            v3 = -v3;
            v4 = 1;
        }
        v5 = G_SFX_Registry[sfxId].defaultRateHz;
        g_PitchToggleFlag = v4;
        defaultRateHz = v3 + v5;
    }
    sampleLength = G_SFX_Registry[sfxId].sampleLength;
    if (sfxId <= 2)
    {
        g_ActiveSFXChannelIdx = (g_ActiveSFXChannelIdx + 1) % 4;
        AIL_set_sample_address(g_SFXChannelList[g_ActiveSFXChannelIdx], v2, sampleLength);
        AIL_set_sample_loop_count(g_SFXChannelList[g_ActiveSFXChannelIdx], 1);
        AIL_set_sample_playback_rate(g_SFXChannelList[g_ActiveSFXChannelIdx], defaultRateHz);
        AIL_set_sample_pan(g_SFXChannelList[g_ActiveSFXChannelIdx], 64);
        AIL_start_sample(g_SFXChannelList[g_ActiveSFXChannelIdx]);
    }
    else
    {
        g_ActiveVoiceChannelIdx = (g_ActiveVoiceChannelIdx + 1) % 4;
        AIL_set_sample_address(g_VoiceChannelList[g_ActiveVoiceChannelIdx], v2, sampleLength);
        AIL_set_sample_loop_count(g_VoiceChannelList[g_ActiveVoiceChannelIdx], 1);
        AIL_set_sample_playback_rate(g_VoiceChannelList[g_ActiveVoiceChannelIdx], G_SFX_Registry[sfxId].defaultRateHz);
        v6 = rand();
        AIL_set_sample_pan(g_VoiceChannelList[g_ActiveVoiceChannelIdx], v6 % 32 + 64);
        AIL_start_sample(g_VoiceChannelList[g_ActiveVoiceChannelIdx]);
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787604: using guessed type int __stdcall AIL_set_sample_pan(_DWORD, _DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421AA0) --------------------------------------------------------
char Audio_IsAnySoundPlaying()
{
    uint8_t i; // bl
    uint8_t v1; // bl

    for (i = 0; i < 4u; ++i)
    {
        if (AIL_sample_status(g_VoiceChannelList[i]) == 4)
            return 1;
    }
    v1 = 0;
    while (AIL_sample_status(g_SFXChannelList[v1]) != 4)
    {
        if (++v1 >= 4u)
            return 0;
    }
    return 1;
}
// 7875F4: using guessed type int __stdcall AIL_sample_status(_DWORD);

//----- (00421AF0) --------------------------------------------------------
bool Audio_IsOneShotChannelPlaying()
{
    return AIL_sample_status(g_HsampleChannelOneShot) == 4;
}
// 7875F4: using guessed type int __stdcall AIL_sample_status(_DWORD);

//----- (00421B10) --------------------------------------------------------
void Audio_StopOneShot()
{
    AIL_end_sample(g_HsampleChannelOneShot);
}
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);

// MANUALLY ADDED
void Audio_EndHSampleCityAmbient() 
{
    AIL_end_sample(g_HsampleChannelCityAmbient);
}

//----- (00421B30) --------------------------------------------------------
void Audio_PlayRadioStaticSample(int sampleId)
{
    if (g_IsAudioSystemReady)
    {
        AIL_end_sample(g_HSampleChannelSirenLoop);
        AIL_set_sample_address(
            g_HSampleChannelSirenLoop,
            &g_AudioBlockBaseAddress[G_SFX_Registry[sampleId].sampleOffset],
            G_SFX_Registry[sampleId].sampleLength);
        AIL_set_sample_playback_rate(g_HSampleChannelSirenLoop, G_SFX_Registry[sampleId].defaultRateHz);
        AIL_set_sample_volume(g_HSampleChannelSirenLoop, 70);
        AIL_start_sample(g_HSampleChannelSirenLoop);
    }
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875F8: using guessed type int __stdcall AIL_end_sample(_DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421BB0) --------------------------------------------------------
void Audio_PlayProceduralTextChatter(char* textString)
{
    int v1; // esi
    int v2; // eax
    uint32_t sampleOffset; // ecx
    char* v4; // esi
    unsigned int v5; // edx
    unsigned int v6; // kr04_4

    if (g_IsAudioSystemReady)
    {
        v1 = rand() % 15;
        v2 = rand();
        sampleOffset = G_SFX_Registry[v1 + 79].sampleOffset;
        v4 = &g_AudioBlockBaseAddress[sampleOffset];
        v5 = G_SFX_Registry[v2 % 15 + 109].sampleOffset - sampleOffset;
        v6 = strlen(textString) + 1;
        if (v6 - 1 >= 0x28)
        {
            if (v6 - 1 < 0x5A)
                v5 = 2 * (v5 / 3);
        }
        else
        {
            v5 /= 3u;
        }
        AIL_set_sample_address(g_HSampleChannelSirenLoop, v4, v5);
        AIL_set_sample_loop_count(g_HSampleChannelSirenLoop, 1);
        AIL_set_sample_playback_rate(g_HSampleChannelSirenLoop, 16000);
        AIL_set_sample_volume(g_HSampleChannelSirenLoop, 60);
        AIL_start_sample(g_HSampleChannelSirenLoop);
    }
}
// 787580: using guessed type int __stdcall AIL_set_sample_loop_count(_DWORD, _DWORD);
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);
// 7875DC: using guessed type int __stdcall AIL_set_sample_address(_DWORD, _DWORD, _DWORD);
// 7875FC: using guessed type int __stdcall AIL_start_sample(_DWORD);
// 787608: using guessed type int __stdcall AIL_set_sample_playback_rate(_DWORD, _DWORD);

//----- (00421C90) --------------------------------------------------------
void Audio_MuteAllSfxChannels()
{
    uint8_t i; // bl
    int v1; // eax
    uint8_t j; // bl
    int v3; // eax

    for (i = 0; i < 0xAu; ++i)
    {
        v1 = i;
        AIL_set_sample_volume(g_AudioVoiceChannelsTable[v1], 0);
    }
    for (j = 0; j < 3u; ++j)
    {
        v3 = j;
        AIL_set_sample_volume(g_SFXSpecialHSampleList[v3], 0);
    }
    AIL_set_sample_volume(g_ChannelRadioStatic, 0);
    AIL_set_sample_volume(g_HsampleChannelOneShot, 0);
    AIL_set_sample_volume(g_HsampleChannelCityAmbient, 0);
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);

//----- (00421CF0) --------------------------------------------------------
void Audio_RestoreAllSfxVolumes()
{
    uint8_t i; // bl
    int v1; // eax
    uint8_t j; // bl
    int v3; // eax

    for (i = 0; i < 10u; ++i)
    {
        v1 = i;
        AIL_set_sample_volume(g_AudioVoiceChannelsTable[v1], g_CachedVoiceVolumes[v1]);
    }
    for (j = 0; j < 3u; ++j)
    {
        v3 = j;
        AIL_set_sample_volume(g_SFXSpecialHSampleList[v3], g_CachedSpecialSFXVolumes[v3]);
    }
    AIL_set_sample_volume(g_ChannelRadioStatic, g_ChannelRadioStaticVolume);
    AIL_set_sample_volume(g_HsampleChannelOneShot, g_ChannelOneShotVolume);
    AIL_set_sample_volume(g_HsampleChannelCityAmbient, g_ChannelCityAmbientVolume);
}
// 787584: using guessed type int __stdcall AIL_set_sample_volume(_DWORD, _DWORD);

//----- (00421D70) --------------------------------------------------------
void Audio_PlayCutsceneAudioTrack(uint8_t cutsceneId)
{
    void* v1; // eax
    int v2; // [esp+4h] [ebp-58h] BYREF
    int v3; // [esp+8h] [ebp-54h] BYREF
    char Buffer[80]; // [esp+Ch] [ebp-50h] BYREF

    if (g_IsAudioSystemReady)
    {
        sprintf(Buffer, "..\\GTADATA\\AUDIO\\%d.WAV", cutsceneId);
        v1 = AIL_open_stream(g_DigitalDriverHandle, Buffer, 0);
        g_CutsceneActiveAudioStream = v1;
        if (v1)
        {
            AIL_stream_info(v1, &v3, 0, &v2, 0);
            g_CutsceneDurationMs = 500 * v2 / v3;
            g_CutsceneStartTimeMs = AIL_ms_count();
            AIL_set_stream_volume(g_CutsceneActiveAudioStream, G_CutSceneSystemVolume);
            AIL_start_stream(g_CutsceneActiveAudioStream);
        }
    }
}
// 7875E4: using guessed type int __stdcall AIL_open_stream(_DWORD, _DWORD, _DWORD);
// 7875E8: using guessed type int __stdcall AIL_stream_info(_DWORD, _DWORD, _DWORD, _DWORD, _DWORD);
// 7875EC: using guessed type int __stdcall AIL_set_stream_volume(_DWORD, _DWORD);
// 7875F0: using guessed type int __stdcall AIL_start_stream(_DWORD);
// 787610: using guessed type _DWORD __stdcall AIL_ms_count();

// Original platform entry 00421E40, shared tail of Audio_CloseCutsceneStream_Wrapped.
void Audio_CloseCutsceneStream()
{
    if (g_IsAudioSystemReady)
        AIL_close_stream(g_CutsceneActiveAudioStream);
}

// Original platform entry 00421E60, shared tail of Audio_GetCutsceneSyncPosition_Wrapped.
int32_t Audio_GetCutsceneTimeIndex()
{
    if (g_IsAudioSystemReady)
    {
        if (AIL_stream_status(g_CutsceneActiveAudioStream) != 4)
            return -1;
        return 250 * AIL_stream_position(g_CutsceneActiveAudioStream) / 22050;
    }
    return -2;
}

//----- (00421EB0) --------------------------------------------------------
void Audio_SetCutsceneSystemVolume(uint8_t volume)
{
    G_CutSceneSystemVolume = volume;
}

// 7875A0: using guessed type int __stdcall AIL_register_timer(_DWORD);
// 7875A4: using guessed type int __stdcall AIL_set_timer_frequency(_DWORD, _DWORD);
// 7875A8: using guessed type int __stdcall AIL_start_timer(_DWORD);

// 787598: using guessed type int __stdcall AIL_stop_timer(_DWORD);
// 78759C: using guessed type int __stdcall AIL_release_timer_handle(_DWORD);

// 787574: using guessed type int __stdcall AIL_close_stream(_DWORD);

// 787578: using guessed type int __stdcall AIL_stream_position(_DWORD);
// 7875D4: using guessed type int __stdcall AIL_stream_status(_DWORD);