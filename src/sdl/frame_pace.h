#ifndef FRAME_PACE_H
#define FRAME_PACE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Remaining-time wait for N ticks of a 70 Hz (original ~23.3 fps) or 72 Hz
   (24 fps) clock. 3/72 s is exact 24 fps; 5:1 on a 120 Hz panel. Sleeps then
   spins via SDL_DelayPrecise; does not catch up after a long frame. */
void Platform_WaitFrameTicks(uint32_t ticks);

/* Next wait will occupy a full N-tick period (original counter = 0). */
void Platform_ResetFramePace(void);

/* false = original 70 Hz (3 ticks = 23.333 fps). true = 72 Hz (3 ticks = 24 fps).
   24 fps is ~2.9% fast vs the 1997 wait. F8 toggles; default is original. */
extern bool g_Use24FpsFramePace;

void Platform_FramePace_Toggle24Fps(void);

void Platform_FrameStats_Init(void);
void Platform_FrameStats_Toggle(void);
bool Platform_FrameStats_IsEnabled(void);
/* The vsync state actually in effect, not merely the one requested. */
void Platform_FrameStats_SetVSync(bool enabled);

/* hud_ns: hardware HUD scan and upload plus re-clearing the drawn CPU HUD rows
 * (0 on the software path). blit_ns: texture updates and copies before present.
 * present_ns: SDL_RenderPresent (vsync wait lives here). tail_ns: frame-state
 * bookkeeping after present on the hardware path; 0 on the software path. */
void Platform_FrameStats_NotePresent(
    uint64_t hud_ns,
    uint64_t blit_ns,
    uint64_t present_ns,
    uint64_t tail_ns,
    bool hw_path);

#ifdef __cplusplus
}
#endif

#endif
