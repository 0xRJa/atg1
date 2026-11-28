#ifndef CDAUDIO_H
#define CDAUDIO_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct RedbookTrackBounds
{
	int32_t startSector;
	int32_t endSector;
	int32_t currentPlayheadSector;
} RedbookTrackBounds;

#pragma pack(pop)

/* SDL reserves 15 slots for London; the matching build retains the original 9. */
extern RedbookTrackBounds g_LiveRedbookPlaylistPool[];

void Audio_ShutdownCDVolume();
void __cdecl Audio_IfCdPlayingSetStopped();
void __cdecl Audio_SetUseCdAudio(int a1);
void Audio_ProbeCDRomCapabilities();
bool Game_CDCheck59Minutes();
void Audio_StopRedbook();
void Audio_EnsureMusicInitialized();
void Audio_SetCDMusicVolume(uint8_t volume, uint8_t driveId);
void Audio_StopMusic();
void Audio_CD_StopWithPlaybackBookmark();
void Audio_RestartRedbook();
void Audio_SequenceRedbookTracks();
void Audio_UpdateMusicLifecycle();
char Audio_InitRedbookPlayback();

#endif