#include "junction.h"
#include "system.h"
#include "map.h"
#include "tileattr.h"
#include "renderstate.h"
#include "collision.h"
#include "road.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Traffic_SetSingleSignalState, Railway_ToggleStationJunctionSwitch */
#include "input.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Junction_SetIntersectionGroupState, Railway_ToggleSegmentTrackType */
#include "vehiclehit.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; with player.h enables Railway_GetStationIndexAtCoordinates, Railway_ToggleSegmentTrackType */
#include "player.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; with vehiclehit.h enables Railway_GetStationIndexAtCoordinates, Railway_ToggleSegmentTrackType */

char g_TrafficLightsInitialized = '\0';
char g_WorldInfrastructureReady = '\0';
char g_TrafficClockDivider = '\0';
uint16_t g_TrafficLightCount = 0u;
uint8_t g_TotalMapTrackObjectsCount = 0u;
/* Retail .data has this before g_TrafficLightCount (004BFCEC); defining it here
 * instead sets MSVC 4.2 register ties in Railway_ScanAndCompileMapTracks. */
uint8_t g_iActiveRouteCount = 0u;
char g_InitializationUnknown1 = '\0';
uint16_t g_TrafficExclusionCount = 0u;
uint8_t g_TotalRailwayCheckpoints = 0u;
uint8_t g_RailwaySegmentCount = 0u;
char g_TotalRegisteredLights = '\0';
uint8_t g_ActiveTrainCount = 0u;
uint8_t g_TotalRailwayJunctions = 0u;
uint8_t g_TotalTrainStations = 0u;
char g_TotalRailwaySignals = '\0';
/* Retail .data has this before g_TotalRailwaySignals (004BFD18); defining it here
 * instead sets MSVC 4.2 register ties in Traffic_RegisterGridJunctions. */
uint8_t g_CurrentPathfindingNodeLength = 0u;
uint8_t g_TriggeredSegmentIdx = 255u;
uint8_t g_CachedQueryRouteX = 255u;
uint8_t g_CachedQueryRouteY = 255u;
char g_PathfindingBranchCount = '\0';
char g_JunctionTypePriorityLUT[16] =
{
  '\x03',
  '\0',
  '\x01',
  '\x05',
  '\0',
  '\x05',
  '\0',
  '\0',
  '\0',
  '\x05',
  '\x02',
  '\x05',
  '\0',
  '\0',
  '\0',
  '\0'
};

IntersectionTemplate g_IntersectionTemplates[11] =
{
  {
    10u,
    { 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 2u, 3u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    11u,
    { 4u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    5u,
    { 4u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 2u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    6u,
    { 4u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 3u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    8u,
    { 1u, 5u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 3u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    7u,
    { 1u, 4u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 2u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    1u,
    { 4u, 1u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 3u, 2u, 6u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    4u,
    { 4u, 1u, 5u, 6u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 3u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    2u,
    { 1u, 4u, 0u, 6u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 2u, 1u, 3u, 6u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    3u,
    { 4u, 1u, 4u, 6u, 0u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 2u, 1u, 6u, 0u, 0u, 0u, 0u, 0u, 0u }
  },
  {
    0u,
    { 4u, 1u, 5u, 0u, 6u, 0u, 0u, 0u, 0u, 0u },
    { 0u, 3u, 1u, 2u, 6u, 0u, 0u, 0u, 0u, 0u }
  }
};
int16_t g_JunctionCardinalAngleSouth = 512;
int16_t g_JunctionCardinalAngleNorth = 1024;
int16_t g_JunctionCardinalAngleWest = 768;
int16_t g_JunctionCardinalAngleEast = 256;

uint16_t g_TrafficSprite_PoleS; // idb
uint16_t g_TrafficSprite_PoleN; // idb
uint16_t g_TrafficSprite_PoleEW;

JunctionTemplate g_JunctionPropertiesTable[89];
/* 005F6AC0: current red/green light sprite. IDA overlays it on entry 0 of
   g_JunctionPropertiesTable, but retail reads it as a standalone word
   (Traffic_Callback_SetJunctionRed 00430886, Traffic_RenderSignalSprites 00433E1E). */
int16_t g_TrafficLightSprite;
PathModifierNode g_PathfindingRoute[10];

MapCoord3D g_TrafficExclusionList[880];
char g_InitializeWorldUnknown1;
TrafficLightRecord g_TrafficLightTable[640];

int16_t g_TrafficSprite_LightRed;
int16_t g_TrafficSprite_LightGreen;
RailwayJunction g_RailwayJunctionTable[46];
uint8_t g_ActiveIntersectionTemplateIdx;
uint8_t g_TempDiscoveredLightZ;
uint8_t g_TrafficPhaseTimer;
TrainStation g_TrainStationTable[44];
uint8_t g_TrafficSecondaryCycleStep;
RailwaySegment g_RailwaySegmentTable[44];
uint8_t g_TrafficCycleStep;
MapTrackObjectEntry g_MapTrackObjectRegistryTable[44];
TrainSimulationManager g_TrainManager;

/* 4-byte records: retail indexes [i*4] and reads bytes +0..+3. */
typedef struct RailwayCheckpoint
{
	TileCoord3D tile;
	uint8_t routeId;
} RailwayCheckpoint;

RailwayCheckpoint g_SecondaryRailwayCheckpoints[44];

//----- (00430880) --------------------------------------------------------
short Traffic_Callback_SetJunctionRed()
{
    g_TrafficLightSprite = g_TrafficSprite_LightRed;// TODO: static constructor
}

//----- (00430890) --------------------------------------------------------
void Traffic_InitializeRailwaySystem()
{
    bool hasLight;
    uint8_t z;
    uint16_t i;
    bool found;
    uint8_t result;
    uint16_t gridX;
    uint16_t gridY;
    uint16_t spriteBase;
    uint16_t count;

    spriteBase = g_SpriteBaseIndex_Tanks;
    g_TrafficLightsInitialized = 0;
    g_WorldInfrastructureReady = 0;
    g_TrafficSprite_PoleN = spriteBase;
    g_TrafficSprite_PoleEW = spriteBase + 1;
    g_TrafficSprite_LightRed = spriteBase + 2;
    g_TrafficClockDivider = 0;
    g_TrafficLightCount = 0;
    g_iActiveRouteCount = 0;
    g_TrafficSprite_LightGreen = spriteBase + 3;
    g_TotalMapTrackObjectsCount = 0;
    g_TrafficSprite_PoleS = spriteBase + 4;
    g_InitializationUnknown1 = 0;
    g_TrafficExclusionCount = 0;
    g_TotalRailwayCheckpoints = 0;
    g_RailwaySegmentCount = 0;
    g_TotalRegisteredLights = 0;
    g_ActiveTrainCount = 0;
    g_TotalRailwayJunctions = 0;
    g_TotalTrainStations = 0;
    g_CurrentPathfindingNodeLength = 0;
    g_TotalRailwaySignals = 0;
    g_PathfindingBranchCount = 0;
    g_TriggeredSegmentIdx = -1;
    g_CachedQueryRouteX = -1;
    g_CachedQueryRouteY = -1;
    g_TrafficPhaseTimer = 0;
    g_JunctionPropertiesTable[0].unknown1 = 0;
    g_TrafficCycleStep = 0;
    g_TrafficSecondaryCycleStep = 3;
    result = 20;
    gridY = 0;
    g_InitializeWorldUnknown1 = 0;
    do
    {
        for (gridX = 0; gridX < 256; gridX++)
        {
            z = 0;
            hasLight = false;
            do
            {
                if (Map_QueryTileAttributes(2, (uint8_t)gridX, (uint8_t)gridY, z))
                {
                    hasLight = true;
                    g_TempDiscoveredLightZ = z;
                    z = 6;
                }
                z++;
            } while (z < 6);
            if (hasLight)
            {
                count = g_TrafficLightCount;
                found = false;
                i = 0;
                if (count)
                {
                    while (!found)
                    {
                        if (g_TrafficLightTable[i].gridX == (uint8_t)gridX && g_TrafficLightTable[i].gridY == (uint8_t)gridY)
                            found = true;
                        if (++i == count)
                            break;
                    }
                }
                if (!found && !Map_QueryTileAttributes(1, gridX, gridY, g_TempDiscoveredLightZ))
                    result = Traffic_RegisterIntersectionLight((uint8_t)gridX, (uint8_t)gridY);
            }
            if (result != 20)
            {
                gridX = 256;
                gridY = 256;
            }
        }
        gridY++;
    } while (gridY < 256);
    if (result == 20)
    {
        g_TrafficLightsInitialized = 1;
        if (Railway_ScanAndCompileMapTracks() == 20)
            g_WorldInfrastructureReady = 1;
    }
}

//----- (00430AC0) --------------------------------------------------------
uint8_t Traffic_QueryJunctionSystemState(uint8_t commandId, uint8_t tileX, uint8_t tileY)
{
    uint8_t zLayer;
    bool lightFound;
    uint8_t idx;
    bool found;
    uint8_t allClear;
    uint16_t lightIdx;
    uint8_t state;
    uint8_t result;

    state = 20;
    if (commandId >= 60)
    {
        switch (commandId)
        {
        case 60:
            found = false;
            idx = 0;
            while (idx != g_RailwaySegmentCount && !found)
            {
                if (g_RailwaySegmentTable[idx].x == tileX)
                {
                    if (g_RailwaySegmentTable[idx].y == tileY)
                        found = true;
                }
                idx++;
            }
            if (!found)
                state = 0;
            else
                state = 1;
            break;
        case 61:
            found = false;
            idx = 0;
            while (idx != g_RailwaySegmentCount && !found)
            {
                if (g_SecondaryRailwayCheckpoints[idx].tile.x == tileX)
                {
                    if (g_SecondaryRailwayCheckpoints[idx].tile.y == tileY)
                        found = true;
                }
                idx++;
            }
            if (!found)
                state = 0;
            else
                state = 1;
            break;
        }
    }
    else
    {
        zLayer = 0;
        lightFound = false;
        do
        {
            if (Map_QueryTileAttributes(2, tileX, tileY, zLayer))
            {
                lightFound = true;
                g_TempDiscoveredLightZ = zLayer;
                zLayer = 6;
            }
            ++zLayer;
        } while (zLayer < 6u);
        if (lightFound)
        {
            idx = 0;
            lightIdx = 0;
            found = false;
            if (g_TrafficLightCount)
            {
                do
                {
                    if (found)
                        break;
                    if (g_TrafficLightTable[lightIdx].gridX == tileX)
                    {
                        if (g_TrafficLightTable[lightIdx].gridY == tileY)
                        {
                            found = true;
                            idx = g_TrafficLightTable[lightIdx].baseRouteIdx;
                        }
                    }
                    ++lightIdx;
                } while (lightIdx != g_TrafficLightCount);
            }
            g_TriggeredSegmentIdx = idx;
            g_CachedQueryRouteX = g_JunctionPropertiesTable[idx].gameRoute.xCoordinate;
            g_CachedQueryRouteY = g_JunctionPropertiesTable[idx].gameRoute.yCoordinate;
        }
        else
        {
            state = 23;
        }
    }
    if (state == 20)
    {
        switch (commandId)
        {
        case '2':
            result = g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.directionOrientation;
            break;
        case '3':
            result = g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.laneOrientationAxis;
            break;
        case '4':
            result = g_JunctionTypePriorityLUT[2 * g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType];
            break;
        case '5':
            result = g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.length;
            break;
        case ':':
            result = g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId;
            break;
        case ';':
            idx = g_TriggeredSegmentIdx;
            allClear = 1;
            while (g_JunctionPropertiesTable[idx].junctionGroupId == g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId && idx)
                --idx;
            while (g_JunctionPropertiesTable[idx + 1].junctionGroupId == g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId && g_TriggeredSegmentIdx)
            {
                if (g_JunctionTypePriorityLUT[2 * g_JunctionPropertiesTable[idx].gameRoute.segmentType])
                    allClear = 0;
                ++idx;
            }
            result = allClear;
            break;
        default:
            result = 22;
            break;
        }
        state = result;
    }
    else if (commandId == 58)
    {
        state = 0xFF;
        sys_FatalEngineError(ERR_INVALID_TRAFFIC_LIGHT_JUNCTION, 303, 0, 0, tileY, tileX);
    }
    return state;
}

//----- (00430EC0) --------------------------------------------------------
uint8_t Traffic_SetLightOverrideCommand(uint8_t commandId, int stateValue, uint8_t gridX, uint8_t gridY)
{
    uint8_t zLayer;
    uint8_t baseRouteIdx;
    bool found;
    bool lightFound;
    uint8_t state;
    uint16_t lightIdx;

    zLayer = 0;
    lightFound = 0;
    state = 20;
    do
    {
        if (Map_QueryTileAttributes(2, gridX, gridY, zLayer))
        {
            lightFound = 1;
            g_TempDiscoveredLightZ = zLayer;
            zLayer = 6;
        }
        ++zLayer;
    } while (zLayer < 6u);
    found = 0;
    if (lightFound)
    {
        lightIdx = 0;
        baseRouteIdx = 0;
        if (g_TrafficLightCount)
        {
            do
            {
                if (found)
                    break;
                if (g_TrafficLightTable[lightIdx].gridX == gridX)
                {
                    if (g_TrafficLightTable[lightIdx].gridY == gridY)
                    {
                        found = 1;
                        baseRouteIdx = g_TrafficLightTable[lightIdx].baseRouteIdx;
                    }
                }
                ++lightIdx;
            } while (lightIdx != g_TrafficLightCount);
        }
        g_TriggeredSegmentIdx = baseRouteIdx;
        g_CachedQueryRouteX = g_JunctionPropertiesTable[baseRouteIdx].gameRoute.xCoordinate;
        g_CachedQueryRouteY = g_JunctionPropertiesTable[baseRouteIdx].gameRoute.yCoordinate;
    }
    else
    {
        state = 23;
    }
    if (state == 20)
    {
        switch (commandId)
        {
        case '2':
            Traffic_SetSingleSignalState(stateValue);
            break;
        case '6':
            Traffic_SetIntersectionGroupState(stateValue);
            break;
        case '8':
            Junction_SetIntersectionGroupState(stateValue);
            break;
        case '9':
            Junction_ForceSignalWithTimeout(stateValue);
            break;
        default:
            return state;
        }
    }
    return state;
}

//----- (00431060) --------------------------------------------------------
char Traffic_UpdateJunctionSignals()
{
    uint8_t routeIdx;
    uint8_t cycleLength;
    uint8_t phaseLength;
    uint8_t segmentType;
    int32_t phaseLimit;
    int16_t lightSprite;
    char state;

    state = 20;
    if (g_TrafficLightsInitialized == 1)
    {
        if (g_TrafficClockDivider++ == 7)
        {
        g_TrafficClockDivider = 0;
        if (g_TrafficCycleStep == 0 || g_TrafficCycleStep == 3)
            cycleLength = 12;
        else
            cycleLength = 5;
        if (cycleLength - 1 > g_TrafficPhaseTimer)
        {
            g_TrafficPhaseTimer++;
        }
        else
        {
            g_TrafficPhaseTimer = 0;
            if (g_TrafficCycleStep++ >= 5)
                g_TrafficCycleStep = 0;
            if (g_TrafficSecondaryCycleStep++ >= 5)
                g_TrafficSecondaryCycleStep = 0;
        }
        lightSprite = g_TrafficSprite_LightRed;
        if (lightSprite == g_TrafficLightSprite)
            lightSprite = g_TrafficSprite_LightGreen;
        g_TrafficLightSprite = lightSprite;
        routeIdx = 0;
        while (routeIdx < g_iActiveRouteCount)
        {
            if (g_JunctionPropertiesTable[routeIdx].gameRoute.length < 9)
            {
                switch (g_JunctionPropertiesTable[routeIdx].gameRoute.directionOrientation)
                {
                case 0:
                    segmentType = g_JunctionPropertiesTable[routeIdx].gameRoute.segmentType;
                    if (segmentType == 0 || segmentType == 3)
                        phaseLength = g_JunctionPropertiesTable[routeIdx].gameRoute.coordinateData;
                    else
                        phaseLength = g_JunctionTypePriorityLUT[2 * segmentType + 1];
                    phaseLimit = phaseLength - 1;
                    if (phaseLimit > g_JunctionPropertiesTable[routeIdx + 1].currentPhaseTicks)
                    {
                        g_JunctionPropertiesTable[routeIdx + 1].currentPhaseTicks++;
                    }
                    else
                    {
                        segmentType++;
                        if (segmentType >= 6)
                            segmentType = 0;
                        g_JunctionPropertiesTable[routeIdx].gameRoute.segmentType = segmentType;
                        g_JunctionPropertiesTable[routeIdx + 1].currentPhaseTicks = 0;
                    }
                    break;
                case 3:
                    if (g_JunctionPropertiesTable[routeIdx + 1].overrideHoldTimer)
                    {
                        g_JunctionPropertiesTable[routeIdx + 1].overrideHoldTimer--;
                    }
                    else
                    {
                        g_TriggeredSegmentIdx = routeIdx;
                        Traffic_SetIntersectionGroupState(0);
                    }
                    break;
                default:
                    state = 22;
                    break;
                }
                Traffic_RenderSignalSprites(routeIdx);
            }
            routeIdx++;
        }
        }
    }
    else
    {
        state = 25;
    }
    return state;
}

//----- (00431220) --------------------------------------------------------
TrainSimulationManager* Traffic_GetMaxActiveTrainCount()
{
    return &g_TrainManager;
}

//----- (00431230) --------------------------------------------------------
uint8_t Railway_ToggleSignalByCoordinates(uint8_t gridX, uint8_t gridY)
{
    uint8_t result; // al
    uint8_t v3; // bl
    uint8_t y; // bl
    uint8_t i; // [esp+Bh] [ebp-1h]

    result = 33;
    v3 = 0;
    for (i = 0; g_TotalRailwayCheckpoints > v3; ++v3)
    {
        if (g_SecondaryRailwayCheckpoints[v3].tile.x == gridX && g_SecondaryRailwayCheckpoints[v3].tile.y == gridY)
        {
            result = 20;
            i = v3;
        }
    }
    if (result == 20)
    {
        y = g_SecondaryRailwayCheckpoints[i].routeId;
        switch (g_JunctionPropertiesTable[y].gameRoute.segmentType)
        {
        case 0:
            g_JunctionPropertiesTable[y].gameRoute.segmentType = 3;
            g_JunctionPropertiesTable[y + 1].gameRoute.segmentType = 3;
            break;
        case 3:
            g_JunctionPropertiesTable[y].gameRoute.segmentType = 0;
            g_JunctionPropertiesTable[y + 1].gameRoute.segmentType = 0;
            break;
        }
        Traffic_RenderSignalSprites(y);
        Traffic_RenderSignalSprites(y + 1);
        return 20;
    }
    return result;
}

//----- (004312F0) --------------------------------------------------------
uint8_t Traffic_RegisterIntersectionLight(uint8_t gridX, uint8_t gridY)
{
    if (g_TrafficLightCount >= 0x2C0u)
        sys_FatalEngineError(ERR_TOO_MANY_TRAFFIC_LIGHTS, 207, 0);
    g_JunctionPropertiesTable[0].tileX = gridX;
    g_JunctionPropertiesTable[0].tileY = gridY;
    g_TrafficLightTable[g_TrafficLightCount].gridX = gridX;
    g_TrafficLightTable[g_TrafficLightCount].gridY = gridY;
    g_TrafficLightTable[g_TrafficLightCount].initialPhase = g_TempDiscoveredLightZ;
    g_CurrentPathfindingNodeLength = 0;
    g_PathfindingBranchCount = 0;
    g_TrafficLightTable[g_TrafficLightCount].baseRouteIdx = g_iActiveRouteCount;
    g_TrafficLightCount++;
    Route_ScanGridPathRecursive(gridX, gridY);
    if (g_iActiveRouteCount + g_CurrentPathfindingNodeLength >= 88)
        sys_FatalEngineError(ERR_TOO_MANY_TRAFFIC_LIGHTS, 208, 0);
    g_PathfindingRoute[g_CurrentPathfindingNodeLength].pathCommand = 6;
    Route_CompilePathToLaneSegments();
    ++g_InitializationUnknown1;
    g_iActiveRouteCount += g_CurrentPathfindingNodeLength;
    return 20;
}

//----- (004313E0) --------------------------------------------------------
void Route_ScanGridPathRecursive(uint8_t gridX, uint8_t gridY)
{
    uint8_t branchCount;

    branchCount = 0;
    g_PathfindingBranchCount = 0;

    /* East */
    {
        bool hasLight;
        bool found;
        uint16_t i;
        uint16_t count;
        uint8_t z;

        hasLight = false;
        for (z = 0; z < 6; z++)
        {
            if (Map_QueryTileAttributes(2, (uint8_t)(gridX + 1), gridY, z))
            {
                hasLight = true;
                g_TempDiscoveredLightZ = z;
                z = 6;
            }
        }
        if (hasLight)
        {
            found = false;
            i = 0;
            count = g_TrafficLightCount;
            if (count)
            {
                while (!found)
                {
                    if (g_TrafficLightTable[i].gridX == (uint8_t)(gridX + 1) && g_TrafficLightTable[i].gridY == gridY)
                        found = true;
                    if (++i == count)
                        break;
                }
            }
            if (!found)
            {
                uint8_t step;
                uint8_t node;

                step = Route_CalculateStepDelta(4, (uint8_t)(gridX + 1), gridY);
                branchCount = 1;
                node = g_CurrentPathfindingNodeLength;
                g_PathfindingRoute[node].stepLength = step;
                g_PathfindingRoute[node].pathCommand = 4;
                g_CurrentPathfindingNodeLength++;
                Route_ScanGridPathRecursive(step + gridX, gridY);
            }
        }
    }

    /* South */
    {
        bool hasLight;
        bool found;
        uint16_t i;
        uint16_t count;
        uint8_t z;

        hasLight = false;
        for (z = 0; z < 6; z++)
        {
            if (Map_QueryTileAttributes(2, gridX, (uint8_t)(gridY + 1), z))
            {
                hasLight = true;
                g_TempDiscoveredLightZ = z;
                z = 6;
            }
        }
        if (hasLight)
        {
            found = false;
            i = 0;
            count = g_TrafficLightCount;
            if (count)
            {
                while (!found)
                {
                    if (g_TrafficLightTable[i].gridX == gridX && g_TrafficLightTable[i].gridY == (uint8_t)(gridY + 1))
                        found = true;
                    if (++i == count)
                        break;
                }
            }
            if (!found)
            {
                uint8_t step;
                uint8_t node;

                step = Route_CalculateStepDelta(1, gridX, (uint8_t)(gridY + 1));
                node = g_CurrentPathfindingNodeLength;
                g_PathfindingRoute[node].stepLength = step;
                g_PathfindingRoute[node].pathCommand = 1;
                g_CurrentPathfindingNodeLength++;
                branchCount++;
                Route_ScanGridPathRecursive(gridX, step + gridY);
            }
        }
    }

    /* West */
    {
        bool hasLight;
        bool found;
        uint16_t i;
        uint16_t count;
        uint8_t z;

        hasLight = false;
        for (z = 0; z < 6; z++)
        {
            if (Map_QueryTileAttributes(2, (uint8_t)(gridX - 1), gridY, z))
            {
                hasLight = true;
                g_TempDiscoveredLightZ = z;
                z = 6;
            }
        }
        if (hasLight)
        {
            found = false;
            i = 0;
            count = g_TrafficLightCount;
            if (count)
            {
                while (!found)
                {
                    if (g_TrafficLightTable[i].gridX == (uint8_t)(gridX - 1) && g_TrafficLightTable[i].gridY == gridY)
                        found = true;
                    if (++i == count)
                        break;
                }
            }
            if (!found)
            {
                uint8_t step;
                uint8_t node;

                step = Route_CalculateStepDelta(5, (uint8_t)(gridX - 1), gridY);
                node = g_CurrentPathfindingNodeLength;
                g_PathfindingRoute[node].stepLength = step;
                g_PathfindingRoute[node].pathCommand = 5;
                g_CurrentPathfindingNodeLength++;
                branchCount++;
                Route_ScanGridPathRecursive(gridX - step, gridY);
            }
        }
    }

    /* North */
    {
        bool hasLight;
        bool found;
        uint16_t i;
        uint16_t count;
        uint8_t z;

        hasLight = false;
        for (z = 0; z < 6; z++)
        {
            if (Map_QueryTileAttributes(2, gridX, (uint8_t)(gridY - 1), z))
            {
                hasLight = true;
                g_TempDiscoveredLightZ = z;
                z = 6;
            }
        }
        if (hasLight)
        {
            found = false;
            i = 0;
            count = g_TrafficLightCount;
            if (count)
            {
                while (!found)
                {
                    if (g_TrafficLightTable[i].gridX == gridX && g_TrafficLightTable[i].gridY == (uint8_t)(gridY - 1))
                        found = true;
                    if (++i == count)
                        break;
                }
            }
            if (!found)
            {
                uint8_t step;
                uint8_t node;

                step = Route_CalculateStepDelta(0, gridX, (uint8_t)(gridY - 1));
                node = g_CurrentPathfindingNodeLength;
                g_PathfindingRoute[node].stepLength = step;
                g_PathfindingRoute[node].pathCommand = 0;
                g_CurrentPathfindingNodeLength++;
                branchCount++;
                Route_ScanGridPathRecursive(gridX, gridY - step);
            }
        }
    }

    g_PathfindingBranchCount = branchCount;
}

/* Retail hoists the tileX/tileY argument conversions out of the z loop in
 * Route_ScanJunctionApproach, which only happens for inlined helper parameters. */
static __inline bool Route_FindTrafficLightZ(uint8_t x, uint8_t y)
{
    bool hasLight;
    uint8_t z;

    hasLight = false;
    for (z = 0; z < 6; z++)
    {
        if (Map_QueryTileAttributes(2, x, y, z))
        {
            hasLight = true;
            g_TempDiscoveredLightZ = z;
            z = 6;
        }
    }
    return hasLight;
}

static __inline void Route_ScanJunctionApproach(uint8_t junctionType)
{
    uint8_t pos;

    switch (junctionType)
    {
    case 10:
        for (pos = g_JunctionPropertiesTable[0].tileX + 1; g_JunctionPropertiesTable[0].tileX + 10 > pos; pos++)
        {
            if (Route_FindTrafficLightZ(pos, g_JunctionPropertiesTable[0].tileY))
            {
                Route_ScanGridPathRecursive(pos, g_JunctionPropertiesTable[0].tileY - 1);
                break;
            }
        }
        break;
    case 11:
        for (pos = g_JunctionPropertiesTable[0].tileY + 1; g_JunctionPropertiesTable[0].tileY + 10 > pos; pos++)
        {
            if (Route_FindTrafficLightZ(g_JunctionPropertiesTable[0].tileX, pos))
            {
                Route_ScanGridPathRecursive(g_JunctionPropertiesTable[0].tileX - 1, pos);
                break;
            }
        }
        break;
    }
}

//----- (00431820) --------------------------------------------------------
uint8_t Route_CompilePathToLaneSegments()
{
    uint8_t templateIdx;
    uint8_t junctionType;
    uint8_t i;
    bool matched;

    junctionType = 5;
    for (templateIdx = 0; templateIdx < 11; templateIdx++)
    {
        matched = true;
        for (i = 0; g_CurrentPathfindingNodeLength > i; i++)
        {
            if (g_IntersectionTemplates[templateIdx].pathMatchSequence[i] != g_PathfindingRoute[i].pathCommand)
                matched = false;
        }
        if (matched == true)
        {
            junctionType = g_IntersectionTemplates[templateIdx].junctionTypeId;
            if (junctionType == 5 && g_PathfindingBranchCount == 1)
            {
                junctionType = 6;
                templateIdx++;
            }
            g_ActiveIntersectionTemplateIdx = templateIdx;
            templateIdx = 11;
        }
    }
    switch (junctionType)
    {
    case 0u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].currentY;
        break;
    case 1u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[2].targetY;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].currentY;
        g_PathfindingRoute[2].currentY = g_PathfindingRoute[2].altY - 1;
        break;
    case 2u:
        --g_PathfindingRoute[0].targetY;
        --g_PathfindingRoute[1].targetX;
        g_PathfindingRoute[0].currentY = g_PathfindingRoute[0].altY - 1;
        g_PathfindingRoute[1].currentX = g_PathfindingRoute[1].altX - 1;
        break;
    case 3u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[2].targetX;
        --g_PathfindingRoute[0].currentX;
        g_PathfindingRoute[1].currentY = g_PathfindingRoute[1].altY - 1;
        g_PathfindingRoute[2].currentX = g_PathfindingRoute[2].altX - 1;
        break;
    case 4u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].currentY;
        break;
    case 5u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].currentY;
        break;
    case 6u:
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].currentY;
        break;
    case 7u:
        --g_PathfindingRoute[0].targetY;
        --g_PathfindingRoute[1].targetX;
        --g_PathfindingRoute[0].currentY;
        --g_PathfindingRoute[1].currentX;
        break;
    case 8u:
        --g_PathfindingRoute[0].targetY;
        --g_PathfindingRoute[0].currentY;
        --g_PathfindingRoute[1].currentX;
        break;
    case 10:
        Route_ScanJunctionApproach(10);
        --g_PathfindingRoute[0].targetY;
        --g_PathfindingRoute[0].currentY;
        --g_PathfindingRoute[1].targetY;
        --g_PathfindingRoute[1].currentY;
        g_PathfindingRoute[1].pathCommand = 3;
        break;
    case 11:
        Route_ScanJunctionApproach(11);
        --g_PathfindingRoute[0].targetX;
        --g_PathfindingRoute[0].currentX;
        --g_PathfindingRoute[1].targetX;
        --g_PathfindingRoute[1].currentX;
        g_PathfindingRoute[1].pathCommand = 1;
        break;
    default:
        sys_FatalEngineError(ERR_UNRECOGNIZED_JUNCTION, 0, 0);
        break;
    }
    Traffic_RegisterGridJunctions(junctionType);
    i = 0;
    if (g_CurrentPathfindingNodeLength)
    {
        do
        {
            switch (g_IntersectionTemplates[g_ActiveIntersectionTemplateIdx].laneOutputCommands[i])
            {
            case 0:
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.laneOrientationAxis = 0;
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.segmentType = 0;
                break;
            case 1:
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.laneOrientationAxis = 1;
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.segmentType = 0;
                break;
            case 2:
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.laneOrientationAxis = 2;
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.segmentType = 3;
                break;
            case 3:
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.laneOrientationAxis = 3;
                g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.segmentType = 3;
                break;
            default:
                break;
            }
            if (g_PathfindingRoute[i].isActive)
            {
                g_PathfindingRoute[i].currentX = g_PathfindingRoute[i].targetX;
                g_PathfindingRoute[i].currentY = g_PathfindingRoute[i].targetY;
                g_PathfindingRoute[i].currentZ = g_PathfindingRoute[i].targetZ;
            }
            g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.xCoordinate = g_PathfindingRoute[i].currentX;
            g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.yCoordinate = g_PathfindingRoute[i].currentY;
            g_JunctionPropertiesTable[g_iActiveRouteCount + i].gameRoute.zCoordinate = g_PathfindingRoute[i].currentZ;
            i++;
        } while (g_CurrentPathfindingNodeLength > i);
    }
    Traffic_ActivateRouteSegments(junctionType);
    return 20;
}

//----- (00432030) --------------------------------------------------------
void Traffic_RegisterGridJunctions(char junctionType)
{
    uint8_t x;
    uint8_t y;
    uint8_t z;

    if (junctionType == 11 || junctionType == 10)
    {
        for (x = g_PathfindingRoute[0].currentX; x <= g_PathfindingRoute[1].altX; x++)
        {
            for (y = g_PathfindingRoute[0].currentY; y <= g_PathfindingRoute[1].altY; y++)
            {
                for (z = 0; z < 6; z++)
                {
                    if (Map_QueryTileAttributes(1, x, y, z) && Map_QueryTileAttributes(8, x, y, z))
                    {
                        g_MapTrackObjectRegistryTable[g_TotalMapTrackObjectsCount].tileX = x;
                        x = g_PathfindingRoute[1].altX + 1;
                        g_MapTrackObjectRegistryTable[g_TotalMapTrackObjectsCount].tileY = y;
                        y = g_PathfindingRoute[1].altY + 1;
                        g_MapTrackObjectRegistryTable[g_TotalMapTrackObjectsCount].tileZ = z;
                        z = 6;
                        g_MapTrackObjectRegistryTable[g_TotalMapTrackObjectsCount++].activeRouteId = g_iActiveRouteCount;
                    }
                }
            }
        }
    }
}

//----- (00432180) --------------------------------------------------------
uint8_t Route_CalculateStepDelta(uint8_t direction, uint8_t startX, uint8_t startY)
{
    uint8_t z;
    uint8_t found;
    uint8_t lightFound;
    uint8_t originY;
    uint8_t originX;
    uint8_t prevAttr;
    uint8_t routeState;
    uint8_t delta;
    uint8_t attr;
    uint16_t i;
    uint8_t haveAttr;

    delta = 0;
    originX = startX;
    originY = startY;
    haveAttr = 0;
    routeState = 0;
    prevAttr = 0;
    g_PathfindingRoute[g_CurrentPathfindingNodeLength].isActive = 0;
    while (1)
    {
        lightFound = 0;
        for (z = 0; z < 6; z++)
        {
            if (Map_QueryTileAttributes(2, startX, startY, z))
            {
                lightFound = 1;
                g_TempDiscoveredLightZ = z;
                z = 6;
            }
        }
        found = 0;
        if (!lightFound)
            break;
        i = 0;
        if (g_TrafficLightCount)
        {
            while (!found)
            {
                if (g_TrafficLightTable[i].gridX == startX && g_TrafficLightTable[i].gridY == startY)
                    found = 1;
                if (++i == g_TrafficLightCount)
                    break;
            }
        }
        if (found)
            break;
        g_TrafficLightTable[g_TrafficLightCount].gridX = startX;
        g_TrafficLightTable[g_TrafficLightCount].gridY = startY;
        g_TrafficLightTable[g_TrafficLightCount].initialPhase = g_TempDiscoveredLightZ;
        g_TrafficLightTable[g_TrafficLightCount].baseRouteIdx = g_iActiveRouteCount + g_CurrentPathfindingNodeLength;
        if (Map_QueryTileAttributes(3, startX, startY, g_TempDiscoveredLightZ))
        {
            if (!routeState)
            {
                g_PathfindingRoute[g_CurrentPathfindingNodeLength].currentX = startX;
                g_PathfindingRoute[g_CurrentPathfindingNodeLength].currentY = startY;
                g_PathfindingRoute[g_CurrentPathfindingNodeLength].currentZ = g_TempDiscoveredLightZ;
                routeState = 1;
            }
            if (!haveAttr)
            {
                haveAttr = 1;
                prevAttr = Map_QueryTileAttributes(4, startX, startY, g_TempDiscoveredLightZ);
            }
            else
            {
                attr = Map_QueryTileAttributes(4, startX, startY, g_TempDiscoveredLightZ);
                if (attr != prevAttr)
                {
                    g_PathfindingRoute[g_CurrentPathfindingNodeLength].isActive = 1;
                    g_PathfindingRoute[g_CurrentPathfindingNodeLength].targetX = startX;
                    g_PathfindingRoute[g_CurrentPathfindingNodeLength].targetY = startY;
                    g_PathfindingRoute[g_CurrentPathfindingNodeLength].targetZ = g_TempDiscoveredLightZ;
                    prevAttr = attr;
                }
            }
        }
        else if (routeState == 1)
        {
            g_PathfindingRoute[g_CurrentPathfindingNodeLength].altX = startX;
            g_PathfindingRoute[g_CurrentPathfindingNodeLength].altY = startY;
            g_PathfindingRoute[g_CurrentPathfindingNodeLength].controlMode = g_TempDiscoveredLightZ;
            routeState = 2;
        }
        g_TrafficLightCount++;
        switch (direction)
        {
        case 0:
            startY--;
            break;
        case 1:
            startY++;
            break;
        case 4:
            startX++;
            break;
        case 5:
            startX--;
            break;
        default:
            break;
        }
    }
    switch (direction)
    {
    case 0:
        delta = originY - startY;
        break;
    case 1:
        delta = startY - originY;
        break;
    case 4:
        delta = startX - originX;
        break;
    case 5:
        delta = originX - startX;
        break;
    default:
        break;
    }
    if (routeState == 1)
    {
        g_PathfindingRoute[g_CurrentPathfindingNodeLength].altX = startX;
        g_PathfindingRoute[g_CurrentPathfindingNodeLength].altY = startY;
        g_PathfindingRoute[g_CurrentPathfindingNodeLength].controlMode = g_TempDiscoveredLightZ;
    }
    return delta;
}

//----- (004324E0) --------------------------------------------------------
void Traffic_ActivateRouteSegments(uint8_t junctionType)
{
    uint16_t poleSprite;
    uint8_t routeId;
    uint8_t nodeIndex;

    nodeIndex = 0;
    if (g_CurrentPathfindingNodeLength)
    {
        poleSprite = g_TrafficSprite_PoleEW;
        do
        {
            routeId = (uint8_t)(g_iActiveRouteCount + nodeIndex);
            /* Metadata is in slot N; its signal assets are in slot N + 1. */
            g_JunctionPropertiesTable[routeId + 1].junctionGroupId = g_InitializationUnknown1;
            g_JunctionPropertiesTable[routeId].gameRoute.length = junctionType;
            g_JunctionPropertiesTable[routeId].gameRoute.directionOrientation = 0;
            g_JunctionPropertiesTable[routeId].gameRoute.coordinateData = 12;
            g_JunctionPropertiesTable[routeId + 1].currentPhaseTicks = 0;
            g_JunctionPropertiesTable[routeId + 1].spriteBase = 0;
            switch (g_JunctionPropertiesTable[routeId].gameRoute.laneOrientationAxis)
            {
            case 0u:
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x220000,
                    g_JunctionCardinalAngleSouth & 0x3FF,
                    g_TrafficSprite_PoleN);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x370000);
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x3FFFFF,
                    g_JunctionCardinalAngleSouth & 0x3FF,
                    g_TrafficSprite_PoleS);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x370000);
                poleSprite = g_TrafficSprite_PoleEW;
                break;
            case 1u:
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x220000,
                    g_JunctionCardinalAngleNorth & 0x3FF,
                    g_TrafficSprite_PoleN);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x80000);
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x3FFFFF,
                    g_JunctionCardinalAngleNorth & 0x3FF,
                    g_TrafficSprite_PoleS);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x80000);
                poleSprite = g_TrafficSprite_PoleEW;
                break;
            case 2u:
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x220000,
                    g_JunctionCardinalAngleWest & 0x3FF,
                    poleSprite);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000);
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x3FFFFF,
                    g_JunctionCardinalAngleWest & 0x3FF,
                    g_TrafficSprite_PoleS);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x370000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000);
                poleSprite = g_TrafficSprite_PoleEW;
                break;
            case 3u:
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x220000,
                    g_JunctionCardinalAngleEast & 0x3FF,
                    poleSprite);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    &g_JunctionPropertiesTable[routeId + 1].visualAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000);
                RenderState_Initialize(
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate << 22) + 0x3FFFFF,
                    g_JunctionCardinalAngleEast & 0x3FF,
                    g_TrafficSprite_PoleS);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT,
                    routeId,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    &g_JunctionPropertiesTable[routeId + 1].lightAsset,
                    (g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate << 22) + 0x80000,
                    (g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate << 22) + 0x3F0000);
                poleSprite = g_TrafficSprite_PoleEW;
                break;
            default:
                break;
            }
            if (g_WorldGridTileMapArray[g_JunctionPropertiesTable[routeId].gameRoute.zCoordinate]
                [g_JunctionPropertiesTable[routeId].gameRoute.yCoordinate]
                [g_JunctionPropertiesTable[routeId].gameRoute.xCoordinate] & 0x80)
                g_JunctionPropertiesTable[routeId + 1].visualAsset.groundZ -= 0x400000;
            if (junctionType > 9u)
            {
                Traffic_SetSpriteIdAndInfo(&g_JunctionPropertiesTable[routeId + 1].visualAsset, poleSprite);
                poleSprite = g_TrafficSprite_PoleEW;
                g_JunctionPropertiesTable[routeId].gameRoute.segmentType = 0;
            }
            ++nodeIndex;
        } while (nodeIndex < g_CurrentPathfindingNodeLength);
    }
}

//----- (00432A00) --------------------------------------------------------
uint8_t Railway_ScanAndCompileMapTracks()
{
    uint16_t i;
    uint8_t result;
    uint16_t gridY;
    uint16_t gridX;
    uint8_t startZ;
    bool found;
    uint16_t count;

    result = 30;
    gridY = 0;
    g_TrafficExclusionCount = 0;
    g_TotalRegisteredLights = 0;
    g_ActiveTrainCount = 0;
    g_TotalRailwayJunctions = 0;
    g_TotalTrainStations = 0;
    g_TotalRailwaySignals = 0;
    do
    {
        for (gridX = 0; gridX < 256; gridX++)
        {
            for (startZ = 0; startZ < 6; startZ++)
            {
                if (Map_QueryTileAttributes(1, gridX, gridY, startZ))
                {
                    count = g_TrafficExclusionCount;
                    found = false;
                    i = 0;
                    if (count)
                    {
                        while (!found)
                        {
                            if (g_TrafficExclusionList[i].x == (uint8_t)gridX && g_TrafficExclusionList[i].y == (uint8_t)gridY
                                && g_TrafficExclusionList[i].z == startZ)
                                found = true;
                            if (++i == count)
                                break;
                        }
                    }
                    if (!found)
                    {
                        result = Railway_CompileTrackLoop((uint8_t)gridX, (uint8_t)gridY, startZ);
                        startZ = 6;
                        if (result == 20)
                        {
                            g_TotalRegisteredLights++;
                            g_TotalRailwaySignals++;
                        }
                        else
                        {
                            gridX = 256;
                            gridY = 256;
                        }
                    }
                }
            }
        }
        gridY++;
    } while (gridY < 256);
    if (result == 20)
        g_TrainManager.activeTrainCount = g_ActiveTrainCount;
    else
        g_TrainManager.activeTrainCount = 0;
    return result;
}

//----- (00432B60) --------------------------------------------------------
uint8_t Railway_CompileTrackLoop(uint8_t startX, uint8_t startY, uint8_t startZ)
{
    uint16_t exclusionIndex;
    uint8_t checkpointIndex;
    uint8_t stationIndex;
    uint8_t objectIndex;
    uint8_t junctionIndex;
    uint8_t matchIndex;
    uint8_t foundJunction;
    bool found;
    bool routeFound;
    bool started;
    uint8_t loopX;
    uint8_t loopY;
    uint8_t routeId;
    bool foundSegment;
    bool trainStart;
    uint8_t loopZ;
    uint8_t checkpointState;
    uint8_t stationJunction;
    uint8_t stationState;
    uint8_t result;
    uint8_t tileType;
    uint8_t direction;

    loopX = 0xFF;
    loopY = 0xFF;
    loopZ = 0xFF;
    result = 20;
    direction = 3;
    started = 0;
    foundSegment = 0;
    checkpointState = 1;
    stationState = 1;
    stationJunction = 0;
    trainStart = 0;
    while (loopX != startX || loopY != startY || loopZ != startZ)
    {
        if (!started)
        {
            loopX = startX;
            loopY = startY;
            loopZ = startZ;
            started = 1;
        }
        if (g_TrafficExclusionCount >= 0x370u)
            sys_FatalEngineError(ERR_RAILWAY_TRACK_INVALID, 142, 0);
        exclusionIndex = g_TrafficExclusionCount++;
        g_TrafficExclusionList[exclusionIndex].x = startX;
        g_TrafficExclusionList[exclusionIndex].y = startY;
        g_TrafficExclusionList[exclusionIndex].z = startZ;
        switch (direction)
        {
        case 1:
        case 2:
        case 3:
            direction = 6;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ + 1))
                direction = 11;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ + 1))
                direction = 8;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ - 1))
                direction = 10;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ - 1))
                direction = 7;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ))
                direction = 9;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ))
                direction = 12;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ - 1))
                direction = 1;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ + 1))
                direction = 2;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ))
                direction = 3;
            if (direction == 6)
                result = 30;
            break;
        case 4:
        case 5:
        case 6:
            direction = 3;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ + 1))
                direction = 8;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ + 1))
                direction = 11;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ - 1))
                direction = 7;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ - 1))
                direction = 10;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ))
                direction = 12;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ))
                direction = 9;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ - 1))
                direction = 4;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ + 1))
                direction = 5;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ))
                direction = 6;
            if (direction == 3)
                result = 30;
            break;
        case 7:
        case 8:
        case 9:
            direction = 12;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ + 1))
                direction = 5;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ + 1))
                direction = 2;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ - 1))
                direction = 4;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ - 1))
                direction = 1;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ))
                direction = 3;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ))
                direction = 6;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ - 1))
                direction = 7;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ + 1))
                direction = 8;
            if (Map_QueryTileAttributes(1, startX, startY - 1, startZ))
                direction = 9;
            if (direction == 12)
                result = 30;
            break;
        case 10:
        case 11:
        case 12:
            direction = 9;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ + 1))
                direction = 5;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ + 1))
                direction = 2;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ - 1))
                direction = 4;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ - 1))
                direction = 1;
            if (Map_QueryTileAttributes(1, startX + 1, startY, startZ))
                direction = 3;
            if (Map_QueryTileAttributes(1, startX - 1, startY, startZ))
                direction = 6;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ - 1))
                direction = 10;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ + 1))
                direction = 11;
            if (Map_QueryTileAttributes(1, startX, startY + 1, startZ))
                direction = 12;
            if (direction == 9)
                result = 30;
            break;
        default:
            break;
        }
        if (result == 20)
        {
            switch (direction)
            {
            case 1:
                ++startX;
                --startZ;
                break;
            case 2:
                ++startX;
                ++startZ;
                break;
            case 3:
                ++startX;
                break;
            case 4:
                --startX;
                --startZ;
                break;
            case 5:
                --startX;
                ++startZ;
                break;
            case 6:
                --startX;
                break;
            case 7:
                --startY;
                --startZ;
                break;
            case 8:
                --startY;
                ++startZ;
                break;
            case 9:
                --startY;
                break;
            case 10:
                ++startY;
                --startZ;
                break;
            case 11:
                ++startY;
                ++startZ;
                break;
            case 12:
                ++startY;
                break;
            default:
                break;
            }
        }
        if (result == 20)
        {
            tileType = Map_QueryTileAttributes(6, startX, startY, startZ);
            switch (tileType)
            {
            case 2:
                switch (checkpointState)
                {
                case 1:
                    checkpointIndex = g_TotalRailwayCheckpoints;
                    checkpointState = 2;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.x = startX;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.y = startY;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.z = startZ;
                    break;
                case 2:
                    routeFound = 0;
                    routeId = 0;
                    for (objectIndex = 0; objectIndex != g_TotalMapTrackObjectsCount && !routeFound; ++objectIndex)
                    {
                        if (g_MapTrackObjectRegistryTable[objectIndex].tileX == startX
                            && g_MapTrackObjectRegistryTable[objectIndex].tileY == startY)
                        {
                            routeFound = 1;
                            routeId = g_MapTrackObjectRegistryTable[objectIndex].activeRouteId;
                        }
                    }
                    checkpointState = 3;
                    g_SecondaryRailwayCheckpoints[g_TotalRailwayCheckpoints].routeId = routeId;
                    ++g_TotalRailwayCheckpoints;
                    break;
                case 3:
                    checkpointIndex = g_TotalRailwayCheckpoints;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.x = startX;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.y = startY;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].tile.z = startZ;
                    ++g_TotalRailwayCheckpoints;
                    g_SecondaryRailwayCheckpoints[checkpointIndex].routeId = g_SecondaryRailwayCheckpoints[checkpointIndex - 1].routeId;
                    checkpointState = 1;
                    break;
                default:
                    break;
                }
                break;
            case 3:
                switch (stationState)
                {
                case 1:
                    stationIndex = g_TotalTrainStations;
                    stationState = 2;
                    g_TrainStationTable[stationIndex].tile.x = startX;
                    g_TrainStationTable[stationIndex].tile.y = startY;
                    g_TrainStationTable[stationIndex].tile.z = startZ;
                    break;
                case 2:
                    found = 0;
                    for (junctionIndex = 0; junctionIndex != g_TotalRailwayJunctions && !found; ++junctionIndex)
                    {
                        if (g_RailwayJunctionTable[junctionIndex].tile.x == startX
                            && g_RailwayJunctionTable[junctionIndex].tile.y == startY)
                            found = 1;
                    }
                    if (found)
                    {
                        found = 0;
                        foundJunction = 0;
                        for (matchIndex = 0; matchIndex != g_TotalRailwayJunctions && !found; ++matchIndex)
                        {
                            if (g_RailwayJunctionTable[matchIndex].tile.x == startX
                                && g_RailwayJunctionTable[matchIndex].tile.y == startY)
                            {
                                found = 1;
                                foundJunction = matchIndex;
                            }
                        }
                        stationJunction = foundJunction;
                    }
                    else
                    {
                        stationJunction = g_TotalRailwayJunctions;
                        g_RailwayJunctionTable[g_TotalRailwayJunctions].tile.x = startX;
                        g_RailwayJunctionTable[g_TotalRailwayJunctions].tile.y = startY;
                        g_RailwayJunctionTable[g_TotalRailwayJunctions].tile.z = startZ;
                        g_RailwayJunctionTable[g_TotalRailwayJunctions].switchStateFlags = 0;
                        ++g_TotalRailwayJunctions;
                    }
                    stationState = 3;
                    g_TrainStationTable[g_TotalTrainStations].associatedJunctionId = stationJunction;
                    ++g_TotalTrainStations;
                    break;
                case 3:
                    stationIndex = g_TotalTrainStations;
                    stationState = 1;
                    g_TrainStationTable[stationIndex].tile.x = startX;
                    g_TrainStationTable[stationIndex].tile.y = startY;
                    g_TrainStationTable[stationIndex].tile.z = startZ;
                    g_TrainStationTable[stationIndex].associatedJunctionId = stationJunction;
                    ++g_TotalTrainStations;
                    break;
                default:
                    break;
                }
                break;
            case 7:
                trainStart = 1;
            case 6:
                g_RailwaySegmentTable[g_RailwaySegmentCount].x = startX;
                g_RailwaySegmentTable[g_RailwaySegmentCount].y = startY;
                g_RailwaySegmentTable[g_RailwaySegmentCount].z = startZ;
                g_RailwaySegmentTable[g_RailwaySegmentCount].lineId = g_TotalRegisteredLights;
                g_RailwaySegmentTable[g_RailwaySegmentCount].headingDirection = direction;
                g_RailwaySegmentTable[g_RailwaySegmentCount].trackType = 0;
                g_RailwaySegmentTable[g_RailwaySegmentCount].layoutSequenceId = g_TotalRailwaySignals;
                if (trainStart)
                {
                    if (g_ActiveTrainCount >= 6u)
                        sys_FatalEngineError(ERR_TOO_MANY_TRAINS, 142, 0);
                    g_TrainManager.trainLineDirections[g_ActiveTrainCount] = direction;
                    g_TrainManager.trainStartX[g_ActiveTrainCount] = startX;
                    g_TrainManager.trainStartY[g_ActiveTrainCount] = startY;
                    g_TrainManager.trainStartZ[g_ActiveTrainCount] = startZ;
                    trainStart = 0;
                    g_TrainManager.trainExclusionIndices[g_ActiveTrainCount] = g_RailwaySegmentCount;
                    ++g_ActiveTrainCount;
                }
                foundSegment = 1;
                ++g_RailwaySegmentCount;
                break;
            default:
                break;
            }
        }
        if (result != 20)
            break;
    }
    if (!foundSegment && result == 20)
    {
        result = 34;
        sys_FatalEngineError(ERR_NO_STATION_FOUND_ON_TRACK, 0, 0);
    }
    return result;
}
// 432C82: variable 'v3' is possibly undefined

//----- (004336D0) --------------------------------------------------------
uint8_t Junction_ForceSignalWithTimeout(uint8_t actionType)
{
    uint8_t i;
    uint8_t junctionGroupId;

    i = g_TriggeredSegmentIdx;
    junctionGroupId = g_JunctionPropertiesTable[i + 1].junctionGroupId;
    if (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId)
    {
        do
        {
            if (!i)
                break;
            --i;
        } while (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId);
    }
    if (g_JunctionPropertiesTable[i + 1].junctionGroupId == junctionGroupId)
    {
        do
        {
            g_JunctionPropertiesTable[i].gameRoute.directionOrientation = 3;
            g_JunctionPropertiesTable[i + 1].overrideHoldTimer = 50;
            switch (actionType)
            {
            case 0:
                g_JunctionPropertiesTable[i].gameRoute.segmentType = 2;
                break;
            case 1:
                g_JunctionPropertiesTable[i].gameRoute.segmentType = 1;
                break;
            case 2:
                g_JunctionPropertiesTable[i].gameRoute.segmentType = 5;
                break;
            case 3:
                g_JunctionPropertiesTable[i].gameRoute.segmentType = 0;
                break;
            default:
                break;
            }
            g_JunctionPropertiesTable[i + 1].currentPhaseTicks = 12;
            g_JunctionPropertiesTable[i + 1].spriteBase = 0;
            Traffic_RenderSignalSprites(i);
            i++;
        } while (g_JunctionPropertiesTable[i + 1].junctionGroupId == g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId);
    }
    return 20;
}

//----- (00433800) --------------------------------------------------------
uint8_t Junction_SetIntersectionGroupState(uint8_t scriptSubOpcode)
{
    uint8_t i;
    uint8_t junctionGroupId;
    uint8_t directionOrientation;

    i = g_TriggeredSegmentIdx;
    junctionGroupId = g_JunctionPropertiesTable[i + 1].junctionGroupId;
    if (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId)
    {
        do
        {
            if (!i)
                break;
            --i;
        } while (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId);
    }
    if (g_JunctionPropertiesTable[i + 1].junctionGroupId == junctionGroupId)
    {
        do
        {
            directionOrientation = g_JunctionPropertiesTable[i].gameRoute.directionOrientation;
            if (scriptSubOpcode + directionOrientation > 3)
                g_JunctionPropertiesTable[i].gameRoute.directionOrientation = 3;
            else
                g_JunctionPropertiesTable[i].gameRoute.directionOrientation = directionOrientation + scriptSubOpcode;
            switch (scriptSubOpcode)
            {
            case 0:
                g_JunctionPropertiesTable[i + 1].currentPhaseTicks = g_TrafficPhaseTimer;
                if (g_JunctionPropertiesTable[i].gameRoute.length < 9)
                {
                    if (g_JunctionPropertiesTable[i].gameRoute.laneOrientationAxis == 0
                        || g_JunctionPropertiesTable[i].gameRoute.laneOrientationAxis == 1)
                        g_JunctionPropertiesTable[i].gameRoute.segmentType = g_TrafficCycleStep;
                    else
                        g_JunctionPropertiesTable[i].gameRoute.segmentType = g_TrafficSecondaryCycleStep;
                }
                else
                {
                    g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = 0;
                }
                g_JunctionPropertiesTable[i + 1].spriteBase = 0;
                break;
            case 3:
                g_JunctionPropertiesTable[i + 1].currentPhaseTicks = 12;
                g_JunctionPropertiesTable[i + 1].spriteBase = 0;
                if (g_JunctionPropertiesTable[i].gameRoute.length > 9)
                    g_JunctionPropertiesTable[i].gameRoute.segmentType = 3;
                break;
            }
            Traffic_RenderSignalSprites(i);
            i++;
        } while (g_JunctionPropertiesTable[i + 1].junctionGroupId == g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId);
    }
    return 20;
}

//----- (00433990) --------------------------------------------------------
uint8_t Traffic_SetIntersectionGroupState(uint8_t overrideMode)
{
    uint8_t i;
    uint8_t junctionGroupId;

    i = g_TriggeredSegmentIdx;
    junctionGroupId = g_JunctionPropertiesTable[i + 1].junctionGroupId;
    if (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId)
    {
        do
        {
            if (!i)
                break;
            --i;
        } while (g_JunctionPropertiesTable[i].junctionGroupId == junctionGroupId);
    }
    if (g_JunctionPropertiesTable[i + 1].junctionGroupId == junctionGroupId)
    {
        do
        {
            g_JunctionPropertiesTable[i].gameRoute.directionOrientation = overrideMode;
            switch (overrideMode)
            {
            case 0:
                g_JunctionPropertiesTable[i + 1].currentPhaseTicks = g_TrafficPhaseTimer;
                if (g_JunctionPropertiesTable[i].gameRoute.length < 9)
                {
                    if (g_JunctionPropertiesTable[i].gameRoute.laneOrientationAxis != 0
                        && g_JunctionPropertiesTable[i].gameRoute.laneOrientationAxis != 1)
                        g_JunctionPropertiesTable[i].gameRoute.segmentType = g_TrafficSecondaryCycleStep;
                    else
                        g_JunctionPropertiesTable[i].gameRoute.segmentType = g_TrafficCycleStep;
                }
                else
                {
                    g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = 0;
                }
                g_JunctionPropertiesTable[i + 1].spriteBase = 0;
                break;
            case 3:
                g_JunctionPropertiesTable[i + 1].currentPhaseTicks = 12;
                g_JunctionPropertiesTable[i + 1].spriteBase = 0;
                if (g_JunctionPropertiesTable[i].gameRoute.length > 9)
                    g_JunctionPropertiesTable[i].gameRoute.segmentType = 3;
                break;
            }
            Traffic_RenderSignalSprites(i);
            i++;
        } while (g_JunctionPropertiesTable[i + 1].junctionGroupId == g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].junctionGroupId);
    }
    return 20;
}

//----- (00433B00) --------------------------------------------------------
uint8_t Traffic_SetSingleSignalState(uint8_t orientation)
{
    uint8_t result;

    result = 20;
    if (orientation > 3)
    {
        result = 26;
        goto done;
    }
    {
        g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.directionOrientation = orientation;
        switch (orientation)
        {
        case 0:
            g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].currentPhaseTicks = g_TrafficPhaseTimer;
            if (g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.length < 9)
            {
                if (g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.laneOrientationAxis != 0
                    && g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.laneOrientationAxis != 1)
                    g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = g_TrafficSecondaryCycleStep;
                else
                    g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = g_TrafficCycleStep;
            }
            else
            {
                g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = 0;
            }
            g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].spriteBase = 0;
            break;
        case 3:
            g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].currentPhaseTicks = 12;
            g_JunctionPropertiesTable[g_TriggeredSegmentIdx + 1].spriteBase = 0;
            if (g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.length > 9)
                g_JunctionPropertiesTable[g_TriggeredSegmentIdx].gameRoute.segmentType = 3;
            break;
        }
        Traffic_RenderSignalSprites(g_TriggeredSegmentIdx);
    }
done:
    return result;
}

//----- (00433BC0) --------------------------------------------------------
bool Railway_IsSegmentAtCoordinates(uint8_t tileX, uint8_t tileY)
{
    uint8_t i = 0;
    bool found = 0;

    while (i != g_RailwaySegmentCount && !found)
    {
        if (g_RailwaySegmentTable[i].x == tileX && g_RailwaySegmentTable[i].y == tileY)
            found = 1;
        i++;
    }
    return found;
}

//----- (00433C10) --------------------------------------------------------
uint8_t Railway_GetStationIndexAtCoordinates(uint8_t tileX, uint8_t tileY)
{
    bool found;
    uint8_t i;
    uint8_t result;

    found = 0;
    i = 0;
    result = -1;
    while (i != g_TotalTrainStations && !found)
    {
        if (g_TrainStationTable[i].tile.x == tileX && g_TrainStationTable[i].tile.y == tileY)
        {
            found = 1;
            result = i;
        }
        i++;
    }
    return result;
}

//----- (00433C60) --------------------------------------------------------
bool Railway_IsStationJunctionSwitchActive(uint8_t stationIdx)
{
    uint8_t result = 0;
    if (g_RailwayJunctionTable[g_TrainStationTable[stationIdx].associatedJunctionId].switchStateFlags == 1)
        result = 1;
    return result;
}

//----- (00433C90) --------------------------------------------------------
uint8_t Railway_ToggleStationJunctionSwitch(uint8_t stationIdx)
{
    uint8_t result;
    uint8_t junctionId;

    result = 0;
    junctionId = g_TrainStationTable[stationIdx].associatedJunctionId;
    if (junctionId < g_TotalRailwayJunctions)
    {
        switch (g_RailwayJunctionTable[junctionId].switchStateFlags)
        {
        case 0:
            g_RailwayJunctionTable[junctionId].switchStateFlags = 1;
            break;
        case 1:
            g_RailwayJunctionTable[junctionId].switchStateFlags = 0;
            break;
        }
        result = 1;
    }
    return result;
}

//----- (00433CE0) --------------------------------------------------------
uint8_t Railway_GetSegmentTrackType(uint8_t segmentIdx)
{
    uint8_t result;
    uint8_t trackType;

    result = 0;
    if (segmentIdx < g_RailwaySegmentCount)
    {
        trackType = g_RailwaySegmentTable[segmentIdx].trackType;
        result = trackType;
    }
    return result;
}

//----- (00433D00) --------------------------------------------------------
uint8_t Railway_ToggleSegmentTrackType(uint8_t segmentIdx)
{
    uint8_t result;

    result = 0;
    if (segmentIdx < g_RailwaySegmentCount)
    {
        switch (g_RailwaySegmentTable[segmentIdx].trackType)
        {
        case 0:
            g_RailwaySegmentTable[segmentIdx].trackType = 1;
            break;
        case 1:
            g_RailwaySegmentTable[segmentIdx].trackType = 0;
            break;
        }
        result = 1;
    }
    return result;
}

//----- (00433D40) --------------------------------------------------------
uint8_t Railway_GetNextSegmentIndex(uint8_t currentSegmentIdx)
{
    if (g_RailwaySegmentTable[currentSegmentIdx + 1].layoutSequenceId == g_RailwaySegmentTable[currentSegmentIdx].layoutSequenceId
        && currentSegmentIdx - g_RailwaySegmentCount != -1)
    {
        return currentSegmentIdx + 1;
    }
    if (currentSegmentIdx)
    {
        do
        {
            if (g_RailwaySegmentTable[currentSegmentIdx - 1].layoutSequenceId != g_RailwaySegmentTable[currentSegmentIdx].layoutSequenceId)
                break;
            --currentSegmentIdx;
        } while (currentSegmentIdx);
    }
    return currentSegmentIdx;
}

//----- (00433DA0) --------------------------------------------------------
void Traffic_RenderSignalSprites(uint8_t junctionId)
{
    const uint8_t priority = g_JunctionTypePriorityLUT[2 * g_JunctionPropertiesTable[junctionId].gameRoute.segmentType];

    switch (priority)
    {
    case 0:
        Traffic_SetSpriteIdAndInfo(
            &g_JunctionPropertiesTable[junctionId + 1].visualAsset,
            g_TrafficSprite_PoleN + g_JunctionPropertiesTable[junctionId + 1].spriteBase);
        break;
    case 1:
        Traffic_SetSpriteIdAndInfo(
            &g_JunctionPropertiesTable[junctionId + 1].visualAsset,
            g_TrafficSprite_LightRed + g_JunctionPropertiesTable[junctionId + 1].spriteBase);
        break;
    case 2:
        Traffic_SetSpriteIdAndInfo(
            &g_JunctionPropertiesTable[junctionId + 1].visualAsset,
            g_TrafficLightSprite + g_JunctionPropertiesTable[junctionId + 1].spriteBase);
        break;
    case 3:
        Traffic_SetSpriteIdAndInfo(
            &g_JunctionPropertiesTable[junctionId + 1].visualAsset,
            g_TrafficSprite_PoleEW + g_JunctionPropertiesTable[junctionId + 1].spriteBase);
        break;
    default:
        return;
    }
}