#include "texcache.h"
#include "asmutil.h"

vram_page_slot g_VramPageCache[10];
int g_ActiveVramPageCount;

//----- (00472B10) --------------------------------------------------------
void RenderState_SetTextureFlagValidated(RenderState* pRender, uint8_t bitIndex)
{
    if (pRender->pSpriteInfo->maxSpriteFrames > bitIndex)
        pRender->required_texture_mask |= 1 << bitIndex;
}

//----- (00472B30) --------------------------------------------------------
void RenderState_ToggleLayerBitmask(RenderState* pRender, uint8_t bitIndex)
{
    uint32_t required_texture_mask; // eax
    int32_t v3; // edx

    if (pRender->pSpriteInfo->maxSpriteFrames > bitIndex)
    {
        v3 = 1 << bitIndex;
        required_texture_mask = pRender->required_texture_mask;
        if ((required_texture_mask & v3) != 0)
            pRender->required_texture_mask = required_texture_mask & ~v3;
        else
            pRender->required_texture_mask = v3 | required_texture_mask;
    }
}

//----- (00472B60) --------------------------------------------------------
void RenderState_ClearFlag(RenderState* pRender, uint8_t flag)
{
    pRender->required_texture_mask &= ~(1 << flag);
}

//----- (00472B80) --------------------------------------------------------
void RenderState_ZeroTextureMask(RenderState* pRender)
{
    pRender->required_texture_mask = 0;
}

//----- (00472B90) --------------------------------------------------------
void RenderState_CacheOriginalTextureMask(RenderState* a1)
{
    a1->preWreckTextureMask = a1->required_texture_mask;
}

//----- (00472BA0) --------------------------------------------------------
uint8_t* RenderState_CacheSpriteTexture(RenderState* state)
{
    delta_info_struct* delta;
    uint8_t* pDst;
    int32_t i;
    int32_t flags;
    int32_t end;
    int32_t remaining;
    int32_t frame;
    int32_t mask;
    sprite_info_struct* sprite;
    int32_t page;
    int32_t found;
    uint32_t oldest;
    int32_t bit;
    int32_t missing;
    int32_t missingBit;
    int32_t missingFrame;

    mask = state->required_texture_mask;
    if (mask == 0)
        return state->pSpriteInfo->ptr;
    found = -1;
    sprite = state->pSpriteInfo;
    if (sprite->size <= 0x1000)
    {
        page = 0;
        end = 8;
    }
    else
    {
        page = 8;
        end = 10;
    }
    for (; page < end; page++)
    {
        if (g_VramPageCache[page].vram_page_id == sprite)
        {
            if (g_VramPageCache[page].flags == mask)
                goto cached;
            if (g_VramPageCache[page].flags < mask
                && (g_VramPageCache[page].flags | (mask - g_VramPageCache[page].flags)) == mask)
                found = page;
        }
    }
    page = found;
cached:
    if (page == -1)
    {
        page = 0;
        oldest = 0xFFFFFFFF;
        if (sprite->size <= 0x1000)
        {
            i = 0;
            end = 8;
        }
        else
        {
            i = 8;
            end = 10;
        }
        for (; i < end; i++)
        {
            if (oldest > g_VramPageCache[i].lruClock)
            {
                oldest = g_VramPageCache[i].lruClock;
                page = i;
            }
        }
        pDst = g_VramPageCache[page].pTextureSource;
        Vram_UploadBaseTexture(pDst, sprite->ptr, sprite->w, sprite->h);
        remaining = state->required_texture_mask;
        bit = 1;
        frame = 0;
        while (remaining)
        {
            if (remaining & bit)
            {
                delta = &state->pSpriteInfo->delta[frame];
                if (delta->size)
                    Vram_DecodeSpriteFrame(pDst, delta->ptr, delta->size);
                remaining &= ~bit;
            }
            bit *= 2;
            frame++;
        }
    }
    else
    {
        flags = g_VramPageCache[page].flags;
        if (flags < mask)
        {
            pDst = g_VramPageCache[page].pTextureSource;
            missing = mask - flags;
            missingBit = 1;
            missingFrame = 0;
            while (missing)
            {
                if (missing & missingBit)
                {
                    delta = &state->pSpriteInfo->delta[missingFrame];
                    if (delta->size)
                        Vram_DecodeSpriteFrame(pDst, delta->ptr, delta->size);
                    missing &= ~missingBit;
                }
                missingBit *= 2;
                missingFrame++;
            }
        }
    }
    g_VramPageCache[page].lruClock = ++g_ActiveVramPageCount;
    g_VramPageCache[page].vram_page_id = state->pSpriteInfo;
    g_VramPageCache[page].flags = state->required_texture_mask;
    return g_VramPageCache[page].pTextureSource;
}

//----- (00472D90) --------------------------------------------------------
void Graphics_AssignTextureVRAMPages(uint8_t* pGraphicsDataStart)
{
    //uint32_t* p_lruClock; // eax
    int32_t i;

    g_ActiveVramPageCount = 0;

    for (i = 0; i < 10; ++i)
    {
        g_VramPageCache[i].lruClock = 0;
        g_VramPageCache[i].flags = 0;
        g_VramPageCache[i].vram_page_id = 0;
    }
    //p_lruClock = &g_VramPageCache[0].lruClock;
    //do
    //{
    //    *p_lruClock = 0;
    //    p_lruClock += 4;
    //    *(p_lruClock - 5) = 0;
    //    *(p_lruClock - 6) = 0;
    //} while ((uint32_t)p_lruClock < 0x6796F4);// TODO: loop g_VramPageCache[10]

    g_VramPageCache[0].pTextureSource = pGraphicsDataStart;
    g_VramPageCache[1].pTextureSource = pGraphicsDataStart + 64;
    g_VramPageCache[2].pTextureSource = pGraphicsDataStart + 128;
    g_VramPageCache[3].pTextureSource = pGraphicsDataStart + 192;
    g_VramPageCache[4].pTextureSource = pGraphicsDataStart + 0x4000;
    g_VramPageCache[5].pTextureSource = pGraphicsDataStart + 16448;
    g_VramPageCache[6].pTextureSource = pGraphicsDataStart + 16512;
    g_VramPageCache[7].pTextureSource = pGraphicsDataStart + 16576;
    g_VramPageCache[8].pTextureSource = pGraphicsDataStart + 0x8000;
    g_VramPageCache[9].pTextureSource = pGraphicsDataStart + 32896;
}
