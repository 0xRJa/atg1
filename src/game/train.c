#include "train.h"
#include "system.h"
#include "collision.h"
#include "map.h"
#include "tileattr.h"
#include "gmath.h"
#include "asmutil.h"
#include "player.h"
#include "junction.h"
#include "renderstate.h"
#include "sound.h"
#include "ped.h"
#include "prop.h"
#include "vehicle.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Train_CancelBoardingForObstructedCarriages */
#include "config.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
#include <stdlib.h>
#include "radio.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Train_CheckStationPlatformAlignment */
#include "hud.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Train_ProcessTrackNodeTransitions */

/* IDA-recovered trig lookup entry; nothing references it. Kept here rather than in
 * train.h: each type declared in train.h (included almost everywhere through
 * vehicle.h) shifts MSVC 4.2 hidden state in every unit. */
typedef struct TrigLookupEntry
{
	uint8_t flags;
	uint8_t angleToken;
	int16_t fixedPointStep;
} TrigLookupEntry;

SplineLookupEntry g_TrainSplineLookupEntry[810] =
{
  { 0u, 31u, 0 },
  { 1u, 31u, 0 },
  { 2u, 31u, 0 },
  { 3u, 31u, 0 },
  { 4u, 31u, 0 },
  { 5u, 31u, 0 },
  { 6u, 31u, 0 },
  { 7u, 31u, 0 },
  { 8u, 31u, 0 },
  { 9u, 31u, 0 },
  { 10u, 31u, 0 },
  { 11u, 31u, 0 },
  { 12u, 31u, 0 },
  { 13u, 31u, 0 },
  { 14u, 31u, 0 },
  { 15u, 31u, 0 },
  { 16u, 31u, 0 },
  { 17u, 31u, 0 },
  { 18u, 31u, 0 },
  { 19u, 31u, 0 },
  { 20u, 31u, 0 },
  { 21u, 31u, 0 },
  { 22u, 31u, 0 },
  { 23u, 31u, 0 },
  { 24u, 31u, 0 },
  { 25u, 31u, 0 },
  { 26u, 31u, 0 },
  { 27u, 31u, 0 },
  { 28u, 31u, 0 },
  { 29u, 31u, 0 },
  { 30u, 31u, 0 },
  { 31u, 31u, 0 },
  { 32u, 31u, 0 },
  { 33u, 31u, 0 },
  { 34u, 31u, 0 },
  { 35u, 31u, 0 },
  { 36u, 31u, 0 },
  { 37u, 31u, 0 },
  { 38u, 31u, 0 },
  { 39u, 31u, 0 },
  { 40u, 31u, 0 },
  { 41u, 31u, 0 },
  { 42u, 31u, 0 },
  { 43u, 31u, 0 },
  { 44u, 31u, 0 },
  { 45u, 31u, 0 },
  { 46u, 31u, 0 },
  { 47u, 31u, 0 },
  { 48u, 31u, 0 },
  { 49u, 31u, 0 },
  { 50u, 31u, 0 },
  { 51u, 31u, 0 },
  { 52u, 31u, 0 },
  { 53u, 31u, 0 },
  { 54u, 31u, 0 },
  { 55u, 31u, 0 },
  { 56u, 31u, 0 },
  { 57u, 31u, 0 },
  { 58u, 31u, 0 },
  { 59u, 31u, 0 },
  { 60u, 31u, 0 },
  { 61u, 31u, 0 },
  { 62u, 31u, 0 },
  { 63u, 31u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 32u, 0 },
  { 1u, 32u, 0 },
  { 2u, 32u, 0 },
  { 3u, 32u, 0 },
  { 4u, 32u, 0 },
  { 5u, 32u, 0 },
  { 6u, 32u, 0 },
  { 7u, 33u, 0 },
  { 8u, 33u, 0 },
  { 9u, 33u, 0 },
  { 10u, 33u, 0 },
  { 11u, 34u, 0 },
  { 12u, 34u, 0 },
  { 13u, 35u, 0 },
  { 14u, 35u, 0 },
  { 15u, 35u, 0 },
  { 16u, 36u, 0 },
  { 16u, 37u, 0 },
  { 17u, 37u, 0 },
  { 18u, 38u, 0 },
  { 19u, 38u, 0 },
  { 20u, 39u, 0 },
  { 20u, 40u, 0 },
  { 21u, 40u, 0 },
  { 22u, 41u, 0 },
  { 22u, 42u, 0 },
  { 23u, 42u, 0 },
  { 24u, 43u, 0 },
  { 24u, 44u, 0 },
  { 25u, 45u, 0 },
  { 25u, 46u, 0 },
  { 26u, 46u, 0 },
  { 27u, 47u, 0 },
  { 27u, 48u, 0 },
  { 27u, 49u, 0 },
  { 28u, 50u, 0 },
  { 28u, 51u, 0 },
  { 29u, 52u, 0 },
  { 29u, 53u, 0 },
  { 29u, 54u, 0 },
  { 29u, 55u, 0 },
  { 30u, 56u, 0 },
  { 30u, 57u, 0 },
  { 30u, 58u, 0 },
  { 30u, 59u, 0 },
  { 30u, 60u, 0 },
  { 30u, 61u, 0 },
  { 30u, 62u, 0 },
  { 31u, 63u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 32u, 0 },
  { 1u, 32u, 0 },
  { 2u, 32u, 0 },
  { 3u, 32u, 0 },
  { 4u, 32u, 0 },
  { 5u, 32u, 0 },
  { 6u, 32u, 0 },
  { 7u, 33u, 0 },
  { 8u, 33u, 0 },
  { 9u, 33u, 0 },
  { 10u, 33u, 0 },
  { 11u, 34u, 0 },
  { 12u, 34u, 0 },
  { 13u, 35u, 0 },
  { 14u, 35u, 0 },
  { 15u, 35u, 0 },
  { 16u, 36u, 0 },
  { 16u, 37u, 0 },
  { 17u, 37u, 0 },
  { 18u, 38u, 0 },
  { 19u, 38u, 0 },
  { 20u, 39u, 0 },
  { 20u, 40u, 0 },
  { 21u, 40u, 0 },
  { 22u, 41u, 0 },
  { 22u, 42u, 0 },
  { 23u, 42u, 0 },
  { 24u, 43u, 0 },
  { 24u, 44u, 0 },
  { 25u, 45u, 0 },
  { 25u, 46u, 0 },
  { 26u, 46u, 0 },
  { 27u, 47u, 0 },
  { 27u, 48u, 0 },
  { 27u, 49u, 0 },
  { 28u, 50u, 0 },
  { 28u, 51u, 0 },
  { 29u, 52u, 0 },
  { 29u, 53u, 0 },
  { 29u, 54u, 0 },
  { 29u, 55u, 0 },
  { 30u, 56u, 0 },
  { 30u, 57u, 0 },
  { 30u, 58u, 0 },
  { 30u, 59u, 0 },
  { 30u, 60u, 0 },
  { 30u, 61u, 0 },
  { 30u, 62u, 0 },
  { 31u, 63u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 32u, 0 },
  { 1u, 32u, 0 },
  { 2u, 32u, 0 },
  { 3u, 32u, 0 },
  { 4u, 32u, 0 },
  { 5u, 32u, 0 },
  { 6u, 32u, 0 },
  { 7u, 32u, 0 },
  { 8u, 32u, 0 },
  { 9u, 32u, 0 },
  { 10u, 32u, 0 },
  { 11u, 32u, 0 },
  { 12u, 32u, 0 },
  { 13u, 32u, 0 },
  { 14u, 33u, 0 },
  { 14u, 33u, 0 },
  { 15u, 33u, 0 },
  { 16u, 33u, 0 },
  { 17u, 33u, 0 },
  { 18u, 33u, 0 },
  { 19u, 34u, 0 },
  { 20u, 34u, 0 },
  { 21u, 34u, 0 },
  { 22u, 34u, 0 },
  { 23u, 34u, 0 },
  { 24u, 35u, 0 },
  { 25u, 35u, 0 },
  { 26u, 35u, 0 },
  { 27u, 36u, 0 },
  { 28u, 36u, 0 },
  { 29u, 36u, 0 },
  { 30u, 36u, 0 },
  { 31u, 37u, 0 },
  { 32u, 37u, 0 },
  { 33u, 37u, 0 },
  { 34u, 38u, 0 },
  { 35u, 38u, 0 },
  { 36u, 39u, 0 },
  { 37u, 39u, 0 },
  { 37u, 39u, 0 },
  { 38u, 40u, 0 },
  { 39u, 40u, 0 },
  { 40u, 41u, 0 },
  { 41u, 41u, 0 },
  { 42u, 41u, 0 },
  { 43u, 42u, 0 },
  { 44u, 42u, 0 },
  { 45u, 43u, 0 },
  { 46u, 43u, 0 },
  { 46u, 44u, 0 },
  { 47u, 44u, 0 },
  { 48u, 45u, 0 },
  { 49u, 45u, 0 },
  { 50u, 46u, 0 },
  { 51u, 46u, 0 },
  { 52u, 47u, 0 },
  { 52u, 47u, 0 },
  { 53u, 48u, 0 },
  { 54u, 48u, 0 },
  { 55u, 49u, 0 },
  { 56u, 50u, 0 },
  { 56u, 50u, 0 },
  { 57u, 51u, 0 },
  { 58u, 51u, 0 },
  { 59u, 52u, 0 },
  { 60u, 53u, 0 },
  { 60u, 53u, 0 },
  { 61u, 54u, 0 },
  { 62u, 55u, 0 },
  { 63u, 55u, 0 },
  { 63u, 56u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 32u, 0 },
  { 1u, 32u, 0 },
  { 2u, 32u, 0 },
  { 3u, 32u, 0 },
  { 4u, 32u, 0 },
  { 5u, 32u, 0 },
  { 6u, 32u, 0 },
  { 7u, 32u, 0 },
  { 8u, 32u, 0 },
  { 9u, 32u, 0 },
  { 10u, 32u, 0 },
  { 11u, 32u, 0 },
  { 12u, 32u, 0 },
  { 13u, 32u, 0 },
  { 14u, 33u, 0 },
  { 14u, 33u, 0 },
  { 15u, 33u, 0 },
  { 16u, 33u, 0 },
  { 17u, 33u, 0 },
  { 18u, 33u, 0 },
  { 19u, 34u, 0 },
  { 20u, 34u, 0 },
  { 21u, 34u, 0 },
  { 22u, 34u, 0 },
  { 23u, 34u, 0 },
  { 24u, 35u, 0 },
  { 25u, 35u, 0 },
  { 26u, 35u, 0 },
  { 27u, 36u, 0 },
  { 28u, 36u, 0 },
  { 29u, 36u, 0 },
  { 30u, 36u, 0 },
  { 31u, 37u, 0 },
  { 32u, 37u, 0 },
  { 33u, 37u, 0 },
  { 34u, 38u, 0 },
  { 35u, 38u, 0 },
  { 36u, 39u, 0 },
  { 37u, 39u, 0 },
  { 37u, 39u, 0 },
  { 38u, 40u, 0 },
  { 39u, 40u, 0 },
  { 40u, 41u, 0 },
  { 41u, 41u, 0 },
  { 42u, 41u, 0 },
  { 43u, 42u, 0 },
  { 44u, 42u, 0 },
  { 45u, 43u, 0 },
  { 46u, 43u, 0 },
  { 46u, 44u, 0 },
  { 47u, 44u, 0 },
  { 48u, 45u, 0 },
  { 49u, 45u, 0 },
  { 50u, 46u, 0 },
  { 51u, 46u, 0 },
  { 52u, 47u, 0 },
  { 52u, 47u, 0 },
  { 53u, 48u, 0 },
  { 54u, 48u, 0 },
  { 55u, 49u, 0 },
  { 56u, 50u, 0 },
  { 56u, 50u, 0 },
  { 57u, 51u, 0 },
  { 58u, 51u, 0 },
  { 59u, 52u, 0 },
  { 60u, 53u, 0 },
  { 60u, 53u, 0 },
  { 61u, 54u, 0 },
  { 62u, 55u, 0 },
  { 63u, 55u, 0 },
  { 63u, 56u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 7u, 0 },
  { 0u, 8u, 0 },
  { 1u, 8u, 0 },
  { 2u, 9u, 0 },
  { 3u, 10u, 0 },
  { 3u, 10u, 0 },
  { 4u, 11u, 0 },
  { 5u, 12u, 0 },
  { 6u, 12u, 0 },
  { 7u, 13u, 0 },
  { 7u, 13u, 0 },
  { 8u, 14u, 0 },
  { 9u, 15u, 0 },
  { 10u, 15u, 0 },
  { 11u, 16u, 0 },
  { 12u, 16u, 0 },
  { 12u, 17u, 0 },
  { 13u, 17u, 0 },
  { 14u, 18u, 0 },
  { 15u, 18u, 0 },
  { 16u, 19u, 0 },
  { 17u, 19u, 0 },
  { 18u, 20u, 0 },
  { 18u, 20u, 0 },
  { 19u, 21u, 0 },
  { 20u, 21u, 0 },
  { 21u, 22u, 0 },
  { 22u, 22u, 0 },
  { 23u, 22u, 0 },
  { 24u, 23u, 0 },
  { 25u, 23u, 0 },
  { 26u, 24u, 0 },
  { 27u, 24u, 0 },
  { 27u, 24u, 0 },
  { 28u, 25u, 0 },
  { 29u, 25u, 0 },
  { 30u, 26u, 0 },
  { 31u, 26u, 0 },
  { 32u, 26u, 0 },
  { 33u, 27u, 0 },
  { 34u, 27u, 0 },
  { 35u, 27u, 0 },
  { 36u, 27u, 0 },
  { 37u, 28u, 0 },
  { 38u, 28u, 0 },
  { 39u, 28u, 0 },
  { 40u, 29u, 0 },
  { 41u, 29u, 0 },
  { 42u, 29u, 0 },
  { 43u, 29u, 0 },
  { 44u, 29u, 0 },
  { 45u, 30u, 0 },
  { 46u, 30u, 0 },
  { 47u, 30u, 0 },
  { 48u, 30u, 0 },
  { 49u, 30u, 0 },
  { 50u, 30u, 0 },
  { 51u, 31u, 0 },
  { 52u, 31u, 0 },
  { 53u, 31u, 0 },
  { 54u, 31u, 0 },
  { 55u, 31u, 0 },
  { 56u, 31u, 0 },
  { 57u, 31u, 0 },
  { 58u, 31u, 0 },
  { 59u, 31u, 0 },
  { 60u, 31u, 0 },
  { 61u, 31u, 0 },
  { 62u, 31u, 0 },
  { 63u, 31u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 7u, 0 },
  { 0u, 8u, 0 },
  { 1u, 8u, 0 },
  { 2u, 9u, 0 },
  { 3u, 10u, 0 },
  { 3u, 10u, 0 },
  { 4u, 11u, 0 },
  { 5u, 12u, 0 },
  { 6u, 12u, 0 },
  { 7u, 13u, 0 },
  { 7u, 13u, 0 },
  { 8u, 14u, 0 },
  { 9u, 15u, 0 },
  { 10u, 15u, 0 },
  { 11u, 16u, 0 },
  { 12u, 16u, 0 },
  { 12u, 17u, 0 },
  { 13u, 17u, 0 },
  { 14u, 18u, 0 },
  { 15u, 18u, 0 },
  { 16u, 19u, 0 },
  { 17u, 19u, 0 },
  { 18u, 20u, 0 },
  { 18u, 20u, 0 },
  { 19u, 21u, 0 },
  { 20u, 21u, 0 },
  { 21u, 22u, 0 },
  { 22u, 22u, 0 },
  { 23u, 22u, 0 },
  { 24u, 23u, 0 },
  { 25u, 23u, 0 },
  { 26u, 24u, 0 },
  { 27u, 24u, 0 },
  { 27u, 24u, 0 },
  { 28u, 25u, 0 },
  { 29u, 25u, 0 },
  { 30u, 26u, 0 },
  { 31u, 26u, 0 },
  { 32u, 26u, 0 },
  { 33u, 27u, 0 },
  { 34u, 27u, 0 },
  { 35u, 27u, 0 },
  { 36u, 27u, 0 },
  { 37u, 28u, 0 },
  { 38u, 28u, 0 },
  { 39u, 28u, 0 },
  { 40u, 29u, 0 },
  { 41u, 29u, 0 },
  { 42u, 29u, 0 },
  { 43u, 29u, 0 },
  { 44u, 29u, 0 },
  { 45u, 30u, 0 },
  { 46u, 30u, 0 },
  { 47u, 30u, 0 },
  { 48u, 30u, 0 },
  { 49u, 30u, 0 },
  { 50u, 30u, 0 },
  { 51u, 31u, 0 },
  { 52u, 31u, 0 },
  { 53u, 31u, 0 },
  { 54u, 31u, 0 },
  { 55u, 31u, 0 },
  { 56u, 31u, 0 },
  { 57u, 31u, 0 },
  { 58u, 31u, 0 },
  { 59u, 31u, 0 },
  { 60u, 31u, 0 },
  { 61u, 31u, 0 },
  { 62u, 31u, 0 },
  { 63u, 31u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 57u, 0 },
  { 1u, 57u, 0 },
  { 2u, 58u, 0 },
  { 2u, 59u, 0 },
  { 3u, 59u, 0 },
  { 4u, 60u, 0 },
  { 4u, 61u, 0 },
  { 5u, 61u, 0 },
  { 6u, 62u, 0 },
  { 7u, 63u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 7u, 0 },
  { 0u, 7u, 0 },
  { 2u, 6u, 0 },
  { 2u, 5u, 0 },
  { 3u, 5u, 0 },
  { 4u, 4u, 0 },
  { 4u, 3u, 0 },
  { 5u, 3u, 0 },
  { 6u, 1u, 0 },
  { 7u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 },
  { 0u, 0u, 0 }
};

char g_CurrentLevelHasTrains = '\0';
uint8_t g_SpawnMaxTrainCount = 0u;
char g_ActiveTrainLineCountA = '\0';
char g_ActiveTrainLineCountB = '\0';
char g_ActiveTrainLineCountC = '\0';
int16_t g_RailAngle_South = 512;
int16_t g_RailAngle_West = 1024;
int16_t g_RailAngle_East = 768;
int16_t g_RailAngle_North = 256;

char g_IsBakeTrigLookupsExecuted = '\0';

char g_Train_SpawnActiveMapInstanceUnknown1;
CollisionFootprint3D g_SpatialCollisionScratchpad; // idb
TrainState g_TrainTable[6];
TrainPlayerContextHub g_ActiveTrainPlayerContext;
TrainPlatformExitContext g_TrainPlatformExitPool;


/* Retail call sites pass a byte (Train_DispatchEntityMessage 0045D670), while the
   definition takes int32_t and masks it (and ecx,0FFh); the original prototype and
   definition disagreed (MSVC C4028). Kept on owner request to match retail. */
void Train_Vehicle_ToggleSirenState(uint8_t trainIdx);
void Train_ExtractTelemetry(uint8_t trainIdx);
void Train_AnimateDoors(uint8_t trainIdx);

//----- (0045D620) --------------------------------------------------------
void Train_Manager_Init()
{
    g_CurrentLevelHasTrains = 0;
    if (!g_IsBakeTrigLookupsExecuted)
    {
        Math_BakeTrigonometricLookups();
        g_IsBakeTrigLookupsExecuted = 1;
    }
    if (Train_SpawnActiveMapInstances() == 20)
        g_CurrentLevelHasTrains = 1;
}

//----- (0045D650) --------------------------------------------------------
uint8_t Level_TickRailwaySubsystem()
{
    uint8_t result = 20;
    if (g_CurrentLevelHasTrains)
        Train_UpdateAll();
    else
        result = 21;
    return result;
}

//----- (0045D670) --------------------------------------------------------
uint8_t Train_DispatchEntityMessage(uint8_t commandId, uint8_t targetTrain)
{
    uint8_t result;

    result = 20;
    switch (commandId)
    {
    case 1:
        Train_Vehicle_ToggleSirenState(targetTrain);
        break;
    case 2:
        Train_Vehicle_ToggleSirenState(targetTrain);
        break;
    case 3:
        if (g_TrainTable[targetTrain].passenger_occupancy_type == 2
            && g_TrainTable[targetTrain].carriages[g_TrainTable[targetTrain].boarding_carriage_idx].structural_type_token == 14)
        {
            switch (g_TrainTable[targetTrain].movement_state)
            {
            case 6:
                g_TrainTable[targetTrain].station_stop_timer = 3;
                break;
            case 7:
                if (g_TrainTable[targetTrain].station_stop_timer == 11)
                {
                    Train_AnimateDoors(targetTrain);
                    g_TrainTable[targetTrain].station_stop_timer = 3;
                }
                else
                {
                    g_TrainTable[targetTrain].station_stop_timer = 4;
                    g_TrainTable[targetTrain].ai_fallback_state = 11;
                }
                break;
            }
        }
        break;
    case 4:
        if (g_TrainTable[targetTrain].passenger_occupancy_type == 2
            && g_TrainTable[targetTrain].carriages[g_TrainTable[targetTrain].boarding_carriage_idx].structural_type_token == 14)
        {
            switch (g_TrainTable[targetTrain].movement_state)
            {
            case 6:
                if (g_TrainTable[targetTrain].station_stop_timer == 11)
                {
                    Train_AnimateDoors(targetTrain);
                    g_TrainTable[targetTrain].station_stop_timer = 3;
                }
                else
                {
                    g_TrainTable[targetTrain].station_stop_timer = 4;
                    g_TrainTable[targetTrain].ai_fallback_state = 11;
                }
                break;
            case 7:
                g_TrainTable[targetTrain].station_stop_timer = 3;
                break;
            }
        }
        break;
    case 5:
        result = g_TrainTable[targetTrain].current_throttle;
        break;
    case 7:
        Train_ExtractTelemetry(targetTrain);
        break;
    case 8:
        result = g_TrainTable[targetTrain].activePassengerPedId;
        break;
    case 9:
        g_TrainTable[targetTrain].activePassengerPedId = Train_GetBoardingPassengerId();
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_TOKEN, 434, commandId);
        break;
    }
    return result;
}

//----- (0045D8F0) --------------------------------------------------------
TrainBoardingResult* Train_CalculateBoardingAlignment(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t clearanceRadius,
    int16_t trainEntityId)
{
    uint8_t trainIdx;
    uint8_t carriageIdx;
    int16_t posX;
    int16_t posY;
    int16_t front_x;
    int16_t front_y;
    int16_t rear_x;
    int16_t mid_x;
    int16_t rear_y;
    int16_t mid_y;
    int16_t front_quarter_y;
    int16_t front_quarter_x;
    int16_t rear_quarter_y;
    int16_t rear_quarter_x;
    int32_t radius;
    bool hit;

    trainIdx = (uint8_t)trainEntityId >> 2;
    carriageIdx = trainEntityId & 3;
    posX = worldX >> 16;
    posY = worldY >> 16;
    front_x = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX >> 16;
    rear_x = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX >> 16;
    front_y = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY >> 16;
    rear_y = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY >> 16;
    if (rear_x > front_x)
        mid_x = front_x + ((rear_x - front_x) >> 1);
    else
        mid_x = rear_x + ((front_x - rear_x) >> 1);
    if (rear_y > front_y)
        mid_y = front_y + ((rear_y - front_y) >> 1);
    else
        mid_y = rear_y + ((front_y - rear_y) >> 1);
    if (g_TrainTable[trainIdx].train_type_class == 2)
    {
        carriageIdx = 0;
        // Retail uses the full entity id as the train index here.
        trainIdx = (uint8_t)trainEntityId;
    }
    radius = (int16_t)(clearanceRadius + 40);
    hit = 0;
                    if (abs(posX - front_x) < radius && abs(posY - front_y) < radius)
                        hit = 1;
    if (!hit)
    {
        hit = 0;
                    if (abs(posX - rear_x) < radius && abs(posY - rear_y) < radius)
                        hit = 1;
        if (!hit)
        {
            hit = 0;
                    if (abs(posX - mid_x) < radius && abs(posY - mid_y) < radius)
                        hit = 1;
            if (!hit)
            {
                if (front_y < mid_y)
                    front_quarter_y = front_y + ((mid_y - front_y) >> 1);
                else
                    front_quarter_y = mid_y + ((front_y - mid_y) >> 1);
                if (mid_x > front_x)
                    front_quarter_x = front_x + ((mid_x - front_x) >> 1);
                else
                    front_quarter_x = mid_x + ((front_x - mid_x) >> 1);
                hit = 0;
                    if (abs(posX - front_quarter_x) < radius && abs(posY - front_quarter_y) < radius)
                        hit = 1;
                if (!hit)
                {
                    if (rear_y < mid_y)
                        rear_quarter_y = rear_y + ((mid_y - rear_y) >> 1);
                    else
                        rear_quarter_y = mid_y + ((rear_y - mid_y) >> 1);
                    if (mid_x > rear_x)
                        rear_quarter_x = rear_x + ((mid_x - rear_x) >> 1);
                    else
                        rear_quarter_x = mid_x + ((rear_x - mid_x) >> 1);
                    hit = 0;
                    if (abs(posX - rear_quarter_x) < radius && abs(posY - rear_quarter_y) < radius)
                        hit = 1;
                }
            }
        }
    }
    if (hit)
    {
        if ((worldZ ^ g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldZ) & 0xFFC00000)
            hit = 0;
        if (hit)
        {
            g_ActiveTrainPlayerContext.boarding.boarding_angle = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle;
            g_ActiveTrainPlayerContext.boarding.boarding_speed = g_TrainTable[trainIdx].current_throttle / (uint8_t)10;
            return &g_ActiveTrainPlayerContext.boarding;
        }
    }
    return 0;
}

//----- (0045DC90) --------------------------------------------------------
char Train_CheckStationPlatformAlignment(uint8_t trainIdx)
{
    int16_t distance;
    uint8_t carriageIdx;

    if (g_TrainTable[trainIdx].train_type_class == 1)
    {
        distance = 20;
        carriageIdx = 1;
    }
    else
    {
        distance = 27;
        carriageIdx = 0;
    }
    g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].open = 1;
    g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].open = 1;
    if (g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token == 14 || g_TrainTable[trainIdx].train_type_class != 1)
    {
        if (g_TrainTable[trainIdx].train_type_class == 1)
        {
            if ((g_WorldGridTileMapArray[g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ >> 22]
                [(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY + 3 * distance * g_SineTable[((uint16_t)(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle + 256) & 0x3FF) + 256]) >> 22]
                [(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX + 3 * distance * g_SineTable[(uint16_t)(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle + 256) & 0x3FF]) >> 22]
                & 0x70) != 0x30)
                g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].open = 0;
            if ((g_WorldGridTileMapArray[g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ >> 22]
                [(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY + 3 * distance * g_SineTable[((uint16_t)(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle - 256) & 0x3FF) + 256]) >> 22]
                [(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX + 3 * distance * g_SineTable[(uint16_t)(g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle - 256) & 0x3FF]) >> 22]
                & 0x70) != 0x30)
                g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].open = 0;
        }
        else
        {
            if ((g_WorldGridTileMapArray[g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ >> 22]
                [(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.worldY + 3 * distance * g_SineTable[((uint16_t)(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle + 256) & 0x3FF) + 256]) >> 22]
                [(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.worldX + 3 * distance * g_SineTable[(uint16_t)(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle + 256) & 0x3FF]) >> 22]
                & 0x70) != 0x30)
                g_TrainTable[trainIdx].carriages[0].doors[0].open = 0;
            if ((g_WorldGridTileMapArray[g_TrainTable[trainIdx].carriages[0].bogies[0].physics.worldZ >> 22]
                [(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.worldY + 3 * distance * g_SineTable[((uint16_t)(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle - 256) & 0x3FF) + 256]) >> 22]
                [(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.worldX + 3 * distance * g_SineTable[(uint16_t)(g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle - 256) & 0x3FF]) >> 22]
                & 0x70) != 0x30)
                g_TrainTable[trainIdx].carriages[0].doors[1].open = 0;
        }
    }
    if (g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].open || g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].open)
        return 1;
    else
        return -1;
}

//----- (0045DEE0) --------------------------------------------------------
TrainPlatformExitContext* Train_GetPlatformInteractionOffsets(uint8_t trainEntityId)
{
    bool found;
    TrainPlatformExitContext* result;
    uint8_t trainIdx;

    trainIdx = trainEntityId >> 2;
    result = 0;
    found = 0;
    g_TrainPlatformExitPool.side_doors_active[1] = 0;
    g_TrainPlatformExitPool.side_doors_active[0] = 0;
    switch (g_TrainTable[trainIdx].train_type_class)
    {
    case 1:
        if (g_TrainTable[trainIdx].station_arrival_flag == 7)
        {
            // Retail indexes carriages by the full trainEntityId, not trainEntityId & 3.
            if (g_TrainTable[trainIdx].carriages[trainEntityId].structural_type_token == 14)
            {
                if (g_TrainTable[trainIdx].carriages[trainEntityId].doors[0].open)
                {
                    g_TrainPlatformExitPool.local_offset_x[1] = 0;
                    g_TrainPlatformExitPool.local_offset_y[1] = 20;
                    found = 1;
                    g_TrainPlatformExitPool.side_doors_active[1] = found;
                }
                if (g_TrainTable[trainIdx].carriages[trainEntityId].doors[1].open)
                {
                    found = 1;
                    g_TrainPlatformExitPool.side_doors_active[0] = found;
                    g_TrainPlatformExitPool.local_offset_x[0] = 0;
                    g_TrainPlatformExitPool.local_offset_y[0] = -20;
                }
            }
        }
        break;
    case 2:
        if (g_TrainTable[trainIdx].carriages[trainEntityId].structural_type_token == 14
            && g_TrainTable[trainIdx].station_stop_timer == 2)
        {
            if (g_TrainTable[trainIdx].carriages[trainEntityId].doors[0].open)
            {
                g_TrainPlatformExitPool.local_offset_x[1] = 0;
                g_TrainPlatformExitPool.local_offset_y[1] = 27;
                found = 1;
                g_TrainPlatformExitPool.side_doors_active[1] = found;
            }
            if (g_TrainTable[trainIdx].carriages[trainEntityId].doors[1].open)
            {
                g_TrainPlatformExitPool.local_offset_x[0] = 0;
                g_TrainPlatformExitPool.local_offset_y[0] = -27;
                found = 1;
                g_TrainPlatformExitPool.side_doors_active[0] = found;
            }
        }
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_TRAIN_TYPE, 435, g_TrainTable[trainIdx].train_type_class);
        break;
    }
    if (found)
        result = &g_TrainPlatformExitPool;
    return result;
}

//----- (0045E060) --------------------------------------------------------
RenderState* Train_GetPhysicsStateFromPackedByte(uint8_t packedTrainStateBogie)
{
    return &g_TrainTable[packedTrainStateBogie >> 2].carriages[packedTrainStateBogie & 3].chassis_physics;
}

//----- (0045E400) --------------------------------------------------------
int8_t Train_CreateCarriageEntity(
    uint8_t trainIdx,
    uint8_t carriageIdx,
    uint8_t directionCode,
    int16_t baseTileX,
    int16_t baseTileY,
    int16_t baseTileZ)
{
    uint8_t bogieIdx;
    int16_t angle;
    uint8_t carriageCount;
    uint8_t carriageSpacing;
    uint8_t bogieInset;
    uint8_t modelId;
    uint16_t spriteBase;
    uint16_t frontSprite;
    uint16_t rearSprite;
    uint16_t objectInstanceID;
    int16_t carriageOffset;
    uint16_t chassisSprite;
    int16_t layerAngle;
    int16_t chassisAngle;
    int16_t carriageAngle;
    int32_t trainType;
    int32_t deltaX;
    int32_t deltaY;
    int32_t halfX;
    int32_t halfY;
    int32_t chassisX;
    int32_t chassisY;
    int32_t chassisZ;
    int32_t bogieZ;
    int16_t frontHandle;
    int16_t rearHandle;

    angle = 0;
    carriageCount = 0;
    carriageSpacing = 0;
    bogieInset = 0;
    g_TrainTable[trainIdx].carriages[carriageIdx].chain_link_completed = 0;
    switch (directionCode)
    {
    case 3:
        angle = g_RailAngle_North;
        g_TrainTable[trainIdx].carriages[carriageIdx].is_alignment_inverted = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer = 1;
        break;
    case 6:
        g_TrainTable[trainIdx].carriages[carriageIdx].is_alignment_inverted = 1;
        g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer = 2;
        angle = g_RailAngle_East;
        break;
    case 9:
        g_TrainTable[trainIdx].carriages[carriageIdx].is_alignment_inverted = 1;
        g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer = 2;
        angle = g_RailAngle_South;
        break;
    case 12:
        angle = g_RailAngle_West;
        g_TrainTable[trainIdx].carriages[carriageIdx].is_alignment_inverted = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer = 1;
        break;
    }
    trainType = g_TrainTable[trainIdx].train_type_class;
    switch (trainType)
    {
    case 1:
        carriageCount = 4;
        carriageSpacing = 126;
        bogieInset = 20;
        break;
    case 2:
        carriageCount = 1;
        carriageSpacing = 126;
        bogieInset = 30;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_TRAIN_TYPE, 440, trainType);
        break;
    }
    g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token = 14;
    g_TrainTable[trainIdx].carriages[carriageIdx].passenger_capacity = 10;
    spriteBase = g_SpriteBaseIndex_TrafficLights;
    frontSprite = spriteBase + 2;
    rearSprite = spriteBase + 2;
    if (g_TrainTable[trainIdx].train_type_class == 1)
    {
        if (g_TrainTable[trainIdx].boarding_carriage_idx == carriageIdx)
        {
            switch (g_TrainTable[trainIdx].boarding_bogie_idx)
            {
            case 0:
                frontSprite = spriteBase + 4;
                break;
            case 1:
                rearSprite = spriteBase + 4;
                break;
            }
        }
        if (g_TrainTable[trainIdx].exit_carriage_idx == carriageIdx)
        {
            switch (g_TrainTable[trainIdx].exit_bogie_idx)
            {
            case 0:
                frontSprite = spriteBase + 3;
                break;
            case 1:
                rearSprite = spriteBase + 3;
                break;
            }
        }
    }
    bogieZ = (baseTileZ - 4) << 16;
    switch (directionCode)
    {
    case 3:
    case 6:
        carriageOffset = (carriageIdx - (carriageCount >> 1)) * carriageSpacing;
        baseTileX += carriageOffset;
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics,
            (baseTileX + bogieInset) << 16,
            (baseTileY + 32) << 16,
            bogieZ,
            angle & 0x3FF,
            frontSprite);
        objectInstanceID = 2 * (carriageIdx + 4 * trainIdx);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_BOGIE,
            objectInstanceID,
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0],
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY);
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].is_spatial_registered = 1;
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics,
            (carriageSpacing - bogieInset + baseTileX) << 16,
            (baseTileY + 32) << 16,
            bogieZ,
            angle & 0x3FF,
            rearSprite);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_BOGIE,
            objectInstanceID + 1,
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1],
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY);
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].is_spatial_registered = 1;
        break;
    case 9:
    case 12:
        carriageOffset = (carriageIdx - (carriageCount >> 1)) * carriageSpacing;
        baseTileY += carriageOffset;
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics,
            (baseTileX + 32) << 16,
            (baseTileY + bogieInset) << 16,
            bogieZ,
            angle & 0x3FF,
            frontSprite);
        objectInstanceID = 2 * (carriageIdx + 4 * trainIdx);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_BOGIE,
            objectInstanceID,
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0],
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY);
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].is_spatial_registered = 1;
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics,
            (baseTileX + 32) << 16,
            (carriageSpacing - bogieInset + baseTileY) << 16,
            bogieZ,
            angle & 0x3FF,
            rearSprite);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_BOGIE,
            objectInstanceID + 1,
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1],
            &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY);
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].is_spatial_registered = 1;
        break;
    }
    switch (directionCode)
    {
    case 3:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].spline_progress_fraction =
            (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX >> 16) % 64;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].spline_progress_fraction =
            (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX >> 16) % 64;
        break;
    case 6:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].spline_progress_fraction =
            63 - (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX >> 16) % 64;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].spline_progress_fraction =
            63 - (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX >> 16) % 64;
        break;
    case 9:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].spline_progress_fraction =
            63 - (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY >> 16) % 64;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].spline_progress_fraction =
            63 - (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY >> 16) % 64;
        break;
    case 12:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].spline_progress_fraction =
            (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY >> 16) % 64;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].spline_progress_fraction =
            (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY >> 16) % 64;
        break;
    }
    modelId = carriageIdx + 4 * trainIdx;
    for (bogieIdx = 0; bogieIdx < 2; ++bogieIdx)
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX >> 22;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY >> 22;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldZ >> 22;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = directionCode;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spawn_direction = directionCode;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 1;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].slope_height_sub_step = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_on_slope_mesh = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_inside_tunnel_grade = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].global_bogie_id = bogieIdx + 2 * modelId;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].node_tracking_status = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].doors[bogieIdx].open = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].doors[bogieIdx].state_flags = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].doors[bogieIdx].object_handle = -1;
    }
    deltaX = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX
        - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX;
    halfX = (int32_t)(deltaX & 0xFFFE0001) >> 1;
    chassisX = halfX
        + (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX & 0xFFFF0000);
    deltaY = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY
        - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY;
    halfY = (int32_t)(deltaY & 0xFFFE0001) >> 1;
    chassisY = halfY
        + (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY & 0xFFFF0000);
    chassisZ = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldZ - 0x10000;
    chassisAngle = Math_Atan2_FixedPoint(deltaY, deltaX);
    g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_x = chassisX >> 6;
    g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_y = chassisY >> 6;
    g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_z = chassisZ >> 6;
    g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id = modelId;
    layerAngle = g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer == 2 ? 0x200 : 0;
    carriageAngle = (chassisAngle + layerAngle) & 0x3FF;
    if (g_TrainTable[trainIdx].train_type_class == 1)
    {
        chassisSprite = g_SpriteBaseIndex_TrafficLights;
        if (g_TrainTable[trainIdx].boarding_carriage_idx == carriageIdx)
            ++chassisSprite;
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            chassisX,
            chassisY,
            chassisZ,
            carriageAngle,
            chassisSprite);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_CARRIAGE,
            (uint8_t)g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            chassisX,
            chassisY);
        frontHandle = GlobalObject_SpawnAttached(
            (uint8_t)g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id, 2, 17, 0, 14);
        g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].object_handle = frontHandle;
        if (frontHandle != -1)
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].object = Game_GetGlobalObjectById(frontHandle);
            Object_SetSpriteOffsetAndUpdateFrame(
                g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].object_handle, 8);
        }
        rearHandle = GlobalObject_SpawnAttached(
            (uint8_t)g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id, 2, -18, 0, 14);
        g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].object_handle = rearHandle;
        if (rearHandle != -1)
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].object = Game_GetGlobalObjectById(rearHandle);
            Object_SetSpriteOffsetAndUpdateFrame(
                g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].object_handle, 8);
        }
    }
    else
    {
        RenderState_Initialize(
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            chassisX,
            chassisY,
            chassisZ,
            carriageAngle,
            g_SpriteBaseIndex_Bikes);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_CARRIAGE,
            (uint8_t)g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            chassisX,
            chassisY);
    }
    return 20;
}

//----- (0045E0A0) --------------------------------------------------------
int8_t Train_SpawnActiveMapInstances()
{
    TrainSimulationManager* manager;
    int16_t baseX;
    int16_t baseY;
    uint8_t carriageCount;
    uint8_t i;
    uint8_t direction;
    uint8_t trainIdx;
    int16_t baseZ;

    manager = Traffic_GetMaxActiveTrainCount();
    trainIdx = 0;
    g_SpawnMaxTrainCount = manager->activeTrainCount;
    g_ActiveTrainLineCountA = 0;
    g_ActiveTrainLineCountB = 0;
    g_ActiveTrainLineCountC = 0;
    if (g_SpawnMaxTrainCount)
    {
        do
        {
            direction = manager->trainLineDirections[trainIdx];
            baseX = manager->trainStartX[trainIdx] << 6;
            baseY = manager->trainStartY[trainIdx] << 6;
            baseZ = (manager->trainStartZ[trainIdx] + 1) << 6;
            if (Map_QueryTileAttributes(3, manager->trainStartX[trainIdx], manager->trainStartY[trainIdx], manager->trainStartZ[trainIdx]))
                g_TrainTable[trainIdx].train_type_class = 2;
            else
                g_TrainTable[trainIdx].train_type_class = 1;
            if (g_TrainTable[trainIdx].train_type_class != 2)
            {
                switch (g_TrainTable[trainIdx].train_type_class)
                {
                case 1:
                    switch (direction)
                    {
                    case 3u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 3;
                        g_TrainTable[trainIdx].exit_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 1;
                        g_TrainTable[trainIdx].exit_bogie_idx = 0;
                        break;
                    case 6u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].exit_carriage_idx = 3;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 0;
                        g_TrainTable[trainIdx].exit_bogie_idx = 1;
                        break;
                    case 9u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].exit_carriage_idx = 3;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 0;
                        g_TrainTable[trainIdx].exit_bogie_idx = 1;
                        break;
                    case 0xCu:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 3;
                        g_TrainTable[trainIdx].exit_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 1;
                        g_TrainTable[trainIdx].exit_bogie_idx = 0;
                        break;
                    }
                    break;
                case 2:
                    g_TrainTable[trainIdx].signal_debounce_tick = 0;
                    switch (direction)
                    {
                    case 3u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 1;
                        break;
                    case 6u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 0;
                        break;
                    case 9u:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 0;
                        break;
                    case 0xCu:
                        g_TrainTable[trainIdx].boarding_carriage_idx = 0;
                        g_TrainTable[trainIdx].boarding_bogie_idx = 1;
                        break;
                    }
                    break;
                default:
                    sys_FatalEngineError(ERR_INVALID_TRAIN_TYPE, 439, g_TrainTable[trainIdx].train_type_class);
                    break;
                }
                g_TrainTable[trainIdx].route_grid_x = manager->trainStartX[trainIdx];
                g_TrainTable[trainIdx].route_grid_y = manager->trainStartY[trainIdx];
                g_Train_SpawnActiveMapInstanceUnknown1 = 1;
                g_TrainTable[trainIdx].source_station_id = -1;
                g_TrainTable[trainIdx].target_station_id = -1;
                g_TrainTable[trainIdx].last_visited_station_id = -1;
                g_TrainTable[trainIdx].next_scheduled_station_id = -1;
                g_TrainTable[trainIdx].line_id_index = manager->trainExclusionIndices[trainIdx];
                g_TrainTable[trainIdx].emergency_stop_flag = 0;
                g_TrainTable[trainIdx].door_safety_lock = 0;
                Railway_ToggleSegmentTrackType(g_TrainTable[trainIdx].line_id_index);
                g_TrainTable[trainIdx].station_stop_timer = 2;
                g_TrainTable[trainIdx].braking_force_scalar = 0;
                g_TrainTable[trainIdx].track_node_link_id = 0;
                g_TrainTable[trainIdx].track_direction_inverted = 0;
                g_TrainTable[trainIdx].current_throttle = 0;
                g_TrainTable[trainIdx].movement_state = 6;
                g_TrainTable[trainIdx].passenger_occupancy_type = 1;
                g_TrainTable[trainIdx].station_arrival_flag = 8;
                g_TrainTable[trainIdx].incident_report_status = 0;
                g_TrainTable[trainIdx].departure_delay_ticks = 0;
                g_TrainTable[trainIdx].signal_block_override = 0;
                if (g_TrainTable[trainIdx].train_type_class == 1)
                {
                    carriageCount = 4;
                    g_TrainTable[trainIdx].max_carriages_count = 60;
                }
                else
                {
                    carriageCount = 1;
                    g_TrainTable[trainIdx].max_carriages_count = 30;
                }
                for (i = 0; carriageCount > i; ++i)
                    Train_CreateCarriageEntity(trainIdx, i, direction, baseX, baseY, baseZ);
            }
            ++trainIdx;
        } while (trainIdx != g_SpawnMaxTrainCount);
    }
    return 20;
}

//----- (0045EC30) --------------------------------------------------------
void Math_BakeTrigonometricLookups(void)
{
    uint8_t i;
    double angle;
    int16_t angleDelta;
    uint8_t yOffset;

    /* 1. Bake Shallow Spline Trajectory Tables (Offsets 90..179 and 180..269) */
    for (i = 0; i < 49; ++i)
    {
        angle = (double)i * (1.0 / 48.0);
        angleDelta = (int16_t)(angle * 256.0);

        g_TrainSplineLookupEntry[i + 90].angle_delta = angleDelta;
        g_TrainSplineLookupEntry[i + 180].angle_delta = -angleDelta;
        g_TrainSplineLookupEntry[i + 180].y_offset = 63 - g_TrainSplineLookupEntry[i + 90].y_offset;
    }

    /* 2. Bake Sharp Spline Trajectory Tables (Offsets 270..359 and 360..449) */
    for (i = 0; i < 70; ++i)
    {
        angle = (double)i * (1.0 / 150.0);
        angleDelta = (int16_t)(angle * 256.0);

        g_TrainSplineLookupEntry[i + 270].angle_delta = angleDelta;
        g_TrainSplineLookupEntry[i + 360].angle_delta = -angleDelta;
        g_TrainSplineLookupEntry[i + 360].y_offset = 63 - g_TrainSplineLookupEntry[i + 270].y_offset;
    }

    /* 3. Bake AI Spline Trajectory Tables (Offsets 450..539 and 540..629) */
    for (i = 0; i < 70; ++i)
    {
        /* Mirror Y-Offsets */
        yOffset = 63 - g_TrainSplineLookupEntry[i + 450].y_offset;
        g_TrainSplineLookupEntry[i + 450].y_offset = yOffset;
        g_TrainSplineLookupEntry[i + 540].y_offset = 63 - yOffset;

        /* Read reverse angle deltas from Sharp Table (indexing backwards from 339 down to 270) */
        angleDelta = -g_TrainSplineLookupEntry[339 - i].angle_delta;
        g_TrainSplineLookupEntry[i + 450].angle_delta = angleDelta;
        g_TrainSplineLookupEntry[i + 540].angle_delta = -angleDelta;
    }

    /* 4. Bake Sharp Stepping Tables (Offsets 630..719 and 720..809) */
    for (i = 0; i < 10; ++i)
    {
        angle = (double)(i + 70) * (1.0 / 150.0);
        angleDelta = (int16_t)(angle * 256.0);

        g_TrainSplineLookupEntry[i + 630].angle_delta = angleDelta;
        g_TrainSplineLookupEntry[i + 720].angle_delta = -angleDelta;
    }
}

//----- (00461CD0) --------------------------------------------------------
void Train_CancelBoardingForObstructedCarriages(uint8_t trainId)
{
    uint8_t carriageIndex;
    uint8_t carriageCount;

    carriageCount = g_TrainTable[trainId].train_type_class == 1 ? 4 : 1;
    for (carriageIndex = 0; carriageIndex < carriageCount; carriageIndex++)
    {
        if (g_TrainTable[trainId].carriages[carriageIndex].doors[0].open)
            Pedestrian_ClearTargetsInSector(
                g_TrainTable[trainId].carriages[carriageIndex].doors[0].anchor_x,
                g_TrainTable[trainId].carriages[carriageIndex].doors[0].anchor_y,
                g_TrainTable[trainId].carriages[carriageIndex].doors[0].anchor_z);
        if (g_TrainTable[trainId].carriages[carriageIndex].doors[1].open)
            Pedestrian_ClearTargetsInSector(
                g_TrainTable[trainId].carriages[carriageIndex].doors[1].anchor_x,
                g_TrainTable[trainId].carriages[carriageIndex].doors[1].anchor_y,
                g_TrainTable[trainId].carriages[carriageIndex].doors[1].anchor_z);
    }
}

//----- (004617A0) --------------------------------------------------------
void Train_EmitStationPassengers(uint8_t param_1)
{
    int16_t distance;
    int16_t side;
    int16_t angle;
    int16_t heading;
    uint8_t count;
    uint8_t i;

    if (g_TrainTable[param_1].train_type_class == 1)
    {
        count = 4;
        distance = 20;
    }
    else
    {
        count = 1;
        distance = 27;
    }
    for (i = 0; i < count; i++)
    {
        if (!g_TrainTable[param_1].track_node_link_id)
            continue;
        if (g_TrainTable[param_1].signal_block_override++ < 5)
            continue;
        if (g_TrainTable[param_1].carriages[i].structural_type_token != 14)
            continue;
        g_TrainTable[param_1].signal_block_override = Math_GetRandomShort() % 3;
        if (!(Math_GetRandomShort() % 6))
            continue;
        side = Math_GetRandomShort() % 2;
        if (side)
        {
            if (!g_TrainTable[param_1].carriages[i].doors[0].open)
                continue;
            angle = g_TrainTable[param_1].carriages[i].chassis_physics.angle;
            heading = (angle + 256) & 0x3FF;
            if (angle == 768 || angle == 256)
                distance = 27;
            if (Ped_SpawnPassenger(
                g_TrainTable[param_1].carriages[i].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[param_1].carriages[i].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[param_1].carriages[i].chassis_physics.worldZ,
                heading))
                g_TrainTable[param_1].track_node_link_id--;
        }
        else
        {
            if (!g_TrainTable[param_1].carriages[i].doors[1].open)
                continue;
            angle = g_TrainTable[param_1].carriages[i].chassis_physics.angle;
            heading = (angle - 256) & 0x3FF;
            if (angle == 768 || angle == 256)
                distance = 27;
            if (Ped_SpawnPassenger(
                g_TrainTable[param_1].carriages[i].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[param_1].carriages[i].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[param_1].carriages[i].chassis_physics.worldZ,
                heading))
                g_TrainTable[param_1].track_node_link_id--;
        }
    }
}

//----- (0045F550) --------------------------------------------------------
void Train_AdvanceBogieAlongSpline(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    uint8_t direction;

    direction = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction;

    switch (direction)
    {
    case 1u:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        break;
    case 2u:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 2;
        break;
    case 3u:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        break;
    case 4u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        break;
    case 5u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 2;
        break;
    case 6u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
        break;
    case 7u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        break;
    case 8u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 2;
        break;
    case 9u:
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        break;
    case 0xAu:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        --g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        break;
    case 0xBu:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 2;
        break;
    case 0xCu:
        ++g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
        break;
    default:
        return;
    }
}

//----- (0045F6E0) --------------------------------------------------------
uint8_t Train_ProcessTrackNodeTransitions(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    uint8_t tileX;
    uint8_t tileY;
    uint8_t layer;
    uint8_t result;

    result = 0;
    tileX = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x;
    layer = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer;
    tileY = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y;
    switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction)
    {
    case 2:
    case 5:
    case 8:
    case 11:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].node_tracking_status = 9;
        break;
    }
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spawn_direction = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction;
    switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spawn_direction)
    {
    case 1:
    case 2:
    case 3:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 6;
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 11;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 8;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 10;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 7;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 9;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 12;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 3;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction == 6)
            result = 23;
        break;
    case 4:
    case 5:
    case 6:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 3;
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 8;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 11;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 7;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 10;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 12;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 9;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 4;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 5;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 6;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction == 3)
            result = 23;
        break;
    case 7:
    case 8:
    case 9:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 12;
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 5;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 4;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 3;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 6;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 7;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 8;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY - 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 9;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction == 12)
            result = 23;
        break;
    case 10:
    case 11:
    case 12:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 9;
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 5;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 4;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX + 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 3;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 2;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX - 1, tileY, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 6;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 1;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 49;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer - 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 10;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer + 1))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 11;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (Map_QueryTileAttributes(1, tileX, tileY + 1, layer))
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction = 12;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction == 9)
            result = 23;
        break;
    }
    return result;
}

//----- (0045FF70) --------------------------------------------------------
void Train_ProcessBogieSplineInterpolation(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_on_slope_mesh)
    {
        switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state)
        {
        case 1:
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldZ = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer << 6) - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].slope_height_sub_step - (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction >> 3) + 60) << 16;
            break;
        case 2:
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldZ = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction >> 3) + (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer << 6) - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].slope_height_sub_step + 53) << 16;
            break;
        }
    }

    /* Calculate 2D position and heading angle based on cardinal spawn direction */
    switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spawn_direction)
    {
    case 1:
    case 2:
    case 3: /* North facing directions */
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x << 6)
            + g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].x_offset) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y << 6)
            + g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].y_offset) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.angle = (g_RailAngle_North
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].angle_delta) & 0x3FF;
        break;

    case 4:
    case 5:
    case 6: /* East facing directions */
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x << 6)
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].x_offset + 63) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y << 6)
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].y_offset + 63) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.angle = (g_RailAngle_East
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].angle_delta) & 0x3FF;
        break;

    case 7:
    case 8:
    case 9: /* South facing directions */
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x << 6)
            + g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].y_offset) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y << 6)
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].x_offset + 63) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.angle = (g_RailAngle_South
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].angle_delta) & 0x3FF;
        break;

    case 10:
    case 11:
    case 12: /* West facing directions */
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x << 6)
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].y_offset + 63) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY = ((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y << 6)
            + g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].x_offset) << 16;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.angle = (g_RailAngle_West
            - g_TrainSplineLookupEntry[90 * g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type + g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].spline_progress_fraction].angle_delta) & 0x3FF;
        break;
    }
}
//void Train_ProcessBogieSplineInterpolation(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
//{
//    int v3; // ecx
//    int v4; // eax
//    int v5; // edx
//    int16_t v6; // ax
//    int16_t v7; // ax
//    int16_t v8; // ax
//
//    v3 = 343 * carriageIdx + 1407 * trainIdx - bogieIdx + 104 * bogieIdx;
//    if (*(&g_TrainTable[0].carriages[0].bogies[0].is_on_slope_mesh + v3))
//    {
//        v4 = *(&g_TrainTable[0].carriages[0].bogies[0].elevation_slope_state + v3);
//        if (v4 == 1)
//        {
//            v5 = (*(&g_TrainTable[0].carriages[0].bogies[0].track_map_layer + v3) << 6)
//                - *(&g_TrainTable[0].carriages[0].bogies[0].slope_height_sub_step + v3)
//                - (*(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3) >> 3)
//                + 60;
//        }
//        else
//        {
//            if (v4 != 2)
//                goto LABEL_8;
//            v5 = (*(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3) >> 3)
//                + (*(&g_TrainTable[0].carriages[0].bogies[0].track_map_layer + v3) << 6)
//                - *(&g_TrainTable[0].carriages[0].bogies[0].slope_height_sub_step + v3)
//                + 53;
//        }
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldZ + v3) = v5 << 16;
//    }
//LABEL_8:
//    switch (*(&g_TrainTable[0].carriages[0].bogies[0].spawn_direction + v3))
//    {
//    case 1u:
//    case 2u:
//    case 3u:
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldX + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_x
//            + v3) << 6)
//            + g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].x_offset) << 16;
//        v6 = g_RailAngle_North;
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldY + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_y
//            + v3) << 6)
//            + g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].y_offset) << 16;
//        *(int16_t*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.angle + v3) = (v6
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].angle_delta)
//            & 0x3FF;
//        break;
//    case 4u:
//    case 5u:
//    case 6u:
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldX + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_x
//            + v3) << 6)
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].x_offset
//            + 63) << 16;
//        v7 = g_RailAngle_East;
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldY + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_y
//            + v3) << 6)
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].y_offset
//            + 63) << 16;
//        *(int16_t*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.angle + v3) = (v7
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].angle_delta)
//            & 0x3FF;
//        break;
//    case 7u:
//    case 8u:
//    case 9u:
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldX + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_x
//            + v3) << 6)
//            + g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].y_offset) << 16;
//        v8 = g_RailAngle_South;
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldY + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_y
//            + v3) << 6)
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].x_offset
//            + 63) << 16;
//        *(int16_t*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.angle + v3) = (v8
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].angle_delta)
//            & 0x3FF;
//        break;
//    case 0xAu:
//    case 0xBu:
//    case 0xCu:
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldX + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_x
//            + v3) << 6)
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].y_offset
//            + 63) << 16;
//        *(int*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.worldY + v3) = ((*(&g_TrainTable[0].carriages[0].bogies[0].track_tile_y
//            + v3) << 6)
//            + g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].x_offset) << 16;
//        *(int16_t*)((char*)&g_TrainTable[0].carriages[0].bogies[0].physics.angle + v3) = (g_RailAngle_West
//            - g_TrainSplineLookupEntry[90 * *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v3) + *(&g_TrainTable[0].carriages[0].bogies[0].spline_progress_fraction + v3)].angle_delta)
//            & 0x3FF;
//        break;
//    default:
//        return;
//    }
//}

//----- (00460310) --------------------------------------------------------
void Train_SyncCarriageChassisFromBogies(uint8_t trainIdx, uint8_t carriageIdx)
{
    int32_t x;
    int32_t y;
    int32_t rearZ;
    int32_t frontZ;

    x = ((int32_t)((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX
        - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX) & 0xFFFE0001) >> 1)
        + (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX & 0xFFFF0000);
    y = ((int32_t)((g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY
        - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY) & 0xFFFE0001) >> 1)
        + (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY & 0xFFFF0000);
    frontZ = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldZ;
    rearZ = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldZ;
    if (frontZ == rearZ)
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ = frontZ - 0x10000;
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.groundZ
            < g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.groundZ)
            g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.groundZ
                = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.groundZ - 0x10000;
        else
            g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.groundZ
                = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.groundZ - 0x10000;
    }
    else if (frontZ < rearZ)
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ = rearZ - ((int32_t)((rearZ - frontZ) & 0xFFFE0001) >> 1);
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.groundZ
            = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.groundZ - 0x10000;
    }
    else
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ = frontZ - ((int32_t)((frontZ - rearZ) & 0xFFFE0001) >> 1);
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.groundZ
            = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.groundZ - 0x10000;
    }
    g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle = Math_Atan2_FixedPoint(
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldY
            - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldY,
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[1].physics.worldX
            - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[0].physics.worldX);
    if (g_TrainTable[trainIdx].carriages[carriageIdx].layout_renderer_layer == 2)
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle = (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle + 512) & 0x3FF;
    else
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle &= 0x3FF;
    if (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_x == x >> 22
        && g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_y == y >> 22)
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX = x;
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY = y;
    }
    else
    {
        Collision_UnregisterObjectFromGrid(
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics);
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX = x;
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY = y;
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_x = x >> 22;
        g_TrainTable[trainIdx].carriages[carriageIdx].chassis_tile_y = y >> 22;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_TRAIN_CARRIAGE,
            (uint8_t)g_TrainTable[trainIdx].carriages[carriageIdx].carriage_model_id,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY);
    }
}

//----- (004604F0) --------------------------------------------------------
void Train_UpdateBogieElevation(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    uint8_t tileAttributes;

    if (g_TrainTable[trainIdx].train_type_class == 1)
    {

        tileAttributes = Map_QueryTileAttributes(
            7,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer
        );

        if (tileAttributes != 0)
        {
            if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_inside_tunnel_grade)
            {
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_inside_tunnel_grade = 0;
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 70;

                switch (tileAttributes)
                {
                case 4:
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 5;
                    break;
                case 5:
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 6;
                    break;
                }
            }
            else
            {
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 70;
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_inside_tunnel_grade = 1;

                if (tileAttributes == 4)
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 4;
                else
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 3;
            }
        }
        else if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_inside_tunnel_grade)
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 10;

            switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type)
            {
            case 1:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 7;
                break;
            case 2:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 8;
                break;
            }
        }
        else
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].curve_trajectory_type = 0;
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].deceleration_step = 64;
        }
    }
}
//void Train_UpdateBogieElevation(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
//{
//    int v3; // ecx
//    int v4; // esi
//    uint8_t TileAttributes; // al
//    int v6; // eax
//
//    v3 = trainIdx;
//    if (g_TrainTable[v3].train_type_class == 1)
//    {
//        v4 = 343 * carriageIdx + 103 * bogieIdx + v3 * 1407;
//        TileAttributes = Map_QueryTileAttributes(
//            7,
//            *(&g_TrainTable[0].carriages[0].bogies[0].track_tile_x + v4),
//            *(&g_TrainTable[0].carriages[0].bogies[0].track_tile_y + v4),
//            *(&g_TrainTable[0].carriages[0].bogies[0].track_map_layer + v4));
//        if (TileAttributes)
//        {
//            if (*(&g_TrainTable[0].carriages[0].bogies[0].is_inside_tunnel_grade + v4))
//            {
//                *(&g_TrainTable[0].carriages[0].bogies[0].is_inside_tunnel_grade + v4) = 0;
//                *(&g_TrainTable[0].carriages[0].bogies[0].deceleration_step + v4) = 70;
//                if (TileAttributes == 4)
//                {
//                    *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 5;
//                }
//                else if (TileAttributes == 5)
//                {
//                    *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 6;
//                }
//            }
//            else
//            {
//                *(&g_TrainTable[0].carriages[0].bogies[0].deceleration_step + v4) = 70;
//                *(&g_TrainTable[0].carriages[0].bogies[0].is_inside_tunnel_grade + v4) = 1;
//                if (TileAttributes == 4)
//                    *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 4;
//                else
//                    *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 3;
//            }
//        }
//        else if (*(&g_TrainTable[0].carriages[0].bogies[0].is_inside_tunnel_grade + v4))
//        {
//            *(&g_TrainTable[0].carriages[0].bogies[0].deceleration_step + v4) = 10;
//            v6 = *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4);
//            if (v6 == 1)
//            {
//                *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 7;
//            }
//            else if (v6 == 2)
//            {
//                *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 8;
//            }
//        }
//        else
//        {
//            *(&g_TrainTable[0].carriages[0].bogies[0].curve_trajectory_type + v4) = 0;
//            *(&g_TrainTable[0].carriages[0].bogies[0].deceleration_step + v4) = 64;
//        }
//    }
//}

//----- (00460630) --------------------------------------------------------
bool Train_ProcessBogieInteractions(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    bool derailed;
    union { uint32_t raw; struct { int16_t type; int16_t bogie; } part; } hit;
    int16_t otherTrain;
    int16_t otherBogie;

    derailed = 0;
    if (g_TrainTable[trainIdx].station_stop_timer != 13)
    {
        hit.raw = Train_ProbeTrackObstructions(
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldX,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldY,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldZ,
            g_TrainTable[trainIdx].current_throttle / 10,
            g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle,
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].global_bogie_id);
        switch (hit.part.type)
        {
        case 1:
        case 2:
        case 8:
        case 9:
            if (!g_TrainTable[trainIdx].carriages[carriageIdx].passenger_capacity--)
            {
                Train_TriggerCarriageDerailment(trainIdx, carriageIdx);
                derailed = 1;
            }
            break;
        case 3:
        case 5:
        case 6:
            break;
        case 4:
            g_TrainTable[trainIdx].current_throttle >>= 1;
            break;
        case 7:
            otherBogie = hit.part.bogie;
            otherTrain = otherBogie / 8;
            if ((otherTrain != trainIdx && !g_TrainTable[trainIdx].emergency_stop_flag)
                || (!g_TrainTable[trainIdx].door_safety_lock && g_TrainTable[trainIdx].emergency_stop_flag))
            {
                switch ((int16_t)(otherBogie % 2))
                {
                case 0:
                    Train_TriggerCarriageDerailment(trainIdx, carriageIdx);
                    Train_TriggerCarriageDerailment(otherTrain, (int16_t)(otherBogie % 8) / 2);
                    break;
                case 1:
                    Train_TriggerCarriageDerailment(otherTrain, (int16_t)(otherBogie % 8) / 2);
                    Train_TriggerCarriageDerailment(trainIdx, carriageIdx);
                    break;
                }
                derailed = 1;
            }
            break;
        }
    }
    return derailed;
}

//----- (00460810) --------------------------------------------------------
void Train_CheckTrainCollisions(uint8_t param_1, uint8_t param_2)
{
    uint8_t i; // bl
    CollisionFootprint3D* v5; // eax
    SpatialGridLinkNode* k; // ebp
    int16_t entityId; // cx
    uint8_t j; // [esp+13h] [ebp-Dh]
    TrainBoardingResult* contact;

    for (i = 0; param_2 > i; ++i)
    {
        if (g_TrainTable[param_1].carriages[i].structural_type_token == 14)
        {
            for (j = 0; j < 2u; ++j)
            {
                v5 = Collision_BuildBoundingMatrix(
                    g_TrainTable[param_1].carriages[i].bogies[j].physics.worldX,
                    g_TrainTable[param_1].carriages[i].bogies[j].physics.worldY,
                    g_TrainTable[param_1].carriages[i].bogies[j].physics.worldZ,
                    23,
                    63,
                    g_TrainTable[param_1].carriages[i].bogies[j].physics.angle,
                    32,
                    &g_SpatialCollisionScratchpad);
                for (k = SpatialGrid_QueryProximityArea(
                    v5,
                    SPATIAL_TYPE_TRAIN_CARRIAGE,
                    SPATIAL_TYPE_TRAIN_BOGIE,
                    g_TrainTable[param_1].carriages[i].bogies[j].global_bogie_id); k; k = k->pNextNode)
                {
                    entityId = k->entityId;
                    if ((int16_t)(entityId / 4) != param_1 && (int16_t)(entityId % 4) != i)
                    {
                        contact = Train_CalculateBoardingAlignment(
                            g_TrainTable[param_1].carriages[i].bogies[j].physics.worldX,
                            g_TrainTable[param_1].carriages[i].bogies[j].physics.worldY,
                            g_TrainTable[param_1].carriages[i].bogies[j].physics.worldZ,
                            16,
                            entityId);
                        if (contact)
                        {
                            Train_TriggerCarriageDerailment(param_1, i);
                            Train_TriggerCarriageDerailment(k->entityId / 4, k->entityId % 4);
                        }
                    }
                }
                SetSpatialQueryMutexLockZero();
            }
        }
    }
}

static __inline void Train_SetBogieSlopeHeightInline(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx, uint8_t step)
{
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].slope_height_sub_step = step;
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.groundZ = (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer << 22) - 1;
}

//----- (004609A0) --------------------------------------------------------
void Train_TriggerCarriageDerailment(uint8_t trainIdx, uint8_t carriageIdx)
{
    uint8_t i;
    int32_t other;
    StackWreckNode wreck;

    if (!g_TrainTable[trainIdx].carriages[carriageIdx].chain_link_completed)
    {
        g_TrainTable[trainIdx].carriages[carriageIdx].chain_link_completed = 1;
        g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token = 13;
        g_TrainTable[trainIdx].passenger_occupancy_type = 1;
        if (g_TrainTable[trainIdx].train_type_class == 1)
        {
            GlobalObject_DestroyInstance(g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].object_handle);
            GlobalObject_DestroyInstance(g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].object_handle);
        }
        Collision_UnregisterObjectFromGrid(
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics,
            &g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics);
        wreck.worldX = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX;
        wreck.worldY = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY;
        wreck.worldZ = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ;
        wreck.angle = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle;
        wreck.speed = g_TrainTable[trainIdx].current_throttle / 10;
        wreck.train_type_class = g_TrainTable[trainIdx].train_type_class;
        wreck.pNext = 0;
        for (i = 0; i < 2; i++)
        {
            Collision_UnregisterObjectFromGrid(
                &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics,
                &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics);
        }
        g_TrainTable[trainIdx].station_stop_timer = 4;
        g_TrainTable[trainIdx].ai_fallback_state = 11;
        Train_KillRidingPassengers(trainIdx);
        for (other = 0; other < 4; other++)
        {
            if (other != carriageIdx)
                Train_TriggerCarriageDerailment(trainIdx, other);
        }
        Train_SpawnBurningWreckageEntities(&wreck);
    }
}

//----- (00460B10) --------------------------------------------------------
void Train_CalculateBogieGroundElevation(uint8_t trainIdx, uint8_t carriageIdx, uint8_t bogieIdx)
{
    uint8_t TileAttributes; // al
    int32_t v5; // eax

    TileAttributes = Map_QueryTileAttributes(
        5,
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x,
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y,
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer);
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_on_slope_mesh = 1;
    switch (TileAttributes)
    {
    case 9u:
    case 0x11u:
    case 0x19u:
    case 0x21u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 0);
        break;
    case 0xAu:
    case 0x12u:
    case 0x1Au:
    case 0x22u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 8);
        break;
    case 0xBu:
    case 0x13u:
    case 0x1Bu:
    case 0x23u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 16);
        break;
    case 0xCu:
    case 0x14u:
    case 0x1Cu:
    case 0x24u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 24);
        break;
    case 0xDu:
    case 0x15u:
    case 0x1Du:
    case 0x25u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 32);
        break;
    case 0xEu:
    case 0x16u:
    case 0x1Eu:
    case 0x26u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 40);
        break;
    case 0xFu:
    case 0x17u:
    case 0x1Fu:
    case 0x27u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 48);
        break;
    case 0x10u:
    case 0x18u:
    case 0x20u:
    case 0x28u:
        Train_SetBogieSlopeHeightInline(trainIdx, carriageIdx, bogieIdx, 56);
        break;
    default:
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].is_on_slope_mesh = 0;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].elevation_slope_state = 1;
        switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_direction)
        {
        case 1u:
        case 2u:
        case 3u:
            if (Map_QueryTileAttributes(
                5,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x + 1,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer) == 33)
                goto LABEL_10;
            break;
        case 4u:
        case 5u:
        case 6u:
            if (Map_QueryTileAttributes(
                5,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x - 1,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer) == 25)
                goto LABEL_10;
            break;
        case 7u:
        case 8u:
        case 9u:
            if (Map_QueryTileAttributes(
                5,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y - 1,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer) == 9)
                goto LABEL_10;
            break;
        case 0xAu:
        case 0xBu:
        case 0xCu:
            if (Map_QueryTileAttributes(
                5,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_x,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_tile_y + 1,
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer) == 17)
                LABEL_10 :
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].node_tracking_status = 1;
            break;
        default:
            break;
        }
        if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].node_tracking_status == 1)
            v5 = (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].track_map_layer << 22) - 1;
        else
            v5 = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.worldZ;
        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[bogieIdx].physics.groundZ = v5;
        break;
    }
}

//----- (00460E60) --------------------------------------------------------
bool Train_CheckStationPlatformArrival(uint8_t trainIdx, uint8_t tileX, uint8_t tileY)
{
    bool arrived;
    uint8_t stationIdx;

    arrived = false;
    stationIdx = 0xFF;
    if ((uint8_t)g_TrainTable[trainIdx].last_visited_station_id != tileX
        || (uint8_t)g_TrainTable[trainIdx].next_scheduled_station_id != tileY)
        stationIdx = Railway_GetStationIndexAtCoordinates(tileX, tileY);
    if (stationIdx != 0xFF)
    {
        g_TrainTable[trainIdx].last_visited_station_id = tileX;
        g_TrainTable[trainIdx].next_scheduled_station_id = tileY;
        if (Railway_IsStationJunctionSwitchActive(stationIdx))
        {
            if ((stationIdx & 1) == 0)
            {
                arrived = true;
                g_TrainTable[trainIdx].next_route_node_id = stationIdx;
            }
            else
            {
                Railway_ToggleStationJunctionSwitch(stationIdx);
                arrived = false;
            }
        }
        else
        {
            Railway_ToggleStationJunctionSwitch(stationIdx);
            arrived = false;
        }
    }
    return arrived;
}

//----- (00460F30) --------------------------------------------------------
// Retail loads the full argument dword and masks it (`and ecx,0FFh`), so the
// index is an int masked to a byte rather than a uint8_t parameter.
void Train_Vehicle_ToggleSirenState(int32_t trainIdx)
{
    switch (g_TrainTable[trainIdx & 0xFF].passenger_occupancy_type)
    {
    case 1:
        g_TrainTable[trainIdx & 0xFF].passenger_occupancy_type = 2;
        if (g_TrainTable[trainIdx & 0xFF].station_stop_timer == 2)
        {
            g_TrainTable[trainIdx & 0xFF].station_stop_timer = 11;
        }
        else
        {
            g_TrainTable[trainIdx & 0xFF].ai_fallback_state = 11;
            g_TrainTable[trainIdx & 0xFF].station_stop_timer = 4;
        }
        switch (g_TrainTable[trainIdx & 0xFF].train_type_class)
        {
        case 1:
            g_TrainTable[trainIdx & 0xFF].max_carriages_count = 80;
            break;
        case 2:
            g_TrainTable[trainIdx & 0xFF].max_carriages_count = 50;
            break;
        }
        break;
    case 2:
        g_TrainTable[trainIdx & 0xFF].passenger_occupancy_type = 1;
        if (g_TrainTable[trainIdx & 0xFF].station_stop_timer == 11)
        {
            g_TrainTable[trainIdx & 0xFF].station_stop_timer = 12;
        }
        else
        {
            g_TrainTable[trainIdx & 0xFF].station_stop_timer = 4;
            g_TrainTable[trainIdx & 0xFF].ai_fallback_state = 12;
        }
        switch (g_TrainTable[trainIdx & 0xFF].train_type_class)
        {
        case 1:
            g_TrainTable[trainIdx & 0xFF].max_carriages_count = 60;
            break;
        case 2:
            g_TrainTable[trainIdx & 0xFF].max_carriages_count = 30;
            break;
        }
        break;
    }
}

//----- (00460FF0) --------------------------------------------------------
bool Train_IsLocomotiveCarriage(uint8_t a1)
{
    return g_TrainTable[a1].passenger_occupancy_type == 2;
}

//----- (00461010) --------------------------------------------------------
void Train_AnimateCarriageDoors(uint8_t trainIdx)
{
    uint8_t carriageIndex;
    uint8_t carriageCount;

    carriageCount = g_TrainTable[trainIdx].train_type_class == 1 ? 4 : 1;
    for (carriageIndex = 0; carriageIndex < carriageCount; carriageIndex++)
    {
        if (g_TrainTable[trainIdx].carriages[carriageIndex].structural_type_token == 14 || g_TrainTable[trainIdx].door_safety_lock)
        {
            switch (g_TrainTable[trainIdx].train_type_class)
            {
            case 1:
                if (g_TrainTable[trainIdx].carriages[carriageIndex].doors[0].object_handle != -1
                    && g_TrainTable[trainIdx].carriages[carriageIndex].doors[0].open)
                    Object_SetSpriteOffsetAndUpdateFrame(
                        g_TrainTable[trainIdx].carriages[carriageIndex].doors[0].object_handle,
                        g_TrainTable[trainIdx].station_arrival_flag);
                if (g_TrainTable[trainIdx].carriages[carriageIndex].doors[1].object_handle != -1
                    && g_TrainTable[trainIdx].carriages[carriageIndex].doors[1].open)
                    Object_SetSpriteOffsetAndUpdateFrame(
                        g_TrainTable[trainIdx].carriages[carriageIndex].doors[1].object_handle,
                        g_TrainTable[trainIdx].station_arrival_flag);
                break;
            }
        }
    }
}

//----- (00461100) --------------------------------------------------------
void Train_CheckIntersectionLookahead(uint8_t trainIdx)
{
    SpatialGridLinkNode* node;
    uint8_t junctionState;
    uint8_t bogie;

    node = 0;
    junctionState = 0;
    bogie = g_TrainTable[trainIdx].boarding_bogie_idx;
    g_TrainTable[trainIdx].station_stop_timer = 3;
    switch (g_TrainTable[trainIdx].carriages[0].bogies[bogie].track_direction)
    {
    case 1:
    case 2:
    case 3:
        node = Collision_QuerySpatialGridNeighbors(
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX + 0x800000,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldZ,
            SPATIAL_TYPE_VEHICLE,
            -1);
        break;
    case 4:
    case 5:
    case 6:
        node = Collision_QuerySpatialGridNeighbors(
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX - 0x800000,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldZ,
            SPATIAL_TYPE_VEHICLE,
            -1);
        break;
    case 7:
    case 8:
    case 9:
        node = Collision_QuerySpatialGridNeighbors(
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY - 0x800000,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldZ,
            SPATIAL_TYPE_VEHICLE,
            -1);
        break;
    case 10:
    case 11:
    case 12:
        node = Collision_QuerySpatialGridNeighbors(
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY + 0x800000,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldZ,
            SPATIAL_TYPE_VEHICLE,
            -1);
        break;
    }
    while (node)
    {
        switch (node->entityType)
        {
        case 1:
        case 6:
            g_TrainTable[trainIdx].station_stop_timer = 4;
            g_TrainTable[trainIdx].ai_fallback_state = 12;
            node->pNextNode = 0;
            break;
        }
        node = node->pNextNode;
    }
    SetSpatialQueryMutexLockZero();
    switch (g_TrainTable[trainIdx].carriages[0].bogies[bogie].track_direction)
    {
    case 1:
    case 2:
    case 3:
        junctionState = Traffic_QueryJunctionSystemState(52,
            (g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX + 0x800000) >> 22,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY >> 22);
        break;
    case 4:
    case 5:
    case 6:
        junctionState = Traffic_QueryJunctionSystemState(52,
            (g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX - 0x800000) >> 22,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY >> 22);
        break;
    case 7:
    case 8:
    case 9:
        junctionState = Traffic_QueryJunctionSystemState(52,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX >> 22,
            (g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY - 0x800000) >> 22);
        break;
    case 10:
    case 11:
    case 12:
        junctionState = Traffic_QueryJunctionSystemState(52,
            g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX >> 22,
            (g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY + 0x800000) >> 22);
        break;
    }
    if (Map_QueryTileAttributes(2,
        g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldX >> 22,
        g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldY >> 22,
        g_TrainTable[trainIdx].carriages[0].bogies[bogie].physics.worldZ >> 22))
    {
        if ((junctionState == 0 || junctionState == 1) && !g_TrainTable[trainIdx].signal_debounce_tick)
        {
            g_TrainTable[trainIdx].station_stop_timer = 4;
            g_TrainTable[trainIdx].ai_fallback_state = 12;
        }
        g_TrainTable[trainIdx].signal_debounce_tick++;
        if (g_TrainTable[trainIdx].signal_debounce_tick == 2)
            g_TrainTable[trainIdx].signal_debounce_tick = 0;
    }
}

static __inline void Train_ProcessReverseTrackTransitionInline(uint8_t trainIdx, uint8_t carriageIdx, uint8_t i)
{
    uint8_t savedCurve;
    uint8_t savedDeceleration;
    savedCurve = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type;
    savedDeceleration = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].deceleration_step;
    Train_ProcessTrackNodeTransitions(trainIdx, carriageIdx, i);
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = savedCurve;
    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].deceleration_step = savedDeceleration;
}

//----- (00461350) --------------------------------------------------------
void Train_AnimateDoors(uint8_t trainIdx)
{
    uint8_t carriageCount;
    uint8_t i;
    uint8_t carriageIdx;
    int32_t curve;

    switch (g_TrainTable[trainIdx].movement_state)
    {
    case 6:
        g_RailAngle_South = 1024;
        g_RailAngle_West = 512;
        g_RailAngle_East = 256;
        g_RailAngle_North = 768;
        g_TrainTable[trainIdx].movement_state = 7;
        break;
    case 7:
        g_RailAngle_South = 512;
        g_RailAngle_West = 1024;
        g_RailAngle_East = 768;
        g_RailAngle_North = 256;
        g_TrainTable[trainIdx].movement_state = 6;
        break;
    }
    carriageCount = g_TrainTable[trainIdx].train_type_class == 1 ? 4 : 1;
    for (carriageIdx = 0; carriageIdx < carriageCount; carriageIdx++)
    {
        for (i = 0; i < 2; i++)
        {
            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].spline_progress_fraction = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].deceleration_step - g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].spline_progress_fraction;
            switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].elevation_slope_state)
            {
            case 0:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].elevation_slope_state = 1;
                break;
            case 1:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].elevation_slope_state = 0;
                break;
            }
            switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction)
            {
            case 1:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 5;
                break;
            case 2:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 4;
                break;
            case 3:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 6;
                break;
            case 4:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 2;
                break;
            case 5:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 1;
                break;
            case 6:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 3;
                break;
            case 7:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 11;
                break;
            case 8:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 10;
                break;
            case 9:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 12;
                break;
            case 10:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 8;
                break;
            case 11:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 7;
                break;
            case 12:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_direction = 9;
                break;
            }
            Train_ProcessReverseTrackTransitionInline(trainIdx, carriageIdx, i);
            switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type)
            {
            case 1:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 2;
                break;
            case 2:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 1;
                break;
            case 3:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 6;
                break;
            case 4:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 5;
                break;
            case 5:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 4;
                break;
            case 6:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 3;
                break;
            case 7:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 8;
                break;
            case 8:
                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type = 7;
                break;
            }
            curve = g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].curve_trajectory_type;
            if (curve >= 3 && curve <= 6)
            {
                switch (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].is_inside_tunnel_grade)
                {
                case 0:
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].is_inside_tunnel_grade = 1;
                    break;
                case 1:
                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].is_inside_tunnel_grade = 0;
                    break;
                }
            }
        }
    }
}

//----- (00461640) --------------------------------------------------------
void Train_UpdateStationDoorStates(uint8_t trainIdx)
{
    uint8_t carriageIndex;
    uint8_t carriageCount;
    int16_t sideAngle;

    carriageCount = g_TrainTable[trainIdx].train_type_class == 1 ? 4 : 1;
    for (carriageIndex = 0; carriageIndex < carriageCount; carriageIndex++)
    {
        g_TrainTable[trainIdx].carriages[carriageIndex].doors[0].open = 0;
        g_TrainTable[trainIdx].carriages[carriageIndex].doors[1].open = 0;
        if (g_TrainTable[trainIdx].carriages[carriageIndex].bogies[0].track_direction == g_TrainTable[trainIdx].carriages[carriageIndex].bogies[1].track_direction
            && g_TrainTable[trainIdx].carriages[carriageIndex].structural_type_token == 14)
        {
            sideAngle = (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.angle + 256) & 0x3FF;
            if (Map_QueryTileAttributes(
                9,
                (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldX + (g_SineTable[sideAngle] << 6)) >> 22,
                (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldY + (g_SineTable[sideAngle + 256] << 6)) >> 22,
                g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldZ >> 22))
            {
                g_TrainTable[trainIdx].carriages[carriageIndex].doors[0].open = 1;
            }
            sideAngle = (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.angle - 256) & 0x3FF;
            if (Map_QueryTileAttributes(
                9,
                (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldX + (g_SineTable[sideAngle] << 6)) >> 22,
                (g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldY + (g_SineTable[sideAngle + 256] << 6)) >> 22,
                g_TrainTable[trainIdx].carriages[carriageIndex].chassis_physics.worldZ >> 22))
            {
                g_TrainTable[trainIdx].carriages[carriageIndex].doors[1].open = 1;
            }
        }
    }
}

//----- (00461990) --------------------------------------------------------
void Train_DebarkPassenger(uint8_t trainIdx, int16_t pedIndex)
{
    int16_t distance;
    uint8_t carriageIdx;
    int16_t heading;
    int32_t waypointX;
    int32_t waypointY;
    int16_t randomValue;

    if (g_TrainTable[trainIdx].train_type_class == 1)
    {
        distance = 20;
        carriageIdx = 1;
    }
    else
    {
        distance = 27;
        carriageIdx = 0;
    }
    if (g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token != 14
        && g_TrainTable[trainIdx].train_type_class == 1)
        return;
    randomValue = Math_GetRandomShort();
    g_TrainTable[trainIdx].signal_block_override = randomValue % 3;
    if (g_TrainTable[trainIdx].carriages[carriageIdx].doors[0].open)
    {
        if (g_TrainTable[trainIdx].train_type_class == 1)
        {
            heading = (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle + 256) & 0x3FF;
            waypointX = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX
                + 3 * distance * g_SineTable[heading];
            waypointY = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY
                + 3 * distance * g_SineTable[heading + 256];
            if (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle == 768
                || g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle == 256)
                distance = 27;
            if (Pedestrian_SpawnTransitPassenger(
                pedIndex,
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ,
                heading,
                waypointX,
                waypointY))
                g_TrainTable[trainIdx].track_node_link_id--;
        }
        else
        {
            heading = (g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle + 256) & 0x3FF;
            waypointX = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX
                + 3 * distance * g_SineTable[heading];
            waypointY = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY
                + 3 * distance * g_SineTable[heading + 256];
            if (Pedestrian_SpawnTransitPassenger(
                pedIndex,
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldZ,
                heading,
                waypointX,
                waypointY))
                g_TrainTable[trainIdx].track_node_link_id--;
        }
    }
    else if (g_TrainTable[trainIdx].carriages[carriageIdx].doors[1].open)
    {
        if (g_TrainTable[trainIdx].train_type_class == 1)
        {
            heading = (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle - 256) & 0x3FF;
            waypointX = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX
                + 3 * distance * g_SineTable[heading];
            waypointY = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY
                + 3 * distance * g_SineTable[heading + 256];
            if (g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle == 768
                || g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle == 256)
                distance = 27;
            if (Pedestrian_SpawnTransitPassenger(
                pedIndex,
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ,
                heading,
                waypointX,
                waypointY))
                g_TrainTable[trainIdx].track_node_link_id--;
        }
        else
        {
            heading = (g_TrainTable[trainIdx].carriages[0].bogies[0].physics.angle - 256) & 0x3FF;
            waypointX = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX
                + 3 * distance * g_SineTable[heading];
            waypointY = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY
                + 3 * distance * g_SineTable[heading + 256];
            if (Pedestrian_SpawnTransitPassenger(
                pedIndex,
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX + distance * g_SineTable[heading],
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY + distance * g_SineTable[heading + 256],
                g_TrainTable[trainIdx].carriages[0].chassis_physics.worldZ,
                heading,
                waypointX,
                waypointY))
                g_TrainTable[trainIdx].track_node_link_id--;
        }
    }
}

//----- (00461D80) --------------------------------------------------------
void Train_ExtractTelemetry(uint8_t trainIdx)
{
    uint8_t carriageIdx;

    carriageIdx = g_TrainTable[trainIdx].boarding_carriage_idx;
    if (g_TrainTable[trainIdx].train_type_class == 1)
    {
        g_ActiveTrainPlayerContext.telemetry_world_x = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldX;
        g_ActiveTrainPlayerContext.telemetry_world_y = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldY;
        g_ActiveTrainPlayerContext.telemetry_world_z = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.worldZ;
        g_ActiveTrainPlayerContext.telemetry_heading = g_TrainTable[trainIdx].carriages[carriageIdx].chassis_physics.angle;
        g_ActiveTrainPlayerContext.telemetry_throttle = g_TrainTable[trainIdx].current_throttle;
        g_ActiveTrainPlayerContext.turn_radius_limiter = 48;
        g_ActiveTrainPlayerContext.skid_threshold = 126;
    }
    else
    {
        g_ActiveTrainPlayerContext.telemetry_world_x = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX;
        g_ActiveTrainPlayerContext.telemetry_world_y = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY;
        g_ActiveTrainPlayerContext.telemetry_world_z = g_TrainTable[trainIdx].carriages[0].chassis_physics.worldZ;
        g_ActiveTrainPlayerContext.telemetry_heading = g_TrainTable[trainIdx].carriages[0].chassis_physics.angle;
        g_ActiveTrainPlayerContext.telemetry_throttle = g_TrainTable[trainIdx].current_throttle;
        g_ActiveTrainPlayerContext.turn_radius_limiter = 48;
        g_ActiveTrainPlayerContext.skid_threshold = 126;
    }
}



static __inline void Train_UpdateSignalAtTileInline(uint8_t trainIdx, uint8_t tileX, uint8_t tileY)
{
    uint8_t signalResult;

    signalResult = 20;
    if (g_TrainTable[trainIdx].source_station_id != tileX || g_TrainTable[trainIdx].target_station_id != tileY)
        signalResult = Railway_ToggleSignalByCoordinates(tileX, tileY);
    if (signalResult == 20)
    {
        g_TrainTable[trainIdx].source_station_id = tileX;
        g_TrainTable[trainIdx].target_station_id = tileY;
    }
}

static __inline bool Train_CheckRouteSegmentAtTileInline(uint8_t trainIdx, uint8_t tileX, uint8_t tileY)
{
    bool reachedSegment;

    reachedSegment = false;
    if (g_TrainTable[trainIdx].route_grid_x != tileX || g_TrainTable[trainIdx].route_grid_y != tileY)
        reachedSegment = Railway_IsSegmentAtCoordinates(tileX, tileY);
    if (reachedSegment)
    {
        g_TrainTable[trainIdx].route_grid_x = tileX;
        g_TrainTable[trainIdx].route_grid_y = tileY;
    }
    return reachedSegment;
}

//----- (0045ED80) --------------------------------------------------------
void Train_UpdateAll()
{
    uint8_t i;
    uint8_t trainCount;
    uint8_t trainType;
    uint8_t carriageCount;
    uint8_t carriageIdx;
    uint8_t trainIdx;

    trainCount = g_SpawnMaxTrainCount;
    carriageCount = 0;
    for (trainIdx = 0; trainCount > trainIdx; ++trainIdx)
    {
        trainType = g_TrainTable[trainIdx].train_type_class;
        if (trainType != 2)
        {
            if (g_TrainTable[trainIdx].station_stop_timer != 13)
            {
                switch (trainType)
                {
                case 1:
                    carriageCount = 4;
                    break;
                case 2:
                    carriageCount = 1;
                    break;
                }
                Train_CheckTrainCollisions(trainIdx, carriageCount);
                if (g_TrainTable[trainIdx].station_stop_timer != 2)
                {
                    switch (g_TrainTable[trainIdx].train_type_class)
                    {
                    case 1:
                        if (g_TrainTable[trainIdx].station_arrival_flag < 8)
                        {
                            if (g_TrainTable[trainIdx].station_arrival_flag <= 1)
                                g_TrainTable[trainIdx].station_arrival_flag = 8;
                            else
                                g_TrainTable[trainIdx].station_arrival_flag--;
                        }
                        break;
                    }
                }
                switch (g_TrainTable[trainIdx].station_stop_timer)
                {
                case 2:
                    switch (g_TrainTable[trainIdx].braking_force_scalar)
                    {
                    case 0:
                        g_TrainTable[trainIdx].station_stop_timer = 10;
                        g_TrainTable[trainIdx].target_line_index = Railway_GetNextSegmentIndex(g_TrainTable[trainIdx].line_id_index);
                        g_TrainTable[trainIdx].braking_force_scalar = 5;
                        break;
                    case 1:
                        switch (g_TrainTable[trainIdx].train_type_class)
                        {
                        case 1:
                            if (g_TrainTable[trainIdx].station_arrival_flag < 7)
                            {
                                g_TrainTable[trainIdx].station_arrival_flag++;
                            }
                            else
                            {
                                g_TrainTable[trainIdx].braking_force_scalar = 3;
                                g_TrainTable[trainIdx].state_modifier_flag = 1;
                                g_TrainTable[trainIdx].signal_block_override = 5;
                                g_TrainTable[trainIdx].incident_report_status = 1;
                            }
                            break;
                        case 2:
                            g_TrainTable[trainIdx].braking_force_scalar = 3;
                            g_TrainTable[trainIdx].state_modifier_flag = 1;
                            g_TrainTable[trainIdx].signal_block_override = 5;
                            break;
                        }
                        Audio_PlaySpatialWorldSFX_IfInitialized(
                            g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX,
                            g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY,
                            0,
                            41);
                        break;
                    case 2:
                        if (g_TrainTable[trainIdx].state_modifier_flag == 1)
                        {
                            g_TrainTable[trainIdx].state_modifier_flag = 0;
                            g_TrainTable[trainIdx].track_node_link_id = 100;
                        }
                        else if (g_TrainTable[trainIdx].track_node_link_id == 0)
                        {
                            g_TrainTable[trainIdx].braking_force_scalar = 4;
                            Train_CancelBoardingForObstructedCarriages(trainIdx);
                            g_TrainTable[trainIdx].incident_report_status = 0;
                        }
                        else
                        {
                            g_TrainTable[trainIdx].track_node_link_id--;
                        }
                        break;
                    case 3:
                        if (g_TrainTable[trainIdx].state_modifier_flag)
                        {
                            g_TrainTable[trainIdx].state_modifier_flag = 0;
                            if (g_TrainTable[trainIdx].train_type_class == 1)
                                g_TrainTable[trainIdx].track_node_link_id = Math_GetRandomShort() % 16;
                            else
                                g_TrainTable[trainIdx].track_node_link_id = Math_GetRandomShort() % 8;
                            g_TrainTable[trainIdx].departure_delay_ticks = 100;
                        }
                        else if (g_TrainTable[trainIdx].track_node_link_id
                            && g_TrainTable[trainIdx].departure_delay_ticks--)
                        {
                            Train_EmitStationPassengers(trainIdx);
                        }
                        else
                        {
                            g_TrainTable[trainIdx].state_modifier_flag = 1;
                            g_TrainTable[trainIdx].braking_force_scalar = 2;
                        }
                        break;
                    case 4:
                        switch (g_TrainTable[trainIdx].train_type_class)
                        {
                        case 1:
                            if (g_TrainTable[trainIdx].station_arrival_flag > 1)
                            {
                                g_TrainTable[trainIdx].station_arrival_flag--;
                            }
                            else
                            {
                                g_TrainTable[trainIdx].braking_force_scalar = 0;
                                g_TrainTable[trainIdx].station_arrival_flag = 8;
                            }
                            break;
                        case 2:
                            g_TrainTable[trainIdx].braking_force_scalar = 0;
                            break;
                        }
                        Audio_PlaySpatialWorldSFX_IfInitialized(
                            g_TrainTable[trainIdx].carriages[0].chassis_physics.worldX,
                            g_TrainTable[trainIdx].carriages[0].chassis_physics.worldY,
                            0,
                            41);
                        break;
                    case 5:
                        Train_UpdateStationDoorStates(trainIdx);
                        g_TrainTable[trainIdx].braking_force_scalar = 1;
                        g_TrainTable[trainIdx].station_arrival_flag = 1;
                        break;
                    }
                    break;
                case 3:
                    if (g_TrainTable[trainIdx].train_type_class == 2 && g_TrainTable[trainIdx].passenger_occupancy_type == 1)
                        Train_CheckIntersectionLookahead(trainIdx);
                    g_TrainTable[trainIdx].current_throttle++;
                    if (g_TrainTable[trainIdx].current_throttle > g_TrainTable[trainIdx].max_carriages_count)
                        g_TrainTable[trainIdx].current_throttle = g_TrainTable[trainIdx].max_carriages_count;
                    break;
                case 4:
                    if (g_TrainTable[trainIdx].current_throttle == 0)
                    {
                        g_TrainTable[trainIdx].track_direction_inverted = 0;
                        g_TrainTable[trainIdx].station_stop_timer = g_TrainTable[trainIdx].ai_fallback_state;
                        g_TrainTable[trainIdx].door_safety_lock = 0;
                    }
                    else
                    {
                        g_TrainTable[trainIdx].current_throttle--;
                    }
                    break;
                case 9:
                    if (!Railway_IsStationJunctionSwitchActive(g_TrainTable[trainIdx].next_route_node_id))
                    {
                        Railway_ToggleStationJunctionSwitch(g_TrainTable[trainIdx].next_route_node_id);
                        g_TrainTable[trainIdx].station_stop_timer = 3;
                    }
                    break;
                case 10:
                    if (!Railway_GetSegmentTrackType(g_TrainTable[trainIdx].target_line_index))
                    {
                        Railway_ToggleSegmentTrackType(g_TrainTable[trainIdx].line_id_index);
                        Railway_ToggleSegmentTrackType(g_TrainTable[trainIdx].target_line_index);
                        g_TrainTable[trainIdx].line_id_index = g_TrainTable[trainIdx].target_line_index;
                        g_TrainTable[trainIdx].station_stop_timer = 3;
                    }
                    break;
                case 12:
                    if (g_TrainTable[trainIdx].movement_state == 7)
                        Train_AnimateDoors(trainIdx);
                    g_TrainTable[trainIdx].station_stop_timer = 2;
                    g_TrainTable[trainIdx].braking_force_scalar = 5;
                    break;
                }
                for (carriageIdx = 0; carriageCount > carriageIdx; ++carriageIdx)
                {
                    if (g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token == 14)
                    {
                        for (i = 0; i < 2; ++i)
                        {
                            if (g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token == 14)
                            {
                                Collision_UnregisterObjectFromGrid(
                                    &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics,
                                    &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics);
                                if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].spline_progress_fraction
                                    >= g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].deceleration_step)
                                {
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].spline_progress_fraction -=
                                        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].deceleration_step;
                                    if (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].node_tracking_status)
                                        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].node_tracking_status--;
                                    if (g_TrainTable[trainIdx].train_type_class == 2)
                                    {
                                        Train_AdvanceBogieAlongSpline(trainIdx, carriageIdx, i);
                                        Train_ProcessTrackNodeTransitions(trainIdx, carriageIdx, i);
                                    }
                                    else
                                    {
                                        Train_AdvanceBogieAlongSpline(trainIdx, carriageIdx, i);
                                        Train_ProcessTrackNodeTransitions(trainIdx, carriageIdx, i);
                                        Train_UpdateBogieElevation(trainIdx, carriageIdx, i);
                                    }
                                    if (g_TrainTable[trainIdx].passenger_occupancy_type == 1
                                        && g_TrainTable[trainIdx].boarding_carriage_idx == carriageIdx
                                        && g_TrainTable[trainIdx].boarding_bogie_idx == i)
                                    {
                                        Train_UpdateSignalAtTileInline(
                                            trainIdx,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_x,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_y);
                                        if (Train_CheckRouteSegmentAtTileInline(
                                            trainIdx,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_x,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_y))
                                        {
                                            g_TrainTable[trainIdx].ai_fallback_state = 2;
                                            g_TrainTable[trainIdx].station_stop_timer = 4;
                                        }
                                        if (Train_CheckStationPlatformArrival(
                                            trainIdx,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_x,
                                            g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_y))
                                        {
                                            g_TrainTable[trainIdx].ai_fallback_state = 9;
                                            g_TrainTable[trainIdx].station_stop_timer = 4;
                                        }
                                    }
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics.worldX =
                                        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_x << 22;
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics.worldY =
                                        g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_tile_y << 22;
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics.worldZ =
                                        (g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].track_map_layer << 22) + 0x3C0000;
                                    Train_CalculateBogieGroundElevation(trainIdx, carriageIdx, i);
                                }
                                Train_ProcessBogieSplineInterpolation(trainIdx, carriageIdx, i);
                                SpatialGrid_RegisterObject(
                                    SPATIAL_TYPE_TRAIN_BOGIE,
                                    i + 2 * (carriageIdx + 4 * trainIdx),
                                    &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics,
                                    &g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics,
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics.worldX,
                                    g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].physics.worldY);
                                g_TrainTable[trainIdx].carriages[carriageIdx].bogies[i].spline_progress_fraction +=
                                    g_TrainTable[trainIdx].current_throttle / 10;
                                Train_ProcessBogieInteractions(trainIdx, carriageIdx, i);
                            }
                        }
                        if (g_TrainTable[trainIdx].carriages[carriageIdx].structural_type_token == 14)
                            Train_SyncCarriageChassisFromBogies(trainIdx, carriageIdx);
                    }
                }
            }
            Train_AnimateCarriageDoors(trainIdx);
            trainCount = g_SpawnMaxTrainCount;
        }
    }
}

//----- (00461E70) --------------------------------------------------------
TrainState* Train_GetStateForIndex(int16_t trainIdx)
{
    return &g_TrainTable[trainIdx];
}

//----- (00461E90) --------------------------------------------------------
int16_t Train_GetMaxSpawnTrainCount()
{
    return g_SpawnMaxTrainCount;
}

//----- (00461EA0) --------------------------------------------------------
bool Train_AnyTrainDerailed()
{
    int32_t train;
    int32_t carriage;

    for (train = 0; train < g_SpawnMaxTrainCount; train++)
    {
        if (g_TrainTable[train].station_stop_timer == 13)
            return true;
        for (carriage = 0; carriage < 4; carriage++)
        {
            if (g_TrainTable[train].carriages[carriage].structural_type_token == 13)
                return true;
        }
    }
    return false;
}
