#include "intro_movie.h"
#include "host.h"

#include "smk.h"
#include "campaign.h"
#include "game_bridge.h"
#include "gamepad.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

static const bool s_play_intro_movie = true;

static const char k_retail_movie[] = "..\\gtadata\\movie.smk";

/* Longest single sleep between input polls while waiting for a frame. */
#define MOVIE_POLL_SLICE_NS (10u * SDL_NS_PER_MS)

static int32_t file_readable(const char* path)
{
    FILE* fp = fopen(path, "rb");
    if (!fp)
        return 0;
    fclose(fp);
    return 1;
}

/* 0 keep playing, 1 skip, 2 quit. */
static int32_t PollMovie(void)
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        /* Hot-plug events are consumed here, so hand them to the same
           handler the main event loop uses or the device would be missed. */
        if (event.type == SDL_EVENT_GAMEPAD_ADDED || event.type == SDL_EVENT_GAMEPAD_REMOVED)
            AtgGamepad_OnDevice((uint32_t)event.type, (uint32_t)event.gdevice.which);
        else if (event.type == SDL_EVENT_JOYSTICK_ADDED || event.type == SDL_EVENT_JOYSTICK_REMOVED)
            AtgGamepad_OnDevice((uint32_t)event.type, (uint32_t)event.jdevice.which);

        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
            return 2;
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            return 1;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode != SDL_SCANCODE_LALT)
            return 1;
    }
    return 0;
}

static void FitRect(float box_x, float box_y, float box_w, float box_h, float content_w, float content_h, SDL_FRect* dst)
{
    float scale_x;
    float scale_y;
    float scale;
    float dw;
    float dh;

    if (content_w < 1.0f)
        content_w = 1.0f;
    if (content_h < 1.0f)
        content_h = 1.0f;
    scale_x = box_w / content_w;
    scale_y = box_h / content_h;
    scale = (scale_x < scale_y) ? scale_x : scale_y;
    dw = content_w * scale;
    dh = content_h * scale;
    dst->w = dw;
    dst->h = dh;
    dst->x = box_x + (box_w - dw) * 0.5f;
    dst->y = box_y + (box_h - dh) * 0.5f;
}

static SmkFile* OpenStartupMovie(void)
{
    /* Smk_Open uses plain fopen, so remap and host-spell into local buffers
       (not Campaign_MapPath's shared static, which other calls overwrite). */
    char mapped_buf[CAMPAIGN_PATH_SIZE];
    char mapped_host[CAMPAIGN_PATH_SIZE];
    char retail_host[CAMPAIGN_PATH_SIZE];
    const char* mapped = Campaign_MapPathTo(k_retail_movie, mapped_buf, sizeof(mapped_buf));
    const char* retail = Campaign_HostPath(k_retail_movie, retail_host, sizeof(retail_host));
    bool remapped = strcmp(mapped, k_retail_movie) != 0;
    SmkFile* smk = NULL;

    mapped = Campaign_HostPath(mapped, mapped_host, sizeof(mapped_host));
    if (file_readable(mapped))
        smk = Smk_Open(mapped);
    if (!smk && remapped && file_readable(retail))
        smk = Smk_Open(retail);
    return smk;
}

void Host_PlayIntroMovie(void)
{
    SDL_Window* window = Host_SdlWindow();
    SDL_Renderer* renderer = Host_SdlRenderer();
    SmkFile* smk;
    SDL_Texture* texture = NULL;
    SDL_AudioDeviceID device = 0;
    SDL_AudioStream* stream = NULL;
    uint32_t* rgb = NULL;
    uint32_t width;
    uint32_t height;
    uint64_t frame_ns;
    uint64_t shown = 0;
    uint64_t clock0;
    int32_t action = 0;

    if (!s_play_intro_movie || !window || !renderer)
        return;

    smk = OpenStartupMovie();
    if (!smk)
        return;

    width = Smk_Width(smk);
    height = Smk_Height(smk);
    frame_ns = SDL_US_TO_NS(Smk_FrameUs(smk));
    if (width == 0 || height == 0) {
        Smk_Close(smk);
        return;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, (int)width, (int)height);
    rgb = (uint32_t*)malloc((size_t)width * height * sizeof(uint32_t));
    if (!texture || !rgb) {
        SDL_DestroyTexture(texture);
        free(rgb);
        Smk_Close(smk);
        return;
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    if (Smk_HasAudio(smk)) {
        SDL_AudioSpec spec;

        if (!SDL_WasInit(SDL_INIT_AUDIO))
            SDL_InitSubSystem(SDL_INIT_AUDIO);
        spec.format = (Smk_AudioBits(smk) == 16) ? SDL_AUDIO_S16LE : SDL_AUDIO_U8;
        spec.channels = (int)Smk_AudioChannels(smk);
        spec.freq = (int)Smk_AudioRate(smk);
        device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
        if (device) {
            stream = SDL_CreateAudioStream(&spec, NULL);
            if (!stream || !SDL_BindAudioStream(device, stream)) {
                SDL_DestroyAudioStream(stream);
                stream = NULL;
                SDL_CloseAudioDevice(device);
                device = 0;
            } else {
                SDL_ResumeAudioDevice(device);
            }
        }
    }

    /* Frame n is due at clock0 + n * frame time, computed from the start
       each time, so rounding never accumulates across frames. */
    clock0 = SDL_GetTicksNS();
    while (Smk_Next(smk)) {
        const uint8_t* index = Smk_Pixels(smk);
        const uint8_t* palette = Smk_Palette(smk);
        const uint8_t* audio;
        uint32_t audio_bytes = 0;
        uint32_t n = width * height;
        uint32_t i;
        int win_w = 640; /* SDL_GetWindowSizeInPixels out-parameters */
        int win_h = 480;
        SDL_FRect canvas;
        SDL_FRect dest;
        uint64_t target;

        for (i = 0; i < n; i++) {
            uint32_t color = (uint32_t)index[i] * 3;
            rgb[i] = 0xFF000000u
                | ((uint32_t)palette[color] << 16)
                | ((uint32_t)palette[color + 1] << 8)
                | (uint32_t)palette[color + 2];
        }
        SDL_UpdateTexture(texture, NULL, rgb, (int)(width * sizeof(uint32_t)));

        SDL_GetWindowSizeInPixels(window, &win_w, &win_h);
        FitRect(0.0f, 0.0f, (float)win_w, (float)win_h, 640.0f, 480.0f, &canvas);
        FitRect(canvas.x, canvas.y, canvas.w, canvas.h, (float)width, (float)height, &dest);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, NULL, &dest);
        SDL_RenderPresent(renderer);

        audio = Smk_Audio(smk, &audio_bytes);
        if (stream && audio && audio_bytes)
            SDL_PutAudioStreamData(stream, audio, (int)audio_bytes);

        shown++;
        action = PollMovie();
        if (action)
            break;

        target = clock0 + shown * frame_ns;
        for (;;) {
            uint64_t now = SDL_GetTicksNS();
            uint64_t left;

            if (now >= target)
                break;
            left = target - now;
            action = PollMovie();
            if (action)
                break;
            SDL_DelayNS(left > MOVIE_POLL_SLICE_NS ? MOVIE_POLL_SLICE_NS : left);
        }
        if (action)
            break;
    }

    if (action == 2)
        Game_NotifyHostQuit();

    if (stream) {
        SDL_UnbindAudioStream(stream);
        SDL_DestroyAudioStream(stream);
    }
    if (device)
        SDL_CloseAudioDevice(device);
    SDL_DestroyTexture(texture);
    free(rgb);
    Smk_Close(smk);
}
