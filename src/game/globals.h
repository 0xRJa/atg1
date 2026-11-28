// Globals.h
#ifndef GLOBALS_H
#define GLOBALS_H

#include "compat_stdint.h"

typedef int32_t Fix32;

// Event IDs at 004629D0; generic EVENT names retain unresolved caller meanings.
typedef enum ScoreEventType //: int32_t
{
	SCORE_PED_KILL_DEFAULT = 0x1,
	SCORE_PED_KILL_SPECIAL_02 = 0x2,
	SCORE_PED_KILL_TIER_02 = 0x3,
	SCORE_PED_KILL_TIER_06 = 0x4,
	SCORE_PED_KILL_REMAP_14 = 0x5,
	SCORE_EVENT_06 = 0x6,
	SCORE_GOURANGA_STRIKE = 0x7,
	SCORE_PED_KILL_REMAP_17 = 0x8,
	SCORE_PED_KILL_REMAP_GROUP_09 = 0x9,
	SCORE_PED_KILL_SPECIAL_0A = 0xA,
	SCORE_EVENT_0B = 0xB,
	SCORE_PED_KILL_REMAP_22 = 0xC,
	SCORE_PED_KILL_REMAP_30 = 0xD,
	SCORE_PED_KILL_REMAP_36 = 0xE,
	SCORE_EVENT_0F = 0xF,
	SCORE_EVENT_10 = 0x10,
	SCORE_EVENT_11 = 0x11,
	SCORE_EVENT_12 = 0x12,
	SCORE_VEHICLE_DESTROY_DEFAULT = 0x14,
	SCORE_EVENT_15 = 0x15,
	SCORE_EVENT_16 = 0x16,
	SCORE_EVENT_17 = 0x17,
	SCORE_EVENT_18 = 0x18,
	SCORE_EVENT_19 = 0x19,
	SCORE_EVENT_1A = 0x1A,
	SCORE_EVENT_1B = 0x1B,
	SCORE_VEHICLE_ACQUIRE_DEFAULT = 0x1C,
	SCORE_EVENT_1D = 0x1D,
	SCORE_VEHICLE_ACQUIRE_MODELS_03_29 = 0x1E,
	SCORE_VEHICLE_ACQUIRE_MODEL_2B = 0x1F,
	SCORE_VEHICLE_ACQUIRE_MODEL_23 = 0x20,
	SCORE_VEHICLE_ACQUIRE_MODELS_09_0B_0C = 0x21,
	SCORE_VEHICLE_ACQUIRE_MODELS_05_0F_10 = 0x22,
	SCORE_VEHICLE_ACQUIRE_MODELS_04_20 = 0x23,
	SCORE_VEHICLE_ACQUIRE_MODEL_2A = 0x24,
	SCORE_SCANNER_INCIDENT_06 = 0x25,
	SCORE_EVENT_26 = 0x26,
	SCORE_EVENT_27 = 0x27,
	SCORE_VEHICLE_DESTROY_MODELS_04_20 = 0x28,
	SCORE_VEHICLE_DESTROY_MODEL_05 = 0x29,
	SCORE_VEHICLE_DESTROY_MODEL_2A = 0x2A,
	SCORE_EVENT_2B = 0x2B,
	SCORE_EVENT_2D = 0x2D,
} ScoreEventType;

// 0040FB20 dispatches concrete pools. QUERY values select scans, not entity bits.
// Train bogies/carriages register 8/10 at 0045E67C/0045EAC6.
typedef enum EntityPoolObjectType //: int8_t
{
	SPATIAL_QUERY_ANY = 0x0,
	SPATIAL_TYPE_PED = 0x1,
	SPATIAL_TYPE_UNKNOWN_02 = 0x2,
	SPATIAL_TYPE_OBJECT = 0x3,
	SPATIAL_TYPE_UNKNOWN_04 = 0x4,
	SPATIAL_TYPE_UNKNOWN_05 = 0x5,
	SPATIAL_TYPE_VEHICLE = 0x6,
	SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE = 0x7,
	SPATIAL_TYPE_TRAIN_BOGIE = 0x8,
	SPATIAL_TYPE_UNKNOWN_09 = 0x9,
	SPATIAL_TYPE_TRAIN_CARRIAGE = 0xA,
	SPATIAL_TYPE_UNKNOWN_0B = 0xB,
	SPATIAL_TYPE_EXPLOSION_FX = 0xC,
	SPATIAL_TYPE_UNKNOWN_0D = 0xD,
	SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT = 0xE,
	SPATIAL_TYPE_UNKNOWN_0F = 0xF,
	SPATIAL_TYPE_UNKNOWN_10 = 0x10,
	// 0040D880 scan selectors; neither value can be registered as a pool type.
	SPATIAL_QUERY_NON_PED_COLLIDABLE = 0x11,
	SPATIAL_QUERY_OBJECTS_AND_CARRIAGES = 0x12,
	SPATIAL_TYPE_UNKNOWN_13 = 0x13,
	SPATIAL_TYPE_UNKNOWN_14 = 0x14,
	SPATIAL_TYPE_UNKNOWN_15 = 0x15,
	SPATIAL_TYPE_UNKNOWN_16 = 0x16,
	SPATIAL_TYPE_UNKNOWN_17 = 0x17,
	SPATIAL_TYPE_UNKNOWN_18 = 0x18,
	SPATIAL_TYPE_UNKNOWN_19 = 0x19,
	SPATIAL_TYPE_UNKNOWN_1A = 0x1A,
	SPATIAL_TYPE_UNKNOWN_1B = 0x1B,
	SPATIAL_TYPE_UNKNOWN_1C = 0x1C,
	SPATIAL_TYPE_UNKNOWN_1D = 0x1D,
	SPATIAL_TYPE_SCRIPT_HELICOPTER = 0x1E,
	SPATIAL_TYPE_UNASSIGNED = -0x1,
} EntityPoolObjectType;

enum OBJECT_INFO_STATUS //: int8_t
{
	NORMAL = 0x0,
	IGNORABLE_CAN_DRIVE_OVER = 0x1,
	SMASHABLE_BREAKS_ON_LANDING = 0x2,
	INVISIBLE = 0x3,
	UNKNOWN_4 = 0x4,
	PARTICLE = 0x5,
	CAROBJECT = 0x6,
	PEDESTRIAN = 0x7,
	UNKNOWN_8 = 0x8,
	POWERUP = 0x9,
};

// Discrete roles. Unknown IDs must not be written as combinations of other roles.
typedef enum AiRole //: int32_t
{
	PED_AI_ROLE_FLEEING = 0x1,
	PED_AI_ROLE_WANDERER = 0x2,
	PED_AI_ROLE_STATIONARY = 0x3,
	PED_AI_ROLE_FOLLOW_TARGET = 0x4,
	PED_AI_ROLE_UNKNOWN_5 = 0x5,
	PED_AI_ROLE_PASSENGER = 0x6,
	PED_AI_ROLE_DRIVER = 0x7,
	PED_AI_ROLE_ARRESTED = 0x9,
	PED_AI_ROLE_VERTICAL_GAP_0A = 0xA, // 00450EF4; exact hazard identity unresolved.
	PED_AI_ROLE_COP_ARRESTING = 0xB,
	PED_AI_ROLE_SERVICE_ASSIGNED_0C = 0xC,
	PED_AI_ROLE_UNKNOWN_0E = 0xE,
	PED_AI_ROLE_TRANSIT_BOARD_0F = 0xF,
	PED_AI_ROLE_TRANSIT_BOARD_10 = 0x10,
	PED_AI_ROLE_TRAIN = 0x12,
	PED_AI_ROLE_UNKNOWN_15 = 0x15,
	PED_AI_ROLE_UNKNOWN_16 = 0x16,
	PED_AI_ROLE_DEAD = 0x17,
	PED_AI_ROLE_TERRAIN_HAZARD_18 = 0x18, // 00450E5F; terrain 0x10 drains health.
} AiRole;


typedef enum CrimeType //: int32_t
{
	CRIME_UNKNOWN_0 = 0x0,
	CRIME_UNKNOWN_1 = 0x1,
	CRIME_RTA = 0x2,
	CRIME_HAR = 0x3,
	CRIME_HIJ = 0x4,
	CRIME_CAR = 0x5,
	CRIME_UNKNOWN_6 = 0x6,
	CRIME_SHO = 0x7,
	CRIME_MUR = 0x8,
	CRIME_BAN = 0x9,
} CrimeType;

typedef enum VehicleInteractionState //: int32_t
{
	VINTERACTION_STATE_DRIVING = 0x0,
	VINTERACTION_STATE_ON_FOOT = 0x2,
	VINTERACTION_STATE_IN_TRAIN = 0x1,
	VINTERACTION_STATE_COORDINATES_03 = 0x3,
	VINTERACTION_STATE_COORDINATES_04 = 0x4,
	VINTERACTION_STATE_TrackingFromScript = 0x5,
} VehicleInteractionState;

typedef enum TargetType //: int32_t
{
	TARGET_TYPE_VEHICLE = 0x0,
	TARGET_TYPE_LOCATION = 0x1,
	TARGET_TYPE_NONE = 0x2,
	TARGET_TYPE_PEDESTRIAN = 0x3,
	TARGET_TYPE_PLAYER = 0x4,
} TargetType;

#pragma pack(push, 1)

typedef struct InteractionContext
{
	enum VehicleInteractionState state;
	int32_t poolIdx;
} InteractionContext;

typedef struct object_pos_struct
{
	uint16_t x;
	uint16_t y;
	uint16_t z;
	uint8_t type;
	uint8_t remap;
	uint16_t rotation;
	uint16_t pitch;
	uint16_t roll;
} object_pos_struct;

typedef struct Position2D
{
	int32_t world_x;
	int32_t world_y;
} Position2D;

typedef struct MapRect
{
	int32_t min_x;
	int32_t max_x;
	int32_t min_y;
	int32_t max_y;
	int32_t view_scale;
} MapRect;

typedef struct TileCoord3D
{
	uint8_t x;
	uint8_t y;
	uint8_t z;
} TileCoord3D;

typedef struct TileCoord
{
	int16_t id;
	TileCoord3D tile;
} TileCoord;

typedef struct LevelTrigger
{
	TileCoord coord;
	uint8_t is_active;
	uint8_t triggerMode;
	int8_t padding2;
	int16_t linkedSegmentId;
} LevelTrigger;

#pragma pack(pop)


#pragma pack(push, 1)

struct FixedPoint8
{
	uint8_t b1;
	uint8_t b2;
	uint8_t b3;
	uint8_t b4;
};

struct FixedPoint16
{
	int16_t first16;
	int16_t last16;
};

typedef union FixedUnion
{
	int32_t fpAsInt;
	struct FixedPoint16 fp16;
	struct FixedPoint8 fp8;
} FixedUnion;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct TrackingTargetContext
{
	int32_t world_pos_x;
	int32_t world_pos_y;
	int32_t world_pos_z_delta;
	int16_t turn_radius_limiter;
	int16_t skid_threshold;
	int16_t current_speed;
	int16_t rotation_heading;
} TrackingTargetContext;

typedef struct TargetTrackingContext
{
	TargetType targetType;
	int16_t associatedPoolId;
	int32_t forcedWorldX;
	int32_t forcedWorldY;
	int32_t forcedWorldZ;
	int32_t arrowIconStyle;
} TargetTrackingContext;

typedef struct Coords
{
	uint8_t x;
	uint8_t y;
} Coords;

typedef struct MglModeNode MglModeNode;
typedef struct MglModeNode
{
  int32_t modeId;
  int32_t screenWidth;
  int32_t screenHeight;
  int32_t bitsPerPixel;
  MglModeNode* pNextNode;
} MglModeNode;

#pragma pack(pop)

#ifdef __cplusplus
extern "C" {
#endif

// Declaration
// Retail reloads the tick for the countdown after comparing it (0042ED40/0042ED67).
extern volatile uint32_t g_EngineTickCounter;

extern int32_t g_GamePlayerCount;
extern int32_t g_LocalPlayerId;
extern int32_t g_ActiveNetworkPlayerCount;

extern int32_t g_MissionEndStatus;

extern int32_t g_RenderDynamicEntitiesFx;

extern int32_t g_IsDeveloperGameModeActive;
extern char g_Cheat_AllWeaponsActive;
extern char g_Cheat_NoPoliceActive;
extern char g_Cheat_InfiniteLivesActive;
extern char g_Cheat_AllItemsBundle;
extern char g_Cheat_InstantMaxPoints;

extern char g_Cheat_TenTimesScore;
extern int32_t g_TrafficDebugLoggingEnabled;
extern int32_t g_DebugOptionTogglePolice;

extern int32_t g_bIsAudioEnabled;

extern uint8_t* g_VisibleScreenBuffer;
extern uint16_t* g_FontRenderCurrentConvertedPalette;
extern uint8_t g_BytesPerPixel;
extern uint8_t* g_ActiveColorPalettePtr;
extern int32_t g_ScreenWidthPitch;

// todo: original game has 1700; sized for high-res offscreen interpolators
#define SCANLINE_TABLE_SIZE 5000
extern uint8_t* g_ScanlineBufferTable[SCANLINE_TABLE_SIZE];

extern int32_t g_RenderColorDepth;
extern int32_t g_MglStrideBytes;
extern int16_t g_ModelToCarInfoLookup[100];
extern int32_t g_CurrentBitDepth;
extern uint32_t g_CurrentFrameTick;
extern int32_t g_ControlKeyMappings[10];
extern uint32_t g_SystemLanguageID; // idb
extern char s_LanguageCharBuffer[2];

extern char G_FontRenderMask;
extern char g_IsFrameRateGovernorActive;
extern char g_szStringScratchpad[512];

/* Colour-shift globals. This declaration order sets MSVC 4.2's evaluation and
 * load order for the channel expressions in Graphics_PaletteConvertAndReload
 * (00426830) and SplashScreen_Load to match retail. */
extern int32_t g_Cache_SrcShift_Red;
extern int32_t g_Cache_SrcShift_Green;
extern int32_t g_SrcShift_Green;
extern int32_t g_Cache_DstShift_Red;
extern int32_t g_SrcShift_Red;
extern int32_t g_Cache_DstShift_Green;
extern int32_t g_DstShift_Green;
extern int32_t g_DstShift_Red;
extern int32_t g_SrcShift_Blue;
extern int32_t g_DstShift_Blue;
extern int32_t g_Cache_DstShift_Blue;
extern int32_t g_Cache_SrcShift_Blue;

extern int32_t g_bMultiplayerOrCmdMode;
extern int32_t g_MultiplayerSplitScreen;
extern int32_t g_LevelPursuitEngineEnabled;
extern int32_t g_HideHUDToggle;
extern int32_t g_RenderMapEnabled;
extern int32_t g_CinematicMovieMode;
extern int32_t g_RenderSpritesEnabled;
extern int32_t g_IsFrameTimesRunning;
extern int32_t g_bReplayPlaybackRequested;
extern int32_t g_IsDemoAttractModeActive;
extern int32_t g_TickGameObjectsEnabled;
extern int32_t g_DirectPlayEnabled;
extern int32_t g_Debug_Unused26; // weak
extern int32_t g_IsCameraFrozen;
extern int32_t g_bIsAudioMixerClockActive;
extern char g_IsScriptCacheDirty;
extern char g_ShowWantedDebugPoints;
extern char g_bShowVehicleDebugOverlay;
extern char g_RenderOverlayToggle;
extern char g_bDemoTimerOverride;
extern char g_IsDemoTimeLimitActive;

extern int32_t g_CheckForGameCD;

#ifdef __cplusplus
}
#endif

void SetDebugOptions(int32_t cinematicMovieMode, int32_t param_2, int32_t multiplayerSplitScreen, int32_t isAudioEnabled, int32_t param_5, int32_t enablePursuit, int32_t param_7, int32_t param_8, int32_t togglePolice, int32_t param_10, int32_t param_11, int32_t param_12, int32_t renderMapEnabled, int32_t multiplayerOrCmdMode, int32_t param_15, int32_t param_16, int32_t param_17, int32_t param_18, int32_t param_19, int32_t param_20, int32_t param_21, int32_t param_22, int32_t param_23, int32_t param_24, int32_t param_25, int32_t param_26, int32_t param_27, int32_t param_28, int32_t param_29, int32_t param_30, int32_t param_31, int32_t param_32, uint8_t param_33, uint8_t param_34, uint8_t param_35, uint8_t param_36, uint8_t param_37, uint8_t param_38, uint8_t param_39, uint8_t param_40, uint8_t param_41, uint8_t param_42, uint8_t param_43);

void Menu_UpdateAudioContext();
void Audio_StartLevelPlaySoundIfConditions();
void Audio_ResetAndInitialize();
void Audio_ShutdownSfx();
int32_t Game_RunActiveLevel();

#endif // GLOBALS_H
