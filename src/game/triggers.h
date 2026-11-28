#ifndef TRIGGERS_H
#define TRIGGERS_H

#include "compat_stdint.h"
#include "ped.h"
#include "traffic.h"

typedef enum ScriptTriggerState //: uint32_t
{
	TRIGGER_STATE_IDLE = 0x0,
	TRIGGER_STATE_REARM_PENDING = 0x1, // Also the initial state, before any alarm is armed.
	TRIGGER_STATE_ALARM_PENDING = 0x2,
	TRIGGER_STATE_BUSY = 0x3,
	TRIGGER_STATE_DISABLED = 0x4,
} ScriptTriggerState;

#pragma pack(push, 1)

typedef struct FrameDescriptor
{
	int32_t profile;
	uint8_t textureId;
} FrameDescriptor;

typedef struct AnimatedFaceRecord
{
	int32_t isLid;
	uint8_t allocatedIndex;
	int32_t currentFrame;
	int32_t frameTimer;
	int32_t speedSetting;
	int32_t currentFrameIdx;
	int32_t callbackContext;
	uint32_t callbackEventId;
	int32_t totalFrames;
	struct FrameDescriptor playlist[10];
} AnimatedFaceRecord;

typedef struct AnimatedBarrierNode
{
	uint8_t animationFaceId;
	int32_t isActive;
	int32_t stateFlags;
	int32_t triggerRadius;
	int32_t orientation;
	uint8_t tileX;
	uint8_t tileY;
	uint8_t tileZ;
	int32_t animationSpeed;
	int32_t triggerId;
	int16_t triggerType;
	int16_t linkedSwitchObjId;
	int16_t autoCloseTimer;
	uint8_t textureId;
	uint8_t auxData;
} AnimatedBarrierNode;

typedef struct LevelCrane
{
	int32_t craneState;
	int32_t entityHandle;
	int32_t targetGridX;
	int32_t targetGridY;
	int32_t baseElevationZ;
	int32_t orientation;
	int32_t grabbedVehicleId;
	int32_t storedVehicleCount;
	int32_t storedVehicleIds[6];
	int32_t exportListId;
} LevelCrane;

typedef struct ScriptEntity
{
	ScriptTriggerState triggerState;
	int32_t objectClassType;
	int32_t firstArg;
	int32_t executionStatus;
	uint8_t sectorGridX;
	uint8_t sectorGridY;
	uint8_t objectTypeModifier;
	int32_t packedConfigD;
	int32_t customAttrE;
	uint8_t killThreadId;
	uint8_t auxFlags;
} ScriptEntity;

typedef struct MissionObjectivePair
{
  int32_t entityHandle;
  int32_t objectiveConfigId;
} MissionObjectivePair;

typedef struct ExportVehicleListEntry
{
	int16_t entryId;
	int16_t requiredModelId;
	int16_t requiredPaletteId;
	int16_t requiredCount;
	int16_t unknown0x8;
	int16_t deliveredCount;
	int32_t scriptInstructionIdx;
} ExportVehicleListEntry;

#pragma pack(pop)

extern AnimatedBarrierNode g_AnimatedBarrierPool[64];

extern uint8_t g_TextureCollisionAttributeTable[512];
extern uint8_t g_TexturePassableTable[512];

extern char g_MissionRouteStepCount;
extern char g_MissionCheckpointRoute[20];

extern uint8_t g_CityStyleSpecialTextureTable[4];

extern char g_IsRaceExecutionSuspended;
extern int32_t g_PlayerCheckpointIndex[4];

extern ScriptEntity g_LiveScriptTriggers[210];
extern int32_t g_LiveEntityScriptStatesCount;
extern MissionObjectivePair g_LevelTargetEntityPairs[25];

extern int32_t g_CraneCount;
extern LevelCrane g_CranePool[4];

extern int32_t g_AmbientAudioObjectIds[4];

char Spawn_SelectBestNode(PedEntityStruct* pPlayerPed, int16_t loopAttempt);
void Player_ExecuteRespawnSequence(int32_t playerId);
void Player_IncreaseWantedLevel(int32_t playerId, int32_t headsToAdd);
int16_t Map_IsLidOffroadSurface(int16_t lidTextureId);
int16_t Map_GetTextureCollisionType(uint8_t param_1);
uint16_t Map_GetTexturePassableType(uint8_t a1);
ScriptEntity* LiveScriptTrigger_GetFromId(int32_t triggerSlotIdx);
void Mission_InitializeNew();
void Player_SetUnarrestableTimer(int8_t playerId, int32_t durationTicks);
void Player_ClearUnarrestableTimer(char playerId);
int32_t Player_GetUnarrestableTimer(char playerId);
bool Player_IsImmuneToArrest(char playerId);
void Level_UpdateProximityTriggers();
int8_t Player_GetOccupiedTrainHandle(uint8_t playerId);
void Train_ForceDerailment(int8_t trainHandle);
void ScoreSystem_OnEntityDestroyed(PedEntityStruct* pEntity, int32_t killStyleModifier);
void ScriptTrigger_SetTriggerStateZero(int32_t command);
int8_t Audio_StartPositionalEmitter(int32_t worldX, int32_t worldY, int32_t worldZ);
void Audio_FreeFireOrAlarmEmitterSlot(uint8_t slotIndex);
void Audio_StopAllFireEmitters();
void ScriptTrigger_SetKillThreadId(int32_t triggerIndex, uint8_t threadId);
void ScriptTrigger_ResetUnflaggedEntities();
int32_t ScriptEntity_AllocateLiveState(uint8_t rawParamA, uint8_t rawParamB, uint8_t rawParamC, int32_t objectClassType, int32_t firstArg, int32_t packedConfigD, int32_t customAttrE, uint8_t auxFlags);
int32_t ExportList_RegisterEntry(int32_t entryId, int32_t modelId, int32_t paletteId, int32_t requiredCount);
ExportVehicleListEntry* Crane_GetExportListEntry(int32_t index);
int32_t Crane_LinkExportList(int32_t craneObjIdx, int32_t exportListIdx);
/* 32-bit handle: the retail caller sign-extends it before the push (movsx eax,ax at 00477D96). */
int32_t Crane_ValidateVehicleMatchesExportList(int32_t vehicleHandle, int32_t exportListIdx);
void Barrier_ConfigureTrigger(int32_t poolIdx, int32_t playbackType, int16_t switchId, int16_t closeDelay);
void Barrier_ConfigureGateTrigger(int32_t poolIdx, int32_t playbackMode, int16_t switchId);
void Barrier_ConfigureModelTrigger(int32_t barrierHandle, int32_t playbackType, int16_t switchObjId);
uint8_t Barrier_WakeUp(int32_t poolIdx);
uint8_t Barrier_ResetState(int32_t barrierHandle);
void Barrier_DeactivateAndPlayCloseSFX(int32_t barrierPoolIdx);
int32_t Map_RegisterAnimatedBarrier(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t orientation, int32_t triggerId, int32_t animSpeed, int32_t baseTexture, int16_t rotationAngle, uint8_t auxiliaryData);
void Barrier_ActivateAndPlayOpenSFX(int32_t param_1);
void Barrier_TriggerCloseSequence(uint32_t barrierPoolIdx);
void Barrier_InitializeScriptState(int32_t barrierHandle, int32_t playbackType);
void Barrier_ResetDefaults(void);
void Barrier_TriggerOpenSequence(uint32_t barrierPoolIdx);
void ScriptTrigger_ProcessWorldTriggers(int32_t scriptIndex);
int32_t Vehicle_CalculateResprayCost(int32_t vehicleId, int32_t playerId);
int32_t Crane_CountDuplicateCrushedModels(int16_t vehicleHandle, LevelCrane* pCraneNode);
bool ExportList_IsCompleted(int8_t listIdx);
int32_t Player_GetRaceFinishTime(int32_t playerId);
int32_t Player_GetRacePlacement(char playerId);

bool Radio_LogDelayedCrimeIncident(int16_t playerId, int16_t eventClass, int16_t sourceEntityId, int16_t incidentCode, int16_t delayTicks);
void Radio_UpdateDispatchQueue();
void Vehicle_AssignAIProfile(int16_t vehiclePoolIdx, int16_t targetNodeId, uint8_t priorityClass);
void GlobalObject_DestroyByTileLocation(int32_t tileX, int32_t tileY, int32_t tileZ, int32_t param_4);

/* ---- merged from scriptdispatch.h ---- */
#include "vehicle.h"

int32_t Crane_TryAssignVehicle(int32_t craneObjIdx, int32_t vehicleHandle);

void Crane_Tick(int32_t craneIdx);

int32_t Crane_Declare(int32_t gridX, int32_t gridY, int32_t elevationZ, int32_t orientation);

LevelCrane* Crane_GetCrane(int32_t nodeIdx);
bool Crane_IsVehicleTargetedOrStored(int32_t vehicleHandle);
void Vehicle_Steering_CheckAlignmentSnap(VehicleEntityMaster* pVehicle);
void Vehicle_SetDoorsLocked(int32_t simIndex);
void Vehicle_SetDoorsUnlocked(int32_t simIndex);
int16_t Vehicle_SpawnAmbientOnTile(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t modelId, int32_t heading, uint8_t paletteIndex);
int16_t Vehicle_SpawnAmbientAtCoordinates(int32_t worldX, int32_t worldY, int32_t tileZ, int16_t modelId, int32_t heading, uint8_t paletteIndex);
void Object_ApplyImpulseTowardPoint(int16_t globalObjectIndex, int32_t targetWorldX, int32_t targetWorldY);
void Object_SetSpriteFrame(int16_t objectId, int16_t spriteOffsetIndex);
void HUD_DisplayBriefingMessage(int32_t durationTicks, int16_t messageTextId, uint8_t playerId);
void Phone_ToggleRingingAnimation(int16_t phoneObjectId);
int16_t GlobalObject_InterpolateAxisStep(int16_t propId, int32_t targetValue, int16_t stepDelta, int16_t axisSelect);
uint8_t Radio_KillScannerAndClearWantedState(int16_t playerPedHandle);
void Map_SetBlockFaceGraphic(int32_t tileX, int32_t tileY, int32_t tileZ, uint8_t blockFaceIndex, int8_t newTextureId);
void Map_CallSetBlockType(int32_t x, int32_t y, int32_t z, uint32_t newBlockId);
void Audio_TryAllocateAmbientSlot(int32_t globalObjectId);
void Audio_FreeAmbientSlotByObjectId(int32_t objectId);
int16_t Vehicle_SnapToStagingGridMatrix(int16_t vehicleEntityId, int16_t manifestSlotIdx, int16_t gridSpacingScale);
uint8_t Player_ShouldVehicleWreckKillDriver(int32_t playerId);
int16_t Vehicle_InterpolatePositionStep(int16_t vehicleId, int32_t targetX, int32_t targetY, int32_t targetZ, int16_t stepDelta);
int16_t Ped_ValidateVehicleRequirement(int32_t pedHandle, int32_t requirementType);
int16_t Ped_IsPlayerDrivingVehicle(int32_t pedHandle, int32_t vehicleHandle);
uint16_t Vehicle_InterpolateAxisStep(int16_t simIndex, int32_t a2, int16_t a3, int16_t a4);
/* Retail callers push a third (z) argument the callee never reads (00404AC7, 00404B24). */
bool Map_IsInteractiveObjectPresent(int32_t worldX, int32_t worldY, int32_t);
uint8_t Map_EvictObjectsOnTile(int32_t tileX, int32_t tileY, int32_t tileLayerZ, int32_t spawnerEntityHandle, int32_t vehicleModelId, int16_t headingAngle);
uint8_t SpatialGrid_PurgeLinearCorridor(int32_t startCamGridX, int32_t startCamGridY, int32_t tileGridZ, int32_t vehicleId, int32_t sweepTileLength, int32_t vectorStepX, int32_t vectorStepY);
bool PedOrVehicle_CheckSectorProximity(int16_t pedHandle, int16_t targetSectorX, int16_t targetSectorY, int32_t targetSectorZ, int32_t toleranceRadius);
void Vehicle_SetDamageFull(int16_t vehicleId);
void Vehicle_ConfigureAsEscortTarget(int16_t simIndex);
void Vehicle_InitializeSpawnHealth(int16_t vehiclePoolIdx, int32_t spawnAIPhase);
void Vehicle_ConfigureAsEscortedTarget(int16_t simIndex);
int32_t Vehicle_GetCardinalDirection(int32_t vehicleHandle); /* callers sign-extend and push a dword (00478B03) */
void Vehicle_SetIsBurningZero(int16_t simIndex);
void HUD_DisplayBriefingMessagePager(int32_t durationInTicks, int16_t messageId, uint8_t playerThreadId);
void Vehicle_AssignPlayerDriver(int16_t vehicleHandle, uint8_t playerId);
uint32_t Crane_IsVehicleInDropZone(int16_t vehicleHandle, int32_t sectorX, int32_t sectorY, int32_t sectorZ);
int32_t Ped_CheckTileProximity(int16_t pedHandle, int32_t targetSectorX, int32_t targetSectorY, int32_t targetSectorZ, int32_t toleranceRadius);
int32_t Vehicle_IsDestroyed(int16_t vehicleId);
int16_t Vehicle_GetDamagePercentage(int16_t simIndex);
void Vehicle_SyncPoolToRegistry(int32_t scriptObjectCount);
void Level_StartGameplaySystems();
int32_t Vehicle_GetCurrentDriverPedHandle(int16_t vehicleId);
char Vehicle_TriggerOccupantExit(int16_t vehicleId);
uint8_t Traffic_ManagerTryDespawnVehicle(int32_t vehicleId);
bool SpatialGrid_BroadcastAlertToNeighbors(
    int32_t tileX,
    int32_t tileY,
    uint32_t selfVehicleId,
    uint8_t strictTileLineOnly,
    int32_t behaviorMode);
uint8_t SpatialGrid_BroadcastAlertArea(
    int32_t centerCamGridX,
    int32_t centerCamGridY,
    int32_t tileZ,
    int32_t tileRadius,
    int32_t vehicleId,
    int32_t behaviorMode);

int16_t Vehicle_SpawnSpecialOnTile(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t modelId, int32_t heading, int32_t paletteIndex);

int16_t Ped_SpawnVehiclePassengerEntry(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t vehicleHandle);

int16_t Player_SpawnOnFootFromVehicle(int32_t playerId, int32_t tileX, int32_t tileY, int32_t elevationZ, int16_t vehicleHandle, int16_t facingAngle, uint8_t remapIndex);


int16_t Object_SpawnAtTile(int32_t tileX, int32_t tileY, int32_t tileZ, uint16_t param_4, int16_t param_5);

bool GlobalObject_TryDestroyInstance(int16_t globalObjectIndex);

void Game_SetPoliceRoadblocksEnabled(int16_t isRoadblocksEnabled);

void Game_SetLevelPursuitEnabled(int16_t isLevelPursuitEnabled);

int16_t Pedestrian_SpawnObjectAtFeet(int16_t pedId, int16_t objectTypeId, int16_t rotation);

/* 32-bit ped id: retail callers sign-extend it (004742D9, 00480CE3, 00486AF0). */
void Ped_SetRemapAndPalette(int32_t pedId, uint16_t palette);

void Vehicle_SpecialAssignAndLayerDriver(int16_t vehicleId);

void Vehicle_SetAutomatedParkingMode(int16_t simIndex);

void Vehicle_EnableCollision(int16_t simIndex);

void Vehicle_ConfigureScriptDriver(int16_t simIndex);

void Player_InitializeVehicleOccupant(int16_t vehicleHandle, char playerIndex);

void ScriptTrigger_ResetSlotOpcode(int32_t slotId);

void ScriptTrigger_SetStateBusy(int32_t scriptIndex);

void ScriptTrigger_SetPrimaryTargetEntity(int32_t triggerHandle, int32_t primaryEntityHandle);

void ScriptTrigger_SetSecondaryTargetEntity(int32_t triggerHandle, int32_t secondaryEntityHandle);

void FX_SpawnDirectionalExplosionWrapped(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId);

void Script_SpawnDirectionalExplosionWrapped(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId);

int16_t Traffic_ScriptSpawnAmbientVehicle(int32_t worldX, int32_t worldY, int32_t worldZ);

int32_t Vehicle_GetBaseExportValue(int16_t vehicleHandle, int16_t craneTypeIdx);

void HUD_DisplayObjectiveMessage(int16_t messageTextId, uint8_t playerId);

void HUD_ShowBombSetNotification(int16_t rawTicks);

bool TargetTracking_RegisterPair(int32_t entityHandle, int32_t objectiveEntityHandle);

void Mission_ResolveTargetObjectiveCollision(int32_t vehicleId, int32_t vehicleId2);

char Crane_ValidateYardIntegrity(int32_t missionObjectiveIdx, int32_t ignoredEntityId);

/* ---- merged from pedmodels.h ---- */

void Pedestrian_Explode(int16_t pedHandle);

int32_t Ped_IsHealthZero(int16_t masterEntityId);
int16_t Pedestrian_PopKillerHandle(int16_t pedHandle);
bool Ped_TryDespawnScriptPed(int16_t pedHandle);
bool Vehicle_TryDespawnScriptVehicle(int16_t vehicleHandle);
int16_t Ped_SpawnBasicStationary(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle);
int16_t Ped_SpawnSpecializedPed(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnSpecialRailOrVehicleDriver(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t heading);

int32_t Ped_SetObjective_RunFollower(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_Fleeing(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_EnterCarPassenger(int16_t pedHandle, int16_t carHandle);

int32_t Ped_SetObjective_Stationary(int16_t pedHandle);

int32_t Ped_SetObjective_RunWander(int16_t pedHandle);

int32_t Ped_SetObjective_Wander(int16_t pedHandle);

int32_t Ped_SetObjective_ArmedGuard(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_ArmedBodyguard(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_FastWanderer(int16_t pedHandle);

int32_t Ped_SetObjective_GangBodyguard(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_StationaryGuard(int16_t pedHandle, int32_t ownerHandle);

int32_t Ped_SetObjective_GangMemberType(int16_t pedHandle, int32_t ownerHandle, int32_t gangTypeId);

int32_t Ped_SetObjective_Follower_Remap57(int16_t pedHandle, int32_t ownerHandle);

int16_t Ped_IsNearLocationDefault(int16_t pedHandle, int16_t targetX, int16_t targetY);

int16_t Ped_CheckProximityToLocation(int16_t pedHandle, int16_t targetX, int16_t targetY, int16_t toleranceRadius);

int16_t Ped_SpawnArmedGuard(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnArmedCompanion(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnWalkingPed(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle);

int16_t Ped_SpawnAggressiveNpc(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle);

int16_t Ped_SpawnUnarmedFollower(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnEscortVIP(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnStationaryNPC(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle);

int16_t Ped_SpawnFastWanderingPed(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle);

int16_t Ped_SpawnArmedSpecialCompanion(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnArmedStationarySentry(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle);

int16_t Ped_SpawnGangMember(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle, int32_t gangPedType);

void Audio_DeactivateAllAmbientEmitters();

void HUD_DisplayMissionSubtitle(int16_t stringId, uint8_t playerId);

void HUD_DisplayMobileBrief(int16_t messageId, uint8_t playerId);

void HUD_DisplayTimedBrief(int32_t displayDuration, int16_t messageId, uint8_t playerId);

int32_t Math_ClampWorldCoordinate(int32_t coordinate);

bool Mission_HaveAllPlayersReachedCheckpoint(int32_t targetStep);

void Mission_RegisterRouteStep(int8_t a1, int8_t a2);

bool Net_IsScoreLimitReached(void);

void ScriptCmd_ThrowObjectAtVehicle(int16_t objectHandle, int16_t vehicleHandle);

void ScriptTrigger_Disable(int32_t triggerSlotIdx);

int32_t Script_SanitizeDoorOrientation(char rawOrientation);

void Script_SpawnSingleExplosionWrapped(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId);

bool VehicleModel_IsExemptFromDespawn(int32_t modelId);

int8_t Vehicle_IsVisibleToAnyPlayer(int32_t simIndex);

#endif

