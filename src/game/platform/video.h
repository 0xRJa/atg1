#ifndef VIDEO_H
#define VIDEO_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef struct SmackContext
{
  uint32_t version;
  uint32_t width;
  uint32_t height;
  uint32_t totalFrames;
  uint32_t framesPerSec;
  uint32_t currentFrame;
  uint8_t gap10[80];
  uint32_t isPaletteChanged;
  uint8_t paletteRGB[768];
  uint8_t gap11[20];
  uint32_t dirtyRectX;
  uint32_t dirtyRectY;
  uint32_t dirtyRectWidth;
  uint32_t dirtyRectHeight;
} SmackContext;

typedef struct ColorRGB24
{
	uint8_t r;
	uint8_t g;
	uint8_t b;
} ColorRGB24;

#pragma pack(pop)

#ifdef __cplusplus
extern "C" {
#endif

extern int g_bWindowPlaybackAborted;
void Video_PlayIntroMovie();

#ifdef __cplusplus
}
#endif

#endif