#ifndef TRAFFIC_H
#define TRAFFIC_H

#include "compat_stdint.h"
#include "globals.h"
#include "vehicle.h"

// Discrete controller-specific phases, not flags. The same low ID has different
// meanings in police (0043F170), script (00434600) and service (0043C370) AI.
typedef enum RoadSegmentScriptAiMode //: uint8_t
{
	AI_MODE_DEACTIVATED = 0xFF,
	AI_MODE_CRUISE = 0x1,
	ROAD_MODE_02 = 0x2,
	ROAD_MODE_03 = 0x3,
	AI_MODE_DEPOT_INITIALIZE = 0x4,
	ROAD_MODE_05 = 0x5,
	AI_MODE_DEPOT_WARP_TRACKING = 0x6,
	AI_MODE_TRAFFIC_LIGHT_WAIT = 0xA,
	AI_MODE_TRAFFIC_LIGHT_RESUME = 0xB,
	// No-ops in the police controller only.
	AI_MODE_IDLE_NOOP_50 = 0x32,
	AI_MODE_IDLE_NOOP_51 = 0x33,
	AI_MODE_COMMAND_EXIT_VEHICLE = 0x6E,
	AI_MODE_DEPLOY_CREW_ON_FOOT = 0x6F,
	AI_MODE_ROADBLOCK_STANDBY = 0x96,
	AI_MODE_REBOARD_REQUEST = 0xBE,
	AI_MODE_REBOARD_WAIT = 0xBF,
	AI_MODE_IDLE_NOOP_199 = 0xC7,
	AI_MODE_ASYNC_PATHFIND_START = 0xC8,
	AI_MODE_ASYNC_PATHFIND_WAIT = 0xC9,
	AI_MODE_VISUAL_CHASE_LOOKAHEAD = 0xCA,
	AI_MODE_CLOSE_PROXIMITY_INTERCEPT = 0xCB,
	AI_MODE_COP_RETURN_TO_VEH_WAIT = 0xD0,
	AI_MODE_INTERCEPT_HALTED_TARGET = 0xD1,
	AI_MODE_ON_FOOT_COMBAT = 0xD4,
	AI_MODE_EXECUTE_ARREST_BUST = 0xD5,
	AI_MODE_ARREST_SECURE_SUSPECT = 0xD6,
	AI_MODE_ARREST_ENGAGED = 0xD2,
	AI_MODE_TACTICAL_SHOOTOUT = 0xD3,
	AI_MODE_PASSENGER_STAGGER_DEPLOY = 0xD7,
	AI_MODE_PASSENGER_DEPLOY_WALK = 0xD8,
	AI_MODE_PASSENGER_DEPLOY_WAIT = 0xD9,
	AI_MODE_FELONY_BUSTED_TRIGGER = 0xDA,
	AI_MODE_ON_FOOT_TACTICAL_APPROACH = 0xE6,
	AI_MODE_COP_REENTER_VEHICLE_START = 0xE8,
	AI_MODE_COP_REENTER_VEHICLE_DONE = 0xE9,
	AI_MODE_PURSUIT_COMPLETE_WAIT = 0xF0,
	AI_MODE_ON_FOOT_FIRE_ON_VEHICLE = 0xF8,
	AI_MODE_EMERGENCY_HALT = 0xF9,
	ROAD_MODE_FA = 0xFA,
	AI_MODE_IDLE_UNKNOWN_FC = 0xFC,
	AI_MODE_ABORT_DESPAWN = 0xFE,
	// Other controller phases whose full gameplay meaning is unresolved.
	ROAD_MODE_1E = 0x1E,
	ROAD_MODE_23 = 0x23,
	ROAD_MODE_27 = 0x27,
	ROAD_MODE_50 = 0x50,
	ROAD_MODE_5B = 0x5B,
	ROAD_MODE_64 = 0x64,
	ROAD_MODE_65 = 0x65,
	ROAD_MODE_66 = 0x66,
	ROAD_MODE_67 = 0x67,
	ROAD_MODE_6B = 0x6B,
	ROAD_MODE_6C = 0x6C,
	ROAD_MODE_97 = 0x97,
	// Aliases describe the consuming controller, without conflating its states.
	POLICE_ROUTE_PREPARE_REMOVAL = 0x2,
	POLICE_ROUTE_RETURN_WAIT = 0x3,
	POLICE_ROUTE_START_STATION = 0x5,
	SCRIPT_ROUTE_WAIT_PATH_RESULT = 0x2,
	SCRIPT_ROUTE_START_PATHFIND = 0x5,
	SCRIPT_ROUTE_PATHFIND_250 = 0xFA,
	SERVICE_ROUTE_ADVANCE_STOP = 0x2,
	SERVICE_ROUTE_START_RETURN = 0x3,
} RoadSegmentScriptAiMode;

#pragma pack(push, 1)

typedef struct location_data_struct
{
	struct TileCoord3D police_station[6];
	struct TileCoord3D hospital[6];
	struct TileCoord3D unused1[6];
	struct TileCoord3D unused2[6];
	struct TileCoord3D fire_station[6];
	struct TileCoord3D unused3[6];
} location_data_struct;

typedef struct LocalPathStep
{
	uint8_t tile_x;
	uint8_t tile_y;
	uint8_t lane_heading;
} LocalPathStep;

typedef struct RoadSegment
{
	int16_t segment_id;
	uint8_t controllerSlotState;
	int32_t isDepotSpawnedVehicle;
	int16_t assignedRouteId;
	int16_t scriptActionGroupIdx;
	uint8_t target_tile_x;
	uint8_t target_tile_y;
	uint8_t target_tile_z;
	uint8_t checkpointLoopCounter;
	uint8_t clearanceFlagsA;
	uint8_t clearanceFlagsB;
	uint8_t recoveryPhaseIndex;
	int8_t recoveryInitialHeading;
	int16_t lookaheadCeiling;
	int16_t pathPhaseIndex;
	int16_t field16_0x17;
	uint8_t isLaneObstacleScanPending;
	uint8_t scriptAiMode;
	uint8_t previousScriptAiMode;
	int16_t masterVehicleId;
	uint8_t is_occupant_transitioning;
	int8_t baseConnectionIndex;
	int8_t activeConnectionCount;
	int16_t node_connections[10];
	int32_t async_search_ticks;
	uint8_t field27_0x39;
	struct VehicleEntityMaster* pOccupyingVehicle;
	int16_t pathfind_origin_segment_id;
	uint8_t distance_cache;
	int16_t activeWaypointIndex;
	int8_t evadeState;
	int8_t isYieldLockActive;
	int16_t evadeTargetHeading;
	uint8_t isCurrentlyReversing;
	int16_t attached_pursuit_vehicle_id;
	int16_t field37_0x4a;
	int16_t field39_0x4c;
	int16_t field41_0x4e;
	int8_t junctionTrackingState; // 0x50, read with movsx
	int8_t savedSignalPhase; // 0x51, tested with jl
	uint8_t previousSignalPhase;
	int8_t trafficLightTileX; // 0x53, read with movsx
	int8_t trafficLightTileY; // 0x54, read with movsx
	int16_t trackedJunctionPoolIdx;
	int16_t masterEntityId;
	int16_t associatedHazardTriggerId;
	TileCoord3D tile;
	int16_t field54_0x5e;
	int16_t attachedRoadblockBarrierId;
	int16_t associatedPursuitTrackerId;
	uint8_t incident_snapshot_speed;
	uint8_t occupantCount;
	uint8_t field59_0x66;
	int16_t suspectProximityTimer;
	int16_t deployingPassengerIndex;
	uint8_t evadeHistoryRingIdx;
	struct LocalPathStep localPathCheckArray[10];
	uint8_t isRoadblockActive;
	uint8_t field65_0x8b;
} RoadSegment;

typedef struct TrafficJunction
{
	uint8_t junction_id;
	int16_t traffic_light_idx;
	int8_t state_flags;
	int16_t active_state;
	int8_t flowDirectionOrientation;
	int8_t unknown2;
	uint8_t grid_x;
	uint8_t grid_y;
	int16_t light_heading;
	int8_t isJunctionActive;
	int16_t junctionDespawnTimer;
	int16_t connected_lanes[36];
	int16_t occupiedVehicleCount;
} TrafficJunction;

typedef struct LaneNode
{
	int16_t x;
	int16_t y;
	int16_t flags;
} LaneNode;

typedef struct PoliceSpawnQueueEntry
{
	int16_t status;
	union GameEntityDataPointer pTargetEntry;
	uint8_t targetType;
	int16_t spawnSegmentId;
	int8_t assignedTrackerId; /* signed: retail reads it with movsx (00410DC2, 00410DF4) */
} PoliceSpawnQueueEntry;

#pragma pack(pop)

extern PoliceSpawnQueueEntry g_PoliceSpawnQueue[100];
extern int16_t g_PoliceSpawnQueueCount;

extern LevelTrigger g_LevelTriggerPool[1020];

extern RoadSegment g_RoadSegments[128];
extern TrafficJunction g_TrafficJunctions[88];

extern LaneNode g_LaneNodes[4];

extern int16_t g_ActiveJunctionCount;
extern int16_t g_ActiveJunctionsList[24];

extern location_data_struct* g_GameSpawnPointTable;
extern int16_t G_LastPathfindRecallStatus;

extern int16_t g_ActiveHospitalCount;
extern int16_t g_ActivePoliceStationCount;
extern int16_t g_ActiveFireStationCount;

extern int16_t g_AmbientHazardCount;
extern int16_t g_DistanceToTargetTile;

extern int16_t g_FirstHospitalTileX;
extern int16_t g_FirstHospitalTileY;
extern int16_t g_FirstHospitalTileZ;

extern int16_t g_QueuedBarrierCount;

extern int16_t g_ActiveMissionObjectCount;
extern int16_t g_ActiveMissionObjects[100];

extern int16_t g_CurrentVehicleTileX;
extern int16_t g_CurrentVehicleTileY;
extern int16_t g_CurrentVehicleTileZ;

void Game_InitializeTrafficJunction();
void Player_FindClosestSpawnPoint(RoadSegment* pSegment);
void RoadNetwork_FindNearestDispatchBase(RoadSegment* pSegment, LevelTrigger* pTrigger);
void Road_RegisterMonitoredSegment(int16_t segment_id);
void Road_TickMonitoredSegmentsGarbageCollector();
void Level_ManagerSubsystemTick();
void RoadNetwork_TryRegisterPedToGarbageScavenger(int16_t offset);
void Trigger_CancelRoadblockPursuit(int16_t entityId);
void Garbage_FlagCruiserForRetirement(int16_t vehicleEntityId);
void Event_ClearEntityPathHook(int16_t vehicleId);
bool Triggers_GetVehicleIsActive(int32_t triggerId);
int32_t Map_AnchorCoordinateToRoad(TileCoord* pCoord);
int32_t Vehicle_SanitizeOffScreenTransform(VehicleEntityMaster* pVehicle);
int16_t AI_ProcessTacticalAmbush(RoadSegment* roadSegment);
void RoadNetwork_DispatchVehiclePathfinder(RoadSegment* pSeg);
void RoadSegment_Clear(RoadSegment* entity);
void Level_InitializeRuntimeState();
int16_t RoadSegments_FindFreeDynamicSlot();
RoadSegment* Game_GetRoadSegment(int16_t roadSegmentId);
void Game_InitializeRoadSegments();
void Traffic_UpdateVehicleNavigation(VehicleEntityMaster* pVehicle);
void Vehicle_AI_DispatchPathfindRequest(RoadSegment* param_1);
void Vehicle_ExecuteReverseRecovery(RoadSegment* pRoad, int16_t worldX, int16_t worldY, int16_t worldZ);
void Vehicle_ProcessPathfindRecall(RoadSegment* param_1);
void TickTrafficJunctionTimers();
void UpdateVehicleTrafficLightAI(RoadSegment* pRoad, VehicleEntityMaster* pVehicle);
int16_t Traffic_CheckEmergencyBrakeObstacle(int16_t tile_x, int16_t tile_y, int16_t tile_z, VehicleEntityMaster* param_4, int16_t direction);
int16_t Traffic_EvaluateLookAheadObstacles(RoadSegment* param_1, int16_t tileX, int16_t tileY, int16_t tileZ, int16_t scanModifier);
int16_t Vehicle_AI_ScanPathObstacles3D(RoadSegment* pRoad, int16_t tileX, int16_t tileY, int16_t tileZ, int16_t distanceModifier);
void Vehicle_HandleEmergencyYield(RoadSegment* pRoad, uint8_t startTileX, uint8_t startTileY, uint8_t startTileZ);
bool Traffic_IsLaneDiscontinuous(uint8_t startTileX, uint8_t startTileY, uint8_t travelDirBit, uint8_t targetTileBit);
int16_t Vehicle_AI_LookaheadWarp(VehicleEntityMaster* pVehicle, uint8_t tileX, uint8_t tileY, uint8_t tileZ);
int16_t Traffic_CheckAdaptiveCruiseQueue(int16_t tile_x, int16_t tile_y, int16_t tile_z, VehicleEntityMaster* param_4, int16_t direction);
void Vehicle_SwapTransforms(VehicleEntityMaster* param_1, VehicleEntityMaster* param_2);
void Vehicle_ForceInstantUTurn(VehicleEntityMaster* param_1);

extern int8_t g_FirstPoliceStationTileX;
extern int8_t g_FirstPoliceStationTileY;
extern int8_t g_FirstPoliceStationTileZ;

int16_t Vehicle_WarpToTile(VehicleEntityMaster* param_1, int32_t worldX, int32_t worldY, uint32_t worldZ);

#endif
