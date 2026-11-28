#ifndef ATG_PAUSE_MAP_H
#define ATG_PAUSE_MAP_H

#include <SDL3/SDL.h>

/* Host-only UI. No mission arrow slots, script state, or game input changes. */
void AtgPauseMap_Reset(void);
void AtgPauseMap_NoteGameFrame(void);
void AtgPauseMap_DrawWaypoint(void);
void AtgPauseMap_HandleEvent(SDL_Window* window, const SDL_Event* event);
void AtgPauseMap_Draw(SDL_Renderer* renderer, const SDL_FRect* game_rect);

#endif
