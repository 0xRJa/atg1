#ifndef MGLIMPL_H
#define MGLIMPL_H

#include "compat_stdint.h"
#include "globals.h"
#include "../mgl/mgltypes.h"
#include "../hud.h"

#ifdef __cplusplus
extern "C" {
#endif

	// ONLY REFERENCED BY VIDEO.H
	extern MglGraphicsSurface* g_PrimarySurfaceContext; // idb
	extern MglGraphicsSurface* g_SecondaryStagingSurface; // idb

	void Gfx_ResolveDisplayModeIndex(uint8_t* pSavedModeIdx);
	void Game_InitMGL(void* hInstance);
	void Gfx_ShutdownApplication();
	void Video_SetDisplayMode(uint8_t* pDisplayMode);
	uint8_t Video_GetCurrentDisplayModeIdx();
	void Engine_SwitchContext(uint32_t transitionMode);
	void Gfx_FramePresent();
	void Menu_InitializeVideoOptionsMenu(
		MenuDisplayModeEntry** ppOutModeList,
		uint16_t* pOutTotalOptionsCount,
		uint16_t* pOutCategoryCount,
		uint8_t** ppOutModeCountsPerDepth);

#ifdef __cplusplus
}
#endif

#endif