#ifndef ATG_CAMPAIGN_MUSIC_H
#define ATG_CAMPAIGN_MUSIC_H
#include "compat_stdint.h"
typedef struct CampaignMusicConfig {
    int32_t playlistCount;
    int32_t tocOffset;
    int32_t menuTocIndex;
    int32_t initialMode;
    int32_t onFootMode;
    int32_t onFootIndex;
} CampaignMusicConfig;
const CampaignMusicConfig* Campaign_GetMusicConfig(void);
int32_t Campaign_LondonRadioTrack(int32_t mode, uint8_t step);
bool Campaign_MusicAllowsStationChange(int32_t mode);
#endif
