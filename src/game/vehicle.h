#ifndef VEHICLE_H
#define VEHICLE_H

#include "compat_stdint.h"

#include "globals.h"
#include "collision.h"
#include "renderstate.h"
#include "carinfo.h"
#include "transform.h"
#include "train.h"

#define PED_DRIVER_ID_OFFSET 200
#define MAX_VEHICLES         400

// 00498233 dispatches -1, 0, 1, 2, 3, 9, 10 and 50; 4-8 are unresolved.
typedef enum DriverAIClass //: int16_t
{
	VEHICLE_CONTROL_DISABLED = -0x1,
	VEHICLE_CONTROL_DIRECT = 0x0,
	VEHICLE_CONTROL_PARKED = 0x1,
	VEHICLE_CONTROL_SERVICE_ROUTE = 0x2,
	VEHICLE_CONTROL_ROAD_AI_03 = 0x3,
	VEHICLE_CONTROL_UNKNOWN_04 = 0x4,
	VEHICLE_CONTROL_UNKNOWN_05 = 0x5,
	VEHICLE_CONTROL_UNKNOWN_06 = 0x6,
	VEHICLE_CONTROL_UNKNOWN_07 = 0x7,
	VEHICLE_CONTROL_UNKNOWN_08 = 0x8,
	VEHICLE_CONTROL_PURSUIT_AI_09 = 0x9,
	VEHICLE_CONTROL_SCRIPT_AI_0A = 0xA,
	VEHICLE_CONTROL_PATH_TRACKING = 0x32,
} DriverAIClass;

enum VehicleSlotStatus //: int16_t
{
	VEHICLE_STATUS_UNASSIGNED = -0x1,
	VEHICLE_STATUS_INITIALIZED = 0x0,
	VEHICLE_STATUS_NORMAL = 0x1,
	VEHICLE_STATUS_WRECKED_SLIDING = 0x7,
	VEHICLE_STATUS_BIKE_RIDER_TRANSITION = 0x8,
};

typedef enum TEST_VEH_TYPE //: int16_t
{
	V_BUS = 0x0,
	V_FRONT_OF_JUGGERNAUT = 0x1,
	V_BACK_OF_JUGGERNAUT = 0x2,
	V_MOTORCYCLE = 0x3,
	V_CAR = 0x4,
	V_UNKNOWN_5 = 0x5,
	V_UNKNOWN_6 = 0x6,
	V_UNKNOWN_7 = 0x7,
	V_TRAIN = 0x8,
	V_UNKNOWN_09 = 0x9,
	V_UNKNOWN_13 = 0xD,
	V_UNKNOWN_0E = 0xE,
} TEST_VEH_TYPE;

typedef enum BinnedHeadingAxis //: int16_t
{
	HEADING_NORTH = 0x1,
	HEADING_SOUTH = 0x2,
	HEADING_WEST = 0x4,
	HEADING_EAST = 0x8,
} BinnedHeadingAxis;

#pragma pack(push, 1)
typedef struct VehicleEntityMaster
{
	int16_t vehicle_id;
	int16_t currentDriverEntityHandle;
	int16_t driverAIClass;
	int16_t is_visible_to_player;
	int16_t status;
	int16_t current_applied_force;
	int32_t previous_world_x;
	int32_t previous_world_y;
	int32_t front_axle_pos_x;
	int32_t front_axle_pos_y;
	int16_t currentVelocitySigned;
	int16_t accelAccumulator;
	int16_t baseAccelerationRate;
	int16_t model_id;
	int16_t door_rpx;
	int16_t door_rpy;
	int16_t max_speed;
	int16_t min_speed;
	int16_t width;
	int16_t sourceY;
	int16_t collision_filter_flags;
	int16_t braking;
	int16_t car_vtype;
	int16_t wheelbase_total_length;
	struct CollisionFootprint3D collision_footprint;
	int16_t aiLookaheadStep;
	int16_t maxHealth;
	int16_t despawn_countdown_timer;
	uint8_t field28_0x82;
	uint8_t field29_0x83;
	int16_t field30_0x84;
	int16_t field31_0x86;
	int16_t scriptSpawned;
	int16_t chassis_half_width;
	int16_t chassis_half_length;
	int16_t speedModifier;
	int16_t front_wheel_angle;
	int16_t is_auto_aligning;
	int16_t last_cardinal_axis;
	int16_t steering_correction_rate;
	int16_t baseSteeringLimit;
	int32_t spawnAIPhase;
	int16_t bombDetonationTimer;
	int16_t binned_heading_axis;
	uint8_t field44_0xa2;
	int16_t wheel_rotation_odometer;
	int16_t traffic_light_state;
	int32_t rear_axle_pos_x;
	int32_t rear_axle_pos_y;
	int16_t rear_wheel_angle;
	int16_t is_emergency_braking;
	int16_t sim_table_index;
	int16_t rootVehicleId;
	int16_t field53_0xb7;
	int16_t skid_friction_coefficient;
	int16_t is_handbrake_active;
	int16_t ai_lane_steering_state;
	int16_t alignment_tolerance;
	int16_t waterImmersionState;
	int16_t doorAnimFrame;
	int16_t bForceSimActive;
	int16_t field61_0xc7;
	int16_t trafficPacifierSpeedLimit;
	int16_t weaponCooldownTimer;
	int16_t craneLiftHeight;
	int16_t locked_lane_axis;
	int16_t fireProgressionStage;
	int16_t road_segment_id;
	int16_t attachmentAnimTimer;
	int16_t aiActionOverrideState;
	int16_t spawnHeading;
	int32_t spawnWorldX;
	int32_t spawnWorldY;
	int32_t spawnWorldZ;
	int16_t is_engine_burning;
	int16_t attachmentClass;
	int16_t motorcycle_drift_offset;
	uint8_t field88_0xed;
	uint8_t field89_0xee;
	uint8_t field90_0xef;
	uint8_t field91_0xf0;
	uint8_t field92_0xf1;
	uint8_t field93_0xf2;
	int16_t sprite_number;
	int16_t relative_impact_angle;
	int16_t damagePercent;
	int16_t attachedChildCount;
	int16_t tireSlipCounter;
	int16_t gearShiftTimer;
	int16_t braking_deceleration_limit;
	int32_t ground_elevation_baseline;
	uint8_t field102_0x105;
	uint8_t field103_0x106;
	int16_t target_lane_pixel_offset;
	int16_t airborne_frame_counter;
	uint8_t field106_0x10b;
	uint8_t field107_0x10c;
	int16_t wreckExplosionDelayTimer;
	int16_t bIsMissionCritical;
	uint8_t field110_0x111;
	uint8_t current_path_index;
	int16_t childAttachmentObject2;
	int16_t childAttachmentObject1;
	LevelTrigger* trigger;
	int16_t skidmark_distance_counter;
	uint8_t field116_0x11d;
	uint8_t field117_0x11e;
	int16_t hasCollision;
	int16_t field119_0x121;
	int16_t scriptControlState;
	int16_t is_horn_audio_active;
	uint8_t field122_0x127;
	uint8_t field123_0x128;
	uint8_t field124_0x129;
	uint8_t field125_0x12a;
	int16_t scriptObjectType;
	int16_t is_horn_emitting;
	int8_t hornAudioVariationId;
	uint8_t entity_type;
	uint8_t is_input_locked;
	int16_t attacking_player_id;
	int32_t stateResetTimer;
	uint8_t is_sleeping_flag;
	int8_t isFootbrakePressed;
	int8_t isHandbrakePressed;
	int8_t throttleGearState;
	uint8_t matrix_sync_flag;
	uint8_t matrix_sync_flag_second;
	int16_t brakeSquealTracker;
	float thrust;
	float tire_skid_intensity;
	uint8_t field145_0x148;
	uint8_t field146_0x149;
	uint8_t field147_0x14a;
	uint8_t field148_0x14b;
	int32_t field149_0x14c;
	int32_t field150_0x150;
	int32_t field151_0x154;
	int32_t field152_0x158;
	int32_t field153_0x15c;
	int32_t field154_0x160;
	int32_t field155_0x164;
	int32_t field156_0x168;
	Vector2D lateralDirection;
	int32_t field159_0x174;
	int32_t field160_0x178;
	float residual_impulse_magnitude;
	float rotation_radians_orthogonal;
	struct TransformNode2D transform_node;
	int8_t wheel_particle_timer_R;
	int8_t wheel_particle_timer_L;
	struct CollisionFootprint3D collision_snapshot;
	int32_t cached_last_pos_x;
	int32_t cached_last_pos_y;
	int32_t cached_last_pos_z;
	int16_t visualHeadingAngle;
	float impulse_magnitude_x;
	float impulse_magnitude_y;
	float impulse_offset_x;
	float impulse_offset_y;
	uint8_t external_impulse_state;
	int16_t clamped_speed_snapshot;
	int32_t is_law_enforcement_lockable;
	int32_t doors_locked;
	uint8_t palette_index;
	struct RenderState physics_state;
	struct car_info_struct* pCarStaticData;
} VehicleEntityMaster;
#pragma pack(pop)

extern int16_t g_VehicleThrottleInputs[400];

extern VehicleEntityMaster g_VehicleEntryPool[400];

extern int32_t g_NextAvailableTrafficId;

int16_t Vehicle_IsSteeringCorrectionRateNonZero(VehicleEntityMaster* param_1);
void Vehicle_SetAiLaneStreetingStateFour(VehicleEntityMaster* param_1);
void Vehicle_SetLaneStreetStateThree(VehicleEntityMaster* param_1);
uint16_t Vehicle_HasNoAttachedChildren(VehicleEntityMaster* param_1);
int16_t Vehicle_GetIsStopped(VehicleEntityMaster* param_1);
int16_t Vehicle_GetBinnedHeadingAxis(VehicleEntityMaster* param_1);
int16_t Vehicle_GetLockedLaneAxis(VehicleEntityMaster* param_1);
void Vehicle_ForceVehicleBrake(VehicleEntityMaster* param_1);
void Vehicle_SetEmergencyBrakingZero(VehicleEntityMaster* pVehicle);
uint8_t Vehicle_GetTileX(VehicleEntityMaster* a1);
uint8_t Vehicle_GetTileY(VehicleEntityMaster* a1);
int32_t Vehicle_GetTileZ(VehicleEntityMaster* param_1);
int32_t Vehicle_GetWorldX(VehicleEntityMaster* param_1);
int32_t Vehicle_GetWorldY(VehicleEntityMaster* param_1);
int32_t Vehicle_GetWorldZ(VehicleEntityMaster* param_1);
int16_t Vehicle_GetVehicleCurrentPathIndex(VehicleEntityMaster* param_1);
void Vehicle_AddOneToCurrentPathIndex(VehicleEntityMaster* param_1);
void Vehicle_SetHornState(int16_t vehicleId, int32_t isKeyPressed);
void Vehicle_ProcessSirenOrAlarmTrigger(int32_t a1);
void Vehicle_SetIsSlotActive(int16_t vehicleId, int16_t isActive);
int16_t Vehicle_IsPositionClearOfVehicles(int32_t worldX, int32_t worldY, int32_t worldZ, VehicleEntityMaster* pVehicle);
int16_t SpatialGrid_IsAreaClearOfVehicles(int32_t worldX, int32_t worldY, int32_t worldZ, VehicleEntityMaster* param_4);
void Vehicle_SetEntityClassZero(int16_t vehicleId);
void Vehicle_ConfigureParkedTraffic(int16_t vehicleIdx);
void Vehicle_SetThrottleInput(int16_t vehicleId, int16_t throttleInput);
void Vehicle_UpdateAIStateHandshake(VehicleEntityMaster* param_1);
bool Vehicle_IsPaletteEntryValid(VehicleEntityMaster* pVehicle, int16_t remapIdx);
void Vehicle_SetPaletteId(VehicleEntityMaster* param_1, uint8_t paletteId);
void Vehicle_AssignNextAmbientColor(int16_t vehicleId);
int16_t Collision_RaycastObstacleCheck(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t* selfIgnoreHandle);
/* Retail 0045CBF7 passes an ignored fifth cdecl DWORD to 00494400. */
int16_t Entity_AllocatePoolMemory(int32_t initialX, int32_t initialY, int32_t initialZ, int16_t carModelId, int32_t);
int16_t Traffic_ScriptSpawnAmbientVehicleOnRoad(int32_t worldX, int32_t worldY, int32_t worldZ);
uint16_t Vehicle_SpawnSafeAtAbsoluteZ(int32_t param_1, int32_t param_2, int32_t param_3, int16_t param_4, int16_t param_5, uint16_t param_6, uint8_t param_7);
int16_t Vehicle_IntensifyFireStage(int16_t vehicleId);
int16_t Vehicle_SuppressFireStage(int16_t vehicleId);
void Vehicle_SetAIState(int16_t vehicleId, int16_t aiState);
int16_t Vehicle_GetCurrentVelocityById(int16_t vehicleId);
void Vehicle_SetDriver(int16_t vehicleId, int16_t pedId);
int16_t Vehicle_AI_UpdateSteeringServo(VehicleEntityMaster* param_1, int16_t targetSteerAngle);
int16_t Vehicle_IsWithinAnyPlayerView(VehicleEntityMaster* param_1);
int16_t Player_IsCoordinateNearViewport(int32_t worldX, int32_t worldY);
void Vehicle_SetCurrentPathIndexZero(VehicleEntityMaster* a1);
int16_t Vehicle_GetCurrentVelocity(VehicleEntityMaster* a1);
int16_t Vehicle_GetMaxSpeed(VehicleEntityMaster* param_1);
void Vehicle_SetCurrentVelocitySigned(VehicleEntityMaster* pVehicle, int16_t currentVelocitySigned);
void Vehicle_ForceBrakingVelocityCap(VehicleEntityMaster* param_1);
void Vehicle_SubtractOneToCurrentVelocity(VehicleEntityMaster* a1);
void Vehicle_CheckLaneAlignmentBreakout(VehicleEntityMaster* param_1);
void Vehicle_AddOneToCurrentVelocity(VehicleEntityMaster* param_1);
int16_t Vehicle_GetIsConvertible(int16_t vehicleId);
void Entity_SyncPhysicsToWorld(int32_t param_1);
bool Vehicle_IsBoundToScriptObject(VehicleEntityMaster* veh);
//Camera_ProcessFollowPhysics proves this had a parameter mismatch
uint8_t Vehicle_IsSlowOrHeavyVehicle();
void Vehicle_SyncCollisionMatrixX(VehicleEntityMaster* param_1);
void Vehicle_SyncCollisionMatrixY(VehicleEntityMaster* param_1);
void Vehicle_SyncTransformAndMatrix(VehicleEntityMaster* pVehicle);
void Vehicle_CommitCachedPosition(VehicleEntityMaster* param_1);
void Vehicle_SyncPhysicsToRenderSnapshot(VehicleEntityMaster* pVeh);
void Vehicle_BacktrackCollisionContact(VehicleEntityMaster* pVehicle);
void Vehicle_PlaySmashSfx(VehicleEntityMaster* a1);
void Vehicle_InitializeRuntimeState(int16_t vehicleId);
VehicleEntityMaster* Vehicle_GetFromId(int16_t vehicleId);
void Traffic_ManagerTick();
void Game_TrafficAndEntityInitializer();
int32_t Vehicle_GetNextAvailableId();
void Vehicle_Teardown(int16_t vehicleId);
int16_t Vehicle_GetDoorFrame(int16_t a1);
int16_t Vehicle_StepOpenDoor(int16_t vehicleId);
int16_t Vehicle_StepCloseDoor(int16_t vehicleId);
int16_t Vehicle_StepCranePickupCar(int16_t vehicleId);
int16_t Vehicle_StepCraneLowerCar(int16_t vehicleId);
void Vehicle_AI_ReactToPlayerHorn(VehicleEntityMaster* pVeh);
void Vehicle_CancelLaneAlignment(VehicleEntityMaster* param_1);
int16_t Vehicle_GetAngle(VehicleEntityMaster* a1);
int16_t Vehicle_GetAiLaneSteeringState(VehicleEntityMaster* param_1);
void Vehicle_SetAiLaneSteeringState(VehicleEntityMaster* pVehicle, int16_t aiLaneSteeringState);
void Vehicle_SetCurrentAppliedForceZero(VehicleEntityMaster* param_1);
void Vehicle_SetCurrentAppliedForceFromBaseAccelerationRate(VehicleEntityMaster* a1);
void Vehicle_SetPreviousWorldPositionFromCurrent(VehicleEntityMaster* a1);
void Vehicle_PickupSpeedBoost(VehicleEntityMaster* a1);
char Vehicle_GetDamagePercent(int16_t vehicleId);
void Vehicle_AccumulateDamage(VehicleEntityMaster* param_1, int16_t damageAmount);
void Vehicle_SetDamage(VehicleEntityMaster* pVehicle, int16_t newDamageValue);
void Vehicle_InitializeAxlePositions(VehicleEntityMaster* pVeh);
void Train_SpawnBurningWreckageEntities(StackWreckNode* pWreckList);
uint32_t Train_ProbeTrackObstructions(int32_t centerX, int32_t centerY, int32_t centerZ, int16_t speed, int16_t angle, int16_t selfBogieId);
TrackingTargetContext* Vehicle_GetTrackingFromVehicle(int16_t vehicleEntityId);
void Vehicle_ResetAttachedObjects(VehicleEntityMaster* param_1);
void Vehicle_IfModel37_SetChildAttachment1(VehicleEntityMaster* a1);
void Vehicle_ResetState(VehicleEntityMaster* param_1);
int16_t Vehicle_SpawnForcedOnGround(
	int32_t worldX,
	int32_t worldY,
	int32_t worldZ,
	int16_t modelId,
	int16_t linkTarget,
	uint16_t heading,
	uint8_t paletteId);
int16_t Traffic_ResolveSpatialOverlap(int32_t targetX, int32_t targetY, VehicleEntityMaster* originVehicle);
int16_t Entity_AllocatePoolSlot(
	int32_t worldX,
	int32_t worldY,
	int32_t worldZ,
	int16_t carModelId,
	int16_t aiEvasionState);

void Vehicle_UpdateTireTracksAndParticles(VehicleEntityMaster*);

#endif

