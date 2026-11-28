#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include <stdio.h>
#include "game_bridge.h"
#include "stubs.h"
#include "mgl_video.h"
#include "hw_render.h"
#include "settings.h"
#include "campaign.h"
#include "frame_pace.h"
#include "gamepad.h"
#include "debuglog.h"
#include "pause_map.h"
#include "intro_movie.h"
#include "host.h"

#define DEFAULT_WINDOW_WIDTH  640
#define DEFAULT_WINDOW_HEIGHT 480

static bool running = true;
static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
/*
 * SDL3 defaults to vsync off. Windows D3D11 then presents with
 * ALLOW_TEARING, which is obvious on a 60 Hz panel and easy to miss on a
 * high-refresh desktop. Present blocks on vblank when this is true.
 * Mixer wait still caps the tick (70 Hz x3 = 23.3 fps, or 72 Hz x3 = 24 fps
 * via g_Use24FpsFramePace / F8), so vsync only changes game speed if
 * draw+present overshoots that budget.
 *
 * F7 toggles input debug traces. F8 toggles 23.3/24 fps pace. F9 stats.
 * F10 toggles vsync (ApplyPresentVSync()). F11 is fullscreen.
 */
static bool g_EnableVSync = true;
/* What SDL_SetRenderVSync actually left in effect. */
static bool s_vsync_active = false;
static SDL_Texture* display_texture = NULL;
static int32_t texture_w = 0;
static int32_t texture_h = 0;
static int32_t texture_bpp = 0;

static void SyncWindowPixelSize(void)
{
    int32_t w = DEFAULT_WINDOW_WIDTH;
    int32_t h = DEFAULT_WINDOW_HEIGHT;
    if (window)
        SDL_GetWindowSizeInPixels(window, &w, &h);
    MglSdl_NotifyWindowPixelSize(w, h);
}

static SDL_PixelFormat PixelFormatForBpp(int32_t bpp)
{
    return (bpp >= 32) ? SDL_PIXELFORMAT_XRGB8888 : SDL_PIXELFORMAT_RGB565;
}

static bool EnsureDisplayTexture(const GameVideoState* vid)
{
    SDL_PixelFormat format;

    if (!vid || vid->width <= 0 || vid->height <= 0)
        return false;

    if (display_texture
        && texture_w == vid->width
        && texture_h == vid->height
        && texture_bpp == vid->bpp)
    {
        return true;
    }

    if (display_texture)
    {
        SDL_DestroyTexture(display_texture);
        display_texture = NULL;
    }

    format = PixelFormatForBpp(vid->bpp);
    display_texture = SDL_CreateTexture(
        renderer,
        format,
        SDL_TEXTUREACCESS_STREAMING,
        vid->width,
        vid->height);

    if (!display_texture)
    {
        fprintf(stderr, "SDL_CreateTexture Error: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(display_texture, SDL_SCALEMODE_NEAREST);
    texture_w = vid->width;
    texture_h = vid->height;
    texture_bpp = vid->bpp;
    return true;
}

static void ApplyPresentVSync(void)
{
    int32_t interval = g_EnableVSync ? 1 : 0;
    int32_t actual = 0;

    if (!renderer)
        return;
    if (!SDL_SetRenderVSync(renderer, interval))
        fprintf(stderr, "SDL_SetRenderVSync(%d) Error: %s\n", interval, SDL_GetError());
    /* Report what is in effect, not what was requested. */
    if (!SDL_GetRenderVSync(renderer, &actual))
        actual = 0;
    s_vsync_active = actual != 0;
    Platform_FrameStats_SetVSync(s_vsync_active);
}

static void ToggleVSync(void)
{
    g_EnableVSync = !g_EnableVSync;
    ApplyPresentVSync();
    printf("vsync %s\n", s_vsync_active ? "on" : "off");
}

SDL_Window* Host_SdlWindow(void)
{
    return window;
}

SDL_Renderer* Host_SdlRenderer(void)
{
    return renderer;
}

static void RequestAppQuit(void)
{
    if (!running)
        return;

    running = false;
    if (window)
        SDL_HideWindow(window);
    Game_NotifyHostQuit();
}

static void ToggleFullscreen(void)
{
    bool is_fullscreen;

    if (!window)
        return;

    is_fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
    if (!SDL_SetWindowFullscreen(window, !is_fullscreen))
        fprintf(stderr, "SDL_SetWindowFullscreen Error: %s\n", SDL_GetError());
}

void DoPollEvent(void)
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        AtgPauseMap_HandleEvent(window, &event);
        if (event.type == SDL_EVENT_GAMEPAD_ADDED
            || event.type == SDL_EVENT_GAMEPAD_REMOVED
            || event.type == SDL_EVENT_JOYSTICK_ADDED
            || event.type == SDL_EVENT_JOYSTICK_REMOVED)
        {
            uint32_t joystickId = (event.type == SDL_EVENT_JOYSTICK_ADDED
                || event.type == SDL_EVENT_JOYSTICK_REMOVED)
                ? (uint32_t)event.jdevice.which
                : (uint32_t)event.gdevice.which;
            AtgGamepad_OnDevice((uint32_t)event.type, joystickId);
        }

        if (event.type == SDL_EVENT_QUIT
            || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
            RequestAppQuit();
        }
        else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
        {
            int32_t eventType;
            uint8_t ps2Code;

            if (event.key.scancode == SDL_SCANCODE_F7)
            {
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
                    Debug_ToggleInfoLog();
                continue;
            }

            if (event.key.scancode == SDL_SCANCODE_F8)
            {
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
                    Platform_FramePace_Toggle24Fps();
                continue;
            }

            if (event.key.scancode == SDL_SCANCODE_F9)
            {
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
                    Platform_FrameStats_Toggle();
                continue;
            }

            if (event.key.scancode == SDL_SCANCODE_F10)
            {
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
                    ToggleVSync();
                continue;
            }

            if (event.key.scancode == SDL_SCANCODE_F11)
            {
                if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
                    ToggleFullscreen();
                continue;
            }

            eventType = (event.type == SDL_EVENT_KEY_DOWN) ? MGL_EVT_KEYDOWN : MGL_EVT_KEYUP;
            ps2Code = SDLToPS2Scancode(event.key.scancode);

            if (ps2Code > 0)
            {
                /* ASCII must stay 0: Input_GetNextKeyPress (game.c) reports
                   scancodes 0x47-0x53 ('G'..'S') with a zero ASCII byte as
                   extended navigation keys (+256), e.g. arrows 328/331/333/336. */
                PushMGLKeyEvent(eventType, ps2Code, 0);
            }
        }
    }

    /* Re-assert so a later Game_InitializeLevelRuntimeState() cannot clear the exit. */
    if (!running)
        Game_NotifyHostQuit();

    /* Also covers SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: queries the current size. */
    SyncWindowPixelSize();
}

uint8_t* DoRenderPresent(void)
{
    const GameVideoState* vid = Game_GetVideoState();
    uint8_t* pixels = Game_GetFramebuffer();
    int32_t win_w = DEFAULT_WINDOW_WIDTH;
    int32_t win_h = DEFAULT_WINDOW_HEIGHT;
    SDL_FRect dest;

    /* Keep the close button responsive even when gameplay is not polling input. */
    DoPollEvent();

    if (!running || !vid)
        return pixels;

    if (vid->mode_changed)
        Game_AcknowledgeModeChange();

    SDL_GetWindowSizeInPixels(window, &win_w, &win_h);
    if (Hw_TryPresent(win_w, win_h))
        return Game_GetFramebuffer();

    if (!pixels)
        return pixels;

    if (!EnsureDisplayTexture(vid))
        return pixels;

    {
        Uint64 t0 = SDL_GetTicksNS();
        Uint64 t1;
        Uint64 t2;
        Uint64 t3;

        SDL_UpdateTexture(display_texture, NULL, pixels, vid->pitch);

        Hw_LetterboxDest(win_w, win_h, vid->width, vid->height, &dest);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, display_texture, NULL, &dest);
        AtgPauseMap_Draw(renderer, &dest);
        t1 = SDL_GetTicksNS();
        SDL_RenderPresent(renderer);
        t2 = SDL_GetTicksNS();
        t3 = t2;
        Platform_FrameStats_NotePresent(0, t1 - t0, t2 - t1, t3 - t2, false);
    }

    return pixels;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    AtgGamepad_Init();

    window = SDL_CreateWindow(
        "atg1",
        DEFAULT_WINDOW_WIDTH,
        DEFAULT_WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE);

    if (!window)
    {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        AtgGamepad_Shutdown();
        SDL_Quit();
        return 1;
    }

    SDL_SetWindowMinimumSize(window, DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT);
    /* Borderless desktop fullscreen so letterboxing still applies. */
    SDL_SetWindowFullscreenMode(window, NULL);

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer)
    {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        AtgGamepad_Shutdown();
        SDL_Quit();
        return 1;
    }

    ApplyPresentVSync();
    Settings_Load();
    Hw_Init(renderer);
    Platform_FrameStats_Init();
    printf(
        "SDL3 Window Initialized Successfully! (vsync %s, pace %s, F7 input log F8 23.3/24 F9 stats F10 vsync F11 fullscreen)\n",
        s_vsync_active ? "on" : "off",
        g_Use24FpsFramePace ? "24 fps" : "23.3 fps");

    SyncWindowPixelSize();

    pFnGetEvent = DoPollEvent;
    pFnPresent = DoRenderPresent;

    if (!Game_Init())
    {
        Hw_Shutdown();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        AtgGamepad_Shutdown();
        SDL_Quit();
        return 1;
    }

    if (!EnsureDisplayTexture(Game_GetVideoState()))
    {
        Game_Shutdown();
        Hw_Shutdown();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        AtgGamepad_Shutdown();
        SDL_Quit();
        return 1;
    }

    while (running)
    {
        if (!Game_FrameTick(0.016))
            running = false;
        if (Campaign_RestartRequested())
            running = false;
    }

    Game_Shutdown();
    AtgPauseMap_Reset();
    Hw_Shutdown();

    if (display_texture)
        SDL_DestroyTexture(display_texture);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    AtgGamepad_Shutdown();
    SDL_Quit();

    if (Campaign_RestartRequested())
        Campaign_Relaunch();

    return 0;
}
