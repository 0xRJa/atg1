#ifndef MGL_VIDEO_H
#define MGL_VIDEO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void MglSdl_Init(void);
void MglSdl_Shutdown(void);
void MglSdl_NotifyWindowPixelSize(int32_t width, int32_t height);

/* Host adaptations; original camera/projection addresses are documented in the implementation. */
void MglSdl_ApplyCameraAspect(int32_t player_id);
void MglSdl_ApplyWorldAspect(int32_t player_id);

#ifdef __cplusplus
}
#endif

#endif
