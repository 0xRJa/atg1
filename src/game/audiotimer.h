#ifndef AUDIOTIMER_H
#define AUDIOTIMER_H

#include "compat_stdint.h"

void Audio_InitializeTimerLoop();
void Audio_WaitMixerTick(uint32_t ticks);
void Audio_ReleaseTimer();

#endif
