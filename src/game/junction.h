#ifndef JUNCTION_H
#define JUNCTION_H

#include "compat_stdint.h"
#include "globals.h"
#include "renderstate.h"

#pragma pack(push, 1)

typedef struct RailwaySegment
{
	uint8_t x;
	uint8_t y;
	uint8_t z;
	uint8_t lineId;
	uint8_t headingDirection;
	uint8_t trackType;
	uint8_t layoutSequenceId;
} RailwaySegment;

typedef struct MapTrackObjectEntry
{
  uint8_t tileX;
  uint8_t tileY;
  uint8_t tileZ;
  uint8_t activeRouteId;
} MapTrackObjectEntry;

typedef struct TrainSimulationManager
{
  uint8_t activeTrainCount;
  uint8_t trainLineDirections[20];
  uint8_t trainStartX[20];
  uint8_t trainStartY[20];
  uint8_t trainStartZ[20];
  uint8_t trainExclusionIndices[20];
  uint8_t alignmentPadding[11];
} TrainSimulationManager;

typedef struct RailwayJunction
{
  TileCoord3D tile;
  uint8_t switchStateFlags;
} RailwayJunction;

typedef struct TrainStation
{
	TileCoord3D tile;
	uint8_t associatedJunctionId;
} TrainStation;

typedef struct IntersectionTemplate
{
	uint8_t junctionTypeId;
	uint8_t pathMatchSequence[10];
	uint8_t laneOutputCommands[10];
} IntersectionTemplate;

typedef struct MapCoord3D
{
	uint8_t x;
	uint8_t y;
	uint8_t z;
} MapCoord3D;

typedef struct TrafficLightRecord
{
	uint8_t gridX;
	uint8_t gridY;
	uint8_t initialPhase;
	uint8_t baseRouteIdx;
} TrafficLightRecord;

typedef struct PathModifierNode
{
	uint8_t pathCommand;
	uint8_t unknown1;
	uint8_t isActive;
	uint8_t currentX;
	uint8_t currentY;
	uint8_t currentZ;
	uint8_t targetX;
	uint8_t targetY;
	uint8_t targetZ;
	uint8_t altX;
	uint8_t altY;
	uint8_t controlMode;
	uint8_t stepLength;
} PathModifierNode;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct GameRoute
{
	uint8_t directionOrientation;
	uint8_t laneOrientationAxis;
	uint8_t segmentType;
	uint8_t length;
	uint8_t coordinateData;
	uint8_t xCoordinate;
	uint8_t yCoordinate;
	uint8_t zCoordinate;
} GameRoute;

typedef struct JunctionTemplate
{
	uint8_t junctionGroupId;
	uint8_t currentPhaseTicks;
	int16_t spriteBase;
	int16_t overrideHoldTimer;
	struct RenderState visualAsset;
	struct RenderState lightAsset;
	uint8_t field10_0xb6;
	uint8_t field11_0xb7;
	uint8_t field12_0xb8;
	uint8_t field13_0xb9;
	uint8_t field14_0xba;
	uint8_t field15_0xbb;
	uint8_t field16_0xbc;
	uint8_t field17_0xbd;
	uint8_t field18_0xbe;
	uint8_t field19_0xbf;
	uint8_t field20_0xc0;
	uint8_t field21_0xc1;
	uint8_t field22_0xc2;
	uint8_t field23_0xc3;
	uint8_t field24_0xc4;
	uint8_t field25_0xc5;
	uint8_t field26_0xc6;
	uint8_t field27_0xc7;
	uint8_t field28_0xc8;
	uint8_t field29_0xc9;
	uint8_t field30_0xca;
	uint8_t field31_0xcb;
	uint8_t field32_0xcc;
	uint8_t field33_0xcd;
	uint8_t field34_0xce;
	uint8_t field35_0xcf;
	uint8_t field36_0xd0;
	uint8_t field37_0xd1;
	uint8_t field38_0xd2;
	uint8_t field39_0xd3;
	uint8_t field40_0xd4;
	uint8_t field41_0xd5;
	uint8_t field42_0xd6;
	uint8_t field43_0xd7;
	uint8_t field44_0xd8;
	uint8_t field45_0xd9;
	uint8_t field46_0xda;
	uint8_t field47_0xdb;
	uint8_t field48_0xdc;
	uint8_t field49_0xdd;
	uint8_t field50_0xde;
	uint8_t field51_0xdf;
	uint8_t field52_0xe0;
	uint8_t field53_0xe1;
	uint8_t field54_0xe2;
	uint8_t field55_0xe3;
	uint8_t field56_0xe4;
	uint8_t field57_0xe5;
	uint8_t field58_0xe6;
	uint8_t field59_0xe7;
	uint8_t field60_0xe8;
	uint8_t field61_0xe9;
	uint8_t field62_0xea;
	uint8_t field63_0xeb;
	uint8_t field64_0xec;
	uint8_t field65_0xed;
	uint8_t field66_0xee;
	uint8_t field67_0xef;
	uint8_t field68_0xf0;
	uint8_t field69_0xf1;
	uint8_t field70_0xf2;
	uint8_t field71_0xf3;
	uint8_t field72_0xf4;
	uint8_t field73_0xf5;
	uint8_t field74_0xf6;
	uint8_t field75_0xf7;
	uint8_t field76_0xf8;
	uint8_t field77_0xf9;
	uint8_t field78_0xfa;
	uint8_t field79_0xfb;
	uint8_t field80_0xfc;
	uint8_t field81_0xfd;
	int16_t trafficLightSprite;
	uint8_t field83_0x100;
	uint8_t field84_0x101;
	uint8_t tileY;
	uint8_t werwe;
	uint8_t idk;
	uint8_t fsdf;
	uint8_t tileX;
	uint8_t tieyoy;
	uint8_t field91_0x108;
	uint8_t field92_0x109;
	uint8_t unknown1;
	uint8_t field94_0x10b;
	uint8_t field95_0x10c;
	uint8_t field96_0x10d;
	struct GameRoute gameRoute;
} JunctionTemplate;

#pragma pack(pop)

TrainSimulationManager* Traffic_GetMaxActiveTrainCount();
uint8_t Railway_ToggleSignalByCoordinates(uint8_t gridX, uint8_t gridY);
char Traffic_UpdateJunctionSignals();
void Traffic_InitializeRailwaySystem();
uint8_t Railway_ToggleSegmentTrackType(uint8_t segmentIdx);
uint8_t Railway_GetNextSegmentIndex(uint8_t currentSegmentIdx);
void Traffic_RenderSignalSprites(uint8_t junctionId);
uint8_t Traffic_SetSingleSignalState(uint8_t orientation);
bool Railway_IsSegmentAtCoordinates(uint8_t tileX, uint8_t tileY);
uint8_t Railway_GetStationIndexAtCoordinates(uint8_t tileX, uint8_t tileY);
uint8_t Traffic_RegisterIntersectionLight(uint8_t gridX, uint8_t gridY);
uint8_t Route_CompilePathToLaneSegments();
void Route_ScanGridPathRecursive(uint8_t gridX, uint8_t gridY);
uint8_t Route_CalculateStepDelta(uint8_t direction, uint8_t startX, uint8_t startY);
uint8_t Railway_ScanAndCompileMapTracks();
uint8_t Railway_CompileTrackLoop(uint8_t startX, uint8_t startY, uint8_t startZ);
void Traffic_RegisterGridJunctions(char param_1);
void Traffic_ActivateRouteSegments(uint8_t junctionType);
uint8_t Junction_ForceSignalWithTimeout(uint8_t actionType);
uint8_t Junction_SetIntersectionGroupState(uint8_t scriptSubOpcode);
uint8_t Traffic_SetIntersectionGroupState(uint8_t overrideMode);
uint8_t Traffic_QueryJunctionSystemState(uint8_t commandId, uint8_t tileX, uint8_t tileY);
uint8_t Traffic_SetLightOverrideCommand(uint8_t commandId, int32_t stateValue, uint8_t gridX, uint8_t gridY);
bool Railway_IsStationJunctionSwitchActive(uint8_t stationIdx);
uint8_t Railway_ToggleStationJunctionSwitch(uint8_t stationIdx);

uint8_t Railway_GetSegmentTrackType(uint8_t segmentIdx);

#endif

