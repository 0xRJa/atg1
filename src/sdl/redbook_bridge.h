#ifndef REDBOOK_BRIDGE_H
#define REDBOOK_BRIDGE_H

#include <stdint.h>

#ifndef AIL_CALL
#define AIL_CALL __stdcall
#endif

/* Widths and signedness follow the AIL_redbook_* prototypes in
   src/game/ail/mss.h (U32/S32), which the game is compiled against. */
void* AIL_CALL AIL_redbook_open(uint32_t drive);
void AIL_CALL AIL_redbook_close(void* cd);
uint32_t AIL_CALL AIL_redbook_status(void* cd);
uint32_t AIL_CALL AIL_redbook_tracks(void* cd);
void AIL_CALL AIL_redbook_track_info(void* cd, uint32_t track, uint32_t* start_msec, uint32_t* end_msec);
uint32_t AIL_CALL AIL_redbook_position(void* cd);
uint32_t AIL_CALL AIL_redbook_play(void* cd, uint32_t start_msec, uint32_t end_msec);
uint32_t AIL_CALL AIL_redbook_stop(void* cd);
int32_t AIL_CALL AIL_redbook_volume(void* cd);
/* Returns the volume now in effect. */
int32_t AIL_CALL AIL_redbook_set_volume(void* cd, int32_t volume);

void RedbookReleasePlayback(void);

#endif
