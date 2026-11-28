#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "compat_stdint.h"

#pragma pack(push, 1)

/* Retail divides these sizes signed (cdq/sar at 00426C98, 00426E54). */
typedef struct style_header_24bit
{
	int32_t version_code;
	int32_t side_size;
	int32_t lid_size;
	int32_t aux_size;
	int32_t anim_size;
	int32_t clut_size;
	int32_t tileclut_size;
	int32_t spriteclut_size;
	int32_t newcarclut_size;
	int32_t fontclut_size;
	int32_t palette_index_size;
	int32_t object_info_size;
	int32_t car_size;
	int32_t sprite_info_size;
	int32_t sprite_graphics_size;
	int32_t sprite_numbers_size;
} style_header_24bit;

typedef struct loaded_anim
{
	uint8_t block;
	uint8_t which;
	uint8_t speed;
	uint8_t frame_count;
	uint8_t frame[];
} loaded_anim;

typedef struct list_anim
{
	uint8_t counter;
	uint8_t current_frame;
	struct loaded_anim* loaded;
} list_anim;

#pragma pack(pop)

extern uint8_t g_JapaneseFontGlyphScaleOverride;
extern int32_t g_HardwareTotalClutPages;
extern uint8_t* g_pAlignedTileGraphicsBuffer;
extern uint8_t* g_VramTexCacheBasePtr;
extern int16_t* g_pPaletteIndexBuffer;
extern int32_t g_TotalStylePagesCount;

extern int16_t g_ActiveLidTexRegistry[256];
extern int16_t g_ActiveSideTexRegistry[256];

extern int32_t g_CanvasTotalPixels;
extern int32_t g_CanvasWidth;
extern int32_t g_CanvasHeight;
extern int32_t g_CanvasTotalDwords;
extern void* g_CanvasBufferPtr;

extern int32_t g_VramHardwareMemoryOffset;
extern int32_t g_HardwareBaseClutPages;

void Gfx_FreeLevelGraphics();
void Animation_LinkTextureOffsets(uint8_t dynamicIndex, uint32_t textureAreaType, uint8_t originalTexureId, int32_t animProfile);
void Gfx_LoadStyleForCurrentMap();
void Graphics_PaletteConvertAndReload();
void Game_SetActiveMissionZero();
int32_t World_GetCurrentStyleIdForCity();
void Mgl_Engine_SetRenderTargetCanvas(int32_t width, int32_t height, void* pPixelBuffer);
void Game_SetSelectedStyleNumber(int32_t styleNumber, uint8_t systemPriority);
uint8_t Map_Tiles_GetNextLidIndex();
uint8_t Map_Tiles_GetNextBlockIndex();

#endif