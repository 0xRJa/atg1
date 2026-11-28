#ifndef ASMUTIL_H
#define ASMUTIL_H

#include "compat_stdint.h"

void Font_BlitGlyph32Bit(uint8_t* srcBuffer, int32_t width, int32_t height, uint8_t* destBuffer);
void Font_BlitClippedGlyph8Bit(
	uint8_t* pSrcPixels,
	int32_t glyphWidth,
	int32_t renderHeight,
	uint8_t* pDestScreen,
	int32_t leftClipOffset,
	int32_t rightClipOffset);
void Font_BlitGlyph16Bit(uint8_t* pSrc, int32_t width, int32_t height, uint16_t* pDest);
void Font_BlitClippedGlyph16Bit(uint8_t* pSrcPixels, int32_t glyphWidth, int32_t renderHeight, uint16_t* pDestScreen, int32_t leftClipOffset, int32_t rightClipOffset);
int32_t Math_Atan2_FixedPoint(int32_t worldX, int32_t worldY);
int32_t Math_AdvanceRandomSeed();
void Rand_SeedHistoryInit();
void Vram_DecodeSpriteFrame(uint8_t* pDst, uint8_t* pSrc, int32_t data_size);
void Gfx_BlitSpriteRouter(int32_t screenX, int32_t screenY, uint8_t* pSourceBytes, int32_t width, int32_t height);
void Gfx_BlitGlyphPart(
	uint8_t* pGlyphBitmap,
	int32_t totalWidth,
	int32_t height,
	void* pDestBuffer,
	int32_t pitch,
	int32_t leftClipOffset,
	int32_t rightClipOffset);
void Gfx_BlitGlyph(uint8_t* pGlyphBitmap, int32_t width, int32_t height, uint8_t* pDestBuffer, int32_t pitch);

#endif
