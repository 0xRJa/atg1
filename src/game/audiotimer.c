#include "audiotimer.h"
#include "ail/mss.h"
#include "system.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Audio_WaitMixerTick */
#include "sound.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
/* SDL host: frame pacing replaces the Miles 70 Hz timer and its busy-wait. */
#ifdef ATG_ENHANCEMENTS
#include "frame_pace.h"
#endif

/* Defined later in this file. */
void __stdcall Audio_TimerCallback(int timerHandle);

int g_hAudioTimer;
volatile int g_AudioTimerTickCounter;
int g_bAudioPlaybackInitializedFlag = 0;

//----- (00472A10) --------------------------------------------------------
void Audio_InitializeTimerLoop()
{
#ifdef ATG_ENHANCEMENTS
    Platform_ResetFramePace();
#else
    int32_t timerHandle;

    if (g_bIsAudioEnabled)
    {
        if (!g_bIsAudioMixerClockActive)
        {
            timerHandle = AIL_register_timer(Audio_TimerCallback);
            g_hAudioTimer = timerHandle;
            if (timerHandle == -1)
            {
                sys_FatalEngineError(ERR_UNABLE_TO_ALLOCATE_TIMER_HANDLE, 182, 0);
                timerHandle = g_hAudioTimer;
            }
            g_hAudioTimer = timerHandle;
            AIL_set_timer_frequency(timerHandle, 70);
            g_AudioTimerTickCounter = 0;
            AIL_start_timer(g_hAudioTimer);
            g_bAudioPlaybackInitializedFlag = 1;
        }
    }
#endif
}

//----- (00472A90) --------------------------------------------------------
void __stdcall Audio_TimerCallback(int timerHandle)
{
    ++g_AudioTimerTickCounter;
}

//----- (00472AA0) --------------------------------------------------------
void Audio_WaitMixerTick(uint32_t ticks)
{
    if (g_IsFrameRateGovernorActive)
    {
#ifdef ATG_ENHANCEMENTS
        Platform_WaitFrameTicks(ticks);
#else
        if (g_bAudioPlaybackInitializedFlag)
        {
            while (g_AudioTimerTickCounter < ticks)
                ;
            g_AudioTimerTickCounter = 0;
        }
#endif
    }
}

//----- (00472AD0) --------------------------------------------------------
void Audio_ReleaseTimer()
{
    if (g_bAudioPlaybackInitializedFlag)
    {
        AIL_stop_timer(g_hAudioTimer);
        AIL_release_timer_handle(g_hAudioTimer);
        g_bAudioPlaybackInitializedFlag = 0;
    }
}
