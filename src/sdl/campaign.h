#ifndef ATG_CAMPAIGN_H
#define ATG_CAMPAIGN_H

#include <stdio.h>
#include "compat_stdint.h"

/*
 * Which GTADATA pack the SDL host opens. This is a runtime atg.ini choice,
 * not a compile-time fork of src/game. The matching build does not compile
 * this file, and the 1997 path literals stay the size the retail exe uses.
 *
 * ATG_ENHANCEMENTS means "this is the SDL port". London is one pack that
 * port can point at. Extra mission opcodes, if a later pass needs them,
 * belong next to this host code. The matched interpreter stays the 1997 one.
 */

#ifdef __cplusplus
extern "C" {
#endif

void Campaign_BeginLoad(void);
void Campaign_SetFromIni(const char* value);
void Campaign_Finalize(void);
/* Nonzero only when the campaign key is absent or unrecognised. */
int32_t Campaign_ShouldResave(void);

int32_t Campaign_IsLondon(void);
int32_t Campaign_IsLondon61(void);
int32_t Campaign_BothInstalled(void);
const char* Campaign_Label(void);
/* Key to persist: the recognised requested pack, else the active one. */
const char* Campaign_IniKey(void);

/* Left/right on the atg1 row. Restarts the process when the pack changes. */
void Campaign_Toggle(void);
int32_t Campaign_RestartRequested(void);
void Campaign_Relaunch(void);

/* Retail menu table is Liberty/San Andreas/Vice. London 1969 has missions
   1-4 and MP entries 1001-1004; 1961 has one SP and one MP entry. */
void Campaign_ApplyLondonMenu(void);
void Campaign_ClampLondonProfile(void);

/* Front-end coordinates that London moves. Campaign_MenuLayout() returns the
   GTA1 values for retail and the gta_uk.exe values for London 1969/1961.
   menu.c keeps its retail constants in the non-ATG_ENHANCEMENTS branch. */
typedef struct CampaignMenuLayout
{
    /* UI_DrawHighScores (gta_uk.exe 00437E20). */
    int16_t scoreNameDX;       /* name x relative to the block origin */
    int16_t scoreFieldWidth;   /* right-aligned score field */
    int16_t scoreValueDX;      /* score x after the field */
    /* Level selection (gta_uk.exe 00437A30). */
    int16_t cityCard0X;        /* city 0 card x; y stays 242 */
    int16_t levelScoresX;      /* high-score block origin; loading reuses it */
    int16_t levelScoresY;
    int16_t missionKeyDX;      /* mission key offset subtracted from the card */
    int16_t missionKeyDY;
    /* Profile and rename screens (UK 00439E98 / 0043AAEA). */
    int16_t profileScoresX;
    int16_t profileScoresY;
    /* Results screen (UK 0043AFB0, call 0043B03C); y stays 112. */
    int16_t resultsScoresX;
} CampaignMenuLayout;

const CampaignMenuLayout* Campaign_MenuLayout(void);

/* Buffer size used by the host for one mapped GTADATA path. */
#define CAMPAIGN_PATH_SIZE 520

/* Maps a 1997 GTADATA path to the active pack. Returns out when a mapping was
   written, otherwise path itself (no remap, or out too small). */
const char* Campaign_MapPathTo(const char* path, char* out, size_t outSize);
/* Compatibility wrapper: returns a shared static buffer, valid until the next
   call. Not reentrant; new code should use Campaign_MapPathTo. */
const char* Campaign_MapPath(const char* path);

/* Host spelling of a 1997 path. Windows returns path unchanged. Elsewhere,
   '\' becomes '/', and a missing path is resolved case-insensitively per
   component. Returns out, or path if out is too small. */
const char* Campaign_HostPath(const char* path, char* out, size_t outSize);

/* SDL game sources call this through the fopen macro in campaign_fopen.h.
   The single place that applies both the pack remap and Campaign_HostPath. */
FILE* Atg_fopen(const char* filename, const char* mode);

#ifdef __cplusplus
}
#endif

#endif
