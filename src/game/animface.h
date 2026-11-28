#ifndef ANIMFACE_H
#define ANIMFACE_H

#include "compat_stdint.h"

void Animation_SetActiveAnimFaceCountZero();
void Animation_PortraitInitializeSequence(
	uint8_t animSlotIdx,
	int32_t speed,
	int32_t totalFrames,
	int32_t profile,
	int8_t baseTextureId);
void Animation_RegisterCallback(uint8_t animSlotIdx, int32_t routerEventType, uint32_t contextPayload);
void Animation_UpdateAnimatedPortraits();

void Animation_ConfigureCustomSequence( uint8_t queueIdx, int32_t speedParam, int32_t frameCount, int32_t animProfile, int8_t baseTextureId);

uint8_t Animation_GetFaceTextureId(uint8_t animationFaceId);

uint8_t Animation_RegisterFace(int32_t x, int32_t y, int32_t z, uint32_t faceIndex);

void Animation_StartFacePlayback(uint8_t animationFaceId, int32_t playbackMode, uint32_t originalTextureId);

#endif
