#ifndef ROAD_H
#define ROAD_H

#include "compat_stdint.h"
#include "globals.h"
#include "traffic.h"

#pragma pack(push, 1)

typedef struct RoadblockRouteEntry
{
	struct TileCoord3D* pVertices;
	uint8_t numVertices;
} RoadblockRouteEntry;

#pragma pack(pop)

extern int16_t g_DeferredBarrierDeletionPool[112];
extern int16_t g_LevelRoadblocksEnabled;

void Game_SetRouteCountsToParams(int32_t* specialRouteCount, int32_t* policeRouteCount, location_data_struct** locationData);
void Vehicle_InitializeDepotRoute(RoadSegment* a1);
void Roadblock_DeployUnitsAtJunction(TileCoord3D* a1, int16_t trafficJunctionIdx, int16_t a3);
int16_t Pursuit_FindClosestChasingUnit(int16_t playerId);
void TrafficTracker_RemoveRoadSegment(RoadSegment* param_1);
void Vehicle_MobilizeOccupantToTarget(VehicleEntityMaster* pVehicle, int16_t pedId);
int16_t Pursuit_FindFarthestChasingUnit(int16_t trafficTrackerId);
void Traffic_CheckBoardingVisibilityShortCircuit(RoadSegment* param_1);
void RoadSegment_TeardownAndPurge(RoadSegment* param_1);
int16_t Mission_FindNearestActiveVehicle(int32_t targetWorldX, int32_t targetWorldY);
int16_t RoadSegment_UpdateEntry(RoadSegment* pRoad);
void Route_ParseData(uint8_t* pRawRouteBuffer, int32_t bufferSize);

void Vehicle_InitializePoliceStationRoute(RoadSegment* param_1);

void Roadblock_TickDeferredDeletionQueue();
void HUD_CompileAndDisplayLocalPlayerRapSheet();
void Vehicle_ProcessDepotLifecycle(RoadSegment* param_1);
int16_t TrafficTracker_CheckAndCleanDeadSegment(int16_t roadSegmentId);
void Traffic_UpdateVehicleNavigation_AI3(VehicleEntityMaster* param_1);
void Level_InitializePolicePatrols();
int16_t RoadNetwork_SpawnPoliceVehicleAtPrecinct(int16_t targetSegmentId);
int16_t RoadNetwork_InitializeActiveSquadCar(int16_t segmentId, int32_t tileX, int32_t tileY, int32_t tileZ);

#endif