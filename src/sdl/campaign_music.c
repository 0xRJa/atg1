#include "campaign_music.h"
#include "campaign.h"

/* gta_uk.exe 00414840: 15 slots, TOC offset 1 (CD2), menu TOC index 2
   (CD3), initial mode 37. 00414DB0 selects mode 38/slot 14 (CD16) on foot.
   GTA1's original constants remain selected for the retail campaign. */
static const CampaignMusicConfig retail = { 9, 2, 1, 5, 10, 8 };
static const CampaignMusicConfig london = { 15, 1, 2, 37, 38, 14 };
/* Gta_61.exe 00414A80/00414FF0 uses the same defaults; its matrix at
   004F8170 is byte-identical to the 1969 table at 004F7170. */

/* gta_uk.exe 004F7170: 40 radio profiles, 3 steps each. Values are playlist
   indices, so London CD track = value+2, not value+3 as in GTA1. */
static const int32_t londonTracks[40][3] = {
    { 3, 2, 12 }, /* 0 */
    { 7, 4, 13 }, /* 1 */
    { 6, 5, 11 }, /* 2 */
    { 14, 14, 14 }, /* 3 */
    { 10, 11, 5 }, /* 4 */
    { 10, 11, 3 }, /* 5 */
    { 9, 5, 0 }, /* 6 */
    { 7, 0, 11 }, /* 7 */
    { 13, 11, 13 }, /* 8 */
    { 0, 9, 13 }, /* 9 */
    { 4, 9, 2 }, /* 10 */
    { 2, 3, 6 }, /* 11 */
    { 3, 7, 12 }, /* 12 */
    { 0, 9, 4 }, /* 13 */
    { 6, 0, 12 }, /* 14 */
    { 12, 7, 10 }, /* 15 */
    { 8, 0, 4 }, /* 16 */
    { 2, 5, 7 }, /* 17 */
    { 0, 3, 6 }, /* 18 */
    { 5, 2, 12 }, /* 19 */
    { 7, 4, 2 }, /* 20 */
    { 4, 0, 8 }, /* 21 */
    { 8, 0, 3 }, /* 22 */
    { 9, 11, 13 }, /* 23 */
    { 14, 14, 14 }, /* 24 */
    { 10, 4, 9 }, /* 25 */
    { 11, 11, 11 }, /* 26 */
    { 5, 12, 7 }, /* 27 */
    { 2, 3, 7 }, /* 28 */
    { 0, 5, 13 }, /* 29 */
    { 12, 7, 0 }, /* 30 */
    { 6, 0, 13 }, /* 31 */
    { 7, 13, 0 }, /* 32 */
    { 13, 0, 4 }, /* 33 */
    { 8, 5, 2 }, /* 34 */
    { 13, 13, 13 }, /* 35 */
    { 0, 9, 13 }, /* 36 */
    { 4, 2, 3 }, /* 37 */
    { 14, 14, 14 }, /* 38 */
    { 14, 14, 14 }, /* 39 */
};

const CampaignMusicConfig* Campaign_GetMusicConfig(void)
{
    return Campaign_IsLondon() ? &london : &retail;
}

int32_t Campaign_LondonRadioTrack(int32_t mode, uint8_t step)
{
    if ((uint32_t)mode >= 40)
        return 14;
    return londonTracks[mode][step % 3];
}

bool Campaign_MusicAllowsStationChange(int32_t mode)
{
    /* UK 00414ED0 excludes modes 38/39/3/24. These are fixed-track profiles. */
    if (Campaign_IsLondon())
        return mode != 38 && mode != 39 && mode != 3 && mode != 24;
    return mode != 6 && mode != 7 && mode != 10 && mode != 8;
}
