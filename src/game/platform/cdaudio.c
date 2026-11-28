#include "cdaudio.h"
#include "ail/mss.h"
#include "../vehicle.h"
#include "../player.h"
#include "../game.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign.h"
#include "campaign_music.h"
#endif

#include "audio.h"
#include "../sound.h"

#include <time.h>

/* Music slot/mode constants. Retail values are fixed; the SDL build reads the
   active campaign's profile (gta_uk.exe 00414840/00414DB0/00414ED0 for London). */
#ifdef ATG_ENHANCEMENTS
#define CD_ONFOOT_INDEX   (Campaign_GetMusicConfig()->onFootIndex)
#define CD_ONFOOT_MODE    (Campaign_GetMusicConfig()->onFootMode)
#define CD_INITIAL_MODE   (Campaign_GetMusicConfig()->initialMode)
#define CD_PLAYLIST_COUNT (Campaign_GetMusicConfig()->playlistCount)
#define CD_MENU_TOC_INDEX (Campaign_GetMusicConfig()->menuTocIndex)
#define CD_TOC_OFFSET     (Campaign_GetMusicConfig()->tocOffset)
#else
#define CD_ONFOOT_INDEX   8
#define CD_ONFOOT_MODE    10
#define CD_INITIAL_MODE   5
#define CD_PLAYLIST_COUNT 9
#define CD_MENU_TOC_INDEX 1
/* TOC entry 0 is the CD-ROM data track and entry 1 is the menu track. */
#define CD_TOC_OFFSET     2
#endif

char g_IsMusicSystemReady = '\0';
int g_PlaybackModeTrackMatrix[9][3] =
{
  { 6, 3, 2 },
  { 4, 0, 1 },
  { 1, 3, 2 },
  { 0, 1, 4 },
  { 3, 6, 4 },
  { 2, 0, 6 },
  { 5, 5, 5 },
  { 7, 7, 7 },
  { 8, 8, 8 }
};

char G_RedbookTrackSelector = '\x01';
int G_ActiveRedbookTrackIndex = 1;
int g_CDAudioEngineState = 0;
#ifdef ATG_ENHANCEMENTS
/* gta_uk.exe 0055E880: London radio profiles extend through 39. */
uint8_t g_PlaybackModeStepCounters[40] = { 0 };
#else
uint8_t g_PlaybackModeStepCounters[12] = { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u };
#endif
int G_RedbookPlaybackMode = 5;

#if defined(ATG_FIXES) || defined(ATG_ENHANCEMENTS)
/* Car-radio track for a playback mode, replacing the inline 004C19A8 matrix read. */
static int32_t Audio_RadioMatrixTrack(int32_t playbackMode)
{
    uint32_t mode = (uint32_t)playbackMode;
#ifdef ATG_FIXES
    uint32_t step;
#endif

#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 00414DB0 indexes the 40-profile table at 004F7170. */
    if (Campaign_IsLondon())
        return Campaign_LondonRadioTrack(playbackMode, mode < 40u ? g_PlaybackModeStepCounters[mode] : 0);
#endif
#ifdef ATG_FIXES
    /* 004C19A8 table is 9 rows. radio 9 (Liberty bikes) indexed the following BSS
       (g_bUseCdAudio, G_RedbookTrackSelector, G_ActiveRedbookTrackIndex) -> 0,1,1. */
    if (mode < 9u)
    {
        step = g_PlaybackModeStepCounters[mode];
        if (step >= 3u)
            step %= 3u;
        return g_PlaybackModeTrackMatrix[mode][step];
    }
    if (mode < 12u)
        step = (uint32_t)g_PlaybackModeStepCounters[mode] % 3u;
    else
        step = 0;
    return (step == 0) ? 0 : 1;
#else
    return g_PlaybackModeTrackMatrix[mode][g_PlaybackModeStepCounters[mode]];
#endif
}
#endif
int g_DefaultCDVolume = 0;
char g_bCdAudioEnabled = '\x01';
char G_RedbookSyncTimer = '\x19';

int g_CDAudioHandle;
int g_CDRomDriveNumber;
#ifdef ATG_ENHANCEMENTS
/* gta_uk.exe 0055E308..0055E3BB: 15 entries. Runtime retail still uses 9. */
RedbookTrackBounds g_LiveRedbookPlaylistPool[15];
#else
RedbookTrackBounds g_LiveRedbookPlaylistPool[9];
#endif
int g_StartTrack1;
int g_EndTrack1;
int g_AudioTrack1StartSector;
uint8_t g_TotalAudioTracks;
RedbookTrackBounds g_TrackInfoTable[99];

//----- (00471050) --------------------------------------------------------
void Audio_EnsureMusicInitialized()
{
    if (!g_IsMusicSystemReady)
        g_IsMusicSystemReady = Audio_InitRedbookPlayback() != 0;
}

//----- (00471070) --------------------------------------------------------
/* gta_uk.exe 004147D0: shutdown uses the slot 14 on-foot bookmark exception. */
void Audio_StopRedbook()
{
    int v0; // edx
    int v1; // eax

    if (g_IsMusicSystemReady)
    {
        g_IsMusicSystemReady = 0;
        v0 = g_CDAudioEngineState;
        if (g_CDAudioEngineState)
        {
            if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
            {
                v1 = 0;
                if (g_CDAudioEngineState)
                {
                    v1 = AIL_redbook_position(g_CDAudioHandle);
                    v0 = g_CDAudioEngineState;
                }
                if (g_bUseCdAudio)
                {
                    g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v1;
                }
                else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
                {
                    g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v1;
                }
                if (v0 == 2 || v0 == 4)
                    AIL_redbook_stop(g_CDAudioHandle);
            }
            g_CDAudioEngineState = 1;
        }
        AIL_redbook_stop(g_CDAudioHandle);
        g_CDAudioEngineState = 0;
        AIL_redbook_close(g_CDAudioHandle);
        if (G_RedbookTrackSelector)
            G_RedbookTrackSelector = 0;
    }
}
// 787570: using guessed type int __stdcall AIL_redbook_position(_DWORD);
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);
// 7875C4: using guessed type int __stdcall AIL_redbook_close(_DWORD);

//todo: need to objdiff
//----- (00471140) --------------------------------------------------------
/* gta_uk.exe 00414840: 15 slots, CD2-first playlist, menu CD3 and initial mode 37. */
char Audio_InitRedbookPlayback()
{
    time_t firstTime;
    time_t secondTime;
    uint32_t seed;
    uint8_t track;
    uint32_t startSector;
    uint32_t endSector;
    int32_t slot;
    int32_t playableTracks;
    RedbookTrackBounds* entry;

    firstTime = time(NULL);
    secondTime = time(NULL);
    G_ActiveRedbookTrackIndex = 0;
    G_RedbookPlaybackMode = CD_INITIAL_MODE;
    seed = (uint32_t)(firstTime * secondTime);

    for (slot = 0; slot < CD_PLAYLIST_COUNT; ++slot)
    {
        g_LiveRedbookPlaylistPool[slot].startSector = 0;
        g_LiveRedbookPlaylistPool[slot].endSector = 0;
        g_LiveRedbookPlaylistPool[slot].currentPlayheadSector = 0;
    }

    AIL_startup();
    g_CDAudioHandle = AIL_redbook_open(g_CDRomDriveNumber);
    if (!g_CDAudioHandle)
    {
        Audio_SetRedbookDeviceReady(0);
        if (g_bCdAudioEnabled)
            g_bCdAudioEnabled = 0;
        return 0;
    }
    if (!AIL_redbook_status(g_CDAudioHandle))
    {
        Audio_SetRedbookDeviceReady(0);
        AIL_redbook_close(g_CDAudioHandle);
        return 0;
    }
    g_TotalAudioTracks = AIL_redbook_tracks(g_CDAudioHandle);
    if (g_TotalAudioTracks < 3)
    {
        Audio_SetRedbookDeviceReady(0);
        AIL_redbook_close(g_CDAudioHandle);
        return 0;
    }

    for (track = 0; track < g_TotalAudioTracks; ++track)
    {
        AIL_redbook_track_info(g_CDAudioHandle, track + 1, &startSector, &endSector);
        g_TrackInfoTable[track].startSector = startSector;
        g_TrackInfoTable[track].endSector = endSector;
        g_TrackInfoTable[track].currentPlayheadSector = startSector;
    }
    for (track = g_TotalAudioTracks; track < 99; ++track)
    {
        g_TrackInfoTable[track].startSector = 0;
        g_TrackInfoTable[track].endSector = 0;
        g_TrackInfoTable[track].currentPlayheadSector = 0;
    }

    g_StartTrack1 = g_TrackInfoTable[CD_MENU_TOC_INDEX].startSector;
    g_EndTrack1 = g_TrackInfoTable[CD_MENU_TOC_INDEX].endSector;
    g_AudioTrack1StartSector = g_TrackInfoTable[CD_MENU_TOC_INDEX].startSector;
    playableTracks = g_TotalAudioTracks - CD_TOC_OFFSET;

    for (slot = 0; slot < CD_PLAYLIST_COUNT; ++slot)
    {
        entry = &g_TrackInfoTable[slot % playableTracks + CD_TOC_OFFSET];
        /* Retail stores the bounds before rejecting an empty or reversed track (0047130E). */
        g_LiveRedbookPlaylistPool[slot].startSector = entry->startSector;
        g_LiveRedbookPlaylistPool[slot].endSector = entry->endSector;
        startSector = g_LiveRedbookPlaylistPool[slot].startSector;
        endSector = g_LiveRedbookPlaylistPool[slot].endSector;
        if (endSector <= startSector)
        {
            Audio_SetRedbookDeviceReady(0);
            AIL_redbook_close(g_CDAudioHandle);
            return 0;
        }
        /* Start each track at a random sector so music does not always begin at its start. */
        g_LiveRedbookPlaylistPool[slot].currentPlayheadSector = seed % (endSector - startSector) + startSector;
    }

    g_LiveRedbookPlaylistPool[CD_ONFOOT_INDEX].currentPlayheadSector =
        g_LiveRedbookPlaylistPool[CD_ONFOOT_INDEX].startSector;
    Audio_SetRedbookDeviceReady(1);
    g_CDAudioEngineState = 1;
    return 1;
}
// 7875B8: using guessed type int __stdcall AIL_redbook_open(_DWORD);
// 7875BC: using guessed type int __stdcall AIL_redbook_status(_DWORD);
// 7875C4: using guessed type int __stdcall AIL_redbook_close(_DWORD);
// 7875C8: using guessed type int __stdcall AIL_redbook_tracks(_DWORD);
// 7875CC: using guessed type int __stdcall AIL_redbook_track_info(_DWORD, _DWORD, _DWORD, _DWORD);
// 787618: using guessed type _DWORD __stdcall AIL_startup();

//----- (00471380) --------------------------------------------------------
void Audio_SetCDMusicVolume(uint8_t volume, uint8_t driveId)
{
    /* The retail cdecl ABI retains the drive ID alongside the Miles handle. */
    AIL_redbook_set_volume(g_CDAudioHandle, volume);
}
// 7875B0: using guessed type int __stdcall AIL_redbook_set_volume(_DWORD, _DWORD);

//----- (004713A0) --------------------------------------------------------
/* gta_uk.exe 00414CB0 -> 00414B50: do not bookmark on-foot slot 14. */
void Audio_StopMusic()
{
    int v0; // edx
    int v1; // eax
    int v2; // esi

    v0 = g_CDAudioEngineState;
    if (g_CDAudioEngineState)
    {
        if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
        {
            if (g_CDAudioEngineState)
            {
                v1 = AIL_redbook_position(g_CDAudioHandle);
                v2 = g_CDAudioHandle;
                v0 = g_CDAudioEngineState;
            }
            else
            {
                v1 = 0;
                v2 = g_CDAudioHandle;
            }
            if (g_bUseCdAudio)
            {
                g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v1;
            }
            else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
            {
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v1;
            }
            if (v0 == 2 || v0 == 4)
                AIL_redbook_stop(v2);
        }
        g_CDAudioEngineState = 1;
    }
}
// 787570: using guessed type int __stdcall AIL_redbook_position(_DWORD);
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);

//----- (00471430) --------------------------------------------------------
/* gta_uk.exe 00414B50: preserve stations but restart on-foot slot 14 from its beginning. */
void Audio_CD_StopWithPlaybackBookmark()
{
    int v0; // edx
    int v1; // eax
    int v2; // esi

    v0 = g_CDAudioEngineState;
    if (g_CDAudioEngineState)
    {
        if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
        {
            if (g_CDAudioEngineState)
            {
                v1 = AIL_redbook_position(g_CDAudioHandle);
                v2 = g_CDAudioHandle;
                v0 = g_CDAudioEngineState;
            }
            else
            {
                v1 = 0;
                v2 = g_CDAudioHandle;
            }
            if (g_bUseCdAudio)
            {
                g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v1;
            }
            else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
            {
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v1;
            }
            if (v0 == 2 || v0 == 4)
                AIL_redbook_stop(v2);
        }
        g_CDAudioEngineState = 1;
    }
}
// 787570: using guessed type int __stdcall AIL_redbook_position(_DWORD);
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);

//----- (00471550) --------------------------------------------------------
void Audio_RestartRedbook()
{
    if (g_CDAudioEngineState)
    {
        if (AIL_redbook_status(g_CDAudioHandle) == 3)
        {
            if (G_RedbookTrackSelector)
            {
                if (!AIL_redbook_play(
                    g_CDAudioHandle,
                    g_LiveRedbookPlaylistPool[0].startSector,
                    g_LiveRedbookPlaylistPool[0].endSector))
                    g_CDAudioEngineState = 0;
            }
            else if (!AIL_redbook_play(g_CDAudioHandle, g_StartTrack1, g_EndTrack1))
            {
                g_CDAudioEngineState = 0;
            }
        }
    }
}
// 7875B4: using guessed type int __stdcall AIL_redbook_play(_DWORD, _DWORD, _DWORD);
// 7875BC: using guessed type int __stdcall AIL_redbook_status(_DWORD);

//----- (004715D0) --------------------------------------------------------
/* gta_uk.exe 00414DB0: on-foot mode 38/slot 14; car profiles use 004F7170. */
void Audio_SequenceRedbookTracks()
{
    int16_t TargetVehiclePoolIndex; // ax
    VehicleEntityMaster* v1; // eax
    int v2; // esi
    int v3; // eax
    int v4; // eax

    if (g_bUseCdAudio)
    {
        if (g_CDAudioEngineState != 2 && g_CDAudioEngineState != 4 && g_CDAudioEngineState)
        {
            if (g_bUseCdAudio)
            {
                if (!AIL_redbook_play(
                    g_CDAudioHandle,
                    g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector,
                    g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].endSector))
                    goto LABEL_56;
            }
            else if (!AIL_redbook_play(
                g_CDAudioHandle,
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector,
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].endSector))
            {
                goto LABEL_56;
            }
            if (G_RedbookPlaybackMode == CD_ONFOOT_MODE)
                g_CDAudioEngineState = 4;
            else
                g_CDAudioEngineState = 2;
        }
    }
    else if (Player_GetVehicleInteractionState(g_LocalPlayerId))
    {
        if (g_CDAudioEngineState != 4)
        {
            G_RedbookPlaybackMode = CD_ONFOOT_MODE;
            if (g_CDAudioEngineState)
            {
                if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
                {
                    v4 = 0;
                    if (g_CDAudioEngineState)
                        v4 = AIL_redbook_position(g_CDAudioHandle);
                    if (g_bUseCdAudio)
                    {
                        g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v4;
                    }
                    else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
                    {
                        g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v4;
                    }
                    if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
                        AIL_redbook_stop(g_CDAudioHandle);
                }
                g_CDAudioEngineState = 1;
            }
            if (g_CDAudioEngineState)
            {
                G_ActiveRedbookTrackIndex = CD_ONFOOT_INDEX;
                if (g_bUseCdAudio)
                {
                    if (!AIL_redbook_play(
                        g_CDAudioHandle,
                        g_TrackInfoTable[CD_ONFOOT_INDEX + 1].currentPlayheadSector,
                        g_TrackInfoTable[CD_ONFOOT_INDEX + 1].endSector))
                        goto LABEL_56;
                }
                else if (!AIL_redbook_play(
                    g_CDAudioHandle,
                    g_LiveRedbookPlaylistPool[CD_ONFOOT_INDEX].currentPlayheadSector,
                    g_LiveRedbookPlaylistPool[CD_ONFOOT_INDEX].endSector))
                {
                    goto LABEL_56;
                }
                if (G_RedbookPlaybackMode == CD_ONFOOT_MODE)
                    g_CDAudioEngineState = 4;
                else
                    g_CDAudioEngineState = 2;
            }
        }
    }
    else if (g_CDAudioEngineState != 2)
    {
        TargetVehiclePoolIndex = Player_GetTargetVehiclePoolIndex(g_LocalPlayerId);
        v1 = Vehicle_GetFromId(TargetVehiclePoolIndex);
        if (!v1->despawn_countdown_timer)
        {
            G_RedbookPlaybackMode = v1->pCarStaticData->radio;
#if defined(ATG_FIXES) || defined(ATG_ENHANCEMENTS)
            v2 = Audio_RadioMatrixTrack(G_RedbookPlaybackMode);
#else
            v2 = g_PlaybackModeTrackMatrix[G_RedbookPlaybackMode][g_PlaybackModeStepCounters[G_RedbookPlaybackMode]];
#endif
            if (g_CDAudioEngineState)
            {
                if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
                {
                    v3 = 0;
                    if (g_CDAudioEngineState)
                        v3 = AIL_redbook_position(g_CDAudioHandle);
                    if (g_bUseCdAudio)
                    {
                        g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v3;
                    }
                    else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
                    {
                        g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v3;
                    }
                    if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
                        AIL_redbook_stop(g_CDAudioHandle);
                }
                g_CDAudioEngineState = 1;
                G_ActiveRedbookTrackIndex = v2;
                if (g_bUseCdAudio)
                {
                    if (!AIL_redbook_play(
                        g_CDAudioHandle,
                        g_TrackInfoTable[v2 + 1].currentPlayheadSector,
                        g_TrackInfoTable[v2 + 1].endSector))
                        goto LABEL_56;
                }
                else if (!AIL_redbook_play(
                    g_CDAudioHandle,
                    g_LiveRedbookPlaylistPool[v2].currentPlayheadSector,
                    g_LiveRedbookPlaylistPool[v2].endSector))
                {
                    goto LABEL_56;
                }
                if (G_RedbookPlaybackMode == CD_ONFOOT_MODE)
                    g_CDAudioEngineState = 4;
                else
                    g_CDAudioEngineState = 2;
            }
        }
    }
LABEL_56:
    if (G_RedbookSyncTimer-- < 0)
    {
        G_RedbookSyncTimer = 25;
        if ((g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4) && AIL_redbook_status(g_CDAudioHandle) == 3)
        {
            if (g_bUseCdAudio)
            {
                g_TrackInfoTable[G_ActiveRedbookTrackIndex].currentPlayheadSector = g_TrackInfoTable[G_ActiveRedbookTrackIndex].startSector;
                G_ActiveRedbookTrackIndex = (G_ActiveRedbookTrackIndex + 1) % (g_TotalAudioTracks - 1);
            }
            else
            {
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].startSector;
            }
            if (g_CDAudioEngineState)
            {
                if (g_bUseCdAudio)
                {
                    if (!AIL_redbook_play(
                        g_CDAudioHandle,
                        g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector,
                        g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].endSector))
                        return;
                }
                else if (!AIL_redbook_play(
                    g_CDAudioHandle,
                    g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector,
                    g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].endSector))
                {
                    return;
                }
                if (G_RedbookPlaybackMode == CD_ONFOOT_MODE)
                    g_CDAudioEngineState = 4;
                else
                    g_CDAudioEngineState = 2;
            }
        }
    }
}
// 787570: using guessed type int __stdcall AIL_redbook_position(_DWORD);
// 7875B4: using guessed type int __stdcall AIL_redbook_play(_DWORD, _DWORD, _DWORD);
// 7875BC: using guessed type int __stdcall AIL_redbook_status(_DWORD);
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);

//----- (00471A30) --------------------------------------------------------
/* gta_uk.exe 00414ED0: F6 exclusions 38/39/3/24 and the 40-profile matrix. */
void Audio_UpdateMusicLifecycle()
{
    int v0; // edi
    int v1; // esi
    int v2; // eax
    int v3; // ecx
    int v4; // ecx
    uint8_t v5; // al
    unsigned int v6; // edx
    int v7; // esi
    int v8; // eax
    int v9; // ecx
    int v10; // edx
    int(__stdcall * v11)(int, int, int); // edi
    int v12; // eax
    int v13; // eax
    int v14; // edx
    bool v15; // zf
    int v16; // eax
    int v17; // eax
    int v18; // edx
    int v19; // eax
    int v20; // eax
    char v21; // dl
    int v22; // esi
    int v23; // edx

    if (!g_IsMusicSystemReady || Game_CheckPauseMenuState())
        return;
    v0 = g_bUseCdAudio;
    if (g_bUseCdAudio)
    {
        v14 = G_ActiveRedbookTrackIndex;
        v7 = g_CDAudioEngineState;
        v15 = g_CDAudioEngineState == 0;
        g_TrackInfoTable[G_ActiveRedbookTrackIndex].currentPlayheadSector = g_TrackInfoTable[G_ActiveRedbookTrackIndex].startSector;
        if (v15)
        {
            v9 = g_CDAudioHandle;
        }
        else
        {
            if (v7 != 2 && v7 != 4)
                goto LABEL_41;
            if (v7)
            {
                v16 = AIL_redbook_position(g_CDAudioHandle);
                v9 = g_CDAudioHandle;
                v14 = G_ActiveRedbookTrackIndex;
                v7 = g_CDAudioEngineState;
                v0 = g_bUseCdAudio;
            }
            else
            {
                v16 = 0;
                v9 = g_CDAudioHandle;
            }
            if (v0)
            {
                g_TrackInfoTable[v14 + 1].currentPlayheadSector = v16;
            }
            else if (v14 != CD_ONFOOT_INDEX)
            {
                g_LiveRedbookPlaylistPool[v14].currentPlayheadSector = v16;
            }
            if (v7 == 2 || v7 == 4)
            {
                v17 = AIL_redbook_stop(v9);
                v9 = g_CDAudioHandle;
                v14 = G_ActiveRedbookTrackIndex;
                v0 = g_bUseCdAudio;
                if (v17 == 3)
                    LABEL_41:
                v9 = g_CDAudioHandle;
            }
            v7 = 1;
        }
        g_CDAudioEngineState = v7;
        v18 = (v14 + 1) % (g_TotalAudioTracks - 1);
        G_ActiveRedbookTrackIndex = v18;
        if (v7)
        {
            if (v0)
            {
                v11 = AIL_redbook_play;
                v20 = AIL_redbook_play(v9, g_TrackInfoTable[v18 + 1].currentPlayheadSector, g_TrackInfoTable[v18 + 1].endSector);
                v9 = g_CDAudioHandle;
                v7 = g_CDAudioEngineState;
                if (!v20)
                    goto LABEL_51;
            }
            else
            {
                v11 = AIL_redbook_play;
                v19 = AIL_redbook_play(
                    v9,
                    g_LiveRedbookPlaylistPool[v18].currentPlayheadSector,
                    g_LiveRedbookPlaylistPool[v18].endSector);
                v9 = g_CDAudioHandle;
                v7 = g_CDAudioEngineState;
                if (!v19)
                    goto LABEL_51;
            }
            v7 = G_RedbookPlaybackMode == CD_ONFOOT_MODE ? 4 : 2;
            goto LABEL_51;
        }
    LABEL_50:
        v11 = AIL_redbook_play;
        goto LABEL_51;
    }
#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 00414ED0: fixed-track profiles cannot be changed with F6. */
    if (!Campaign_MusicAllowsStationChange(G_RedbookPlaybackMode))
#else
    if (G_RedbookPlaybackMode == 6
        || G_RedbookPlaybackMode == 7
        || G_RedbookPlaybackMode == 10
        || G_RedbookPlaybackMode == 8)
#endif
    {
        return;
    }
    v1 = g_CDAudioEngineState;
    if (g_CDAudioEngineState)
    {
        if (g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4)
        {
            if (g_CDAudioEngineState)
            {
                v2 = AIL_redbook_position(g_CDAudioHandle);
                v3 = g_CDAudioHandle;
                v1 = g_CDAudioEngineState;
                v0 = g_bUseCdAudio;
            }
            else
            {
                v2 = 0;
                v3 = g_CDAudioHandle;
            }
            if (v0)
            {
                g_TrackInfoTable[G_ActiveRedbookTrackIndex + 1].currentPlayheadSector = v2;
            }
            else if (G_ActiveRedbookTrackIndex != CD_ONFOOT_INDEX)
            {
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = v2;
            }
            if (v1 == 2 || v1 == 4)
                AIL_redbook_stop(v3);
        }
        g_CDAudioEngineState = 1;
    }
    Audio_PlayRandomRadioStatic();
    v4 = G_RedbookPlaybackMode;
    v5 = g_PlaybackModeStepCounters[G_RedbookPlaybackMode] + 1;
    g_PlaybackModeStepCounters[G_RedbookPlaybackMode] = v5;
    v6 = v5 % 3u;
    v7 = g_CDAudioEngineState;
    g_PlaybackModeStepCounters[v4] = v5 % 3u;
    v8 = v4;
    v9 = g_CDAudioHandle;
#if defined(ATG_FIXES) || defined(ATG_ENHANCEMENTS)
    (void)v6;
    v10 = Audio_RadioMatrixTrack(v8);
#else
    v10 = g_PlaybackModeTrackMatrix[v8][v6];
#endif
    if (!v7)
        goto LABEL_50;
    G_ActiveRedbookTrackIndex = v10;
    if (!g_bUseCdAudio)
    {
        v11 = AIL_redbook_play;
        v12 = AIL_redbook_play(
            g_CDAudioHandle,
            g_LiveRedbookPlaylistPool[v10].currentPlayheadSector,
            g_LiveRedbookPlaylistPool[v10].endSector);
        v9 = g_CDAudioHandle;
        v7 = g_CDAudioEngineState;
        if (!v12)
            goto LABEL_51;
        goto LABEL_27;
    }
    v11 = AIL_redbook_play;
    v13 = AIL_redbook_play(
        g_CDAudioHandle,
        g_TrackInfoTable[v10 + 1].currentPlayheadSector,
        g_TrackInfoTable[v10 + 1].endSector);
    v9 = g_CDAudioHandle;
    v7 = g_CDAudioEngineState;
    if (v13)
        LABEL_27:
    v7 = G_RedbookPlaybackMode == CD_ONFOOT_MODE ? 4 : 2;
LABEL_51:
    g_CDAudioEngineState = v7;
    v21 = G_RedbookSyncTimer--;
    if (v21 < 0)
    {
        G_RedbookSyncTimer = 25;
        if ((v7 == 2 || v7 == 4) && AIL_redbook_status(v9) == 3)
        {
            v22 = g_bUseCdAudio;
            v23 = G_ActiveRedbookTrackIndex;
            if (g_bUseCdAudio)
            {
                g_TrackInfoTable[G_ActiveRedbookTrackIndex].currentPlayheadSector = g_TrackInfoTable[G_ActiveRedbookTrackIndex].startSector;
                v23 = (v23 + 1) % (g_TotalAudioTracks - 1);
            }
            else
            {
                g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].currentPlayheadSector = g_LiveRedbookPlaylistPool[G_ActiveRedbookTrackIndex].startSector;
            }
            G_ActiveRedbookTrackIndex = v23;
            if (g_CDAudioEngineState)
            {
                if (v22)
                {
                    if (!v11(
                        g_CDAudioHandle,
                        g_TrackInfoTable[v23 + 1].currentPlayheadSector,
                        g_TrackInfoTable[v23 + 1].endSector))
                        return;
                }
                else if (!v11(
                    g_CDAudioHandle,
                    g_LiveRedbookPlaylistPool[v23].currentPlayheadSector,
                    g_LiveRedbookPlaylistPool[v23].endSector))
                {
                    return;
                }
                if (G_RedbookPlaybackMode == CD_ONFOOT_MODE)
                    g_CDAudioEngineState = 4;
                else
                    g_CDAudioEngineState = 2;
            }
        }
    }
}
// 787570: using guessed type int __stdcall AIL_redbook_position(_DWORD);
// 7875B4: using guessed type int __stdcall AIL_redbook_play(_DWORD, _DWORD, _DWORD);
// 7875BC: using guessed type int __stdcall AIL_redbook_status(_DWORD);
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);

//----- (00471E30) --------------------------------------------------------
void __cdecl Audio_IfCdPlayingSetStopped()
{
    if ((g_CDAudioEngineState == 2 || g_CDAudioEngineState == 4) && AIL_redbook_stop(g_CDAudioHandle) == 3)
        g_CDAudioEngineState = 3;
}
// 7875C0: using guessed type int __stdcall AIL_redbook_stop(_DWORD);

//----- (00471E60) --------------------------------------------------------
void __cdecl Audio_SetUseCdAudio(int a1)
{
    g_bUseCdAudio = a1 != 0;
}

//----- (00471E80) --------------------------------------------------------
void Audio_ProbeCDRomCapabilities()
{
    int v0; // eax

    AIL_startup();
    v0 = AIL_redbook_open(g_CDRomDriveNumber);
    g_CDAudioHandle = v0;
    if (v0)
    {
        g_CDAudioHandle = v0;
        g_DefaultCDVolume = AIL_redbook_volume(v0);
        AIL_redbook_close(g_CDAudioHandle);
        AIL_shutdown();
    }
    else
    {
        Audio_SetRedbookDeviceReady(0);
    }
}
// 7875AC: using guessed type int __stdcall AIL_redbook_volume(_DWORD);
// 7875B8: using guessed type int __stdcall AIL_redbook_open(_DWORD);
// 7875C4: using guessed type int __stdcall AIL_redbook_close(_DWORD);
// 787614: using guessed type _DWORD __stdcall AIL_shutdown();
// 787618: using guessed type _DWORD __stdcall AIL_startup();

//----- (00471EE0) --------------------------------------------------------
void Audio_ShutdownCDVolume()
{
    if (g_CDAudioHandle)
        AIL_redbook_set_volume(g_CDAudioHandle, g_DefaultCDVolume);
}
// 7875B0: using guessed type int __stdcall AIL_redbook_set_volume(_DWORD, _DWORD);

//----- (00471F00) --------------------------------------------------------
bool Game_CDCheck59Minutes()
{
    /* Retail reads the last playlist slot (8). The SDL build uses the active profile's
       last slot; host adaptation, no gta_uk.exe counterpart verified. */
    return (g_LiveRedbookPlaylistPool[CD_PLAYLIST_COUNT - 1].endSector - g_LiveRedbookPlaylistPool[0].startSector) / 60000u == 59;
}

// 7875B4: using guessed type int __stdcall AIL_redbook_play(_DWORD, _DWORD, _DWORD);
// 7875BC: using guessed type int __stdcall AIL_redbook_status(_DWORD);
// 7875E0: using guessed type int __stdcall AIL_service_stream(_DWORD, _DWORD);
