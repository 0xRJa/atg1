#ifndef PED_H
#define PED_H

#include "compat_stdint.h"

#include "globals.h"
#include "collision.h"
#include "renderstate.h"

typedef enum PedStateEnum //: int16_t
{
	PED_STATE_INACTIVE = 0x0, // Also hides seated actors; visible standing is 0x88.
	PED_STATE_WALK_1 = 0x1,
	PED_STATE_WALK_2 = 0x2,
	PED_STATE_WALK_3 = 0x3,
	PED_STATE_WALK_4 = 0x4,
	PED_STATE_WALK_5 = 0x5,
	PED_STATE_WALK_6 = 0x6,
	PED_STATE_WALK_7 = 0x7,
	PED_STATE_WALK_8 = 0x8,
	PED_STATE_WALK_9 = 0x9,
	PED_STATE_WALK_10 = 0xA,
	PED_STATE_RUN_1 = 0xB,
	PED_STATE_RUN_2 = 0xC,
	PED_STATE_RUN_3 = 0xD,
	PED_STATE_RUN_4 = 0xE,
	PED_STATE_RUN_5 = 0xF,
	PED_STATE_RUN_6 = 0x10,
	PED_STATE_EXITING_VEHICLE = 0x11,
	PED_STATE_EXIT_CAR_DR_2 = 0x12,
	PED_STATE_EXIT_CAR_DR_3 = 0x13,
	PED_STATE_EXIT_CAR_DR_4 = 0x14,
	PED_STATE_EXIT_CAR_DR_5 = 0x15,
	PED_STATE_CLOSE_DOOR_DR_1 = 0x16,
	PED_STATE_CLOSE_DOOR_DR_2 = 0x17,
	PED_STATE_CLOSE_DOOR_DR_3 = 0x18,
	PED_STATE_CLOSE_DOOR_DR_4 = 0x19,
	PED_STATE_ENTER_CAR_DR_WAIT = 0x1A,
	PED_STATE_ENTER_CAR_DR_INIT = 0x1B,
	PED_STATE_REMOVE_EXISTING_OCCUPANT = 0x1C,
	PED_STATE_REMOVE_EXISTING_OCCUPANT_WAIT = 0x1D,
	PED_STATE_CLIMB_INTO_CAR_1 = 0x1E,
	PED_STATE_CLIMB_INTO_CAR_2 = 0x1F,
	PED_STATE_CLIMB_INTO_CAR_3 = 0x20,
	PED_STATE_CLIMB_INTO_CAR_4 = 0x21,
	PED_STATE_CLIMB_INTO_CAR_5 = 0x22,
	PED_STATE_PULL_OUT_DR_1 = 0x23,
	PED_STATE_PULL_OUT_DR_2 = 0x24,
	PED_STATE_PULL_OUT_DR_3 = 0x25,
	PED_STATE_PULL_OUT_DR_4 = 0x26,
	PED_STATE_KNOCKED_DOWN_1 = 0x27,
	PED_STATE_KNOCKED_DOWN_2 = 0x28,
	PED_STATE_KNOCKED_DOWN_3 = 0x29,
	PED_STATE_KNOCKED_DOWN_4 = 0x2A,
	PED_STATE_STAND_UP_COOLDOWN = 0x2B,
	PED_STATE_CORPSE_DISSOLVE_1 = 0x2C,
	PED_STATE_CORPSE_DISSOLVE_2 = 0x2D,
	PED_STATE_PALETTE_SHIFT_WAIT = 0x2E,
	PED_STATE_COOLDOWN_TO_WALK = 0x2F,
	PED_STATE_TERRAIN_HAZARD_LOOP_1 = 0x30,
	PED_STATE_TERRAIN_HAZARD_LOOP_2 = 0x31,
	PED_STATE_HAZARD_LOOP_RECOVER = 0x32,
	PED_STATE_BIKE_TAKEOVER_1 = 0x33,
	PED_STATE_BIKE_TAKEOVER_2 = 0x34,
	PED_STATE_BIKE_TAKEOVER_3 = 0x35,
	PED_STATE_BIKE_TAKEOVER_4 = 0x36,
	PED_STATE_CARJACKED_DRAGGING = 0x37,
	PED_STATE_CARJACKED_FALL_1 = 0x39,
	PED_STATE_CARJACKED_FALL_2 = 0x3A,
	// 004532E0 starts train boarding at 0x3B.
	PED_STATE_TRAIN_BOARD_1 = 0x3B,
	PED_STATE_TRAIN_BOARD_2 = 0x3C,
	PED_STATE_TRAIN_BOARD_3 = 0x3D,
	PED_STATE_TRAIN_BOARD_4 = 0x3E,
	PED_STATE_TRAIN_BOARD_5 = 0x3F,
	PED_STATE_TRAIN_BOARD_FINISH = 0x40,
	PED_STATE_TRAIN_EXIT_1 = 0x41,
	PED_STATE_TRAIN_EXIT_2 = 0x42,
	PED_STATE_TRAIN_EXIT_3 = 0x43,
	PED_STATE_TRAIN_EXIT_4 = 0x44,
	PED_STATE_TRAIN_EXIT_5 = 0x45,
	PED_STATE_TRAIN_EXIT_FINISH = 0x46,
	PED_STATE_TURN_LEFT_1 = 0x47,
	PED_STATE_TURN_LEFT_2 = 0x48,
	PED_STATE_TURN_RIGHT_1 = 0x49,
	PED_STATE_TURN_RIGHT_2 = 0x4A,
	PED_STATE_DIVE_ROLL_FORWARD_1 = 0x4B,
	PED_STATE_DIVE_ROLL_FORWARD_2 = 0x4C,
	PED_STATE_DIVE_ROLL_FORWARD_END = 0x4D,
	PED_STATE_DIVE_ROLL_BACKWARD_1 = 0x4E,
	PED_STATE_DIVE_ROLL_BACKWARD_2 = 0x4F,
	PED_STATE_DIVE_ROLL_BACKWARD_END = 0x50,
	// 00452A3F starts mounting, not an ejection; 0x56-0x59 dismount.
	PED_STATE_BIKE_MOUNT_1 = 0x51,
	PED_STATE_BIKE_MOUNT_2 = 0x52,
	PED_STATE_BIKE_MOUNT_3 = 0x53,
	PED_STATE_BIKE_MOUNT_4 = 0x54,
	PED_STATE_BIKE_MOUNT_FINISH = 0x55,
	PED_STATE_BIKE_DISMOUNT_1 = 0x56,
	PED_STATE_BIKE_DISMOUNT_2 = 0x57,
	PED_STATE_BIKE_DISMOUNT_3 = 0x58,
	PED_STATE_BIKE_DISMOUNT_FINISH = 0x59,
	PED_STATE_STRUGGLE_STAND_UP_1 = 0x5A,
	PED_STATE_STRUGGLE_STAND_UP_2 = 0x5B,
	PED_STATE_STRUGGLE_STAND_UP_3 = 0x5C,
	PED_STATE_DROWNING_CHECK = 0x5D,
	PED_STATE_DROWNING_LOOP_1 = 0x5E,
	PED_STATE_DROWNING_LOOP_2 = 0x5F,
	PED_STATE_DROWNING_LOOP_3 = 0x60,
	PED_STATE_DROWNING_END = 0x61,
	PED_STATE_IDLE_COOLDOWN = 0x62,
	PED_STATE_UNKNOWN_63 = 0x63,
	PED_STATE_WAIT_FOR_VEHICLE_STOP_1 = 0x64,
	PED_STATE_WAIT_FOR_VEHICLE_STOP_2 = 0x65,
	PED_STATE_EXIT_CAR_PASS_1 = 0x66,
	PED_STATE_CLOSE_DOOR_PASS_1 = 0x67,
	PED_STATE_CLOSE_DOOR_PASS_WAIT = 0x68,
	PED_STATE_CLOSE_DOOR_PASS_2 = 0x69,
	PED_STATE_CLOSE_DOOR_PASS_END = 0x6A,
	// Sequence identity unresolved; existing vehicle helper names are not proof.
	PED_STATE_UNKNOWN_6B = 0x6B,
	PED_STATE_UNKNOWN_6C = 0x6C,
	PED_STATE_UNKNOWN_6D = 0x6D,
	PED_STATE_UNKNOWN_6E = 0x6E,
	PED_STATE_UNKNOWN_6F = 0x6F,
	PED_STATE_UNKNOWN_70 = 0x70,
	PED_STATE_UNKNOWN_71 = 0x71,
	PED_STATE_UNKNOWN_72 = 0x72,
	PED_STATE_VEHICLE_DODGE_START = 0x73,
	PED_STATE_DODGE_VEHICLE_SIDE_2 = 0x74,
	PED_STATE_DODGE_VEHICLE_SIDE_3 = 0x75,
	PED_STATE_DODGE_CHECK_SAFE = 0x76,
	PED_STATE_DODGE_COOLDOWN_1 = 0x77,
	PED_STATE_DODGE_COOLDOWN_2 = 0x78,
	PED_STATE_DODGE_LOOP_1 = 0x79,
	PED_STATE_DODGE_LOOP_2 = 0x7A,
	PED_STATE_DODGE_LOOP_3 = 0x7B,
	PED_STATE_DODGE_LOOP_4 = 0x7C,
	PED_STATE_DODGE_LOOP_5 = 0x7D,
	PED_STATE_UNKNOWN_7E = 0x7E,
	PED_STATE_SEATED_DRIVER_7F = 0x7F,
	PED_STATE_CONVERTIBLE_SEATED = 0x80,
	// 004455BB/00445788 use the second vehicle door; these are not fire states.
	PED_STATE_PASSENGER_BOARD_OPEN = 0x81,
	PED_STATE_PASSENGER_BOARD_STEP_1 = 0x82,
	PED_STATE_PASSENGER_BOARD_STEP_2 = 0x83,
	PED_STATE_PASSENGER_BOARD_STEP_3 = 0x84,
	PED_STATE_PASSENGER_BOARD_STEP_4 = 0x85,
	PED_STATE_PASSENGER_BOARD_STEP_5 = 0x86,
	PED_STATE_PASSENGER_BOARD_FINISH = 0x87,
	PED_STATE_IDLE_STAND_WAIT = 0x88,
	// 0042508F/004250A3 select backward/forward impact deaths by relative angle.
	PED_STATE_PROJECTILE_DEATH_BACKWARD_1 = 0x89,
	PED_STATE_PROJECTILE_DEATH_BACKWARD_2 = 0x8A,
	PED_STATE_PROJECTILE_DEATH_BACKWARD_3 = 0x8B,
	PED_STATE_PROJECTILE_DEATH_BACKWARD_FINISH = 0x8C,
	PED_STATE_PROJECTILE_DEATH_FORWARD_1 = 0x8D,
	PED_STATE_PROJECTILE_DEATH_FORWARD_2 = 0x8E,
	PED_STATE_PROJECTILE_DEATH_FORWARD_3 = 0x8F,
	PED_STATE_PROJECTILE_DEATH_FORWARD_4 = 0x90,
	PED_STATE_PROJECTILE_DEATH_FORWARD_FINISH = 0x91,
	PED_STATE_VEHICLE_PROXIMITY_DODGE = 0x92,
	PED_STATE_EXIT_CAR_PASS_SLIDE_1 = 0x93,
	PED_STATE_EXIT_CAR_PASS_SLIDE_2 = 0x94,
	PED_STATE_EXIT_CAR_PASS_SLIDE_3 = 0x95,
	PED_STATE_EXIT_CAR_PASS_SLIDE_4 = 0x96,
	PED_STATE_EXIT_CAR_PASS_SLIDE_5 = 0x97,
	PED_STATE_PASS_EXIT_END = 0x98,
	PED_STATE_UNARMED_HIT_1 = 0xA9,
	PED_STATE_UNARMED_HIT_2 = 0xAA,
	PED_STATE_UNARMED_HIT_3 = 0xAB,
	PED_STATE_UNARMED_HIT_4 = 0xAC,
	PED_STATE_UNARMED_HIT_5 = 0xAD,
	PED_STATE_UNARMED_HIT_RECOVER = 0xAE,
	PED_STATE_CAR_HIT_SLIDE_1 = 0xAF,
	PED_STATE_CAR_HIT_SLIDE_2 = 0xB0,
	PED_STATE_CAR_HIT_SLIDE_3 = 0xB1,
	PED_STATE_CAR_HIT_SLIDE_END = 0xB2,
	// Animation identity unresolved; preserve the original sequence IDs.
	PED_STATE_UNKNOWN_E9 = 0xE9,
	PED_STATE_UNKNOWN_EA = 0xEA,
	PED_STATE_UNKNOWN_EB = 0xEB,
	PED_STATE_UNKNOWN_EC = 0xEC,
	PED_STATE_UNKNOWN_ED = 0xED,
	PED_STATE_UNKNOWN_EE = 0xEE,
	PED_STATE_UNKNOWN_EF = 0xEF,
	PED_STATE_UNKNOWN_F0 = 0xF0,
	PED_STATE_UNKNOWN_F1 = 0xF1,
} PedStateEnum;

typedef enum WaypointGoalType //: int16_t
{
	GOAL_NONE = -0x1,
	GOAL_WALK_TO_POINT = 0x0,
	GOAL_BOARD_VEHICLE = 0xB,
	GOAL_TRANSIT_BOARD_1 = 0x37,
	GOAL_TRANSIT_BOARD_2 = 0x38,
	GOAL_STOP_AND_IDLE = 0x39,
	GOAL_SNAP_TO_CARDINAL = 0x3C,
	GOAL_UNKNOWN_3D = 0x3D,
	GOAL_ROAD_EDGE_TARGET_3E = 0x3E,
	GOAL_STOP_AND_FACE_TARGET = 0x64,
} WaypointGoalType;

typedef enum DriverActionMode //: int32_t
{
	ACTION_MODE_NORMAL = 0x8,
	PED_ACTION_0F = 0xF,
} DriverActionMode;

typedef enum CombatStateEnum //: int32_t
{
	COMBAT_STATE_NONE = 0x2,
	// 0044AACD/0044AABA: between bursts / waiting for the attack cooldown.
	PED_BEHAVIOR_COMBAT_READY = 0x8,
	COMBAT_STATE_DODGE_OBSTACLE_LEFT = 0x9,
	COMBAT_STATE_DODGE_OBSTACLE_RIGHT = 0xA,
	PED_BEHAVIOR_COMBAT_ATTACK_WAIT = 0x10,
	PED_BEHAVIOR_VEHICLE_BOARDING = 0x11,
	PED_BEHAVIOR_VEHICLE_DODGE = 0x12,
	// Used by ordinary vehicle exits as well as visible seated actors.
	PED_BEHAVIOR_VEHICLE_TRANSITION_13 = 0x13,
	// 004470CD/004470DC: no-weapon attack starts animation 0xA9 and state 20.
	PED_BEHAVIOR_UNARMED_ATTACK = 0x14,
	// Discrete junction-navigation phases, not combinations of combat bits.
	PED_BEHAVIOR_NAVIGATION_15 = 0x15,
	PED_BEHAVIOR_NAVIGATION_16 = 0x16,
	PED_BEHAVIOR_NAVIGATION_17 = 0x17,
	PED_BEHAVIOR_NAVIGATION_18 = 0x18,
	PED_BEHAVIOR_NAVIGATION_19 = 0x19,
	PED_BEHAVIOR_NAVIGATION_1A = 0x1A,
	PED_BEHAVIOR_NAVIGATION_1B = 0x1B,
	PED_BEHAVIOR_NAVIGATION_1C = 0x1C,
} CombatStateEnum;

#pragma pack(push, 1)

//typedef struct SocialGroup5
//{
//	int16_t leaderPedHandle;
//	int8_t activeMemberCount;
//	int16_t member_handles[10];
//	int8_t unknown1;
//	int16_t worldYAddition;
//	int8_t unknown3;
//} SocialGroup5;

typedef struct SocialGroup5
{
    /* Retail groups start at 00600BF0 with a 0x1B stride: AI_RemoveMemberFromGroup
       forms the group pointer with lea [R+R*8+600BF0h] (004430F0, 00443119) and
       reads leader/count/members at +4/+6/+7. IDA's label sits on the leader at
       00600BF4. The first 4 bytes are never accessed by name. The separate
       g_AmbientSpawnOffset word is retail 00600C0C. */
	uint8_t opaqueHead[4];      /* +0x00 */
	int16_t leaderPedHandle;    /* +0x04 */
	int8_t activeMemberCount;   /* +0x06 */
	int16_t member_handles[10]; /* +0x07 */
} SocialGroup5;

typedef struct PedEntityStruct
{
	int16_t entity_id;
	int16_t angularSteeringVelocity;
	int16_t movement_input_intent;
	int16_t movementSpeed;
	int8_t nativeRunSpeed;
	int16_t tickCounter;
	int16_t field6_0xb;
	int16_t offscreenFrameCounter;
	int16_t persistenceTier;
	int16_t turnAngleDelta;
	int16_t ownedVehicleId;
	int16_t likelyFactionId;
	int16_t activeState; //enum PedStateEnum activeState : 16;
	int16_t dwell_frame_timer;
	uint8_t isPlayerControlled;
	int16_t structuralHealth;
	int32_t spawn_cache_x;
	int32_t spawn_cache_y;
	int32_t spawn_cache_z;
	int32_t sourceX;
	int32_t sourceY;
	int8_t field21_0x32;
	int32_t targetTileX;
	int32_t targetTileY;
	int16_t passengerSlotEntityId;
	int16_t waypointGoalType; //enum WaypointGoalType waypointGoalType : 16;
	int16_t targetFacingAngleAtRest;
	uint8_t isActivelyFiring;
	uint8_t burst_fire_counter;
	uint8_t hasArrivedAtWaypoint;
	int8_t healthPercent;
	uint8_t is_surrender_locked;
	int16_t targetVehicleHandle;
	int16_t attachedObjectHandle;
	int16_t attachmentType;
	int16_t parentVehicleId;
	int16_t renderOffsetX;
	int16_t renderOffsetY;
	int16_t globalObjectsPoolIndex;
	int16_t killerPedHandle;
	int16_t drivingVehicleId;
	uint8_t paletteId;
	int32_t equipped_weapon_type;
	int16_t attack_cooldown;
	int16_t field44_0x5f;
	uint8_t burstCooldownTimer;
	int32_t spriteRemap;
	enum AiRole ai_role; // int32_t
	int32_t previousAiRole;
	enum DriverActionMode driverActionMode; // int32_t
	enum CombatStateEnum combatState; // int32_t
	int32_t previousCombatState;
	int16_t behaviorTimer;
	int16_t ownerEntityHandle;
	uint8_t navigationTickCounter;
	int8_t companion_link_id;
	int8_t groupSlotIndex;
	uint8_t isImmuneToCulling;
	int8_t trainIdx;
	struct RenderState physics;
	int8_t hazardContactTimer; /* signed: retail compares it with jle (0044EA60) */
	int16_t collisionObstructionTimer;
	int16_t previousAngle;
	int32_t stuckTrackingState;
	int16_t stuckFrameCounter;
	int16_t stuckEvadeAttempts;
	int16_t occupant_anim_state;
	uint8_t arrestDurationCounter;
} PedEntityStruct;

#pragma pack(pop)

extern SocialGroup5 g_SocialGroupRegistry[1];
extern int32_t g_ActivePlayerPedHandle;

extern PedEntityStruct g_PedEntityPool[620];

extern CollisionFootprint3D g_ProcessOccupantCollision3DScratchpad; // idb

extern int16_t g_GameDifficultyFlag;

extern int8_t g_TacticalStrafeStepCounter;
extern char g_PedestrianSpreadCounter;
extern char g_PedestrianPathAlternator;
extern char g_FlamethrowerTickCounter;

extern int16_t g_ActivePedestrianCount;
extern char g_SpawnSuccessFlag;

extern int16_t g_FrameTickMod4;

void Pedestrian_InitializePool();
PedEntityStruct* Pedestrian_GetFromId(int16_t offset);
int16_t Ped_SpawnEntityDirect(
	int32_t worldX,
	int32_t worldY,
	int32_t worldZ,
	int16_t movementSpeed,
	int16_t angle,
	int16_t activeAnimationId,
	int16_t spawnChain);

void Pedestrian_SpawnWorldInstance(int32_t spawnX, int32_t spawnY, uint32_t spawnZ, int16_t angle, int16_t entityId);

int16_t PedPool_SpawnReservedLawEnforcement(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t movementSpeed, int16_t headingAngle, int16_t attachmentType, int16_t parentVehicleId, int16_t renderOffsetY, int16_t renderOffsetX);

void Ped_TickState(PedEntityStruct* param_1);
void AI_AlertPedestriansToThreat(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t targetEntityHandle);
void Player_StartFiringWeapon(InteractionContext* a1);
void Vehicle_ExitDriver(VehicleEntityMaster* param_1);
void AI_ProcessFireWeapon(PedEntityStruct* param_1);
int16_t Entity_IsVisibleToAnyPlayer(PedEntityStruct* param_1);
int16_t Ped_SpawnPassenger(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t headingAngle);
int16_t Pedestrian_SpawnTransitPassenger(int16_t pedPoolIdx, int32_t spawnX, int32_t spawnY, int32_t spawnZ, int16_t spawnAngle, int32_t waypointX, int32_t waypointY);
int16_t Pedestrian_IsWithinSimulationRange(PedEntityStruct* param_1);
void Ped_TrySpawnAmbientEntity(int16_t forcedPoolSlotIdx);
bool Pedestrian_IsSpaceObstructed(PedEntityStruct* a1);
void Pedestrian_SetPaletteZeroFaction1(PedEntityStruct* a1);
void Pedestrian_SetWeaponType(int16_t pedId, int32_t weaponType);
bool SpecialSquad_GetLeaderPosition(int32_t* outWorldX, int32_t* outWorldY);
void Pedestrian_SetRunSpeed(PedEntityStruct* pPed, char flag);
void Pedestrian_SetSurrenderLockState(PedEntityStruct* param_1, bool forceSurrender);
void Ped_LockRouteToVehicleDoor(PedEntityStruct* pedEntity);
void Ped_LockRouteToPassengerDoor(PedEntityStruct* pPed);
void Player_StopFiringWeapon(InteractionContext* a1);
void Pedestrian_ClearTargetsInSector(int32_t sectorWorldX, int32_t sectorWorldY, int32_t sectorWorldZ);
void Ped_SetEquipedWeaponType(int16_t pedId, int32_t weaponId);
void Ped_SetPersistenceTier(int16_t pedHandle, int16_t persistenceTier);
void Driver_UpdateSpriteAnimation(PedEntityStruct* entity);
void Actor_ApplyCopProfile(int16_t* pSpriteGroupOffset, uint8_t* pPaletteId);
int16_t Entity_CheckCameraVisibility(PedEntityStruct* param_1);
int16_t Level_IsGridPointWithinPlayerStreamingRadius(int32_t targetGridX, int32_t targetGridY);
void Pedestrian_SpawnFromVehicle(
	int32_t worldX,
	int32_t worldY,
	int32_t groundZ,
	int16_t initialSpeed,
	int16_t facingAngle,
	int16_t animationId,
	int16_t pedObjectId,
	int16_t targetVehicleHandle);

void Driver_SpawnForVehicle(VehicleEntityMaster* param_1);


int32_t Map_GetTerrainHeightAt(int32_t mapX, int32_t mapY, int32_t mapZ);
int32_t Map_CalculateSlopeHeightOffset(uint16_t tileMetadata, int32_t worldX, int32_t worldY, int32_t predX, int32_t predY);

/* ---- merged from pedai.h ---- */

void Vehicle_InitiateExitSequence(uint32_t exitType, int32_t entityId);
void Ped_ConfigureAsPlayer(int32_t pedId);
void Pedestrian_ConvertPlayerToCivilianAI(int32_t pedPoolIndex);
void Player_ProcessVehicleContextSwitch(InteractionContext* a1);
void Pedestrian_ApplySteeringFilter(int16_t* pSteeringTargetForce, int32_t poolId);
void Pedestrian_SendToVehiclePassengerDoor(PedEntityStruct* a1, int16_t vehicleId);
void Pedestrian_HandleInteractiveVehicleCommand(InteractionContext* pInteraction, int16_t occupantPedHandle);
void Ped_DeactivatePoolEntry(int16_t entityId);
void AI_TickWorldEntities();
void AI_ProcessVehicleEntrySequence(PedEntityStruct* param_1);
void AI_ProcessWaypointNavigation(PedEntityStruct* pEntity);
uint8_t Physics_CheckFlankClearance(PedEntityStruct* pEntity, int8_t targetSide);
bool AI_CheckForwardTrajectoryClear(int32_t worldX, int32_t worldY, int32_t centerZ, int16_t angle);
bool Ped_GetIsAiRole9Arrested(int16_t pedHandle);
bool Ped_GetIsAiRole10Drowning(int16_t pedHandle);
void Vehicle_AssignDriverAndHandleCarjacking(VehicleEntityMaster* pVehicle, int16_t pedId);
void Pedestrian_ExecuteVehicleOrTrainBoarding(InteractionContext* scriptActionCode);
uint8_t Vehicle_ProcessOccupantExit(int16_t vehicleId);
void Pedestrian_SetHealthPercentage(int16_t entityId, char healthPercent);
void Pedestrian_ExecuteVehicleOrTrainExit(InteractionContext* a1);
void Player_ResolveSpawnLocation(PedEntityStruct* pPed, int32_t spawnPoolSel);
void Player_ResolveMultiplayerSpawnLocation(PedEntityStruct* pObject);
TrackingTargetContext* Ped_GetTrackingFromPed(int32_t masterEntityId);
void Traffic_LockTargetNodeCoordinates(PedEntityStruct* param_1);
TrackingTargetContext* Train_Vehicle_GetTrackingFromTrain(int32_t targetTrainId);
int16_t Train_GetBoardingPassengerId();
void Pedestrian_RequestMovementToWaypoint(
    PedEntityStruct* pPed,
    int32_t targetX,
    int32_t targetY,
    int16_t arrivalAngle,
    int16_t goalBehaviorType);

void Ped_SetNewTargetTile(PedEntityStruct* a1, int32_t worldX, int32_t worldY, int16_t angle);

void Pedestrian_AssignPassengerBoarding(PedEntityStruct* pPed, int16_t vehicleId);

bool AI_CheckMovementPathClear(int32_t worldX, int32_t worldY, int32_t centerZ, int16_t headingAngle);
void AI_ResolveObstacleAvoidance(PedEntityStruct* pEntity);
void AI_ProcessPedestrianProximity(PedEntityStruct* pVehicle, PedEntityStruct* pObject);
void AI_CalculateNextMovementStep(int32_t* outNextX, int32_t* outNextY, PedEntityStruct* pPed);
void AI_ProcessCombatEngagement(PedEntityStruct* pPed);
void Traffic_NavigateJunctionGrid(PedEntityStruct* param_1);
void Ped_SetRemapAndPaletteWithFaction(int16_t pedId, int16_t factionId, uint8_t palette);

#endif
