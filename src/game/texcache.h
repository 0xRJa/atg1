#ifndef TEXCACHE_H
#define TEXCACHE_H

#include "renderstate.h"

void RenderState_SetTextureFlagValidated(RenderState* pRender, uint8_t bitIndex);
void RenderState_ToggleLayerBitmask(RenderState* pRender, uint8_t bitIndex);
void RenderState_ClearFlag(RenderState* pRender, uint8_t flag);
void RenderState_ZeroTextureMask(RenderState* pRender);
void RenderState_CacheOriginalTextureMask(RenderState* a1);

void Graphics_AssignTextureVRAMPages(uint8_t* pGraphicsDataStart);

uint8_t* RenderState_CacheSpriteTexture(RenderState* param_1);

#endif
