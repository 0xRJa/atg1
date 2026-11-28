#include "mglimpl.h"

#include <windows.h>
#include <iostream>

#include "../system.h"
#include "../hud.h"

#include "../graphics.h"
#include "video.h"
#include "../mgl/mgltypes.h"
#include "../player.h"
#include "../gfx.h"

//todo: decide where these go??
MglGraphicsSurface* g_PrimarySurfaceContext; // idb
MglGraphicsSurface* g_SecondaryStagingSurface; // idb

char* s_Mgl_CannotChangeToDisplayMode = "cannot change to display mode";
char* s_Mgl_CannotChangeToFrontEndDisplayMode = "cannot change to front-end display mode";

MenuDisplayModeEntry* g_DisplayModeList = NULL;

MglModeNode* g_HardwareModeList[3]; /* Contiguous array of head pointers for 15bpp, 16bpp, 32bpp */

// TODO: DO NOT USE THESE - collapsed to g_HardwareModeList above
//MglModeNode* g_HardwareModeList_8bit = NULL;
//MglModeNode* g_HardwareModeList_16bit = NULL;
//MglModeNode* g_HardwareModeList_32bit = NULL;

int g_DefaultDisplayModeIndex;
int g_DisplayModeCounts[3];

byte g_CurrentDisplayModeIdx;

uint32_t g_GameScreenWidth; // idb
uint32_t g_GameScreenHeight; // idb
uint32_t g_CurrentPageIndex; // idb

uint8_t g_CachedMenuLineCounts[]; // weak
int numPages; // idb


//----- (00430780) --------------------------------------------------------
LRESULT __stdcall Game_WindowMessageFilter(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
    WPARAM v4; // ecx

    if (Msg < 0x104)
        goto LABEL_4;
    if (Msg <= 0x106)
        return 0;
    if (Msg != 274)
    {
    LABEL_4:
        v4 = wParam;
        return DefWindowProcA(hWnd, Msg, v4, lParam);
    }
    v4 = wParam;
    if (wParam != 61760)
        return DefWindowProcA(hWnd, Msg, v4, lParam);
    return 0;
}

//----- (004300B0) --------------------------------------------------------
void __cdecl Game_InitMGL(void* hInstance)
{
    int categoryIdx;
    int modeCount;
    int driverIndex;
    int defaultModeIdx;
    int width;
    int height;
    int bpp;
    int modeId;
    int totalDisplayModes;
    int displayModeIndex;
    int lastError;
    char* pErrorMsg;
    char* pValidModeIds;

    MglModeNode* pNewNode;
    MglModeNode* pCurrNode;
    MglModeNode* pNextNode;

    // Reset Global Display Mode State
    g_DefaultDisplayModeIndex = -1;
    g_DisplayModeCounts[0] = 0;
    g_DisplayModeCounts[1] = 0;
    g_DisplayModeCounts[2] = 0;
    g_HardwareModeList[0] = NULL;
    g_HardwareModeList[1] = NULL;
    g_HardwareModeList[2] = NULL;

    // Register MGL Graphics Drivers
    //MGL_setAppInstance(*phInstance);
    //MGL_registerDriver(s_Mgl_DDraw8Drv, &mgl_DDraw8Driver);
    //MGL_registerDriver(s_Mgl_DDraw16Drv, &mgl_DDraw16Driver);
    //MGL_registerDriver(s_Mgl_DDraw32Drv, &mgl_DDraw32Driver);
    //MGL_registerDriver(s_Mgl_Pack8Drv, &mgl_Pack8Driver);
    //MGL_registerDriver(s_Mgl_Pack16Drv, &mgl_Pack16Driver);
    //MGL_registerDriver(s_Mgl_Pack32Drv, &mgl_Pack32Driver);

    driverIndex = -1;
    defaultModeIdx = -1;
    Mgl_EnumerateAndFilterDisplayModes(&driverIndex, &defaultModeIdx);

    pValidModeIds = Mgl_GetValidDisplayModeIds();
    modeCount = 0;

    if (pValidModeIds != NULL && (uint8_t)*pValidModeIds != 0xFF)
    {
        while ((uint8_t)pValidModeIds[modeCount] != 0xFF)
        {
            modeId = (uint8_t)pValidModeIds[modeCount];
            MGL_MglQueryModeParams(modeId, &width, &height, &bpp);

            // Filter: Maximum width 800, aspect ratios 16:10 or 4:3
            if (width <= 800 && (8 * height / 5 == width || 4 * height / 3 == width))
            {
                categoryIdx = -1;
                switch (bpp)
                {
                case 15: categoryIdx = 0; break;
                case 16: categoryIdx = 1; break;
                case 32: categoryIdx = 2; break;
                }

                if (categoryIdx != -1)
                {
                    // Using C++ new operator for MglModeNode (0x14 = 20 bytes)
                    pNewNode = new MglModeNode;
                    pNewNode->modeId = modeId;
                    pNewNode->screenWidth = width;
                    pNewNode->screenHeight = height;
                    pNewNode->bitsPerPixel = bpp;

                    // Sorted linked list insertion by resolution ascending
                    pCurrNode = g_HardwareModeList[categoryIdx];
                    if (pCurrNode != NULL && (pCurrNode->screenWidth < width || pCurrNode->screenHeight <= height))
                    {
                        while (pCurrNode->pNextNode != NULL)
                        {
                            pNextNode = pCurrNode->pNextNode;
                            if (pNextNode->screenWidth >= width && pNextNode->screenHeight > height)
                            {
                                break;
                            }
                            pCurrNode = pCurrNode->pNextNode;
                        }

                        pNewNode->pNextNode = pCurrNode->pNextNode;
                        pCurrNode->pNextNode = pNewNode;
                    }
                    else
                    {
                        pNewNode->pNextNode = pCurrNode;
                        g_HardwareModeList[categoryIdx] = pNewNode;
                    }

                    g_DisplayModeCounts[categoryIdx]++;
                }
            }

            modeCount++;
        }
    }

    if (modeCount == 0)
    {
        sys_FatalEngineError(ERR_CANNOT_FIND_SUITABLE_DISPLAY_MODE, 473, 0);
    }

    // Allocate array using C++ new[] (25 bytes per entry)
    totalDisplayModes = g_DisplayModeCounts[0] + g_DisplayModeCounts[1] + g_DisplayModeCounts[2];
    g_DisplayModeList = new MenuDisplayModeEntry[totalDisplayModes];

    displayModeIndex = 0;
    for (categoryIdx = 0; categoryIdx < 3; ++categoryIdx)
    {
        pCurrNode = g_HardwareModeList[categoryIdx];
        while (pCurrNode != NULL)
        {
            if (g_DefaultDisplayModeIndex == -1 && pCurrNode->screenWidth == 640 && pCurrNode->screenHeight == 480)
            {
                g_DefaultDisplayModeIndex = displayModeIndex;
            }

            g_DisplayModeList[displayModeIndex].colorCategory = (uint8_t)categoryIdx;
            g_DisplayModeList[displayModeIndex].pModeInfo = pCurrNode;

            // sprintf replaces the inlined strstream operator<< mess from IDA
            sprintf(g_DisplayModeList[displayModeIndex].modeLabel, "%dx%dx%d",
                pCurrNode->screenWidth,
                pCurrNode->screenHeight,
                pCurrNode->bitsPerPixel);

            displayModeIndex++;
            pCurrNode = pCurrNode->pNextNode;
        }
    }

    if (g_DefaultDisplayModeIndex == -1)
    {
        sys_FatalEngineError(ERR_CANNOT_FIND_DEFAULT_DISPLAY_MODE, 473, 0);
    }

    if (!MGL_MglInit(&driverIndex, &defaultModeIdx, "."))
    {
        lastError = Mgl_GetLastError();
        pErrorMsg = Mgl_TranslateError(lastError);
        sys_FatalEngineError(ERR_DISPLAY_ERROR, 502, pErrorMsg);
    }

    MGL_SetWindowMessageFilter(Game_WindowMessageFilter);
}
// 43049E: control flows out of bounds to 430750
// 4305AE: control flows out of bounds to 430758
// 4306A9: control flows out of bounds to 43076A


//----- (0042F890) --------------------------------------------------------
void Gfx_FramePresent()
{
    signed int v0; // esi
    MglGraphicsSurface* v1; // esi

    if (g_SecondaryStagingSurface)
        MGL_bitBlt(g_PrimarySurfaceContext, g_SecondaryStagingSurface, 0, 0, g_GameScreenWidth, g_GameScreenHeight, 0, 0, 0);
    if (MGL_getAvailablePages(g_PrimarySurfaceContext) > 0)
    {
        MGL_setWritePage(g_PrimarySurfaceContext, g_CurrentPageIndex, 1);
        v0 = ++g_CurrentPageIndex;
        g_CurrentPageIndex = v0 % (MGL_getAvailablePages(g_PrimarySurfaceContext) + 1);
        MGL_showPage(g_PrimarySurfaceContext, g_CurrentPageIndex);
        v1 = g_PrimarySurfaceContext;
        Gfx_UpdateScanlineTable(
            (uint8_t*)g_PrimarySurfaceContext->pPixelBuffer,
            g_PrimarySurfaceContext->strideBytes,
            g_GameScreenHeight);
        g_MglStrideBytes = v1->strideBytes;
        g_ScreenWidthPitch = v1->strideBytes / g_BytesPerPixel;
        Mgl_Engine_SetRenderTargetCanvas(g_GameScreenWidth, g_GameScreenHeight, v1->pPixelBuffer);
        g_VisibleScreenBuffer = (uint8_t*)v1->pPixelBuffer;
    }
}

//----- (0042F9A0) --------------------------------------------------------
void __cdecl Menu_InitializeVideoOptionsMenu(
    MenuDisplayModeEntry** ppOutModeList,
    uint16_t* pOutTotalOptionsCount,
    uint16_t* pOutCategoryCount,
    uint8_t** ppOutModeCountsPerDepth)
{
    int i;

    *pOutCategoryCount = 0;
    *pOutTotalOptionsCount = 0;

    /* Assign out-pointer to global display mode list */
    *ppOutModeList = g_DisplayModeList;

    /* Copy category counts and accumulate total video options */
    for (i = 0; i < 3; ++i)
    {
        g_CachedMenuLineCounts[i] = g_DisplayModeCounts[i];
        *pOutTotalOptionsCount += g_DisplayModeCounts[i];
        (*pOutCategoryCount)++;
    }

    /* Assign out-pointer to line count array (stride table) */
    *ppOutModeCountsPerDepth = g_CachedMenuLineCounts;
}

//----- (0042F9F0) --------------------------------------------------------
void __cdecl Gfx_ResolveDisplayModeIndex(byte* pSavedModeIdx)
{
    if (g_DisplayModeCounts[0] + g_DisplayModeCounts[2] + g_DisplayModeCounts[1] <= *pSavedModeIdx)
        g_CurrentDisplayModeIdx = 0;
    else
        g_CurrentDisplayModeIdx = *pSavedModeIdx;
}

//----- (0042FAA0) --------------------------------------------------------
uint8_t __cdecl Video_GetCurrentDisplayModeIdx()
{
    return g_CurrentDisplayModeIdx;
}

//----- (0042FAB0) --------------------------------------------------------
void __cdecl Gfx_SetSmackerHardwarePalette(ColorRGB24* pSmackerPalette)
{
    uint8_t* p_r; // eax
    uint8_t g; // bl
    ColorRGBA a2; // [esp+4h] [ebp-400h] BYREF
    void* retaddr; // [esp+404h] [ebp+0h] BYREF

    p_r = &a2.r;
    do
    {
        g = pSmackerPalette->g;
        *p_r = pSmackerPalette->r;
        ++pSmackerPalette;
        *(p_r - 1) = g;
        p_r += 4;
        *(p_r - 6) = pSmackerPalette[-1].b;
    } while (p_r < (uint8_t*)&retaddr + 2);

    Mgl_SetLocalPaletteEntries(g_PrimarySurfaceContext, &a2, 256, 0);
    Mgl_RealizeHardwarePalette(g_PrimarySurfaceContext, 256, 0, 0);
}

//----- (0042FB20) --------------------------------------------------------
void Engine_SwitchContext(uint32_t transitionMode)
{
    int v1; // esi
    signed int v2; // edi
    unsigned int modeId; // edi
    int LastError; // eax
    char* v5; // eax
    int v6; // esi
    signed int v7; // ebx
    MglGraphicsSurface* v8; // esi
    int ColorFormatBpp; // eax
    int v10; // eax
    char* v11; // eax
    signed int v12; // edi
    signed int v13; // edi
    int v14; // eax
    MglPixelFormat1 colorMasksBuffer; // [esp+Ch] [ebp-30h] BYREF

    if (g_PrimarySurfaceContext)
    {
        if (g_SecondaryStagingSurface)
        {
            Mgl_ClearDeviceContext();
            MGL_bitBlt(
                g_PrimarySurfaceContext,
                g_SecondaryStagingSurface,
                0,
                0,
                g_GameScreenWidth,
                g_GameScreenHeight,
                0,
                0,
                0);
        }
        if (MGL_getAvailablePages(g_PrimarySurfaceContext) > 0)
        {
            v1 = 0;
            while (numPages > v1)
            {
                ++v1;
                Mgl_ClearDeviceContext();
                MGL_setWritePage(g_PrimarySurfaceContext, g_CurrentPageIndex, 1);
                v2 = ++g_CurrentPageIndex;
                g_CurrentPageIndex = v2 % (MGL_getAvailablePages(g_PrimarySurfaceContext) + 1);
                MGL_showPage(g_PrimarySurfaceContext, g_CurrentPageIndex);
            }
        }
    }
    if (g_SecondaryStagingSurface)
    {
        Mgl_DestroySurface(g_SecondaryStagingSurface);
        g_SecondaryStagingSurface = 0;
    }
    if (g_PrimarySurfaceContext)
    {
        Mgl_DestroySurface(g_PrimarySurfaceContext);
        g_PrimarySurfaceContext = 0;
    }
    modeId = transitionMode;
    if (transitionMode == -2)
    {
        if (!MGL_SetDisplayMode(19))
        {
            g_bWindowPlaybackAborted = 1;
            return;
        }
    }
    else if (transitionMode == -1)
    {
        if (!MGL_SetDisplayMode(49) && !MGL_SetDisplayMode(34))
            sys_FatalEngineError(ERR_DISPLAY_ERROR, 502, s_Mgl_CannotChangeToFrontEndDisplayMode);
    }
    else if (!MGL_SetDisplayMode(transitionMode))
    {
        g_CurrentDisplayModeIdx = g_DefaultDisplayModeIndex;
        modeId = ((MglModeNode*)g_DisplayModeList[g_DefaultDisplayModeIndex].pModeInfo)->modeId;
        if (!MGL_SetDisplayMode(modeId))
            sys_FatalEngineError(ERR_DISPLAY_ERROR, 502, s_Mgl_CannotChangeToDisplayMode);
    }
    numPages = Mgl_GetModePageCount(modeId);
    if (numPages < 0 || modeId == -2)
        numPages = 1;
    g_PrimarySurfaceContext = Mgl_CreateDefaultSurfaceContext(numPages);
    if (!g_PrimarySurfaceContext)
    {
        LastError = Mgl_GetLastError();
        v5 = Mgl_TranslateError(LastError);
        sys_FatalEngineError(ERR_DISPLAY_ERROR, 502, v5);
    }
    MGL_SelectSurfaceContext(g_PrimarySurfaceContext);
    Mgl_ClearDeviceContext();
    if (MGL_getAvailablePages(g_PrimarySurfaceContext) > 0)
    {
        v6 = 0;
        while (numPages > v6)
        {
            ++v6;
            Mgl_ClearDeviceContext();
            MGL_setWritePage(g_PrimarySurfaceContext, g_CurrentPageIndex, 1);
            v7 = ++g_CurrentPageIndex;
            g_CurrentPageIndex = v7 % (MGL_getAvailablePages(g_PrimarySurfaceContext) + 1);
            MGL_showPage(g_PrimarySurfaceContext, g_CurrentPageIndex);
        }
    }
    g_GameScreenWidth = MGL_GetSurfaceMaxX(g_PrimarySurfaceContext) + 1;
    g_GameScreenHeight = MGL_GetSurfaceMaxY(g_PrimarySurfaceContext) + 1;
    if (modeId != -2
        && MGL_getAvailablePages(g_PrimarySurfaceContext)
        && MGL_GetUnknownMaskField(g_PrimarySurfaceContext))
    {
        g_SecondaryStagingSurface = 0;
        v8 = g_PrimarySurfaceContext;
    }
    else
    {
        Mgl_GetSurfaceColorMasks(g_PrimarySurfaceContext, &colorMasksBuffer.redMax);
        ColorFormatBpp = Mgl_GetColorFormatBpp(g_PrimarySurfaceContext);
        g_SecondaryStagingSurface = Mgl_CreateSurfaceZero(
            g_GameScreenWidth,
            g_GameScreenHeight,
            ColorFormatBpp,
            &colorMasksBuffer);
        if (!g_SecondaryStagingSurface)
        {
            v10 = Mgl_GetLastError();
            v11 = Mgl_TranslateError(v10);
            sys_FatalEngineError(ERR_DISPLAY_ERROR, 502, v11);
        }
        MGL_SelectSurfaceContext(g_SecondaryStagingSurface);
        v8 = g_SecondaryStagingSurface;
    }
    if (modeId != -2)
    {
        if (MGL_getAvailablePages(g_PrimarySurfaceContext) > 0)
        {
            g_CurrentPageIndex = 0;
            MGL_setWritePage(g_PrimarySurfaceContext, 0, 1);
            v12 = ++g_CurrentPageIndex;
            g_CurrentPageIndex = v12 % (MGL_getAvailablePages(g_PrimarySurfaceContext) + 1);
            MGL_showPage(g_PrimarySurfaceContext, g_CurrentPageIndex);
            Mgl_ClearDeviceContext();
            MGL_setWritePage(g_PrimarySurfaceContext, g_CurrentPageIndex, 1);
            v13 = ++g_CurrentPageIndex;
            g_CurrentPageIndex = v13 % (MGL_getAvailablePages(g_PrimarySurfaceContext) + 1);
            MGL_showPage(g_PrimarySurfaceContext, g_CurrentPageIndex);
        }

        Player_SetupPlayerCamera(g_LocalPlayerId, g_GameScreenWidth, g_GameScreenHeight);
        Gfx_SetViewportClipRect(0, 0, g_GameScreenWidth - 1, g_GameScreenHeight - 1);

        g_SrcShift_Red = v8->colorChannelMasks[5];
        g_DstShift_Red = v8->colorChannelMasks[4];
        g_SrcShift_Green = v8->colorChannelMasks[7];
        g_DstShift_Green = v8->colorChannelMasks[6];
        g_SrcShift_Blue = v8->colorChannelMasks[9];
        g_DstShift_Blue = v8->colorChannelMasks[8];

        v14 = Mgl_GetColorFormatBpp(v8);
        g_RenderColorDepth = v14;
        switch (v14)
        {
        case 15:
            g_CurrentBitDepth = 272;
            g_BytesPerPixel = 2;
            break;
        case 16:
            g_CurrentBitDepth = 273;
            g_BytesPerPixel = 2;
            break;
        case 32:
            g_BytesPerPixel = 4;
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 502, v8->colorFormatBpp);
        }

        Gfx_UpdateScanlineTable((uint8_t*)v8->pPixelBuffer, v8->strideBytes, g_GameScreenHeight);
        g_MglStrideBytes = v8->strideBytes;
        g_ScreenWidthPitch = v8->strideBytes / g_BytesPerPixel;
        Mgl_Engine_SetRenderTargetCanvas(g_GameScreenWidth, g_GameScreenHeight, v8->pPixelBuffer);
        g_VisibleScreenBuffer = (uint8_t*)v8->pPixelBuffer;
    }
}

//----- (0042FA30) --------------------------------------------------------
void __cdecl Video_SetDisplayMode(uint8_t* pDisplayMode)
{
    g_CurrentDisplayModeIdx = *pDisplayMode;
    Engine_SwitchContext(((MglModeNode*)g_DisplayModeList[*pDisplayMode].pModeInfo)->modeId);
    if (((MglModeNode*)g_DisplayModeList[*pDisplayMode].pModeInfo)->screenWidth <= 400)
        Font_ReLoadResolutionSet(1u);
    else
        Font_ReLoadResolutionSet(2u);
}

//----- (004307D0) --------------------------------------------------------
void Gfx_ShutdownApplication()
{
    MglModeNode* pCurrNode;
    MglModeNode* pNextNode;
    MSG msg;

    // Delete linked lists created with 'new MglModeNode'
    for (int i = 0; i < 3; ++i)
    {
        pCurrNode = g_HardwareModeList[i];
        while (pCurrNode != NULL)
        {
            pNextNode = pCurrNode->pNextNode;
            delete pCurrNode;
            pCurrNode = pNextNode;
        }
        g_HardwareModeList[i] = NULL;
    }

    // Delete array created with 'new MenuDisplayModeEntry[]'
    if (g_DisplayModeList != NULL)
    {
        delete[] g_DisplayModeList; // or Mem_Free if custom allocator macro
        g_DisplayModeList = NULL;
    }

    MGL_ShutdownVideoSystem();

    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}
