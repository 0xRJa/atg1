#ifndef HW_RENDER_H
#define HW_RENDER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct SDL_Renderer;
struct SDL_FRect;

void Hw_Init(struct SDL_Renderer* renderer);
void Hw_Shutdown(void);

/* Gfx_FreeLevelGraphics has freed the CPU tile and sprite banks. */
void Hw_ReleaseLevelTextures(void);

void Hw_SetEnabled(bool enabled);
/* Requested hardware rendering, false after its render targets failed. */
bool Hw_IsEnabled(void);
/* Hardware world pass for the bound game context (fixed at bind time). */
bool Hw_IsActive(void);
/* SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, or 0 when unknown. */
int32_t Hw_GetMaxTextureSize(void);

void Hw_OnVideoContextChanged(int32_t width, int32_t height, int32_t hud_w, int32_t hud_h, bool is_game);

void Hw_BeginHudPass(void);
void Hw_EndHudPass(void);
bool Hw_IsHudPass(void);

/* Returns true if the hardware world+HUD was presented (skip CPU blit). */
bool Hw_TryPresent(int32_t window_pixel_w, int32_t window_pixel_h);

/* Largest aspect-preserving rect for content_w x content_h, centred in the window. */
void Hw_LetterboxDest(int32_t win_w, int32_t win_h, int32_t content_w, int32_t content_h, struct SDL_FRect* dst);

void Hw_SubmitFloorPrimitive(
    uint32_t renderFlags,
    uint32_t textureId,
    int16_t v2_x,
    int16_t v2_y,
    int16_t v1_x,
    int16_t v1_y,
    int16_t v0_x,
    int16_t v0_y);

void Hw_SubmitPrimitive(
    uint32_t primitiveFlags,
    uint32_t primitiveData,
    int16_t x0,
    int16_t y0,
    int16_t x1,
    int16_t y1,
    int16_t x2,
    int16_t y2);

void Hw_SetupSolidPolygon(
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

void Hw_SetupOverlayPolygon(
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

void Hw_RasterizePrimitiveSetup(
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

#ifdef __cplusplus
}
#endif

#endif
