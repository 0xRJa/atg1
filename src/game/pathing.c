#include "pathing.h"
/* MSVC 4.2 TU state: nav.h keeps the reverse path copy byte-exact
   without changing any previously exact function in this unit. */
#include "nav.h"
#include "map.h"
#include "system.h"
#include "traffic.h"
#include <stdlib.h>

char s_rdiag_txt[] = "rdiag"; // idb

uint8_t l_LaneDirectionLUT[8] = { 0u, 1u, 4u, 2u, 4u, 4u, 4u, 3u };

int16_t g_ActivePathStepCount = 0;
int16_t g_AStarExpansionCount = 0;
int g_SavedAsyncTickCount = 0;
char g_UseAlternativeList = '\0';
uint8_t g_CachedObstacleX = 0;
uint8_t g_CachedObstacleY = 0;
int16_t g_ActiveProcessingSlotId = -1;

FILE* g_TrafficLogFileHandle; // idb

int8_t g_PathingModeType;
PathfinderPoolNode* g_AlternativePathListHead;
PathfinderPoolNode g_StartNode;
int16_t g_AStarOpenListTailIndex;
PathStep g_NavigationWaypointGrid[150][85];
PathfinderPoolNode g_TargetNode;
int8_t g_AStarBaseTerrainCost;
int8_t g_AStarShortcutAllowed;
PathfinderPoolNode g_AStarScratchpad[5000];
int8_t g_AStarProximityThreshold;

//----- (004677F0) --------------------------------------------------------
void Init_PathfindingRaytracingGlobals()
{
    g_ActivePathStepCount = 0;
    g_SavedAsyncTickCount = 0;
    g_AStarExpansionCount = 0;
    g_UseAlternativeList = 0;
    g_CachedObstacleX = 0;
    g_CachedObstacleY = 0;
    g_ActiveProcessingSlotId = -1;
}

//----- (00467820) --------------------------------------------------------
void Path_FlushAndReverseAStarResult(int16_t pathfindStatus, int16_t pathSlotId)
{
    int16_t done = 0;
    PathfinderPoolNode* node;
    int16_t i;
    int8_t dx;
    int8_t dy;
    PathfinderPoolNode path[85];

    if (pathfindStatus == 1)
    {
        node = &g_TargetNode;
    }
    else
    {
        if (g_UseAlternativeList)
            node = g_AlternativePathListHead;
        else
            node = &g_TargetNode;
        while (!node->state_flags && !done)
        {
            if (!node->pNext)
                done = 1;
            else
                node = node->pNext;
        }
    }

    /* walk the parent chain from the goal back to the start */
    g_ActivePathStepCount = 0;
    while (node)
    {
#ifdef ATG_FIXES
        /* Retail tests the count only after storing, so an 86-node chain writes
           path[85], one past the 85-entry buffer, before the fatal error. */
        if (g_ActivePathStepCount >= 85)
            sys_FatalEngineError(ERR_VEHICLE_ROUTE_TOO_LONG, 141, pathSlotId);
#endif
        node->pNext = NULL;
        path[g_ActivePathStepCount] = *node;
        node = node->pParent;
        if (++g_ActivePathStepCount > 85)
            sys_FatalEngineError(ERR_VEHICLE_ROUTE_TOO_LONG, 141, pathSlotId);
    }

    /* store it start-first in this slot's waypoint list */
    g_ActivePathStepCount--;
    {
        int16_t stepCount = g_ActivePathStepCount;
        for (i = 0; i <= stepCount; i++)
        {
            g_NavigationWaypointGrid[pathSlotId][i].tile_x = path[stepCount - i].tile_x;
            g_NavigationWaypointGrid[pathSlotId][i].tile_y = path[stepCount - i].tile_y;
            g_NavigationWaypointGrid[pathSlotId][i].tile_z = path[stepCount - i].tile_z;
        }
    }

    if (g_PathingModeType == 3)
    {
        dy = 0;
        dx = 0;
        switch (g_WorldGridTileMapArray[0][(g_TargetNode.tile_z << 8) + g_TargetNode.tile_y][g_TargetNode.tile_x] & 0xF)
        {
        case 1:
            dx = 0;
            dy = -1;
            break;
        case 2:
            dx = 0;
            dy = 1;
            break;
        case 4:
            dx = -1;
            dy = 0;
            break;
        case 8:
            dx = 1;
            dy = 0;
            break;
        }
        if (g_WorldGridTileMapArray[0][(g_TargetNode.tile_z << 8) + g_TargetNode.tile_y + dy][g_TargetNode.tile_x + dx] == 32)
        {
            g_NavigationWaypointGrid[pathSlotId][i].tile_x = g_TargetNode.tile_x + dx;
            g_NavigationWaypointGrid[pathSlotId][i].tile_y = g_TargetNode.tile_y + dy;
            g_NavigationWaypointGrid[pathSlotId][i].tile_z = g_TargetNode.tile_z;
            i++;
        }
    }

    g_NavigationWaypointGrid[pathSlotId][i].tile_x = 0;
    g_NavigationWaypointGrid[pathSlotId][i].tile_y = 0;
    g_NavigationWaypointGrid[pathSlotId][i].tile_z = 0;
}

//----- (00467A70) --------------------------------------------------------
int16_t Path_ExpandNode(PathfinderPoolNode* pPathNode, int16_t direction)
{
    uint16_t cost;
    int16_t found;
    int32_t index;
    uint8_t tileX;
    int32_t dx;
    int32_t dy;
    PathfinderPoolNode* cur;
    int16_t distance;
    uint8_t tileY;
    PathfinderPoolNode* prev;
    uint8_t tileZ;
    int16_t stepCost;
    int8_t stepX;
    int16_t addToTail;
    int8_t stepY;

    addToTail = 0;
    index = g_AStarExpansionCount;
    dy = abs(g_AStarScratchpad[index].tile_y - pPathNode->tile_y);
    dx = abs(g_AStarScratchpad[index].tile_x - pPathNode->tile_x);
    distance = (dy > dx) ? dy : dx;
    stepCost = 2;
    cost = g_AStarScratchpad[index].child_node_idx;
    tileX = g_AStarScratchpad[index].tile_x;
    tileY = g_AStarScratchpad[index].tile_y;
    tileZ = g_AStarScratchpad[index].tile_z;

    if (g_TargetNode.tile_x == tileX && g_TargetNode.tile_y == tileY && g_TargetNode.tile_z == tileZ)
        stepCost = 1;

    if (g_PathingModeType == 5)
    {
        switch (direction)
        {
        case 1:
            stepX = 0;
            stepY = -1;
            break;
        case 2:
            stepX = 0;
            stepY = 1;
            break;
        case 4:
            stepX = -1;
            stepY = 0;
            break;
        case 8:
            stepX = 1;
            stepY = 0;
            break;
        }
        if (!(g_WorldGridTileMapArray[pPathNode->tile_z][pPathNode->tile_y][pPathNode->tile_x] & direction))
            stepCost = 4;
    }

    if (stepCost <= distance || !g_AStarExpansionCount)
    {
        found = 0;
        cur = &g_TargetNode;
        if (g_AStarScratchpad[g_AStarOpenListTailIndex].child_node_idx < cost)
            addToTail = 1;
        if (g_AlternativePathListHead->child_node_idx > cost)
        {
            g_UseAlternativeList = 1;
            g_AlternativePathListHead = &g_AStarScratchpad[index];
        }
        if (pPathNode->pParent == pPathNode)
            found = 1;

        do
        {
            prev = cur;
            cur = cur->pNext;
            if (cur && cur->tile_x == tileX && cur->tile_y == tileY && cur->tile_z == tileZ)
                found = 1;
        } while (cur && cur->child_node_idx <= cost && !found);

        if (!found)
        {
            g_AStarScratchpad[index].pNext = cur;
            g_AStarScratchpad[index].state_flags = (int8_t)direction;
            g_AStarScratchpad[index].pParent = pPathNode;
            prev->pNext = &g_AStarScratchpad[index];
            if (addToTail)
                g_AStarOpenListTailIndex = g_AStarExpansionCount;
            g_AStarExpansionCount++;
            return 1;
        }
    }
    return 0;
}

//----- (00467CA0) --------------------------------------------------------
int16_t Map_CheckTileIsDownwardSlope(uint16_t blockMetadata, int16_t binnedHeadingAxis)
{
    int16_t v2; // cx

    v2 = (uint16_t)(blockMetadata & 0x3F00) >> 8;
    return binnedHeadingAxis == 1 && v2 == 16
        || binnedHeadingAxis == 2 && v2 == 24
        || binnedHeadingAxis == 4 && v2 == 32
        || binnedHeadingAxis == 8 && v2 == 40;
}

//----- (00467CF0) --------------------------------------------------------
int16_t Map_ValidateSlopeAlignment(uint16_t tileExtendedFlags, int16_t vehicleHeadingAxis)
{
    int16_t v2; // cx

    v2 = (uint16_t)(tileExtendedFlags & 0x3F00) >> 8;
    return vehicleHeadingAxis == 1 && v2 == 24
        || vehicleHeadingAxis == 2 && v2 == 16
        || vehicleHeadingAxis == 4 && v2 == 40
        || vehicleHeadingAxis == 8 && v2 == 32;
}

//----- (00467D40) --------------------------------------------------------
uint16_t Path_ValidateDirectLineOfSight(PathfinderPoolNode* pPath, uint8_t tileX, uint8_t tileY)
{
    int8_t stepX;
    int8_t stepY;
    uint8_t steps;
    int8_t entryDir;
    uint8_t x;
    uint8_t y;
    uint8_t tileZ;
    uint8_t result;
    int16_t type;
    int16_t kind;

    steps = 0;
    result = 0;
    entryDir = 0;
    x = tileX;
    y = tileY;
    tileZ = g_AStarScratchpad[g_AStarExpansionCount].tile_z;
    if (tileZ != g_TargetNode.tile_z)
        return 0;
    if ((Map_GetBlockTypeAtXYZ(tileX, tileY, tileZ) & 0x3F00) != 0)
        return 0;
    stepX = 0;
    stepY = 0;
    if (g_TargetNode.tile_x > tileX)
    {
        stepX = 1;
        entryDir = 4;
    }
    else if (g_TargetNode.tile_x < tileX)
    {
        stepX = -1;
        entryDir = 8;
    }
    else if (g_TargetNode.tile_y > tileY)
    {
        stepY = 1;
        entryDir = 1;
    }
    else if (g_TargetNode.tile_y < tileY)
    {
        stepY = -1;
        entryDir = 2;
    }
    do
    {
        x += stepX;
        y += stepY;
        if (x == g_TargetNode.tile_x && y == g_TargetNode.tile_y && tileZ == g_TargetNode.tile_z)
        {
            result = 1;
        }
        else
        {
            type = Map_GetBlockTypeAtXYZ(x, y, tileZ);
            kind = type & 0x70;
            if ((type & 0xF) == entryDir)
                result = 2;
            else if (kind != 0x20)
            {
                if (g_PathingModeType != 4 || kind != 0x30)
                    result = 2;
            }
            else if (Map_GetBlockTypeAtXYZ(x, y, tileZ) & 0x3F00)
                result = 2;
        }
        if (++steps > 10)
            result = 2;
    } while (!result);
    if (result == 1)
    {
        g_AStarScratchpad[g_AStarExpansionCount].tile_x = x;
        g_AStarScratchpad[g_AStarExpansionCount].tile_y = y;
        g_AStarScratchpad[g_AStarExpansionCount].tile_z = tileZ;
        g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = 0;
        Path_ExpandNode(pPath, 16);
        return 1;
    }
    return 0;
}

//----- (00467F50) --------------------------------------------------------
int16_t Path_TraceGridCollisionRay(PathfinderPoolNode* pNode, int16_t direction)
{
    int8_t stepY;
    uint16_t scanNext;
    int16_t prevDir;
    uint8_t x;
    uint8_t y;
    uint8_t scanX;
    uint8_t scanY;
    uint8_t scanZ;
    uint8_t diagY;
    uint8_t diagX;
    uint8_t scanCount;
    uint8_t steps;
    uint8_t laneCount;
    uint8_t leftDir;
    bool towards;
    uint8_t z;
    uint8_t rightDir;
    int8_t stepX;
    uint8_t nextY;
    int16_t backDir;
    int32_t open;
    int16_t dist;
    int16_t done;
    int16_t dz;
    int16_t scanDz;
    uint16_t cur;
    uint16_t next;
    uint16_t sideB;
    uint16_t sideA;
    uint16_t tile;
    int16_t laneTile;
    uint16_t scanSide;
    uint16_t slope;
    uint8_t nextX;

    rightDir = 0;
    leftDir = 0;
    diagX = 0;
    backDir = 0;
    diagY = 0;
    stepX = 0;
    done = 0;
    stepY = 0;
    dz = 0;
    open = 0;
    towards = 0;
    laneCount = 1;
    steps = 0;
    x = pNode->tile_x;
    g_AStarScratchpad[g_AStarExpansionCount].tile_x = pNode->tile_x;
    y = g_AStarScratchpad[g_AStarExpansionCount].tile_y = pNode->tile_y;
    z = g_AStarScratchpad[g_AStarExpansionCount].tile_z = pNode->tile_z;
    dist = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
    g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
    g_AStarScratchpad[g_AStarExpansionCount].pParent = pNode;
    g_AStarScratchpad[g_AStarExpansionCount].state_flags = direction;
    switch (direction)
    {
    case 1:
        stepY = -1;
        stepX = 0;
        leftDir = 4;
        backDir = 2;
        rightDir = 8;
        break;
    case 2:
        rightDir = 4;
        backDir = 1;
        stepY = 1;
        stepX = 0;
        leftDir = 8;
        break;
    case 4:
        stepX = -1;
        stepY = 0;
        leftDir = 2;
        backDir = 8;
        rightDir = 1;
        break;
    case 8:
        rightDir = 2;
        stepX = 1;
        leftDir = 1;
        stepY = 0;
        backDir = 4;
        break;
    }
    prevDir = pNode->state_flags;
    if (backDir == prevDir)
        return 1;
    if (rightDir != prevDir && (g_PathingModeType == 3 || g_PathingModeType == 4))
        laneCount = 0;
    if (g_PathingModeType > 2 && g_PathingModeType != 5)
    {
        laneCount = 0;
        if (dist < 7 && (x == g_TargetNode.tile_x || y == g_TargetNode.tile_y)
            && Path_ValidateDirectLineOfSight(pNode, x, y))
            return 1;
        if (x < g_TargetNode.tile_x && direction == 4
            || x > g_TargetNode.tile_x && direction == 8
            || y < g_TargetNode.tile_y && direction == 1
            || y > g_TargetNode.tile_y && direction == 2)
            towards = 1;
        if (towards || g_AStarExpansionCount <= 1)
        {
            towards = 0;
            if (rightDir != prevDir)
            {
                scanX = x;
                scanY = y;
                scanCount = 0;
                laneTile = g_WorldGridTileMapArray[z][y][x];
                while ((laneTile & 0x70) == 0x20 || (laneTile & 0x70) == 0x30 && g_PathingModeType == 4 && !(laneTile & 0x80))
                {
                    scanX += stepY;
                    scanY -= stepX;
                    laneTile = g_WorldGridTileMapArray[z][scanY][scanX];
                    scanCount++;
                    if ((laneTile & 0xF) == backDir && scanCount > 1 && scanCount < 6 && !(laneTile & 0x80))
                    {
                        g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX;
                        g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY;
                        g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
                        g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
                            = max(abs(scanY - g_TargetNode.tile_y), abs(scanX - g_TargetNode.tile_x));
                        Path_ExpandNode(pNode, leftDir);
                    }
                }
            }
                    if (leftDir != prevDir)
            {
                scanX = x;
                scanY = y;
                scanCount = 0;
                laneTile = g_WorldGridTileMapArray[z][y][x];
                while ((laneTile & 0x70) == 0x20 || (laneTile & 0x70) == 0x30 && g_PathingModeType == 4 && !(laneTile & 0x80))
                {
                    scanX -= stepY;
                    scanY += stepX;
                    laneTile = g_WorldGridTileMapArray[z][scanY][scanX];
                    scanCount++;
                    if ((laneTile & 0xF) == backDir && scanCount > 1 && scanCount < 6 && !(laneTile & 0x80))
                    {
                        g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX;
                        g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY;
                        g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
                        g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
                            = max(abs(scanY - g_TargetNode.tile_y), abs(scanX - g_TargetNode.tile_x));
                        Path_ExpandNode(pNode, leftDir);
                    }
                }
            }
        }
    }
    nextX = x + stepX;
    nextY = y + stepY;
    do
    {
        steps++;
        cur = g_WorldGridTileMapArray[z][y][x];
        if (cur & 0x80)
        {
            slope = (uint16_t)(Map_GetBlockTypeAtXYZ(x, y, z) & 0x3F00) >> 8;
            if (direction == 1 && slope == 0x10
                || direction == 2 && slope == 0x18
                || direction == 4 && slope == 0x20
                || direction == 8 && slope == 0x28)
                dz = -1;
        }
        if (z < 4)
        {
            slope = (uint16_t)(Map_GetBlockTypeAtXYZ(nextX, nextY, z + 1) & 0x3F00) >> 8;
            if (direction == 1 && slope == 0x18
                || direction == 2 && slope == 0x10
                || direction == 4 && slope == 0x28
                || direction == 8 && slope == 0x20)
                dz = 1;
        }
        sideA = g_WorldGridTileMapArray[z][y - stepX][x + stepY];
        sideB = g_WorldGridTileMapArray[z][y + stepX][x - stepY];
        next = g_WorldGridTileMapArray[z + dz][nextY][nextX];
        if (g_TrafficDebugLoggingEnabled)
        {
            g_TrafficLogFileHandle = fopen(s_rdiag_txt, "a");
            fprintf(g_TrafficLogFileHandle, "\n(%d,%d,%d)...dir=%d, BITMAP=%d", nextX, nextY, z + dz, direction,
                Map_GetBlockTypeAtXYZ(nextX, nextY, z + dz));
            fclose(g_TrafficLogFileHandle);
        }
        if (laneCount)
        {
            if ((sideA & 0xF) == backDir || (sideA & 0x70) != 0x20)
                laneCount = 0;
            if ((cur & 0xF) == direction && laneCount)
                laneCount++;
            if (laneCount == 4)
                laneCount = 0;
        }
        g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
            = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
        g_AStarScratchpad[g_AStarExpansionCount].tile_x = nextX;
        dist = abs(x - g_TargetNode.tile_x) + abs(y - g_TargetNode.tile_y);
        g_AStarScratchpad[g_AStarExpansionCount].tile_y = nextY;
        g_AStarScratchpad[g_AStarExpansionCount].tile_z = z + dz;
        if (g_PathingModeType > 2 && !towards && g_PathingModeType != 5)
        {
            if (dist < 7 && z == g_TargetNode.tile_z
                && (x == g_TargetNode.tile_x && direction > 2 || y == g_TargetNode.tile_y && direction < 4))
            {
                dist = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = x;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = y;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
                Path_ExpandNode(pNode, direction);
            }
            if (x < g_TargetNode.tile_x && direction == 4
                || x > g_TargetNode.tile_x && direction == 8
                || y < g_TargetNode.tile_y && direction == 1
                || y > g_TargetNode.tile_y && direction == 2)
                towards = 1;
        }
        if (g_AStarScratchpad[g_AStarExpansionCount].tile_x == g_TargetNode.tile_x
            && g_AStarScratchpad[g_AStarExpansionCount].tile_y == g_TargetNode.tile_y
            && g_AStarScratchpad[g_AStarExpansionCount].tile_z == g_TargetNode.tile_z)
        {
            g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
                = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
            Path_ExpandNode(pNode, direction);
            return 1;
        }
        if ((next & rightDir) == rightDir && ((sideB & direction) != direction || (next & 0xF) == rightDir))
        {
            g_AStarScratchpad[g_AStarExpansionCount].tile_x = x + stepX;
            g_AStarScratchpad[g_AStarExpansionCount].tile_y = y + stepY;
            g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
            dist = max(abs(y - g_TargetNode.tile_y + stepY), abs(x - g_TargetNode.tile_x + stepX));
            g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
            Path_ExpandNode(pNode, direction);
        }
        else if ((next & leftDir) == leftDir && ((sideA & direction) != direction && !laneCount || (next & 0xF) == leftDir))
        {
            g_AStarScratchpad[g_AStarExpansionCount].tile_x = x + stepX;
            g_AStarScratchpad[g_AStarExpansionCount].tile_y = y + stepY;
            g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
            dist = max(abs(y - g_TargetNode.tile_y + stepY), abs(x - g_TargetNode.tile_x + stepX));
            g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
            Path_ExpandNode(pNode, direction);
        }
        /* Retail scores these side nodes by the current tile's distance. */
        if (!(next & 0xF) && g_PathingModeType == 3)
        {
            if ((sideA & 0x70) == 0x20)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = x + stepY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = y - stepX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
                dist = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
            }
            if ((sideB & 0x70) == 0x20)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = x - stepY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = y + stepX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
                dist = max(abs(y - g_TargetNode.tile_y), abs(x - g_TargetNode.tile_x));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
            }
        }

        /* Diagonal scan towards side A. */
        scanX = x;
        scanY = y;
        scanZ = z + dz;
        scanCount = 1;
        scanDz = 0;
        if (g_PathingModeType == 2 || g_PathingModeType == 3 || g_PathingModeType == 5)
            open = (next & direction) == direction && (sideA & direction) == direction;
        if (g_PathingModeType == 4)
            open = ((next & direction) == direction || (next & 0x70) == 0x30)
                && ((sideA & direction) == direction || (sideA & 0x70) == 0x30);
        if ((cur & 0x80) && (cur & direction) != direction)
            open = 0;
        if ((cur & 0x80) && !(sideA & 0x80))
            open = 0;
        if (next & 0x80)
            open = 0;
        while (open && ++scanCount != 6)
        {
            scanX += stepX + stepY;
            scanY += stepY - stepX;
            scanZ += scanDz;
            diagY = stepY + scanY;
            scanDz = 0;
            diagX = stepX + scanX;
            tile = g_WorldGridTileMapArray[scanZ][scanY][scanX];
            if (tile & 0x80)
            {
                slope = (uint16_t)(Map_GetBlockTypeAtXYZ(scanX, scanY, scanZ) & 0x3F00) >> 8;
                if (direction == 1 && slope == 0x10
                    || direction == 2 && slope == 0x18
                    || direction == 4 && slope == 0x20
                    || direction == 8 && slope == 0x28)
                    scanDz = -1;
            }
            if (scanZ < 4)
            {
                slope = (uint16_t)(Map_GetBlockTypeAtXYZ(diagX, diagY, scanZ + 1) & 0x3F00) >> 8;
                if (direction == 1 && slope == 0x18
                    || direction == 2 && slope == 0x10
                    || direction == 4 && slope == 0x28
                    || direction == 8 && slope == 0x20)
                    scanDz = 1;
            }
            scanNext = g_WorldGridTileMapArray[scanZ + scanDz][diagY][diagX];
            scanSide = g_WorldGridTileMapArray[scanZ][scanY - stepX][scanX + stepY];
            if ((tile & 0x80) && ((tile & direction) != direction || !(scanSide & 0x80)))
                break;
            if (!(tile & 0xF) && g_PathingModeType != 4)
                break;
            if (scanX == g_TargetNode.tile_x && scanY == g_TargetNode.tile_y && scanZ == g_TargetNode.tile_z)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ;
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
                    = max(abs(scanY - g_TargetNode.tile_y), abs(scanX - g_TargetNode.tile_x));
                Path_ExpandNode(pNode, direction);
                return 1;
            }
            if ((scanNext & leftDir) == leftDir && !(tile & leftDir) && !laneCount
                && (scanSide & direction) != direction && !(scanNext & 0x80))
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = diagX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = diagY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ + scanDz;
                dist = max(abs(diagX - g_TargetNode.tile_x), abs(diagY - g_TargetNode.tile_y));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
                break;
            }
            if (!(scanNext & 0xF) && (scanSide & direction) == direction && g_PathingModeType != 4)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX + stepY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY - stepX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ;
                dist = max(abs(scanX - g_TargetNode.tile_x + stepY), abs(scanY - g_TargetNode.tile_y - stepX));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
                break;
            }
            if (g_PathingModeType == 2 || g_PathingModeType == 3 || g_PathingModeType == 5)
                open = (scanNext & direction) == direction && (scanSide & direction) == direction;
            if (g_PathingModeType == 4)
                open = ((scanNext & direction) == direction || (scanNext & 0x70) == 0x30)
                    && ((scanSide & direction) == direction || (scanSide & 0x70) == 0x30);
        }

        /* Diagonal scan towards side B. */
        cur = g_WorldGridTileMapArray[z][y][x];
        next = g_WorldGridTileMapArray[z + dz][nextY][nextX];
        sideB = g_WorldGridTileMapArray[z][y + stepX][x - stepY];
        scanX = x;
        scanY = y;
        scanZ = z + dz;
        scanCount = 1;
        scanDz = 0;
        if (g_PathingModeType == 2 || g_PathingModeType == 3 || g_PathingModeType == 5)
            open = (next & direction) == direction && (sideB & direction) == direction;
        else if (g_PathingModeType == 4)
            open = ((next & direction) == direction || (next & 0x70) == 0x30)
                && ((sideB & direction) == direction || (sideB & 0x70) == 0x30);
        if ((cur & 0x80) && (cur & direction) != direction)
            open = 0;
        if ((cur & 0x80) && !(sideB & 0x80))
            open = 0;
        if (next & 0x80)
            open = 0;
        while (open && ++scanCount != 6)
        {
            scanX += stepX - stepY;
            scanY += stepX + stepY;
            diagX = stepX + scanX;
            scanZ += scanDz;
            scanDz = 0;
            diagY = scanY + stepY;
            tile = g_WorldGridTileMapArray[scanZ][scanY][scanX];
            if (tile & 0x80)
            {
                slope = (uint16_t)(Map_GetBlockTypeAtXYZ(scanX, scanY, scanZ) & 0x3F00) >> 8;
                if (direction == 1 && slope == 0x10
                    || direction == 2 && slope == 0x18
                    || direction == 4 && slope == 0x20
                    || direction == 8 && slope == 0x28)
                    scanDz = -1;
            }
            if (scanZ < 4)
            {
                slope = (uint16_t)(Map_GetBlockTypeAtXYZ(diagX, diagY, scanZ + 1) & 0x3F00) >> 8;
                if (direction == 1 && slope == 0x18
                    || direction == 2 && slope == 0x10
                    || direction == 4 && slope == 0x28
                    || direction == 8 && slope == 0x20)
                    scanDz = 1;
            }
            scanNext = g_WorldGridTileMapArray[scanZ + scanDz][diagY][diagX];
            scanSide = g_WorldGridTileMapArray[scanZ][scanY + stepX][scanX - stepY];
            if (!(tile & 0xF) && g_PathingModeType != 4)
                break;
            if ((tile & 0x80) && ((tile & direction) != direction || !(scanSide & 0x80)))
                break;
            if (scanX == g_TargetNode.tile_x && scanY == g_TargetNode.tile_y && scanZ == g_TargetNode.tile_z)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ;
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx
                    = max(abs(scanY - g_TargetNode.tile_y), abs(scanX - g_TargetNode.tile_x));
                Path_ExpandNode(pNode, direction);
                return 1;
            }
            if ((scanNext & rightDir) == rightDir && !(tile & rightDir)
                && (scanSide & direction) != direction && !(scanNext & 0x80)
                || (scanNext & 0x80))
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = diagX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = diagY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ + scanDz;
                dist = max(abs(diagX - g_TargetNode.tile_x), abs(diagY - g_TargetNode.tile_y));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
                break;
            }
            if (!(scanNext & 0xF) && (scanSide & direction) == direction && g_PathingModeType != 4)
            {
                g_AStarScratchpad[g_AStarExpansionCount].tile_x = scanX - stepY;
                g_AStarScratchpad[g_AStarExpansionCount].tile_y = scanY + stepX;
                g_AStarScratchpad[g_AStarExpansionCount].tile_z = scanZ;
                dist = max(abs(scanY - g_TargetNode.tile_y + stepX), abs(scanX - g_TargetNode.tile_x - stepY));
                g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
                Path_ExpandNode(pNode, direction);
                break;
            }
            if (g_PathingModeType == 2 || g_PathingModeType == 3 || g_PathingModeType == 5)
                open = (scanNext & direction) == direction && (scanSide & direction) == direction;
            else if (g_PathingModeType == 4)
                open = ((scanNext & direction) == direction || (scanNext & 0x70) == 0x30)
                    && ((scanSide & direction) == direction || (scanSide & 0x70) == 0x30);
        }

        x += stepX;
        nextX = x + stepX;
        y += stepY;
        z += dz;
        nextY = stepY + y;
        if (dz)
        {
            g_AStarScratchpad[g_AStarExpansionCount].tile_x = nextX;
            g_AStarScratchpad[g_AStarExpansionCount].tile_y = nextY;
            g_AStarScratchpad[g_AStarExpansionCount].tile_z = z;
            /* Retail measures from the last diagonal-scan tile, not the ramp tile. */
            dist = max(abs(diagX - g_TargetNode.tile_x), abs(diagY - g_TargetNode.tile_y));
            g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = dist;
            Path_ExpandNode(pNode, 16);
            done = 1;
        }
        dz = 0;
        tile = g_WorldGridTileMapArray[z][y][x];
        if (g_PathingModeType == 4 && steps < dist && !towards)
        {
            if ((tile & 0x70) != 0x20 && (tile & 0x70) != 0x30)
                done = 1;
        }
        else if ((tile & direction) != direction)
            done = 1;
    } while (!done);
    return 1;
}

//----- (004698D0) --------------------------------------------------------
int16_t Path_ExecuteAStarPathfind()
{
    PathfinderPoolNode* node;
    uint8_t flags;
    uint8_t north;
    uint8_t east;
    uint8_t south;
    uint8_t west;
    uint16_t tile;
    int16_t distance;
    int32_t dx;
    int32_t dy;
    uint8_t found;
    uint8_t done;

    found = 0;
    done = 0;
    while (!done)
    {
        if (g_UseAlternativeList)
            node = g_AlternativePathListHead;
        else
            node = &g_TargetNode;
        if (g_AStarExpansionCount > 4980)
            return ASTAR_STATUS_NODE_LIMIT_REACHED;
        while (!node->state_flags && !done)
        {
            if (!node->pNext)
                done = 1;
            else
                node = node->pNext;
        }
        if (g_TrafficDebugLoggingEnabled)
        {
            g_TrafficLogFileHandle = fopen(s_rdiag_txt, "a");
            fprintf(g_TrafficLogFileHandle, "\n EXPANDING node (%d,%d,%d)", node->tile_x, node->tile_y, node->tile_z);
            fclose(g_TrafficLogFileHandle);
        }
        if (g_TargetNode.tile_x == node->tile_x && node->tile_y == g_TargetNode.tile_y && node->tile_z == g_TargetNode.tile_z)
        {
            found = 1;
            g_TargetNode.pParent = node->pParent;
        }
        else
        {
            if (g_AStarExpansionCount > 4980)
                return ASTAR_STATUS_NODE_LIMIT_REACHED;
            if (g_PathingModeType > 1)
            {
                tile = g_WorldGridTileMapArray[node->tile_z][node->tile_y][node->tile_x];
                north = tile & 1;
                east = tile & 2;
                south = tile & 4;
                west = tile & 8;
                dy = abs(node->tile_y - g_TargetNode.tile_y);
                dx = abs(node->tile_x - g_TargetNode.tile_x);
                distance = (dy > dx) ? dy : dx;
                if (distance <= 7)
                {
                    if (north == 1)
                        Path_TraceGridCollisionRay(node, 1);
                    if (east == 2)
                        Path_TraceGridCollisionRay(node, 2);
                    if (south == 4)
                        Path_TraceGridCollisionRay(node, 4);
                    if (west == 8)
                        Path_TraceGridCollisionRay(node, 8);
                }
                else
                {
                    if (north == 1 && node->state_flags != 1)
                        Path_TraceGridCollisionRay(node, 1);
                    if (east == 2 && node->state_flags != 2)
                        Path_TraceGridCollisionRay(node, 2);
                    if (south == 4 && node->state_flags != 4)
                        Path_TraceGridCollisionRay(node, 4);
                    if (west == 8 && node->state_flags != 8)
                        Path_TraceGridCollisionRay(node, 8);
                }
            }
            else
            {
                Map_GetBlockTypeAtXYZ(node->tile_x, node->tile_y, node->tile_z);
                flags = node->state_flags;
                if (!(flags & 2))
                    Path_ExpandPathNodeDirection(node, 1);
                if (!(flags & 1))
                    Path_ExpandPathNodeDirection(node, 2);
                if (!(flags & 8))
                    Path_ExpandPathNodeDirection(node, 4);
                if (!(flags & 4))
                    Path_ExpandPathNodeDirection(node, 8);
            }
            node->state_flags = 0;
        }
        if (!found)
        {
            if (++g_SavedAsyncTickCount == 5)
            {
                g_SavedAsyncTickCount = 1;
                done = 3;
            }
        }
        if (found)
            break;
    }
    if (done == 3)
        return ASTAR_STATUS_ASYNC_PROCESSING;
    if (done == 1)
        return ASTAR_STATUS_BLOCKED;
    return found;
}

//----- (00469BF0) --------------------------------------------------------
void Path_ExpandPathNodeDirection(PathfinderPoolNode* param_1, int8_t binnedDirectionAxis)
{
    uint8_t destZ;
    int16_t diagonalCost;
    int16_t runLength;
    int16_t distance;
    int16_t cost;
    int16_t dirX;
    int16_t dirY;
    uint16_t block;
    uint8_t nextX;
    int16_t slopeType;
    uint16_t blockSlope;
    uint8_t nextY;
    int32_t dx;
    int32_t dy;
    int16_t done;
    uint8_t goalY;
    int16_t terrain;
    uint16_t slope;
    uint8_t z;
    uint8_t goalX;
    int32_t tileX;
    int32_t tileY;

    dirX = 0;
    dirY = 0;
    done = 0;
    diagonalCost = 0;
    if (binnedDirectionAxis & 1)
        dirY = -1;
    if (binnedDirectionAxis & 2)
        dirY = 1;
    if (binnedDirectionAxis & 4)
        dirX = -1;
    if (binnedDirectionAxis & 8)
        dirX = 1;
    if (dirX && dirY)
        diagonalCost = 3;

    z = param_1->tile_z;
    slope = Map_GetBlockTypeAtXYZ(param_1->tile_x, param_1->tile_y, param_1->tile_z) & 0x3F00;
    slopeType = slope >> 8;
    if (binnedDirectionAxis == 1 && slopeType == 0x10
        || binnedDirectionAxis == 2 && slopeType == 0x18
        || binnedDirectionAxis == 4 && slopeType == 0x20
        || binnedDirectionAxis == 8 && slopeType == 0x28)
    {
        z--;
    }
    nextX = param_1->tile_x + dirX;
    goalX = nextX;
    nextY = param_1->tile_y + dirY;
    goalY = nextY;
    destZ = z;
    if (z < 4)
    {
        blockSlope = Map_GetBlockTypeAtXYZ(nextX, nextY, z + 1) & 0x3F00;
        slopeType = blockSlope >> 8;
        if (binnedDirectionAxis == 1 && slopeType == 0x18
            || binnedDirectionAxis == 2 && slopeType == 0x10
            || binnedDirectionAxis == 4 && slopeType == 0x28
            || binnedDirectionAxis == 8 && slopeType == 0x20)
        {
            destZ = z + 1;
        }
    }

    if (nextX == g_TargetNode.tile_x && nextY == g_TargetNode.tile_y && g_TargetNode.tile_z == destZ)
    {
        g_AStarScratchpad[g_AStarExpansionCount].tile_x = nextX;
        g_AStarScratchpad[g_AStarExpansionCount].tile_y = nextY;
        g_AStarScratchpad[g_AStarExpansionCount].tile_z = destZ;
        g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = param_1->child_node_idx + diagonalCost;
        Path_ExpandNode(param_1, binnedDirectionAxis);
        return;
    }

    block = Map_GetBlockTypeAtXYZ(nextX, nextY, destZ);
    if (!block)
        return;
    blockSlope = block & 0x3F00;
    if (blockSlope)
    {
        if (diagonalCost)
            return;
        if (!slope || !blockSlope)
        {
            if ((blockSlope == 41 || blockSlope == 2 || blockSlope == 1) && binnedDirectionAxis != 1 && z >= destZ)
                return;
            if ((blockSlope == 42 || blockSlope == 4 || blockSlope == 3) && binnedDirectionAxis != 2 && z >= destZ)
                return;
            if ((blockSlope == 43 || blockSlope == 6 || blockSlope == 5) && binnedDirectionAxis != 4 && z >= destZ)
                return;
            if ((blockSlope == 44 || blockSlope == 8 || blockSlope == 7) && binnedDirectionAxis != 8 && z >= destZ)
                return;
        }
    }

    terrain = (block & 0x70) >> 4;
    if (!terrain)
        return;
    runLength = 1;
    if (terrain == 1 || terrain == 5)
        return;
    if (terrain == 3 || terrain == 4)
    {
        cost = 1;
    }
    else
    {
        cost = g_AStarBaseTerrainCost;
        if (nextX == g_TargetNode.tile_x && nextY == g_TargetNode.tile_y && g_TargetNode.tile_z == destZ)
            done = 1;
        if (!g_AStarShortcutAllowed)
        {
            while (!done)
            {
                cost++;
                nextX += dirX;
                nextY += dirY;
                block = Map_GetBlockTypeAtXYZ(nextX, nextY, destZ);
                if (block & 0x3F00)
                    return;
                if (nextX == g_TargetNode.tile_x && nextY == g_TargetNode.tile_y && g_TargetNode.tile_z == destZ)
                    done = 1;
                if ((block & 0x70) == 0x20)
                    runLength++;
                else
                    done = 1;
                if (runLength > 6)
                    runLength = 0;
                dy = abs(nextY - g_TargetNode.tile_y);
                dx = abs(nextX - g_TargetNode.tile_x);
                distance = (dy > dx) ? dy : dx;
                if (distance < g_AStarProximityThreshold && terrain == 3)
                {
                    g_AStarShortcutAllowed = 1;
                    g_CachedObstacleX = 0;
                    g_CachedObstacleY = 0;
                    done = 1;
                }
                if (!runLength)
                    break;
            }
            if (runLength)
            {
                block = Map_GetBlockTypeAtXYZ(nextX, nextY, destZ);
                terrain = (block & 0x70) >> 4;
                if (!terrain || terrain == 1 || terrain == 5 || (block & 0x3F00))
                    return;
                if (nextX != g_CachedObstacleX && nextX != g_CachedObstacleY)
                {
                    g_CachedObstacleX = nextX;
                    goalX = nextX;
                    g_CachedObstacleY = nextY;
                    goalY = nextY;
                }
            }
        }
    }

    tileX = goalX;
    tileY = goalY;
    Map_GetBlockTypeAtXYZ(tileX, tileY, destZ);
    if (dirX == 1 && g_TargetNode.tile_x < goalX || dirX == -1 && g_TargetNode.tile_x > goalX)
        cost += 6;
    if (dirY == -1 && g_TargetNode.tile_y > goalY || dirY == 1 && g_TargetNode.tile_y < goalY)
        cost += 6;
    dx = abs(tileX - g_TargetNode.tile_x);
    dy = abs(tileY - g_TargetNode.tile_y);
    distance = (dx > dy) ? dx : dy;
    if (distance < g_AStarProximityThreshold)
        g_AStarShortcutAllowed = 1;
    g_AStarScratchpad[g_AStarExpansionCount].tile_x = goalX;
    g_AStarScratchpad[g_AStarExpansionCount].tile_y = goalY;
    g_AStarScratchpad[g_AStarExpansionCount].tile_z = destZ;
    g_AStarScratchpad[g_AStarExpansionCount].child_node_idx = param_1->child_node_idx + diagonalCost + cost;
    Path_ExpandNode(param_1, binnedDirectionAxis);
}

//----- (0046A210) --------------------------------------------------------
int16_t Path_QueryAIPathfinderStatus(
    uint8_t srcX,
    uint8_t srcY,
    uint8_t srcZ,
    uint8_t destX,
    uint8_t destY,
    uint8_t destZ,
    uint8_t pathMode,
    uint8_t pathSlotId)
{
    RoadSegment* segment;
    int16_t status;

    if (g_ActiveProcessingSlotId < 0)
    {
        g_ActiveProcessingSlotId = pathSlotId;
        if (destX == srcX && destY == srcY && srcZ == destZ)
        {
            /* already there: empty route */
            g_SavedAsyncTickCount = 0;
            g_ActiveProcessingSlotId = -1;
            g_NavigationWaypointGrid[pathSlotId][0].tile_x = 0;
            g_NavigationWaypointGrid[pathSlotId][0].tile_y = 0;
            g_NavigationWaypointGrid[pathSlotId][0].tile_z = 0;
            return ASTAR_STATUS_SUCCESS;
        }
    }
    else if (pathSlotId != g_ActiveProcessingSlotId)
    {
        return -1;
    }

    segment = Game_GetRoadSegment(pathSlotId);
    g_SavedAsyncTickCount = segment->async_search_ticks;
    if (!g_SavedAsyncTickCount)
    {
        /* starting a new search */
        g_AStarExpansionCount = 0;
        g_UseAlternativeList = 0;
        g_AStarProximityThreshold = 10;
        g_ActivePathStepCount = 0;
        g_CachedObstacleX = 0;
        g_AStarOpenListTailIndex = 0;
        g_CachedObstacleY = 0;
        g_PathingModeType = pathMode;
        g_StartNode.tile_x = srcX;
        g_StartNode.tile_y = srcY;
        g_StartNode.tile_z = srcZ;
        g_StartNode.child_node_idx = 0;
        g_TargetNode.tile_x = destX;
        g_TargetNode.child_node_idx = 0;
        g_TargetNode.tile_y = destY;
        g_TargetNode.tile_z = destZ;
        g_TargetNode.state_flags = 0;
        g_StartNode.pParent = NULL;
        g_TargetNode.pParent = NULL;
        g_StartNode.pNext = NULL;
        g_AStarBaseTerrainCost = 6;
        g_AStarShortcutAllowed = 1;
        g_StartNode.state_flags = 16;
        g_TargetNode.pNext = &g_StartNode;
        g_AlternativePathListHead = &g_StartNode;
        if (!(g_WorldGridTileMapArray[srcZ][srcY][srcX] & 0xF) || srcZ > 5)
        {
            segment->async_search_ticks = 0;
            g_ActiveProcessingSlotId = -1;
            return ASTAR_STATUS_BLOCKED;
        }
        if (!(g_WorldGridTileMapArray[destZ][destY][destX] & 0xF) || destZ > 5)
        {
            segment->async_search_ticks = 0;
            g_ActiveProcessingSlotId = -1;
            return ASTAR_STATUS_BLOCKED;
        }
    }

    status = Path_ExecuteAStarPathfind();
    if (status == ASTAR_STATUS_ASYNC_PROCESSING)
    {
        segment->async_search_ticks = g_SavedAsyncTickCount;
        return ASTAR_STATUS_ASYNC_PROCESSING;
    }
    if (status == ASTAR_STATUS_SUCCESS || status == ASTAR_STATUS_NODE_LIMIT_REACHED)
    {
        Path_FlushAndReverseAStarResult(status, pathSlotId);
        g_SavedAsyncTickCount = 0;
        g_ActiveProcessingSlotId = -1;
    }
    else if (status == ASTAR_STATUS_BLOCKED)
    {
        segment->async_search_ticks = 0;
        g_ActiveProcessingSlotId = -1;
        return status;
    }
    return status;
}
