#ifndef SPRITEQUEUE_H
#define SPRITEQUEUE_H

#include "renderstate.h"

void Sprite_ResetRenderQueue();

void Game_InitializeSpritesNewlyLoaded();

SpriteTreeNode* Sprite_AllocateCategoryTracker();

void Sprite_InsertIntoCategoryZTree(SpriteTreeNode* pNode, RenderState* pRender, int32_t sortKey);

void Sprite_TraverseCategoryZTree( SpriteTreeNode* pRoot, void(* pRenderCallback)(RenderState*));

#endif
