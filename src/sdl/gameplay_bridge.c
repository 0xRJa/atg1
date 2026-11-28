#include "hw_render.h"
#include "game.h"
#include "collision.h"
#include "map.h"
#include "pause_map.h"

static void DrawWorldAndHud(void)
{
    if (g_RenderSpritesEnabled)
        World_QuerySpatialSector();

    World_TileSectorBatchAndDraw();

    Hw_BeginHudPass();

    Game_DrawHUD();
    AtgPauseMap_DrawWaypoint();

    Hw_EndHudPass();
}

void Game_Draw(void)
{
    AtgPauseMap_NoteGameFrame();
    if (g_FrameSkipMode)
    {
        if (g_FrameSkipMode == 1 && !g_RenderTickCounter--)
        {
            DrawWorldAndHud();
            g_RenderTickCounter = 4;
        }
    }
    else
    {
        DrawWorldAndHud();
    }
}
