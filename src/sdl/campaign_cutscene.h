#ifndef ATG_CAMPAIGN_CUTSCENE_H
#define ATG_CAMPAIGN_CUTSCENE_H

#include "compat_stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

void Campaign_ApplyLondonCutsceneResources(void);
const char* Campaign_1961CutsceneFont(int32_t layer, bool highColor);
int32_t Campaign_CutsceneFallbackLength(void);
bool Campaign_DrawLondonCutsceneFrames(int32_t frame);

#ifdef __cplusplus
}
#endif
#endif
