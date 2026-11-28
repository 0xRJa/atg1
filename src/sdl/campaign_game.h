#ifndef ATG_CAMPAIGN_GAME_H
#define ATG_CAMPAIGN_GAME_H

#include "compat_stdint.h"

struct loaded_anim;
struct PedEntityStruct;

#ifdef __cplusplus
extern "C" {
#endif

/* Called after the retail table clears, before the per-style writes. */
void Campaign_ApplyTextureAttributes(int32_t style);

/* Called only after advancing past this record's original frame list. */
void Campaign_AdjustStyleAnimation(struct loaded_anim* animation);

/* Raw BGR palettes: run after loading/reloading, before pixel conversion. */
void Campaign_ApplyStylePaletteShading(int32_t sideCount, int32_t lidCount, int32_t auxCount);

bool Campaign_ShouldRedirectVehicleApproach(int16_t relativeAngle);

/* London's initial chassis slide reverses the turn, and at the ends also
   starts along the opposite heading. Called before goal-facing correction. */
void Campaign_AdjustChassisSlide(struct PedEntityStruct* ped, int16_t* endHeading);

int16_t Campaign_ConvertibleDriverOffset(void);

#ifdef __cplusplus
}
#endif

#endif
