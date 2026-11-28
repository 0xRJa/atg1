#ifndef AIL_INTERNAL_H
#define AIL_INTERNAL_H

#include <stdint.h>

#ifndef AIL_CALL
#define AIL_CALL __stdcall
#endif

/* Miles volume and pan range (0..127), shared by the SFX and virtual-CD adapters. */
#define AIL_VOL_MAX 127

void* AIL_CALL AIL_open_stream(void* drv, const char* filename, int32_t stream_mem);
/* Virtual CD music has its own volume, independent of the digital SFX driver. */
void* AIL_open_redbook_stream(const char* filename);
void AIL_CALL AIL_close_stream(void* stream);
void AIL_CALL AIL_set_stream_volume(void* stream, int32_t volume);
int32_t AIL_CALL AIL_stream_position(void* stream);
void AIL_CALL AIL_stream_info(void* stream, int32_t* datarate, int32_t* sndtype, int32_t* length, int32_t* memory);

int32_t AIL_stream_ok(void* stream);
/* Nonzero while the stream still produces PCM. With no audio device bound
   nothing pulls the stream, so it ends at its wall-clock length instead. */
int32_t AIL_stream_is_playing(void* stream);
/* Stops producing PCM but keeps what is already queued for the device.
   Nonzero while that queued tail is still being played. */
int32_t AIL_stream_drain(void* stream);
void AIL_end_stream(void* stream);
void AIL_start_stream_range(void* stream, uint32_t start_byte, uint32_t end_byte);

#endif
