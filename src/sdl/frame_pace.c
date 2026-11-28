#include "frame_pace.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

static Uint64 g_next_frame_ns;

bool g_Use24FpsFramePace = false;

static bool s_stats_on;
static bool s_vsync_on;
static Uint64 s_last_present_ns;
static Uint64 s_window_start_ns;
static uint32_t s_frames;
static uint32_t s_misses;
static uint32_t s_waits;
static Uint64 s_dt_sum;
static Uint64 s_dt_min;
static Uint64 s_dt_max;
static Uint64 s_wait_sum;
static Uint64 s_hud_sum;
static Uint64 s_hud_max;
static Uint64 s_blit_sum;
static Uint64 s_present_sum;
static Uint64 s_present_max;
static Uint64 s_tail_sum;
static Uint64 s_overshoot_sum;
static bool s_hw_path;

static bool FrameStats_EnvOn(const char* value)
{
    char buf[16];
    size_t i;
    size_t n;

    if (!value || !value[0])
        return false;

    n = strlen(value);
    if (n >= sizeof(buf))
        n = sizeof(buf) - 1;
    for (i = 0; i < n; ++i)
        buf[i] = (char)tolower((uint8_t)value[i]);
    buf[n] = '\0';

    return strcmp(buf, "1") == 0
        || strcmp(buf, "on") == 0
        || strcmp(buf, "true") == 0
        || strcmp(buf, "yes") == 0;
}

static void FrameStats_ResetWindow(Uint64 now)
{
    s_window_start_ns = now;
    s_frames = 0;
    s_misses = 0;
    s_waits = 0;
    s_dt_sum = 0;
    s_dt_min = UINT64_MAX;
    s_dt_max = 0;
    s_wait_sum = 0;
    s_hud_sum = 0;
    s_hud_max = 0;
    s_blit_sum = 0;
    s_present_sum = 0;
    s_present_max = 0;
    s_tail_sum = 0;
    s_overshoot_sum = 0;
}

static double FrameStats_Ms(Uint64 ns)
{
    return (double)ns / 1000000.0;
}

static void FrameStats_Flush(Uint64 now)
{
    double wall_ms;
    double fps;
    double low;
    double avg_dt;
    uint32_t n;

    n = s_frames;
    if (n == 0)
        return;

    wall_ms = FrameStats_Ms(now - s_window_start_ns);
    if (wall_ms < 1.0)
        wall_ms = 1.0;
    fps = (double)n * 1000.0 / wall_ms;
    avg_dt = FrameStats_Ms(s_dt_sum / n);
    low = s_dt_max ? (1000.0 / FrameStats_Ms(s_dt_max)) : 0.0;

    printf(
        "[pace] %uf  %.1f fps  low %.1f  dt %.1fms (min %.1f max %.1f)  "
        "wait %.1fms miss %u/%u (late +%.1fms)  hud %.1fms (max %.1f) blit %.1fms  "
        "present %.1fms (max %.1f) tail %.1fms  vsync=%s %s  pace=%s\n",
        n,
        fps,
        low,
        avg_dt,
        FrameStats_Ms(s_dt_min == UINT64_MAX ? 0 : s_dt_min),
        FrameStats_Ms(s_dt_max),
        s_waits ? FrameStats_Ms(s_wait_sum / s_waits) : 0.0,
        s_misses,
        s_waits,
        s_misses ? FrameStats_Ms(s_overshoot_sum / s_misses) : 0.0,
        FrameStats_Ms(s_hud_sum / n),
        FrameStats_Ms(s_hud_max),
        FrameStats_Ms(s_blit_sum / n),
        FrameStats_Ms(s_present_sum / n),
        FrameStats_Ms(s_present_max),
        FrameStats_Ms(s_tail_sum / n),
        s_vsync_on ? "on" : "off",
        s_hw_path ? "hw" : "sw",
        g_Use24FpsFramePace ? "24" : "23.3");
    fflush(stdout);
}

void Platform_FrameStats_Init(void)
{
    s_stats_on = FrameStats_EnvOn(getenv("ATG_FRAME_STATS"));
    FrameStats_ResetWindow(SDL_GetTicksNS());
    if (s_stats_on)
        printf("[pace] frame stats on (F9 toggle)\n");
}

void Platform_FrameStats_Toggle(void)
{
    s_stats_on = !s_stats_on;
    FrameStats_ResetWindow(SDL_GetTicksNS());
    s_last_present_ns = 0;
    printf("[pace] frame stats %s\n", s_stats_on ? "on" : "off");
}

bool Platform_FrameStats_IsEnabled(void)
{
    return s_stats_on;
}

void Platform_FrameStats_SetVSync(bool enabled)
{
    s_vsync_on = enabled;
}

void Platform_FrameStats_NotePresent(
    uint64_t hud_ns,
    uint64_t blit_ns,
    uint64_t present_ns,
    uint64_t tail_ns,
    bool hw_path)
{
    Uint64 now;
    Uint64 dt;

    if (!s_stats_on)
        return;

    now = SDL_GetTicksNS();
    s_hw_path = hw_path;
    s_hud_sum += hud_ns;
    if (hud_ns > s_hud_max)
        s_hud_max = hud_ns;
    s_blit_sum += blit_ns;
    s_present_sum += present_ns;
    if (present_ns > s_present_max)
        s_present_max = present_ns;
    s_tail_sum += tail_ns;

    if (s_last_present_ns != 0)
    {
        dt = now - s_last_present_ns;
        s_dt_sum += dt;
        if (dt < s_dt_min)
            s_dt_min = dt;
        if (dt > s_dt_max)
            s_dt_max = dt;
        ++s_frames;

        if (s_frames >= 64u || (now - s_window_start_ns) >= 3000000000u)
        {
            FrameStats_Flush(now);
            FrameStats_ResetWindow(now);
        }
    }
    s_last_present_ns = now;
}

static void FrameStats_NoteWait(Uint64 slept_ns, bool missed, Uint64 overshoot_ns)
{
    if (!s_stats_on)
        return;

    s_wait_sum += slept_ns;
    ++s_waits;
    if (missed)
    {
        ++s_misses;
        s_overshoot_sum += overshoot_ns;
    }
}

void Platform_ResetFramePace(void)
{
    g_next_frame_ns = 0;
}

void Platform_FramePace_Toggle24Fps(void)
{
    g_Use24FpsFramePace = !g_Use24FpsFramePace;
    Platform_ResetFramePace();
    printf(
        "[pace] %s (%s)\n",
        g_Use24FpsFramePace ? "24 fps" : "23.3 fps",
        g_Use24FpsFramePace ? "72 Hz x3, ~2.9% fast, 5:1 on 120 Hz" : "original 70 Hz x3");
    fflush(stdout);
}

void Platform_WaitFrameTicks(uint32_t ticks)
{
    Uint64 now;
    Uint64 period;
    Uint64 wait_start;
    bool missed;
    Uint64 overshoot;

    if (ticks == 0)
        return;

    /* 70 Hz: original Miles wait. 72 Hz: 3 ticks = 1/24 s. */
    period = ((Uint64)ticks * 1000000000u) / (g_Use24FpsFramePace ? 72u : 70u);
    wait_start = SDL_GetTicksNS();
    now = wait_start;

    if (g_next_frame_ns == 0)
        g_next_frame_ns = now + period;

    missed = now >= g_next_frame_ns;
    overshoot = missed ? (now - g_next_frame_ns) : 0;

    if (!missed)
        SDL_DelayPrecise(g_next_frame_ns - now);

    /* Arm from the end of this wait, matching counter = 0. A long frame
       skips the delay and starts a fresh period; no catch-up. */
    now = SDL_GetTicksNS();
    g_next_frame_ns = now + period;
    FrameStats_NoteWait(now - wait_start, missed, overshoot);
}
