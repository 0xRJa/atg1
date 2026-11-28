#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <SDL3/SDL.h>

#ifndef AIL_CALL
#define AIL_CALL __stdcall
#endif

/* The exported AIL_* definitions below follow the Miles prototypes in
   src/game/ail/mss.h, which the game code is compiled against. That header is
   not included here: it #errors outside Win32 and pulls in windows.h and
   mmsystem.h, wraps its whole body in #pragma pack(1), spells S32/U32 as
   long (a conflicting redeclaration against int32_t/uint32_t in C), and uses
   opaque HSAMPLE/HSTREAM/HDIGDRIVER pointer types where this adapter uses
   void*. Keep widths, signedness, and AIL_CALL in step with it by hand. */

#include "ail_internal.h"
#include "pcm_stream.h"
#include "redbook_bridge.h"
#include "platform/cdaudio.h"
#include "globals.h"
#include "sound.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign.h"
#endif

/* Miles 3.x sample status (mss.h). Game tests SMP_PLAYING == 4. */
#define SMP_DONE    0x0002
#define SMP_PLAYING 0x0004

/* Miles PCM format flags (mss.h DIG_F_*), used by sample types and stream info. */
#define DIG_F_16BITS_MASK  1
#define DIG_F_STEREO_MASK  2
#define DIG_F_MONO_8       0
#define DIG_F_STEREO_8     DIG_F_STEREO_MASK

#define AIL_PAN_CENTER        64
#define AIL_NOMINAL_RATE      22050
#define AIL_REGISTRY_INITIAL  32
#define AIL_FEED_CHUNK_FRAMES 1024
#define AIL_OUT_FRAME_BYTES   4      /* every SDL stream takes stereo S16 */
#define AIL_PREFEED_FRAMES    512    /* rendered at start so output begins at once */
#define AIL_DRAIN_PAD_MS      40u    /* device latency allowance after the last frame */
/* AIL_digital_configuration format: the 8-bit stereo output the game requests. */
#define AIL_DRIVER_FORMAT     DIG_F_STEREO_8

#define AIL_STREAM_DEFAULT_MEMORY 32768
#define AIL_STREAM_MIN_WINDOW      (128u * 1024u)
#define AIL_STREAM_PRIME_MS        500

/*
 * Lock order: SDL stream lock (SDL_LockAudioStream), then sample->lock.
 * SDL holds the stream lock while it runs AIL_AudioStreamGetCallback, which
 * takes sample->lock, so main-thread code that renders or clears takes the
 * stream lock first. A file stream's filler_lock is never held together with
 * either, and the stream lock is dropped while waiting for the filler so the
 * device thread is never stalled behind a disk read.
 */

typedef struct AIL_Stream AIL_Stream;

typedef struct AIL_Sample {
    SDL_AudioStream* stream;
    SDL_Mutex* lock;
    SDL_AudioSpec    src_spec;          /* How to decode pcm_data (not the stream format) */
    const uint8_t* pcm_data;
    uint32_t         pcm_bytes;
    uint32_t         play_cursor;
    int32_t          current_rate;
    int32_t          volume;
    int32_t          pan;
    bool             use_sfx_master;
    int32_t          loop_count;        /* Programmed: 0 = infinite, 1 = once, n = n times */
    int32_t          loops_left;        /* Remaining plays; 0 with loop_count==0 = infinite */
    bool             is_playing;
    bool             start_pending;     /* Start waits for PCM; render nothing until it finishes */
    bool             tail_flushed;      /* AIL_stream_drain already flushed the SDL stream */
    uint64_t         tail_until_ms;     /* Latest tick the flushed tail may still be playing */
    uint64_t         drain_until_ms;    /* One-shots stay PLAYING until this tick */
    uint32_t         stop_cursor;       /* 0 = play through pcm_bytes */
    AIL_Stream*      pcm_stream;        /* File-backed; NULL for resident SFX */
    const uint8_t*   window;            /* Published PCM slab, absolute base below */
    uint32_t         window_base;
    uint32_t         window_valid;
} AIL_Sample;

static void AIL_StreamInvalidate_nolock(AIL_Sample* sample);
static void AIL_StreamWaitFor(AIL_Sample* sample, uint32_t pcm_pos);

static SDL_AudioDeviceID g_audio_device = 0;
static int32_t g_audio_startup_refs = 0;
static int32_t g_mixer_rate = AIL_NOMINAL_RATE;
static int32_t g_master_volume = AIL_VOL_MAX;
/* Every live sample, for master volume and binding once a device opens.
   Main thread only. */
static AIL_Sample** g_sample_registry;
static int32_t g_sample_registry_cap;
static bool g_sample_registry_warned;

static void AIL_RegisterSample(AIL_Sample* sample)
{
    AIL_Sample** grown;
    int32_t cap;
    int32_t i;

    for (i = 0; i < g_sample_registry_cap; ++i)
    {
        if (!g_sample_registry[i])
        {
            g_sample_registry[i] = sample;
            return;
        }
    }

    cap = g_sample_registry_cap ? g_sample_registry_cap * 2 : AIL_REGISTRY_INITIAL;
    grown = (AIL_Sample**)SDL_realloc(g_sample_registry, (size_t)cap * sizeof(*grown));
    if (!grown)
    {
        if (!g_sample_registry_warned)
        {
            SDL_Log("AIL: sample registry full; master volume and late device binding skip new samples");
            g_sample_registry_warned = true;
        }
        return;
    }
    SDL_memset(grown + g_sample_registry_cap, 0,
        (size_t)(cap - g_sample_registry_cap) * sizeof(*grown));
    grown[g_sample_registry_cap] = sample;
    g_sample_registry = grown;
    g_sample_registry_cap = cap;
}

static void AIL_UnregisterSample(AIL_Sample* sample)
{
    int32_t i;
    for (i = 0; i < g_sample_registry_cap; ++i)
    {
        if (g_sample_registry[i] == sample)
        {
            g_sample_registry[i] = NULL;
            return;
        }
    }
}

static bool AIL_SampleBound(const AIL_Sample* sample)
{
    /* With no device open nothing can be bound; skip the query, which also
       overwrites SDL_GetError for an unbound stream. */
    if (!g_audio_device || !sample->stream)
        return false;
    return SDL_GetAudioStreamDevice(sample->stream) != 0;
}

static void AIL_BindSample(AIL_Sample* sample)
{
    if (!g_audio_device || !sample->stream || AIL_SampleBound(sample))
        return;
    if (!SDL_BindAudioStream(g_audio_device, sample->stream))
        SDL_Log("AIL: failed to bind sample stream: %s", SDL_GetError());
}

static uint32_t AIL_SpecFrameBytes(const SDL_AudioSpec* spec)
{
    uint32_t bytes_per_sample = (spec->format == SDL_AUDIO_S16LE) ? 2u : 1u;
    uint32_t channels = spec->channels >= 2 ? 2u : 1u;
    return bytes_per_sample * channels;
}

static uint32_t AIL_SourceFrameBytes(const AIL_Sample* sample)
{
    return AIL_SpecFrameBytes(&sample->src_spec);
}

/* True when the whole frame at pos lies inside the window [base, base + valid). */
static bool AIL_WindowHas(uint32_t base, uint32_t valid, uint32_t pos, uint32_t frame_bytes)
{
    return pos >= base && valid >= frame_bytes && pos - base <= valid - frame_bytes;
}

/* Tick when bytes of PCM, played plays times, will have left the device. */
static uint64_t AIL_PlayEndTicks_nolock(const AIL_Sample* sample, uint32_t bytes, uint32_t plays)
{
    uint32_t frame_bytes = AIL_SourceFrameBytes(sample);
    uint32_t rate = sample->current_rate > 0 ? (uint32_t)sample->current_rate : AIL_NOMINAL_RATE;
    return SDL_GetTicks()
        + ((uint64_t)(bytes / frame_bytes) * plays * 1000u) / rate
        + AIL_DRAIN_PAD_MS;
}

/* Playing as far as the game can tell. With no device bound nothing pulls
   the stream, so the cursor never moves; use the wall-clock length then. */
static bool AIL_SampleActive(AIL_Sample* sample, uint64_t* drain_until)
{
    bool playing;
    uint64_t until;

    SDL_LockMutex(sample->lock);
    playing = sample->is_playing;
    until = sample->drain_until_ms;
    SDL_UnlockMutex(sample->lock);

    if (playing && !AIL_SampleBound(sample) && (until == 0 || SDL_GetTicks() >= until))
        playing = false;
    if (drain_until)
        *drain_until = until;
    return playing;
}

static void AIL_ApplyGain(AIL_Sample* sample)
{
    float gain;
    int32_t vol;
    int32_t master;

    SDL_LockMutex(sample->lock);
    vol = sample->volume;
    master = sample->use_sfx_master ? g_master_volume : AIL_VOL_MAX;
    SDL_UnlockMutex(sample->lock);
    if (vol < 0)
        vol = 0;
    if (vol > AIL_VOL_MAX)
        vol = AIL_VOL_MAX;
    if (master < 0)
        master = 0;
    if (master > AIL_VOL_MAX)
        master = AIL_VOL_MAX;

    gain = ((float)vol / (float)AIL_VOL_MAX) * ((float)master / (float)AIL_VOL_MAX);
    if (sample->stream)
        SDL_SetAudioStreamGain(sample->stream, gain);
}

static void AIL_ApplyPitch(AIL_Sample* sample)
{
    float ratio;
    int32_t rate;

    SDL_LockMutex(sample->lock);
    rate = sample->current_rate;
    SDL_UnlockMutex(sample->lock);

    if (rate < 1)
        rate = 1;
    ratio = (float)rate / (float)AIL_NOMINAL_RATE;
    if (ratio < 0.01f)
        ratio = 0.01f;
    if (ratio > 100.0f)
        ratio = 100.0f;
    if (sample->stream)
        SDL_SetAudioStreamFrequencyRatio(sample->stream, ratio);
}

/* Constant-peak pan: center stays full level on both channels (typical AIL 3 mixer). */
static void AIL_MilesPanGains(int32_t pan, float* left, float* right)
{
    if (pan < 0)
        pan = 0;
    if (pan > AIL_VOL_MAX)
        pan = AIL_VOL_MAX;

    if (pan <= AIL_PAN_CENTER)
    {
        *left = 1.0f;
        *right = (float)pan / (float)AIL_PAN_CENTER;
    }
    else
    {
        *left = (float)(AIL_VOL_MAX - pan) / (float)(AIL_VOL_MAX - AIL_PAN_CENTER);
        *right = 1.0f;
    }
}

static float AIL_DecodeFrame(const AIL_Sample* sample, const uint8_t* frame, uint32_t channel)
{
    uint32_t channels = sample->src_spec.channels >= 2 ? 2u : 1u;
    if (channel >= channels)
        channel = 0;

    if (sample->src_spec.format == SDL_AUDIO_S16LE)
    {
        /* Byte assembly: little-endian on any host, and no alignment needed. */
        const uint8_t* p = frame + channel * 2u;
        int16_t v = (int16_t)(uint16_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8));
        return (float)v / 32768.0f;
    }

    return ((float)frame[channel] - 128.0f) / 128.0f;
}

static int16_t AIL_FloatToS16(float sample)
{
    int32_t v = (int32_t)(sample * 32767.0f);
    if (v > 32767)
        v = 32767;
    if (v < -32768)
        v = -32768;
    return (int16_t)v;
}

/* Decode into stereo S16. Caller holds sample->lock. Does not call SDL.
   A streamed sample keeps play_cursor as an absolute file offset. If that
   frame is not in the published window yet, this pull is silence and the
   cursor stays put so the filler can catch up. End-of-range still stops. */
static int32_t AIL_RenderSample_nolock(AIL_Sample* sample, int16_t* stereo, int32_t frames_wanted)
{
    uint32_t frame_bytes;
    int32_t frames_out;
    float left_g;
    float right_g;
    bool streaming;

    streaming = sample->pcm_stream != NULL;
    if (!sample->is_playing || sample->start_pending || sample->pcm_bytes == 0)
        return 0;
    if (!streaming && !sample->pcm_data)
        return 0;

    frame_bytes = AIL_SourceFrameBytes(sample);
    if (sample->pcm_bytes < frame_bytes)
        return 0;

    if (frames_wanted < 1)
        return 0;

    AIL_MilesPanGains(sample->pan, &left_g, &right_g);
    frames_out = 0;

    while (frames_out < frames_wanted && sample->is_playing)
    {
        float smp_l;
        float smp_r;
        const uint8_t* frame = NULL;
        uint32_t limit = sample->pcm_bytes;

        if (sample->stop_cursor > 0 && sample->stop_cursor < sample->pcm_bytes)
            limit = sample->stop_cursor;
        if (sample->play_cursor + frame_bytes > limit)
        {
            if (sample->loop_count == 0)
            {
                sample->play_cursor = 0;
            }
            else if (sample->loops_left > 1)
            {
                sample->loops_left -= 1;
                sample->play_cursor = 0;
            }
            else
            {
                sample->is_playing = false;
                break;
            }
        }

        if (streaming)
        {
            if (!sample->window
                || !AIL_WindowHas(sample->window_base, sample->window_valid, sample->play_cursor, frame_bytes))
            {
                while (frames_out < frames_wanted)
                {
                    stereo[frames_out * 2] = 0;
                    stereo[frames_out * 2 + 1] = 0;
                    frames_out += 1;
                }
                break;
            }
            frame = sample->window + (sample->play_cursor - sample->window_base);
        }
        else
        {
            frame = sample->pcm_data + sample->play_cursor;
        }

        smp_l = AIL_DecodeFrame(sample, frame, 0);
        smp_r = (sample->src_spec.channels >= 2)
            ? AIL_DecodeFrame(sample, frame, 1)
            : smp_l;
        sample->play_cursor += frame_bytes;

        stereo[frames_out * 2] = AIL_FloatToS16(smp_l * left_g);
        stereo[frames_out * 2 + 1] = AIL_FloatToS16(smp_r * right_g);
        frames_out += 1;
    }

    return frames_out;
}

/* Renders until src_bytes_wanted is met or the sample stops. The put happens
   under the stream lock, so a main-thread prefeed and the device callback
   cannot interleave their output. */
static void AIL_FeedSample(AIL_Sample* sample, int32_t src_bytes_wanted)
{
    int16_t stereo[AIL_FEED_CHUNK_FRAMES * 2];
    int32_t frames_left;

    if (!sample || !sample->stream || src_bytes_wanted <= 0)
        return;

    frames_left = (int32_t)(((uint32_t)src_bytes_wanted + AIL_OUT_FRAME_BYTES - 1u) / AIL_OUT_FRAME_BYTES);
    SDL_LockAudioStream(sample->stream);
    while (frames_left > 0)
    {
        int32_t chunk = frames_left < AIL_FEED_CHUNK_FRAMES ? frames_left : AIL_FEED_CHUNK_FRAMES;
        int32_t frames_out;

        SDL_LockMutex(sample->lock);
        frames_out = AIL_RenderSample_nolock(sample, stereo, chunk);
        SDL_UnlockMutex(sample->lock);

        if (frames_out <= 0)
            break;
        SDL_PutAudioStreamData(sample->stream, stereo, frames_out * AIL_OUT_FRAME_BYTES);
        frames_left -= frames_out;
        if (frames_out < chunk)
            break;
    }
    SDL_UnlockAudioStream(sample->stream);
}

static void SDLCALL AIL_AudioStreamGetCallback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount)
{
    (void)stream;
    (void)total_amount;
    AIL_FeedSample((AIL_Sample*)userdata, (int32_t)additional_amount);
}

static void AIL_ResetSampleDefaults_nolock(AIL_Sample* sample)
{
    sample->src_spec.format = SDL_AUDIO_U8;
    sample->src_spec.channels = 1;
    sample->src_spec.freq = AIL_NOMINAL_RATE;
    sample->pcm_data = NULL;
    sample->pcm_bytes = 0;
    sample->play_cursor = 0;
    sample->current_rate = AIL_NOMINAL_RATE;
    sample->volume = AIL_VOL_MAX;
    sample->pan = AIL_PAN_CENTER;
    sample->use_sfx_master = true;
    sample->loop_count = 1;
    sample->loops_left = 1;
    sample->is_playing = false;
    sample->start_pending = false;
    sample->tail_flushed = false;
    sample->tail_until_ms = 0;
    sample->drain_until_ms = 0;
    sample->stop_cursor = 0;
    sample->pcm_stream = NULL;
    sample->window = NULL;
    sample->window_base = 0;
    sample->window_valid = 0;
}

// ============================================================================
// 1. Core System & Memory Stubs
// ============================================================================

void* AIL_CALL AIL_mem_alloc_lock(uint32_t size)
{
    return malloc(size);
}

void AIL_CALL AIL_mem_free_lock(void* ptr)
{
    if (ptr) free(ptr);
}

int32_t AIL_CALL AIL_set_preference(uint32_t number, int32_t value)
{
    (void)number; (void)value;
    return 1;
}

uint32_t AIL_CALL AIL_ms_count(void)
{
    return (uint32_t)SDL_GetTicks();
}

/* The game starts the driver from several paths (CD probe, CD init, SFX init)
   and shuts it down from several more. One device serves all of them; it
   closes when the last startup is matched. Extra shutdowns are ignored. */
int32_t AIL_CALL AIL_startup(void)
{
    int32_t i;

    if (g_audio_startup_refs > 0)
    {
        ++g_audio_startup_refs;
        return 1;
    }

    if (!SDL_WasInit(SDL_INIT_AUDIO)) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            SDL_Log("Failed to initialize SDL3 Audio: %s", SDL_GetError());
            return 0;
        }
    }

    g_audio_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!g_audio_device) {
        SDL_Log("Failed to open default audio device: %s", SDL_GetError());
        return 0;
    }
    g_audio_startup_refs = 1;

    /* Samples allocated while no device was open bind now. */
    for (i = 0; i < g_sample_registry_cap; ++i)
    {
        if (g_sample_registry[i])
            AIL_BindSample(g_sample_registry[i]);
    }

    SDL_ResumeAudioDevice(g_audio_device);
    return 1;
}

void AIL_CALL AIL_shutdown(void)
{
    if (g_audio_startup_refs <= 0)
        return;
    if (--g_audio_startup_refs > 0)
        return;

    /* Virtual CD music plays through this device as well. Stop it only when
       the last user goes, not whenever the SFX driver is closed. */
    RedbookReleasePlayback();
    if (g_audio_device) {
        /* Closing unbinds every sample stream; AIL_startup binds them again. */
        SDL_CloseAudioDevice(g_audio_device);
        g_audio_device = 0;
    }
}

// ============================================================================
// 2. Timer Subsystem Stubs
// ============================================================================

#define MAX_AIL_TIMERS        8
#define AIL_INVALID_HANDLE    -1
#define AIL_TIMER_DEFAULT_HZ  70u  /* register default; audiotimer.c also asks for 70 Hz */
#define AIL_TIMER_MAX_LAG     4u   /* intervals behind before the schedule resyncs */
#define AIL_TIMER_HANDLE_BITS 4    /* SDL userdata: handle low, start generation above */
#define AIL_TIMER_GEN_MASK    (UINTPTR_MAX >> AIL_TIMER_HANDLE_BITS)

typedef int32_t HTIMER;
typedef void(AIL_CALL* AIL_TIMER_CB)(uint32_t user);

typedef struct AIL_TimerSlot
{
    AIL_TIMER_CB user_callback;
    uint32_t     frequency_hz;
    uint64_t     interval_ns;
    uint64_t     next_due_ns;
    uintptr_t    generation;   /* bumped on start and stop; stale SDL ticks do nothing */
    SDL_TimerID  sdl_timer_id;
    bool         in_use;
    bool         is_running;
} AIL_TimerSlot;

static AIL_TimerSlot g_AIL_Timers[MAX_AIL_TIMERS];
/* Guards g_AIL_Timers against the SDL timer thread. The user callback runs
   with it held, so after AIL_stop_timer returns no callback is in flight. */
static SDL_SpinLock g_AIL_TimerLock;

static bool AIL_TimerHandleOk(HTIMER handle)
{
    return handle >= 0 && handle < MAX_AIL_TIMERS && g_AIL_Timers[handle].in_use;
}

/* Nanosecond period, so 70 Hz averages 70 Hz instead of 1000/14. */
static uint64_t AIL_TimerIntervalNs(uint32_t hertz)
{
    uint64_t ns;
    if (hertz == 0)
        hertz = AIL_TIMER_DEFAULT_HZ;
    ns = SDL_NS_PER_SECOND / hertz;
    return ns ? ns : 1u;
}

/* Never returns 0: SDL recycles a timer that returns 0, and AIL_stop_timer
   always removes its timer explicitly. */
static Uint64 SDLCALL AIL_SDL_TimerInternalCallback(void* userdata, SDL_TimerID timerID, Uint64 interval)
{
    uintptr_t tag = (uintptr_t)userdata;
    uint32_t handle = (uint32_t)(tag & ((1u << AIL_TIMER_HANDLE_BITS) - 1u));
    uintptr_t generation = tag >> AIL_TIMER_HANDLE_BITS;
    Uint64 next = interval;
    (void)timerID;

    if (handle >= MAX_AIL_TIMERS)
        return next;

    SDL_LockSpinlock(&g_AIL_TimerLock);
    {
        AIL_TimerSlot* slot = &g_AIL_Timers[handle];
        AIL_TIMER_CB callback = slot->user_callback;

        if (slot->in_use && slot->is_running && slot->generation == generation && callback)
        {
            uint64_t now;

            callback(0);

            /* Schedule against the ideal tick times so lateness does not accumulate. */
            slot->next_due_ns += slot->interval_ns;
            now = SDL_GetTicksNS();
            if (slot->next_due_ns + slot->interval_ns * AIL_TIMER_MAX_LAG < now)
                slot->next_due_ns = now + slot->interval_ns;
            next = (slot->next_due_ns > now) ? (Uint64)(slot->next_due_ns - now) : 1u;
        }
    }
    SDL_UnlockSpinlock(&g_AIL_TimerLock);
    return next;
}

HTIMER AIL_CALL AIL_register_timer(AIL_TIMER_CB callback)
{
    int32_t i;
    for (i = 0; i < MAX_AIL_TIMERS; ++i)
    {
        if (!g_AIL_Timers[i].in_use)
        {
            SDL_LockSpinlock(&g_AIL_TimerLock);
            g_AIL_Timers[i].user_callback = callback;
            g_AIL_Timers[i].frequency_hz = AIL_TIMER_DEFAULT_HZ;
            g_AIL_Timers[i].interval_ns = AIL_TimerIntervalNs(AIL_TIMER_DEFAULT_HZ);
            g_AIL_Timers[i].sdl_timer_id = 0;
            g_AIL_Timers[i].in_use = true;
            g_AIL_Timers[i].is_running = false;
            SDL_UnlockSpinlock(&g_AIL_TimerLock);
            return (HTIMER)i;
        }
    }

    return AIL_INVALID_HANDLE;
}

void AIL_CALL AIL_set_timer_frequency(HTIMER handle, uint32_t hertz)
{
    AIL_TimerSlot* slot;

    if (!AIL_TimerHandleOk(handle))
        return;

    slot = &g_AIL_Timers[handle];
    SDL_LockSpinlock(&g_AIL_TimerLock);
    slot->frequency_hz = (hertz > 0) ? hertz : AIL_TIMER_DEFAULT_HZ;
    slot->interval_ns = AIL_TimerIntervalNs(slot->frequency_hz);
    /* A running timer picks the new period up from its next tick. */
    if (slot->is_running)
        slot->next_due_ns = SDL_GetTicksNS() + slot->interval_ns;
    SDL_UnlockSpinlock(&g_AIL_TimerLock);
}

void AIL_CALL AIL_start_timer(HTIMER handle)
{
    AIL_TimerSlot* slot;
    uintptr_t tag;
    uint64_t interval;
    SDL_TimerID id;

    if (!AIL_TimerHandleOk(handle))
        return;

    slot = &g_AIL_Timers[handle];
    SDL_LockSpinlock(&g_AIL_TimerLock);
    if (slot->is_running)
    {
        SDL_UnlockSpinlock(&g_AIL_TimerLock);
        return;
    }
    slot->generation = (slot->generation + 1u) & AIL_TIMER_GEN_MASK;
    slot->is_running = true;
    interval = slot->interval_ns;
    slot->next_due_ns = SDL_GetTicksNS() + interval;
    tag = (slot->generation << AIL_TIMER_HANDLE_BITS) | (uintptr_t)handle;
    SDL_UnlockSpinlock(&g_AIL_TimerLock);

    id = SDL_AddTimerNS(interval, AIL_SDL_TimerInternalCallback, (void*)tag);
    if (!id)
        SDL_Log("AIL_start_timer: %s", SDL_GetError());

    SDL_LockSpinlock(&g_AIL_TimerLock);
    slot->sdl_timer_id = id;
    SDL_UnlockSpinlock(&g_AIL_TimerLock);
}

void AIL_CALL AIL_stop_timer(HTIMER handle)
{
    AIL_TimerSlot* slot;
    SDL_TimerID id;

    if (!AIL_TimerHandleOk(handle))
        return;

    slot = &g_AIL_Timers[handle];
    SDL_LockSpinlock(&g_AIL_TimerLock);
    if (!slot->is_running)
    {
        SDL_UnlockSpinlock(&g_AIL_TimerLock);
        return;
    }
    slot->is_running = false;
    slot->generation = (slot->generation + 1u) & AIL_TIMER_GEN_MASK;
    id = slot->sdl_timer_id;
    slot->sdl_timer_id = 0;
    SDL_UnlockSpinlock(&g_AIL_TimerLock);

    if (id)
        SDL_RemoveTimer(id);
}

void AIL_CALL AIL_release_timer_handle(HTIMER handle)
{
    if (!AIL_TimerHandleOk(handle))
        return;

    AIL_stop_timer(handle);

    SDL_LockSpinlock(&g_AIL_TimerLock);
    g_AIL_Timers[handle].in_use = false;
    g_AIL_Timers[handle].user_callback = NULL;
    g_AIL_Timers[handle].sdl_timer_id = 0;
    SDL_UnlockSpinlock(&g_AIL_TimerLock);
}

// ============================================================================
// 3. Digital Wave & Driver Stubs
// ============================================================================

#pragma pack(push, 1)
typedef struct AIL_PCMWAVEFORMAT {
    uint16_t wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
} AIL_PCMWAVEFORMAT;
#pragma pack(pop)

int32_t AIL_CALL AIL_waveOutOpen(void* drv, void* lpwave, int32_t wID, void* req)
{
    (void)drv; (void)lpwave; (void)wID;
    if (req)
    {
        const AIL_PCMWAVEFORMAT* wf = (const AIL_PCMWAVEFORMAT*)req;
        if (wf->nSamplesPerSec > 0)
            g_mixer_rate = (int32_t)wf->nSamplesPerSec;
    }
    return 0;
}

void AIL_CALL AIL_waveOutClose(void* drv)
{
    (void)drv;
}

void AIL_CALL AIL_digital_configuration(void* drv, int32_t* rate, int32_t* format, char* name)
{
    (void)drv;
    if (rate) *rate = g_mixer_rate;
    if (format) *format = AIL_DRIVER_FORMAT;
    if (name) name[0] = '\0';
}

void AIL_CALL AIL_set_digital_master_volume(void* drv, int32_t master_volume)
{
    int32_t i;
    (void)drv;
    g_master_volume = master_volume;
    for (i = 0; i < g_sample_registry_cap; ++i)
    {
        if (g_sample_registry[i])
            AIL_ApplyGain(g_sample_registry[i]);
    }
}

// ============================================================================
// 4. Sample (Voice) Subsystem
// ============================================================================

void* AIL_CALL AIL_allocate_sample_handle(void* drv)
{
    SDL_AudioSpec stream_spec;
    AIL_Sample* sample;
    (void)drv;

    sample = (AIL_Sample*)SDL_calloc(1, sizeof(AIL_Sample));
    if (!sample)
        return NULL;

    sample->lock = SDL_CreateMutex();
    if (!sample->lock)
    {
        SDL_free(sample);
        return NULL;
    }

    AIL_ResetSampleDefaults_nolock(sample);

    stream_spec.format = SDL_AUDIO_S16LE;
    stream_spec.channels = 2;
    stream_spec.freq = AIL_NOMINAL_RATE;

    /* A handle without an SDL stream could never play, so report failure. */
    sample->stream = SDL_CreateAudioStream(&stream_spec, NULL);
    if (!sample->stream
        || !SDL_SetAudioStreamGetCallback(sample->stream, AIL_AudioStreamGetCallback, sample))
    {
        SDL_Log("AIL_allocate_sample_handle: %s", SDL_GetError());
        SDL_DestroyAudioStream(sample->stream);
        SDL_DestroyMutex(sample->lock);
        SDL_free(sample);
        return NULL;
    }

    AIL_ApplyPitch(sample);
    AIL_ApplyGain(sample);
    AIL_BindSample(sample);
    AIL_RegisterSample(sample);
    return (void*)sample;
}

void AIL_CALL AIL_release_sample_handle(void* S)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    AIL_UnregisterSample(sample);

    if (sample->stream)
    {
        SDL_SetAudioStreamGetCallback(sample->stream, NULL, NULL);
        SDL_UnbindAudioStream(sample->stream);
        SDL_DestroyAudioStream(sample->stream);
    }
    if (sample->lock)
        SDL_DestroyMutex(sample->lock);
    SDL_free(sample);
}

void AIL_CALL AIL_init_sample(void* S)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    SDL_LockAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    AIL_ResetSampleDefaults_nolock(sample);
    SDL_UnlockMutex(sample->lock);
    SDL_ClearAudioStream(sample->stream);
    SDL_UnlockAudioStream(sample->stream);

    AIL_ApplyPitch(sample);
    AIL_ApplyGain(sample);
}

void AIL_CALL AIL_set_sample_address(void* S, const void* start, uint32_t len)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    SDL_LockMutex(sample->lock);
    sample->pcm_data = (const uint8_t*)start;
    sample->pcm_bytes = len;
    sample->play_cursor = 0;
    SDL_UnlockMutex(sample->lock);
}

void AIL_CALL AIL_set_sample_type(void* S, int32_t format, uint32_t flags)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    (void)flags;
    SDL_LockMutex(sample->lock);
    sample->src_spec.channels = (format & DIG_F_STEREO_MASK) ? 2 : 1;
    sample->src_spec.format = (format & DIG_F_16BITS_MASK) ? SDL_AUDIO_S16LE : SDL_AUDIO_U8;
    SDL_UnlockMutex(sample->lock);
}

/* Caller holds the stream lock, taken before resetting the sample state.
   Waits for a streamed start position with the stream lock dropped (the
   sample renders nothing meanwhile), then drops output queued by the
   previous start and renders the first block, all before the device
   callback can pull again. Releases the stream lock. */
static void AIL_FinishStart(AIL_Sample* sample, bool wait_for_pcm, uint32_t pcm_pos)
{
    if (wait_for_pcm)
    {
        SDL_UnlockAudioStream(sample->stream);
        AIL_StreamWaitFor(sample, pcm_pos);
        SDL_LockAudioStream(sample->stream);
    }

    SDL_ClearAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    sample->start_pending = false;
    SDL_UnlockMutex(sample->lock);
    AIL_ApplyPitch(sample);
    AIL_ApplyGain(sample);
    AIL_FeedSample(sample, AIL_PREFEED_FRAMES * AIL_OUT_FRAME_BYTES);
    SDL_UnlockAudioStream(sample->stream);
}

/* Caller holds sample->lock and has just moved the cursor. A streamed
   sample must wait for the filler before it renders again. */
static bool AIL_BeginStreamStart_nolock(AIL_Sample* sample)
{
    sample->tail_flushed = false;
    if (!sample->pcm_stream || !sample->is_playing)
        return false;
    AIL_StreamInvalidate_nolock(sample);
    sample->start_pending = true;
    return true;
}

void AIL_CALL AIL_start_sample(void* S)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    bool wait_for_pcm;
    if (!sample || !sample->stream)
        return;

    SDL_LockAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    sample->play_cursor = 0;
    sample->stop_cursor = 0;
    sample->loops_left = sample->loop_count;
    sample->is_playing = sample->pcm_bytes > 0
        && (sample->pcm_data != NULL || sample->pcm_stream != NULL);
    sample->drain_until_ms = 0;
    if (sample->is_playing && sample->loop_count != 0)
    {
        uint32_t plays = (sample->loop_count > 0) ? (uint32_t)sample->loop_count : 1u;
        sample->drain_until_ms = AIL_PlayEndTicks_nolock(sample, sample->pcm_bytes, plays);
    }
    wait_for_pcm = AIL_BeginStreamStart_nolock(sample);
    SDL_UnlockMutex(sample->lock);

    AIL_FinishStart(sample, wait_for_pcm, 0);
}

void AIL_CALL AIL_end_sample(void* S)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample || !sample->stream)
        return;

    SDL_LockAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    sample->is_playing = false;
    sample->start_pending = false;
    sample->play_cursor = 0;
    sample->drain_until_ms = 0;
    SDL_UnlockMutex(sample->lock);
    SDL_ClearAudioStream(sample->stream);
    SDL_UnlockAudioStream(sample->stream);
}

uint32_t AIL_CALL AIL_sample_status(void* S)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    uint64_t drain_until;

    if (!sample)
        return SMP_DONE;

    /* Do not use SDL_GetAudioStreamQueued here: with a get-callback stream it
       often never hits zero (the resampler keeps frames back until a flush),
       which froze PLAYING and blocked every voice. */
    if (AIL_SampleActive(sample, &drain_until))
        return (uint32_t)SMP_PLAYING;
    if (drain_until != 0 && SDL_GetTicks() < drain_until)
        return (uint32_t)SMP_PLAYING;
    return (uint32_t)SMP_DONE;
}

void AIL_CALL AIL_set_sample_playback_rate(void* S, int32_t rate)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    bool changed = false;
    if (!sample || rate <= 0)
        return;

    SDL_LockMutex(sample->lock);
    if (sample->current_rate != rate)
    {
        sample->current_rate = rate;
        changed = true;
    }
    SDL_UnlockMutex(sample->lock);

    if (changed)
        AIL_ApplyPitch(sample);
}

void AIL_CALL AIL_set_sample_volume(void* S, int32_t volume)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    SDL_LockMutex(sample->lock);
    sample->volume = volume;
    SDL_UnlockMutex(sample->lock);
    AIL_ApplyGain(sample);
}

void AIL_CALL AIL_set_sample_pan(void* S, int32_t pan)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    SDL_LockMutex(sample->lock);
    sample->pan = pan;
    SDL_UnlockMutex(sample->lock);
}

void AIL_CALL AIL_set_sample_loop_count(void* S, int32_t count)
{
    AIL_Sample* sample = (AIL_Sample*)S;
    if (!sample)
        return;

    SDL_LockMutex(sample->lock);
    sample->loop_count = count;
    sample->loops_left = count;
    SDL_UnlockMutex(sample->lock);
}

/* Caller holds sample->lock. Aligns the range to whole frames, moves the
   cursor, sets drain_until_ms, and returns the aligned start. */
static uint32_t AIL_SeekSampleRange_nolock(AIL_Sample* sample, uint32_t start_byte, uint32_t end_byte)
{
    uint32_t frame_bytes;
    uint32_t limit;
    uint32_t remaining;

    frame_bytes = AIL_SourceFrameBytes(sample);

    start_byte = (start_byte / frame_bytes) * frame_bytes;
    end_byte = (end_byte / frame_bytes) * frame_bytes;

    if (start_byte >= sample->pcm_bytes)
        start_byte = sample->pcm_bytes > frame_bytes
            ? sample->pcm_bytes - frame_bytes
            : 0;

    if (end_byte <= start_byte || end_byte > sample->pcm_bytes)
        end_byte = sample->pcm_bytes;

    sample->play_cursor = start_byte;
    sample->stop_cursor = (end_byte < sample->pcm_bytes) ? end_byte : 0;
    sample->is_playing = start_byte < end_byte
        && sample->pcm_bytes > 0
        && (sample->pcm_data != NULL || sample->pcm_stream != NULL);

    limit = sample->stop_cursor ? sample->stop_cursor : sample->pcm_bytes;
    remaining = (limit > start_byte) ? (limit - start_byte) : 0;
    sample->drain_until_ms = AIL_PlayEndTicks_nolock(sample, remaining, 1u);
    return start_byte;
}

static void AIL_StartSampleRange(AIL_Sample* sample, uint32_t start_byte, uint32_t end_byte)
{
    bool wait_for_pcm;

    if (!sample || !sample->stream)
        return;

    SDL_LockAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    sample->loops_left = sample->loop_count;
    start_byte = AIL_SeekSampleRange_nolock(sample, start_byte, end_byte);
    wait_for_pcm = AIL_BeginStreamStart_nolock(sample);
    SDL_UnlockMutex(sample->lock);

    AIL_FinishStart(sample, wait_for_pcm, start_byte);
}

// ============================================================================
// 5. Audio Stream / Cutscene (Miles HSTREAM: WAV loaded into an HSAMPLE)
// ============================================================================

struct AIL_Stream {
    AIL_Sample*   sample;
    uint8_t*      pcm_owned;     /* Whole file, only when streaming is not used */
    PcmReader*    reader;
    uint8_t*      slabs[2];
    uint32_t      slab_bytes;
    uint32_t      margin;
    uint32_t      frame_bytes;
    int32_t       published;     /* Which slab the callback may read */
    int32_t       datarate;
    int32_t       sndtype;
    int32_t       totallen;
    int32_t       memory;
    SDL_Thread*   filler;
    SDL_Mutex*    filler_lock;
    SDL_Condition* filler_cv;    /* Wakes the filler; waited with filler_lock */
    SDL_Condition* ready_cv;     /* Filler published or failed; waited with sample->lock */
    SDL_AtomicInt generation;
    bool          quit;
    bool          seek_pending;
    uint32_t      seek_pos;
};

static int32_t AIL_StreamSndtype(const SDL_AudioSpec* spec)
{
    int32_t type = DIG_F_MONO_8;
    if (spec->format == SDL_AUDIO_S16LE)
        type |= DIG_F_16BITS_MASK;
    if (spec->channels >= 2)
        type |= DIG_F_STEREO_MASK;
    return type;
}

/* Leave U8 / S16LE mono-or-stereo as-is; convert anything else to S16LE. */
static uint8_t* AIL_StreamEnsurePcm(SDL_AudioSpec* spec, uint8_t* buf, uint32_t* len)
{
    SDL_AudioSpec dst;
    uint8_t* converted = NULL;
    int converted_len = 0;     /* SDL_ConvertAudioSamples out-parameter */
    bool need_convert = false;

    if (!spec || !buf || !len)
        return NULL;

    dst = *spec;
    if (spec->format != SDL_AUDIO_U8 && spec->format != SDL_AUDIO_S16LE)
    {
        dst.format = SDL_AUDIO_S16LE;
        need_convert = true;
    }
    if (spec->channels > 2)
    {
        dst.channels = 2;
        need_convert = true;
    }

    if (!need_convert)
        return buf;

    if (!SDL_ConvertAudioSamples(spec, buf, (int)*len, &dst, &converted, &converted_len)
        || !converted || converted_len <= 0)
    {
        SDL_free(buf);
        SDL_free(converted);
        return NULL;
    }

    SDL_free(buf);
    *spec = dst;
    *len = (uint32_t)converted_len;
    return converted;
}

static int32_t AIL_SpecDatarate(const SDL_AudioSpec* spec)
{
    int32_t datarate;

    if (!spec)
        return 1;
    datarate = spec->freq * (int32_t)AIL_SpecFrameBytes(spec);
    if (datarate < 1)
        datarate = 1;
    return datarate;
}

static uint32_t AIL_StreamSlabBytes(int32_t datarate, int32_t stream_mem, uint32_t frame_bytes)
{
    uint32_t bytes;

    if (datarate < 1)
        datarate = 1;
    if (frame_bytes < 1)
        frame_bytes = 1;

    bytes = (uint32_t)datarate * 2u;
    if (bytes < AIL_STREAM_MIN_WINDOW)
        bytes = AIL_STREAM_MIN_WINDOW;
    if (stream_mem > 0 && (uint32_t)stream_mem > bytes)
        bytes = (uint32_t)stream_mem;

    bytes = (bytes + frame_bytes - 1u) / frame_bytes * frame_bytes;
    return bytes;
}

static bool AIL_WindowAhead(uint32_t cursor, uint32_t base, uint32_t valid,
    uint32_t margin, uint32_t pcm_len, uint32_t frame_bytes)
{
    uint32_t end;

    if (frame_bytes < 1)
        frame_bytes = 1;
    if (!AIL_WindowHas(base, valid, cursor, frame_bytes))
        return false;

    end = base + valid;
    if (end < base)
        return false;
    if (end >= pcm_len)
        return true;
    return end - cursor > margin;
}

static void AIL_StreamInvalidate_nolock(AIL_Sample* sample)
{
    AIL_Stream* stream = sample->pcm_stream;
    if (!stream)
        return;
    sample->window = NULL;
    sample->window_valid = 0;
    SDL_AddAtomicInt(&stream->generation, 1);
}

static void AIL_StreamWaitFor(AIL_Sample* sample, uint32_t pcm_pos)
{
    AIL_Stream* stream;
    uint64_t deadline;
    bool ready = false;

    if (!sample)
        return;
    stream = sample->pcm_stream;
    if (!stream || !stream->filler_lock || !stream->filler_cv || !stream->ready_cv)
        return;

    SDL_LockMutex(stream->filler_lock);
    stream->seek_pos = pcm_pos;
    stream->seek_pending = true;
    SDL_SignalCondition(stream->filler_cv);
    SDL_UnlockMutex(stream->filler_lock);

    deadline = SDL_GetTicks() + AIL_STREAM_PRIME_MS;
    SDL_LockMutex(sample->lock);
    for (;;)
    {
        uint64_t now;

        if (!sample->is_playing
            || (sample->window
                && AIL_WindowHas(sample->window_base, sample->window_valid, pcm_pos, stream->frame_bytes)))
        {
            ready = true;
            break;
        }
        now = SDL_GetTicks();
        if (now >= deadline)
            break;
        (void)SDL_WaitConditionTimeout(stream->ready_cv, sample->lock, (Sint32)(deadline - now));
    }
    SDL_UnlockMutex(sample->lock);

    if (!ready && !stream->quit)
        SDL_Log("AIL stream: timed out priming PCM offset %u", pcm_pos);
}

/* ---- PCM filler thread ---------------------------------------------------- */

#define AIL_FILL_QUIT 0
#define AIL_FILL_IDLE 1
#define AIL_FILL_WORK 2

typedef struct AIL_FillerView {
    uint32_t cursor;
    uint32_t base;
    uint32_t valid;
    uint32_t pcm_len;
    bool     playing;
} AIL_FillerView;

typedef struct AIL_FillRequest {
    uint32_t fill_at;
    int32_t  gen;
    int32_t  back;
} AIL_FillRequest;

static void AIL_FillerSnapshot(AIL_Stream* stream, AIL_FillerView* view)
{
    SDL_LockMutex(stream->sample->lock);
    view->cursor = stream->sample->play_cursor;
    view->base = stream->sample->window_base;
    view->valid = stream->sample->window_valid;
    view->pcm_len = stream->sample->pcm_bytes;
    view->playing = stream->sample->is_playing;
    SDL_UnlockMutex(stream->sample->lock);
}

/* Waits briefly when the window is far enough ahead; otherwise claims the
   next slab to fill: a pending seek first, else the play cursor. */
static int32_t AIL_FillerNextRequest(AIL_Stream* stream, const AIL_FillerView* view, AIL_FillRequest* req)
{
    uint32_t fill_at;

    SDL_LockMutex(stream->filler_lock);
    if (stream->quit)
    {
        SDL_UnlockMutex(stream->filler_lock);
        return AIL_FILL_QUIT;
    }
    if (!stream->seek_pending
        && (!view->playing
            || AIL_WindowAhead(view->cursor, view->base, view->valid, stream->margin, view->pcm_len, stream->frame_bytes)))
    {
        (void)SDL_WaitConditionTimeout(stream->filler_cv, stream->filler_lock, 10);
        SDL_UnlockMutex(stream->filler_lock);
        return AIL_FILL_IDLE;
    }

    req->gen = SDL_GetAtomicInt(&stream->generation);
    if (stream->seek_pending)
    {
        fill_at = stream->seek_pos;
        stream->seek_pending = false;
    }
    else
    {
        fill_at = view->cursor;
    }
    req->fill_at = fill_at - fill_at % stream->frame_bytes;
    req->back = stream->published ^ 1;
    SDL_UnlockMutex(stream->filler_lock);
    return AIL_FILL_WORK;
}

static bool AIL_FillerQuitRequested(AIL_Stream* stream)
{
    bool quit;
    SDL_LockMutex(stream->filler_lock);
    quit = stream->quit;
    SDL_UnlockMutex(stream->filler_lock);
    return quit;
}

/* A regular file cannot recover from an unexpected short read by waiting
   for another slab. End playback instead of stalling forever. */
static void AIL_FillerReadFailed(AIL_Stream* stream, int32_t gen)
{
    SDL_LockMutex(stream->sample->lock);
    if (SDL_GetAtomicInt(&stream->generation) == gen)
    {
        stream->sample->is_playing = false;
        stream->sample->drain_until_ms = 0;
        stream->sample->window = NULL;
        stream->sample->window_valid = 0;
    }
    SDL_BroadcastCondition(stream->ready_cv);
    SDL_UnlockMutex(stream->sample->lock);
}

/* Publishes the freshly read slab if no seek happened meanwhile and it still
   covers the play cursor. */
static bool AIL_FillerPublish(AIL_Stream* stream, const AIL_FillRequest* req, uint32_t n)
{
    bool published = false;

    if (n < stream->frame_bytes)
        return false;

    SDL_LockMutex(stream->sample->lock);
    if (SDL_GetAtomicInt(&stream->generation) == req->gen
        && AIL_WindowHas(req->fill_at, n, stream->sample->play_cursor, stream->frame_bytes))
    {
        stream->published = req->back;
        stream->sample->window = stream->slabs[req->back];
        stream->sample->window_base = req->fill_at;
        stream->sample->window_valid = n;
        published = true;
        SDL_BroadcastCondition(stream->ready_cv);
    }
    SDL_UnlockMutex(stream->sample->lock);
    return published;
}

/* Music never calls AIL_service_stream, so the file read cannot live there
   or on the audio callback. This thread keeps one slab ahead of play_cursor.
   SDL_ThreadFunction requires the int return type. */
static int SDLCALL AIL_PcmFillerMain(void* userdata)
{
    AIL_Stream* stream = (AIL_Stream*)userdata;

    for (;;)
    {
        AIL_FillerView view;
        AIL_FillRequest req;
        int32_t action;
        uint32_t n;

        AIL_FillerSnapshot(stream, &view);
        action = AIL_FillerNextRequest(stream, &view, &req);
        if (action == AIL_FILL_QUIT)
            break;
        if (action == AIL_FILL_IDLE)
            continue;

        if (req.fill_at >= view.pcm_len || !stream->slabs[req.back])
        {
            SDL_Delay(10);
            continue;
        }

        n = PcmReader_ReadAt(stream->reader, req.fill_at, stream->slabs[req.back], stream->slab_bytes);
        if (PcmReader_ReadFailed(stream->reader))
        {
            AIL_FillerReadFailed(stream, req.gen);
            continue;
        }

        if (AIL_FillerQuitRequested(stream))
            break;
        if (!AIL_FillerPublish(stream, &req, n))
            SDL_Delay(n == 0 ? 10 : 2);
    }

    return 0;
}

static void AIL_DestroyStream(AIL_Stream* stream)
{
    if (!stream)
        return;

    if (stream->sample && stream->sample->stream)
        AIL_end_sample(stream->sample);

    if (stream->filler_lock)
    {
        SDL_LockMutex(stream->filler_lock);
        stream->quit = true;
        if (stream->filler_cv)
            SDL_SignalCondition(stream->filler_cv);
        SDL_UnlockMutex(stream->filler_lock);
    }
    else
    {
        stream->quit = true;
    }

    if (stream->filler)
    {
        SDL_WaitThread(stream->filler, NULL);
        stream->filler = NULL;
    }

    if (stream->sample)
    {
        if (stream->sample->lock)
        {
            SDL_LockMutex(stream->sample->lock);
            stream->sample->pcm_stream = NULL;
            stream->sample->window = NULL;
            stream->sample->window_valid = 0;
            SDL_UnlockMutex(stream->sample->lock);
        }
        AIL_release_sample_handle(stream->sample);
        stream->sample = NULL;
    }

    PcmReader_Close(stream->reader);
    stream->reader = NULL;
    SDL_free(stream->slabs[0]);
    SDL_free(stream->slabs[1]);
    stream->slabs[0] = NULL;
    stream->slabs[1] = NULL;
    if (stream->ready_cv)
        SDL_DestroyCondition(stream->ready_cv);
    if (stream->filler_cv)
        SDL_DestroyCondition(stream->filler_cv);
    if (stream->filler_lock)
        SDL_DestroyMutex(stream->filler_lock);
    stream->ready_cv = NULL;
    stream->filler_cv = NULL;
    stream->filler_lock = NULL;
    SDL_free(stream->pcm_owned);
    stream->pcm_owned = NULL;
    SDL_free(stream);
}

static void* AIL_OpenLoadedWav(void* drv, const char* filename, int32_t stream_mem)
{
    SDL_AudioSpec spec;
    uint8_t* pcm = NULL;
    uint32_t pcm_bytes = 0;
    AIL_Stream* stream;
    int32_t datarate;

    SDL_zero(spec);

    if (!SDL_LoadWAV(filename, &spec, &pcm, &pcm_bytes) || !pcm)
    {
        SDL_Log("AIL_open_stream: failed to load '%s': %s", filename, SDL_GetError());
        return NULL;
    }

    if (spec.freq < 1 || spec.channels < 1)
    {
        SDL_Log("AIL_open_stream: invalid WAV format in '%s'", filename);
        SDL_free(pcm);
        return NULL;
    }

    pcm = AIL_StreamEnsurePcm(&spec, pcm, &pcm_bytes);
    if (!pcm)
    {
        SDL_Log("AIL_open_stream: failed to convert '%s': %s", filename, SDL_GetError());
        return NULL;
    }

    stream = (AIL_Stream*)SDL_calloc(1, sizeof(AIL_Stream));
    if (!stream)
    {
        SDL_free(pcm);
        return NULL;
    }

    stream->pcm_owned = pcm;
    stream->sample = (AIL_Sample*)AIL_allocate_sample_handle(drv);
    if (!stream->sample)
    {
        AIL_DestroyStream(stream);
        return NULL;
    }

    datarate = AIL_SpecDatarate(&spec);
    stream->datarate = datarate;
    stream->sndtype = AIL_StreamSndtype(&spec);
    stream->totallen = (int32_t)pcm_bytes;
    if (stream_mem > 0)
        stream->memory = stream_mem;
    else
    {
        stream->memory = datarate * 2;
        if (stream->memory < AIL_STREAM_DEFAULT_MEMORY)
            stream->memory = AIL_STREAM_DEFAULT_MEMORY;
    }

    AIL_set_sample_type(stream->sample, stream->sndtype, 0);
    AIL_set_sample_playback_rate(stream->sample, spec.freq);
    AIL_set_sample_address(stream->sample, pcm, pcm_bytes);
    AIL_set_sample_loop_count(stream->sample, 1);
    return (void*)stream;
}

static void* AIL_OpenPcmStream(void* drv, const char* filename, PcmReader* reader, int32_t stream_mem)
{
    AIL_Stream* stream;
    const SDL_AudioSpec* spec;
    uint32_t pcm_length;
    uint32_t slab;
    uint32_t margin;
    int32_t frame_bytes;

    pcm_length = PcmReader_Length(reader);
    spec = PcmReader_Spec(reader);
    frame_bytes = PcmReader_FrameBytes(reader);
    if (!spec || frame_bytes < 1 || pcm_length > 0x7fffffffu)
    {
        PcmReader_Close(reader);
        return NULL;
    }

    stream = (AIL_Stream*)SDL_calloc(1, sizeof(AIL_Stream));
    if (!stream)
    {
        PcmReader_Close(reader);
        return NULL;
    }

    stream->reader = reader;
    stream->sample = (AIL_Sample*)AIL_allocate_sample_handle(drv);
    if (!stream->sample)
    {
        AIL_DestroyStream(stream);
        return NULL;
    }

    stream->datarate = PcmReader_Datarate(reader);
    if (stream->datarate < 1)
        stream->datarate = 1;
    stream->sndtype = AIL_StreamSndtype(spec);
    stream->totallen = (int32_t)pcm_length;
    stream->frame_bytes = (uint32_t)frame_bytes;
    slab = AIL_StreamSlabBytes(stream->datarate, stream_mem, stream->frame_bytes);
    stream->slab_bytes = slab;
    stream->memory = (slab > 0x7fffffffu) ? 0x7fffffff : (int32_t)slab;
    margin = (uint32_t)stream->datarate / 2u;
    if (slab >= 4u && margin > slab / 4u)
        margin = slab / 4u;
    if (margin < stream->frame_bytes)
        margin = stream->frame_bytes;
    stream->margin = margin;

    stream->slabs[0] = (uint8_t*)SDL_malloc(slab);
    stream->slabs[1] = (uint8_t*)SDL_malloc(slab);
    stream->filler_lock = SDL_CreateMutex();
    stream->filler_cv = SDL_CreateCondition();
    stream->ready_cv = SDL_CreateCondition();
    if (!stream->slabs[0] || !stream->slabs[1] || !stream->filler_lock
        || !stream->filler_cv || !stream->ready_cv)
    {
        AIL_DestroyStream(stream);
        return NULL;
    }

    AIL_set_sample_type(stream->sample, stream->sndtype, 0);
    AIL_set_sample_playback_rate(stream->sample, spec->freq);
    AIL_set_sample_loop_count(stream->sample, 1);

    SDL_LockMutex(stream->sample->lock);
    stream->sample->pcm_data = NULL;
    stream->sample->pcm_bytes = pcm_length;
    stream->sample->play_cursor = 0;
    stream->sample->pcm_stream = stream;
    stream->sample->window = NULL;
    stream->sample->window_base = 0;
    stream->sample->window_valid = 0;
    SDL_UnlockMutex(stream->sample->lock);

    stream->filler = SDL_CreateThread(AIL_PcmFillerMain, "ail-pcm", stream);
    if (!stream->filler)
    {
        AIL_DestroyStream(stream);
        return NULL;
    }

    SDL_Log("AIL_open_stream: streaming '%s' (%u bytes, %u byte window)",
        filename, pcm_length, slab);
    return (void*)stream;
}

void* AIL_CALL AIL_open_stream(void* drv, const char* filename, int32_t stream_mem)
{
    const char* use;
#ifdef ATG_ENHANCEMENTS
    char mapped_buf[CAMPAIGN_PATH_SIZE];
    char host_buf[CAMPAIGN_PATH_SIZE];
#endif
    PcmReader* reader;
    void* streamed;

    if (!filename || !filename[0])
        return NULL;

    /* Cutscene streams pass the 1997 path. fopen (and its remap) is not
       involved, so apply the pack remap and host spelling here, into local
       buffers rather than Campaign_MapPath's shared static.
       The adapter tests compile this file without the campaign unit. */
    use = filename;
#ifdef ATG_ENHANCEMENTS
    use = Campaign_MapPathTo(use, mapped_buf, sizeof(mapped_buf));
    use = Campaign_HostPath(use, host_buf, sizeof(host_buf));
#endif

    reader = PcmReader_Open(use);
    if (reader)
    {
        streamed = AIL_OpenPcmStream(drv, use, reader, stream_mem);
        if (streamed)
            return streamed;
        SDL_Log("AIL_open_stream: streaming setup failed for '%s'", use);
    }

    return AIL_OpenLoadedWav(drv, use, stream_mem);
}

void* AIL_open_redbook_stream(const char* filename)
{
    AIL_Stream* stream = (AIL_Stream*)AIL_open_stream(NULL, filename, 0);
    if (stream && stream->sample)
    {
        SDL_LockMutex(stream->sample->lock);
        stream->sample->use_sfx_master = false;
        SDL_UnlockMutex(stream->sample->lock);
        AIL_ApplyGain(stream->sample);
    }
    return stream;
}

void AIL_CALL AIL_close_stream(void* stream)
{
    AIL_DestroyStream((AIL_Stream*)stream);
}

void AIL_CALL AIL_start_stream(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (!s || !s->sample)
        return;
    AIL_start_sample(s->sample);
}

void AIL_CALL AIL_set_stream_volume(void* stream, int32_t volume)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (!s || !s->sample)
        return;
    AIL_set_sample_volume(s->sample, volume);
}

int32_t AIL_CALL AIL_stream_status(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (!s || !s->sample)
        return (int32_t)SMP_DONE;
    return (int32_t)AIL_sample_status(s->sample);
}

int32_t AIL_CALL AIL_stream_position(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    uint32_t pos;

    if (!s || !s->sample)
        return 0;

    SDL_LockMutex(s->sample->lock);
    pos = s->sample->play_cursor;
    SDL_UnlockMutex(s->sample->lock);
    return (int32_t)pos;
}

void AIL_CALL AIL_stream_info(void* stream, int32_t* datarate, int32_t* sndtype, int32_t* length, int32_t* memory)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (!s)
        return;

    if (datarate)
        *datarate = s->datarate;
    if (sndtype)
        *sndtype = s->sndtype;
    if (length)
        *length = s->totallen;
    if (memory)
        *memory = s->memory;
}

int32_t AIL_CALL AIL_service_stream(void* stream, int32_t fill_buffer)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    (void)fill_buffer;
    if (!s)
        return 0;
    /* Cutscenes call this. Music does not, and must not need to. */
    if (s->filler_lock && s->filler_cv)
    {
        SDL_LockMutex(s->filler_lock);
        SDL_SignalCondition(s->filler_cv);
        SDL_UnlockMutex(s->filler_lock);
    }
    return 1;
}

int32_t AIL_stream_ok(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    return s && s->sample;
}

int32_t AIL_stream_is_playing(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;

    if (!s || !s->sample)
        return 0;
    return AIL_SampleActive(s->sample, NULL) ? 1 : 0;
}

int32_t AIL_stream_drain(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    AIL_Sample* sample;
    bool first;
    int32_t queued = 0;
    int32_t rate;
    uint64_t now;
    bool audible;

    if (!s || !s->sample || !s->sample->stream)
        return 0;
    sample = s->sample;

    SDL_LockAudioStream(sample->stream);
    SDL_LockMutex(sample->lock);
    sample->is_playing = false;     /* keep play_cursor: it is the track position */
    first = !sample->tail_flushed;
    sample->tail_flushed = true;
    rate = sample->current_rate > 0 ? sample->current_rate : AIL_NOMINAL_RATE;
    SDL_UnlockMutex(sample->lock);

    /* Without a flush the resampler keeps its last frames back for good. */
    if (first)
        SDL_FlushAudioStream(sample->stream);
    if (AIL_SampleBound(sample))
        queued = SDL_GetAudioStreamQueued(sample->stream);
    if (queued < 0)
        queued = 0;

    now = SDL_GetTicks();
    if (first)
    {
        /* The device consumes current_rate input frames per second. */
        sample->tail_until_ms = now
            + ((uint64_t)((uint32_t)queued / AIL_OUT_FRAME_BYTES) * 1000u) / (uint32_t)rate
            + AIL_DRAIN_PAD_MS;
    }
    audible = queued > 0 && now < sample->tail_until_ms;
    SDL_UnlockAudioStream(sample->stream);
    return audible ? 1 : 0;
}

void AIL_end_stream(void* stream)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (s && s->sample)
        AIL_end_sample(s->sample);
}

void AIL_start_stream_range(void* stream, uint32_t start_byte, uint32_t end_byte)
{
    AIL_Stream* s = (AIL_Stream*)stream;
    if (!s || !s->sample)
        return;
    AIL_StartSampleRange(s->sample, start_byte, end_byte);
}
