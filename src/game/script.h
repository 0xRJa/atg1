#ifndef SCRIPT_H
#define SCRIPT_H

#include "compat_stdint.h"
#include "renderstate.h"

// 00472EFF-00472F23: five readable/writable slots; index 4 is not a count.
typedef enum ScriptObjectRegisterIndex //: int32_t
{
	SCRIPT_OBJ_REG_0 = 0x0,
	SCRIPT_OBJ_REG_1 = 0x1,
	SCRIPT_OBJ_REG_2 = 0x2,
	SCRIPT_OBJ_REG_3 = 0x3,
	SCRIPT_OBJ_REG_4 = 0x4,
} ScriptObjectRegisterIndex;

typedef enum ScriptObjectDeclType //: uint32_t
{
	SCRIPT_DECL_CAR = 0x0,
	SCRIPT_DECL_PED = 0x1,
	SCRIPT_DECL_OBJECT = 0x2,
	SCRIPT_DECL_PLAYER = 0x3,
	SCRIPT_DECL_DRIVER = 0x4,
	SCRIPT_DECL_PARKED = 0x5,
	SCRIPT_DECL_MODEL = 0x6,
	SCRIPT_DECL_TELEPHONE = 0x7,
	SCRIPT_DECL_TRIGGER = 0x8,
	SCRIPT_DECL_DOOR = 0x9,
	SCRIPT_DECL_TARGET = 0xA,
	SCRIPT_DECL_FUTURE = 0xB,
	SCRIPT_DECL_COUNTER = 0xC,
	SCRIPT_DECL_CRANE = 0xD,
	SCRIPT_DECL_CLOCK = 0xE,
	SCRIPT_DECL_DUMMY = 0xF,
	SCRIPT_DECL_SPRAY = 0x10,
	SCRIPT_DECL_BARRIER = 0x11,
	SCRIPT_DECL_ESCORT = 0x12,
	SCRIPT_DECL_CARBOMB = 0x13,
	SCRIPT_DECL_BOMBSHOP = 0x14,
	SCRIPT_DECL_ESCORTED = 0x15,
	SCRIPT_DECL_STOPPED = 0x16,
	SCRIPT_DECL_INIT = 0x17,
	SCRIPT_DECL_FUTUREPED = 0x18,
	SCRIPT_DECL_CARTRIGGER = 0x19,
	SCRIPT_DECL_FUTUREDROP = 0x1A,
	SCRIPT_DECL_HELLS = 0x1B,
	SCRIPT_DECL_DRIVER_PARK = 0x1C,
	SCRIPT_DECL_FUTURECAR = 0x1D,
	SCRIPT_DECL_ONETRIGGER = 0x1E,
	SCRIPT_DECL_MODEL_BARRIER = 0x1F,
	SCRIPT_DECL_MOVING_TRIG = 0x20,
	SCRIPT_DECL_SPECIFIC_BARR = 0x21,
	SCRIPT_DECL_MPHONES = 0x22,
	SCRIPT_DECL_MODEL_DOOR = 0x23,
	SCRIPT_DECL_GTA_DEMAND = 0x24,
	SCRIPT_DECL_MY_MODEL = 0x25,
	SCRIPT_DECL_BOMBSHOP_COST = 0x26,
	SCRIPT_DECL_PHONE_TOGG = 0x27,
	SCRIPT_DECL_SPECIFIC_DOOR = 0x28,
	SCRIPT_DECL_TARGET_SCORE = 0x29,
	SCRIPT_DECL_DUM_MISSION_TRIG = 0x2A,
	SCRIPT_DECL_CORRECT_MOD_TRIG = 0x2B,
	SCRIPT_DECL_CORRECT_CAR_TRIG = 0x2C,
	SCRIPT_DECL_CLOCK_START = 0x2D,
	SCRIPT_DECL_CLOCK_STOP = 0x2E,
	SCRIPT_DECL_MIDPOINT_MULTI = 0x2F,
	SCRIPT_DECL_MID_MULTI_SETUP = 0x30,
	SCRIPT_DECL_FINAL_MULTI = 0x31,
	SCRIPT_DECL_POWERUP = 0x32,
	SCRIPT_DECL_BLOCK_INFO = 0x33,
	SCRIPT_DECL_SPECIFIC_DOOR_BOMB = 0x34,
	SCRIPT_DECL_MOVING_TRIG_HIRED = 0x35,
	SCRIPT_DECL_SETUP_SPEED = 0x36,
	SCRIPT_DECL_CARBOMB_TRIG = 0x37,
	SCRIPT_DECL_DAMAGE_TRIG = 0x38,
	SCRIPT_DECL_GUN_TRIG = 0x39,
	SCRIPT_DECL_GUN_SCREEN_TRIG = 0x3A,
	SCRIPT_DECL_CARDESTROY_TRIG = 0x3B,
	SCRIPT_DECL_CARWAIT_TRIG = 0x3C,
	SCRIPT_DECL_PEDCAR_TRIG = 0x3D,
	SCRIPT_DECL_CANNON_START = 0x3E,
	SCRIPT_DECL_DUM_PED_BLOCK_TRIG = 0x3F,
	SCRIPT_DECL_PARKED_PIXELS = 0x40,
	SCRIPT_DECL_CHOPPER_ENDPOINT = 0x41,
	SCRIPT_DECL_MISSION_COUNTER = 0x42,
	SCRIPT_DECL_SECRET_MISSION_COUNTER = 0x43,
	SCRIPT_DECL_MISSION_TOTAL = 0x44,
	SCRIPT_DECL_CARSTUCK_TRIG = 0x45,
	SCRIPT_DECL_BASIC_BARRIER = 0x46,
	SCRIPT_DECL_ALT_DAMAGE_TRIG = 0x47,
	// Runtime registry markers, not additional parsed keywords.
	// 0047404C, 00472EDC and 0047A25E write 99, 100 and 101 respectively.
	SCRIPT_DECL_LIVE_PED = 0x63,
	SCRIPT_DECL_STORED_DATA = 0x64,
	SCRIPT_DECL_DESTROYED_OBJECT = 0x65,
} ScriptObjectDeclType;

typedef enum ScriptOpcode //: int16_t
{
	SCRIPT_CMD_LOCATE_STOPPED = 0x0,
	SCRIPT_CMD_DESTROY = 0x1,
	SCRIPT_CMD_ANSWER = 0x2,
	SCRIPT_CMD_STEAL = 0x3,
	SCRIPT_CMD_SURVIVE = 0x4,
	SCRIPT_CMD_HUNTON = 0x5,
	SCRIPT_CMD_HUNTOFF = 0x6,
	SCRIPT_CMD_DRIVEON = 0x7,
	SCRIPT_CMD_DUMMYON = 0x8,
	SCRIPT_CMD_SENDTO = 0x9,
	SCRIPT_CMD_END = 0xA,
	SCRIPT_CMD_MAKEOBJ = 0xB,
	SCRIPT_CMD_EXPLODE = 0xC,
	SCRIPT_CMD_OBTAIN = 0xD,
	SCRIPT_CMD_THROW = 0xE,
	SCRIPT_CMD_BRIEF = 0xF,
	SCRIPT_CMD_MPHONE = 0x10,
	SCRIPT_CMD_DONOWT = 0x11,
	SCRIPT_CMD_DISABLE = 0x12,
	SCRIPT_CMD_ENABLE = 0x13,
	SCRIPT_CMD_DECCOUNT = 0x14,
	SCRIPT_CMD_GOTO = 0x15,
	SCRIPT_CMD_CRANE = 0x16,
	SCRIPT_CMD_PARK = 0x17,
	SCRIPT_CMD_SETBOMB = 0x18,
	SCRIPT_CMD_ESCORT = 0x19,
	SCRIPT_CMD_ARROW = 0x1A,
	SCRIPT_CMD_LOCK_DOOR = 0x1B,
	SCRIPT_CMD_UNLOCK_DOOR = 0x1C,
	SCRIPT_CMD_EXPL_LAST = 0x1D,
	SCRIPT_CMD_DROP_ON = 0x1E,
	SCRIPT_CMD_PED_ON = 0x1F,
	SCRIPT_CMD_KILL_DROP = 0x20,
	SCRIPT_CMD_CAR_ON = 0x21,
	SCRIPT_CMD_ARMEDMESS = 0x22,
	SCRIPT_CMD_DISARMMESS = 0x23,
	SCRIPT_CMD_ARROW_OFF = 0x24,
	SCRIPT_CMD_P_BRIEF = 0x25,
	SCRIPT_CMD_PED_SENDTO = 0x26,
	SCRIPT_CMD_WAIT_FOR_PED = 0x27,
	SCRIPT_CMD_PED_BACK = 0x28,
	SCRIPT_CMD_SETUP_REPO = 0x29,
	SCRIPT_CMD_DO_REPO = 0x2A,
	SCRIPT_CMD_KILL_OBJ = 0x2B,
	SCRIPT_CMD_DO_GTA = 0x2C,
	SCRIPT_CMD_MISSION_END = 0x2D,
	SCRIPT_CMD_EXPLODE_CAR = 0x2E,
	SCRIPT_CMD_START_MODEL = 0x2F,
	SCRIPT_CMD_DO_MODEL = 0x30,
	SCRIPT_CMD_RETURN_CONTROL = 0x31,
	SCRIPT_CMD_KILL_CAR = 0x32,
	SCRIPT_CMD_ARROWPED = 0x33,
	SCRIPT_CMD_ARROWCAR = 0x34,
	SCRIPT_CMD_REMAP_PED = 0x35,
	SCRIPT_CMD_REMAP_CAR = 0x36,
	SCRIPT_CMD_ARE_BOTH_ONSCREEN = 0x37,
	SCRIPT_CMD_THROW_TO_POINT = 0x38,
	SCRIPT_CMD_GOTO_DROPOFF = 0x39,
	SCRIPT_CMD_MODEL_HUNT = 0x3A,
	SCRIPT_CMD_MODEL_FUTURE = 0x3B,
	SCRIPT_CMD_STARTUP = 0x3C,
	SCRIPT_CMD_CHECK_PEDBACK = 0x3D,
	SCRIPT_CMD_START_HIRED_ESC = 0x3E,
	SCRIPT_CMD_DUMMY_OFF = 0x3F,
	SCRIPT_CMD_POWERUP_ON = 0x40,
	SCRIPT_CMD_PLAIN_EXPL_BUILDING = 0x41,
	SCRIPT_CMD_CHANGE_BLOCK = 0x42,
	SCRIPT_CMD_CHANGE_TYPE = 0x43,
	SCRIPT_CMD_P_BRIEF_TIMED = 0x44,
	SCRIPT_CMD_CHANGE_PED_TYPE = 0x45,
	SCRIPT_CMD_DOOR_ON = 0x46,
	SCRIPT_CMD_DOOR_OFF = 0x47,
	SCRIPT_CMD_WRECK_CURR_TRAIN = 0x48,
	SCRIPT_CMD_OPEN_DOOR = 0x49,
	SCRIPT_CMD_CLOSE_DOOR = 0x4A,
	SCRIPT_CMD_PED_OUT_OF_CAR = 0x4B,
	SCRIPT_CMD_BANK_ROBBERY = 0x4C,
	SCRIPT_CMD_DELAY_CRIME = 0x4D,
	SCRIPT_CMD_GET_DRIVER_INFO = 0x4E,
	SCRIPT_CMD_KILL_PED = 0x4F,
	SCRIPT_CMD_BANK_ALARM_ON = 0x50,
	SCRIPT_CMD_BANK_ALARM_OFF = 0x51,
	SCRIPT_CMD_GARAGE_SEND = 0x52,
	SCRIPT_CMD_DUMMY_DRIVE_ON = 0x53,
	SCRIPT_CMD_PLAYER_ARE_BOTH_ONSCREEN = 0x54,
	SCRIPT_CMD_CHECK_CAR = 0x55,
	SCRIPT_CMD_WAIT_FOR_PLAYER = 0x56,
	SCRIPT_CMD_EXPL_PED = 0x57,
	SCRIPT_CMD_PARKED_ON = 0x58,
	SCRIPT_CMD_KICKSTART = 0x59,
	SCRIPT_CMD_IS_PED_IN_CAR = 0x5A,
	SCRIPT_CMD_CANCEL_BRIEFING = 0x5B,
	SCRIPT_CMD_FREEZE_TIMED = 0x5C,
	SCRIPT_CMD_FREEZE_ENTER = 0x5D,
	SCRIPT_CMD_UNFREEZE_ENTER = 0x5E,
	SCRIPT_CMD_EXPL_NO_FIRE = 0x5F,
	SCRIPT_CMD_KILL_PROCESS = 0x60,
	SCRIPT_CMD_NEXT_KICK = 0x61,
	SCRIPT_CMD_KILL_SIDE_PROC = 0x62,
	SCRIPT_CMD_SET_KILLTRIG = 0x63,
	SCRIPT_CMD_POWERUP_OFF = 0x64,
	SCRIPT_CMD_KILL_SPEC_PROC = 0x65,
	SCRIPT_CMD_SCORE_CHECK = 0x66,
	SCRIPT_CMD_FRENZY_SET = 0x67,
	SCRIPT_CMD_FRENZY_CHECK = 0x68,
	SCRIPT_CMD_IS_GOAL_DEAD = 0x69,
	SCRIPT_CMD_GENERAL_ONSCREEN = 0x6A,
	SCRIPT_CMD_GET_CAR_INFO = 0x6B,
	SCRIPT_CMD_START_CHOPPER = 0x6C,
	SCRIPT_CMD_LOCATE = 0x6D,
	SCRIPT_CMD_SPEECH_BRIEF = 0x6E,
	SCRIPT_CMD_MOBILE_BRIEF = 0x6F,
	SCRIPT_CMD_PIXEL_CAR_ON = 0x70,
	SCRIPT_CMD_SET_NO_COLLIDE = 0x71,
	SCRIPT_CMD_PED_WEAPON = 0x72,
	SCRIPT_CMD_FREEUP_CAR = 0x73,
	SCRIPT_CMD_MESSAGE_BRIEF = 0x74,
	SCRIPT_CMD_PARKED_PIXELS_ON = 0x75,
	SCRIPT_CMD_PED_POLICE = 0x76,
	SCRIPT_CMD_DROP_WANTED_LEVEL = 0x77,
	SCRIPT_CMD_IS_PED_ARRESTED = 0x78,
	SCRIPT_CMD_HELL_ON = 0x79,
	SCRIPT_CMD_DUMMY_7A = 0x7A,
	SCRIPT_CMD_DUMMY_7B = 0x7B,
	SCRIPT_CMD_SET_PED_SPEED = 0x7C,
	SCRIPT_CMD_IS_PLAYER_ON_TRAIN = 0x7D,
	SCRIPT_CMD_WRECK_A_TRAIN = 0x7E,
	SCRIPT_CMD_INCCOUNT = 0x7F,
	SCRIPT_CMD_COMPARE = 0x80,
	SCRIPT_CMD_RESET = 0x81,
	SCRIPT_CMD_KEEP_THIS_PROC = 0x82,
	SCRIPT_CMD_SET_COLLIDE = 0x83,
	SCRIPT_CMD_DEAD_ARRESTED = 0x84,
	SCRIPT_CMD_IS_POWERUP_DONE = 0x85,
	SCRIPT_CMD_STOP_FRENZY = 0x86,
	SCRIPT_CMD_FRENZY_BRIEF = 0x87,
	SCRIPT_CMD_ADD_A_LIFE = 0x88,
	SCRIPT_CMD_KF_BRIEF_TIMED = 0x89,
	SCRIPT_CMD_KF_CANCEL_BRIEFING = 0x8A,
	SCRIPT_CMD_KF_BRIEF_GENERAL = 0x8B,
	SCRIPT_CMD_KF_CANCEL_GENERAL = 0x8C,
	SCRIPT_CMD_KF_PROCESS = 0x8D,
	SCRIPT_CMD_RESET_KF = 0x8E,
	SCRIPT_CMD_WAIT_FOR_PLAYERS = 0x8F,
	SCRIPT_CMD_RED_ARROW = 0x90,
	SCRIPT_CMD_RESET_WITH_BRIEFS = 0x91,
	SCRIPT_CMD_RED_ARROW_OFF = 0x92,
	SCRIPT_CMD_IS_A_TRAIN_WRECKED = 0x93,
	SCRIPT_CMD_INC_HEADS = 0x94,
	SCRIPT_CMD_IS_PED_STUNNED = 0x95,
} ScriptOpcode;

#pragma pack(push, 1)

typedef struct ScriptConfigObjectProperties
{
	uint8_t isDynamic;
	uint8_t spriteRemapId;
	uint8_t entityHealth;
	uint8_t soundProfileId;
} ScriptConfigObjectProperties;

typedef union ScriptConfigObjectPropertiesUnion
{
	struct ScriptConfigObjectProperties properties;
	int32_t worldZ;
} ScriptConfigObjectPropertiesUnion;

typedef struct ScriptConfigObject
{
	int32_t worldX;
	int32_t worldY;
	int32_t worldZ;
	union ScriptConfigObjectPropertiesUnion config;
	uint8_t auxFlags;
} ScriptConfigObject;

typedef struct ScriptObjectEntry
{
	ScriptObjectDeclType scriptOpcode;
	int32_t objectType;
	int32_t firstParsedArg;
	struct ScriptConfigObject configObj;
} ScriptObjectEntry;

typedef struct MissionInstruction
{
	int16_t opcode;
	int32_t scriptVarId;
	int32_t param2;
	int32_t param3;
	int32_t param4;
	int32_t scoreAmount;
} MissionInstruction;

#pragma pack(pop)

extern int16_t g_CarBombEquipCost;

extern int32_t g_ScriptTrackerTargetNodeId;

extern ScriptObjectEntry g_ScriptObjectsRegistry[1400];
extern int16_t g_ScriptVariableToRegistryMap[65536];

extern int16_t g_CurrentScriptThreadId;
extern int16_t g_ScriptThreadPriority[32];
extern int16_t g_ScriptThreadInstructionPtrs[32];
extern int16_t g_ScriptThreadTimers[32];
extern int16_t g_CurrentScriptThreadTimer;
extern int32_t g_ScriptInstructionPtr;

extern int16_t g_ScriptThreadParentIdMap[32];
extern MissionInstruction g_MissionScriptTable[5000];
extern int32_t g_ScriptParentThreadId;

extern int32_t g_ActiveMissionVehicleCount;
extern int32_t g_ActiveMissionVehiclePool[150];

extern int16_t g_PlayerMissionStatus[32];
extern int16_t g_ScriptThreadInUseFlags[32];
extern int16_t g_ScriptThreadBoundTriggerIdx[32];
extern int16_t g_ScriptThreadExecState[32];
extern int16_t g_ScriptEntryPointTable[65536];

extern int32_t g_SpecialScriptVariableCount;

extern int32_t g_ParsedCoordX;
extern int32_t g_ParsedCoordY;
extern int32_t g_ParsedCoordZ;
extern int32_t g_ScriptParsedArgs[2];
extern int32_t g_ParsedScriptHeading; // idb

extern int32_t g_ScriptThreadFlags[32];
extern int32_t g_ScriptThreadHandles[32];

void Mission_LoadLevelScript();
void ScriptSystem_UpdateScheduler();
int16_t ScriptThread_Spawn(int16_t parentThreadId, int16_t triggerIdx, int32_t entryPointIdx);
void ScriptObject_StoreData(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx, int32_t value);
int32_t ScriptObject_RetrieveData(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx);
void ScriptCmd_BankAlarmOn();
void ScriptCmd_IsPowerupDone();
void ScriptSystem_ExecuteDeferredTrigger(int32_t command);

int32_t Game_SetupMissionEndText(char* outTextBuffer);

void Script_CleanupOffscreenObjects();

void Script_KFProcessVehicles();

void Script_KFResetVehicles();

void Script_SetThreadHandlerToScriptIndex(int32_t scriptIndex, int32_t scriptThreadId);

int32_t Mission_GetObjectiveTargetSingle();
int32_t Mission_GetPrimaryTargetTotal();
int32_t Mission_GetSecondaryTargetTotal();
int32_t Mission_GetPrimaryTargetCurrent();
int32_t Mission_GetSecondaryTargetCurrent();

void ScriptObject_DeregisterObjectType(int32_t scriptVariableId);

uint8_t Player_IsRCControlActive(int32_t playerId);

void ScriptCmd_Crane();

void Script_GetCommandTargetTransform(int32_t* outTileX, int32_t* outTileY, int16_t* outAngle);

void ScriptCmd_Park();

void ScriptCmd_PointArrow();

void ScriptCmd_PointRedArrow();

void ScriptCmd_DropItemOnTileCenter();

void ScriptEntity_ResolveLocation(int32_t scriptVarId, int32_t* outWorldX, int32_t* outWorldY, int32_t* outWorldZ, int32_t* outHeading);

int16_t Script_GetEntityHealth(int16_t scriptVariable);

void ScriptCmd_LocateStopped();

void ScriptCmd_Goto();

void ScriptCmd_Destroy();

void ScriptCmd_Answer();

void ScriptCmd_Brief();

void ScriptCmd_Steal();

void ScriptCmd_Survive();
void ScriptCmd_HuntOn();
void ScriptOpcode_CreateConvoyFollower();
void ScriptCmd_CreatePed();
void ScriptCmd_DeleteItem();
void ScriptCmd_CreateCar();
void ScriptCmd_DisplayPagerBrief();
void ScriptCmd_Ped_SendTo();

void ScriptCmd_CheckCharAtLocation();

void ScriptCmd_OrderCharacterEnterCarAsPassenger();

void ScriptCmd_IsPedPassenger();

void ScriptCmd_DoRepo();

void ScriptCmd_WaitForExportList();

void ScriptCmd_StartModel();

void ScriptCmd_UpdateModelTransformation();

void ScriptCmd_StopModel();

void ScriptCmd_KillCar();

void ScriptCmd_RemapPed();

void ScriptCmd_RemapCar();

void ScriptCmd_AreBothOnscreen();


void ScriptThread_ReapTerminatedThreads(int32_t excludeThreadId);

void Script_RemoveFromActiveVehicleCount(int32_t vehicleId);
void Script_UnregisterTrackedObject(int32_t objectHandle);
void Script_CleanupTrackedVehicles();
void Script_CleanupTrackedPeds();
void ScriptOpcode_FinalizeVehicleObjective();

void ScriptCmd_StartDriver();

void ScriptOpcode_CreateMissionVehicle();

int32_t ScriptCmd_SpawnObjectAtTile();

void ScriptCmd_AttachObjectToPed();

void ScriptCmd_Explode();

void ScriptCmd_AnswerMultiPayphone();

int32_t ScriptCmd_Enable();

void ScriptCmd_ProcessVehicleExit();

void ScriptCmd_BankRobbery();

int32_t ScriptCmd_DelayCrime();

void ScriptCmd_GetDriverInfo();

void ScriptCmd_FrenzyBrief();

void ScriptCmd_KillPed();

void ScriptCmd_ExplodeObjectTowardLocation();

void ScriptCmd_GoToDropoff();

void ScriptThread_Deactivate(int32_t threadId);

void ScriptThread_Terminate(int32_t threadIdx);

int32_t ScriptEngine_ProcessBranchInstructionParam2(MissionInstruction* pInstruction, int32_t currentPC);

int32_t ScriptEngine_ProcessBranchInstructionParam3(MissionInstruction* pInstruction, int32_t currentPC);

void ScriptCmd_AwardScoreToRootPlayer(MissionInstruction* pInstruction);

void ScriptCmd_ModelHunt();

void ScriptCmd_TrySpawnVehicle();

void ScriptCmd_StartHiredEscort();

void ScriptCmd_DummyOff();

void ScriptCmd_SpawnMapObject();
void ScriptCmd_PlainExplodeBuilding();
void ScriptCmd_ChangeBlock();
void ScriptCmd_ChangeBlockType();
void ScriptCmd_ChangePedType();
void ScriptCmd_OpenDoor();

void ScriptCmd_CloseDoor();

void Game_MissionScriptDispatcher();

#endif

