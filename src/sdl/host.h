#ifndef ATG_HOST_H
#define ATG_HOST_H

/* Window and renderer owned by main.c. */
struct SDL_Window;
struct SDL_Renderer;

struct SDL_Window* Host_SdlWindow(void);
struct SDL_Renderer* Host_SdlRenderer(void);

#endif
