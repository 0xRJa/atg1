#include "spritequeue.h"

SpriteTreeNode** g_SpriteTraversalStackTop;
SpriteTreeNode* g_SpriteTraversalStackBase[100];
int g_ActiveSpriteNodeCount;
int g_SpriteCategoryAllocationCount;
SpriteTreeNode g_SpriteCategoryTable[6];
SpriteTreeNode g_SpriteNodePool[300];

static void Graphics_SetSpriteTraversalStackTopToBase(void)
{
    g_SpriteTraversalStackTop = g_SpriteTraversalStackBase;
}

//----- (00434250) --------------------------------------------------------
void Game_InitializeSpritesNewlyLoaded()
{
    g_ActiveSpriteNodeCount = 0;
    g_SpriteCategoryAllocationCount = 0;
    Graphics_SetSpriteTraversalStackTopToBase();
}

//----- (00434270) -------------------------------------------------------- 100%
void Sprite_ResetRenderQueue(void)
{
    int32_t i = 0;
    SpriteTreeNode* pNode;

    g_ActiveSpriteNodeCount = 0;
    if (i < g_SpriteCategoryAllocationCount)
    {
        pNode = g_SpriteCategoryTable;
        do
        {
            pNode->pLeftChild = NULL;
            pNode->pRightChild = NULL;
            pNode->sortKey = 0x7FFFFFFF;
            ++pNode;
            ++i;
        } while (i < g_SpriteCategoryAllocationCount);
    }
}

//----- (004342B0) -------------------------------------------------------- 100%
SpriteTreeNode* Sprite_AllocateCategoryTracker()
{
    SpriteTreeNode* result; // eax

    result = &g_SpriteCategoryTable[g_SpriteCategoryAllocationCount++];
    result->pLeftChild = 0;
    result->pRightChild = 0;
    result->sortKey = 0x7FFFFFFF;
    return result;
}

//----- (004342E0) --------------------------------------------------------
void Sprite_InsertIntoCategoryZTree(SpriteTreeNode* pNode, RenderState* pRender, int32_t sortKey)
{
    SpriteTreeNode* v3; // esi
    SpriteTreeNode* v4; // eax
    SpriteTreeNode* v5; // ecx

    v3 = 0;
    if (g_ActiveSpriteNodeCount < 300)
    {
        v4 = pNode;
        while (v4)
        {
            v3 = v4;
            if (v4->sortKey < sortKey)
                v4 = v4->pLeftChild;
            else
                v4 = v4->pRightChild;
        }
        v5 = &g_SpriteNodePool[g_ActiveSpriteNodeCount++];
        v5->pSpritePayload = pRender;
        v5->sortKey = sortKey;
        v5->pLeftChild = 0;
        v5->pRightChild = 0;
        if (v3->sortKey < sortKey)
            v3->pLeftChild = v5;
        else
            v3->pRightChild = v5;
    }
}

//----- (00434350) -------------------------------------------------------- 100%
void Sprite_TraverseCategoryZTree(
    SpriteTreeNode* pRoot,
    void(* pRenderCallback)(RenderState*))
{
    SpriteTreeNode* pNode;
    SpriteTreeNode* pVisit;

    pNode = pRoot->pRightChild;
    for (;;)
    {
        while (pNode)
        {
            *g_SpriteTraversalStackTop++ = pNode;
            pNode = pNode->pLeftChild;
        }

        if (g_SpriteTraversalStackTop == g_SpriteTraversalStackBase)
            break;

        pVisit = *--g_SpriteTraversalStackTop;
        pRenderCallback(pVisit->pSpritePayload);
        pNode = pVisit->pRightChild;
    }
}
