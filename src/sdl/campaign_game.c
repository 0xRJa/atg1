#include "campaign_game.h"
#include "campaign.h"
#include "graphics.h"
#include "triggers.h"

void Campaign_ApplyTextureAttributes(int32_t style)
{
    /* gta_uk.exe 004A20B1: additions to the original style-1 attributes. */
    static const uint8_t londonAttributes[] = { 52, 54, 57, 97, 155, 157, 180 };
    uint32_t i;

    if (!Campaign_IsLondon())
        return;

    /* London 004F7408. Collision_TestSpecialWallFeature reads this too. */
    for (i = 0; i < 4; ++i)
        g_CityStyleSpecialTextureTable[i] = 142;

    if (style == 1)
    {
        for (i = 0; i < sizeof(londonAttributes); ++i)
            g_TextureCollisionAttributeTable[londonAttributes[i]] = 1;
        g_TextureCollisionAttributeTable[142] = 0;
    }
}

void Campaign_AdjustStyleAnimation(struct loaded_anim* animation)
{
    /* London 004A6772 advances by the original count before 004A6778
       removes the eleventh frame. Keep the next record at its original offset. */
    if (Campaign_IsLondon() && animation->frame_count == 11)
        animation->frame_count = 10;
}

bool Campaign_ShouldRedirectVehicleApproach(int16_t relativeAngle)
{
    /* GTA1 0044FE55: angle < 416; London 00478347: angle > 600.
       Both callers have already collapsed the open interval (416,600) to 0. */
    return Campaign_IsLondon() ? relativeAngle > 600 : relativeAngle < 416;
}

void Campaign_AdjustChassisSlide(struct PedEntityStruct* ped, int16_t* endHeading)
{
    if (!Campaign_IsLondon())
        return;

    /* London 004760DF/004760E7 reverses the initial +/-128 turn.
       At the ends, 00476325/0047633F uses heading-256 instead of +256. */
    ped->turnAngleDelta = -ped->turnAngleDelta;
    if (endHeading)
        *endHeading = (*endHeading + 512) & 0x3FF;
}

int16_t Campaign_ConvertibleDriverOffset(void)
{
    /* GTA1 00442F79 and its entry state use +6. London 00468A46
       (spawned driver) and 00469A11 (entry completed) use -6. */
    return Campaign_IsLondon() ? -6 : 6;
}

/* CLUTs are columns: successive colors are 256 bytes apart. */
static uint8_t* StylePalette(int32_t index)
{
    int32_t palette = g_pPaletteIndexBuffer[index];
    return g_VramTexCacheBasePtr + 1024 * (palette & ~63) + 4 * (palette & 63);
}

static void ScalePalette(uint8_t* destination, const uint8_t* source, uint32_t percent)
{
    int32_t color;
    int32_t channel;
    for (color = 0; color < 256; ++color)
        for (channel = 0; channel < 3; ++channel)
            destination[color * 256 + channel] =
                (uint8_t)((uint32_t)source[color * 256 + channel] * percent / 100);
}

void Campaign_ApplyStylePaletteShading(int32_t sideCount, int32_t lidCount, int32_t auxCount)
{
    /* UK 0044B7C0 shades every lid from slot 0 into slots 1/2/3.
       UK 0044B920 shades auxiliary tiles 25..31 from slot 3 into slots 0/1/2.
       The water frames share those auxiliary palette entries. */
    static const uint32_t lidPercent[3] = { 70, 100, 100 };
    static const uint32_t auxPercent[3] = { 100, 70, 100 };
    int32_t tile;
    int32_t variant;
    int32_t base;
    if (!Campaign_IsLondon())
        return;
    for (tile = 0; tile < lidCount; ++tile)
    {
        base = 4 * (sideCount + tile);
        for (variant = 0; variant < 3; ++variant)
            ScalePalette(StylePalette(base + variant + 1), StylePalette(base), lidPercent[variant]);
    }
    for (tile = 25; tile < 32 && tile < auxCount; ++tile)
    {
        base = 4 * (sideCount + lidCount + tile);
        for (variant = 0; variant < 3; ++variant)
            ScalePalette(StylePalette(base + variant), StylePalette(base + 3), auxPercent[variant]);
    }
}
