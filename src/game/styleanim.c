#include "styleanim.h"
#include "graphics.h"
#include "system.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Level_AnimateMapStyleTextures */
#include "animface.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
#ifdef ATG_ENHANCEMENTS
#include "campaign_game.h"
#endif

list_anim g_ActiveAnimationTable[170];
list_anim* g_pAnimationTableTrack;
int g_StyleAnimationCount;

//----- (0045D130) --------------------------------------------------------
void Style_ParseAnimations(uint8_t* pAnimScriptBuffer)
{
    struct loaded_anim* record;
    int32_t count;
    int32_t index;

    record = (struct loaded_anim*)(pAnimScriptBuffer + 1);
    count = *pAnimScriptBuffer;
    g_pAnimationTableTrack = g_ActiveAnimationTable;
    g_StyleAnimationCount = count;
    if ((uint32_t)(6 * count) > 0x400)
        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 31, 6 * count - 1024);
    if (g_StyleAnimationCount > 0)
    {
        index = 0;
        do
        {
            g_pAnimationTableTrack[index].loaded = record;
            g_pAnimationTableTrack[index].counter = 0;
            g_pAnimationTableTrack[index].current_frame = 0;
            record = (struct loaded_anim*)((uint8_t*)record + g_pAnimationTableTrack[index].loaded->frame_count + 4);
#ifdef ATG_ENHANCEMENTS
            /* gta_uk.exe 004A6772-004A677A: advance the record before reducing count 11. */
            Campaign_AdjustStyleAnimation(g_pAnimationTableTrack[index].loaded);
#endif
            ++index;
        } while (index < g_StyleAnimationCount);
    }
}

//----- (0045D1C0) --------------------------------------------------------
void Level_AnimateMapStyleTextures()
{
    int32_t i;
    list_anim* track;
    struct loaded_anim* loaded;
    uint8_t counter;
    uint8_t frame;

    for (i = 0; g_StyleAnimationCount > i; ++i)
    {
        track = &g_pAnimationTableTrack[i];
        loaded = track->loaded;
        counter = track->counter + 1;
        track->counter = counter;
        if (loaded->speed == counter)
        {
            track->counter = 0;
            frame = track->current_frame + 1;
            track->current_frame = frame;
            if (loaded->frame_count < frame)
            {
                track->current_frame = 0;
                Animation_LinkTextureOffsets(loaded->block, loaded->which, loaded->block, loaded->which);
            }
            else
            {
                Animation_LinkTextureOffsets(loaded->block, loaded->which, loaded->frame[frame - 1], 2);
            }
        }
    }
}
