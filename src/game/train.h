#ifndef TRAIN_H
#define TRAIN_H

#include "compat_stdint.h"
#include "renderstate.h"

typedef struct GlobalObjectEntry GlobalObjectEntry;

#pragma pack(push, 1)

typedef struct StackWreckNode StackWreckNode;
typedef struct StackWreckNode
{
  int32_t worldX;
  int32_t worldY;
  int32_t worldZ;
  int16_t angle;
  int16_t speed;
  uint16_t train_type_class;
  StackWreckNode* pNext;
} StackWreckNode;

typedef struct TrainBoardingResult
{
	int16_t boarding_angle;
	int16_t boarding_speed;
} TrainBoardingResult;

typedef struct TrainPlayerContextHub
{
	TrainBoardingResult boarding;
	int32_t telemetry_world_x;
	int32_t telemetry_world_y;
	int32_t telemetry_world_z;
	int16_t telemetry_heading;
	int16_t telemetry_throttle;
	int16_t turn_radius_limiter;
	int16_t skid_threshold;
} TrainPlayerContextHub;

typedef struct TrainPlatformExitContext
{
  int16_t local_offset_x[2];
  int16_t local_offset_y[2];
  uint8_t side_doors_active[2];
} TrainPlatformExitContext;

typedef struct SplineLookupEntry
{
	uint8_t x_offset;
	uint8_t y_offset;
	int16_t angle_delta;
} SplineLookupEntry;

typedef struct BogieState
{
	struct RenderState physics;
	uint8_t track_tile_x;
	uint8_t track_tile_y;
	uint8_t track_map_layer;
	uint8_t spline_progress_fraction;
	uint8_t is_spatial_registered;
	uint8_t track_direction;
	uint8_t spawn_direction;
	uint8_t deceleration_step;
	uint8_t elevation_slope_state;
	uint8_t slope_height_sub_step;
	uint8_t is_on_slope_mesh;
	uint8_t curve_trajectory_type;
	uint8_t is_inside_tunnel_grade;
	uint8_t node_tracking_status;
	uint8_t global_bogie_id;
} BogieState;


/* One carriage door: retail indexes these by bogie with a 20-byte stride
 * (lea eax,[eax+eax*4]; shl 2 at 0045E91E/0045E929; stores at 0045E9AA..0045E9B8). */
typedef struct CarriageDoor
{
	int32_t anchor_x;
	int32_t anchor_y;
	int32_t anchor_z;
	uint8_t open;
	uint8_t state_flags;
	int16_t object_handle;
	GlobalObjectEntry* object;
} CarriageDoor;

typedef struct TrainCarriageState
{
	struct BogieState bogies[2];
	uint8_t chassis_tile_x;
	uint8_t chassis_tile_y;
	int8_t chassis_tile_z;
	struct RenderState chassis_physics;
	int8_t carriage_model_id;
	uint8_t structural_type_token;
	uint8_t passenger_capacity;
	uint8_t is_alignment_inverted;
	struct CarriageDoor doors[2]; /* [0] left, [1] right; indexed by bogie (0045E929) */
	uint8_t layout_renderer_layer;
	uint8_t chain_link_completed;
} TrainCarriageState;

typedef struct TrainState
{
	uint8_t train_type_class;
	uint8_t movement_state;
	uint8_t station_stop_timer;
	uint8_t passenger_occupancy_type;
	uint8_t current_throttle;
	int16_t activePassengerPedId;
	uint8_t track_direction_inverted;
	uint8_t ai_fallback_state;
	uint8_t source_station_id;
	uint8_t target_station_id;
	uint8_t route_grid_x;
	uint8_t route_grid_y;
	uint8_t last_visited_station_id;
	uint8_t next_scheduled_station_id;
	uint8_t next_route_node_id;
	uint8_t boarding_carriage_idx;
	uint8_t exit_carriage_idx;
	uint8_t boarding_bogie_idx;
	uint8_t exit_bogie_idx;
	uint8_t line_id_index;
	uint8_t target_line_index;
	int16_t track_node_link_id;
	int16_t departure_delay_ticks;
	uint8_t signal_block_override;
	uint8_t braking_force_scalar;
	uint8_t state_modifier_flag;
	uint8_t emergency_stop_flag;
	uint8_t door_safety_lock;
	uint8_t incident_report_status;
	uint8_t max_carriages_count;
	uint8_t station_arrival_flag;
	struct TrainCarriageState carriages[4];
	uint8_t signal_debounce_tick;
} TrainState;

#pragma pack(pop)

extern TrainPlayerContextHub g_ActiveTrainPlayerContext;

void Train_Manager_Init();
uint8_t Level_TickRailwaySubsystem();
char Train_CheckStationPlatformAlignment(uint8_t trainIdx);
TrainPlatformExitContext* Train_GetPlatformInteractionOffsets(uint8_t trainEntityId);
RenderState* Train_GetPhysicsStateFromPackedByte(uint8_t packedTrainStateBogie);
TrainState* Train_GetStateForIndex(int16_t trainIdx);
int16_t Train_GetMaxSpawnTrainCount();
bool Train_AnyTrainDerailed();
void Train_UpdateAll();
int8_t Train_SpawnActiveMapInstances();
void Math_BakeTrigonometricLookups();
void Train_TriggerCarriageDerailment(uint8_t trainIdx, uint8_t carriageIdx);
void Train_DebarkPassenger(uint8_t trainIdx, int16_t pedIndex);
uint8_t Train_DispatchEntityMessage(uint8_t commandId, uint8_t targetTrain);

bool Train_IsLocomotiveCarriage(uint8_t a1);

void Train_AnimateCarriageDoors(uint8_t trainIdx);

#endif
