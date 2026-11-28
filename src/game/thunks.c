/* Original executable forwarding entry points. */
#include "thunks.h"
#include "platform/audio.h"
#include "platform/cdaudio.h"
#include "asmutil.h"
#include "spritequeue.h"
#include "ped.h"

//----- (0040CDA0) --------------------------------------------------------
void j_Rand_SeedHistoryInit(void)
{
    Rand_SeedHistoryInit();
}

//----- (004356E0) --------------------------------------------------------
void j_Sprite_ResetRenderQueue(void)
{
    Sprite_ResetRenderQueue();
}

//----- (00451E50) --------------------------------------------------------
void j_AI_TickWorldEntities(void)
{
    AI_TickWorldEntities();
}

//----- (00458260) --------------------------------------------------------
/* Retail forwarding entry: E9 to Audio_UpdateMusicLifecycle at 00471A30. */
void j_Audio_UpdateMusicLifecycle(void)
{
    Audio_UpdateMusicLifecycle();
}
