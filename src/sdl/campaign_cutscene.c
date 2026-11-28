#include "campaign_cutscene.h"
#include "campaign.h"
#include "menu.h"
#include "text.h"
#include "language.h"

typedef struct LondonCutscene
{
    int32_t overlayCount;
    const char* background;
    Position2D positions[5];
    const char* lowFonts[5];
    const char* highFonts[5];
    const char* subtitles[10];
    char timelines[6][296];
} LondonCutscene;

#include "london_cutscene_data.h"
#include "london61_cutscene_data.h"

const char* Campaign_1961CutsceneFont(int32_t layer, bool highColor)
{
    /* Gta_61.exe resource tables 004FC888/004FC8A0, five layers. The pack
       supplies indexed fonts only; the host supports those at either depth. */
    (void)highColor;
    return s_london61Cutscene.lowFonts[layer];
}

/* gta_uk.exe loader 00436830; resource tables 004F31C0 and 004FC8A0..004FC9CF. */
void Campaign_ApplyLondonCutsceneResources(void)
{
    int32_t scene;
    int32_t layer;

    if (!Campaign_IsLondon())
        return;
    if (Campaign_IsLondon61())
    {
        g_CutsceneFrameCounts[0] = s_london61Cutscene.overlayCount;
        g_CutsceneFilePaths[0] = (char*)s_london61Cutscene.background;
        for (scene = 1; scene < 6; ++scene) g_CutsceneFrameCounts[scene] = 0;
        return;
    }
    for (scene = 0; scene < 4; ++scene)
    {
        g_CutsceneFrameCounts[scene] = s_londonCutscenes[scene].overlayCount;
        /* Legacy menu pointers are char*, but only read these literals. */
        g_CutsceneFilePaths[scene] = (char*)s_londonCutscenes[scene].background;
        for (layer = 0; layer < 4; ++layer)
        {
            g_CutsceneFontNames_LowColor[scene][layer] = (char*)s_londonCutscenes[scene].lowFonts[layer];
            g_CutsceneFontNames_HighColor[scene][layer] = (char*)s_londonCutscenes[scene].highFonts[layer];
        }
    }
    g_CutsceneFrameCounts[4] = 0;
    g_CutsceneFrameCounts[5] = 0;
}

int32_t Campaign_CutsceneFallbackLength(void)
{
    /* London 0043ADE4: 295 ticks, with a 296-byte row stride. */
    return Campaign_IsLondon() ? 295 : 192;
}

/* gta_uk.exe 0043ADB0; draw indices 0043AE32/0043AE50 and subtitles 0043AE92. */
bool Campaign_DrawLondonCutsceneFrames(int32_t frame)
{
    const LondonCutscene* scene;
    int32_t layer;
    uint8_t cue;
    char glyph[2];

    if (!Campaign_IsLondon())
        return false;
    if (g_RequestedCutsceneIndex < 0 || g_RequestedCutsceneIndex >= (Campaign_IsLondon61() ? 1 : 4) || frame < 0 || frame >= 296)
        return true;
    scene = Campaign_IsLondon61() ? &s_london61Cutscene : &s_londonCutscenes[g_RequestedCutsceneIndex];
    for (layer = 0; layer < scene->overlayCount; ++layer)
    {
        cue = (uint8_t)scene->timelines[layer][frame];
        /* The retail rows end with NUL padding. Do not turn that into glyph -48. */
        if (cue > '0' && cue <= '8')
        {
            glyph[0] = (char)(cue - '0');
            glyph[1] = '\0';
            UI_DrawText(g_LoadedCutsceneResources[layer], scene->positions[layer].world_x,
                        scene->positions[layer].world_y, glyph);
        }
    }
    cue = (uint8_t)scene->timelines[Campaign_IsLondon61() ? 5 : 4][frame];
    /* ':' is London's tenth subtitle cue (58 - 48), not a text character. */
    if (cue > '0' && cue <= ':')
        Font_DrawCenteredString(g_FontSheet_CutText,
                               GetLanguageTextString(scene->subtitles[cue - '1']),
                               0, 2 * (240 - g_FontSheet_CutText->charHeight), 640);
    return true;
}
