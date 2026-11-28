#ifndef ATG_DEBUGLOG_H
#define ATG_DEBUGLOG_H

#include <stdbool.h>

/* Runtime gate for noisy SDL debug traces (input/key for now). F7 toggles.
   Off by default so frame-pace lines are not drowned. */
extern bool g_DebugInfoLog;

void Debug_ToggleInfoLog(void);

#endif
