#ifndef RENDERSTATE_H
#define RENDERSTATE_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct sprite_numbers_struct
{
	uint16_t SPR_ARROW;
	uint16_t SPR_DIGITS;
	uint16_t SPR_BOAT;
	uint16_t SPR_BOX;
	uint16_t SPR_BUS;
	uint16_t SPR_CAR;
	uint16_t SPR_OBJECT;
	uint16_t SPR_PED;
	uint16_t SPR_SPEEDO;
	uint16_t SPR_TANK;
	uint16_t SPR_TRAFFIC_LIGHTS;
	uint16_t SPR_TRAIN;
	uint16_t SPR_TRDOORS;
	uint16_t SPR_BIKE;
	uint16_t SPR_TRAM;
	uint16_t SPR_WBUS;
	uint16_t SPR_WCAR;
	uint16_t SPR_EX;
	uint16_t SPR_TUMCAR;
	uint16_t SPR_TUMTRUCK;
	uint16_t SPR_FERRY;
} sprite_numbers_struct;

typedef struct delta_info_struct
{
	uint16_t size;
	uint8_t* ptr;
} delta_info_struct;

typedef struct sprite_info_struct
{
	uint8_t w;
	uint8_t h;
	uint8_t maxSpriteFrames;
	uint8_t ws;
	uint16_t size;
	int16_t spriteId;
	uint8_t* ptr;
	struct delta_info_struct delta[];
} sprite_info_struct;

#pragma pack(pop)

#pragma pack(push, 1)
typedef struct RenderState
{
	int32_t worldX;
	int32_t worldY;
	int32_t worldZ;
	int32_t groundZ;
	uint8_t paletteId;
	int16_t spriteVramClut;
	uint8_t is_translucent;
	uint16_t spriteId;
	int16_t angle;
	int16_t last_rendered_angle;
	uint32_t required_texture_mask;
	int32_t grid_snapshot_x;
	int32_t grid_snapshot_y;
	int32_t rotated_corner_x0;
	int32_t rotated_corner_y0;
	int32_t rotated_corner_x1;
	int32_t rotated_corner_y1;
	int32_t rotated_corner_x2;
	int32_t rotated_corner_y2;
	int32_t rotated_corner_x3;
	int32_t rotated_corner_y3;
	struct sprite_info_struct* pSpriteInfo;
	void* pLastRenderedHeader;
	struct RenderState* pNextAttached;
	uint16_t preWreckSpriteId;
	uint32_t preWreckTextureMask;
} RenderState;

struct RenderableEntry
{
	struct RenderState visual_sprite;
};

typedef struct vram_page_slot
{
	uint8_t* pTextureSource;
	sprite_info_struct* vram_page_id;
	int32_t flags; /* signed: jge against the mask at 00472BA0 */
	uint32_t lruClock;
} vram_page_slot;

typedef struct SpriteCategoryTracker
{
	int32_t unknown0;
	int32_t minSpriteIndex;
	int32_t activeCount;
	int32_t maxSpriteIndex;
} SpriteCategoryTracker;

typedef struct SpriteTreeNode SpriteTreeNode;

typedef struct SpriteTreeNode
{
	struct RenderState* pSpritePayload;
	int32_t sortKey;
	struct SpriteTreeNode* pLeftChild;
	struct SpriteTreeNode* pRightChild;
} SpriteTreeNode;

typedef struct SpriteCategoryHeader
{
	RenderState* pSpritePayload;
	uint8_t field4_0x4;
	uint8_t field5_0x5;
	uint8_t field6_0x6;
	uint8_t field7_0x7;
	uint8_t field8_0x8;
	uint8_t field9_0x9;
	uint8_t field10_0xa;
	uint8_t field11_0xb;
	struct SpriteTreeNode* pTreeRoot;
} SpriteCategoryHeader;

#pragma pack(pop)

extern uint16_t g_SpriteBaseIndex_Cars;
extern uint16_t g_SpriteBaseIndex_Buses;
extern uint16_t g_SpriteBaseIndex_TrafficLights;
extern uint16_t g_SpriteBaseIndex_Tanks;
extern uint16_t g_SpriteBaseIndex_Boats;
extern uint16_t g_SpriteBaseIndex_Boxes;
extern uint16_t g_SpriteBaseIndex_EX;
extern uint16_t g_SpriteBaseIndex_WCar;
extern uint16_t g_SpriteBaseIndex_Doors;
extern uint16_t g_SpriteBaseIndex_Objects;
extern uint16_t g_SpriteBaseIndex_Start;
extern uint16_t g_SpriteBaseIndex_Digits;
extern uint16_t g_SpriteBaseIndex_Speedos;
extern uint16_t g_SpriteBaseIndex_TumCar;
extern uint16_t g_SpriteBaseIndex_WBus;
extern uint16_t g_SpriteBaseIndex_Bikes;
extern uint16_t g_SpriteBaseIndex_Trams;
extern uint16_t g_SpriteBaseIndex_TumTruck;
extern uint16_t g_SpriteBaseIndex_Arrows;
extern uint16_t g_SpriteBaseIndex_Cars;
extern uint16_t g_SpriteBaseIndex_Trains;
extern uint16_t g_SpriteBaseIndex_Peds;

void Sprite_RenderForceUpdate(RenderState* pState);
void Sprite_QueueEntityForRendering(RenderState* param_1);
void Traffic_SetSpriteIdAndInfo(RenderState* pPhysicsState, uint16_t spriteInfoTableId);
void Sprite_DrawCategoryList(int32_t spriteCategoryOffsetId);
void Sprite_RenderCached(RenderState* pRender);
void Vram_UploadBaseTexture(void* dst, void* src, uint32_t width_bytes, int32_t height);
void RenderState_Initialize(RenderState* state, int32_t worldX, int32_t worldY, int32_t worldZ, int16_t angle, uint16_t spriteId);
void PhysicsState_SetSpriteVramClut(RenderState* param_1, int16_t spriteVramClut);
void PhysicsState_SetPaletteId(RenderState* pPhysics, uint8_t paletteId);
void Gfx_DrawSpriteInstance(int32_t screenX, int32_t screenY, sprite_info_struct* pSprite);
void Style_ParseSprites(int32_t spriteInfoSize, int32_t spriteGraphicsSize, int32_t spriteNumbersSize, uint8_t* pSpriteMasterPool);
void Gfx_ProjectWorldToScreen(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t* screenX_out, int32_t* screenY_out);
void RenderState_SetIsTranslucentTrue(RenderState* param_1);
sprite_info_struct* Sprite_GetSpriteInfoStruct(int16_t spriteId);
void RenderState_SavePreDestructionVisuals(RenderState* a1);
void RenderState_CopyLocation(RenderState* pDest, RenderState* pSrc);

#endif