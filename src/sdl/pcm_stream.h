#ifndef PCM_STREAM_H
#define PCM_STREAM_H

#include <stdint.h>
#include <SDL3/SDL.h>

/* Seekable linear PCM source. One later compressed format can implement the
   same open / read-at / close contract and feed the AIL stream window.
   This is also the only RIFF/WAVE parser on the host side: the virtual CD
   TOC uses it, so track lengths and playback positions share one rate. */

typedef struct PcmReader PcmReader;

/* NULL if the file is missing or not 8/16-bit, 1-2 channel PCM
   (WAVE_FORMAT_EXTENSIBLE with a PCM subformat counts). A data chunk whose
   size is a 0 or 0xFFFFFFFF placeholder, or runs past the end of a truncated
   file, is clamped to the whole frames actually present. */
PcmReader* PcmReader_Open(const char* path);
void PcmReader_Close(PcmReader* reader);

/* Read raw PCM at an absolute offset from the start of the data chunk.
   Short reads at EOF. Only one thread may call this per reader. */
uint32_t PcmReader_ReadAt(PcmReader* reader, uint32_t pcm_offset, void* dst, uint32_t nbytes);
/* Unexpected short read or seek failure on the last ReadAt; same thread only. */
int32_t PcmReader_ReadFailed(const PcmReader* reader);

uint32_t PcmReader_Length(const PcmReader* reader);
/* Bytes per second the play cursor advances: sample rate times frame size. */
int32_t PcmReader_Datarate(const PcmReader* reader);
int32_t PcmReader_FrameBytes(const PcmReader* reader);
/* Length / Datarate in milliseconds, at least 1 for a valid reader. */
uint32_t PcmReader_DurationMs(const PcmReader* reader);
const SDL_AudioSpec* PcmReader_Spec(const PcmReader* reader);

#endif
