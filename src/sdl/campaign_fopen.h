#ifndef ATG_CAMPAIGN_FOPEN_H
#define ATG_CAMPAIGN_FOPEN_H

/* Force-included ahead of SDL builds of src/game. Includes stdio before the
   macro so the CRT declaration stays fopen, then remaps calls in the game. */
#include "campaign.h"
/* Host-only: some retail units drop <string.h> to keep MSVC 4.2's TU state
   matching and rely on implicit memset/strcpy; /we4013 rejects that here. */
#include <string.h>

/* C only. The same glob also force-includes this into system.cpp, which opens
   no files; a C++ macro would also rename std::fopen in later <cstdio>. */
#ifndef __cplusplus
#ifdef fopen
#undef fopen
#endif
#define fopen Atg_fopen
#endif

#endif
