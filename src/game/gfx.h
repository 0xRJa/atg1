#ifndef GFX_H
#define GFX_H

#include "compat_stdint.h"
#include "globals.h"

#pragma pack(push, 1)

typedef struct Coord2D
{
	int16_t x;
	int16_t y;
} Coord2D;

typedef struct Tex2D
{
	uint8_t u;
	uint8_t v;
} Tex2D;

typedef struct RenderRect
{
	int16_t left;
	int16_t top;
	int16_t right;
	int16_t bottom;
} RenderRect;

typedef struct ActivePrimitiveBuffer2
{
	int16_t pad0;
	int16_t draw_mode;
	int16_t flags;
	uint16_t num_verts;
	uint8_t* srcTexelPtr;
	uint8_t vertex_light[4];
	struct Coord2D coords[4];
	struct Tex2D tex1[4];
	int32_t ext_buffer;
	struct Tex2D tex2[4];
} ActivePrimitiveBuffer2;

typedef struct Fixed16Shifted_main
{
  int32_t fp32;
  uint16_t pad_end;
} Fixed16Shifted_main;

typedef struct Fixed16Shifted_shifted
{
  uint16_t frac_part;
  int32_t integer_part;
} Fixed16Shifted_shifted;

typedef union Fixed16Shifted
{
	Fixed16Shifted_main main;
	Fixed16Shifted_shifted shifted;
} Fixed16Shifted;

typedef struct VramAnimNode
{
	struct VramAnimNode* pPrev;
	struct VramAnimNode* pNext;
	uint8_t* pPixelSource;
	uint8_t u_offset;
	uint8_t v_offset;
	int16_t flags;
} vram_anim_node;

typedef struct PrimitiveRecord
{
	int32_t data_param1;
	int32_t data_param2;
	char* string1;
	void* string_id;
	int32_t unknown1;
	uint8_t active_count;
	int32_t unknown2;
	int8_t type_flags;
	int8_t attributes;
} PrimitiveRecord;

typedef struct GlobalRenderState
{
	int32_t floorUStep;
	int32_t floorVStep;
	int32_t floorUAccum;
	int32_t floorVAccum;
	uint8_t field4_0x10;
	uint8_t field5_0x11;
	uint8_t field6_0x12;
	uint8_t field7_0x13;
	uint8_t field8_0x14;
	uint8_t field9_0x15;
	uint8_t field10_0x16;
	uint8_t field11_0x17;
	uint8_t field12_0x18;
	uint8_t field13_0x19;
	uint8_t field14_0x1a;
	uint8_t field15_0x1b;
	uint8_t field16_0x1c;
	uint8_t field17_0x1d;
	uint8_t field18_0x1e;
	uint8_t field19_0x1f;
	uint8_t field20_0x20;
	uint8_t field21_0x21;
	uint8_t field22_0x22;
	uint8_t field23_0x23;
	uint8_t field24_0x24;
	uint8_t field25_0x25;
	uint8_t field26_0x26;
	uint8_t field27_0x27;
	int32_t currentDepth;
	int32_t depthScale;
	int32_t spanDirection1;
	int32_t clipStartY;
	int32_t clipEndY;
	int32_t floorLoopTarget;
	union FixedUnion texCoordAccum1;
	uint32_t texCoordStep;
	int32_t uStep;
	int32_t vStep;
	int32_t uAccum;
	int32_t vAccum;
	uint8_t field40_0x58;
	uint8_t field41_0x59;
	uint8_t field42_0x5a;
	uint8_t field43_0x5b;
	uint8_t field44_0x5c;
	uint8_t field45_0x5d;
	uint8_t field46_0x5e;
	uint8_t field47_0x5f;
	uint8_t field48_0x60;
	uint8_t field49_0x61;
	uint8_t field50_0x62;
	uint8_t field51_0x63;
	int32_t spanDirection2;
	int32_t clipStart;
	int32_t clipEnd;
	int32_t loopTarget;
	uint8_t* pPixelSource;
	uint8_t* pSourceRightEdge;
	int32_t v0_x;
	int32_t v0_y;
	int32_t v1_x;
	int32_t v1_y;
	int32_t v2_x;
	int32_t v2_y;
	int32_t v3_x;
	int32_t v3_y;
	uint32_t renderFlags;
	uint32_t texOriginU;
	uint32_t texOriginV;
	uint32_t textCoordAccum2;
	uint32_t textCoordStep2;
	int32_t uStep2;
	int32_t vStep2;
	int32_t uAccum2;
	int32_t vAccum2;
} GlobalRenderState;

typedef struct GfxRenderState
{
	int32_t currentPixelY;
	uint8_t* pTextelLookAhead;
	uint8_t* zDepth;
	void* pExtBuffer;
	struct RenderRect unclampedBounds;
	int16_t baseLight;
	int16_t hasGouraudShading;
	int16_t hasPrimaryTexture;
	int16_t hasSecondaryTexture;
	uint8_t primitiveFlags;
	int32_t fixedAccumulatorY;
	int32_t fixedAccumulatorX;
	int32_t fixedStepY;
	int32_t fixedStepX;
	int32_t textelStridePadding;
	int32_t textureWidth;
	int32_t textureHeight;
	uint8_t field17_0x3d;
	uint8_t field18_0x3e;
	uint8_t field19_0x3f;
} GfxRenderState;

#pragma pack(pop)



void Gfx_SetViewportClipRect(int32_t minX, int32_t minY, int32_t maxX, int32_t maxY);
void Gfx_UpdateScanlineTable(uint8_t* pBaseBits, int32_t pitchBytes, uint32_t screenHeight);
void Gfx_Vram_RegisterMapTextureArena(uint8_t* pTextureScratchBuffer, float blendFactor);
void Gfx_Vram_LoadTileAnimationFrames(
	void* pSpriteOffset,
	uint8_t* pTileGraphicsBuffer,
	uint32_t totalAnims,
	uint32_t baseFrameOffset);
void Gfx_SubmitFloorPrimitive(
	uint32_t renderFlags,
	uint32_t textureId,
	int16_t v2_x,
	int16_t v2_y,
	int16_t v1_x,
	int16_t v1_y,
	int16_t v0_x,
	int16_t v0_y);
/* Retail callers compute widthU/heightV in 16 bits (dec ax; push eax at 0046BBF2,
 * 0046BCB6); the callee at 004A832A reads only the low byte. */
void Gfx_SubmitGlyphPrimitive(
	int16_t topY,
	int16_t bottomY,
	int16_t leftX,
	int16_t rightX,
	int16_t widthU,
	int16_t heightV,
	uint8_t* pSrcTexels);
void Gfx_SubmitPrimitive(
	uint32_t primitiveFlags,
	uint32_t primitiveData,
	int16_t x0,
	int16_t y0,
	int16_t x1,
	int16_t y1,
	int16_t x2,
	int16_t y2);
void Gfx_RasterizePrimitiveSetup(
	uint32_t renderFlags,
	uint32_t textureId,
	int16_t x0,
	int16_t x1,
	int16_t x2,
	int16_t x3,
	int16_t y0,
	int16_t y1,
	int16_t y2,
	int16_t y3,
	int16_t u0,
	int16_t u1,
	int16_t u2,
	int16_t u3,
	int16_t v0,
	int16_t v1,
	int16_t v2,
	int16_t v3);
void Gfx_SetupOverlayPolygon(
	uintptr_t packedTextureHandle,
	int16_t x0,
	int16_t x1,
	int16_t x2,
	int16_t x3,
	int16_t y0,
	int16_t y1,
	int16_t y2,
	int16_t y3,
	int16_t textureWidth,
	int16_t textureHeight);
void Gfx_SetupSolidPolygon(
	uintptr_t packedTextureHandle,
	int16_t x0,
	int16_t x1,
	int16_t x2,
	int16_t x3,
	int16_t y0,
	int16_t y1,
	int16_t y2,
	int16_t y3,
	int16_t textureWidth,
	int16_t textureHeight);

#endif