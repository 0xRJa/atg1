#include "renderstate.h"
#include "texcache.h"
#include "spritequeue.h"
#include "globals.h"
#include "map.h"
#include "gmath.h"
#include "gfx.h"
#include "asmutil.h"
#include "collision.h"
#include "files.h"
#include "system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spritebase.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Style_ParseSprites */
#include "objinfo.h"

/* On-disk sprite records from the 1997 style file. The pointer slots are
   32-bit offsets, not native pointers. */
#define SPRITE_INFO_DISK_BYTES  12
#define SPRITE_DELTA_DISK_BYTES 6
#define NUM_SPRITE_CATEGORIES 6

#if defined(_WIN64) || defined(__LP64__)
#define SPRITES_NATIVE_64BIT
#endif

#ifndef SPRITES_NATIVE_64BIT
   /* In-place parsing only works if the structs match the disk layout exactly */
typedef char check_sprite_info_size[(sizeof(sprite_info_struct) == SPRITE_INFO_DISK_BYTES) ? 1 : -1];
typedef char check_delta_info_size[(sizeof(delta_info_struct) == SPRITE_DELTA_DISK_BYTES) ? 1 : -1];
#endif

SpriteTreeNode* g_SpriteCategoryOffsets[6];

int g_RenderCachedViewSpaceZ;

sprite_info_struct* g_SpriteInfoTable[1060];

int16_t g_TotalLoadedSprites;

//----- (00435230) --------------------------------------------------------
void Gfx_ProjectWorldToScreen(int worldX, int worldY, int worldZ, int* screenX_out, int* screenY_out)
{
    int v5; // esi

    v5 = g_CameraWorldZ + (worldZ >> 16);
    *screenX_out = g_ScreenCenterX + ((g_CameraZoomFactor * ((worldX - (g_CameraWorldX << 16)) / v5 + 127)) >> 16);
    if (g_IsWidescreenMode2)
        *screenY_out = 5 * ((g_CameraZoomFactor * ((worldY - (g_CameraWorldY << 16)) / v5 + 127)) >> 16) / 6
        + g_ScreenCenterY;
    else
        *screenY_out = g_ScreenCenterY + ((g_CameraZoomFactor * ((worldY - (g_CameraWorldY << 16)) / v5 + 127)) >> 16);
}

//----- (004352E0) --------------------------------------------------------
void Gfx_DrawSpriteInstance(int32_t screenX, int32_t screenY, sprite_info_struct* pSprite)
{
    Gfx_ResolveSpriteFrame((uint16_t)pSprite->spriteId, 0, 0);
    Gfx_BlitSpriteRouter(screenX, screenY, pSprite->ptr, pSprite->w, pSprite->h);
}

//----- (00435320) --------------------------------------------------------
void Sprite_RenderForceUpdate(RenderState* pState)
{
    int32_t y0;
    int32_t worldX;
    int32_t worldY;
    int32_t x0;
    int32_t x1;
    int32_t x2;
    int32_t x3;
    int32_t y1;
    int32_t y2;
    int32_t by;
    int32_t y3;
    int32_t ax;
    int32_t ey;
    int32_t z;
    int16_t angle;
    int32_t centerX;
    int32_t centerY;
    int32_t maxX;
    int32_t t;
    int32_t minX;
    int32_t minY;
    int32_t maxY;
    int32_t dxs;
    int32_t dy;
    uint8_t* ptr;
    struct sprite_info_struct* pSpriteInfo;
    int32_t dx;

    worldX = pState->worldX & 0xFFFF0000;
    worldY = pState->worldY & 0xFFFF0000;
    pSpriteInfo = pState->pSpriteInfo;
    x0 = (pSpriteInfo->w - 1) << 15;
    y0 = pSpriteInfo->h << 15;
    y1 = y0;
    x3 = x0;
    x1 = -x0;
    x2 = x1;
    y2 = -y0;
    y3 = y2;
    angle = pState->angle;
    if (angle)
    {
        ax = x1 >> 16;
        by = y1 >> 16;
        x1 = g_SineTable[angle + 256] * ax - g_SineTable[angle] * by;
        y1 = g_SineTable[angle] * ax + g_SineTable[angle + 256] * by;
        dx = x0 >> 16;
        x0 = g_SineTable[angle + 256] * dx - g_SineTable[angle] * by;
        y0 = g_SineTable[angle + 256] * by + g_SineTable[angle] * dx;
        ey = y2 >> 16;
        x2 = g_SineTable[angle + 256] * ax - g_SineTable[angle] * ey;
        y2 = g_SineTable[angle] * ax + g_SineTable[angle + 256] * ey;
        x3 = g_SineTable[angle + 256] * dx - g_SineTable[angle] * ey;
        y3 = g_SineTable[angle] * dx + g_SineTable[angle + 256] * ey;
    }
    z = g_CameraWorldZ + (pState->worldZ >> 16);
    centerX = g_ScreenCenterX + ((g_CameraZoomFactor * ((worldX - (g_CameraWorldX << 16)) / z + 127)) >> 16);
    if (g_IsWidescreenMode2)
        centerY = 5 * ((g_CameraZoomFactor * ((worldY - (g_CameraWorldY << 16)) / z + 127)) >> 16) / 6 + g_ScreenCenterY;
    else
        centerY = g_ScreenCenterY + ((g_CameraZoomFactor * ((worldY - (g_CameraWorldY << 16)) / z + 127)) >> 16);
    x1 = (x1 >> 16) + centerX;
    x0 = (x0 >> 16) + centerX;
    y1 = centerY - (y1 >> 16);
    y0 = centerY - (y0 >> 16);
    y2 = centerY - (y2 >> 16);
    x2 = (x2 >> 16) + centerX;
    x3 = centerX + (x3 >> 16);
    y3 = centerY - (y3 >> 16);

    maxX = x1 > x0 ? x1 : x0;
    t = x3 > x2 ? x3 : x2;
    if (maxX <= t)
        maxX = t;
    if (maxX < 0)
        return;
    maxY = y0 > y1 ? y0 : y1;
    t = y3 > y2 ? y3 : y2;
    if (maxY <= t)
        maxY = t;
    if (maxY < 0)
        return;
    minX = x1 < x0 ? x1 : x0;
    t = x3 < x2 ? x3 : x2;
    if (minX >= t)
        minX = t;
    if (minX >= g_UI_ScreenWidth)
        return;
    minY = y0 < y1 ? y0 : y1;
    t = y3 < y2 ? y3 : y2;
    if (minY >= t)
        minY = t;
    if (minY >= g_UI_ScreenHeight)
        return;

    Gfx_ResolveSpriteFrame((uint16_t)pSpriteInfo->spriteId, pState->paletteId, pState->spriteVramClut);
    dy = y3 - y1 < 0 ? y1 - y3 : y3 - y1;
    dxs = x3 - x1 < 0 ? x1 - x3 : x3 - x1;
    if (dy + dxs < 10)
        ptr = pState->pSpriteInfo->ptr;
    else
        ptr = RenderState_CacheSpriteTexture(pState);
    if (pState->is_translucent && g_RenderOverlayToggle)
        Gfx_SetupOverlayPolygon((uintptr_t)ptr, x0, x1, x2, x3, y0, y1, y2, y3,
            pState->pSpriteInfo->w, pState->pSpriteInfo->h);
    else
        Gfx_SetupSolidPolygon((uintptr_t)ptr, x0, x1, x2, x3, y0, y1, y2, y3,
            pState->pSpriteInfo->w, pState->pSpriteInfo->h);
}

//----- (00435710) --------------------------------------------------------
void Sprite_RenderCompositeHierarchy(RenderState* param_1)
{
    struct RenderState* i;
    int32_t x;
    int32_t y;
    int32_t x16;
    int32_t y16;
    int32_t cosA;
    int32_t sinA;
    int16_t angle;
    int32_t worldZ;
    int32_t worldX;
    int32_t worldY;
    int16_t parentAngle;

    Sprite_RenderCached(param_1);
    for (i = param_1->pNextAttached; i; i = i->pNextAttached)
    {
        angle = i->angle;
        x = i->worldX;
        y = i->worldY;
        worldX = x;
        worldY = y;
        worldZ = i->worldZ;
        parentAngle = param_1->angle;
        if (parentAngle)
        {
            x16 = x >> 16;
            y16 = y >> 16;
            cosA = g_SineTable[parentAngle + 256];
            sinA = g_SineTable[parentAngle];
            x = x16 * cosA - y16 * sinA;
            y = x16 * sinA + y16 * cosA;
        }
        i->worldX = x + param_1->worldX;
        i->worldY = param_1->worldY - y;
        i->worldZ = param_1->worldZ - worldZ;
        i->angle = (param_1->angle + i->angle) & 0x3FF;
        Sprite_RenderCached(i);
        i->worldX = worldX;
        i->worldY = worldY;
        i->worldZ = worldZ;
        i->angle = angle;
    }
}

//----- (004356F0) --------------------------------------------------------
void Sprite_DrawCategoryList(int spriteCategoryOffsetId)
{
    Sprite_TraverseCategoryZTree(g_SpriteCategoryOffsets[spriteCategoryOffsetId], Sprite_RenderCompositeHierarchy);
}

//----- (004357F0) --------------------------------------------------------
void Sprite_RenderCached(RenderState* pRender)
{
    int32_t x0;
    int32_t maxY;
    int32_t tMax;
    int32_t tMin;
    int32_t minY;
    int32_t x1;
    int32_t maxX;
    int16_t angle;
    int32_t y3;
    int32_t worldX;
    int32_t worldY;
    int32_t x2;
    int32_t cosA;
    int32_t x3;
    int32_t ey;
    int32_t ax;
    int32_t y1;
    int32_t by;
    int32_t dx;
    int32_t minX;
    int32_t dy;
    int32_t y2;
    int32_t y0;
    uint8_t* ptr;
    int32_t dxs;

    angle = pRender->angle;
    worldX = pRender->worldX & 0xFFFF0000;
    worldY = pRender->worldY & 0xFFFF0000;
    if (pRender->last_rendered_angle == angle && pRender->pLastRenderedHeader == pRender->pSpriteInfo)
    {
        g_RenderCachedViewSpaceZ = g_CameraWorldZ + (pRender->worldZ >> 16);
        x1 = worldX + pRender->rotated_corner_x0;
        y1 = worldY - pRender->rotated_corner_y0;
        x1 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x1 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y1 = 5 * ((g_CameraZoomFactor * ((y1 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y1 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y1 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x0 = worldX + pRender->rotated_corner_x1;
        y0 = worldY - pRender->rotated_corner_y1;
        x0 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x0 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y0 = 5 * ((g_CameraZoomFactor * ((y0 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y0 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y0 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x2 = worldX + pRender->rotated_corner_x2;
        y2 = worldY - pRender->rotated_corner_y2;
        x2 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x2 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y2 = 5 * ((g_CameraZoomFactor * ((y2 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y2 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y2 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x3 = worldX + pRender->rotated_corner_x3;
        y3 = worldY - pRender->rotated_corner_y3;
        x3 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x3 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y3 = 5 * ((g_CameraZoomFactor * ((y3 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y3 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y3 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
    }
    else
    {
        int32_t hw;
        int32_t hh;

        hw = (pRender->pSpriteInfo->w - 1) << 15;
        hh = pRender->pSpriteInfo->h << 15;
        x0 = hw;
        y0 = hh;
        x1 = -hw;
        y1 = hh;
        x2 = -hw;
        y2 = -hh;
        x3 = hw;
        y3 = -hh;
        if (angle)
        {
            cosA = g_SineTable[angle + 256];
            ax = x1 >> 16;
            by = y1 >> 16;
            x1 = cosA * ax - g_SineTable[angle] * by;
            y1 = cosA * by + g_SineTable[angle] * ax;
            dx = hw >> 16;
            x0 = cosA * dx - g_SineTable[angle] * by;
            y0 = cosA * by + g_SineTable[angle] * dx;
            ey = y2 >> 16;
            x2 = cosA * ax - g_SineTable[angle] * ey;
            x3 = cosA * dx - g_SineTable[angle] * ey;
            y2 = g_SineTable[angle] * ax + cosA * ey;
            y3 = cosA * ey + g_SineTable[angle] * dx;
        }
        pRender->rotated_corner_x0 = x1;
        pRender->rotated_corner_y0 = y1;
        pRender->rotated_corner_x1 = x0;
        pRender->rotated_corner_y1 = y0;
        pRender->rotated_corner_x2 = x2;
        pRender->rotated_corner_y2 = y2;
        pRender->rotated_corner_x3 = x3;
        pRender->rotated_corner_y3 = y3;
        pRender->last_rendered_angle = angle;
        pRender->pLastRenderedHeader = pRender->pSpriteInfo;
        g_RenderCachedViewSpaceZ = g_CameraWorldZ + (pRender->worldZ >> 16);
        x1 = worldX + x1;
        y1 = worldY - y1;
        x1 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x1 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y1 = 5 * ((g_CameraZoomFactor * ((y1 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y1 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y1 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x0 = worldX + x0;
        y0 = worldY - y0;
        x0 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x0 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y0 = 5 * ((g_CameraZoomFactor * ((y0 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y0 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y0 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x2 = worldX + x2;
        y2 = worldY - y2;
        x2 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x2 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y2 = 5 * ((g_CameraZoomFactor * ((y2 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y2 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y2 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        x3 = worldX + x3;
        y3 = worldY - y3;
        x3 = g_ScreenCenterX + ((g_CameraZoomFactor * ((x3 - (g_CameraWorldX << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
        if (g_IsWidescreenMode2)
            y3 = 5 * ((g_CameraZoomFactor * ((y3 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16) / 6 + g_ScreenCenterY;
        else
            y3 = g_ScreenCenterY + ((g_CameraZoomFactor * ((y3 - (g_CameraWorldY << 16)) / g_RenderCachedViewSpaceZ + 127)) >> 16);
    }

    maxX = x1 > x0 ? x1 : x0;
    tMax = x3 > x2 ? x3 : x2;
    if (maxX <= tMax)
        maxX = tMax;
    if (maxX < 0)
        return;
    maxY = y0 > y1 ? y0 : y1;
    tMax = y3 > y2 ? y3 : y2;
    if (maxY <= tMax)
        maxY = tMax;
    if (maxY < 0)
        return;
    minX = x1 < x0 ? x1 : x0;
    tMin = x3 < x2 ? x3 : x2;
    if (minX >= tMin)
        minX = tMin;
    if (minX >= g_UI_ScreenWidth)
        return;
    minY = y0 < y1 ? y0 : y1;
    tMin = y3 < y2 ? y3 : y2;
    if (minY >= tMin)
        minY = tMin;
    if (minY >= g_UI_ScreenHeight)
        return;

    Gfx_ResolveSpriteFrame((uint16_t)pRender->pSpriteInfo->spriteId, pRender->paletteId, pRender->spriteVramClut);
    dy = y3 - y1 < 0 ? y1 - y3 : y3 - y1;
    dxs = x3 - x1 < 0 ? x1 - x3 : x3 - x1;
    if (dy + dxs < 10)
        ptr = pRender->pSpriteInfo->ptr;
    else
        ptr = RenderState_CacheSpriteTexture(pRender);
    if (pRender->is_translucent && g_RenderOverlayToggle)
        Gfx_SetupOverlayPolygon((uintptr_t)ptr, x0, x1, x2, x3, y0, y1, y2, y3,
            pRender->pSpriteInfo->w, pRender->pSpriteInfo->h);
    else
        Gfx_SetupSolidPolygon((uintptr_t)ptr, x0, x1, x2, x3, y0, y1, y2, y3,
            pRender->pSpriteInfo->w, pRender->pSpriteInfo->h);
}

//----- (00436040) --------------------------------------------------------
void Sprite_QueueEntityForRendering(RenderState* param_1)
{
    Sprite_InsertIntoCategoryZTree(
        (SpriteTreeNode*)g_SpriteCategoryOffsets[param_1->groundZ >> 22],
        param_1,
        param_1->groundZ);
}

//----- (00436070) --------------------------------------------------------
void Traffic_SetSpriteIdAndInfo(RenderState* pPhysicsState, uint16_t spriteInfoTableId)
{
    pPhysicsState->spriteId = spriteInfoTableId;
    pPhysicsState->pSpriteInfo = g_SpriteInfoTable[spriteInfoTableId];
    RenderState_ZeroTextureMask(pPhysicsState);
}

//----- (004360A0) --------------------------------------------------------
sprite_info_struct* Sprite_GetSpriteInfoStruct(int16_t spriteId)
{
    return g_SpriteInfoTable[spriteId];
}

//----- (004360B0) --------------------------------------------------------
void RenderState_SavePreDestructionVisuals(RenderState* a1)
{
    a1->preWreckSpriteId = a1->spriteId;
    RenderState_CacheOriginalTextureMask(a1);
}

//----- (004360D0) --------------------------------------------------------
void PhysicsState_SetPaletteId(RenderState* pPhysics, uint8_t paletteId)
{
    pPhysics->paletteId = paletteId;
}

//----- (004360E0) --------------------------------------------------------
void PhysicsState_SetSpriteVramClut(RenderState* param_1, int16_t spriteVramClut)
{
    param_1->spriteVramClut = spriteVramClut;
}

//----- (004360F0) --------------------------------------------------------
void RenderState_SetIsTranslucentTrue(RenderState* param_1)
{
    param_1->is_translucent = 1;
}

//----- (00436100) --------------------------------------------------------
void RenderState_Initialize(RenderState* state, int32_t worldX, int32_t worldY, int32_t worldZ, int16_t angle, uint16_t spriteId)
{
    state->worldX = worldX;
    state->worldY = worldY;
    state->worldZ = worldZ;
    state->groundZ = worldZ;
    state->angle = angle;
    state->spriteVramClut = 0;
    state->paletteId = 0;
    state->is_translucent = 0;
    state->pNextAttached = 0;
    state->pLastRenderedHeader = 0;
    state->spriteId = spriteId;
    state->pSpriteInfo = g_SpriteInfoTable[spriteId];
    RenderState_ZeroTextureMask(state);
}

#ifndef SPRITES_NATIVE_64BIT
static __inline void Sprite_RelocateGraphicsOffsets(sprite_info_struct* sprite, uint8_t* graphics)
{
    delta_info_struct* delta;
    int32_t frame = 0;
    sprite->ptr += (int32_t)graphics;
    if (sprite->maxSpriteFrames != (uint8_t)frame)
    {
        delta = sprite->delta;
        do
        {
            (delta++)->ptr += (int32_t)graphics;
            ++frame;
        } while (frame < sprite->maxSpriteFrames);
    }
}

#endif

//----- (00436160) --------------------------------------------------------
void Style_ParseSprites(int32_t spriteInfoSize, int32_t spriteGraphicsSize, int32_t spriteNumbersSize, uint8_t* pSpriteMasterPool)
{
    uint8_t* pGraphics;
    uint8_t* pInfo;
    uint8_t* pNumbers;
    int32_t count;
    int32_t i;
    int32_t category;
    int16_t slot;
    sprite_info_struct* pSprite;

    pInfo = pSpriteMasterPool + 0x10000 + spriteGraphicsSize;
    File_Read(pInfo, spriteInfoSize);
    pGraphics = pSpriteMasterPool + 0x10000;
    File_Read(pGraphics, spriteGraphicsSize);
    pNumbers = pSpriteMasterPool + 0x10000 + spriteGraphicsSize + spriteInfoSize;
    File_Read(pNumbers, spriteNumbersSize);

#ifndef SPRITES_NATIVE_64BIT
    /* Original: index the variable-length records in place, then patch
       their file offsets into real pointers. Pointers are 4 bytes here,
       the same size as the on-disk offset fields. */
    pSprite = (sprite_info_struct*)pInfo;
    for (count = 0; (uint8_t*)pSprite < pNumbers; count++)
    {
        g_SpriteInfoTable[count] = pSprite;
        pSprite = (sprite_info_struct*)&pSprite->delta[pSprite->maxSpriteFrames];
    }

    g_TotalLoadedSprites = count;
    for (slot = count; slot < 1060; slot++)
        g_SpriteInfoTable[slot] = NULL;

    for (i = 0; i < count; i++)
    {
        Sprite_RelocateGraphicsOffsets(g_SpriteInfoTable[i], pGraphics);
    }

#else
    /* 64-bit: pointers are 8 bytes but the disk fields are 4, so records
       can't be patched in place. Copy each into a native struct instead. */
    {
        size_t   diskBytes;
        uint8_t  frameCount;
        int32_t j;
        uint8_t* pDelta;

        for (i = 0; i < g_TotalLoadedSprites; i++)
            free(g_SpriteInfoTable[i]);

        count = 0;
        while (pInfo + SPRITE_INFO_DISK_BYTES <= pNumbers && count < 1060)
        {
            frameCount = pInfo[2];
            diskBytes = SPRITE_INFO_DISK_BYTES + (size_t)frameCount * SPRITE_DELTA_DISK_BYTES;
            if (pInfo + diskBytes > pNumbers)
                break;

            pSprite = (sprite_info_struct*)malloc(
                sizeof(sprite_info_struct) + (size_t)frameCount * sizeof(delta_info_struct));
            if (!pSprite)
                sys_FatalEngineError(ERR_OUT_OF_MEMORY, 185, (int)diskBytes);

            pSprite->w = pInfo[0];
            pSprite->h = pInfo[1];
            pSprite->maxSpriteFrames = frameCount;
            pSprite->ws = pInfo[3];
            pSprite->size = *(uint16_t*)(pInfo + 4);
            pSprite->spriteId = *(int16_t*)(pInfo + 6);
            pSprite->ptr = pGraphics + *(uint32_t*)(pInfo + 8);

            pDelta = pInfo + SPRITE_INFO_DISK_BYTES;
            for (j = 0; j < frameCount; j++)
            {
                pSprite->delta[j].size = *(uint16_t*)pDelta;
                pSprite->delta[j].ptr = pGraphics + *(uint32_t*)(pDelta + 2);
                pDelta += SPRITE_DELTA_DISK_BYTES;
            }

            g_SpriteInfoTable[count++] = pSprite;
            pInfo += diskBytes;
        }

        g_TotalLoadedSprites = count;
        for (i = count; i < 1060; i++)
            g_SpriteInfoTable[i] = NULL;
    }
#endif

    Sprite_CalculateCategoryOffsets((sprite_numbers_struct*)pNumbers);
    Game_InitializeSpritesNewlyLoaded();

    for (category = 0; category < NUM_SPRITE_CATEGORIES; category++)
        g_SpriteCategoryOffsets[category] = Sprite_AllocateCategoryTracker();

    Grid_ClearRuntimeSectors();
    Graphics_AssignTextureVRAMPages(pSpriteMasterPool);
}

//----- (00436290) --------------------------------------------------------
void RenderState_CopyLocation(RenderState* pDest, RenderState* pSrc)
{
    pDest->worldX = pSrc->worldX;
    pDest->worldY = pSrc->worldY;
    pDest->worldZ = pSrc->worldZ;
}

//----- (004362B0) --------------------------------------------------------
void Vram_UploadBaseTexture(void* dst, void* src, uint32_t width_bytes, int32_t height)
{
    int32_t offset;

    if (height > 0)
    {
        offset = 0;
        do
        {
            memcpy((uint8_t*)dst + offset, (uint8_t*)src + offset, width_bytes);
            offset += 256;
        } while (--height);
    }
}
