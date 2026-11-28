#ifndef STUBS_H
#define STUBS_H

#include <stdint.h>
#include <SDL3/SDL.h>

extern uint8_t* (*pFnPresent)(void);
extern void (*pFnGetEvent)(void);

/* InputEvent.eventType values produced by the SDL keyboard adapter. */
#define MGL_EVT_KEYDOWN 1
#define MGL_EVT_KEYUP   4

// Expose these so main.c can feed keypresses to stubs.c
void PushMGLKeyEvent(int32_t eventType, uint8_t ps2Scancode, uint8_t asciiChar);
uint8_t SDLToPS2Scancode(SDL_Scancode scancode);

#endif // STUBS_H
