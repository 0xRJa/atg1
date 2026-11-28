#include "image.h"
#include "system.h"
#include "mempool.h"
#include "graphics.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "platform/mglimpl.h"

char aGtadataFLower1[] = "..\\gtadata\\f_lower1"; // idb
char aGtadataFLower0[] = "..\\gtadata\\f_lower0"; // idb
char aGtadataFLogo7[] = "..\\gtadata\\f_logo7"; // idb
char aGtadataFLogo6[] = "..\\gtadata\\f_logo6"; // idb
char aGtadataFLogo5[] = "..\\gtadata\\f_logo5"; // idb
char aGtadataFLogo4[] = "..\\gtadata\\f_logo4"; // idb
char aGtadataFLogo3[] = "..\\gtadata\\f_logo3"; // idb
char aGtadataFLogo2[] = "..\\gtadata\\f_logo2"; // idb
char aGtadataFLogo1[] = "..\\gtadata\\f_logo1"; // idb
char aGtadataFLogo0[] = "..\\gtadata\\f_logo0"; // idb
char aGtadataFUpper[] = "..\\gtadata\\f_upper"; // idb

char g_IsMenuTimerInitialized;
int g_NextMenuFrameTick;

int g_MenuAnimFrameIndex = 0;

int g_Menu_ClipRect_LeftX;
int g_Menu_ClipRect_TopY;
int g_Menu_ClipRect_RightX;
int g_Menu_ClipRect_BottomY;

int32_t g_GraphicsModeBytesPerPixel;

int32_t g_MenuScreenRows = 480; // 004B9A38
int32_t g_MenuUpperPanelRows = 168; // 004B9A3C

ImageSurface g_MenuBackgroundAnimFrames[8];
ImageSurface g_MenuLowerPanels[2];
ImageSurface g_FullMenuBackgroundSurface; // idb
ImageSurface g_MenuUpperPanelSurface;

//----- (00488350) --------------------------------------------------------
void Gfx_BlitOpaqueSurfaceClipped(int destX, int destY, ImageSurface* pSurface)
{
    uint32_t copyBytes;
    uint32_t dstOffset;
    int32_t y;
    uint32_t srcOffset;
    uint32_t srcPitch;
    uint32_t dstPitch;
    int32_t width;

    dstPitch = g_CanvasWidth * g_GraphicsModeBytesPerPixel;
    width = pSurface->width;
    srcPitch = width * g_GraphicsModeBytesPerPixel;
    if (g_Menu_ClipRect_RightX > destX && g_Menu_ClipRect_LeftX <= width + destX)
    {
        if (g_Menu_ClipRect_LeftX > destX)
        {
            copyBytes = (destX - g_Menu_ClipRect_LeftX + width) * g_GraphicsModeBytesPerPixel;
            dstOffset = destY * g_CanvasWidth * g_GraphicsModeBytesPerPixel;
            srcOffset = (g_Menu_ClipRect_LeftX - destX) * g_GraphicsModeBytesPerPixel;
        }
        else
        {
            if (g_Menu_ClipRect_RightX <= width + destX)
                copyBytes = (g_Menu_ClipRect_RightX - destX) * g_GraphicsModeBytesPerPixel;
            else
                copyBytes = srcPitch;
            srcOffset = 0;
            dstOffset = (destY * g_CanvasWidth + destX) * g_GraphicsModeBytesPerPixel;
        }
        for (y = destY; destY + pSurface->height > y; y++)
        {
            if (g_Menu_ClipRect_TopY <= y && g_Menu_ClipRect_BottomY > y)
                memcpy(&g_VisibleScreenBuffer[dstOffset], &pSurface->image[srcOffset], copyBytes);
            dstOffset += dstPitch;
            srcOffset += srcPitch;
        }
    }
}

//----- (00488480) --------------------------------------------------------
void Menu_SetClipRect(int leftX, int topY, int rightX, int bottomY)
{
    g_Menu_ClipRect_LeftX = leftX;
    g_Menu_ClipRect_TopY = topY;
    g_Menu_ClipRect_RightX = rightX;
    g_Menu_ClipRect_BottomY = bottomY;
}

static __inline void Graphics_AllocSurfaceInline(ImageSurface* surfaceStruct, int32_t width, int32_t height)
{
    surfaceStruct->width = width;
    surfaceStruct->height = height;
    surfaceStruct->image = (uint8_t*)sys_malloc(g_GraphicsModeBytesPerPixel * width * height);
}

//----- (004884B0) --------------------------------------------------------
void Graphics_AllocSurface(ImageSurface* surfaceStruct, int32_t width, int32_t height)
{
    Graphics_AllocSurfaceInline(surfaceStruct, width, height);
}

//----- (004884E0) --------------------------------------------------------
void SplashScreen_Load(ImageSurface* imageStruct, const char* assetNameStrAddress, int bInvertColors)
{
    int32_t green;
    uint16_t* pixel;
    FILE* fp;
    int32_t red;
    int32_t blue;
    int32_t i;

    if (g_CurrentBitDepth == 257)
        sprintf(g_szStringScratchpad, "%s.rat", assetNameStrAddress);
    else
        sprintf(g_szStringScratchpad, "%s.raw", assetNameStrAddress);
    fp = fopen(g_szStringScratchpad, "rb");
    if (!fp)
        sys_FatalEngineError(ERR_CANNOT_OPEN_FILE, 482, g_szStringScratchpad);
    if (g_CurrentBitDepth == 0x101)
    {
        i = fread(imageStruct->image, 1u, imageStruct->width * imageStruct->height, fp);
        if (i != imageStruct->width * imageStruct->height)
            sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, g_szStringScratchpad);
        if (bInvertColors)
        {
            for (i = 0; i < imageStruct->width * imageStruct->height; i++)
                imageStruct->image[i] = 255 - imageStruct->image[i];
        }
    }
    else
    {
        pixel = (uint16_t*)imageStruct->image;
        for (i = 0; i < imageStruct->width * imageStruct->height; i++)
        {
            red = fgetc(fp);
            if (red == -1)
                sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, g_szStringScratchpad);
            green = fgetc(fp);
            if (green == -1)
                sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, g_szStringScratchpad);
            blue = fgetc(fp);
            if (blue == -1)
                sys_FatalEngineError(ERR_CANNOT_READ_DATA, 482, g_szStringScratchpad);
            *pixel++ = ((uint8_t)((uint8_t)blue >> g_SrcShift_Blue) << g_DstShift_Blue)
                + ((uint8_t)((uint8_t)green >> g_SrcShift_Green) << g_DstShift_Green)
                + ((uint8_t)((uint8_t)red >> g_SrcShift_Red) << g_DstShift_Red);
        }
    }
    fclose(fp);
}

//----- (004886E0) --------------------------------------------------------
void SplashScreen_Dispose(ImageSurface* param_1)
{
    uint32_t* image; // eax

    image = param_1->image;
    param_1->width = 0;
    param_1->height = 0;
    free(image);
    param_1->image = 0;
}

//----- (00488710) --------------------------------------------------------
void SplashScreen_LoadForCutscene(char* psAssetName)
{
    SplashScreen_Load(&g_FullMenuBackgroundSurface, psAssetName, 1);
}

//----- (00488730) --------------------------------------------------------
void Gfx_PrepareMenuBackground(int32_t drawBackgroundImage)
{
    ImageSurface* surface;
    int32_t y;
    /* Retail keeps this zero row origin in a stack slot and re-reads it each
       row ([esp+var_4]); volatile is the only plain-C form that does so. */
    volatile int32_t firstRow;

    if (drawBackgroundImage)
    {
        surface = &g_FullMenuBackgroundSurface;
        firstRow = 0;
        for (y = 0; y < g_CanvasHeight; y++)
            memcpy(&g_VisibleScreenBuffer[y * g_CanvasWidth * g_GraphicsModeBytesPerPixel],
                   &surface->image[(y - firstRow) * g_GraphicsModeBytesPerPixel * 640],
                   640 * g_GraphicsModeBytesPerPixel);
    }
    else
    {
        for (y = 0; y < g_CanvasHeight; y++)
            memset(&g_VisibleScreenBuffer[y * g_CanvasWidth * g_GraphicsModeBytesPerPixel], 0,
                   640 * g_GraphicsModeBytesPerPixel);
    }
}

//----- (004887F0) --------------------------------------------------------
void UI_BlitMenuBuffers(int32_t isAnimated, int32_t menuPageId)
{
    /* Zero row origin kept in memory, as in Gfx_PrepareMenuBackground. */
    volatile int32_t firstRow;
    ImageSurface* frame;
    int32_t y;

    if ((g_IsMenuTimerInitialized & 1) == 0)
    {
        g_IsMenuTimerInitialized |= 1u;
        g_NextMenuFrameTick = clock() + 83;
    }
    if (isAnimated)
    {
        frame = &g_MenuBackgroundAnimFrames[g_MenuAnimFrameIndex];
        firstRow = 0;
        for (y = 0; y < g_MenuUpperPanelRows; y++)
            memcpy(&g_VisibleScreenBuffer[y * g_CanvasWidth * g_GraphicsModeBytesPerPixel],
                   &frame->image[(y - firstRow) * g_GraphicsModeBytesPerPixel * 640],
                   640 * g_GraphicsModeBytesPerPixel);
        if (clock() > g_NextMenuFrameTick)
        {
            if (++g_MenuAnimFrameIndex > 7)
                g_MenuAnimFrameIndex = 0;
            g_NextMenuFrameTick = clock() + 83;
        }
    }
    else
    {
        firstRow = 0;
        for (y = 0; y < g_MenuUpperPanelRows; y++)
            memcpy(&g_VisibleScreenBuffer[y * g_CanvasWidth * g_GraphicsModeBytesPerPixel],
                   &g_MenuUpperPanelSurface.image[(y - firstRow) * g_GraphicsModeBytesPerPixel * 640],
                   640 * g_GraphicsModeBytesPerPixel);
    }
    for (y = g_MenuUpperPanelRows; y < g_MenuScreenRows; y++)
        memcpy(&g_VisibleScreenBuffer[y * g_CanvasWidth * g_GraphicsModeBytesPerPixel],
               &g_MenuLowerPanels[menuPageId].image[(y - g_MenuUpperPanelRows) * g_GraphicsModeBytesPerPixel * 640],
               640 * g_GraphicsModeBytesPerPixel);
}

//----- (004889A0) --------------------------------------------------------
void j_Gfx_FramePresent()
{
    Gfx_FramePresent();
}

//----- (004889B0) --------------------------------------------------------
void Graphics_InitSplashScreenBuffers()
{
    int32_t i;

    g_GraphicsModeBytesPerPixel = 2;
    Engine_SwitchContext(-1);
    g_Menu_ClipRect_LeftX = 0;
    g_Menu_ClipRect_TopY = 0;
    g_Menu_ClipRect_RightX = 639;
    g_Menu_ClipRect_BottomY = 479;
    g_FullMenuBackgroundSurface.width = 640;
    g_FullMenuBackgroundSurface.height = 480;
    g_FullMenuBackgroundSurface.image = (uint8_t*)sys_malloc(640 * 480 * g_GraphicsModeBytesPerPixel);
    g_MenuUpperPanelSurface.width = 640;
    g_MenuUpperPanelSurface.height = 168;
    g_MenuUpperPanelSurface.image = (uint8_t*)sys_malloc(640 * 168 * g_GraphicsModeBytesPerPixel);

    // Initialize menu background animation frames (8 frames, 640x168 each)
    for (i = 0; i < 8; ++i)
    {
        g_MenuBackgroundAnimFrames[i].width = 640;
        g_MenuBackgroundAnimFrames[i].height = 168;
        g_MenuBackgroundAnimFrames[i].image = (uint8_t*)sys_malloc(
            g_MenuBackgroundAnimFrames[i].width *
            g_MenuBackgroundAnimFrames[i].height *
            g_GraphicsModeBytesPerPixel
        );
    }

    // Initialize lower menu panel surfaces (2 panels, 640x312 each)
    for (i = 0; i < 2; ++i)
    {
        g_MenuLowerPanels[i].width = 640;
        g_MenuLowerPanels[i].height = 312;
        g_MenuLowerPanels[i].image = (uint8_t*)sys_malloc(
            g_MenuLowerPanels[i].width *
            g_MenuLowerPanels[i].height *
            g_GraphicsModeBytesPerPixel
        );
    }

    SplashScreen_Load(&g_MenuUpperPanelSurface, aGtadataFUpper, 0);
    SplashScreen_Load(g_MenuBackgroundAnimFrames, aGtadataFLogo0, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[1], aGtadataFLogo1, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[2], aGtadataFLogo2, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[3], aGtadataFLogo3, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[4], aGtadataFLogo4, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[5], aGtadataFLogo5, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[6], aGtadataFLogo6, 0);
    SplashScreen_Load(&g_MenuBackgroundAnimFrames[7], aGtadataFLogo7, 0);
    SplashScreen_Load(g_MenuLowerPanels, aGtadataFLower0, 0);
    SplashScreen_Load(&g_MenuLowerPanels[1], aGtadataFLower1, 0);
}

//----- (00488BB0) --------------------------------------------------------
void Menu_DisposeBackbuffers(void)
{
    int32_t i;

    g_CurrentBitDepth = 0;

    /* -------------------------------------------------------------------- */
    /* 1. Free & Reset Main Full Background Surface                         */
    /* -------------------------------------------------------------------- */
    g_FullMenuBackgroundSurface.width = 0;
    g_FullMenuBackgroundSurface.height = 0;
    free(g_FullMenuBackgroundSurface.image);
    g_FullMenuBackgroundSurface.image = NULL;

    /* -------------------------------------------------------------------- */
    /* 2. Free & Reset Upper Menu Panel Surface                             */
    /* -------------------------------------------------------------------- */
    g_MenuUpperPanelSurface.width = 0;
    g_MenuUpperPanelSurface.height = 0;
    free(g_MenuUpperPanelSurface.image);
    g_MenuUpperPanelSurface.image = NULL;

    /* -------------------------------------------------------------------- */
    /* 3. Free & Reset Animated Background Frames Array (8 Surfaces)        */
    /* -------------------------------------------------------------------- */
    for (i = 0; i < 8; ++i)
    {
        g_MenuBackgroundAnimFrames[i].width = 0;
        g_MenuBackgroundAnimFrames[i].height = 0;
        free(g_MenuBackgroundAnimFrames[i].image);
        g_MenuBackgroundAnimFrames[i].image = NULL;
    }

    /* -------------------------------------------------------------------- */
    /* 4. Free & Reset Lower Menu Panels Array (2 Surfaces)                 */
    /* -------------------------------------------------------------------- */
    for (i = 0; i < 2; ++i)
    {
        g_MenuLowerPanels[i].width = 0;
        g_MenuLowerPanels[i].height = 0;
        free(g_MenuLowerPanels[i].image);
        g_MenuLowerPanels[i].image = NULL;
    }
}