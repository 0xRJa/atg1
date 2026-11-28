#include "vehiclehit.h"
#include "system.h"
#include "vehicle.h"
#include "sound.h"
#include "collision.h"
#include "triggers.h"
#include "map.h"
#include "pickup.h"
#include "prop.h"
#include "transform.h"
#include "gmath.h"
#include "asmutil.h"
#include "radio.h"
#include "netplayer.h"
#include "graphics.h"
#include "pathing.h"
#include "traffic.h"
#include "road.h"
#include "player.h"
#include <stdlib.h>
#include <math.h>
#include "texcache.h"

char g_PropCollisionCategoryTable[4] = { '\0', '\0', '\0', '\0' }; // weak
uint8_t l_UnusedJumpTable[10] = { 0u, 5u, 1u, 5u, 5u, 2u, 5u, 3u, 5u, 4u };
int16_t g_GridNeighborDeltaStream[9] = { 0, -1, 2, -129, 256, -1, 2, -256, -2 };

uint8_t g_QuadVertexAdjacency[4] = { 1u, 3u, 0u, 2u };

int16_t g_PackedCollisionEdgeKey;
CollisionFootprint3D g_TempCollisionFootprint3D; // idb
int16_t g_AABB_MinLayer;
int16_t g_AABB_MaxLayer;

int32_t g_AABB_MaxX;
int32_t g_AABB_MaxY;
int32_t g_AABB_MaxZ;

int32_t g_AABB_MinX;
int32_t g_AABB_MinY;
int32_t g_AABB_MinZ; // idb

int16_t g_BypassHeadingInterpolation;
int16_t g_CollisionQueryFlag;
int16_t g_AABB_OriginLayer;

static __inline int32_t Fixed_Min(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

static __inline int32_t Fixed_Max(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

/* Defined after the Fixed_ helpers for MSVC 4.2 TU state: Collision_ResolveHitBuffer (0x439180) loads the loop index before the count. */
int16_t g_CollisionHitCount;

//----- (00437290) --------------------------------------------------------
void Collision_UpdateActiveAABB(CollisionFootprint3D* orientedBoundingBox)
{
    g_AABB_MinX = Fixed_Min(Fixed_Min(orientedBoundingBox->corner_x[2], orientedBoundingBox->corner_x[3]), Fixed_Min(orientedBoundingBox->corner_x[1], orientedBoundingBox->corner_x[0]));
    g_AABB_MinY = Fixed_Min(Fixed_Min(orientedBoundingBox->corner_y[0], orientedBoundingBox->corner_y[1]), Fixed_Min(orientedBoundingBox->corner_y[2], orientedBoundingBox->corner_y[3]));
    g_AABB_MaxX = Fixed_Max(Fixed_Max(orientedBoundingBox->corner_x[2], orientedBoundingBox->corner_x[3]), Fixed_Max(orientedBoundingBox->corner_x[1], orientedBoundingBox->corner_x[0]));
    g_AABB_MaxY = Fixed_Max(Fixed_Max(orientedBoundingBox->corner_y[0], orientedBoundingBox->corner_y[1]), Fixed_Max(orientedBoundingBox->corner_y[2], orientedBoundingBox->corner_y[3]));
    g_AABB_MinZ = Fixed_Min(Fixed_Min(orientedBoundingBox->corner_z[0], orientedBoundingBox->corner_z[1]), Fixed_Min(orientedBoundingBox->corner_z[2], orientedBoundingBox->corner_z[3]));
    g_AABB_MaxZ = Fixed_Max(Fixed_Max(orientedBoundingBox->corner_z[0], orientedBoundingBox->corner_z[1]), Fixed_Max(orientedBoundingBox->corner_z[2], orientedBoundingBox->corner_z[3]));
    g_AABB_MinLayer = (Fixed_Min(Fixed_Min(orientedBoundingBox->corner_z[0], orientedBoundingBox->corner_z[1]), Fixed_Min(orientedBoundingBox->corner_z[2], orientedBoundingBox->corner_z[3])) - 1) >> 22;
    g_AABB_OriginLayer = (orientedBoundingBox->corner_z[4] - 1) >> 22;
    g_AABB_MaxLayer = (Fixed_Max(Fixed_Max(orientedBoundingBox->corner_z[0], orientedBoundingBox->corner_z[1]), Fixed_Max(orientedBoundingBox->corner_z[2], orientedBoundingBox->corner_z[3])) - 1) >> 22;
}

//----- (004373D0) --------------------------------------------------------
int32_t Collision_UpdateFootprintMinZ(CollisionFootprint3D* pFp)
{
    return g_AABB_MinZ = Fixed_Min(Fixed_Min(pFp->corner_z[2], pFp->corner_z[3]), Fixed_Min(pFp->corner_z[1], pFp->corner_z[0]));
}

//----- (00437400) --------------------------------------------------------
int16_t Collision_CheckCircleVsFootprintBroadphase(
    int32_t circleWorldX,
    int32_t circleWorldY,
    int16_t circleRadius,
    CollisionFootprint3D* pFootprint)
{
    int16_t result;
    int16_t i;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;

    result = 0;
    for (i = 0; i < 5; i++)
    {
        if (((pFootprint->corner_x[i] >> 16) - (circleWorldX >> 16)) * ((pFootprint->corner_x[i] >> 16) - (circleWorldX >> 16))
            + ((pFootprint->corner_y[i] >> 16) - (circleWorldY >> 16)) * ((pFootprint->corner_y[i] >> 16) - (circleWorldY >> 16))
            < circleRadius * circleRadius)
        {
            result = 1;
            break;
        }
    }

    if (!result)
    {
        left = circleWorldX - (circleRadius << 16);
        top = circleWorldY - (circleRadius << 16);
        right = circleWorldX + (circleRadius << 16);
        bottom = circleWorldY + (circleRadius << 16);
        if ((g_AABB_MinX < left && left < g_AABB_MaxX && top > g_AABB_MinY && top < g_AABB_MaxY)
            || (g_AABB_MinX < right && right < g_AABB_MaxX && top > g_AABB_MinY && top < g_AABB_MaxY)
            || (g_AABB_MinX < left && left < g_AABB_MaxX && bottom > g_AABB_MinY && bottom < g_AABB_MaxY)
            || (g_AABB_MinX < right && right < g_AABB_MaxX && bottom > g_AABB_MinY && bottom < g_AABB_MaxY)
            || (g_AABB_MinX < circleWorldX && circleWorldX < g_AABB_MaxX && circleWorldY > g_AABB_MinY && circleWorldY < g_AABB_MaxY))
        {
            result = 1;
        }
    }

    return result;
}

//int16_t Collision_CheckCircleVsFootprintBroadphase(
//    int circleWorldX,
//    int circleWorldY,
//    int16_t circleRadius,
//    CollisionFootprint3D* param_4)
//{
//    int16_t result; // ax
//    int16_t v5; // bx
//    int v6; // edx
//    int v7; // edi
//    int v8; // esi
//    int v9; // ebx
//    int v10; // ecx
//
//    result = 0;
//    v5 = 0;
//    while (((param_4->corner_x[v5] >> 16) - (circleWorldX >> 16))
//        * ((param_4->corner_x[v5] >> 16) - (circleWorldX >> 16))
//        + ((param_4->corner_y[v5] >> 16) - (circleWorldY >> 16))
//        * ((param_4->corner_y[v5] >> 16) - (circleWorldY >> 16)) >= circleRadius * circleRadius)
//    {
//        if (++v5 >= 5)
//            goto LABEL_6;
//    }
//    result = 1;
//LABEL_6:
//    if (!result)
//    {
//        v6 = circleRadius << 16;
//        v7 = circleWorldX - v6;
//        v8 = circleWorldY - v6;
//        v9 = v6 + circleWorldX;
//        v10 = v6 + circleWorldY;
//        if (g_AABB_MinX < circleWorldX - v6 && v7 < g_AABB_MaxX && v8 > g_AABB_MinY && v8 < g_AABB_MaxY
//            || g_AABB_MinX < v9 && v9 < g_AABB_MaxX && v8 > g_AABB_MinY && v8 < g_AABB_MaxY
//            || g_AABB_MinX < v7 && v7 < g_AABB_MaxX && v10 > g_AABB_MinY && v10 < g_AABB_MaxY
//            || g_AABB_MinX < v9 && v9 < g_AABB_MaxX && v10 > g_AABB_MinY && v10 < g_AABB_MaxY
//            || g_AABB_MinX < circleWorldX
//            && circleWorldX < g_AABB_MaxX
//            && circleWorldY > g_AABB_MinY
//            && circleWorldY < g_AABB_MaxY)
//        {
//            return 1;
//        }
//    }
//    return result;
//}

//----- (00437570) --------------------------------------------------------
int16_t Collision_TestSpecialWallFeature(
    uint8_t faceTextureId,
    int32_t featureWorldX,
    int32_t featureWorldY,
    CollisionFootprint3D* pEntityFootprint)
{
    CollisionFootprint3D* feature = &g_TempCollisionFootprint3D;
    int16_t CurrentStyleIdForCity;

    CurrentStyleIdForCity = World_GetCurrentStyleIdForCity();
    if (g_CityStyleSpecialTextureTable[CurrentStyleIdForCity] == faceTextureId
        || (CurrentStyleIdForCity == 2 && faceTextureId == 0xB4))
    {
        feature->corner_x[0] = featureWorldX - 0x40000;
        feature->corner_y[0] = featureWorldY - 0x40000;
        feature->corner_x[1] = featureWorldX + 0x40000;
        feature->corner_y[1] = featureWorldY - 0x40000;
        feature->corner_x[2] = featureWorldX + 0x40000;
        feature->corner_y[2] = featureWorldY + 0x40000;
        feature->corner_x[3] = featureWorldX - 0x40000;
        feature->corner_y[3] = featureWorldY + 0x40000;
        feature->corner_x[4] = featureWorldX;
        feature->corner_y[4] = featureWorldY;
        feature->rotation_angle = 0;
        feature->bounding_altitude = pEntityFootprint->bounding_altitude;
        feature->entity_type_flags = pEntityFootprint->entity_type_flags;
        if (Collision_IntersectFootprints(pEntityFootprint, feature) == 1)
            return 1;
    }
    return -1;
}

//----- (00437640) --------------------------------------------------------
int16_t Collision_TestFootprintAgainstWalls(
    CollisionFootprint3D* pEntityFootprint,
    int16_t checkSpecialFeatures)
{
    int16_t candidateCount;
    int16_t tileX;
    int16_t tileY;
    block_info* pBlock;
    int16_t wallIdx;
    int16_t vertexIdx;
    uint8_t nextIdx;
    int32_t wallStart;
    TrackedWallFace candidateWalls[18];
    int16_t wallLine;
    int16_t contactX;
    int16_t offsetA;
    int16_t offsetB;
    int16_t edgeDX[4];
    int16_t edgeDY[4];
    int16_t crossing;

    candidateCount = 0;
    for (tileY = g_AABB_MinY >> 22; tileY <= g_AABB_MaxY >> 22; tileY++)
    {
        for (tileX = g_AABB_MinX >> 22; tileX <= g_AABB_MaxX >> 22; tileX++)
        {
            pBlock = Map_GetBlockAtCoords(tileX, tileY, g_AABB_MinLayer);
            if (pBlock && (pBlock->type_map & 0x80))
            {
                if (pBlock->left)
                {
                    if (Map_GetTextureCollisionType(pBlock->left) == 1)
                    {
                        candidateWalls[candidateCount].subGridX = tileX << 6;
                        candidateWalls[candidateCount].subGridY = tileY << 6;
                        candidateWalls[candidateCount++].wallType = 1;
                    }
                    else if (checkSpecialFeatures == 1
                        && Collision_TestSpecialWallFeature(pBlock->left, tileX << 22, (tileY << 22) + 0x200000, pEntityFootprint) == 1)
                    {
                        return 10;
                    }
                }
                if (pBlock->top)
                {
                    if (Map_GetTextureCollisionType(pBlock->top) == 1)
                    {
                        candidateWalls[candidateCount].subGridX = tileX << 6;
                        candidateWalls[candidateCount].subGridY = tileY << 6;
                        candidateWalls[candidateCount++].wallType = 2;
                    }
                    else if (checkSpecialFeatures == 1
                        && Collision_TestSpecialWallFeature(pBlock->top, (tileX << 22) + 0x200000, tileY << 22, pEntityFootprint) == 1)
                    {
                        return 10;
                    }
                }
            }
        }
    }

    if (candidateCount > 0)
    {
        wallIdx = 0;
        do
        {
            if (candidateWalls[wallIdx].wallType == 1)
            {
                vertexIdx = 0;
                wallStart = candidateWalls[wallIdx].subGridY;
                contactX = wallLine = candidateWalls[wallIdx].subGridX;
                do
                {
                    nextIdx = g_QuadVertexAdjacency[vertexIdx];
                    edgeDY[vertexIdx] = (pEntityFootprint->corner_y[vertexIdx] - pEntityFootprint->corner_y[nextIdx]) >> 16;
                    edgeDX[vertexIdx] = (pEntityFootprint->corner_x[vertexIdx] - pEntityFootprint->corner_x[nextIdx]) >> 16;
                    offsetA = wallLine - (pEntityFootprint->corner_x[vertexIdx] >> 16);
                    offsetB = wallLine - (pEntityFootprint->corner_x[nextIdx] >> 16);
                    crossing = 0;
                    if (edgeDX[vertexIdx])
                        crossing = offsetA * edgeDY[vertexIdx] / edgeDX[vertexIdx];
                    if (crossing + (pEntityFootprint->corner_y[vertexIdx] >> 16) >= wallStart
                        && wallStart + 64 >= crossing + (pEntityFootprint->corner_y[vertexIdx] >> 16)
                        && ((offsetA ^ offsetB) & 0x8000))
                    {
                        g_Collision_ContactX = (float)contactX;
                        g_Collision_ContactY = (float)((pEntityFootprint->corner_y[vertexIdx] >> 16) + crossing);
                        return 10;
                    }
                    vertexIdx++;
                } while (vertexIdx < 4);
            }
            else if (candidateWalls[wallIdx].wallType == 2)
            {
                vertexIdx = 0;
                wallStart = candidateWalls[wallIdx].subGridX;
                wallLine = candidateWalls[wallIdx].subGridY;
                do
                {
                    nextIdx = g_QuadVertexAdjacency[vertexIdx];
                    edgeDX[vertexIdx] = (pEntityFootprint->corner_x[vertexIdx] - pEntityFootprint->corner_x[nextIdx]) >> 16;
                    edgeDY[vertexIdx] = (pEntityFootprint->corner_y[vertexIdx] - pEntityFootprint->corner_y[nextIdx]) >> 16;
                    offsetA = wallLine - (pEntityFootprint->corner_y[vertexIdx] >> 16);
                    offsetB = wallLine - (pEntityFootprint->corner_y[nextIdx] >> 16);
                    crossing = 0;
                    if (edgeDY[vertexIdx])
                        crossing = offsetA * edgeDX[vertexIdx] / edgeDY[vertexIdx];
                    if (crossing + (pEntityFootprint->corner_x[vertexIdx] >> 16) >= wallStart
                        && wallStart + 64 >= crossing + (pEntityFootprint->corner_x[vertexIdx] >> 16)
                        && ((offsetB ^ offsetA) & 0x8000))
                    {
                        g_Collision_ContactX = (float)((pEntityFootprint->corner_x[vertexIdx] >> 16) + crossing);
                        g_Collision_ContactY = (float)candidateWalls[wallIdx].subGridY;
                        return 10;
                    }
                    vertexIdx++;
                } while (vertexIdx < 4);
            }
            wallIdx++;
        } while (candidateCount > wallIdx);
    }
    return -1;
}

//----- (00437AA0) --------------------------------------------------------
int16_t Collision_TestWallsWithTileOutput(
    CollisionFootprint3D* pFootprint,
    int16_t checkSlopedWalls,
    int32_t* outTileX,
    FixedUnion* outTileY,
    int32_t* outLayer)
{
    int16_t candidateCount;
    int16_t tileX;
    int16_t tileY;
    block_info* pBlock;
    int16_t wallIdx;
    int16_t vertexIdx;
    uint8_t nextIdx;
    int32_t wallStart;
    int16_t wallLine;
    int16_t offsetA;
    int16_t offsetB;
    int16_t edgeDX[4];
    int16_t edgeDY[4];
    int16_t crossing;
    TrackedWallFace candidateWalls[18];

    candidateCount = 0;
    for (tileY = g_AABB_MinY >> 22; tileY <= g_AABB_MaxY >> 22; tileY++)
    {
        for (tileX = g_AABB_MinX >> 22; tileX <= g_AABB_MaxX >> 22; tileX++)
        {
            pBlock = Map_GetBlockAtCoords(tileX, tileY, g_AABB_MinLayer);
            if (pBlock && (pBlock->type_map & 0x80))
            {
                if (pBlock->left)
                {
                    if (Map_GetTexturePassableType(pBlock->left) == 1)
                    {
                        candidateWalls[candidateCount].subGridX = tileX << 6;
                        candidateWalls[candidateCount].subGridY = tileY << 6;
                        candidateWalls[candidateCount++].wallType = 1;
                    }
                    else if (checkSlopedWalls == 1
                        && Collision_TestSpecialWallFeature(pBlock->left, tileX << 22, (tileY << 22) + 0x200000, pFootprint) == 1)
                    {
                        *outTileX = tileX;
                        outTileY->fpAsInt = tileY;
                        *outLayer = g_AABB_MinLayer;
                        return 10;
                    }
                }
                if (pBlock->top)
                {
                    if (Map_GetTexturePassableType(pBlock->top) == 1)
                    {
                        candidateWalls[candidateCount].subGridX = tileX << 6;
                        candidateWalls[candidateCount].subGridY = tileY << 6;
                        candidateWalls[candidateCount++].wallType = 2;
                    }
                    else if (checkSlopedWalls == 1
                        && Collision_TestSpecialWallFeature(pBlock->top, (tileX << 22) + 0x200000, tileY << 22, pFootprint) == 1)
                    {
                        *outTileX = tileX;
                        outTileY->fpAsInt = tileY;
                        *outLayer = g_AABB_MinLayer;
                        return 10;
                    }
                }
            }
        }
    }

    for (wallIdx = 0; wallIdx < candidateCount; wallIdx++)
    {
        if (candidateWalls[wallIdx].wallType == 1)
        {
            vertexIdx = 0;
            wallLine = candidateWalls[wallIdx].subGridX;
            wallStart = candidateWalls[wallIdx].subGridY;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDX[vertexIdx] = (pFootprint->corner_x[vertexIdx] - pFootprint->corner_x[nextIdx]) >> 16;
                edgeDY[vertexIdx] = (pFootprint->corner_y[vertexIdx] - pFootprint->corner_y[nextIdx]) >> 16;
                offsetA = wallLine - (pFootprint->corner_x[vertexIdx] >> 16);
                offsetB = wallLine - (pFootprint->corner_x[nextIdx] >> 16);
                if (edgeDX[vertexIdx] == 0)
                    crossing = 0;
                else
                    crossing = edgeDY[vertexIdx] * offsetA / edgeDX[vertexIdx];
                if ((pFootprint->corner_y[vertexIdx] >> 16) + crossing >= wallStart
                    && wallStart + 64 >= (pFootprint->corner_y[vertexIdx] >> 16) + crossing
                    && ((offsetB ^ offsetA) & 0x8000))
                {
                    g_Collision_ContactX = (float)candidateWalls[wallIdx].subGridX;
                    g_Collision_ContactY = (float)((pFootprint->corner_y[vertexIdx] >> 16) + crossing);
                    *outTileX = candidateWalls[wallIdx].subGridX >> 6;
                    outTileY->fpAsInt = candidateWalls[wallIdx].subGridY >> 6;
                    *outLayer = g_AABB_MinLayer;
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
        else if (candidateWalls[wallIdx].wallType == 2)
        {
            vertexIdx = 0;
            wallStart = candidateWalls[wallIdx].subGridX;
            wallLine = candidateWalls[wallIdx].subGridY;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDX[vertexIdx] = (pFootprint->corner_x[vertexIdx] - pFootprint->corner_x[nextIdx]) >> 16;
                edgeDY[vertexIdx] = (pFootprint->corner_y[vertexIdx] - pFootprint->corner_y[nextIdx]) >> 16;
                offsetA = wallLine - (pFootprint->corner_y[vertexIdx] >> 16);
                offsetB = wallLine - (pFootprint->corner_y[nextIdx] >> 16);
                if (edgeDY[vertexIdx] == 0)
                    crossing = 0;
                else
                    crossing = edgeDX[vertexIdx] * offsetA / edgeDY[vertexIdx];
                if ((pFootprint->corner_x[vertexIdx] >> 16) + crossing >= wallStart
                    && wallStart + 64 >= (pFootprint->corner_x[vertexIdx] >> 16) + crossing
                    && ((offsetB ^ offsetA) & 0x8000))
                {
                    g_Collision_ContactX = (float)((pFootprint->corner_x[vertexIdx] >> 16) + crossing);
                    g_Collision_ContactY = (float)candidateWalls[wallIdx].subGridY;
                    *outTileX = candidateWalls[wallIdx].subGridX >> 6;
                    outTileY->fpAsInt = candidateWalls[wallIdx].subGridY >> 6;
                    *outLayer = g_AABB_MinLayer;
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
    }
    return -1;
}

//----- (00437FD0) --------------------------------------------------------
int16_t Collision_CheckBuildingBlockIntersection(CollisionFootprint3D* a1)
{
    int16_t edge_idx;             // var_94 [-94h]
    int16_t result_corner;        // var_92 [-92h]
    int16_t quad_idx;             // var_90 [-90h]
    int16_t edge_count;           // var_8E [-8Eh]
    union { int32_t tile; int16_t coordinate; } saved_edge_x;           // var_84 [-84h]
    int32_t edge_offset;            // var_80 [-80h]
    int16_t quad_dx[4];           // var_7C [-7Ch]
    int16_t quad_dy[4];           // var_74 [-74h]
    int16_t building_faces[18][3];    // building_faces [-6Ch]

    int16_t i = 0;
    int16_t edge_coordinate; /* live enough to keep dx for the corner index */

    result_corner = -1;

    // 1. Initial Footprint Corner Check Loop
    do {
        int32_t* corner = &a1->corner_x[i];
        if ((g_WorldGridTileMapArray[0][(g_AABB_MinLayer << 8) + (corner[5] >> 22)][corner[0] >> 22] & 0x70) == 0x50) {
            result_corner = result_corner == -1 ? i : 4;
        }
        ++i;
    } while (i < 4);

    // Enclose remaining logic so MSVC 4.2 emits a `jne 3e5` jump to the single exit point
    if (result_corner == -1)
    {
        edge_count = 0;
        {
            int16_t min_y = g_AABB_MinY >> 22;
            

            if (min_y <= g_AABB_MaxY >> 22) {
                int16_t world_y = min_y << 6;

                do {
                    int16_t cur_x = g_AABB_MinX >> 22;

                    if (cur_x <= g_AABB_MaxX >> 22) {
                        int16_t world_x = cur_x << 6;
                        int32_t tile_row_base = ((g_AABB_MinLayer << 8) + min_y) << 8;
                        do {
                            int32_t tile_idx = cur_x + tile_row_base;

                            if ((g_WorldGridTileMapArray[0][0][tile_idx] & 0x70) == 0x50) {
                                // West Boundary: ASM (g_WorldGridTileMapArray-1)[tile_idx]
                                if (cur_x > 0 && (g_WorldGridTileMapArray[0][0][tile_idx - 1] & 0x70) != 0x50) {
                                    int32_t idx = edge_count++;
                                    building_faces[idx][0] = world_x;
                                    building_faces[idx][1] = world_y;
                                    building_faces[idx][2] = 1;
                                }
                                // East Boundary
                                if (cur_x < 255 && (g_WorldGridTileMapArray[0][0][tile_idx + 1] & 0x70) != 0x50) {
                                    int32_t idx = edge_count;
                                    building_faces[idx][0] = world_x + 64;
                                    building_faces[idx][1] = world_y;
                                    building_faces[idx][2] = 1;
                                    edge_count++;
                                }
                                // North Boundary
                                if ((int16_t)min_y > 0 && (g_WorldGridTileMapArray[-1][255][tile_idx] & 0x70) != 0x50) {
                                    int32_t idx = edge_count++;
                                    building_faces[idx][0] = world_x;
                                    building_faces[idx][1] = world_y;
                                    building_faces[idx][2] = 2;
                                }
                                // South Boundary
                                if ((int16_t)min_y < 255 && (g_WorldGridTileMapArray[0][1][tile_idx] & 0x70) != 0x50) {
                                    int32_t idx = edge_count;
                                    building_faces[idx][0] = world_x;
                                    building_faces[idx][1] = world_y + 64;
                                    building_faces[idx][2] = 2;
                                    edge_count++;
                                }
                            }
                            ++cur_x;
                            world_x = (int32_t)world_x + 64;
                        } while (cur_x <= g_AABB_MaxX >> 22);
                    }
                    ++min_y;
                    world_y = (int32_t)world_y + 64;
                } while ((int16_t)min_y <= g_AABB_MaxY >> 22);
            }
        }

        if (edge_count > 0)
        {
            edge_idx = 0;
            do {
                if (building_faces[edge_idx][2] == 1) {
                    int16_t quotient;
                    quad_idx = 0;
                    saved_edge_x.coordinate = building_faces[edge_idx][0];
                    do {
                        int16_t diff_next, diff;
                        int32_t test;
                        quad_dx[quad_idx] = (a1->corner_x[quad_idx] - a1->corner_x[g_QuadVertexAdjacency[quad_idx]]) >> 16;
                        quad_dy[quad_idx] = (a1->corner_y[quad_idx] - a1->corner_y[g_QuadVertexAdjacency[quad_idx]]) >> 16;
                        diff = building_faces[edge_idx][0] - (a1->corner_x[quad_idx] >> 16);
                        diff_next = building_faces[edge_idx][0] - (a1->corner_x[g_QuadVertexAdjacency[quad_idx]] >> 16);

                        quotient = quad_dx[quad_idx] ? quad_dy[quad_idx] * diff / quad_dx[quad_idx] : 0;
                        test = (a1->corner_y[quad_idx] >> 16) + quotient;
                        if (test >= building_faces[edge_idx][1] && building_faces[edge_idx][1] + 64 >= test && ((diff_next ^= diff) & 0x8000))
                            goto found_vertical;
                        ++quad_idx;
                    } while (quad_idx < 4);
                    goto next_edge;
                    found_vertical: {
                        g_Collision_ContactX = (float)saved_edge_x.coordinate;
                        g_Collision_ContactY = (float)((a1->corner_y[quad_idx] >> 16) + quotient);
                        return 10;
                    }
                } else if (building_faces[edge_idx][2] == 2) {
                    int16_t quotient;
                    quad_idx = 0;
                    do {
                        int16_t diff_next, diff;
                        int32_t test;
                        quad_dx[quad_idx] = (a1->corner_x[quad_idx] - a1->corner_x[g_QuadVertexAdjacency[quad_idx]]) >> 16;
                        quad_dy[quad_idx] = (a1->corner_y[quad_idx] - a1->corner_y[g_QuadVertexAdjacency[quad_idx]]) >> 16;
                        diff = building_faces[edge_idx][1] - (a1->corner_y[quad_idx] >> 16);
                        diff_next = building_faces[edge_idx][1] - (a1->corner_y[g_QuadVertexAdjacency[quad_idx]] >> 16);

                        quotient = quad_dy[quad_idx] ? quad_dx[quad_idx] * diff / quad_dy[quad_idx] : 0;
                        test = (a1->corner_x[quad_idx] >> 16) + quotient;
                        if (test >= building_faces[edge_idx][0] && building_faces[edge_idx][0] + 64 >= test && ((diff_next ^= diff) & 0x8000))
                            goto found_horizontal;
                        ++quad_idx;
                    } while (quad_idx < 4);
                    goto next_edge;
                    found_horizontal: {
                        float contact_x = (float)((a1->corner_x[quad_idx] >> 16) + quotient);
                        float contact_y = (float)building_faces[edge_idx][1];
                        g_Collision_ContactY = contact_y;
                        g_Collision_ContactX = contact_x;
                        return 10;
                    }
                }
                next_edge:
                ++edge_idx;
            } while (edge_idx < edge_count);
        }
    }
    return result_corner;
}

//----- (00438460) --------------------------------------------------------
int16_t Collision_CheckMapObjectIntersection(CollisionFootprint3D* param_1, int16_t checkPartialWalls)
{
    int16_t candidateCount;
    int16_t tileX;
    int16_t tileY;
    int16_t layer;
    int32_t tileIdx;
    uint8_t tile;
    uint32_t slopeType;
    int16_t blockNorth;
    int16_t blockSouth;
    int16_t blockWest;
    int16_t blockEast;
    int16_t wallIdx;
    int16_t vertexIdx;
    uint8_t nextIdx;
    int32_t wallStart;
    int16_t wallLine;
    int16_t contactX;
    int16_t offsetA;
    int16_t offsetB;
    int16_t edgeDX[4];
    int16_t edgeDY[4];
    int16_t crossing;
    TrackedWallFace candidateWalls[18];

    candidateCount = 0;
    for (tileY = g_AABB_MinY >> 22; tileY <= g_AABB_MaxY >> 22; tileY++)
    {
        for (tileX = g_AABB_MinX >> 22; tileX <= g_AABB_MaxX >> 22; tileX++)
        {
            layer = Map_GetTerrainHeightAt((tileX << 22) + 0x200000, (tileY << 22) + 0x200000, g_AABB_MinZ) >> 22;
            tileIdx = (((layer << 8) + tileY) << 8) + tileX;
            tile = g_WorldGridTileMapArray[0][0][tileIdx];
            if ((tile & 0x80) && (tile & 0x70))
            {
                blockNorth = 0;
                blockSouth = 0;
                blockWest = 0;
                blockEast = 0;
                slopeType = Map_GetBlockTypeAtXYZ(tileX, tileY, layer) >> 8;
                slopeType &= 0x3F;
                switch (slopeType)
                {
                case 9:
                    blockSouth = 1;
                    break;
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                    if (g_AABB_MaxLayer != g_AABB_MinLayer)
                        blockNorth = 1;
                    break;
                case 17:
                    blockNorth = 1;
                    break;
                case 18:
                case 19:
                case 20:
                case 21:
                case 22:
                case 23:
                case 24:
                    if (g_AABB_MaxLayer != g_AABB_MinLayer)
                        blockSouth = 1;
                    break;
                case 25:
                    blockEast = 1;
                    break;
                case 26:
                case 27:
                case 28:
                case 29:
                case 30:
                case 31:
                case 32:
                    if (g_AABB_MaxLayer != g_AABB_MinLayer)
                        blockWest = 1;
                    break;
                case 33:
                    blockWest = 1;
                    break;
                case 34:
                case 35:
                case 36:
                case 37:
                case 38:
                case 39:
                case 40:
                    if (g_AABB_MaxLayer != g_AABB_MinLayer)
                        blockEast = 1;
                    break;
                }
                if (checkPartialWalls == 1)
                {
                    switch (slopeType)
                    {
                    case 1:
                        blockSouth = 1;
                        break;
                    case 2:
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockNorth = 1;
                        break;
                    case 3:
                        blockNorth = 1;
                        break;
                    case 4:
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockSouth = 1;
                        break;
                    case 5:
                        blockEast = 1;
                        break;
                    case 6:
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockWest = 1;
                        break;
                    case 7:
                        blockWest = 1;
                        break;
                    case 8:
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockEast = 1;
                        break;
                    case 41:
                        blockSouth = 1;
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockNorth = 1;
                        break;
                    case 42:
                        blockNorth = 1;
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockSouth = 1;
                        break;
                    case 43:
                        blockEast = 1;
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockWest = 1;
                        break;
                    case 44:
                        blockWest = 1;
                        if (g_AABB_MaxLayer != g_AABB_MinLayer)
                            blockEast = 1;
                        break;
                    }
                }
                if (tileX > 0 && !(g_WorldGridTileMapArray[0][0][tileIdx - 1] & 0x80) && !blockWest)
                {
                    candidateWalls[candidateCount].subGridX = (tileX << 6) - 1;
                    candidateWalls[candidateCount].subGridY = tileY << 6;
                    candidateWalls[candidateCount++].wallType = 1;
                }
                if (tileX < 255 && !(g_WorldGridTileMapArray[0][0][tileIdx + 1] & 0x80) && !blockEast)
                {
                    candidateWalls[candidateCount].subGridX = (tileX << 6) + 65;
                    candidateWalls[candidateCount].subGridY = tileY << 6;
                    candidateWalls[candidateCount++].wallType = 1;
                }
                if (tileY > 0 && !(g_WorldGridTileMapArray[0][0][tileIdx - 256] & 0x80) && !blockNorth)
                {
                    candidateWalls[candidateCount].subGridX = tileX << 6;
                    candidateWalls[candidateCount].subGridY = (tileY << 6) - 1;
                    candidateWalls[candidateCount++].wallType = 2;
                }
                if (tileY < 255 && !(g_WorldGridTileMapArray[0][0][tileIdx + 256] & 0x80) && !blockSouth)
                {
                    candidateWalls[candidateCount].subGridX = tileX << 6;
                    candidateWalls[candidateCount].subGridY = (tileY << 6) + 65;
                    candidateWalls[candidateCount++].wallType = 2;
                }
            }
        }
    }

    for (wallIdx = 0; wallIdx < candidateCount; wallIdx++)
    {
        if (candidateWalls[wallIdx].wallType == 1)
        {
            vertexIdx = 0;
            wallStart = candidateWalls[wallIdx].subGridY;
            contactX = wallLine = candidateWalls[wallIdx].subGridX;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDY[vertexIdx] = (param_1->corner_y[vertexIdx] - param_1->corner_y[nextIdx]) >> 16;
                edgeDX[vertexIdx] = (param_1->corner_x[vertexIdx] - param_1->corner_x[nextIdx]) >> 16;
                offsetA = wallLine - (param_1->corner_x[vertexIdx] >> 16);
                offsetB = wallLine - (param_1->corner_x[nextIdx] >> 16);
                crossing = 0;
                if (edgeDX[vertexIdx])
                    crossing = offsetA * edgeDY[vertexIdx] / edgeDX[vertexIdx];
                if (crossing + (param_1->corner_y[vertexIdx] >> 16) >= wallStart
                    && wallStart + 64 >= crossing + (param_1->corner_y[vertexIdx] >> 16)
                    && ((offsetB ^ offsetA) & 0x8000))
                {
                    g_Collision_ContactX = (float)contactX;
                    g_Collision_ContactY = (float)((param_1->corner_y[vertexIdx] >> 16) + crossing);
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
        else if (candidateWalls[wallIdx].wallType == 2)
        {
            vertexIdx = 0;
            wallStart = candidateWalls[wallIdx].subGridX;
            wallLine = candidateWalls[wallIdx].subGridY;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDX[vertexIdx] = (param_1->corner_x[vertexIdx] - param_1->corner_x[nextIdx]) >> 16;
                edgeDY[vertexIdx] = (param_1->corner_y[vertexIdx] - param_1->corner_y[nextIdx]) >> 16;
                offsetA = wallLine - (param_1->corner_y[vertexIdx] >> 16);
                offsetB = wallLine - (param_1->corner_y[nextIdx] >> 16);
                crossing = 0;
                if (edgeDY[vertexIdx])
                    crossing = offsetA * edgeDX[vertexIdx] / edgeDY[vertexIdx];
                if (crossing + (param_1->corner_x[vertexIdx] >> 16) >= wallStart
                    && wallStart + 64 >= crossing + (param_1->corner_x[vertexIdx] >> 16)
                    && ((offsetB ^ offsetA) & 0x8000))
                {
                    crossing += param_1->corner_x[vertexIdx] >> 16;
                    g_Collision_ContactY = (float)candidateWalls[wallIdx].subGridY;
                    g_Collision_ContactX = (float)crossing;
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
    }
    return -1;
}

//----- (00438B70) --------------------------------------------------------
int16_t Collision_CheckOBBAgainstTilemap(CollisionFootprint3D* pCollision)
{
    int16_t tileX;
    int16_t tileY;
    int16_t layer;
    int32_t tileIdx;
    uint8_t tile;
    uint32_t slopeType;
    int16_t blockNorth;
    int16_t blockSouth;
    int16_t blockWest;
    int16_t blockEast;
    int16_t edgeDX[4];
    int16_t wallIdx;
    int16_t vertexIdx;
    uint8_t nextIdx;
    int32_t wallStart;
    int16_t wallLine;
    int16_t contactX;
    int16_t offsetA;
    int16_t edgeDY[4];
    int16_t offsetB;
    int16_t crossing;
    TrackedWallFace candidateWalls[18];
    int16_t candidateCount;

    candidateCount = 0;
    for (tileY = g_AABB_MinY >> 22; tileY <= g_AABB_MaxY >> 22; tileY++)
    {
        for (tileX = g_AABB_MinX >> 22; tileX <= g_AABB_MaxX >> 22; tileX++)
        {
            layer = Map_GetTerrainHeightAt((tileX << 22) + 0x200000, (tileY << 22) + 0x200000, g_AABB_MinZ) >> 22;
            tileIdx = (((layer << 8) + tileY) << 8) + tileX;
            tile = g_WorldGridTileMapArray[0][0][tileIdx];
            if (tile & 0x80)
            {
                blockNorth = 1;
                blockSouth = 1;
                blockWest = 1;
                blockEast = 1;
                slopeType = Map_GetBlockTypeAtXYZ(tileX, tileY, layer) >> 8;
                slopeType &= 0x3F;
                switch (slopeType)
                {
                case 16:
                    if (g_AABB_MaxLayer == g_AABB_MinLayer)
                        blockNorth = 0;
                    break;
                case 24:
                    if (g_AABB_MaxLayer == g_AABB_MinLayer)
                        blockSouth = 0;
                    break;
                case 32:
                    if (g_AABB_MaxLayer == g_AABB_MinLayer)
                        blockWest = 0;
                    break;
                case 40:
                    if (g_AABB_MaxLayer == g_AABB_MinLayer)
                        blockEast = 0;
                    break;
                }
                if (tileX > 0 && !(g_WorldGridTileMapArray[0][0][tileIdx - 1] & 0x80) && !blockWest)
                {
                    candidateWalls[candidateCount].subGridX = (tileX << 6) - 1;
                    candidateWalls[candidateCount].subGridY = tileY << 6;
                    candidateWalls[candidateCount++].wallType = 1;
                }
                if (tileX < 255 && !(g_WorldGridTileMapArray[0][0][tileIdx + 1] & 0x80) && !blockEast)
                {
                    candidateWalls[candidateCount].subGridX = (tileX << 6) + 65;
                    candidateWalls[candidateCount].subGridY = tileY << 6;
                    candidateWalls[candidateCount++].wallType = 1;
                }
                if (tileY > 0 && !(g_WorldGridTileMapArray[0][0][tileIdx - 256] & 0x80) && !blockNorth)
                {
                    candidateWalls[candidateCount].subGridX = tileX << 6;
                    candidateWalls[candidateCount].subGridY = (tileY << 6) - 1;
                    candidateWalls[candidateCount++].wallType = 2;
                }
                if (tileY < 255 && !(g_WorldGridTileMapArray[0][0][tileIdx + 256] & 0x80) && !blockSouth)
                {
                    candidateWalls[candidateCount].subGridX = tileX << 6;
                    candidateWalls[candidateCount].subGridY = (tileY << 6) + 65;
                    candidateWalls[candidateCount++].wallType = 2;
                }
            }
        }
    }

    for (wallIdx = 0; wallIdx < candidateCount; wallIdx++)
    {
        if (candidateWalls[wallIdx].wallType == 1)
        {
            vertexIdx = 0;
            wallStart = candidateWalls[wallIdx].subGridY;
            contactX = wallLine = candidateWalls[wallIdx].subGridX;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDX[vertexIdx] = (pCollision->corner_x[vertexIdx] - pCollision->corner_x[nextIdx]) >> 16;
                edgeDY[vertexIdx] = (pCollision->corner_y[vertexIdx] - pCollision->corner_y[nextIdx]) >> 16;
                offsetA = wallLine - (pCollision->corner_x[vertexIdx] >> 16);
                offsetB = wallLine - (pCollision->corner_x[nextIdx] >> 16);
                crossing = 0;
                if (edgeDX[vertexIdx])
                    crossing = offsetA * edgeDY[vertexIdx] / edgeDX[vertexIdx];
                if (crossing + (pCollision->corner_y[vertexIdx] >> 16) >= wallStart
                    && wallStart + 64 >= crossing + (pCollision->corner_y[vertexIdx] >> 16)
                    && ((offsetA ^ offsetB) & 0x8000))
                {
                    g_Collision_ContactX = (float)contactX;
                    g_Collision_ContactY = (float)((pCollision->corner_y[vertexIdx] >> 16) + crossing);
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
        else if (candidateWalls[wallIdx].wallType == 2)
        {
            vertexIdx = 0;
            wallStart = candidateWalls[wallIdx].subGridX;
            wallLine = candidateWalls[wallIdx].subGridY;
            do
            {
                nextIdx = g_QuadVertexAdjacency[vertexIdx];
                edgeDX[vertexIdx] = (pCollision->corner_x[vertexIdx] - pCollision->corner_x[nextIdx]) >> 16;
                edgeDY[vertexIdx] = (pCollision->corner_y[vertexIdx] - pCollision->corner_y[nextIdx]) >> 16;
                offsetA = wallLine - (pCollision->corner_y[vertexIdx] >> 16);
                offsetB = wallLine - (pCollision->corner_y[nextIdx] >> 16);
                crossing = 0;
                if (edgeDY[vertexIdx])
                    crossing = offsetA * edgeDX[vertexIdx] / edgeDY[vertexIdx];
                if (crossing + (pCollision->corner_x[vertexIdx] >> 16) >= wallStart
                    && wallStart + 64 >= crossing + (pCollision->corner_x[vertexIdx] >> 16)
                    && ((offsetA ^ offsetB) & 0x8000))
                {
                    crossing += pCollision->corner_x[vertexIdx] >> 16;
                    g_Collision_ContactY = (float)candidateWalls[wallIdx].subGridY;
                    g_Collision_ContactX = (float)crossing;
                    return 10;
                }
                vertexIdx++;
            } while (vertexIdx < 4);
        }
    }
    return -1;
}

static __inline int8_t Collision_QueryAllFootprintObstaclesInline(CollisionFootprint3D* param_1, int8_t checkPartialWalls)
{
    int8_t result;
    int8_t hit;
    int32_t prevState;

    result = -1;
    g_BypassHeadingInterpolation = -1;
    hit = Collision_CheckBuildingBlockIntersection(param_1);
    if (hit != -1)
    {
        g_BypassHeadingInterpolation = 2;
        result = hit;
    }
    hit = Collision_TestFootprintAgainstWalls(param_1, 1);
    if (hit != -1)
    {
        prevState = g_BypassHeadingInterpolation;
        g_BypassHeadingInterpolation = 4;
        if (prevState == 2)
            g_BypassHeadingInterpolation = 9;
        result = hit;
    }
    hit = Collision_CheckMapObjectIntersection(param_1, checkPartialWalls);
    if (hit != -1)
    {
        switch (g_BypassHeadingInterpolation)
        {
        case 2:
            g_BypassHeadingInterpolation = 10;
            break;
        case 4:
            g_BypassHeadingInterpolation = 11;
            break;
        case 9:
            g_BypassHeadingInterpolation = 12;
            break;
        default:
            g_BypassHeadingInterpolation = 3;
            break;
        }
        result = hit;
    }
    return result;
}

//----- (004390B0) --------------------------------------------------------
int16_t Collision_QueryAllFootprintObstacles(CollisionFootprint3D* param_1, int8_t checkPartialWalls)
{
    return Collision_QueryAllFootprintObstaclesInline(param_1, checkPartialWalls);
}

//----- (00439180) --------------------------------------------------------
int16_t Vehicle_CanEntitiesCollide(
    uint8_t collisionPhase,
    VehicleEntityMaster* pVehicle,
    int8_t entityPoolType,
    void* pColliding)
{
    int16_t phaseAllows;
    int16_t typeAllows;
    VehicleEntityMaster* pOther;

    typeAllows = 0;
    phaseAllows = 0;
    switch ((int8_t)collisionPhase)
    {
    case 1:
        phaseAllows = 1;
        break;
    case 3:
        switch (pVehicle->current_applied_force)
        {
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
            phaseAllows = 1;
            break;
        case 0x18:
            phaseAllows = 1;
            break;
        case 0x1A:
        case 0x1B:
        case 0x1C:
            phaseAllows = 1;
            break;
        case 0x28:
            phaseAllows = 1;
            break;
        case 0x44:
        case 0x45:
            phaseAllows = 1;
            break;
        case 0x4E:
        case 0x4F:
        case 0x50:
        case 0x51:
            phaseAllows = 1;
            break;
        case 0x53:
        case 0x54:
            phaseAllows = 1;
            break;
        case 0x57:
            phaseAllows = 1;
            break;
        case 0x59:
            phaseAllows = 1;
            break;
        case 0x5F:
        case 0x60:
        case 0x61:
        case 0x62:
        case 0x63:
        case 0x64:
        case 0x65:
            phaseAllows = 1;
            break;
        default:
            break;
        }
        break;
    case 6:
        phaseAllows = 1;
        break;
    case 10:
        phaseAllows = 1;
        break;
    default:
        break;
    }
    if (phaseAllows)
    {
        switch (entityPoolType)
        {
        case SPATIAL_TYPE_PED:
            typeAllows = 0;
            break;
        case SPATIAL_TYPE_OBJECT:
            pOther = pColliding;
            switch (((GlobalObjectEntry*)pOther)->objectTypeId)
            {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
                goto type_yes;
            case 0x18:
                goto type_yes;
            case 0x1A:
            case 0x1B:
            case 0x1C:
                goto type_yes;
            case 0x28:
                goto type_yes;
            case 0x44:
            case 0x45:
                goto type_yes;
            case 0x4E:
            case 0x4F:
            case 0x50:
            case 0x51:
                goto type_yes;
            case 0x53:
            case 0x54:
                goto type_yes;
            case 0x57:
                goto type_yes;
            case 0x59:
                goto type_yes;
            case 0x5F:
            case 0x60:
            case 0x61:
            case 0x62:
            case 0x63:
            case 0x64:
            case 0x65:
                goto type_yes;
            default:
                goto compare;
            }
        type_yes:
            typeAllows = 1;
            goto compare;
        case SPATIAL_TYPE_VEHICLE:
            typeAllows = 1;
            break;
        case SPATIAL_TYPE_TRAIN_CARRIAGE:
            typeAllows = 1;
            break;
        default:
            break;
        }
    }
    pOther = pColliding;
compare:
    if (phaseAllows != 1 || typeAllows != 1)
        return 0;
    if (collisionPhase == 6)
    {
        if (entityPoolType == SPATIAL_TYPE_VEHICLE)
        {
            int16_t model_id;

            model_id = pVehicle->model_id;
            if ((model_id == 47 || pOther->model_id == 47) && pOther->model_id != model_id)
                return 0;
        }
        else if (entityPoolType == SPATIAL_TYPE_PED
            && pVehicle->currentDriverEntityHandle == pOther->vehicle_id)
        {
            return 0;
        }
    }
    return 1;
}

//----- (004393F0) --------------------------------------------------------
int16_t Collision_GatherDynamicIntersections(
    CollisionFootprint3D* pCollision,
    uint8_t collisionPhase,
    VehicleEntityMaster* pVehicle)
{
    int16_t v3; // di
    int32_t v4; // eax
    int16_t v5; // ecx
    entity_pool_slot* i; // ebx
    int16_t v7; // ecx
    int16_t v9; // [esp+10h] [ebp-4h]
    int16_t v10; // [esp+12h] [ebp-2h]

    v3 = -1;
    v4 = pCollision->corner_x[4] >> 23;
    v5 = pCollision->corner_y[4] >> 16;
    g_CollisionHitCount = 0;
    /* Preserve the upper byte while clearing the low seven bits, as retail does. */
    v5 &= ~0x7F;
    v10 = v5 + v4;
    v9 = 0;
    do
    {
        v10 += g_GridNeighborDeltaStream[v9];
        if (v10 > 0 && v10 < 0x4000)
        {
            g_CollisionQueryFlag = 0;
            for (i = g_WorldGridMap[v10]; i; i = i->pPrevEntity)
            {
                if (pVehicle != i->pGameObject.pVehicle)
                {
                    if (Vehicle_CanEntitiesCollide(collisionPhase, pVehicle, i->object_type, i->pGameObject.pRaw))
                    {
                        v3 = Collision_TestNarrowPhase(i->object_type, i->pGameObject.pRaw, pCollision);
                        if (v3 == 1 && g_CollisionHitCount < 149)
                        {
                            v7 = g_CollisionHitCount;
                            g_CollisionHitBuffer[v7].pNextNode = g_SpatialQueryResultNode;
                            g_SpatialQueryResultNode = &g_CollisionHitBuffer[v7];
                            g_CollisionHitBuffer[v7].entityType = i->object_type;
                            g_CollisionHitBuffer[v7].entityId = i->entity_pool_index;
                            g_CollisionHitBuffer[v7].pEntityStruct = i->pGameObject;
                            switch (i->object_type)
                            {
                            case SPATIAL_TYPE_PED:
                                if (g_BypassHeadingInterpolation == -1)
                                    g_BypassHeadingInterpolation = 5;
                                break;
                            case SPATIAL_TYPE_OBJECT:
                                if (i->pGameObject.pGlobalObj->objectType == 3)
                                {
                                    g_BypassHeadingInterpolation = 8;
                                }
                                else if (g_BypassHeadingInterpolation == -1)
                                {
                                    g_BypassHeadingInterpolation = 7;
                                }
                                break;
                            case SPATIAL_TYPE_VEHICLE:
                            case SPATIAL_TYPE_TRAIN_CARRIAGE:
                                g_BypassHeadingInterpolation = 6;
                                break;
                            default:
                                g_BypassHeadingInterpolation = i->object_type;
                                break;
                            }
                            ++g_CollisionHitCount;
                        }
                    }
                }
            }
        }
        ++v9;
    } while (v9 < 9);
    if (g_CollisionHitCount)
        v3 = 1;
    return v3;
}

//----- (004395D0) --------------------------------------------------------
int16_t Collision_CheckDynamicEntityIntersections(
    CollisionFootprint3D* pBBox,
    uint8_t collisionPhase,
    VehicleEntityMaster* pVehicle)
{
    int16_t result;
    int16_t gridRow;
    int16_t gridColumn;
    int16_t neighbor;
    int16_t gridIndex;
    entity_pool_slot* slot;
    int8_t objectType;

    result = -1;
    gridRow = pBBox->corner_y[4] >> 16;
    gridColumn = pBBox->corner_x[4] >> 23;
    /* Retail clears only the low seven bits after the arithmetic shift. */
    gridRow &= ~0x7F;
    gridIndex = gridRow + gridColumn;
    neighbor = 0;
    do
    {
        gridIndex += g_GridNeighborDeltaStream[neighbor];
        if (gridIndex > 0 && gridIndex < 0x4000)
        {
            slot = g_WorldGridMap[gridIndex];
            while (slot)
            {
                if (slot->pGameObject.pVehicle != pVehicle
                    && Vehicle_CanEntitiesCollide(collisionPhase, pVehicle,
                        slot->object_type, slot->pGameObject.pRaw))
                {
                    objectType = slot->object_type;
                    switch (objectType)
                    {
                    case SPATIAL_TYPE_OBJECT:
                        if (slot->pGameObject.pGlobalObj->objectType != 3)
                            break;
                        result = Collision_TestNarrowPhase(objectType, slot->pGameObject.pRaw, pBBox);
                        break;
                    case SPATIAL_TYPE_VEHICLE:
                    case SPATIAL_TYPE_TRAIN_CARRIAGE:
                        result = Collision_TestNarrowPhase(objectType, slot->pGameObject.pRaw, pBBox);
                        break;
                    }
                }
                slot = slot->pPrevEntity;
                if (!slot || result != -1)
                    break;
            }
            if (result != -1)
                break;
        }
        ++neighbor;
    } while (neighbor < 9);
    return result;
}

//----- (004396C0) --------------------------------------------------------
void Vehicle_ApplyCollisionImpulse(VehicleEntityMaster* param_1, VehicleEntityMaster* param_2)
{
    TransformNode2D* p_transform_node;
    Vector2D impulse;
    float mass;
    Vector2D contactWorld;
    int32_t worldX;
    int32_t worldY;

    param_1->sim_table_index = param_2->vehicle_id;
    param_2->cached_last_pos_x = param_2->physics_state.worldX;
    param_2->cached_last_pos_y = param_2->physics_state.worldY;
    param_2->cached_last_pos_z = param_2->physics_state.worldZ;
    param_2->visualHeadingAngle = param_2->physics_state.angle;
    worldX = param_2->physics_state.worldX >> 16;
    worldY = param_2->physics_state.worldY >> 16;
    param_2->transform_node.origin.x = (float)worldX;
    param_2->transform_node.origin.y = (float)worldY;
    param_2->transform_node.physicsVelocity.x = 0.0;
    param_2->transform_node.physicsVelocity.y = 0.0;
    param_2->transform_node.physicsAngularVelocityZ = 0.0;
    p_transform_node = &param_2->transform_node;
    Tansform_RotateAndTranslate2D(p_transform_node);
    param_2->transform_node.rotationAngle = -((double)param_2->visualHeadingAngle * g_HeadingToRadianScale);
    if (g_Collision_ContactX != 0.0f)
    {
        contactWorld.x = ((float)(param_2->physics_state.worldX >> 16) + g_Collision_ContactX) * 0.5f;
        contactWorld.y = ((float)(param_2->physics_state.worldY >> 16) + g_Collision_ContactY) * 0.5f;
    }
    else
    {
        contactWorld.x = (float)((param_1->cached_last_pos_x >> 16) + (param_2->physics_state.worldX >> 16)) * 0.5f;
        contactWorld.y = (float)((param_1->cached_last_pos_y >> 16) + (param_2->physics_state.worldY >> 16)) * 0.5f;
    }
    mass = param_1->transform_node.mass;
    /* Retail clamps by comparing the float's bit pattern as an integer. */
    if (*(int32_t*)&mass > 0x41A00000)
        mass = 20.0f;
    impulse.x = ((float)((param_1->cached_last_pos_x >> 16)
        - 2 * (param_1->physics_state.worldX >> 16)
        + (param_2->physics_state.worldX >> 16))
        * mass
        + param_1->residual_impulse_magnitude)
        * 0.023809524f;
    impulse.y = ((float)((param_1->cached_last_pos_y >> 16)
        - 2 * (param_1->physics_state.worldY >> 16)
        + (param_2->physics_state.worldY >> 16))
        * mass
        + param_1->residual_impulse_magnitude)
        * 0.023809524f;
    if (param_2->hasCollision != 99)
    {
        Vehicle_ResolveImpulseMoments(param_1, param_2, contactWorld, impulse);
        if (!param_2->is_sleeping_flag)
        {
            param_2->residual_impulse_magnitude = 0.0;
            param_2->is_sleeping_flag = 1;
            if (param_2->transform_node.output.x == 0)
            {
                param_2->transform_node.output.x = (float)(param_2->physics_state.worldX >> 16);
                param_2->transform_node.output.y = (float)(param_2->physics_state.worldY >> 16);
                param_2->transform_node.rotationAngle = -((double)param_2->physics_state.angle * g_HeadingToRadianScale);
            }
        }
    }
}

//----- (00439940) --------------------------------------------------------
void Collision_ResolveHitBuffer(int8_t interactionType, VehicleEntityMaster* pCollider)
{
    int32_t dyLast;
    VehicleEntityMaster* pVehicle;
    int16_t i;
    GlobalObjectEntry* pObj;
    int16_t playerId;
    int32_t dxNow;
    int32_t dyNow;
    int32_t dxLast;

    pVehicle = NULL;
    switch (interactionType)
    {
    case 6:
        pVehicle = pCollider;
        break;
    }
    i = 0;
    for (g_CollisionQueryFlag = 0; i < g_CollisionHitCount; i++)
    {
        if (interactionType != 6 && interactionType != 10)
            continue;
        switch (g_CollisionHitBuffer[i].entityType)
        {
        case SPATIAL_TYPE_OBJECT:
            pObj = g_CollisionHitBuffer[i].pEntityStruct.pGlobalObj;
            if (pObj->objectType != 3)
            {
                switch (pObj->objectTypeId)
                {
                case 0:
                case 1:
                case 4:
                case 5:
                case 69:
                    if (interactionType == 6 && abs(pVehicle->currentVelocitySigned > 1))
                    {
                        if (pVehicle->currentVelocitySigned > 0)
                        {
                            if (pVehicle->is_sleeping_flag == 1)
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                            else
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                        }
                        Audio_PlaySpatialWorldSFX_IfInitialized(
                            pVehicle->physics_state.worldX,
                            pVehicle->physics_state.worldY,
                            pVehicle->physics_state.worldZ,
                            12);
                    }
                    break;
                case 2:
                    if (interactionType == 6)
                    {
                        if (!pObj->currentSpeed && abs(pVehicle->currentVelocitySigned > 0))
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pVehicle->physics_state.worldX,
                                pVehicle->physics_state.worldY,
                                pVehicle->physics_state.worldZ,
                                6);
                        if (pVehicle->currentVelocitySigned > 0)
                        {
                            if (pVehicle->is_sleeping_flag == 1)
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                            else
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                        }
                    }
                    break;
                case 3:
                    if (interactionType == 6)
                    {
                        if (!pObj->currentSpeed && abs(pVehicle->currentVelocitySigned > 0))
                        {
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pVehicle->physics_state.worldX,
                                pVehicle->physics_state.worldY,
                                pVehicle->physics_state.worldZ,
                                7);
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pVehicle->physics_state.worldX,
                                pVehicle->physics_state.worldY,
                                pVehicle->physics_state.worldZ,
                                13);
                        }
                        if (pVehicle->currentVelocitySigned > 0)
                        {
                            if (pVehicle->is_sleeping_flag == 1)
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                            else
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                        }
                    }
                    break;
                case 6:
                case 7:
                case 8:
                case 24:
                case 52:
                    if (interactionType == 6)
                    {
                        if (pVehicle->model_id != 37)
                        {
                            pVehicle->transform_node.chassisVelocityOffset.x = pVehicle->transform_node.chassisVelocityOffset.x * 0.9090909090909091;
                            pVehicle->transform_node.chassisVelocityOffset.y = pVehicle->transform_node.chassisVelocityOffset.y * 0.9090909090909091;
                        }
                        if (!pObj->currentSpeed && pVehicle->currentVelocitySigned > 0)
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pVehicle->physics_state.worldX,
                                pVehicle->physics_state.worldY,
                                pVehicle->physics_state.worldZ,
                                11);
                        if (pVehicle->currentVelocitySigned > 0)
                        {
                            if (pVehicle->is_sleeping_flag == 1)
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                            else
                                Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                        }
                    }
                    break;
                case 41:
                    if (interactionType == 6 && pVehicle->currentVelocitySigned > 0)
                    {
                        if (pVehicle->is_sleeping_flag == 1)
                            Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                        else
                            Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                    }
                    break;
                case 78:
                case 79:
                case 80:
                case 81:
                case 83:
                case 95:
                case 96:
                case 97:
                case 98:
                case 99:
                case 100:
                case 101:
                    if (interactionType == 6)
                    {
                        for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
                        {
                            if (!Player_GetLastVehicleInteractionState(playerId)
                                && Player_GetLastVehiclePoolIndex(playerId) == pVehicle->vehicle_id)
                            {
                                Player_CollectMapObjectPickup(playerId, pObj->physics.worldX, pObj->physics.worldY, 0);
                                break;
                            }
                        }
                    }
                    break;
                case 84:
                    if (interactionType == 6)
                    {
                        for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
                        {
                            if (!Player_GetLastVehicleInteractionState(playerId)
                                && Player_GetLastVehiclePoolIndex(playerId) == pVehicle->vehicle_id)
                            {
                                MapObject_SetDestroyedState(pObj->physics.worldX, pObj->physics.worldY);
                                Audio_PlaySpatialWorldSFX_IfInitialized(
                                    pVehicle->physics_state.worldX,
                                    pVehicle->physics_state.worldY,
                                    pVehicle->physics_state.worldZ,
                                    11);
                                break;
                            }
                        }
                    }
                    break;
                case 89:
                    if (interactionType == 6)
                        Audio_PlaySpatialWorldSFX_IfInitialized(
                            pVehicle->physics_state.worldX,
                            pVehicle->physics_state.worldY,
                            pVehicle->physics_state.worldZ,
                            13);
                    GlobalObject_SpawnAmbientEntity(
                        pObj->physics.worldX,
                        pObj->physics.worldY,
                        pObj->physics.worldZ,
                        93,
                        pObj->physics.angle);
                    Projectile_DestroyEntity(pObj->entityId);
                    break;
                default:
                    if (interactionType == 6 && pVehicle->currentVelocitySigned > 0)
                    {
                        if (pVehicle->is_sleeping_flag == 1)
                            Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->clamped_speed_snapshot, pVehicle->physics_state.angle);
                        else
                            Object_ApplyExplosionImpulse(0, 0, pObj->entityId, pVehicle->currentVelocitySigned, pVehicle->physics_state.angle);
                    }
                    break;
                }
            }
            else
            {
                if (interactionType == 6 && !pVehicle->matrix_sync_flag_second)
                {
                    dxNow = abs((pObj->physics.worldX - pVehicle->physics_state.worldX) >> 16);
                    dyNow = abs((pObj->physics.worldY - pVehicle->physics_state.worldY) >> 16);
                    dxLast = abs((pObj->physics.worldX - pVehicle->cached_last_pos_x) >> 16);
                    dyLast = abs((pObj->physics.worldY - pVehicle->cached_last_pos_y) >> 16);
                    if (dxLast * dxLast + dyLast * dyLast < dxNow * dxNow + dyNow * dyNow)
                    {
                        Vehicle_ApplyChassisReboundDecay(&pVehicle->transform_node);
                        if (abs(pVehicle->currentVelocitySigned) > 1)
                            Audio_PlaySpatialWorldSFX_IfInitialized(
                                pVehicle->physics_state.worldX,
                                pVehicle->physics_state.worldY,
                                pVehicle->physics_state.worldZ,
                                9);
                    }
                }
            }
            break;
        case SPATIAL_TYPE_VEHICLE:
            if (interactionType == 6)
            {
                Vehicle_ResolveVehicleCollision(g_CollisionHitBuffer[i].pEntityStruct.pVehicle, pVehicle);
                Vehicle_ApplyCollisionImpulse(pVehicle, g_CollisionHitBuffer[i].pEntityStruct.pVehicle);
            }
            break;
        case SPATIAL_TYPE_TRAIN_CARRIAGE:
            if (interactionType == 6)
                Vehicle_ApplyChassisReboundDecay(&pVehicle->transform_node);
            break;
        }
    }
}

//----- (0043A030) --------------------------------------------------------
//__declspec(naked) void Vehicle_HandleCollisionImpact(unsigned char collisionPhase, void* param_2)
//{
//    __asm {
//        sub     esp, 4
//        xor eax, eax
//        mov     g_Collision_ContactX, eax
//        mov     g_Collision_ContactY, eax
//        push    ebx
//        push    esi
//        mov     bl, [esp + 0x10]; collisionPhase(ESP shifted by 0x0C here)
//        push    edi
//        movsx   ecx, bl
//        push    ebp; ESP shifted by 0x14 total here
//        cmp     ecx, 6
//        jnz     loc_43A303
//
//        mov     esi, [esp + 0x1C]; Explicit offset to param_2(0x14 shift + 0x08 arg offset)
//        cmp     word ptr[esi + 4], 1
//        jnz     loc_43A07D
//
//        mov     al, [esi + 0x13D]
//        cmp     al, 2
//        jnz     loc_43A070
//
//        push    esi
//        call    Vehicle_SyncCollisionMatrixX
//        jmp     loc_43A07A
//
//        loc_43A070 :
//        cmp     al, 3
//            jnz     loc_43A07D
//            push    esi
//            call    Vehicle_SyncCollisionMatrixY
//
//            loc_43A07A :
//        add     esp, 4
//
//            loc_43A07D :
//            push    esi
//            lea     eax, [esi + 0x1CE]
//            push    ebx
//            push    eax
//            call    Collision_GatherDynamicIntersections
//            add     esp, 0x0C
//            cmp     ax, 0xFFFF
//            jz      loc_43A2F3
//
//            mov     cl, [esi + 0x13D]
//            test    cl, cl
//            jnz     loc_43A274
//
//            movsx   eax, word ptr[esi + 0x1C]
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            cmp     eax, 0x0A
//            jle     loc_43A0EF
//
//            cmp     g_BypassHeadingInterpolation, 6
//            jnz     loc_43A0EF
//
//            call    Math_GetRandomShort
//            mov     cx, 0x64
//            cwd
//            idiv    cx
//            cmp     dx, 0x32
//            jle     loc_43A0EF
//
//            mov     eax, [esi + 0x244]
//            mov     ecx, [esi + 0x240]
//            push    eax
//            mov     edx, [esi + 0x23C]
//            push    ecx
//            push    edx
//            call    Audio_ProcessAmbientWorldSound
//            add     esp, 0x0C
//
//            loc_43A0EF:
//        push    esi
//            push    ebx
//            call    Collision_ResolveHitBuffer
//            add     esp, 8
//            cmp     g_BypassHeadingInterpolation, 8
//            jz      loc_43A111
//            cmp     g_BypassHeadingInterpolation, 6
//            jnz     loc_43A303
//
//            loc_43A111 :
//        cmp     word ptr[esi + 0x22], 0x25
//            jnz     loc_43A188
//            cmp     g_BypassHeadingInterpolation, 6
//            jnz     loc_43A188
//            xor di, di
//            xor ebp, ebp
//            cmp     g_CollisionHitCount, bp
//            jle     loc_43A303
//            mov     ebx, 1
//
//            loc_43A139:
//        movsx   eax, di
//            lea     eax, [eax + eax * 2]
//            shl     eax, 2
//            mov     cl, byte ptr[g_CollisionHitBuffer + eax]
//            cmp     cl, 6
//            jnz     loc_43A175
//
//            mov     eax, dword ptr[g_CollisionHitBuffer + eax + 4]
//            cmp     word ptr[eax + 0x22], 0x25
//            jnz     loc_43A175
//
//            push    esi
//            call    Vehicle_BacktrackCollisionContact
//            add     esp, 4
//            mov[esi + 0x138], bl
//            mov[esi + 0x17C], ebp
//            mov[esi + 0x13D], bl
//
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A175 :
//        inc     di
//            cmp     g_CollisionHitCount, di
//            jg      loc_43A139
//
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A188 :
//        push    esi
//            call    Vehicle_BacktrackCollisionContact
//            add     esp, 4
//            cmp     word ptr[esi + 4], 3
//            jz      loc_43A1E9
//
//            mov     eax, [esi + 0x1A4]
//            cmp     eax, 0x41700000
//            jge     loc_43A1C9
//
//            fld     dword ptr[esi + 0x190]
//            fmul    flt_4B9894
//            fstp    dword ptr[esi + 0x190]
//            fld     dword ptr[esi + 0x194]
//            fmul    flt_4B9894
//            fstp    dword ptr[esi + 0x194]
//
//            loc_43A1C9:
//        mov     byte ptr[esi + 0x138], 1
//            mov     dword ptr[esi + 0x17C], 0
//            mov     byte ptr[esi + 0x13D], 1
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A1E9 :
//        mov     cx, [esi + 0x1C]
//            test    cx, cx
//            jle     loc_43A303
//
//            dec     cx
//            mov[esi + 0x1C], cx
//            mov     ax, [esi + 0x8C]
//            cmp     ax, cx
//            jge     loc_43A20C
//            mov[esi + 0x1C], ax
//
//            loc_43A20C :
//        movsx   eax, word ptr[esi + 0x8C]
//            mov[esp + 0x10], eax; var_4
//            fild    dword ptr[esp + 0x10]
//            fcomp   dword ptr[esi + 0x190]
//            fnstsw  ax
//            test    ah, 1
//            jz      loc_43A23A
//
//            fld     dword ptr[esi + 0x190]
//            fmul    flt_4B9894
//            fstp    dword ptr[esi + 0x190]
//
//            loc_43A23A:
//        movsx   eax, word ptr[esi + 0x8C]
//            mov[esp + 0x10], eax; var_4
//            fild    dword ptr[esp + 0x10]
//            fcomp   dword ptr[esi + 0x194]
//            fnstsw  ax
//            test    ah, 1
//            jz      loc_43A303
//
//            fld     dword ptr[esi + 0x194]
//            fmul    flt_4B9894
//            pop     ebp
//            pop     edi
//            fstp    dword ptr[esi + 0x194]
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A274 :
//        cmp     ax, 0xFFFF
//            jz      loc_43A2F3
//            cmp     g_BypassHeadingInterpolation, 8
//            jz      loc_43A28E
//            cmp     g_BypassHeadingInterpolation, 6
//            jnz     loc_43A2F3
//
//            loc_43A28E :
//        cmp     g_BypassHeadingInterpolation, 6
//            jnz     loc_43A29F
//            cmp     word ptr[esi + 0x22], 0x25
//            jz      loc_43A303
//
//            loc_43A29F :
//        push    esi
//            call    Vehicle_SyncTransformAndMatrix
//            movsx   eax, byte ptr[esi + 0x13D]
//            add     esp, 4
//            cmp     eax, 1
//            jz      loc_43A2C6
//            cmp     eax, 2
//            jz      loc_43A2D5
//            cmp     eax, 3
//            jz      loc_43A2E4
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A2C6 :
//        mov     byte ptr[esi + 0x13D], 2
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A2D5 :
//        mov     byte ptr[esi + 0x13D], 3
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A2E4 :
//        mov     byte ptr[esi + 0x13D], 1
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_43A2F3 :
//        mov     byte ptr[esi + 0x13D], 0
//            mov     word ptr[esi + 0x0B3], 0xFFFF
//
//            loc_43A303 :
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//    }
//}
void Vehicle_HandleCollisionImpact(int8_t collisionPhase, VehicleEntityMaster* param_2)
{
    int16_t hitResult;
    int16_t i;
    VehicleEntityMaster* pVehicle = param_2;

    g_Collision_ContactX = 0.0f;
    g_Collision_ContactY = 0.0f;
    switch (collisionPhase)
    {
    case 6:
        if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
        {
            if (pVehicle->matrix_sync_flag_second == 2)
                Vehicle_SyncCollisionMatrixX(pVehicle);
            else if (pVehicle->matrix_sync_flag_second == 3)
                Vehicle_SyncCollisionMatrixY(pVehicle);
        }
        hitResult = Collision_GatherDynamicIntersections(&pVehicle->collision_snapshot, collisionPhase, pVehicle);
        if (hitResult != -1 && !pVehicle->matrix_sync_flag_second)
        {
            {
                if (abs(pVehicle->currentVelocitySigned) > 10
                    && g_BypassHeadingInterpolation == 6
                    && Math_GetRandomShort() % 100 > 50)
                {
                    Audio_ProcessAmbientWorldSound(
                        pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY,
                        pVehicle->physics_state.worldZ);
                }
                Collision_ResolveHitBuffer(collisionPhase, pVehicle);
                if (g_BypassHeadingInterpolation != 8 && g_BypassHeadingInterpolation != 6)
                    return;
                if (pVehicle->model_id == 37 && g_BypassHeadingInterpolation == 6)
                {
                    for (i = 0; g_CollisionHitCount > i; i++)
                    {
                        if (g_CollisionHitBuffer[i].entityType == SPATIAL_TYPE_VEHICLE
                            && g_CollisionHitBuffer[i].pEntityStruct.pVehicle->model_id == 37)
                        {
                            Vehicle_BacktrackCollisionContact(pVehicle);
                            pVehicle->is_sleeping_flag = 1;
                            pVehicle->residual_impulse_magnitude = 0.0f;
                            pVehicle->matrix_sync_flag_second = 1;
                        }
                    }
                    return;
                }
                Vehicle_BacktrackCollisionContact(pVehicle);
                if (pVehicle->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
                {
                    if (pVehicle->transform_node.mass < 15.0f)
                    {
                        pVehicle->transform_node.chassisVelocityOffset.x = pVehicle->transform_node.chassisVelocityOffset.x * 0.5f;
                        pVehicle->transform_node.chassisVelocityOffset.y = pVehicle->transform_node.chassisVelocityOffset.y * 0.5f;
                    }
                    pVehicle->is_sleeping_flag = 1;
                    pVehicle->residual_impulse_magnitude = 0.0f;
                    pVehicle->matrix_sync_flag_second = 1;
                    return;
                }
                if (pVehicle->currentVelocitySigned > 0)
                {
                    pVehicle->currentVelocitySigned--;
                    if (pVehicle->chassis_half_length < pVehicle->currentVelocitySigned)
                        pVehicle->currentVelocitySigned = pVehicle->chassis_half_length;
                    if (pVehicle->chassis_half_length < pVehicle->transform_node.chassisVelocityOffset.x)
                        pVehicle->transform_node.chassisVelocityOffset.x = pVehicle->transform_node.chassisVelocityOffset.x * 0.5f;
                    if (pVehicle->chassis_half_length < pVehicle->transform_node.chassisVelocityOffset.y)
                        pVehicle->transform_node.chassisVelocityOffset.y = pVehicle->transform_node.chassisVelocityOffset.y * 0.5f;
                }
                return;
            }
        }
        else if (hitResult != -1 && (g_BypassHeadingInterpolation == 8 || g_BypassHeadingInterpolation == 6))
        {
            {
                if (g_BypassHeadingInterpolation == 6 && pVehicle->model_id == 37)
                    return;
                Vehicle_SyncTransformAndMatrix(pVehicle);
                switch ((int8_t)pVehicle->matrix_sync_flag_second)
                {
                case 1:
                    pVehicle->matrix_sync_flag_second = 2;
                    break;
                case 2:
                    pVehicle->matrix_sync_flag_second = 3;
                    break;
                case 3:
                    pVehicle->matrix_sync_flag_second = 1;
                    break;
                }
                return;
            }
        }
        else
        {
            pVehicle->matrix_sync_flag_second = 0;
            pVehicle->sim_table_index = -1;
            return;
        }
        pVehicle->matrix_sync_flag_second = 0;
        pVehicle->sim_table_index = -1;
        break;
    }
}

//----- (0043A310) --------------------------------------------------------
int16_t Collision_QueryBroadPhaseGrid3x3(int32_t worldX, int32_t worldY, CollisionFootprint3D* param_3)
{
    int16_t cell;
    entity_pool_slot* pSlot;
    int16_t result;
    int16_t rowBase;
    int16_t i;
    int16_t canCollide;

    result = -1;
    rowBase = worldY >> 16;
    /* Clear the low seven bits only, which retail does as a byte operation. */
    rowBase &= ~0x7F;
    cell = rowBase + (worldX >> 23);
    i = 0;
    do
    {
        cell += g_GridNeighborDeltaStream[i];
        if (cell > 0 && cell < 0x4000)
        {
            g_CollisionQueryFlag = 0;
            pSlot = g_WorldGridMap[cell];
            do
            {
                if (!pSlot)
                    break;
                switch (pSlot->object_type)
                {
                case SPATIAL_TYPE_PED:
                case SPATIAL_TYPE_OBJECT:
                case SPATIAL_TYPE_VEHICLE:
                case SPATIAL_TYPE_TRAIN_BOGIE:
                case SPATIAL_TYPE_TRAIN_CARRIAGE:
                    canCollide = 1;
                    break;
                default:
                    canCollide = 0;
                    break;
                }
                if (canCollide == 1)
                    result = Collision_TestNarrowPhase(pSlot->object_type, pSlot->pGameObject.pRaw, param_3);
                pSlot = pSlot->pPrevEntity;
            } while (pSlot && result == -1);
            if (result == 1)
                break;
        }
        i++;
    } while (i < 9);
    return result;
}

//----- (0043A400) --------------------------------------------------------
void Vehicle_ApplyCollisionDeformation(VehicleEntityMaster* pVehicle, int16_t impactSector)
{
    if (abs(pVehicle->currentVelocitySigned > 1))
    {
        switch (impactSector)
        {
        case 0:
            RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 3u);
            break;
        case 1:
            RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 0);
            break;
        case 2:
            RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 2u);
            break;
        case 3:
            RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 4u);
            break;
        case 4:
        case 10:
            switch (g_PackedCollisionEdgeKey)
            {
            case 1:
            case 16:
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 3u);
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 0);
                break;
            case 2:
            case 32:
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 4u);
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 3u);
                break;
            case 19:
            case 49:
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 2u);
                break;
            case 35:
            case 50:
                RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 5u);
                break;
            default:
                return;
            }
            break;
        default:
            return;
        }
    }
}

//----- (0043A590) --------------------------------------------------------
void Vehicle_ResolveCollisionImpulse(int8_t collisionPhase, VehicleEntityMaster* pVehicle)
{
    int16_t sector;
    CollisionFootprint3D* pFp;
    int16_t cornerA;
    int16_t cornerB;
    int16_t i;
    int16_t divisor;
    float energy;
    Vector2D offset;
    Vector2D mag;
    float speed;

    g_Collision_ContactX = 0.0f;
    g_Collision_ContactY = 0.0f;
    switch (collisionPhase)
    {
    case 6:
        if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
        {
            if (pVehicle->matrix_sync_flag == 2)
                Vehicle_SyncCollisionMatrixX(pVehicle);
            else if (pVehicle->matrix_sync_flag == 3)
                Vehicle_SyncCollisionMatrixY(pVehicle);
        }
        pFp = &pVehicle->collision_snapshot;
        if (pVehicle->car_vtype == V_MOTORCYCLE)
            sector = Collision_QueryAllFootprintObstaclesInline(pFp, 1);
        else
            sector = Collision_QueryAllFootprintObstaclesInline(pFp, 0);
        if (sector != -1 && !pVehicle->matrix_sync_flag)
        {
            pVehicle->is_sleeping_flag = 1;
            pVehicle->currentVelocitySigned = 0;
            pVehicle->residual_impulse_magnitude = 0.0f;
            if (IS_FLOAT_NONZERO(g_Collision_ContactX) && IS_FLOAT_NONZERO(g_Collision_ContactY))
            {
                pVehicle->impulse_offset_x = g_Collision_ContactX;
                pVehicle->impulse_offset_y = g_Collision_ContactY;
            }
            else
            {
                pVehicle->impulse_offset_x = (float)(pVehicle->physics_state.worldX >> 16);
                pVehicle->impulse_offset_y = (float)(pVehicle->physics_state.worldY >> 16);
            }
            Vehicle_BacktrackCollisionContact(pVehicle);
            if ((pVehicle->visualHeadingAngle + 8) % 256 >= 16 && sector != 4)
            {
                if (sector != 10)
                {
                    offset.x = (float)(pFp->corner_x[sector] >> 16);
                    offset.y = (float)(pFp->corner_y[sector] >> 16);
                    mag.x = 0.0f;
                    mag.y = 0.0f;
                    switch (sector + ((pVehicle->visualHeadingAngle >> 8) << 4))
                    {
                    case 0:
                    case 17:
                    case 35:
                    case 50:
                        speed = pVehicle->transform_node.chassisVelocityOffset.x > pVehicle->transform_node.chassisVelocityOffset.y
                            ? pVehicle->transform_node.chassisVelocityOffset.x : pVehicle->transform_node.chassisVelocityOffset.y;
                        mag.x = -(fabs(speed) + fabs(pVehicle->residual_impulse_magnitude));
                        Vehicle_ReflectVelocityX(&pVehicle->transform_node);
                        break;
                    case 1:
                    case 19:
                    case 34:
                    case 48:
                        speed = pVehicle->transform_node.chassisVelocityOffset.x > pVehicle->transform_node.chassisVelocityOffset.y
                            ? pVehicle->transform_node.chassisVelocityOffset.x : pVehicle->transform_node.chassisVelocityOffset.y;
                        mag.y = -(fabs(speed) + fabs(pVehicle->residual_impulse_magnitude));
                        Vehicle_ReflectVelocityY(&pVehicle->transform_node);
                        break;
                    case 2:
                    case 16:
                    case 33:
                    case 51:
                        speed = pVehicle->transform_node.chassisVelocityOffset.x > pVehicle->transform_node.chassisVelocityOffset.y
                            ? pVehicle->transform_node.chassisVelocityOffset.x : pVehicle->transform_node.chassisVelocityOffset.y;
                        mag.y = fabs(speed) + fabs(pVehicle->residual_impulse_magnitude);
                        Vehicle_ReflectVelocityY(&pVehicle->transform_node);
                        break;
                    case 3:
                    case 18:
                    case 32:
                    case 49:
                        speed = pVehicle->transform_node.chassisVelocityOffset.x > pVehicle->transform_node.chassisVelocityOffset.y
                            ? pVehicle->transform_node.chassisVelocityOffset.x : pVehicle->transform_node.chassisVelocityOffset.y;
                        mag.x = fabs(speed) + fabs(pVehicle->residual_impulse_magnitude);
                        Vehicle_ReflectVelocityX(&pVehicle->transform_node);
                        break;
                    }
                    pVehicle->impulse_offset_x = offset.x;
                    pVehicle->impulse_offset_y = offset.y;
                    pVehicle->impulse_magnitude_x = mag.x;
                    pVehicle->impulse_magnitude_y = mag.y;
                    if (!pVehicle->external_impulse_state)
                        pVehicle->external_impulse_state = 2;
                    goto apply_damage;
                }
            }
            else if (sector != 10)
            {
                cornerA = -1;
                cornerB = -1;
                if (g_BypassHeadingInterpolation == 2)
                {
                    for (i = 0; i < 4; i++)
                    {
                        if ((g_WorldGridTileMapArray[(pVehicle->collision_snapshot.corner_z[i] - 1) >> 22][pVehicle->collision_snapshot.corner_y[i] >> 22][pVehicle->collision_snapshot.corner_x[i] >> 22] & 0x70) == 0x50)
                        {
                            if (cornerA == -1)
                                cornerA = i;
                            else
                                cornerB = i;
                        }
                    }
                }
                else if (g_BypassHeadingInterpolation == 3)
                {
                    for (i = 0; i < 4; i++)
                    {
                        if (g_WorldGridTileMapArray[(pVehicle->collision_snapshot.corner_z[i] - 1) >> 22][pVehicle->collision_snapshot.corner_y[i] >> 22][pVehicle->collision_snapshot.corner_x[i] >> 22] & 0x80)
                        {
                            if (cornerA == -1)
                                cornerA = i;
                            else
                                cornerB = i;
                        }
                    }
                }
                if (cornerA == -1 || cornerB == -1)
                {
                    Vehicle_ApplyChassisReboundDecay(&pVehicle->transform_node);
                    goto apply_damage;
                }
                g_Collision_ContactX = (float)(((pVehicle->collision_snapshot.corner_x[cornerB] >> 16) + (pVehicle->collision_snapshot.corner_x[cornerA] >> 16)) >> 1);
                g_Collision_ContactY = (float)(((pVehicle->collision_snapshot.corner_y[cornerB] >> 16) + (pVehicle->collision_snapshot.corner_y[cornerA] >> 16)) >> 1);
                g_PackedCollisionEdgeKey = (cornerA << 4) + cornerB;
            }
            divisor = 2;
            energy = fabs(pVehicle->residual_impulse_magnitude) + abs(pVehicle->currentVelocitySigned);
            if (energy < 3.0f)
                divisor = 8;
            else if (energy < 10.0f)
                divisor = 4;
            g_ScratchCollisionImpulseX = (pVehicle->transform_node.output.x - pVehicle->impulse_offset_x) / divisor;
            g_ScratchCollisionImpulseY = (pVehicle->transform_node.output.y - pVehicle->impulse_offset_y) / divisor;
            pVehicle->impulse_magnitude_x = g_ScratchCollisionImpulseX;
            pVehicle->impulse_magnitude_y = g_ScratchCollisionImpulseY;
            if (!pVehicle->external_impulse_state)
                pVehicle->external_impulse_state = 2;
        apply_damage:
            pVehicle->matrix_sync_flag = 1;
            Vehicle_ApplyCollisionDeformation(pVehicle, sector);
            if (abs(pVehicle->clamped_speed_snapshot) > 1)
                Audio_PlaySpatialWorldSFX_IfInitialized(
                    pVehicle->physics_state.worldX,
                    pVehicle->physics_state.worldY,
                    pVehicle->physics_state.worldZ,
                    9);
            if (pVehicle->car_vtype == V_MOTORCYCLE
                && pVehicle->status != VEHICLE_STATUS_WRECKED_SLIDING
                && pVehicle->currentVelocitySigned > 12)
            {
                Vehicle_ExitDriver(pVehicle);
                pVehicle->status = VEHICLE_STATUS_WRECKED_SLIDING;
                Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, pVehicle->sprite_number + 7);
                pVehicle->motorcycle_drift_offset = 0;
            }
            return;
        }
        else if (sector != -1)
        {
            Vehicle_SyncTransformAndMatrix(pVehicle);
            switch ((int8_t)pVehicle->matrix_sync_flag)
            {
            case 1:
                pVehicle->matrix_sync_flag = 2;
                break;
            case 2:
                pVehicle->matrix_sync_flag = 3;
                break;
            case 3:
                pVehicle->matrix_sync_flag = 1;
                break;
            }
        }
        if (sector == 10)
        {
            divisor = 2;
            energy = fabs(pVehicle->residual_impulse_magnitude) + abs(pVehicle->currentVelocitySigned);
            if (energy < 3.0f)
                divisor = 8;
            else if (energy < 10.0f)
                divisor = 4;
            g_ScratchCollisionImpulseX = (pVehicle->transform_node.output.x - pVehicle->impulse_offset_x) / divisor;
            g_ScratchCollisionImpulseY = (pVehicle->transform_node.output.y - pVehicle->impulse_offset_y) / divisor;
            pVehicle->impulse_magnitude_x = g_ScratchCollisionImpulseX;
            pVehicle->impulse_magnitude_y = g_ScratchCollisionImpulseY;
            if (!pVehicle->external_impulse_state)
                pVehicle->external_impulse_state = 2;
        }
        else if (sector == -1)
        {
            if (pVehicle->matrix_sync_flag)
                Vehicle_AccumulateDamage(pVehicle, pVehicle->currentVelocitySigned >> 2);
            pVehicle->matrix_sync_flag = 0;
        }
        break;
    }
}
// 43AAF2: variable 'v30' is possibly undefined
// 43AC8B: variable 'v34' is possibly undefined

#ifdef __cplusplus
extern "C" {
#endif
    void _ftol(void);
#ifdef __cplusplus
}
#endif

//----- (0043ADC0) --------------------------------------------------------
double Vehicle_CalculateCollisionDamageMagnitude(VehicleEntityMaster* a1, VehicleEntityMaster* a2)
{
    int16_t impactX;

    impactX = fabs(((a1->currentVelocitySigned * g_SineTable[a1->physics_state.angle + 256]) >> 16) * a1->transform_node.mass
        - ((a2->currentVelocitySigned * g_SineTable[a2->physics_state.angle + 256]) >> 16) * a2->transform_node.mass);
    return (int16_t)(fabs(((a1->currentVelocitySigned * g_SineTable[a1->physics_state.angle]) >> 16) * a1->transform_node.mass
        - ((a2->currentVelocitySigned * g_SineTable[a2->physics_state.angle]) >> 16) * a2->transform_node.mass) + impactX) >> 2;
}

//----- (0043AEA0) --------------------------------------------------------
void Vehicle_ResolveVehicleCollision(VehicleEntityMaster* param_1, VehicleEntityMaster* param_2)
{
    VehicleEntityMaster* pSwap;
    int16_t speed;
    int16_t halfSpeed;
    int32_t velocity;
    int32_t pointX;
    int32_t pointY;
    int16_t angleA;
    int16_t angleB;
    double damage;
    double share;

    if (param_2->airborne_frame_counter || param_1->airborne_frame_counter)
    {
        Vehicle_SetDamage(param_2, 100);
        Vehicle_SetDamage(param_1, 100);
        return;
    }
    if (param_1->currentVelocitySigned > param_2->currentVelocitySigned)
        Vehicle_PlaySmashSfx(param_1);
    else
        Vehicle_PlaySmashSfx(param_2);
    velocity = param_2->currentVelocitySigned;
    speed = abs(velocity);
    halfSpeed = speed >> 1;
    pointX = param_2->physics_state.worldX - velocity * g_SineTable[param_2->front_wheel_angle];
    pointY = param_2->physics_state.worldY - velocity * g_SineTable[param_2->front_wheel_angle + 256];
    angleA = Math_Atan2_FixedPoint(param_1->physics_state.worldY - pointY, param_1->physics_state.worldX - pointX);
    angleB = Math_Atan2_FixedPoint(pointY - param_1->physics_state.worldY, pointX - param_1->physics_state.worldX);
    param_2->relative_impact_angle = (angleA - param_2->physics_state.angle) & 0x3FF;
    param_1->relative_impact_angle = (angleB - param_1->physics_state.angle) & 0x3FF;
    if ((param_1->currentVelocitySigned
            && abs(param_2->currentVelocitySigned) - param_2->wheelbase_total_length < abs(param_1->currentVelocitySigned) - param_1->wheelbase_total_length
            && param_1->car_vtype != V_MOTORCYCLE
            && param_2->car_vtype != V_FRONT_OF_JUGGERNAUT)
        || (param_1->car_vtype == V_FRONT_OF_JUGGERNAUT && param_2->car_vtype != V_FRONT_OF_JUGGERNAUT))
    {
        pSwap = param_2;
        param_2 = param_1;
        param_1 = pSwap;
    }
    if (param_2->car_vtype == V_MOTORCYCLE && speed > 6 && param_2->status != VEHICLE_STATUS_WRECKED_SLIDING)
    {
        if (speed > 12)
        {
            Vehicle_ExitDriver(param_2);
            param_2->status = VEHICLE_STATUS_WRECKED_SLIDING;
            Traffic_SetSpriteIdAndInfo(&param_2->physics_state, param_2->sprite_number + 7);
            param_2->motorcycle_drift_offset = 0;
            param_2->current_applied_force = -g_pCarInfoTableTrack[g_ModelToCarInfoLookup[param_2->model_id]]->braking;
        }
        Vehicle_AccumulateDamage(param_2, 1);
    }
    if (param_1->car_vtype == V_MOTORCYCLE && speed > 6 && param_1->status != VEHICLE_STATUS_WRECKED_SLIDING)
    {
        if (speed > 12)
        {
            Vehicle_ExitDriver(param_1);
            param_1->status = VEHICLE_STATUS_WRECKED_SLIDING;
            Traffic_SetSpriteIdAndInfo(&param_1->physics_state, param_1->sprite_number + 7);
            param_1->motorcycle_drift_offset = 0;
            param_1->current_applied_force = -g_pCarInfoTableTrack[g_ModelToCarInfoLookup[param_1->model_id]]->braking;
        }
        Vehicle_AccumulateDamage(param_1, 1);
    }
    Vehicle_UpdateAIStateHandshake(param_1);
    if (param_2->car_vtype == V_MOTORCYCLE && speed <= 6)
        param_2->currentVelocitySigned = 0;
    if (param_1->car_vtype == V_MOTORCYCLE && speed <= 6)
        param_1->currentVelocitySigned = 0;
    param_2->sim_table_index = param_1->vehicle_id;
    speed = abs(param_2->skid_friction_coefficient);
    if (!speed)
        speed = abs(param_2->currentVelocitySigned);
    param_1->skid_friction_coefficient = speed;
    if (param_1->driverAIClass == VEHICLE_CONTROL_PARKED || param_2->driverAIClass == VEHICLE_CONTROL_PARKED)
    {
        damage = Vehicle_CalculateCollisionDamageMagnitude(param_2, param_1);
        if (damage >= 1.0)
        {
            if (param_2->model_id != 37)
            {
                share = damage / (param_2->transform_node.mass * 2.0f);
                if (param_1->model_id == 37)
                {
                    if (share <= 10.0)
                        share = 10.0;
                }
                else if (share <= 0.0)
                {
                    share = 1.0;
                }
                Vehicle_AccumulateDamage(param_2, (int16_t)share);
                if (param_2->damagePercent == 100)
                    param_2->attacking_player_id = Player_FindWithPedHandle(param_1->currentDriverEntityHandle);
            }
            if (param_1->model_id != 37)
            {
                share = damage / (param_1->transform_node.mass * 2.0f);
                if (param_2->model_id == 37)
                {
                    if (share <= 10.0)
                        share = 10.0;
                }
                else if (share <= 0.0)
                {
                    share = 1.0;
                }
                Vehicle_AccumulateDamage(param_1, (int16_t)share);
                if (param_1->damagePercent == 100)
                    param_1->attacking_player_id = Player_FindWithPedHandle(param_2->currentDriverEntityHandle);
            }
        }
    }
    if (param_2->driverAIClass == VEHICLE_CONTROL_DIRECT)
        param_2->is_emergency_braking = 1;
    if (param_1->driverAIClass == VEHICLE_CONTROL_DIRECT)
        param_1->is_emergency_braking = 1;
    if (param_1->scriptObjectType > 0)
        Mission_ResolveTargetObjectiveCollision(param_1->vehicle_id, param_2->vehicle_id);
    else if (param_2->scriptObjectType > 0)
        Mission_ResolveTargetObjectiveCollision(param_2->vehicle_id, param_1->vehicle_id);
    if (param_2->driverAIClass == VEHICLE_CONTROL_PARKED)
        Radio_DispatchScannerEvent(0, param_2->vehicle_id, 2,
            param_1->physics_state.worldX, param_1->physics_state.worldY, param_1->physics_state.worldZ);
    if (param_1->driverAIClass == VEHICLE_CONTROL_PARKED)
        Radio_DispatchScannerEvent(0, param_1->vehicle_id, 2,
            param_2->physics_state.worldX, param_2->physics_state.worldY, param_2->physics_state.worldZ);

    if (param_2->damagePercent < 100)
    {
        if (param_2->relative_impact_angle > 896)
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 0);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
        else if (param_2->relative_impact_angle > 640)
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 5);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
        else if (param_2->relative_impact_angle > 512)
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 4);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
        else if (param_2->relative_impact_angle > 384)
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 1);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
        else if (param_2->relative_impact_angle > 128)
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 2);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
        else
        {
            if (halfSpeed > 6 && param_2->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_2->physics_state, 3);
            if (param_2->driverAIClass != VEHICLE_CONTROL_PARKED || param_2->currentVelocitySigned < 0 || param_2->currentVelocitySigned > 12)
                param_2->currentVelocitySigned >>= 1;
        }
    }

    if (param_1->relative_impact_angle > 896)
    {
        if (param_1->damagePercent < 100 && halfSpeed > 6 && param_1->model_id != 47)
            RenderState_SetTextureFlagValidated(&param_1->physics_state, 0);
        if (param_1->currentVelocitySigned < 1)
            param_1->currentVelocitySigned = 4;
    }
    else if (param_1->relative_impact_angle > 640)
    {
        if (param_1->damagePercent < 100 && halfSpeed > 6 && param_1->model_id != 47)
            RenderState_SetTextureFlagValidated(&param_1->physics_state, 5);
        if (param_1->currentVelocitySigned < 1)
            param_1->currentVelocitySigned = 4;
    }
    else if (param_1->relative_impact_angle > 512)
    {
        if (param_1->damagePercent < 100 && halfSpeed > 6)
        {
            if (param_1->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_1->physics_state, 4);
            if (param_1->currentVelocitySigned < 1)
                param_1->currentVelocitySigned = 4;
        }
    }
    else if (param_1->relative_impact_angle > 384)
    {
        if (param_1->damagePercent < 100 && halfSpeed > 6)
        {
            if (param_1->model_id != 47)
                RenderState_SetTextureFlagValidated(&param_1->physics_state, 1);
            if (param_1->currentVelocitySigned < 1)
                param_1->currentVelocitySigned = 4;
        }
    }
    else if (param_1->relative_impact_angle > 128)
    {
        if (param_1->damagePercent < 100 && halfSpeed > 6 && param_1->model_id != 47)
            RenderState_SetTextureFlagValidated(&param_1->physics_state, 2);
        if (param_1->currentVelocitySigned < 1)
            param_1->currentVelocitySigned = 4;
    }
    else if (param_1->damagePercent < 100 && halfSpeed > 6)
    {
        if (param_1->model_id != 47)
            RenderState_SetTextureFlagValidated(&param_1->physics_state, 3);
        if (param_1->currentVelocitySigned < 1)
            param_1->currentVelocitySigned = 4;
    }
}
// 43B169: variable 'v11' is possibly undefined

//----- (0043B6C0) --------------------------------------------------------
void Vehicle_CalculateSuspensionTorque(VehicleEntityMaster* param_1)
{
    CollisionFootprint3D* pFp;
    int32_t minZ;
    int16_t layer;
    int16_t corner;
    int16_t pushStrength;
    int16_t tileX;
    int16_t tileY;
    Vector2D forceWorld;
    Vector2D push;

    pFp = &param_1->collision_snapshot;
    minZ = Fixed_Min(Fixed_Min(pFp->corner_z[0], pFp->corner_z[1]), Fixed_Min(pFp->corner_z[2], pFp->corner_z[3]));
    corner = 0;
    layer = (minZ - 1) >> 22;
    pushStrength = param_1->currentVelocitySigned ? 1 : 2;
    do
    {
        if (pFp->corner_z[corner] == minZ)
        {
            tileX = pFp->corner_x[corner] >> 22;
            tileY = pFp->corner_y[corner] >> 22;
            if (g_WorldGridTileMapArray[layer][tileY][tileX])
            {
                forceWorld.x = (float)(pFp->corner_x[corner] >> 16);
                forceWorld.y = (float)(pFp->corner_y[corner] >> 16);
                if (tileX > 0 && !g_WorldGridTileMapArray[layer][tileY][tileX - 1] && param_1->cached_last_pos_x >> 22 < tileX)
                {
                    push.x = (float)-pushStrength;
                    push.y = 0.0f;
                    Transform_ApplyAngularForceVector(&param_1->transform_node, 0, forceWorld, push);
                }
                else if (tileX < 255 && !g_WorldGridTileMapArray[layer][tileY][tileX + 1] && param_1->cached_last_pos_x >> 22 > tileX)
                {
                    push.x = (float)pushStrength;
                    push.y = 0.0f;
                    Transform_ApplyAngularForceVector(&param_1->transform_node, 0, forceWorld, push);
                }
                if (tileY > 0 && !g_WorldGridTileMapArray[layer][tileY - 1][tileX] && param_1->cached_last_pos_y >> 22 < tileY)
                {
                    push.x = 0.0f;
                    push.y = (float)-pushStrength;
                    Transform_ApplyAngularForceVector(&param_1->transform_node, 0, forceWorld, push);
                }
                else if (tileY < 255 && !g_WorldGridTileMapArray[layer][tileY + 1][tileX] && param_1->cached_last_pos_y >> 22 > tileY)
                {
                    push.x = 0.0f;
                    push.y = (float)pushStrength;
                    Transform_ApplyAngularForceVector(&param_1->transform_node, 0, forceWorld, push);
                }
            }
        }
        corner++;
    } while (corner < 4);
}

static __inline int32_t Footprint_GetSolidCorner(CollisionFootprint3D* pFp, int32_t corner)
{
    return (g_WorldGridTileMapArray[(pFp->corner_z[corner] - 1) >> 22][pFp->corner_y[corner] >> 22][pFp->corner_x[corner] >> 22] & 0x80) ? corner : -1;
}

//----- (0043B8E0) --------------------------------------------------------
//__declspec(naked) void Vehicle_UpdateGroundAlignment(VehicleEntityMaster* param_1)
//{
//    __asm {
//        sub     esp, 4
//        push    ebx
//        push    esi
//        push    edi
//        push    ebp
//        mov     edi, [esp + 0x18] // param_1 (0x14 stack shift + 0x04 offset)
//        lea     esi, [edi + 0x1CE]
//        mov     eax, [edi + 0x21A]
//        sub     eax, 0x200000
//        mov     ecx, [edi + 0x216]
//        push    eax
//        mov     edx, [edi + 0x212]
//        push    ecx
//        push    edx
//        call    Map_GetTerrainHeightAt
//        mov[edi + 0x21A], eax
//        add     esp, 0x0C
//        mov     ebp, eax
//        mov     ecx, [esi + 0x14]
//        sar     ecx, 0x16
//        mov     eax, [esi + 0x28]
//        shl     ecx, 8
//        dec     eax
//        and eax, 0xFFC0003F
//        sar     eax, 6
//        add     ecx, eax
//        mov     eax, [esi]
//        sar     eax, 0x16
//        mov     dl, byte ptr[g_WorldGridTileMapArray + ecx + eax]
//        test    dl, 0x80
//        jz      loc_43B94B
//        xor bx, bx
//        jmp     loc_43B9E6
//
//        loc_43B94B :
//        mov     ecx, [esi + 0x18]
//            mov     eax, [esi + 4]
//            sar     ecx, 0x16
//            shl     ecx, 8
//            sar     eax, 0x16
//            add     ecx, eax
//            mov     eax, [esi + 0x2C]
//            dec     eax
//            and eax, 0xFFC0003F
//            sar     eax, 6
//            mov     dl, byte ptr[g_WorldGridTileMapArray + ecx + eax]
//            test    dl, 0x80
//            jz      loc_43B97A
//            mov     bx, 1
//            jmp     loc_43B9E6
//
//            loc_43B97A :
//        mov     ecx, [esi + 0x1C]
//            mov     eax, [esi + 0x30]
//            sar     ecx, 0x16
//            dec     eax
//            shl     ecx, 8
//            and eax, 0xFFC0003F
//            sar     eax, 6
//            add     ecx, eax
//            mov     eax, [esi + 8]
//            sar     eax, 0x16
//            mov     dl, byte ptr[g_WorldGridTileMapArray + ecx + eax]
//            test    dl, 0x80
//            jz      loc_43B9A9
//            mov     bx, 2
//            jmp     loc_43B9E6
//
//            loc_43B9A9 :
//        mov     ecx, [esi + 0x20]
//            mov     eax, [esi + 0x34]
//            sar     ecx, 0x16
//            dec     eax
//            shl     ecx, 8
//            and eax, 0xFFC0003F
//            sar     eax, 6
//            add     ecx, eax
//            mov     eax, [esi + 0x0C]
//            sar     eax, 0x16
//            mov     al, byte ptr[g_WorldGridTileMapArray + ecx + eax]
//            and al, 0x80
//            cmp     al, 1
//            sbb     eax, eax
//            and eax, 0xFFFFFFFC
//            add     eax, 3
//            inc     eax
//            cmp     eax, 1
//            sbb     ebx, ebx
//            and ebx, 0xFFFFFFFC
//            add     bx, 3
//
//            loc_43B9E6:
//        mov     ax, [edi + 0x109]
//            test    ax, ax
//            jnz     loc_43BA31
//            mov     ecx, [edi + 0x244]
//            lea     edx, [ecx + 0x200000]
//            cmp     edx, ebp
//            jge     loc_43BA2E
//            inc     ax
//            mov[edi + 0x109], ax
//            cmp     bx, 0xFFFF
//            jz      loc_43BA1D
//            sub     ecx, 0x100000
//            mov[edi + 0x244], ecx
//
//            loc_43BA1D :
//        mov     eax, [edi + 0x244]
//            mov[edi + 0x21A], eax
//            jmp     loc_43BE1A
//
//            loc_43BA2E :
//        test    ax, ax
//
//            loc_43BA31 :
//        jle     loc_43BDC0
//            inc     ax
//            mov[edi + 0x109], ax
//            mov     eax, [edi + 0x244]
//            cmp     ebp, eax
//            jle     loc_43BA52
//            mov[edi + 0x21A], eax
//            jmp     loc_43BA84
//
//            loc_43BA52 :
//        sub     eax, 0x400000
//            cmp     eax, ebp
//            jle     loc_43BA84
//            mov     al, [edi + 0x13C]
//            test    al, al
//            jnz     loc_43BA84
//            lea     eax, [edi + 0x184]
//            push    eax
//            call    Vehicle_ApplyChassisReboundDecay
//            add     esp, 4
//            push    edi
//            call    Vehicle_SyncTransformAndMatrix
//            mov     byte ptr[edi + 0x13C], 1
//            add     esp, 4
//
//            loc_43BA84:
//        mov     ecx, [edi + 0x21A]
//            mov     eax, dword ptr[g_AABB_MinZ]
//            sub     eax, 0x100000
//            cmp     eax, ecx
//            jle     loc_43BB17
//            mov     dx, 8
//            mov     ax, [edi + 0x1C]
//            sar     ax, 2
//            cmp     ax, [edi + 0x109]
//            jle     loc_43BABF
//            lea     eax, [ebx + 1]
//            mov     edx, 0
//            cmp     ax, 1
//            adc     edx, 0xFFFFFFFF
//            and dl, 0xFC
//
//            loc_43BABF:
//        movsx   eax, dx
//            shl     eax, 0x10
//            add     eax, ecx
//            cmp     bx, 0xFFFF
//            mov[edi + 0x21A], eax
//            jnz     loc_43BAE2
//            test    dx, dx
//            jle     loc_43BAE2
//            push    edx
//            push    edi
//            call    Vehicle_AccumulateDamage
//            add     esp, 8
//
//            loc_43BAE2:
//        cmp     word ptr[edi + 0xF7], 0x32
//            jl      loc_43BAF7
//            push    0x32
//            push    edi
//            call    Vehicle_SetDamage
//            add     esp, 8
//
//            loc_43BAF7:
//        mov     eax, [edi + 0x21A]
//            cmp     eax, 0x1400000
//            jle     loc_43BE1A
//            mov     dword ptr[edi + 0x21A], 0x1400000
//            jmp     loc_43BE1A
//
//            loc_43BB17 :
//        sub     ebp, ecx
//            sar     ebp, 0x10
//            mov     eax, ebp
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            cmp     eax, 0x10
//            jg      loc_43BCE9
//            mov     edx, [edi + 0x212]
//            lea     eax, [ecx - 1]
//            and eax, 0xFFC0003F
//            mov     ebp, [edi + 0x216]
//            sar     eax, 6
//            sar     ebp, 0x16
//            shl     ebp, 8
//            add     eax, ebp
//            mov     ebp, edx
//            sar     ebp, 0x16
//            mov     al, byte ptr[g_WorldGridTileMapArray + eax + ebp]
//            and al, 0x70
//            cmp     al, 0x10
//            jnz     loc_43BB87
//            cmp     word ptr[edi + 0xC1], 0
//            jnz     loc_43BB87
//            cmp     word ptr[edi + 0x34], 0x0D
//            jz      loc_43BB87
//            push    0x12
//            mov     eax, [edi + 0x216]
//            mov     word ptr[edi + 0xC1], 1
//            push    ecx
//            push    eax
//            push    edx
//            jmp     loc_43BCD3
//
//            loc_43BB87 :
//        cmp     bx, 0xFFFF
//            jnz     loc_43BB9E
//            mov     ax, [edi + 0xF7]
//            push    eax
//            push    edi
//            call    Vehicle_AccumulateDamage
//            add     esp, 8
//
//            loc_43BB9E:
//        mov     ax, [edi + 0xF7]
//            cmp     ax, 0x64
//            jz      loc_43BBF9
//            cmp     ax, 0x32
//            jle     loc_43BBF9
//            lea     ebx, [edi + 0x23C]
//            push    0
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//            push    1
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//            push    2
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//            push    3
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//            push    4
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//            push    5
//            push    ebx
//            call    RenderState_SetTextureFlagValidated
//            add     esp, 8
//
//            loc_43BBF9:
//        call    Math_GetRandomShort
//            movsx   eax, ax
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            and eax, 0x3FF
//            xor eax, edx
//            mov     ecx, [esi + 0x14]
//            sub     eax, edx
//            mov     edx, [esi]
//            push    eax
//            push    0x0D
//            mov     eax, [edi + 0x248]
//            inc     eax
//            push    eax
//            push    ecx
//            push    edx
//            call    GlobalObject_SpawnAmbientEntity
//            add     esp, 0x14
//            call    Math_GetRandomShort
//            movsx   eax, ax
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            and eax, 0x3FF
//            xor eax, edx
//            mov     ecx, [esi + 0x18]
//            sub     eax, edx
//            mov     edx, [esi + 4]
//            push    eax
//            push    0x0D
//            mov     eax, [edi + 0x248]
//            inc     eax
//            push    eax
//            push    ecx
//            push    edx
//            call    GlobalObject_SpawnAmbientEntity
//            add     esp, 0x14
//            call    Math_GetRandomShort
//            movsx   eax, ax
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            and eax, 0x3FF
//            xor eax, edx
//            mov     ecx, [esi + 0x1C]
//            sub     eax, edx
//            mov     edx, [esi + 8]
//            push    eax
//            push    0x0D
//            mov     eax, [edi + 0x248]
//            inc     eax
//            push    eax
//            push    ecx
//            push    edx
//            call    GlobalObject_SpawnAmbientEntity
//            add     esp, 0x14
//            call    Math_GetRandomShort
//            movsx   eax, ax
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            and eax, 0x3FF
//            xor eax, edx
//            mov     ecx, [esi + 0x20]
//            sub     eax, edx
//            mov     edx, [esi + 0x0C]
//            push    eax
//            push    0x0D
//            mov     eax, [edi + 0x248]
//            inc     eax
//            push    eax
//            push    ecx
//            push    edx
//            call    GlobalObject_SpawnAmbientEntity
//            add     esp, 0x14
//            mov     ecx, [edi + 0x21A]
//            mov     edx, [edi + 0x216]
//            mov     eax, [edi + 0x212]
//            push    0x0E
//            push    ecx
//            push    edx
//            push    eax
//
//            loc_43BCD3 :
//        call    Audio_PlaySpatialWorldSFX_IfInitialized
//            mov     word ptr[edi + 0x109], 0
//            add     esp, 0x10
//            jmp     loc_43BE1A
//
//            loc_43BCE9 :
//        sub     ecx, 0x100000
//            mov     eax, dword ptr[g_AABB_MinZ]
//            cmp     ecx, eax
//            jle     loc_43BD96
//            mov     al, [edi + 0x13C]
//            test    al, al
//            jnz     loc_43BD96
//            mov     al, [edi + 0x138]
//            test    al, al
//            jnz     loc_43BD71
//            mov     eax, [edi + 0x212]
//            sar     eax, 0x10
//            mov[esp + 0x10], eax // var_4 location
//            mov     eax, [edi + 0x23C]
//            fild    dword ptr[esp + 0x10]
//            sar     eax, 0x10
//            mov[esp + 0x10], eax
//            mov     eax, [edi + 0x216]
//            fild    dword ptr[esp + 0x10]
//            sar     eax, 0x10
//            mov[esp + 0x10], eax
//            mov     eax, [edi + 0x240]
//            fsubp   st(1), st
//            fild    dword ptr[esp + 0x10]
//            mov     byte ptr[edi + 0x138], 1
//            fxch    st(1)
//            fstp    dword ptr[edi + 0x190]
//            sar     eax, 0x10
//            mov[esp + 0x10], eax
//            fild    dword ptr[esp + 0x10]
//            fsubp   st(1), st
//            fstp    dword ptr[edi + 0x194]
//
//            loc_43BD71:
//        push    edi
//            call    Vehicle_SyncTransformAndMatrix
//            add     esp, 4
//            lea     eax, [edi + 0x184]
//            push    eax
//            call    Vehicle_ApplyChassisReboundDecay
//            mov     byte ptr[edi + 0x13C], 1
//            mov     word ptr[edi + 0x1C], 0
//            add     esp, 4
//
//            loc_43BD96:
//        movsx   eax, word ptr[edi + 0x1C]
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            cmp     eax, 4
//            jl      loc_43BDAE
//            mov     al, [edi + 0x138]
//            test    al, al
//            jnz     loc_43BE1A
//
//            loc_43BDAE :
//        mov     byte ptr[edi + 0x138], 1
//            push    edi
//            call    Vehicle_CalculateSuspensionTorque
//            add     esp, 4
//            jmp     loc_43BE1A
//
//            loc_43BDC0 :
//        mov     edx, [edi + 0x216]
//            mov     ecx, [edi + 0x212]
//            lea     eax, [ebp - 1]
//            mov     ebx, edx
//            sar     ebx, 0x16
//            and eax, 0xFFC0003F
//            sar     eax, 6
//            shl     ebx, 8
//            add     eax, ebx
//            mov     ebx, ecx
//            sar     ebx, 0x16
//            mov     al, byte ptr[g_WorldGridTileMapArray + eax + ebx]
//            and al, 0x70
//            cmp     al, 0x10
//            jnz     loc_43BE1A
//            cmp     word ptr[edi + 0xC1], 0
//            jnz     loc_43BE1A
//            cmp     word ptr[edi + 0x34], 0x0D
//            jz      loc_43BE1A
//            mov     word ptr[edi + 0xC1], 1
//            push    0x12
//            push    ebp
//            push    edx
//            push    ecx
//            call    Audio_PlaySpatialWorldSFX_IfInitialized
//            add     esp, 0x10
//
//            loc_43BE1A:
//        mov     ecx, [esi + 0x28]
//            mov     eax, [esi + 0x2C]
//            cmp     ecx, eax
//            jl      loc_43BE26
//            mov     ecx, eax
//
//            loc_43BE26 :
//        mov     eax, [esi + 0x30]
//            mov     edx, [esi + 0x34]
//            cmp     eax, edx
//            jl      loc_43BE32
//            mov     eax, edx
//
//            loc_43BE32 :
//        cmp     ecx, eax
//            jl      loc_43BE38
//            mov     ecx, eax
//
//            loc_43BE38 :
//        mov     dword ptr[g_AABB_MinZ], ecx
//            mov[edi + 0x248], ecx
//            mov     eax, dword ptr[g_AABB_MinZ]
//            mov     ebx, [esi + 0x28]
//            cmp     ebx, eax
//            jnz     loc_43BE55
//            xor ax, ax
//            jmp     loc_43BE8B
//
//            loc_43BE55 :
//        mov     eax, dword ptr[g_AABB_MinZ]
//            mov     edx, [esi + 0x2C]
//            cmp     edx, eax
//            jnz     loc_43BE67
//            mov     ax, 1
//            jmp     loc_43BE8B
//
//            loc_43BE67 :
//        mov     eax, dword ptr[g_AABB_MinZ]
//            mov     edx, [esi + 0x30]
//            cmp     edx, eax
//            mov     ax, 2
//            jz      loc_43BE8B
//            mov     eax, [esi + 0x34]
//            mov     edx, dword ptr[g_AABB_MinZ]
//            sub     eax, edx
//            cmp     eax, 1
//            sbb     eax, eax
//            add     ax, 4
//
//            loc_43BE8B:
//        movsx   edx, ax
//            mov     ebx, [esi + edx * 4 + 0x28]
//            mov     eax, [esi + edx * 4 + 0x14]
//            sar     eax, 0x16
//            dec     ebx
//            shl     eax, 8
//            and ebx, 0xFFC0003F
//            sar     ebx, 6
//            add     ebx, eax
//            mov     eax, [esi + edx * 4]
//            sar     eax, 0x16
//            test    byte ptr[g_WorldGridTileMapArray + ebx + eax], 0x80
//            jnz     loc_43BEBD
//            mov     edx, 0xFFFFFFFF
//
//            loc_43BEBD:
//        cmp     edx, 0xFFFFFFFF
//            jz      loc_43BEEA
//            sub     ecx, 0x400000
//            mov     edx, [edi + 0x101]
//            mov     eax, ecx
//            mov[edi + 0x248], ecx
//            sub     eax, edx
//            xor ecx, eax
//            test    ecx, 0xFFC00000
//            jnz     loc_43BEF6
//            mov[edi + 0x248], eax
//            jmp     loc_43BEF6
//
//            loc_43BEEA :
//        sub     ecx, [edi + 0x101]
//            mov[edi + 0x248], ecx
//
//            loc_43BEF6 :
//        mov     eax, [edi + 0x248]
//            test    eax, eax
//            jge     loc_43BF0A
//            mov     dword ptr[edi + 0x248], 1
//
//            loc_43BF0A :
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//    }
//}

void Vehicle_UpdateGroundAlignment(VehicleEntityMaster* pVehicle)
{
    int32_t minZ;
    int32_t terrainZ;
    int16_t sinkStep;
    int16_t airFrames;
    int32_t minZ23;
    int16_t lowCorner;
    int32_t groundCorner;
    int16_t solidCorner;
    CollisionFootprint3D* pFp;

    pFp = &pVehicle->collision_snapshot;
    terrainZ = Map_GetTerrainHeightAt(
        pVehicle->cached_last_pos_x,
        pVehicle->cached_last_pos_y,
        pVehicle->cached_last_pos_z - 0x200000);
    pVehicle->cached_last_pos_z = terrainZ;

    if (Footprint_GetSolidCorner(pFp, 0) != -1)
        solidCorner = 0;
    else if (Footprint_GetSolidCorner(pFp, 1) != -1)
        solidCorner = 1;
    else if (Footprint_GetSolidCorner(pFp, 2) != -1)
        solidCorner = 2;
    else if (Footprint_GetSolidCorner(pFp, 3) != -1)
        solidCorner = 3;
    else
        solidCorner = -1;

    airFrames = pVehicle->airborne_frame_counter;
    if (airFrames == 0 && pVehicle->physics_state.worldZ + 0x200000 < terrainZ)
    {
        pVehicle->airborne_frame_counter = airFrames + 1;
        if (solidCorner != -1)
            pVehicle->physics_state.worldZ -= 0x100000;
        pVehicle->cached_last_pos_z = pVehicle->physics_state.worldZ;
    }
    else if (airFrames > 0)
    {
        pVehicle->airborne_frame_counter = airFrames + 1;
        if (terrainZ > pVehicle->physics_state.worldZ)
        {
            pVehicle->cached_last_pos_z = pVehicle->physics_state.worldZ;
        }
        else if (pVehicle->physics_state.worldZ - 0x400000 > terrainZ && !pVehicle->matrix_sync_flag)
        {
            Vehicle_ApplyChassisReboundDecay(&pVehicle->transform_node);
            Vehicle_SyncTransformAndMatrix(pVehicle);
            pVehicle->matrix_sync_flag = 1;
        }

        if (g_AABB_MinZ - 0x100000 > pVehicle->cached_last_pos_z)
        {
            sinkStep = 8;
            if ((int16_t)(pVehicle->currentVelocitySigned >> 2) > pVehicle->airborne_frame_counter)
                sinkStep = (solidCorner == -1) ? 0 : -4;
            pVehicle->cached_last_pos_z += sinkStep << 16;
            if (solidCorner == -1 && sinkStep > 0)
                Vehicle_AccumulateDamage(pVehicle, sinkStep);
            if (pVehicle->damagePercent >= 50)
                Vehicle_SetDamage(pVehicle, 50);
            if (pVehicle->cached_last_pos_z > 0x1400000)
                pVehicle->cached_last_pos_z = 0x1400000;
        }
        else if (abs((terrainZ - pVehicle->cached_last_pos_z) >> 16) <= 16)
        {
            if ((g_WorldGridTileMapArray[(pVehicle->cached_last_pos_z - 1) >> 22][pVehicle->cached_last_pos_y >> 22][pVehicle->cached_last_pos_x >> 22] & 0x70) == 0x10
                && !pVehicle->waterImmersionState
                && pVehicle->car_vtype != V_UNKNOWN_13)
            {
                pVehicle->waterImmersionState = 1;
                Audio_PlaySpatialWorldSFX_IfInitialized(
                    pVehicle->cached_last_pos_x,
                    pVehicle->cached_last_pos_y,
                    pVehicle->cached_last_pos_z,
                    18);
            }
            else
            {
                if (solidCorner == -1)
                    Vehicle_AccumulateDamage(pVehicle, pVehicle->damagePercent);
                if (pVehicle->damagePercent != 100 && pVehicle->damagePercent > 50)
                {
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 0);
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 1);
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 2);
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 3);
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 4);
                    RenderState_SetTextureFlagValidated(&pVehicle->physics_state, 5);
                }
                GlobalObject_SpawnAmbientEntity(pFp->corner_x[0], pFp->corner_y[0], pVehicle->physics_state.groundZ + 1, 13, Math_GetRandomShort() % 1024);
                GlobalObject_SpawnAmbientEntity(pFp->corner_x[1], pFp->corner_y[1], pVehicle->physics_state.groundZ + 1, 13, Math_GetRandomShort() % 1024);
                GlobalObject_SpawnAmbientEntity(pFp->corner_x[2], pFp->corner_y[2], pVehicle->physics_state.groundZ + 1, 13, Math_GetRandomShort() % 1024);
                GlobalObject_SpawnAmbientEntity(pFp->corner_x[3], pFp->corner_y[3], pVehicle->physics_state.groundZ + 1, 13, Math_GetRandomShort() % 1024);
                Audio_PlaySpatialWorldSFX_IfInitialized(
                    pVehicle->cached_last_pos_x,
                    pVehicle->cached_last_pos_y,
                    pVehicle->cached_last_pos_z,
                    14);
            }
            pVehicle->airborne_frame_counter = 0;
        }
        else
        {
            if (pVehicle->cached_last_pos_z - 0x100000 > g_AABB_MinZ && !pVehicle->matrix_sync_flag)
            {
                if (!pVehicle->is_sleeping_flag)
                {
                    pVehicle->transform_node.chassisVelocityOffset.x =
                        (float)(pVehicle->cached_last_pos_x >> 16) - (float)(pVehicle->physics_state.worldX >> 16);
                    pVehicle->transform_node.chassisVelocityOffset.y =
                        (float)(pVehicle->cached_last_pos_y >> 16) - (float)(pVehicle->physics_state.worldY >> 16);
                    pVehicle->is_sleeping_flag = 1;
                }
                Vehicle_SyncTransformAndMatrix(pVehicle);
                Vehicle_ApplyChassisReboundDecay(&pVehicle->transform_node);
                pVehicle->matrix_sync_flag = 1;
                pVehicle->currentVelocitySigned = 0;
            }
            if (abs(pVehicle->currentVelocitySigned) < 4 || !pVehicle->is_sleeping_flag)
            {
                pVehicle->is_sleeping_flag = 1;
                Vehicle_CalculateSuspensionTorque(pVehicle);
            }
        }
    }
    else if ((g_WorldGridTileMapArray[(terrainZ - 1) >> 22][pVehicle->cached_last_pos_y >> 22][pVehicle->cached_last_pos_x >> 22] & 0x70) == 0x10
        && !pVehicle->waterImmersionState
        && pVehicle->car_vtype != V_UNKNOWN_13)
    {
        pVehicle->waterImmersionState = 1;
        Audio_PlaySpatialWorldSFX_IfInitialized(pVehicle->cached_last_pos_x, pVehicle->cached_last_pos_y, terrainZ, 18);
    }

    minZ = pFp->corner_z[0] < pFp->corner_z[1] ? pFp->corner_z[0] : pFp->corner_z[1];
    minZ23 = pFp->corner_z[2] < pFp->corner_z[3] ? pFp->corner_z[2] : pFp->corner_z[3];
    minZ = minZ < minZ23 ? minZ : minZ23;
    g_AABB_MinZ = minZ;
    pVehicle->physics_state.groundZ = minZ;

    if (pFp->corner_z[0] == g_AABB_MinZ)
        lowCorner = 0;
    else if (pFp->corner_z[1] == g_AABB_MinZ)
        lowCorner = 1;
    else if (pFp->corner_z[2] == g_AABB_MinZ)
        lowCorner = 2;
    else
        lowCorner = (pFp->corner_z[3] == g_AABB_MinZ) ? 3 : 4;

    groundCorner = lowCorner;
    if (!(g_WorldGridTileMapArray[(pFp->corner_z[lowCorner] - 1) >> 22][pFp->corner_y[lowCorner] >> 22][pFp->corner_x[lowCorner] >> 22] & 0x80))
        groundCorner = -1;

    if (groundCorner != -1)
    {
        minZ -= 0x400000;
        pVehicle->physics_state.groundZ = minZ;
        if (((minZ ^ (minZ - pVehicle->ground_elevation_baseline)) & 0xFFC00000) == 0)
            pVehicle->physics_state.groundZ = minZ - pVehicle->ground_elevation_baseline;
    }
    else
    {
        pVehicle->physics_state.groundZ = minZ - pVehicle->ground_elevation_baseline;
    }
    if (pVehicle->physics_state.groundZ < 0)
        pVehicle->physics_state.groundZ = 1;
}

//----- (0043BF20) --------------------------------------------------------
void Vehicle_RouteToHospital(RoadSegment* a1)
{
    LevelTrigger start;
    VehicleEntityMaster* pVehicle;
    uint8_t srcX;
    uint8_t srcY;
    uint8_t srcZ;
    int32_t tileX;
    int32_t tileY;
    int32_t tileZ;

    pVehicle = a1->pOccupyingVehicle;
    tileX = pVehicle->physics_state.worldX >> 22;
    tileY = pVehicle->physics_state.worldY >> 22;
    tileZ = pVehicle->physics_state.worldZ >> 22;
    a1->tile.x = g_FirstHospitalTileX;
    a1->tile.y = g_FirstHospitalTileY;
    a1->tile.z = g_FirstHospitalTileZ;
    // Retail leaves start.coord.id unset here.
    start.coord.tile.x = tileX;
    start.coord.tile.y = tileY;
    start.coord.tile.z = tileZ;
    // Retail tests only the low byte of the result in this file.
    if ((uint8_t)Map_AnchorCoordinateToRoad(&start.coord))
    {
        srcX = start.coord.tile.x;
        srcY = start.coord.tile.y;
        srcZ = start.coord.tile.z;
        a1->previousScriptAiMode = a1->scriptAiMode;
        a1->async_search_ticks = 0;
        G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
            srcX, srcY, srcZ,
            g_FirstHospitalTileX, g_FirstHospitalTileY, g_FirstHospitalTileZ,
            3, a1->segment_id);
        if (!G_LastPathfindRecallStatus)
        {
            G_LastPathfindRecallStatus = Path_QueryAIPathfinderStatus(
                srcX, srcY, srcZ,
                g_FirstHospitalTileX, g_FirstHospitalTileY, g_FirstHospitalTileZ,
                2, a1->segment_id);
        }
        if (!G_LastPathfindRecallStatus)
            pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
        pVehicle->current_path_index = 0;
    }
    else
    {
        a1->scriptAiMode = AI_MODE_DEACTIVATED;
    }
}

//----- (0043C040) --------------------------------------------------------
void Traffic_UpdateVehicleNavigation_AI2(VehicleEntityMaster* param_1)
{
    Traffic_UpdateVehicleNavigation(param_1);
}

