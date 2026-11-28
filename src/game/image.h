#ifndef IMAGE_H
#define IMAGE_H

#include "compat_stdint.h"
#include "globals.h"

#pragma pack(push, 1)

typedef struct ImageSurface
{
	int32_t width;
	int32_t height;
	uint8_t* image;
} ImageSurface;

#pragma pack(pop)

extern int32_t g_Menu_ClipRect_LeftX;
extern int32_t g_Menu_ClipRect_TopY;
extern int32_t g_Menu_ClipRect_RightX;
extern int32_t g_Menu_ClipRect_BottomY;

void Gfx_PrepareMenuBackground(int32_t drawBackgroundImage);
void Graphics_AllocSurface(ImageSurface* surfaceStruct, int32_t width, int32_t height);
void SplashScreen_Load(ImageSurface* imageStruct, const char* assetNameStrAddress, int32_t bInvertColors);
void SplashScreen_Dispose(ImageSurface* param_1);
void SplashScreen_LoadForCutscene(char* psAssetName);
void UI_BlitMenuBuffers(int32_t isAnimated, int32_t menuPageId);
void Graphics_InitSplashScreenBuffers();
void Menu_DisposeBackbuffers(void);
void Gfx_BlitOpaqueSurfaceClipped(int32_t destX, int32_t destY, ImageSurface* pSurface);

void Menu_SetClipRect(int32_t leftX, int32_t topY, int32_t rightX, int32_t bottomY);

#endif