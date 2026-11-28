#include "animface.h"
#include "triggers.h"
#include "system.h"
#include "player.h"
#include "alarms.h"
#include "graphics.h"

uint8_t g_ActiveAnimFaceCount;
AnimatedFaceRecord g_AnimatedFaceQueue[64];

//----- (00433E60) --------------------------------------------------------
void Animation_SetActiveAnimFaceCountZero()
{
    g_ActiveAnimFaceCount = 0;
}

//----- (00433E70) --------------------------------------------------------
uint8_t Animation_RegisterFace(int32_t x, int32_t y, int32_t z, uint32_t faceIndex)
{
    uint8_t index;
    int8_t originalTextureId;

    if (g_ActiveAnimFaceCount >= 0x40u)
        sys_FatalEngineError(ERR_ASYNC_FACES_OVERFLOW, 73, 0);
    if (faceIndex == 4)
    {
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].isLid = 1;
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].allocatedIndex = Map_Tiles_GetNextLidIndex();
    }
    else
    {
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].isLid = 0;
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].allocatedIndex = Map_Tiles_GetNextBlockIndex();
    }
    originalTextureId = Map_GetBlockFaceTextureIndex(x, y, z, faceIndex);
    Map_ModifyBlockFaceTextureId(x, y, z, faceIndex, g_AnimatedFaceQueue[g_ActiveAnimFaceCount].allocatedIndex);
    Animation_LinkTextureOffsets(
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].allocatedIndex,
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].isLid,
        originalTextureId,
        g_AnimatedFaceQueue[g_ActiveAnimFaceCount].isLid);
    index = g_ActiveAnimFaceCount;
    g_AnimatedFaceQueue[index].currentFrame = 0;
    g_AnimatedFaceQueue[index].callbackContext = 5;
    return g_ActiveAnimFaceCount++;
}

//----- (00433F90) --------------------------------------------------------
void Animation_ConfigureCustomSequence(
    uint8_t queueIdx,
    int32_t speedParam,
    int32_t frameCount,
    int32_t animProfile,
    int8_t baseTextureId)
{
    int32_t v5; // edi
    FrameDescriptor baseFrame;
    struct FrameDescriptor* playlist; // esi
    uint8_t v7; // edx

    v5 = 0;
    if (frameCount > 0)
    {
        playlist = g_AnimatedFaceQueue[queueIdx].playlist;
        baseFrame.textureId = baseTextureId;
        baseFrame.profile = animProfile;
        do
        {
            playlist->profile = baseFrame.profile;
            playlist->textureId = baseFrame.textureId + v5;
            ++playlist;
            ++v5;
        } while (v5 < frameCount);
    }
    v7 = queueIdx;
    g_AnimatedFaceQueue[v7].speedSetting = speedParam;
    g_AnimatedFaceQueue[v7].totalFrames = frameCount;
    g_AnimatedFaceQueue[v7].currentFrameIdx = 0;
    g_AnimatedFaceQueue[v7].currentFrame = 1;
    g_AnimatedFaceQueue[v7].frameTimer = 0;
    Animation_LinkTextureOffsets(
        g_AnimatedFaceQueue[v7].allocatedIndex,
        g_AnimatedFaceQueue[v7].isLid,
        g_AnimatedFaceQueue[v7].playlist[g_AnimatedFaceQueue[v7].currentFrameIdx].textureId,
        g_AnimatedFaceQueue[v7].playlist[g_AnimatedFaceQueue[v7].currentFrameIdx].profile);
}

//----- (00434040) --------------------------------------------------------
void Animation_PortraitInitializeSequence(
    uint8_t animSlotIdx,
    int32_t speed,
    int32_t totalFrames,
    int32_t profile,
    int8_t baseTextureId)
{
    int32_t frameIndex;
    int32_t activeFrameIndex;

    for (frameIndex = 0; frameIndex < totalFrames; ++frameIndex)
    {
        g_AnimatedFaceQueue[animSlotIdx].playlist[frameIndex].profile = profile;
        g_AnimatedFaceQueue[animSlotIdx].playlist[frameIndex].textureId = baseTextureId + totalFrames - frameIndex - 1;
    }

    g_AnimatedFaceQueue[animSlotIdx].speedSetting = speed;
    g_AnimatedFaceQueue[animSlotIdx].totalFrames = totalFrames;
    g_AnimatedFaceQueue[animSlotIdx].currentFrameIdx = 0;
    g_AnimatedFaceQueue[animSlotIdx].currentFrame = 1;
    g_AnimatedFaceQueue[animSlotIdx].frameTimer = 0;
    activeFrameIndex = g_AnimatedFaceQueue[animSlotIdx].currentFrameIdx;
    Animation_LinkTextureOffsets(
        g_AnimatedFaceQueue[animSlotIdx].allocatedIndex,
        g_AnimatedFaceQueue[animSlotIdx].isLid,
        g_AnimatedFaceQueue[animSlotIdx].playlist[activeFrameIndex].textureId,
        g_AnimatedFaceQueue[animSlotIdx].playlist[activeFrameIndex].profile);
}

//----- (00434100) --------------------------------------------------------
void Animation_StartFacePlayback(uint8_t animationFaceId, int32_t playbackMode, uint32_t originalTextureId)
{
    uint8_t v3; // esi

    v3 = animationFaceId;
    Animation_LinkTextureOffsets(
        g_AnimatedFaceQueue[v3].allocatedIndex,
        g_AnimatedFaceQueue[v3].isLid,
        originalTextureId,
        playbackMode);
    g_AnimatedFaceQueue[v3].currentFrame = 0;
}

//----- (00434140) --------------------------------------------------------
void Animation_RegisterCallback(uint8_t animSlotIdx, int32_t routerEventType, uint32_t contextPayload)
{
    uint8_t v3; // ecx

    v3 = animSlotIdx;
    g_AnimatedFaceQueue[v3].callbackContext = routerEventType;
    g_AnimatedFaceQueue[v3].callbackEventId = contextPayload;
}

//----- (00434170) --------------------------------------------------------
void Animation_UpdateAnimatedPortraits()
{
    int v0; // ebx
    int v1; // esi
    int v2; // eax
    int v3; // eax

    v0 = 0;
    if (g_ActiveAnimFaceCount)
    {
        v1 = 0;
        do
        {
            if (g_AnimatedFaceQueue[v1].currentFrame == 1)
            {
                v2 = g_AnimatedFaceQueue[v1].frameTimer + 1;
                g_AnimatedFaceQueue[v1].frameTimer = v2;
                if (g_AnimatedFaceQueue[v1].speedSetting == v2)
                {
                    g_AnimatedFaceQueue[v1].frameTimer = 0;
                    v3 = g_AnimatedFaceQueue[v1].currentFrameIdx + 1;
                    g_AnimatedFaceQueue[v1].currentFrameIdx = v3;
                    if (g_AnimatedFaceQueue[v1].totalFrames - v3 == 1)
                    {
                        g_AnimatedFaceQueue[v1].currentFrame = 0;
                        Engine_RouteCallback(g_AnimatedFaceQueue[v1].callbackContext, g_AnimatedFaceQueue[v1].callbackEventId);
                    }
                    Animation_LinkTextureOffsets(
                        g_AnimatedFaceQueue[v1].allocatedIndex,
                        g_AnimatedFaceQueue[v1].isLid,
                        *(&g_AnimatedFaceQueue[0].playlist[g_AnimatedFaceQueue[v1].currentFrameIdx].textureId + v1 * 83),
                        *(int*)((char*)&g_AnimatedFaceQueue[0].playlist[g_AnimatedFaceQueue[v1].currentFrameIdx].profile + v1 * 83));
                }
            }
            ++v1;
            ++v0;
        } while (g_ActiveAnimFaceCount > v0);
    }
}

//----- (00434230) --------------------------------------------------------
uint8_t Animation_GetFaceTextureId(uint8_t animationFaceId)
{
    return g_AnimatedFaceQueue[animationFaceId].allocatedIndex;
}
