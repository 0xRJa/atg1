#ifndef PATHING_H
#define PATHING_H

#include "compat_stdint.h"
#include <stdio.h>

typedef enum AStarStatus //: int16_t
{
	ASTAR_STATUS_BLOCKED = 0x0,
	ASTAR_STATUS_SUCCESS = 0x1,
	ASTAR_STATUS_NODE_LIMIT_REACHED = 0x2, // >4980 expansions; may yield a partial path.
	ASTAR_STATUS_ASYNC_PROCESSING = 0x3,
} AStarStatus;

#pragma pack(push, 1)

typedef struct PathStep
{
	uint8_t tile_x;
	uint8_t tile_y;
	uint8_t tile_z;
} PathStep;

typedef struct PathfinderPoolNode PathfinderPoolNode;

typedef struct PathfinderPoolNode
{
	uint8_t tile_x;
	uint8_t tile_y;
	uint8_t tile_z;
	int8_t state_flags;
	uint16_t child_node_idx;
	PathfinderPoolNode* pNext;
	PathfinderPoolNode* pParent;
} PathfinderPoolNode;

#pragma pack(pop)

extern PathStep g_NavigationWaypointGrid[150][85];
extern FILE* g_TrafficLogFileHandle; // idb
extern int16_t g_ActiveProcessingSlotId;

void Init_PathfindingRaytracingGlobals();
void Path_ExpandPathNodeDirection(PathfinderPoolNode* param_1, int8_t binnedDirectionAxis); /* signed: movsx at 00469DB8, 0046A1D9 */
int16_t Map_CheckTileIsDownwardSlope(uint16_t blockMetadata, int16_t binnedHeadingAxis);
int16_t Map_ValidateSlopeAlignment(uint16_t tileExtendedFlags, int16_t vehicleHeadingAxis);
int16_t Path_QueryAIPathfinderStatus(
	uint8_t srcX,
	uint8_t srcY,
	uint8_t srcZ,
	uint8_t destX,
	uint8_t destY,
	uint8_t destZ,
	uint8_t pathMode,
	uint8_t pathSlotId);

#endif
