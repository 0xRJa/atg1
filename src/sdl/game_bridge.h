#ifndef GAME_BRIDGE_H
#define GAME_BRIDGE_H
#include <stdint.h>
#include <stdbool.h>

// CPU framebuffer dimensions and pitch; GPU world dimensions are independent.
typedef struct {
    int32_t  width;
    int32_t  height;
    int32_t  bpp;            // 16 (menu RGB565) or 32 (gameplay XRGB8888)
    int32_t  pitch;          // bytes per row
    bool     mode_changed;   // true when size or format changed
} GameVideoState;

// --- Lifecycle Functions ---
bool Game_Init(void);
bool Game_FrameTick(double delta_time_sec);
void Game_Shutdown(void);

/* Window close / host quit: unwind menu and in-game loops, then shut down. */
void Game_NotifyHostQuit(void);

// --- Platform Video Buffer Interface ---
const GameVideoState* Game_GetVideoState(void);
void Game_AcknowledgeModeChange(void);
uint8_t* Game_GetFramebuffer(void);

#endif // GAME_BRIDGE_H
