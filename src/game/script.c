#include "script.h"
#include "system.h"
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#include "campaign_script.h"
#include "settings.h"
#endif
#include "vehicle.h"
#include "ped.h"
#include "triggers.h"
#include "pathing.h"
#include "prop.h"
#include "player.h"
#include "alarms.h"
#include "scriptobj.h"
#include "hunt.h"
#include "hud.h"
#include "radio.h"
#include "scriptparse.h"
#include "scriptai.h"
#include "game.h"
#include "pickup.h"
#include "angels.h"
#include "netplayer.h"
#include "gmath.h"
#include "asmutil.h"
#include "sound.h"
#include <string.h>
#include "language.h"

int g_TrackedScriptPedsCount;

char s_Text_BombArmed[8] = "bomb_on";

char s_Key_m22incomplete[14] = "m22incomplete";
char s_Key_m22cannon[10] = "m22cannon";
char s_Key_m22score[9] = "m22score";
char s_Key_m22timeover[12] = "m22timeover";
char s_Key_m22timeout[11] = "m22timeout";
char s_Key_m22arrest[10] = "m22arrest";
char s_Key_m22dead[8] = "m22dead";
char s_Key_m22failed[10] = "m22failed";
char s_Key_m22success[11] = "m22success";
char s_Key_m22demo[8] = "m22demo";

char s_Key_CraneExcellent[16] = "crane-excellent";
char s_Key_DuplicateModels[17] = "duplicate_models";
char s_Key_DuplicateModel[16] = "duplicate_model";
char s_Key_9000[5] = "9000";
char s_Key_9001[5] = "9001";
char s_Key_CraneWreck[12] = "crane_wreck";
char s_Key_Crane4[7] = "crane4";
char s_Key_Crane3[7] = "crane3";
char s_Key_Crane2[7] = "crane2";
char s_Key_Crane1[7] = "crane1";
char s_Key_Crane5[7] = "crane5";
char s_Key_Crane0[7] = "crane0";
char s_Key_CraneNoBomb[13] = "crane_nobomb";
char s_Key_CraneLong[11] = "crane_long";
char s_Key_CraneNopolice[15] = "crane_nopolice";

char* g_CraneVehicleTokens[4] =
{
  "cranecar0",
  "cranecar1",
  "cranecar2",
  "cranecar3"
};

char* g_ScriptTokenKeywordsTable[73] =
{
  "CAR",
  "PED",
  "OBJECT",
  "PLAYER",
  "DRIVER",
  "PARKED",
  "MODEL",
  "TELEPHONE",
  "TRIGGER",
  "DOOR",
  "TARGET",
  "FUTURE",
  "COUNTER",
  "CRANE",
  "CLOCK",
  "DUMMY",
  "SPRAY",
  "BARRIER",
  "ESCORT",
  "CARBOMB",
  "BOMBSHOP",
  "ESCORTED",
  "STOPPED",
  "INIT",
  "FUTUREPED",
  "CARTRIGGER",
  "FUTUREDROP",
  "HELLS",
  "DRIVER_PARK",
  "FUTURECAR",
  "ONETRIGGER",
  "MODEL_BARRIER",
  "MOVING_TRIG",
  "SPECIFIC_BARR",
  "MPHONES",
  "MODEL_DOOR",
  "GTA_DEMAND",
  "MY_MODEL",
  "BOMBSHOP_COST",
  "PHONE_TOGG",
  "SPECIFIC_DOOR",
  "TARGET_SCORE",
  "DUM_MISSION_TRIG",
  "CORRECT_MOD_TRIG",
  "CORRECT_CAR_TRIG",
  "CLOCK_START",
  "CLOCK_STOP",
  "MIDPOINT_MULTI",
  "MID_MULTI_SETUP",
  "FINAL_MULTI",
  "POWERUP",
  "BLOCK_INFO",
  "SPECIFIC_DOOR_BOMB",
  "MOVING_TRIG_HIRED",
  "SETUP_SPEED",
  "CARBOMB_TRIG",
  "DAMAGE_TRIG",
  "GUN_TRIG",
  "GUN_SCREEN_TRIG",
  "CARDESTROY_TRIG",
  "CARWAIT_TRIG",
  "PEDCAR_TRIG",
  "CANNON_START",
  "DUM_PED_BLOCK_TRIG",
  "PARKED_PIXELS",
  "CHOPPER_ENDPOINT",
  "MISSION_COUNTER",
  "SECRET_MISSION_COUNTER",
  "MISSION_TOTAL",
  "CARSTUCK_TRIG",
  "BASIC_BARRIER",
  "ALT_DAMAGE_TRIG",
  NULL
};
char* g_ScriptCommandKeywords[151] =
{
  "LOCATE_STOPPED",
  "DESTROY",
  "ANSWER",
  "STEAL",
  "SURVIVE",
  "HUNTON",
  "HUNTOFF",
  "DRIVEON",
  "DUMMYON",
  "SENDTO",
  "END",
  "MAKEOBJ",
  "EXPLODE",
  "OBTAIN",
  "THROW",
  "BRIEF",
  "MPHONE",
  "DONOWT",
  "DISABLE",
  "ENABLE",
  "DECCOUNT",
  "GOTO",
  "CRANE",
  "PARK",
  "SETBOMB",
  "ESCORT",
  "ARROW",
  "LOCK_DOOR",
  "UNLOCK_DOOR",
  "EXPL_LAST",
  "DROP_ON",
  "PED_ON",
  "KILL_DROP",
  "CAR_ON",
  "ARMEDMESS",
  "DISARMMESS",
  "ARROW_OFF",
  "P_BRIEF",
  "PED_SENDTO",
  "WAIT_FOR_PED",
  "PED_BACK",
  "SETUP_REPO",
  "DO_REPO",
  "KILL_OBJ",
  "DO_GTA",
  "MISSION_END",
  "EXPLODE_CAR",
  "START_MODEL",
  "DO_MODEL",
  "RETURN_CONTROL",
  "KILL_CAR",
  "ARROWPED",
  "ARROWCAR",
  "REMAP_PED",
  "REMAP_CAR",
  "ARE_BOTH_ONSCREEN",
  "THROW_TO_POINT",
  "GOTO_DROPOFF",
  "MODEL_HUNT",
  "MODEL_FUTURE",
  "STARTUP",
  "CHECK_PEDBACK",
  "START_HIRED_ESC",
  "DUMMY_OFF",
  "POWERUP_ON",
  "PLAIN_EXPL_BUILDING",
  "CHANGE_BLOCK",
  "CHANGE_TYPE",
  "P_BRIEF_TIMED",
  "CHANGE_PED_TYPE",
  "DOOR_ON",
  "DOOR_OFF",
  "WRECK_CURR_TRAIN",
  "OPEN_DOOR",
  "CLOSE_DOOR",
  "PED_OUT_OF_CAR",
  "BANK_ROBBERY",
  "DELAY_CRIME",
  "GET_DRIVER_INFO",
  "KILL_PED",
  "BANK_ALARM_ON",
  "BANK_ALARM_OFF",
  "GARAGE_SEND",
  "DUMMY_DRIVE_ON",
  "PLAYER_ARE_BOTH_ONSCREEN",
  "CHECK_CAR",
  "WAIT_FOR_PLAYER",
  "EXPL_PED",
  "PARKED_ON",
  "KICKSTART",
  "IS_PED_IN_CAR",
  "CANCEL_BRIEFING",
  "FREEZE_TIMED",
  "FREEZE_ENTER",
  "UNFREEZE_ENTER",
  "EXPL_NO_FIRE",
  "KILL_PROCESS",
  "NEXT_KICK",
  "KILL_SIDE_PROC",
  "SET_KILLTRIG",
  "POWERUP_OFF",
  "KILL_SPEC_PROC",
  "SCORE_CHECK",
  "FRENZY_SET",
  "FRENZY_CHECK",
  "IS_GOAL_DEAD",
  "GENERAL_ONSCREEN",
  "GET_CAR_INFO",
  "START_CHOPPER",
  "LOCATE",
  "SPEECH_BRIEF",
  "MOBILE_BRIEF",
  "PIXEL_CAR_ON",
  "SET_NO_COLLIDE",
  "PED_WEAPON",
  "FREEUP_CAR",
  "MESSAGE_BRIEF",
  "PARKED_PIXELS_ON",
  "PED_POLICE",
  "DROP_WANTED_LEVEL",
  "IS_PED_ARRESTED",
  "HELL_ON",
  "XXXX",
  "XXXX",
  "SET_PED_SPEED",
  "IS_PLAYER_ON_TRAIN",
  "WRECK_A_TRAIN",
  "INCCOUNT",
  "COMPARE",
  "RESET",
  "KEEP_THIS_PROC",
  "SET_COLLIDE",
  "DEAD_ARRESTED",
  "IS_POWERUP_DONE",
  "STOP_FRENZY",
  "FRENZY_BRIEF",
  "ADD_A_LIFE",
  "KF_BRIEF_TIMED",
  "KF_CANCEL_BRIEFING",
  "KF_BRIEF_GENERAL",
  "KF_CANCEL_GENERAL",
  "KF_PROCESS",
  "RESET_KF",
  "WAIT_FOR_PLAYERS",
  "RED_ARROW",
  "RESET_WITH_BRIEFS",
  "RED_ARROW_OFF",
  "IS_A_TRAIN_WRECKED",
  "INC_HEADS",
  "IS_PED_STUNNED",
  NULL
};

int g_ScriptTrackerTargetNodeId;

ScriptObjectEntry g_ScriptObjectsRegistry[1400];
int16_t g_ScriptVariableToRegistryMap[65536];

int16_t g_CurrentScriptThreadId;
int16_t g_ScriptThreadPriority[32];
int16_t g_ScriptThreadInstructionPtrs[32];
int16_t g_ScriptThreadTimers[32];
int16_t g_CurrentScriptThreadTimer;
int g_ScriptInstructionPtr;

int16_t g_ScriptThreadParentIdMap[32];
MissionInstruction g_MissionScriptTable[5000];
int g_ScriptParentThreadId;

int g_ActiveMissionVehicleCount;
int g_ActiveMissionVehiclePool[150];

int16_t g_PlayerMissionStatus[32];
int16_t g_ScriptThreadInUseFlags[32];
int16_t g_ScriptThreadBoundTriggerIdx[32];
int16_t g_ScriptThreadExecState[32];
int16_t g_ScriptEntryPointTable[65536];

int g_SpecialScriptVariableCount;

int g_ParsedCoordX;
int g_ParsedCoordY;
int g_ParsedCoordZ;
/* IDA labels the two dwords at 007169B8 separately; retail re-reads each
   element straight after storing it, as MSVC 4.2 does only for arrays. */
int32_t g_ScriptParsedArgs[2];
int g_ParsedScriptHeading; // idb

int g_ScriptThreadFlags[32];
int g_ScriptThreadHandles[32];

int g_PlayerParkedVehicleTable[4];
int16_t g_CarBombEquipCost;
int16_t g_PlayerRespawnDelayTimers[4];
int g_ScriptCompilerOrientation;
int g_LevelTotalPhoneCount;
int g_ScriptWorkingMemory[90000];
int g_ScriptLoopCount;
int g_TrackedScriptStaticObjectsList[150];
int g_ScriptInstructionCacheMap[32];
int g_TrackedScriptStaticObjectsCount;
int g_TotalScriptObjectCount; // idb
int16_t g_UnknownLoadLevel1;
int g_PrimaryObjectiveScriptObjectIdx;
int g_SecondaryObjectiveTargetTotal;
int g_TrackedScriptPedsList[150];
int16_t g_ScriptCutsceneLockFlag;
int g_PrimaryObjectiveMissionTotal;
int g_ScriptCompilerAnimSpeed; // idb
int g_ScriptTransformCommandParamX;
int g_ScriptTransformCommandParamY;
int g_ScriptBaseVariableId;
int g_LevelAmbientPoliceEnabled;
int g_ScriptWorkingMemoryCount;

int g_SecondaryObjectiveScriptObjectIdx;

uint8_t g_PlayerRCControlActiveMap[4];
int g_PrimaryObjectiveTargetTotal;
int16_t g_ScriptTransformCommandParamAngle;
int16_t g_IsScriptFailureTriggered;
int g_ObjectiveSingleTargetValue;

//----- (00472E20) --------------------------------------------------------
int16_t ScriptThread_Spawn(int16_t parentThreadId, int16_t triggerIdx, int32_t entryPointIdx)
{
    int32_t i;

    /* Mark associated script trigger as busy if valid */
    if (triggerIdx > -1)
    {
        ScriptTrigger_SetStateBusy(triggerIdx);
    }

    /* Search for a free thread slot (slots 0-3 are reserved for core system threads) */
    for (i = 4; i < 32; ++i)
    {
        if (!g_ScriptThreadInUseFlags[i])
        {
            break;
        }
    }

    /* No free thread slots available */
    if (i == 32)
    {
        return -1;
    }

    /* Initialize spawned script thread state */
    g_ScriptThreadBoundTriggerIdx[i] = triggerIdx;
    g_ScriptThreadInstructionPtrs[i] = g_ScriptEntryPointTable[entryPointIdx];
    g_ScriptThreadExecState[i] = 1;
    g_ScriptThreadInUseFlags[i] = 1;
    g_ScriptThreadPriority[i] = g_ScriptThreadPriority[parentThreadId];
    g_ScriptThreadParentIdMap[i] = parentThreadId;

    return (int16_t)i;
}

//----- (00472EC0) --------------------------------------------------------
void ScriptObject_StoreData(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx, int32_t value)
{
    ScriptObjectEntry* v3; // ecx

    v3 = &g_ScriptObjectsRegistry[objectIdx];
    v3->scriptOpcode = SCRIPT_DECL_STORED_DATA;
    switch (registerIdx)
    {
    case SCRIPT_OBJ_REG_0:
        v3->configObj.worldY = value;
        break;
    case SCRIPT_OBJ_REG_1:
        v3->configObj.worldZ = value;
        break;
    case SCRIPT_OBJ_REG_2:
        v3->configObj.config.worldZ = value;
        break;
    case SCRIPT_OBJ_REG_3:
        v3->objectType = value;
        break;
    case SCRIPT_OBJ_REG_4:
        v3->firstParsedArg = value;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_LOCATION_IN_STORE_DATA, 427, registerIdx);
    }
}

//----- (00472F40) --------------------------------------------------------
int32_t ScriptObject_RetrieveData(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx)
{
    ScriptObjectEntry* v2; // ecx
    int32_t result = 0; // eax

    v2 = &g_ScriptObjectsRegistry[objectIdx];
    switch (registerIdx)
    {
    case SCRIPT_OBJ_REG_0:
        result = v2->configObj.worldY;
        break;
    case SCRIPT_OBJ_REG_1:
        result = v2->configObj.worldZ;
        break;
    case SCRIPT_OBJ_REG_2:
        result = v2->configObj.config.worldZ;
        break;
    case SCRIPT_OBJ_REG_3:
        result = v2->objectType;
        break;
    case SCRIPT_OBJ_REG_4:
        result = v2->firstParsedArg;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_LOCATION_IN_RETRIEVE_DATA, 428, registerIdx);
    }
    return result;
}

//----- (00472FC0) --------------------------------------------------------
void ScriptThread_ReapTerminatedThreads(int32_t excludeThreadId)
{
    int32_t i;

    for (i = 3; i < 32; i++)
    {
        if (i != excludeThreadId && g_ScriptThreadInUseFlags[i] && g_ScriptThreadFlags[i] == 2)
        {
            if (g_ScriptThreadBoundTriggerIdx[i] != -1)
                ScriptTrigger_ResetSlotOpcode(g_ScriptThreadBoundTriggerIdx[i]);
            g_ScriptThreadInUseFlags[i] = 0;
            g_ScriptThreadFlags[i] = 0;
            g_ScriptThreadHandles[i] = -1;
            g_ScriptThreadInstructionPtrs[i] = 0;
            g_ScriptThreadTimers[i] = 0;
            g_ScriptThreadBoundTriggerIdx[i] = 0;
        }
    }
}

//----- (00473050) --------------------------------------------------------
void Script_RemoveFromActiveVehicleCount(int32_t vehicleId)
{
    int32_t vehicleIndex;
    int32_t vehicleCount;

    vehicleIndex = 0;
    vehicleCount = g_ActiveMissionVehicleCount;
    if (vehicleCount > 0)
    {
        while (g_ActiveMissionVehiclePool[vehicleIndex] != vehicleId)
        {
            if (++vehicleIndex >= vehicleCount)
                return;
        }
        g_ActiveMissionVehiclePool[vehicleIndex] = -1;
    }
}

static __inline void Script_CompactTrackedObjectEntriesInline(int32_t index, int32_t count)
{
    g_TrackedScriptStaticObjectsList[index] = -1;
    for (; index < count; ++index)
        g_TrackedScriptStaticObjectsList[index] = g_TrackedScriptStaticObjectsList[index + 1];
    g_TrackedScriptStaticObjectsList[index] = -1;
    g_TrackedScriptStaticObjectsCount = count - 1;
}

//----- (00473090) --------------------------------------------------------
void Script_UnregisterTrackedObject(int32_t objectHandle)
{
    int32_t index = 0;
    int32_t count = g_TrackedScriptStaticObjectsCount;

    if (count > 0)
    {
        do
        {
            if (g_TrackedScriptStaticObjectsList[index] == objectHandle)
                break;
            if (++index >= count)
                return;
        } while (1);
        Script_CompactTrackedObjectEntriesInline(index, count);
    }
}

//----- (00473100) --------------------------------------------------------
void Script_CleanupTrackedVehicles()
{
    bool allRemoved;
    int32_t i;
    int32_t j;
    VehicleEntityMaster* vehicle;
    int32_t* pool;

    allRemoved = true;
    for (i = 0; i < g_ActiveMissionVehicleCount; i++)
    {
        if (g_ActiveMissionVehiclePool[i] > -1)
        {
            vehicle = Vehicle_GetFromId(g_ActiveMissionVehiclePool[i]);
            if (!Vehicle_IsWithinAnyPlayerView(vehicle))
            {
                if ((vehicle->car_vtype == V_MOTORCYCLE || Vehicle_GetIsConvertible(vehicle->vehicle_id) == 1)
                    && vehicle->currentDriverEntityHandle > -1)
                    Ped_TryDespawnScriptPed(vehicle->currentDriverEntityHandle);
                if (Vehicle_TryDespawnScriptVehicle(g_ActiveMissionVehiclePool[i]))
                    g_ActiveMissionVehiclePool[i] = -1;
                else
                    allRemoved = false;
            }
            else
            {
                allRemoved = false;
            }
        }
    }
    if (!allRemoved)
    {
        pool = g_ActiveMissionVehiclePool;
        j = 0;
        for (i = 1; i != g_ActiveMissionVehicleCount; i++)
        {
            if (pool[i] != -1)
            {
                while (pool[j] != -1)
                    j++;
                pool[j] = pool[i];
                pool[i] = -1;
            }
        }
        g_ActiveMissionVehicleCount = j + 1;
    }
    else
    {
        g_ActiveMissionVehicleCount = 0;
    }
}

//----- (00473200) --------------------------------------------------------
void Script_CleanupTrackedPeds()
{
    int32_t* v1; // esi
    int32_t v0; // edi
    PedEntityStruct* v2; // ebp

    v0 = 0;
    if (g_TrackedScriptPedsCount > 0)
    {
        v1 = g_TrackedScriptPedsList;
        do
        {
            if (*v1 > -1)
            {
                v2 = Pedestrian_GetFromId(*v1);
                v2->isImmuneToCulling = 0;
                if (!Entity_CheckCameraVisibility(v2))
                {
                    Ped_TryDespawnScriptPed(*v1);
                }
                else
                {
                    v2->spriteRemap = 25;
                    v2->ai_role = PED_AI_ROLE_FLEEING;
                    v2->sourceX = v2->physics.worldX;
                    v2->sourceY = v2->physics.worldY;
                    v2->combatState = COMBAT_STATE_NONE;
                    v2->driverActionMode = ACTION_MODE_NORMAL;
                    v2->isImmuneToCulling = 0;
                }
                *v1 = -1;
            }
            ++v1;
            ++v0;
        } while (g_TrackedScriptPedsCount > v0);
    }
    g_TrackedScriptPedsCount = 0;
}

//----- (004732B0) --------------------------------------------------------
void Script_CleanupOffscreenObjects()
{
    bool allRemoved;
    int32_t i;
    int32_t count;
    int32_t* entry;
    GlobalObjectEntry* object;
    int16_t onScreen;
    int32_t from;
    int32_t to;
    int32_t objectId;
    int32_t* source;

    allRemoved = true;
    i = 0;
    count = g_TrackedScriptStaticObjectsCount;
    if (g_TrackedScriptStaticObjectsCount > 0)
    {
        entry = g_TrackedScriptStaticObjectsList;
        do
        {
            if (*entry > -1)
            {
                object = Game_GetGlobalObjectById(*entry);
                onScreen = GlobalObject_IsStrictlyOnScreen(object);
                count = g_TrackedScriptStaticObjectsCount;
                if (!onScreen)
                {
                    GlobalObject_TryDestroyInstance(*entry);
                    count = g_TrackedScriptStaticObjectsCount;
                    *entry = -1;
                }
                else
                {
                    allRemoved = false;
                }
            }
            ++entry;
            ++i;
        } while (count > i);
    }
    if (!allRemoved)
    {
        to = 0;
        from = 1;
        if (count != from)
        {
            do
            {
                source = &g_TrackedScriptStaticObjectsList[from];
                objectId = *source;
                if (objectId != -1)
                {
                    while (g_TrackedScriptStaticObjectsList[to] != -1)
                        ++to;
                    g_TrackedScriptStaticObjectsList[to] = objectId;
                    *source = -1;
                }
            } while (++from != count);
        }
        g_TrackedScriptStaticObjectsCount = to + 1;
    }
    else
    {
        g_TrackedScriptStaticObjectsCount = 0;
    }
}

//----- (00473380) --------------------------------------------------------
void Script_KFProcessVehicles()
{
    int32_t v0; // esi
    int32_t* v1; // edi
    int32_t v2; // eax
    ScriptObjectDeclType scriptOpcode; // edx
    ScriptObjectEntry* v4; // eax
    int32_t objectType; // eax
    VehicleEntityMaster* v6; // eax

    v0 = 0;
    if (g_ScriptWorkingMemoryCount > 0)
    {
        v1 = g_ScriptWorkingMemory;
        do
        {
            v2 = *v1;
            if (*v1 > -1)
            {
                scriptOpcode = g_ScriptObjectsRegistry[v2].scriptOpcode;
                v4 = &g_ScriptObjectsRegistry[v2];
                if (scriptOpcode == SCRIPT_DECL_CAR)
                {
                    objectType = v4->objectType;          // TODO: objectType?
                    if (objectType > -1)
                    {
                        v6 = Vehicle_GetFromId(objectType);
                        if (v6->scriptObjectType > -1)
                            Vehicle_SetDoorsLocked(v6->vehicle_id);
                    }
                }
            }
            ++v1;
            ++v0;
        } while (g_ScriptWorkingMemoryCount > v0);
    }
}

//----- (004733F0) --------------------------------------------------------
void Script_KFResetVehicles()
{
    int32_t vehicleHandle;
    int32_t registryIndex;
    int32_t trackedIndex;
    VehicleEntityMaster* vehicle;
    ScriptObjectEntry* entry;
    ScriptObjectDeclType scriptOpcode;

    trackedIndex = 0;
    if (g_ScriptWorkingMemoryCount > 0)
    {
        do
        {
            registryIndex = g_ScriptWorkingMemory[trackedIndex];
            if (registryIndex > -1)
            {
                scriptOpcode = g_ScriptObjectsRegistry[registryIndex].scriptOpcode;
                entry = &g_ScriptObjectsRegistry[registryIndex];
                if (scriptOpcode == SCRIPT_DECL_CAR)
                {
                    vehicleHandle = entry->objectType;
                    if (vehicleHandle > -1)
                    {
                        vehicle = Vehicle_GetFromId(vehicleHandle);
                        if (vehicle->scriptObjectType > -1)
                            Vehicle_SetDoorsUnlocked(vehicle->vehicle_id);
                    }
                }
            }
            ++trackedIndex;
        } while (g_ScriptWorkingMemoryCount > trackedIndex);
    }
}

//----- (00473460) --------------------------------------------------------
void Script_SetThreadHandlerToScriptIndex(int scriptIndex, int scriptThreadId)
{
    g_ScriptThreadHandles[scriptThreadId] = scriptIndex;
}

//----- (00473470) --------------------------------------------------------
int Mission_GetObjectiveTargetSingle()
{
    return g_ObjectiveSingleTargetValue;
}

//----- (00473480) --------------------------------------------------------
int Mission_GetPrimaryTargetTotal()
{
    return g_PrimaryObjectiveTargetTotal == -1 ? 0 : g_PrimaryObjectiveTargetTotal;
}

//----- (004734A0) --------------------------------------------------------
int Mission_GetSecondaryTargetTotal()
{
    return g_SecondaryObjectiveTargetTotal == -1 ? 0 : g_SecondaryObjectiveTargetTotal;
}

//----- (004734C0) --------------------------------------------------------
int Mission_GetPrimaryTargetCurrent()
{
    if (g_PrimaryObjectiveScriptObjectIdx == -1)
        return 0;
    else
        return g_ScriptObjectsRegistry[g_PrimaryObjectiveScriptObjectIdx].firstParsedArg
        - g_ScriptObjectsRegistry[g_PrimaryObjectiveScriptObjectIdx].objectType;
}

//----- (004734F0) --------------------------------------------------------
int Mission_GetSecondaryTargetCurrent()
{
    if (g_SecondaryObjectiveScriptObjectIdx == -1)
        return 0;
    else
        return g_ScriptObjectsRegistry[g_SecondaryObjectiveScriptObjectIdx].firstParsedArg
        - g_ScriptObjectsRegistry[g_SecondaryObjectiveScriptObjectIdx].objectType;
}

//----- (00473520) --------------------------------------------------------
void ScriptObject_DeregisterObjectType(int scriptVariableId)
{
    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVariableId]].objectType = -1;
}

//----- (00473540) --------------------------------------------------------
uint8_t Player_IsRCControlActive(int playerId)
{
    return g_PlayerRCControlActiveMap[playerId];
}

//----- (00473550) --------------------------------------------------------
void Script_SpawnMissionVehicle(int32_t registryIndex, int32_t scriptObjectType)
{
    VehicleEntityMaster* vehicle;
    int16_t vehicleId;
    int32_t driverId;
    PedEntityStruct* driver;

    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        -1,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed);
    g_ScriptObjectsRegistry[registryIndex].objectType = Vehicle_SpawnAmbientOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed,
        0);
    Vehicle_SpecialAssignAndLayerDriver(g_ScriptObjectsRegistry[registryIndex].objectType);
    if (g_ScriptObjectsRegistry[registryIndex].objectType > -1)
    {
        vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIndex].objectType);
        vehicle->scriptObjectType = scriptObjectType;
        vehicle->entity_type = 0;
        vehicleId = vehicle->vehicle_id;
        driverId = vehicle->currentDriverEntityHandle;
        driver = Pedestrian_GetFromId(driverId);
        driver->likelyFactionId = 0;
        driver->ai_role = PED_AI_ROLE_DRIVER;
        driver->spriteRemap = 25;
        driver->targetVehicleHandle = vehicleId;
        driver->equipped_weapon_type = 0;
        driver->healthPercent = 100;
        if (!g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags)
            g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
    }
}

//----- (00473660) --------------------------------------------------------
void Script_ParseCreatePedCommand(int registryIndex, void* contextPointer)
{
    int32_t* objectType;
    int32_t owner;

    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
    if (g_ScriptCompilerOrientation >= 21 && g_ScriptCompilerOrientation <= 46 || g_ScriptCompilerOrientation == 13)
    {
        g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
        g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
        if (g_ScriptParsedArgs[1] >= 0)
            g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
        switch (g_ScriptCompilerOrientation)
        {
        case 13:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnSpecializedPed(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            break;
        case 21:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 21);
            break;
        case 22:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 22);
            break;
        case 23:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 23);
            break;
        case 24:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 24);
            break;
        case 25:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 25);
            break;
        case 26:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 26);
            break;
        case 41:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 41);
            break;
        case 42:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 42);
            break;
        case 43:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 43);
            break;
        case 44:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 44);
            break;
        case 45:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 45);
            break;
        case 46:
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnGangMember(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 46);
            break;
        }
        Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
    }
    else
    {
        switch (g_ScriptCompilerOrientation)
        {
        case 0:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnBasicStationary(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 1:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            if (g_ScriptParsedArgs[1] >= 0)
                g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnArmedGuard(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
            break;
        case 2:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            owner = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnVehiclePassengerEntry(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, owner);
            /* Retail overwrites the new ped id with the heading before applying the remap. */
            g_ScriptObjectsRegistry[registryIndex].objectType = g_ScriptCompilerAnimSpeed;
            Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
            break;
        case 3:
            sys_FatalEngineError(ERR_HAMILTONS_NO_LONGER_EXIST, 196, contextPointer);
            break;
        case 4:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnWalkingPed(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 5:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            if (g_ScriptParsedArgs[1] >= 0)
                g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnUnarmedFollower(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
            break;
        case 6:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnAggressiveNpc(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 7:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            if (g_ScriptParsedArgs[1] >= 0)
                g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnEscortVIP(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
            break;
        case 8:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            if (g_ScriptParsedArgs[1] >= 0)
                g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnArmedCompanion(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 9:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnStationaryNPC(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 10:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnFastWanderingPed(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 11:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            if (g_ScriptParsedArgs[1] >= 0)
                g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnArmedSpecialCompanion(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1]);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        case 12:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            g_ScriptParsedArgs[1] = Mission_TextParseIntegerToken();
            owner = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[1]]].objectType;
            g_ScriptObjectsRegistry[registryIndex].objectType = Ped_SpawnArmedStationarySentry(
                g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed, owner);
            Ped_SetRemapAndPalette(g_ScriptObjectsRegistry[registryIndex].objectType, g_ScriptParsedArgs[0]);
            break;
        case 14:
            objectType = &g_ScriptObjectsRegistry[registryIndex].objectType;
            *objectType = Ped_SpawnBasicStationary(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerAnimSpeed);
            Ped_SetRemapAndPalette(*objectType, Mission_TextParseIntegerToken());
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_PED_TYPE_IN_CREATE_PED, 196, g_ScriptCompilerOrientation);
            break;
        }
    }
    g_ScriptObjectsRegistry[registryIndex].scriptOpcode = SCRIPT_DECL_LIVE_PED;
    g_ScriptObjectsRegistry[registryIndex].configObj.worldY = g_ParsedCoordX;
    g_ScriptObjectsRegistry[registryIndex].configObj.worldZ = g_ParsedCoordY;
    g_ScriptObjectsRegistry[registryIndex].configObj.config.worldZ = g_ParsedCoordZ;
    if (!g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags)
        g_TrackedScriptPedsList[g_TrackedScriptPedsCount++] = g_ScriptObjectsRegistry[registryIndex].objectType;
}

//----- (00474130) --------------------------------------------------------
void Script_SpawnParkedVehicle(int32_t registryIndex, int32_t scriptObjectType)
{
    int32_t v2; // eax
    VehicleEntityMaster* v3; // eax
    int32_t vehicle_id; // eax

    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        -1,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed);
    g_ScriptObjectsRegistry[registryIndex].objectType = Vehicle_SpawnAmbientOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed,
        0);
    v2 = Script_ParseInt(scriptObjectType);
    Vehicle_InitializeSpawnHealth(g_ScriptObjectsRegistry[registryIndex].objectType, v2);
    if (g_ScriptObjectsRegistry[registryIndex].objectType > -1)
    {
        v3 = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIndex].objectType);
        v3->scriptObjectType = scriptObjectType;
        v3->entity_type = 0;
        if (!g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags)
        {
            vehicle_id = v3->vehicle_id;
            g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle_id;
        }
    }
}

//----- (00474220) --------------------------------------------------------
void Script_SpawnHellsAngels(int32_t registryIndex, int32_t scriptObjectType)
{
    VehicleEntityMaster* vehicle;
    int32_t vehicleId;
    int32_t driverId;

    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        -1,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed);
    g_ScriptObjectsRegistry[registryIndex].objectType = Vehicle_SpawnAmbientOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed,
        0);
    if (g_ScriptObjectsRegistry[registryIndex].objectType > -1)
    {
        vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIndex].objectType);
        vehicle->scriptObjectType = scriptObjectType;
        Driver_SpawnForVehicle(vehicle);
        g_ScriptObjectsRegistry[registryIndex].scriptOpcode = 0x1B;
        Pursuit_Initialize_HellsAngels(vehicle->vehicle_id);
        driverId = vehicle->currentDriverEntityHandle;
        Ped_SetRemapAndPalette(driverId, 0x21);
        vehicle->entity_type = 0;
        if (!g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags)
        {
            vehicleId = vehicle->vehicle_id;
            g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicleId;
        }
    }
}

//----- (00474320) --------------------------------------------------------
void Script_SpawnDriverParkedVehicle(int32_t registryIndex, int32_t scriptObjectType)
{
    VehicleEntityMaster* vehicle;
    int16_t model_id;

    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        -1,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed);
    g_ScriptObjectsRegistry[registryIndex].objectType = Vehicle_SpawnAmbientOnTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        g_ScriptCompilerAnimSpeed,
        0);
    if (g_ScriptObjectsRegistry[registryIndex].objectType > -1)
    {
        vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIndex].objectType);
        vehicle->currentDriverEntityHandle = vehicle->vehicle_id + 200;
        vehicle->scriptObjectType = scriptObjectType;
        vehicle->entity_type = 0;
        if (!g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags)
            g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
        model_id = vehicle->model_id;
        if (model_id == 41 || model_id == 3)
            Driver_SpawnForVehicle(vehicle);
    }
}

//----- (00474410) --------------------------------------------------------
void Script_SpawnMovingTrigger(int32_t registryIndex, uint32_t currentCommandId)
{
    ScriptObjectEntry* v2; // edi
    VehicleEntityMaster* v3; // edi
    int32_t v5; // ecx

    v2 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptCompilerOrientation]];
    g_ScriptObjectsRegistry[registryIndex].firstParsedArg = g_ScriptCompilerOrientation;
    g_ScriptParsedArgs[0] = Script_ParseInt(currentCommandId);
    switch (v2->scriptOpcode)
    {
    default:
    {
        v3 = Vehicle_GetFromId(v2->objectType);
        g_ScriptObjectsRegistry[registryIndex].objectType = ScriptEntity_AllocateLiveState(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            11,
            v3->vehicle_id,
            g_ScriptCompilerAnimSpeed,
            g_ScriptParsedArgs[0],
            g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags);
        v5 = g_ScriptCompilerAnimSpeed;
        if (!v5)
            TargetTracking_RegisterPair(g_ScriptObjectsRegistry[registryIndex].objectType, v3->vehicle_id);
        break;
    }
    case SCRIPT_DECL_FUTURECAR:
    {
        g_ScriptObjectsRegistry[registryIndex].objectType = ScriptEntity_AllocateLiveState(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            11,
            -1,
            g_ScriptCompilerAnimSpeed,
            g_ScriptParsedArgs[0],
            g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags);
        break;
    }
    }
}

//----- (00474510) --------------------------------------------------------
void ScriptCmd_CreateAnimatedBarrier(int registryIdx, int pScriptThread)
{
    g_ScriptParsedArgs[0] = Script_ParseInt(pScriptThread);
    g_ScriptObjectsRegistry[registryIdx].objectType = Map_RegisterAnimatedBarrier(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        g_ScriptParsedArgs[0],
        g_ScriptCompilerAnimSpeed,
        0,
        1,
        g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
    g_ScriptParsedArgs[0] = Script_ParseInt(pScriptThread);
    g_ScriptParsedArgs[1] = Script_ParseInt(pScriptThread);
    if (g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]].scriptOpcode != SCRIPT_DECL_FUTURECAR)
        Barrier_ConfigureTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 2, g_ScriptParsedArgs[0], g_ScriptParsedArgs[1]);
    else
        Barrier_ConfigureTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 2, -1, g_ScriptParsedArgs[1]);
    g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
    Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
}

//----- (00474600) --------------------------------------------------------
void Script_SpawnSpecificDoor(int registryIndex, uint32_t currentCommandId)
{
    g_ScriptParsedArgs[0] = Script_ParseInt(currentCommandId);
    g_ScriptObjectsRegistry[registryIndex].objectType = Map_RegisterAnimatedBarrier(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        8,
        g_ScriptCompilerAnimSpeed,
        g_ScriptParsedArgs[0],
        0,
        g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags);
    g_ScriptParsedArgs[0] = Script_ParseInt(currentCommandId);
    g_ScriptParsedArgs[1] = Script_ParseInt(currentCommandId);
    if (g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]].scriptOpcode != SCRIPT_DECL_FUTURECAR)
        Barrier_ConfigureTrigger(g_ScriptObjectsRegistry[registryIndex].objectType, 3, g_ScriptParsedArgs[0], g_ScriptParsedArgs[1]);
    else
        Barrier_ConfigureTrigger(g_ScriptObjectsRegistry[registryIndex].objectType, 3, -1, g_ScriptParsedArgs[1]);
    g_ScriptObjectsRegistry[registryIndex].firstParsedArg = g_ScriptParsedArgs[0];
    Barrier_WakeUp(g_ScriptObjectsRegistry[registryIndex].objectType);
}

//----- (004746F0) --------------------------------------------------------
void ScriptCmd_CreateScriptGate(int registryIdx, int currentCommand)
{
    g_ScriptParsedArgs[0] = Script_ParseInt(currentCommand);
    g_ScriptObjectsRegistry[registryIdx].objectType = Map_RegisterAnimatedBarrier(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        g_ScriptCompilerOrientation,
        8,
        g_ScriptCompilerAnimSpeed,
        g_ScriptParsedArgs[0],
        0,
        g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
    g_ScriptParsedArgs[0] = Script_ParseInt(currentCommand);
    g_ScriptParsedArgs[1] = Script_ParseInt(currentCommand);
    if (g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]].scriptOpcode != SCRIPT_DECL_FUTURECAR)
        Barrier_ConfigureGateTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 2, g_ScriptParsedArgs[0]);
    else
        Barrier_ConfigureGateTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 2, -1);
    g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
    Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
}

//----- (004747D0) --------------------------------------------------------
void Script_SpawnPedCarTrigger(int32_t registryIndex, int32_t scriptObjectType)
{
    int v1; // edx
    int v2; // esi
    int v3; // ecx
    int v4; // eax
    ScriptObjectEntry* v5; // edx
    ScriptObjectEntry* v6; // eax
    uint8_t auxFlags; // [esp-4h] [ebp-Ch]

    g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
    v1 = g_ScriptParsedArgs[0];
    v2 = registryIndex;
    v3 = g_ScriptCompilerAnimSpeed;
    g_ScriptObjectsRegistry[v2].configObj.worldY = g_ScriptCompilerOrientation;
    v4 = g_ScriptVariableToRegistryMap[v3];
    g_ScriptObjectsRegistry[v2].configObj.worldZ = v3;
    g_ScriptObjectsRegistry[v2].configObj.config.worldZ = v1;
    v5 = &g_ScriptObjectsRegistry[v4];
    v6 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
    if (v5->scriptOpcode != (SCRIPT_DECL_LIVE_PED) || v6->scriptOpcode)
    {
        g_ScriptObjectsRegistry[registryIndex].objectType = ScriptEntity_AllocateLiveState(
            0,
            0,
            0,
            30,
            -1,
            g_ScriptCompilerOrientation,
            -1,
            g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags);
    }
    else
    {
        auxFlags = g_ScriptObjectsRegistry[registryIndex].configObj.auxFlags;
        g_ScriptCompilerAnimSpeed = v5->objectType;
        g_ScriptParsedArgs[0] = v6->objectType;
        g_ScriptObjectsRegistry[registryIndex].objectType = ScriptEntity_AllocateLiveState(
            0,
            0,
            0,
            30,
            g_ScriptParsedArgs[0],
            g_ScriptCompilerOrientation,
            g_ScriptCompilerAnimSpeed,
            auxFlags);
    }
}

//----- (004748C0) --------------------------------------------------------
void ScriptThread_Deactivate(int threadId)
{
    int16_t v1; // ax

    v1 = g_ScriptThreadBoundTriggerIdx[threadId];
    if (v1 != -1)
        ScriptTrigger_ResetSlotOpcode(v1);
    g_ScriptThreadInUseFlags[threadId] = 0;
}

/* Private branch and termination helpers expand inside the script commands.
 * Public wrappers at the end of this file retain the callable entry points.
 * Keep the local declarations: even unused locals affect MSVC 4.2 allocation. */
static __inline void ScriptThread_TerminateInline(int threadIdx)
{
    int16_t v1; // ax

    v1 = g_ScriptThreadBoundTriggerIdx[threadIdx];
    if (v1 != -1)
        ScriptTrigger_ResetSlotOpcode(v1);
    g_ScriptThreadHandles[threadIdx] = -1;
    g_ScriptThreadInUseFlags[threadIdx] = 0;
    g_ScriptThreadFlags[threadIdx] = 0;
    g_ScriptThreadInstructionPtrs[threadIdx] = 0;
    g_ScriptThreadTimers[threadIdx] = 0;
    g_ScriptThreadBoundTriggerIdx[threadIdx] = 0;
}

static __inline int ScriptEngine_ProcessBranchInstructionParam2Inline(MissionInstruction* pInstruction, int currentPC)
{
    int v2; // edi
    int v3; // esi
    int param2; // eax
    int16_t v5; // ax

    if (pInstruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    v2 = g_CurrentScriptThreadId;
    v3 = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[v3] = 1;
    param2 = pInstruction->param2;
    if (param2 == -1)
    {
        ScriptThread_TerminateInline(v2);
        return 0;
    }
    else if (param2)
    {
        return g_ScriptEntryPointTable[param2];
    }
    else
    {
        return currentPC + 1;
    }
}

static __inline int ScriptEngine_ProcessBranchInstructionParam3Inline(MissionInstruction* pInstruction, int currentPC)
{
    int v2; // edi
    int v3; // esi
    int param3; // eax

    if (pInstruction->param3 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    v2 = g_CurrentScriptThreadId;
    v3 = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[v3] = 1;
    param3 = pInstruction->param3;
    if (param3 == -1)
    {
        ScriptThread_TerminateInline(v2);
        return 0;
    }
    else if (param3)
    {
        return g_ScriptEntryPointTable[param3];
    }
    else
    {
        return currentPC + 1;
    }
}

static __inline void Script_AwardScore(MissionInstruction* instr)
{
    //MissionInstruction* instr = &g_MissionScriptTable[g_ScriptInstructionPtr];
    int player;

    for (player = g_CurrentScriptThreadId;
        g_ScriptThreadParentIdMap[player] > -1;
        player = g_ScriptThreadParentIdMap[player]);

    if (instr->scoreAmount > 0)
        Player_AddScore(player, instr->scoreAmount, 100, 100, 100, 0);
}

/* TU-state: forward declaration placed with the inline helpers (its named parameters shift MSVC 4.2
   hidden state for the functions up to ScriptCmd_StartModel; makes ScriptCmd_AnswerMultiPayphone byte-exact) */
static __inline int32_t ScriptObject_RetrieveDataInline(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx);

//----- (00474A90) --------------------------------------------------------
void ScriptCmd_AwardScoreToRootPlayer(MissionInstruction* pInstruction)
{
    int i; // ecx
    int scoreAmount; // eax

    for (i = g_CurrentScriptThreadId; g_ScriptThreadParentIdMap[i] > -1; i = g_ScriptThreadParentIdMap[i])
        ;
    scoreAmount = pInstruction->scoreAmount;
    if (scoreAmount > 0)
        Player_AddScore(i, scoreAmount, 100, 100, 100, 0);
}

//----- (00474AE0) --------------------------------------------------------
void Script_ProcessObjectCommand(ScriptObjectEntry* pCommandArgs)
{
    ScriptObjectEntry* target;
    ScriptObjectEntry* ped;
    ScriptObjectEntry* car;

    switch (pCommandArgs->scriptOpcode)
    {
    case SCRIPT_DECL_DOOR:
    case SCRIPT_DECL_BARRIER:
        Barrier_ResetState(pCommandArgs->objectType);
        break;
    case SCRIPT_DECL_CARTRIGGER:
        /* lookup result unused (retail keeps this case as its own empty block) */
        car = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->firstParsedArg]];
        break;
    case SCRIPT_DECL_ONETRIGGER:
    case SCRIPT_DECL_DUM_MISSION_TRIG:
    case SCRIPT_DECL_CORRECT_CAR_TRIG:
    case SCRIPT_DECL_CARBOMB_TRIG:
    case SCRIPT_DECL_GUN_SCREEN_TRIG:
    case SCRIPT_DECL_CARDESTROY_TRIG:
    case SCRIPT_DECL_CARWAIT_TRIG:
    case SCRIPT_DECL_DUM_PED_BLOCK_TRIG:
    case SCRIPT_DECL_CARSTUCK_TRIG:
        ScriptTrigger_SetPrimaryTargetEntity(
            pCommandArgs->objectType,
            g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->firstParsedArg]].objectType);
        break;
    case SCRIPT_DECL_MOVING_TRIG:
    case SCRIPT_DECL_MOVING_TRIG_HIRED:
        target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->firstParsedArg]];
        ScriptTrigger_SetSecondaryTargetEntity(pCommandArgs->objectType, target->objectType);
        TargetTracking_RegisterPair(pCommandArgs->objectType, target->objectType);
        break;
    case SCRIPT_DECL_SPECIFIC_BARR:
    case SCRIPT_DECL_SPECIFIC_DOOR:
        target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->firstParsedArg]];
        Barrier_ConfigureTrigger(pCommandArgs->objectType, 3, target->objectType, -2);
        break;
    case SCRIPT_DECL_MODEL_DOOR:
        Barrier_ConfigureModelTrigger(pCommandArgs->objectType, 3, -2);
        break;
    case SCRIPT_DECL_SPECIFIC_DOOR_BOMB:
        target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->firstParsedArg]];
        Barrier_ConfigureGateTrigger(pCommandArgs->objectType, 3, target->objectType);
        break;
    case SCRIPT_DECL_PEDCAR_TRIG:
        ped = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->configObj.worldZ]];
        ScriptTrigger_SetPrimaryTargetEntity(pCommandArgs->objectType, ped->objectType);
        car = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[pCommandArgs->configObj.config.worldZ]];
        ScriptTrigger_SetSecondaryTargetEntity(pCommandArgs->objectType, car->objectType);
        break;
    }
}

//----- (00474CC0) --------------------------------------------------------
void ScriptEntity_ResolveLocation(int scriptVarId, int* outWorldX, int* outWorldY, int* outWorldZ, int* outHeading)
{
    ScriptObjectEntry* v5; // ecx
    TrackingTargetContext* TrackingFromVehicle; // eax
    GlobalObjectEntry* GlobalObjectById; // eax
    TrackingTargetContext* TrackingFromPed; // eax

    v5 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId]];
    switch (v5->scriptOpcode)
    {
    case SCRIPT_DECL_CAR:
    case SCRIPT_DECL_PARKED:
    case SCRIPT_DECL_MODEL:
    case SCRIPT_DECL_ESCORT:
    case SCRIPT_DECL_ESCORTED:
    case SCRIPT_DECL_STOPPED:
    case SCRIPT_DECL_HELLS:
        TrackingFromVehicle = Vehicle_GetTrackingFromVehicle(v5->objectType);
        *outWorldX = TrackingFromVehicle->world_pos_x >> 16;
        *outWorldY = TrackingFromVehicle->world_pos_y >> 16;
        *outWorldZ = TrackingFromVehicle->world_pos_z_delta >> 16;
        *outHeading = 32;
        break;
    case SCRIPT_DECL_PED:
    case SCRIPT_DECL_DRIVER:
    case SCRIPT_DECL_FUTUREPED:
        *outWorldX = v5->configObj.worldY;
        *outWorldY = v5->configObj.worldZ;
        *outWorldZ = v5->configObj.config.worldZ;
        *outHeading = v5->objectType;
        break;
    case SCRIPT_DECL_OBJECT:
        GlobalObjectById = Game_GetGlobalObjectById(v5->objectType);
        *outWorldX = GlobalObjectById->physics.worldX >> 16;
        *outWorldY = GlobalObjectById->physics.worldY >> 16;
        *outWorldZ = GlobalObjectById->physics.worldZ >> 16;
        *outHeading = GlobalObjectById->physics.angle;
        break;
    case SCRIPT_DECL_PLAYER:
    case SCRIPT_DECL_LIVE_PED:
        TrackingFromPed = Ped_GetTrackingFromPed(v5->objectType);
        *outWorldX = TrackingFromPed->world_pos_x >> 16;
        *outWorldY = TrackingFromPed->world_pos_y >> 16;
        *outWorldZ = TrackingFromPed->world_pos_z_delta >> 16;
        *outHeading = 16;
        break;
    case SCRIPT_DECL_TRIGGER:
    case SCRIPT_DECL_DOOR:
    case SCRIPT_DECL_DUMMY:
    case SCRIPT_DECL_SPRAY:
    case SCRIPT_DECL_BOMBSHOP:
    case SCRIPT_DECL_FUTURECAR:
    case SCRIPT_DECL_SPECIFIC_DOOR:
    case SCRIPT_DECL_DUM_MISSION_TRIG:
    case SCRIPT_DECL_CORRECT_MOD_TRIG:
    case SCRIPT_DECL_CORRECT_CAR_TRIG:
    case SCRIPT_DECL_BLOCK_INFO:
    case SCRIPT_DECL_DAMAGE_TRIG:
    case SCRIPT_DECL_CARDESTROY_TRIG:
    case SCRIPT_DECL_DUM_PED_BLOCK_TRIG:
    case SCRIPT_DECL_ALT_DAMAGE_TRIG:
        *outWorldX = v5->configObj.worldY << 6;
        *outWorldY = v5->configObj.worldZ << 6;
        *outWorldZ = v5->configObj.config.worldZ << 6;
        *outHeading = v5->objectType;
        break;
    case SCRIPT_DECL_TARGET:
        *outWorldX = v5->configObj.worldY;
        *outWorldY = v5->configObj.worldZ;
        *outWorldZ = v5->configObj.config.worldZ;
        *outHeading = v5->firstParsedArg;
        break;
    default:
        *outWorldX = v5->configObj.worldY;
        *outWorldY = v5->configObj.worldZ;
        *outWorldZ = v5->configObj.config.worldZ;
        *outHeading = 0;
        break;
    }
}

//----- (00474F20) --------------------------------------------------------
int16_t Script_GetEntityHealth(int16_t scriptVariable)
{
    int32_t healthPercent; // eax
    ScriptObjectEntry* v2; // edx
    VehicleEntityMaster* v3; // eax
    PedEntityStruct* v4; // eax
    AiRole ai_role; // ecx

    healthPercent = 100;
    v2 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVariable]];
    switch (v2->scriptOpcode)
    {
    case SCRIPT_DECL_CAR:
    case SCRIPT_DECL_PARKED:
    case SCRIPT_DECL_MODEL:
    case SCRIPT_DECL_ESCORT:
    case SCRIPT_DECL_ESCORTED:
    case SCRIPT_DECL_STOPPED:
    case SCRIPT_DECL_HELLS:
        v3 = Vehicle_GetFromId(v2->objectType);
        if (v3->status == VEHICLE_STATUS_UNASSIGNED)
            goto LABEL_9;
        healthPercent = 100 - v3->damagePercent;
        break;
    case SCRIPT_DECL_PED:
    case SCRIPT_DECL_PLAYER:
    case SCRIPT_DECL_LIVE_PED:
        v4 = Pedestrian_GetFromId(v2->objectType);
        if (v4->globalObjectsPoolIndex > -1
            || (ai_role = v4->ai_role, ai_role == (PED_AI_ROLE_DEAD))
            || ai_role == (PED_AI_ROLE_UNKNOWN_5)
            || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
        {
        LABEL_9:
            healthPercent = 0;
        }
        else
        {
            healthPercent = v4->healthPercent;
        }
        break;
    default:
        break;
    }
    if (healthPercent < 0)
        return 0;
    return healthPercent;
}

//----- (00475040) --------------------------------------------------------
void ScriptCmd_LocateStopped()
{
    int16_t* state;
    PedEntityStruct* ped;
    int16_t thread;
    int32_t timeout;
    int32_t radius;

    state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (*state == 1)
    {
        timeout = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        if (timeout > 0)
            *state = timeout + 5;
        else
            *state = 0;
    }
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
    radius = g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount;
    if (Ped_CheckProximityToLocation(
            g_ScriptTrackerTargetNodeId,
            g_ParsedCoordX,
            g_ParsedCoordY,
            radius)
        && !ped->movementSpeed
        && ped->ai_role != PED_AI_ROLE_DRIVER
        && ped->ai_role != PED_AI_ROLE_PASSENGER)
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        thread = g_CurrentScriptThreadId;
        if (g_ScriptThreadExecState[thread] > 5 && --g_ScriptThreadExecState[thread] == 5)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (004752C0) --------------------------------------------------------
void ScriptCmd_Goto()
{
    int16_t* state;
    TrackingTargetContext* target;
    int16_t thread;

    state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (*state == 1)
    {
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
#ifdef ATG_ENHANCEMENTS
            *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5
                + Settings_ExtendMissionTimer(SETTINGS_EXTEND_TIMER_FRAMES);
#else
            *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5;
#endif
        else
            *state = 0;
    }
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    target = Player_ResolveLastValidTrackingContext(g_ScriptParentThreadId);
    if ((target->world_pos_x >> 22) == (g_ParsedCoordX >> 6)
        && (target->world_pos_y >> 22) == (g_ParsedCoordY >> 6))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        thread = g_CurrentScriptThreadId;
        if (g_ScriptThreadExecState[thread] > 5 && --g_ScriptThreadExecState[thread] == 5)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (00475570) --------------------------------------------------------
void ScriptCmd_Destroy()
{
    int16_t* state;
    int16_t thread;

    state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (*state == 1)
    {
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
            *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5;
        else
            *state = 0;
    }
    if (!Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        thread = g_CurrentScriptThreadId;
        if (g_ScriptThreadExecState[thread] > 5 && --g_ScriptThreadExecState[thread] == 5)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

/* -1 ends the thread, 0 falls through to the next instruction, otherwise jump to that entry point */
static __inline void Script_FollowBranch(int* branch)
{
    int16_t thread;
    int16_t trigger;

    if (*branch < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    thread = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[thread] = 1;

    if (*branch == -1)
    {
        trigger = g_ScriptThreadBoundTriggerIdx[thread];
        if (trigger != -1)
            ScriptTrigger_ResetSlotOpcode(trigger);
        g_ScriptThreadHandles[thread] = -1;
        g_ScriptThreadInUseFlags[thread] = 0;
        g_ScriptThreadFlags[thread] = 0;
        g_ScriptThreadInstructionPtrs[thread] = 0;
        g_ScriptThreadTimers[thread] = 0;
        g_ScriptThreadBoundTriggerIdx[thread] = 0;
        g_ScriptInstructionPtr = 0;
    }
    else if (*branch)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[*branch];
    }
    else
    {
        g_ScriptInstructionPtr++;
    }
}

static __inline void Phone_HangUp(ScriptObjectEntry* phone)
{
    Object_SetSpriteFrame(phone->objectType, 1);
    Audio_FreeAmbientSlotByObjectId(phone->objectType);
}

/* -1 ends the thread, 0 falls through to the next instruction, otherwise jump to that entry point */
#define SCRIPT_FOLLOW_BRANCH(field)                                         \
    {                                                                       \
        int ip = g_ScriptInstructionPtr;                                    \
        MissionInstruction* instr = &g_MissionScriptTable[ip];              \
        int16_t thread;                                                     \
        int16_t trigger;                                                    \
                                                                            \
        if (g_MissionScriptTable[ip].field < 0)                             \
            g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;          \
        thread = g_CurrentScriptThreadId;                                   \
        g_ScriptThreadExecState[thread] = 1;                                \
                                                                            \
        if (instr->field == -1)                                             \
        {                                                                   \
            trigger = g_ScriptThreadBoundTriggerIdx[thread];                \
            if (trigger != -1)                                              \
                ScriptTrigger_ResetSlotOpcode(trigger);                     \
            g_ScriptThreadHandles[thread] = -1;                             \
            g_ScriptThreadInUseFlags[thread] = 0;                           \
            g_ScriptThreadFlags[thread] = 0;                                \
            g_ScriptThreadInstructionPtrs[thread] = 0;                      \
            g_ScriptThreadTimers[thread] = 0;                               \
            g_ScriptThreadBoundTriggerIdx[thread] = 0;                      \
            g_ScriptInstructionPtr = 0;                                     \
        }                                                                   \
        else if (instr->field)                                              \
            g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->field]; \
        else                                                                \
            g_ScriptInstructionPtr = ip + 1;                                \
    }

static __inline void ScriptTerminate(int threadIdx) {
    int16_t v1; // ax

    v1 = g_ScriptThreadBoundTriggerIdx[threadIdx];
    if (v1 != -1)
        ScriptTrigger_ResetSlotOpcode(v1);
    g_ScriptThreadHandles[threadIdx] = -1;
    g_ScriptThreadInUseFlags[threadIdx] = 0;
    g_ScriptThreadFlags[threadIdx] = 0;
    g_ScriptThreadInstructionPtrs[threadIdx] = 0;
    g_ScriptThreadTimers[threadIdx] = 0;
    g_ScriptThreadBoundTriggerIdx[threadIdx] = 0;
}

/* Keep termination in a nested inline: MSVC 4.2 retains both the thread
 * index and its word-array offset, as in the original command. */

/* Keep termination in a nested inline: MSVC 4.2 retains both the thread
 * index and its word-array offset, as in the original command. */

//----- (004757D0) --------------------------------------------------------
void ScriptCmd_Answer()
{
    /* Retain this local layout for MSVC 4.2, including the eliminated temporaries. */
    ScriptObjectEntry* phone;
    PedEntityStruct* ped;
    int scoreFlag;
    int vehicleOk;    
    int role;
    int ip;
    MissionInstruction* instr;
    int32_t registryIdx;
    int32_t scriptVarId;

    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    registryIdx = g_ScriptVariableToRegistryMap[scriptVarId];
    phone = &g_ScriptObjectsRegistry[registryIdx];
    ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);

    /* first tick: start ringing; exec state counts rings down from param4 + 10 */
    if (g_ScriptThreadExecState[g_CurrentScriptThreadId] == 1)
    {
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 10;
#ifdef ATG_ENHANCEMENTS
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
        {
            int32_t bonusFrames = Settings_ExtendMissionTimer(SETTINGS_EXTEND_TIMER_FRAMES);

            /* Retail 0047591A reloads 50, then 00475BFB counts down to zero:
               one ring consumes 51 logic frames. Carry the partial ring in
               the frame timer so the deadline gains exactly the bonus. */
            g_ScriptThreadExecState[g_CurrentScriptThreadId] += (int16_t)(bonusFrames / 51);
            g_CurrentScriptThreadTimer += (int16_t)(bonusFrames % 51);
        }
#endif
        Object_SetSpriteFrame(phone->objectType, 2);
        Audio_TryAllocateAmbientSlot(phone->objectType);
        g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount = 1;
    }

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);

    /* optional vehicle requirement */
    if (phone->firstParsedArg > 0 && g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount == 1)
    {
        vehicleOk = Ped_ValidateVehicleRequirement(g_ScriptTrackerTargetNodeId, phone->firstParsedArg - 1);
        if (vehicleOk != 1)
            g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount = 0;
        else
            g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount = 1;
    }
    else
    {
        vehicleOk = 1;
    }

    if (g_CurrentScriptThreadTimer == 0)
    {
        Phone_ToggleRingingAnimation(phone->objectType);
        g_CurrentScriptThreadTimer = 50;

        if (--g_ScriptThreadExecState[g_CurrentScriptThreadId] == 10)
        {
            Phone_HangUp(phone);            
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else if (vehicleOk == 1
            && Ped_IsNearLocationDefault(g_ScriptTrackerTargetNodeId, g_ParsedCoordX, g_ParsedCoordY)
            && (role = ped->ai_role) != 7 && role != 6)
        {
            Phone_HangUp(phone);
            instr = &g_MissionScriptTable[g_ScriptInstructionPtr];
            ip = g_ScriptInstructionPtr;
            if (instr->scoreAmount == 1)
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            else
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
    else
    {
        g_CurrentScriptThreadTimer--;
        if (vehicleOk == 1
            && Ped_IsNearLocationDefault(g_ScriptTrackerTargetNodeId, g_ParsedCoordX, g_ParsedCoordY)
            && (role = ped->ai_role) != 7 && role != 6)
        {
            Phone_HangUp(phone);
#ifdef ATG_ENHANCEMENTS
            GameMode_NoteMissionStarted();
#endif
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
}

//----- (00475D30) --------------------------------------------------------
void ScriptCmd_Brief()
{
    int32_t param3; // eax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    param3 = g_MissionScriptTable[g_ScriptInstructionPtr].param3;
    if (param3 < 0)
    {
        g_ScriptParsedArgs[0] = 0;
        g_ScriptParsedArgs[1] = -param3;
    }
    else
    {
        g_ScriptParsedArgs[1] = -1;
        g_ScriptParsedArgs[0] = param3;
    }
    HUD_DisplayBriefingMessage(
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount,
        g_ScriptParentThreadId);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline void ScriptEngine_ApplyParam2BranchInline(const MissionInstruction* instruction, int32_t currentPC)
{
    if (instruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 1;
    if (instruction->param2 == -1)
    {
        ScriptThread_TerminateInline(g_CurrentScriptThreadId);
        g_ScriptInstructionPtr = 0;
    }
    else if (instruction->param2)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instruction->param2];
    }
    else
    {
        g_ScriptInstructionPtr = currentPC + 1;
    }
}

//----- (00475E90) --------------------------------------------------------
void ScriptCmd_Steal()
{
    int16_t* state;
    int16_t thread;

    state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (*state == 1)
    {
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
#ifdef ATG_ENHANCEMENTS
            *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5
                + Settings_ExtendMissionTimer(SETTINGS_EXTEND_TIMER_FRAMES);
#else
            *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5;
#endif
        else
            *state = 0;
    }
    if (Ped_IsPlayerDrivingVehicle(
            g_ScriptTrackerTargetNodeId,
            g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType))
    {
        Audio_SetDefaultAmbientVolumes(17);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        thread = g_CurrentScriptThreadId;
        if (g_ScriptThreadExecState[thread] > 5 && --g_ScriptThreadExecState[thread] == 5)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (00476120) --------------------------------------------------------
void ScriptCmd_Survive()
{
    int16_t thread;
    int32_t remaining;

    thread = g_CurrentScriptThreadId;
    if (g_ScriptThreadExecState[thread] == 1)
    {
        g_MissionScriptTable[g_ScriptInstructionPtr].param3 = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        g_ScriptThreadExecState[thread]++;
    }
    else
    {
        remaining = g_MissionScriptTable[g_ScriptInstructionPtr].param3 - 1;
        g_MissionScriptTable[g_ScriptInstructionPtr].param3 = remaining;
        if (remaining <= 0)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
}

//----- (00476290) --------------------------------------------------------
void ScriptCmd_HuntOn()
{
    ScriptObjectEntry* hunter;
    ScriptObjectEntry* target;

    hunter = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]];
    Vehicle_AssignAIProfile(hunter->objectType, target->objectType, g_MissionScriptTable[g_ScriptInstructionPtr].param3);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline int32_t ScriptEngine_ApplyParam2BranchResultInline(MissionInstruction* instruction, int32_t currentPC)
{
    int32_t threadId;
    int32_t executionIndex;
    int32_t result;
    if (instruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    threadId = g_CurrentScriptThreadId;
    executionIndex = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[executionIndex] = 1;
    result = instruction->param2;
    if (result == -1)
    {
        ScriptThread_TerminateInline(threadId);
        g_ScriptInstructionPtr = 0;
        return 0;
    }
    else if (result)
    {
        result = g_ScriptEntryPointTable[result];
        g_ScriptInstructionPtr = result;
    }
    else
    {
        g_ScriptInstructionPtr = currentPC + 1;
    }
    return result;
}

//----- (00476410) --------------------------------------------------------
void ScriptOpcode_CreateConvoyFollower()
{
    int32_t leaderVarId;
    int32_t followerId;

    leaderVarId = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
    g_ScriptParsedArgs[0] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
    followerId = Script_InitializeConvoyFollowerVehicle(
        g_ScriptParsedArgs[0],
        g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[leaderVarId]].objectType);
    if (followerId > -1)
        Vehicle_GetFromId(g_ScriptParsedArgs[0])->scriptObjectType = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    ScriptEngine_ApplyParam2BranchResultInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (004765C0) --------------------------------------------------------
void ScriptOpcode_FinalizeVehicleObjective()
{
    VehicleEntityMaster* vehicle;
    PedEntityStruct* driver;
    int16_t vehicleId;
    int32_t driverId;

    vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
    Vehicle_SpecialAssignAndLayerDriver(vehicle->vehicle_id);
    Vehicle_SetIsBurningZero(vehicle->vehicle_id);
    vehicleId = vehicle->vehicle_id;
    driverId = vehicle->currentDriverEntityHandle;
    driver = Pedestrian_GetFromId(driverId);
    driver->likelyFactionId = 0;
    driver->ai_role = PED_AI_ROLE_DRIVER;
    driver->spriteRemap = 25;
    driver->targetVehicleHandle = vehicleId;
    driver->equipped_weapon_type = 0;
    driver->healthPercent = 100;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    ScriptEngine_ApplyParam2BranchResultInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline void Script_SetupMissionDriverInline(int32_t pedId, int16_t vehicleId)
{
    PedEntityStruct* ped;

    ped = Pedestrian_GetFromId(pedId);
    ped->likelyFactionId = 0;
    ped->ai_role = PED_AI_ROLE_DRIVER;
    ped->spriteRemap = 25;
    ped->targetVehicleHandle = vehicleId;
    ped->equipped_weapon_type = 0;
    ped->healthPercent = 100;
}

//----- (00476760) --------------------------------------------------------
void ScriptCmd_StartDriver()
{
    ScriptObjectEntry* entry;
    VehicleEntityMaster* vehicle;
    int16_t driverId;
    PedEntityStruct* driver;
    int16_t activeState;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    if (entry->objectType > -1)
    {
        Vehicle_ConfigureScriptDriver(entry->objectType);
        vehicle = Vehicle_GetFromId(entry->objectType);
        driverId = vehicle->currentDriverEntityHandle;
        if (driverId > -1)
        {
            driver = Pedestrian_GetFromId(driverId);
            activeState = driver->activeState;
            if ((activeState == PED_STATE_INACTIVE
                || activeState == PED_STATE_SEATED_DRIVER_7F
                || activeState == PED_STATE_CONVERTIBLE_SEATED)
                && driver->targetVehicleHandle == vehicle->vehicle_id
                && driver->ai_role == PED_AI_ROLE_DRIVER
                && driver->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
            {
                vehicle->currentVelocitySigned = 5;
                driver->likelyFactionId = 0;
                Script_SetupMissionDriverInline(vehicle->currentDriverEntityHandle, vehicle->vehicle_id);
                Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
                ScriptEngine_ApplyParam2BranchResultInline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            }
        }
    }
}

//----- (00476970) --------------------------------------------------------
void ScriptOpcode_CreateMissionVehicle()
{
    ScriptObjectEntry* entry;

    if (g_ScriptThreadExecState[g_CurrentScriptThreadId])
    {
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        entry->firstParsedArg = Script_InitializeEscortVehicle(entry->objectType, g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ);
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 0;
        if (g_ActiveProcessingSlotId == -1)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            ScriptEngine_ApplyParam2BranchResultInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
    else if (g_ActiveProcessingSlotId == -1)
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        ScriptEngine_ApplyParam2BranchResultInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (00476C60) --------------------------------------------------------
int ScriptCmd_SpawnObjectAtTile()
{
    ScriptObjectEntry* entry;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    if (entry->objectType == 88)
        g_ScriptParsedArgs[0] = 1;
    else
        g_ScriptParsedArgs[0] = 0;
    entry->objectType = Object_SpawnAtTile(
        g_ParsedCoordX,
        g_ParsedCoordY,
        g_ParsedCoordZ,
        entry->objectType,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    if (!entry->configObj.auxFlags)
        g_TrackedScriptStaticObjectsList[g_TrackedScriptStaticObjectsCount++] = entry->objectType;
    if (g_ScriptParsedArgs[0] == 1 && entry->objectType > -1)
        Game_GetGlobalObjectById(entry->objectType)->unk_12 = 1;
    entry->scriptOpcode = SCRIPT_DECL_OBJECT;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    return ScriptEngine_ApplyParam2BranchResultInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline void ScriptThread_KillInline(int threadIdx)
{
    ScriptThread_Deactivate(threadIdx);
    g_ScriptThreadInstructionPtrs[threadIdx] = 0;
    g_ScriptThreadFlags[threadIdx] = 0;
    g_ScriptThreadTimers[threadIdx] = 0;
    g_ScriptThreadBoundTriggerIdx[threadIdx] = 0;
}
static __inline void ScriptEngine_ApplyParam3KillBranchInline(MissionInstruction* pInstruction, int32_t currentPC)
{
    int32_t threadId;
    int32_t threadIdx;
    int32_t param3;

    if (pInstruction->param3 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    threadId = g_CurrentScriptThreadId;
    threadIdx = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[threadIdx] = 1;
    param3 = pInstruction->param3;
    if (param3 == -1)
    {
        ScriptThread_KillInline(threadId);
        g_ScriptInstructionPtr = 0;
        g_ScriptThreadHandles[threadId] = -1;
    }
    else if (param3)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[param3];
    }
    else
    {
        g_ScriptInstructionPtr = currentPC + 1;
    }
}
static __inline void ScriptEngine_ApplyParam2KillBranchInline(MissionInstruction* pInstruction, int32_t currentPC)
{
    int32_t threadId;
    int32_t threadIdx;
    int32_t param2;

    if (pInstruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    threadId = g_CurrentScriptThreadId;
    threadIdx = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[threadIdx] = 1;
    param2 = pInstruction->param2;
    if (param2 == -1)
    {
        ScriptThread_KillInline(threadId);
        g_ScriptInstructionPtr = 0;
        g_ScriptThreadHandles[threadId] = -1;
    }
    else if (param2)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[param2];
    }
    else
    {
        g_ScriptInstructionPtr = currentPC + 1;
    }
}
static __inline int32_t ScriptObject_FindFreeSlotInline()
{
    int32_t slot;

    for (slot = 1399; slot >= 0; slot--)
    {
        if (g_ScriptObjectsRegistry[slot].configObj.worldY == -1
            && g_ScriptObjectsRegistry[slot].configObj.worldZ == -1
            && g_ScriptObjectsRegistry[slot].configObj.config.worldZ == -1
            && g_ScriptObjectsRegistry[slot].scriptOpcode == -1)
            return slot;
    }
    return -1;
}

//----- (00476E60) --------------------------------------------------------
void ScriptCmd_AttachObjectToPed()
{
    ScriptObjectEntry* entry;
    GlobalObjectEntry* object;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    entry->objectType = Pedestrian_SpawnObjectAtFeet(
        g_ScriptTrackerTargetNodeId,
        entry->objectType,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    if (entry->objectType > -1)
    {
        object = Game_GetGlobalObjectById(entry->objectType);
        object->ownerType = 4;
        object->ownerHandle = g_ScriptTrackerTargetNodeId;
        if (!entry->configObj.auxFlags)
            g_TrackedScriptStaticObjectsList[g_TrackedScriptStaticObjectsCount++] = entry->objectType;
    }
    entry->scriptOpcode = SCRIPT_DECL_OBJECT;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

/* award the mission score to the player who owns this thread */
#define SCRIPT_AWARD_SCORE()                                                    \
    {                                                                           \
        MissionInstruction* instr = &g_MissionScriptTable[g_ScriptInstructionPtr]; \
        int player;                                                             \
                                                                                \
        for (player = g_CurrentScriptThreadId;                                  \
             g_ScriptThreadParentIdMap[player] > -1;                            \
             player = g_ScriptThreadParentIdMap[player])                        \
            ;                                                                   \
        if (instr->scoreAmount > 0)                                             \
            Player_AddScore(player, instr->scoreAmount, 100, 100, 100, 0);      \
    }

#define SCRIPT_FOLLOW_BRANCH2(field)                                         \
    {                                                                       \
        int ip = g_ScriptInstructionPtr;                                    \
        MissionInstruction* instr;                                          \
        int thread;                                                     \
                                                                            \
        if (g_MissionScriptTable[ip].field < 0)                             \
            g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;          \
        instr = &g_MissionScriptTable[ip];                                  \
        thread = g_CurrentScriptThreadId;                                   \
        g_ScriptThreadExecState[thread] = 1;                                \
                                                                            \
        if (instr->field == -1)                                             \
        {                                                                   \
            if (g_ScriptThreadBoundTriggerIdx[thread] != -1)                                              \
                ScriptTrigger_ResetSlotOpcode(g_ScriptThreadBoundTriggerIdx[thread]);                     \
            g_ScriptThreadHandles[thread] = -1;                             \
            g_ScriptThreadInUseFlags[thread] = 0;                           \
            g_ScriptThreadFlags[thread] = 0;                                \
            g_ScriptThreadInstructionPtrs[thread] = 0;                      \
            g_ScriptThreadTimers[thread] = 0;                               \
            g_ScriptThreadBoundTriggerIdx[thread] = 0;                      \
            g_ScriptInstructionPtr = 0;                                     \
        }                                                                   \
        else if (instr->field)                                              \
            g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->field]; \
        else                                                                \
            g_ScriptInstructionPtr = ip + 1;                                \
    }

/* -1 ends the thread (returns 0), 0 = next instruction, otherwise the entry point */
#define SCRIPT_RESOLVE_BRANCH(field, next)                                  \
    {                                                                       \
        int ip = g_ScriptInstructionPtr;                                    \
        MissionInstruction* instr;              \
        int thread;                                                     \
        int16_t trigger;                                                    \
                                                                            \
        if (g_MissionScriptTable[ip].field < 0)                             \
            g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;          \
        instr = &g_MissionScriptTable[ip];                                  \
        thread = g_CurrentScriptThreadId;                                   \
        g_ScriptThreadExecState[thread] = 1;                                \
                                                                            \
        if (instr->field == -1)                                             \
        {                                                                   \
            trigger = g_ScriptThreadBoundTriggerIdx[thread];                \
            if (trigger != -1)                                              \
                ScriptTrigger_ResetSlotOpcode(trigger);                     \
            g_ScriptThreadHandles[thread] = -1;                             \
            g_ScriptThreadInUseFlags[thread] = 0;                           \
            g_ScriptThreadFlags[thread] = 0;                                \
            g_ScriptThreadInstructionPtrs[thread] = 0;                      \
            g_ScriptThreadTimers[thread] = 0;                               \
            g_ScriptThreadBoundTriggerIdx[thread] = 0;                      \
            next = 0;                                                       \
        }                                                                   \
        else if (instr->field)                                              \
            next = g_ScriptEntryPointTable[instr->field];                   \
        else                                                                \
            next = ip + 1;                                                  \
    }

static __inline void ScriptResolveBranch2(int field, int* next)
{
    int ip = g_ScriptInstructionPtr;
    int16_t thread;
    int16_t trigger = g_ScriptThreadBoundTriggerIdx[thread];

    if (field < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    thread = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[thread] = 1;

    if (field == -1)
    {
        if (trigger != -1)
            ScriptTrigger_ResetSlotOpcode(trigger);
        g_ScriptThreadHandles[thread] = -1;
        g_ScriptThreadInUseFlags[thread] = 0;
        g_ScriptThreadFlags[thread] = 0;
        g_ScriptThreadInstructionPtrs[thread] = 0;
        g_ScriptThreadTimers[thread] = 0;
        g_ScriptThreadBoundTriggerIdx[thread] = 0;
        *next = 0;
    }
    else if (field)
        *next = g_ScriptEntryPointTable[field];
    else
        *next = ip + 1;
}

static __inline MissionInstruction* GetCurrentInstruction() {
    return &g_MissionScriptTable[g_ScriptInstructionPtr];
}

static __inline void ScriptResolveBranch(MissionInstruction* instr, int ip, int16_t thread)
{
    if (instr->param2 < 0)
        g_ScriptThreadInUseFlags[thread] = 0;

    g_ScriptThreadExecState[thread] = 1;

    if (instr->param2 == -1)
    {
        //int16_t trigger = g_ScriptThreadBoundTriggerIdx[thread];
        //if (trigger != -1)
        //    ScriptTrigger_ResetSlotOpcode(trigger);

        //g_ScriptThreadHandles[thread] = -1;
        //g_ScriptThreadInUseFlags[thread] = 0;
        //g_ScriptThreadFlags[thread] = 0;
        //g_ScriptThreadInstructionPtrs[thread] = 0;
        //g_ScriptThreadTimers[thread] = 0;
        //g_ScriptThreadBoundTriggerIdx[thread] = 0; // Must be last
        ScriptTerminate(thread);
        g_ScriptInstructionPtr = 0;               // Must be before BoundTriggerIdx
    }
    else if (instr->param2)
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->param2];
    else
        g_ScriptInstructionPtr = ip + 1;
}

//----- (00477020) --------------------------------------------------------
void ScriptCmd_Explode()
{
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    FX_SpawnDirectionalExplosionWrapped(
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        g_ScriptParentThreadId);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (004771B0) --------------------------------------------------------
void ScriptCmd_AnswerMultiPayphone()
{
    char rang;
    int scriptVarId;
    PedEntityStruct* ped;
    ScriptObjectEntry* phone;
    int i;
    int answeredIndex;
    int currentThread;
    /* Distinct phone pointers and counters preserve the original register allocation. */
    int next;
    int stopIndex;
    int candidateIndex;
    ScriptObjectEntry* outOfRangePhone;
    ScriptObjectEntry* candidatePhone;
    ScriptObjectEntry* groupPhone;
    int threadFlags;
    int role;
    int objectId;
    int threadOpcode;
    int threadPC;
    int thread;

    rang = 0;
    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
    if (g_PlayerRCControlActiveMap[g_ScriptParentThreadId])
        return;

    /* first tick: if no other phone call is running, start every phone in the group ringing */
    if (g_ScriptThreadExecState[g_CurrentScriptThreadId] == 1)
    {
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 0;
        if (!g_IsRaceExecutionSuspended)
        {
            g_IsRaceExecutionSuspended = 1;
            g_MissionScriptTable[g_ScriptInstructionPtr].param4 = 25;
            for (i = 0; i < g_MissionScriptTable[g_ScriptInstructionPtr].param3; i++)
            {
                phone = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + i]];
                if ((objectId = phone->objectType) > -1)
                {
                    Object_SetSpriteFrame(objectId, 3);
                    Audio_TryAllocateAmbientSlot(phone->objectType);
                }
            }
        }
    }

    Ped_ValidateVehicleRequirement(g_ScriptTrackerTargetNodeId, -1);
    g_MissionScriptTable[g_ScriptInstructionPtr].param4--;
    ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);

    if (!PedOrVehicle_CheckSectorProximity(
        g_ScriptTrackerTargetNodeId, g_ParsedCoordX >> 6, g_ParsedCoordY >> 6, g_ParsedCoordZ >> 6, 15))
    {
        /* player left the area: silence the phones and give up this thread */
        for (stopIndex = 0; stopIndex < g_MissionScriptTable[g_ScriptInstructionPtr].param3; stopIndex++)
        {
            outOfRangePhone = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + stopIndex]];
            if ((objectId = outOfRangePhone->objectType) > -1)
            {
                Object_SetSpriteFrame(objectId, 1);
                Audio_FreeAmbientSlotByObjectId(outOfRangePhone->objectType);
            }
        }
        g_IsRaceExecutionSuspended = 0;
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
        return;
    }

    /* ring the phones and look for one the player is standing at */
    for (candidateIndex = 0; candidateIndex < g_MissionScriptTable[g_ScriptInstructionPtr].param3; candidateIndex++)
    {
        candidatePhone = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + candidateIndex]];
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 == 0 && candidatePhone->objectType > -1)
        {
            Phone_ToggleRingingAnimation(candidatePhone->objectType);
            rang = 1;
        }
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 == -10 && candidatePhone->objectType > -1)
        {
            Phone_ToggleRingingAnimation(candidatePhone->objectType);
            rang = 2;
        }
        ScriptEntity_ResolveLocation(scriptVarId + candidateIndex, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        if (Ped_IsNearLocationDefault(g_ScriptTrackerTargetNodeId, g_ParsedCoordX, g_ParsedCoordY)
            && candidatePhone->objectType > -1
            && !g_PlayerRCControlActiveMap[g_ScriptParentThreadId]
            && (role = ped->ai_role) != PED_AI_ROLE_DRIVER
            && role != (PED_AI_ROLE_PASSENGER))
            goto answered;
    }

    /* nobody answered: restart the ring timer */
    if (rang == 1)
        g_MissionScriptTable[g_ScriptInstructionPtr].param4 = -1;
    else if (rang == 2)
        g_MissionScriptTable[g_ScriptInstructionPtr].param4 = 25;
    return;

answered:
    answeredIndex = candidateIndex;
    for (candidateIndex = 0; candidateIndex < g_MissionScriptTable[g_ScriptInstructionPtr].param3; candidateIndex++)
    {
        groupPhone = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + candidateIndex]];
        if ((objectId = groupPhone->objectType) > -1)
        {
            Object_SetSpriteFrame(objectId, 1);
            Audio_FreeAmbientSlotByObjectId(groupPhone->objectType);
        }
    }

    /* end every other mission thread, except phone threads and threads flagged 1 or 2 */
    currentThread = g_CurrentScriptThreadId;
    for (thread = 3; thread < 32; thread++)
    {
        if (currentThread != thread
            && g_ScriptThreadInUseFlags[thread]
            && (threadFlags = g_ScriptThreadFlags[thread]) != 1
            && threadFlags != 2
            && (threadOpcode = g_MissionScriptTable[(threadPC = g_ScriptThreadInstructionPtrs[thread])].opcode) != SCRIPT_CMD_MPHONE)
        {
            if (g_ScriptThreadBoundTriggerIdx[thread] != -1)
                ScriptTrigger_ResetSlotOpcode(g_ScriptThreadBoundTriggerIdx[thread]);
            g_ScriptThreadInUseFlags[thread] = 0;
            /* Keep this chain: MSVC 4.2 uses it to retain the word-stride loop counter. */
            g_ScriptThreadTimers[thread] = g_ScriptThreadInstructionPtrs[thread] = g_ScriptThreadFlags[thread] = 0;
            g_ScriptThreadHandles[thread] = -1;
            g_ScriptThreadBoundTriggerIdx[thread] = 0;
        }
    }

    Script_CleanupTrackedPeds();
    Script_CleanupTrackedVehicles();
    Script_CleanupOffscreenObjects();
    ScriptTrigger_ResetUnflaggedEntities();
    Barrier_ResetDefaults();
    HUD_CancelEmergencyDispatches();
    HUD_InitMessageSystem();
    HUD_DisableObjectiveArrow();
    Audio_StopAllFireEmitters();

    /* each phone in the group has its own entry point, offset from the branch target */
    next = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    g_ScriptInstructionPtr = next + answeredIndex;

    phone = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + answeredIndex]];

#ifdef ATG_ENHANCEMENTS
    GameMode_NotePhoneConsumed(
        g_ScriptVariableToRegistryMap[scriptVarId + answeredIndex],
        g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId + answeredIndex]].objectType);
#endif
    phone->objectType = -1;
    g_IsRaceExecutionSuspended = 0;
    Alarm_Register(250, 0, g_ScriptParentThreadId + 50);
    g_PlayerRCControlActiveMap[g_ScriptParentThreadId] = 1;
}

//----- (00477760) --------------------------------------------------------
int32_t ScriptCmd_Enable()
{
    ScriptObjectEntry* v0; // esi
    ScriptObjectDeclType scriptOpcode; // eax

    v0 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    Script_ProcessObjectCommand(v0);
    scriptOpcode = v0->scriptOpcode;
    if (v0->scriptOpcode != SCRIPT_DECL_DOOR
        && scriptOpcode != SCRIPT_DECL_BARRIER
        && scriptOpcode != SCRIPT_DECL_MODEL_BARRIER
        && scriptOpcode != SCRIPT_DECL_SPECIFIC_BARR
        && scriptOpcode != SCRIPT_DECL_MODEL_DOOR
        && scriptOpcode != SCRIPT_DECL_SPECIFIC_DOOR
        && scriptOpcode != SCRIPT_DECL_SPECIFIC_DOOR_BOMB)
    {
        ScriptTrigger_ResetSlotOpcode(v0->objectType);
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    return ScriptEngine_ApplyParam2BranchResultInline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

/* Branch on param2; a -1 target ends the thread through ScriptThread_Deactivate.
 * No callers remain; removing it shifts MSVC 4.2 TU state and changes the code of
 * Game_SetupMissionEndText and three byte-exact neighbours. */
static __inline int ScriptEngine_ProcessBranchParam2KillInline(MissionInstruction* pInstruction, int currentPC)
{
    int threadId;
    int threadIdx;
    int param2;

    if (pInstruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    threadId = g_CurrentScriptThreadId;
    threadIdx = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[threadIdx] = 1;
    param2 = pInstruction->param2;
    if (param2 == -1)
    {
        ScriptThread_Deactivate(threadId);
        g_ScriptThreadInstructionPtrs[threadIdx] = 0;
        g_ScriptThreadFlags[threadId] = 0;
        g_ScriptThreadTimers[threadIdx] = 0;
        g_ScriptThreadBoundTriggerIdx[threadIdx] = 0;
        g_ScriptThreadHandles[threadId] = -1;
        return 0;
    }
    else if (param2)
    {
        return g_ScriptEntryPointTable[param2];
    }
    else
    {
        return currentPC + 1;
    }
}

//----- (004778E0) --------------------------------------------------------
void ScriptCmd_Crane()
{
    ScriptObjectEntry* entry;
    int32_t vehicleId;
    VehicleEntityMaster* vehicle;
    LevelCrane* crane;
    int16_t targetVehicleHandle;
    int32_t damage;
    ExportVehicleListEntry* exportEntry;
    int32_t grabbedVehicleId;
    int32_t duplicates;
    int32_t score;
    MissionInstruction* instruction;
    int32_t threadId;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    switch (g_ScriptThreadExecState[g_CurrentScriptThreadId])
    {
    case 1:
        if (Player_GetLastVehicleInteractionState(g_ScriptParentThreadId))
        {
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            return;
        }
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        vehicleId = Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId);
        if (!Crane_IsVehicleInDropZone(vehicleId, g_ParsedCoordX >> 6, g_ParsedCoordY >> 6, g_ParsedCoordZ >> 6))
        {
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            return;
        }
        vehicle = Vehicle_GetFromId(vehicleId);
        if (vehicle->model_id != 4 && vehicle->model_id != 32)
        {
            if (vehicle->wheelbase_total_length < -64)
            {
                HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_CraneLong));
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                return;
            }
            if (vehicle->spawnAIPhase)
            {
                HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_CraneNoBomb));
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                return;
            }
            crane = Crane_GetCrane(entry->objectType);
            g_ScriptParsedArgs[0] = -2;
            if (crane->exportListId > -1)
            {
                Crane_GetExportListEntry(crane->exportListId);
                targetVehicleHandle = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId)->targetVehicleHandle;
                if (targetVehicleHandle > -1)
                {
                    g_ScriptParsedArgs[0] = Crane_ValidateVehicleMatchesExportList(targetVehicleHandle, crane->exportListId);
                    if (g_ScriptParsedArgs[0] == 1)
                        g_ScriptParsedArgs[0] = -2;
                }
            }
            if (crane->craneState != 7
                && crane->craneState != 8
                && !Crane_ValidateYardIntegrity(entry->objectType, vehicle->vehicle_id))
            {
                crane->craneState = 10;
                g_ScriptThreadExecState[g_CurrentScriptThreadId] = 4;
                return;
            }
            switch (Crane_TryAssignVehicle(entry->objectType, vehicleId))
            {
            case 0:
                if (g_ScriptParsedArgs[0] == -2 || g_ScriptParsedArgs[0] == 1)
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane0));
                else
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane5));
                g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
                return;
            case 1:
                HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane1));
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                return;
            case 2:
                if (!strstr(GetLanguageTextString(s_Key_Crane2), HUD_GetDispatchGlobalTextBuffer()))
                {
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane2));
                    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                }
                return;
            case 3:
                if (!strstr(GetLanguageTextString(s_Key_Crane3), HUD_GetDispatchGlobalTextBuffer()))
                {
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane3));
                    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                }
                return;
            case 4:
                if (!strstr(HUD_GetDispatchGlobalTextBuffer(), GetLanguageTextString(s_Key_Crane4)))
                {
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_Crane4));
                    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                }
                return;
            default:
                return;
            }
        }
        else
        {
            HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_CraneNopolice));
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        return;
    case 3:
        break;
    default:
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    crane = Crane_GetCrane(entry->objectType);
    if (crane->craneState == 7)
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    if (crane->craneState != 3)
        return;
    damage = Vehicle_GetDamagePercentage(crane->grabbedVehicleId);
    if (damage >= 100)
    {
        HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_CraneWreck));
        ScriptEngine_ApplyParam2KillBranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    if (crane->exportListId > -1)
    {
        exportEntry = Crane_GetExportListEntry(crane->exportListId);
        ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
        if (Crane_ValidateVehicleMatchesExportList(crane->grabbedVehicleId, crane->exportListId) != -1)
        {
            if (exportEntry->requiredCount > 0 && exportEntry->requiredCount == exportEntry->deliveredCount)
            {
                ++exportEntry->deliveredCount;
                HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_9001));
                Script_AwardScore(&g_MissionScriptTable[exportEntry->scriptInstructionIdx]);
                crane->exportListId = -1;
                return;
            }
            ++exportEntry->deliveredCount;
            if (exportEntry->requiredCount - exportEntry->deliveredCount == 1)
                HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_9000));
            return;
        }
    }
    grabbedVehicleId = crane->grabbedVehicleId;
    duplicates = Crane_CountDuplicateCrushedModels(grabbedVehicleId, crane);
    if (duplicates > 0)
    {
        if (duplicates == 1)
            HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_DuplicateModel));
        else
            HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_Key_DuplicateModels));
    }
    score = (100 - damage) * Vehicle_GetBaseExportValue(grabbedVehicleId, entry->objectType) / 100 / (duplicates + 1);
    if (score < 1000)
        score = 1000;
    Player_AddScore(g_ScriptParentThreadId, score, 100, 100, 100, 0);
    instruction = &g_MissionScriptTable[g_ScriptInstructionPtr];
    if (instruction->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    threadId = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[threadId] = 1;
    if (instruction->param2 == -1)
    {
        ScriptThread_KillInline(threadId);
        g_ScriptInstructionPtr = 0;
        g_ScriptThreadHandles[threadId] = -1;
    }
    else if (instruction->param2)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instruction->param2];
    }
    else
    {
        g_ScriptInstructionPtr++;
    }
    sprintf(g_szStringScratchpad,
        GetLanguageTextString(damage == 0 ? s_Key_CraneExcellent : g_CraneVehicleTokens[damage / 25]),
        score);
    HUD_TriggerDispatchNotification(1, g_szStringScratchpad);
}

//----- (00478760) --------------------------------------------------------
void Script_GetCommandTargetTransform(int* outTileX, int* outTileY, int16_t* outAngle)
{
    *outTileX = g_ScriptTransformCommandParamX;
    *outTileY = g_ScriptTransformCommandParamY;
    *outAngle = g_ScriptTransformCommandParamAngle;
}

//----- (00478790) --------------------------------------------------------
void ScriptCmd_Park()
{
    int v0; // ecx
    int16_t LastVehiclePoolIndex; // ax
    int v2; // edi
    VehicleEntityMaster* v3; // esi
    PedEntityStruct* v4; // ebx
    ScriptObjectEntry* v5; // ebp
    int v6; // eax
    TrackingTargetContext* TrackingFromVehicle; // esi
    int v8; // ebx
    int v9; // edi
    int param3; // eax
    ScriptEntity* v11; // eax
    int v13; // eax
    int v14; // ecx
    PedEntityStruct* v15; // eax
    int v16; // ecx
    int v17; // eax
    int v18; // ecx
    PedEntityStruct* v19; // eax
    int v20; // eax
    int v21; // ecx
    PedEntityStruct* v22; // eax
    int v23; // ecx
    int v24; // eax
    int v25; // ecx
    PedEntityStruct* v26; // eax
    int v27; // ecx
    int v28; // eax
    VehicleEntityMaster* v29; // edi
    int32_t CardinalDirection; // eax
    int v31; // edx
    int v32; // eax
    uint16_t k_CardinalAngleTable[4]; // [esp+10h] [ebp-8h]

    k_CardinalAngleTable[0] = 0;
    k_CardinalAngleTable[1] = 768;
    k_CardinalAngleTable[2] = 512;
    v0 = g_PlayerParkedVehicleTable[g_ScriptParentThreadId];
    k_CardinalAngleTable[3] = 256;
    if (v0 == -1 && Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) == VINTERACTION_STATE_DRIVING)
    {
        LastVehiclePoolIndex = Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId);
        v2 = LastVehiclePoolIndex;
        v3 = Vehicle_GetFromId(v2);
        g_PlayerParkedVehicleTable[g_ScriptParentThreadId] = v2;
        Vehicle_SetAutomatedParkingMode(v2);
        goto LABEL_10;
    }
    if (g_PlayerParkedVehicleTable[g_ScriptParentThreadId] > -1
        && (g_ScriptThreadExecState[g_CurrentScriptThreadId] >= 3
            || Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) == VINTERACTION_STATE_COORDINATES_03
            && Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) == VINTERACTION_STATE_DRIVING
            || Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId) == g_PlayerParkedVehicleTable[g_ScriptParentThreadId]))
    {
        v3 = Vehicle_GetFromId(g_PlayerParkedVehicleTable[g_ScriptParentThreadId]);
    LABEL_10:
        v4 = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        v5 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        v6 = g_ScriptThreadExecState[g_CurrentScriptThreadId];
        switch (v6)
        {
        case 1:
            v3->is_handbrake_active = 1;
            v3->currentVelocitySigned = 5;
            v3->is_emergency_braking = 0;
            TrackingFromVehicle = Vehicle_GetTrackingFromVehicle(v3->vehicle_id);
            if (Player_GetVehicleInteractionState(g_ScriptParentThreadId) != VINTERACTION_STATE_COORDINATES_03)
            {
                v8 = TrackingFromVehicle->world_pos_x >> 22;
                v9 = TrackingFromVehicle->world_pos_y >> 22;
                param3 = g_MissionScriptTable[g_ScriptInstructionPtr].param3;
                if (param3 > 0)
                {
                    ScriptEntity_ResolveLocation(
                        param3,
                        &g_ParsedCoordX,
                        &g_ParsedCoordY,
                        &g_ParsedCoordZ,
                        &g_ParsedScriptHeading);
                    if (v8 == g_ParsedCoordX && v9 == g_ParsedCoordY)
                        Player_WarpToCoordinates(
                            TrackingFromVehicle->world_pos_x,
                            TrackingFromVehicle->world_pos_y,
                            TrackingFromVehicle->world_pos_z_delta,
                            g_ScriptParentThreadId);
                    ScriptEntity_ResolveLocation(
                        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
                        &g_ParsedCoordX,
                        &g_ParsedCoordY,
                        &g_ParsedCoordZ,
                        &g_ParsedScriptHeading);
                }
                else
                {
                    if (g_ScriptThreadHandles[g_CurrentScriptThreadId] != -1)
                    {
                        v11 = LiveScriptTrigger_GetFromId(g_ScriptThreadHandles[g_CurrentScriptThreadId]);
                        if (v11->sectorGridX - v11->packedConfigD <= v8
                            && v11->sectorGridX + v11->packedConfigD >= v8
                            && v11->sectorGridY - v11->packedConfigD <= v9
                            && v11->sectorGridY + v11->packedConfigD >= v9)
                        {
                            Player_WarpToCoordinates(
                                TrackingFromVehicle->world_pos_x,
                                TrackingFromVehicle->world_pos_y,
                                TrackingFromVehicle->world_pos_z_delta,
                                g_ScriptParentThreadId);
                        }
                    }
                }
            }
            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
            break;
        case 2:
            v13 = 64;
            if (v3->wheelbase_total_length < -64)
                v13 = 128;
            switch (g_MissionScriptTable[g_ScriptInstructionPtr].param4)
            {
            case 0:
                if (g_ParsedCoordY - v13 / 2 + 64 > v3->physics_state.worldY >> 16
                    && (g_ParsedCoordY >> 6) - 3 < v3->physics_state.worldY >> 22)
                {
                    v14 = v3->physics_state.worldX >> 16;
                    if (g_ParsedCoordX - 64 <= v14 && g_ParsedCoordX + 64 >= v14)
                    {
                        if (Vehicle_GetCardinalDirection(v3->vehicle_id) != 2)
                        {
                            if (v3->currentVelocitySigned < 5)
                                v3->currentVelocitySigned = 5;
                            v3->current_applied_force = 0;
                            v3->is_emergency_braking = 0;
                            v3->is_handbrake_active = 1;
                            v3->is_input_locked = 1;
                        }
                        else
                        {
                            v3->currentVelocitySigned = -5;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                        }
                        v15 = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
                        if (v3->currentDriverEntityHandle == g_ScriptTrackerTargetNodeId || v15->ai_role == PED_AI_ROLE_DRIVER)
                        {
                            g_ParsedCoordY += 74;
                            g_ParsedCoordX += 32;
                            g_ScriptTransformCommandParamX = g_ParsedCoordX;
                            g_ScriptTransformCommandParamY = g_ParsedCoordY;
                            g_ScriptTransformCommandParamAngle = k_CardinalAngleTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
                            Player_OnVehicleToggleButtonPressed(g_ScriptParentThreadId);
                            v17 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v17] = v3->vehicle_id;
                        }
                        else
                        {
                            v16 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v16] = v3->vehicle_id;
                        }
                    }
                }
                break;
            case 1:
                if (v13 / 2 + g_ParsedCoordX < v3->physics_state.worldX >> 16
                    && (g_ParsedCoordX >> 6) + 3 > v3->physics_state.worldX >> 22)
                {
                    v18 = v3->physics_state.worldY >> 16;
                    if (g_ParsedCoordY - 64 <= v18 && g_ParsedCoordY + 64 >= v18)
                    {
                        if (Vehicle_GetCardinalDirection(v3->vehicle_id) != 4)
                        {
                            if (v3->currentVelocitySigned < 5)
                                v3->currentVelocitySigned = 5;
                            v3->is_emergency_braking = 0;
                            v3->residual_impulse_magnitude = 0.0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                            v3->is_input_locked = 1;
                        }
                        else
                        {
                            v3->currentVelocitySigned = -5;
                            v3->residual_impulse_magnitude = 0.0;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                        }
                        v19 = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
                        if (v3->currentDriverEntityHandle == g_ScriptTrackerTargetNodeId || v19->ai_role == PED_AI_ROLE_DRIVER)
                        {
                            g_ParsedCoordX -= 10;
                            g_ParsedCoordY += 32;
                            g_ScriptTransformCommandParamX = g_ParsedCoordX;
                            g_ScriptTransformCommandParamY = g_ParsedCoordY;
                            g_ScriptTransformCommandParamAngle = k_CardinalAngleTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
                            Player_OnVehicleToggleButtonPressed(g_ScriptParentThreadId);
                            v20 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v20] = v3->vehicle_id;
                        }
                    }
                }
                break;
            case 2:
                if (v13 / 2 + g_ParsedCoordY < v3->physics_state.worldY >> 16
                    && (g_ParsedCoordY >> 6) + 3 > v3->physics_state.worldY >> 22)
                {
                    v21 = v3->physics_state.worldX >> 16;
                    if (g_ParsedCoordX - 64 <= v21 && g_ParsedCoordX + 64 >= v21)
                    {
                        if (Vehicle_GetCardinalDirection(v3->vehicle_id) != 1)
                        {
                            if (v3->currentVelocitySigned < 5)
                                v3->currentVelocitySigned = 5;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                            v3->is_input_locked = 1;
                        }
                        else
                        {
                            v3->currentVelocitySigned = -5;
                            v3->residual_impulse_magnitude = 0.0;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                        }
                        v22 = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
                        if (v3->currentDriverEntityHandle == g_ScriptTrackerTargetNodeId || v22->ai_role == PED_AI_ROLE_DRIVER)
                        {
                            g_ParsedCoordY -= 10;
                            g_ParsedCoordX += 32;
                            g_ScriptTransformCommandParamX = g_ParsedCoordX;
                            g_ScriptTransformCommandParamY = g_ParsedCoordY;
                            g_ScriptTransformCommandParamAngle = k_CardinalAngleTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
                            Player_OnVehicleToggleButtonPressed(g_ScriptParentThreadId);
                            v24 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v24] = v3->vehicle_id;
                        }
                        else
                        {
                            v23 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v23] = v3->vehicle_id;
                        }
                    }
                }
                break;
            case 3:
                if (g_ParsedCoordX - v13 / 2 + 64 > v3->physics_state.worldX >> 16
                    && (g_ParsedCoordX >> 6) - 3 < v3->physics_state.worldX >> 22)
                {
                    v25 = v3->physics_state.worldY >> 16;
                    if (g_ParsedCoordY - 64 <= v25 && g_ParsedCoordY + 64 >= v25)
                    {
                        if (Vehicle_GetCardinalDirection(v3->vehicle_id) != 8)
                        {
                            if (v3->currentVelocitySigned < 5)
                                v3->currentVelocitySigned = 5;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                            v3->is_input_locked = 1;
                        }
                        else
                        {
                            v3->currentVelocitySigned = -5;
                            v3->is_emergency_braking = 0;
                            v3->current_applied_force = 0;
                            v3->is_handbrake_active = 1;
                        }
                        v26 = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
                        if (v3->currentDriverEntityHandle == g_ScriptTrackerTargetNodeId || v26->ai_role == PED_AI_ROLE_DRIVER)
                        {
                            g_ParsedCoordX += 74;
                            g_ParsedCoordY += 32;
                            g_ScriptTransformCommandParamX = g_ParsedCoordX;
                            g_ScriptTransformCommandParamY = g_ParsedCoordY;
                            g_ScriptTransformCommandParamAngle = k_CardinalAngleTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
                            Player_OnVehicleToggleButtonPressed(g_ScriptParentThreadId);
                            v28 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v28] = v3->vehicle_id;
                        }
                        else
                        {
                            v27 = g_ScriptParentThreadId;
                            ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                            g_PlayerParkedVehicleTable[v27] = v3->vehicle_id;
                        }
                    }
                }
                break;
            default:
                return;
            }
            break;
        case 3:
            v29 = Vehicle_GetFromId(g_PlayerParkedVehicleTable[g_ScriptParentThreadId]);
            CardinalDirection = Vehicle_GetCardinalDirection(v29->vehicle_id);
            switch (g_MissionScriptTable[g_ScriptInstructionPtr].param4)
            {
            case 0:
                if (v29->physics_state.worldY >> 16 > g_ParsedCoordY + 64
                    && (int32_t)(v29->physics_state.worldX & 0xFFC0FFFF) >> 16 == (g_ParsedCoordX & ~0x3F))
                {
                    if (CardinalDirection != 1)
                    {
                        v29->currentVelocitySigned = 10;
                        v29->is_input_locked = 1;
                    }
                    else
                    {
                        v29->currentVelocitySigned = -10;
                    }
                }
                g_ParsedCoordY -= 10;
                g_ParsedCoordX += 32;
                break;
            case 1:
                if (v29->physics_state.worldX >> 16 < g_ParsedCoordX
                    && (g_ParsedCoordX >> 6) - 3 < v29->physics_state.worldX >> 22)
                {
                    v31 = v29->physics_state.worldY >> 22;
                    if ((g_ParsedCoordY >> 6) - 1 <= v31 && (g_ParsedCoordY >> 6) + 1 >= v31)
                    {
                        if (CardinalDirection != 8)
                        {
                            v29->currentVelocitySigned = 10;
                            v29->is_input_locked = 1;
                        }
                        else
                        {
                            v29->currentVelocitySigned = -10;
                        }
                    }
                }
                v32 = g_ParsedCoordX + 74;
                goto LABEL_108;
            case 2:
                if (v29->physics_state.worldY >> 16 < g_ParsedCoordY
                    && (int32_t)(v29->physics_state.worldX & 0xFFC0FFFF) >> 16 == (g_ParsedCoordX & ~0x3F))
                {
                    if (CardinalDirection != 2)
                    {
                        v29->currentVelocitySigned = 10;
                        v29->is_input_locked = 1;
                    }
                    else
                    {
                        v29->currentVelocitySigned = -10;
                    }
                }
                g_ParsedCoordY += 74;
                g_ParsedCoordX += 32;
                break;
            case 3:
                if (v29->physics_state.worldX >> 16 > g_ParsedCoordX + 64
                    && (int32_t)(v29->physics_state.worldY & 0xFFC0FFFF) >> 16 == (g_ParsedCoordY & ~0x3F))
                {
                    if (CardinalDirection != 4)
                    {
                        v29->currentVelocitySigned = 10;
                        v29->is_input_locked = 1;
                        v29->is_emergency_braking = 0;
                        v29->current_applied_force = 0;
                    }
                    else
                    {
                        v29->currentVelocitySigned = -10;
                    }
                }
                v32 = g_ParsedCoordX - 10;
            LABEL_108:
                g_ParsedCoordY += 32;
                g_ParsedCoordX = v32;
                break;
            default:
                break;
            }
            if (v4->ai_role != PED_AI_ROLE_DRIVER)
            {
                Barrier_TriggerCloseSequence(v5->objectType);
                v29->currentVelocitySigned = 0;
                v29->is_emergency_braking = 1;
                v29->current_applied_force = 0;
                v29->is_input_locked = 0;
                ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
                v29->scriptObjectType = -1;
                Alarm_Register(10, 0, v29->vehicle_id + 200);
                g_PlayerParkedVehicleTable[g_ScriptParentThreadId] = -1;
                Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                    &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                Player_RestoreCachedInteraction(g_ScriptParentThreadId);
                Player_SnapToVehicle(g_ScriptParentThreadId);
            }
            break;
        }
    }
}

//----- (00479450) --------------------------------------------------------
void ScriptCmd_PointArrow()
{
    int32_t scriptVarId; // eax

    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    if (scriptVarId == -1)
    {
        HUD_DisableObjectiveArrow();
    }
    else
    {
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        if (!(g_ParsedCoordX % 64) && !(g_ParsedCoordY % 64))
        {
            g_ParsedCoordX += 32;
            g_ParsedCoordY += 32;
        }
        HUD_EnableObjectiveArrow(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ);
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (00479610) --------------------------------------------------------
void ScriptCmd_PointRedArrow()
{

    if (Player_IsLocalPlayer(g_ScriptParentThreadId))
    {
        if (g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId == -1)
        {
            HUD_DisableObjectiveArrow();
        }
        else
        {
            ScriptEntity_ResolveLocation(
                g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
                &g_ParsedCoordX,
                &g_ParsedCoordY,
                &g_ParsedCoordZ,
                &g_ParsedScriptHeading);
            if (!(g_ParsedCoordX % 64) && !(g_ParsedCoordY % 64))
            {
                g_ParsedCoordX += 32;
                g_ParsedCoordY += 32;
            }
            Script_SetSecondaryArrowToCoordinates(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ);
        }
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (004797E0) --------------------------------------------------------
void ScriptCmd_DropItemOnTileCenter()
{
    ScriptObjectEntry* entry;

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    entry->objectType = Object_SpawnAtTile(
        g_ParsedCoordX + 32,
        g_ParsedCoordY + 32,
        g_ParsedCoordZ,
        entry->objectType,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    if (!entry->configObj.auxFlags)
        g_TrackedScriptStaticObjectsList[g_TrackedScriptStaticObjectsCount++] = entry->objectType;
    entry->scriptOpcode = SCRIPT_DECL_OBJECT;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline int32_t Script_FindEntryPointIndexInline(int32_t instructionPtr)
{
    int32_t i;

    for (i = 0; i < 65536; ++i)
    {
        if (g_ScriptEntryPointTable[i] == instructionPtr)
            return i;
    }
    return -1;
}

//----- (004799C0) --------------------------------------------------------
void ScriptCmd_CreatePed()
{
    int v0; // eax
    ScriptObjectEntry* v1; // esi
    int objectType; // eax
    int scoreAmount; // eax
    int16_t v4; // ax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    v1 = &g_ScriptObjectsRegistry[v0];
    objectType = g_ScriptObjectsRegistry[v0].objectType;
    if (objectType < 21 || objectType > 46)
    {
        switch (objectType)
        {
        case 0:
            v4 = Ped_SpawnBasicStationary(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
            goto LABEL_37;
        case 1:
            v4 = Ped_SpawnArmedGuard(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 2:
            v4 = Ped_SpawnVehiclePassengerEntry(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 3:
            sys_FatalEngineError(ERR_HAMILTONS_NO_LONGER_EXIST, 255, Script_FindEntryPointIndexInline(g_ScriptInstructionPtr));
            goto LABEL_38;
        case 4:
            v4 = Ped_SpawnWalkingPed(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
            goto LABEL_37;
        case 5:
            v4 = Ped_SpawnUnarmedFollower(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 6:
            v4 = Ped_SpawnAggressiveNpc(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
            goto LABEL_37;
        case 7:
            v4 = Ped_SpawnEscortVIP(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 8:
            v4 = Ped_SpawnArmedCompanion(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 9:
            v4 = Ped_SpawnStationaryNPC(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
            goto LABEL_37;
        case 10:
            v4 = Ped_SpawnFastWanderingPed(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
            goto LABEL_37;
        case 11:
            v4 = Ped_SpawnArmedSpecialCompanion(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 12:
            v4 = Ped_SpawnArmedStationarySentry(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                v1->firstParsedArg,
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
            goto LABEL_37;
        case 14:
            v4 = Ped_SpawnSpecialRailOrVehicleDriver(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, v1->firstParsedArg);
        LABEL_37:
            v1->objectType = v4;
            goto LABEL_38;
        default:
            goto LABEL_38;
        }
    }
    scoreAmount = g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount;
    g_ScriptParsedArgs[1] = scoreAmount;
    if (scoreAmount >= 0)
        g_ScriptParsedArgs[1] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scoreAmount]].objectType;
    switch (v1->objectType)
    {
    case 0x15:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            21);
        goto LABEL_37;
    case 0x16:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            22);
        goto LABEL_37;
    case 0x17:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            23);
        goto LABEL_37;
    case 0x18:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            24);
        goto LABEL_37;
    case 0x19:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            25);
        goto LABEL_37;
    case 0x1A:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            26);
        goto LABEL_37;
    case 0x29:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            41);
        goto LABEL_37;
    case 0x2A:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            42);
        goto LABEL_37;
    case 0x2B:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            43);
        goto LABEL_37;
    case 0x2C:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            44);
        goto LABEL_37;
    case 0x2D:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            45);
        goto LABEL_37;
    case 0x2E:
        v4 = Ped_SpawnGangMember(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            v1->firstParsedArg,
            g_ScriptParsedArgs[1],
            46);
        goto LABEL_37;
    default:
        break;
    }
LABEL_38:
    if (v1->objectType == -1)
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        Ped_SetRemapAndPalette(v1->objectType, g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        if (!v1->configObj.auxFlags)
            g_TrackedScriptPedsList[g_TrackedScriptPedsCount++] = v1->objectType;
        v1->scriptOpcode = SCRIPT_DECL_LIVE_PED;
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

static __inline void Script_UnregisterTrackedObjectInline(int32_t objectHandle)
{
    int32_t index;
    int32_t count;
    int32_t* entry;

    index = 0;
    if (g_TrackedScriptStaticObjectsCount > 0)
    {
        entry = g_TrackedScriptStaticObjectsList;
        do
        {
            if (*entry == objectHandle)
            {
                g_TrackedScriptStaticObjectsList[index] = -1;
                count = g_TrackedScriptStaticObjectsCount;
                for (; index < count; ++index)
                    g_TrackedScriptStaticObjectsList[index] = g_TrackedScriptStaticObjectsList[index + 1];
                g_TrackedScriptStaticObjectsList[index] = -1;
                --g_TrackedScriptStaticObjectsCount;
                break;
            }
            ++entry;
            ++index;
        } while (g_TrackedScriptStaticObjectsCount > index);
    }
}

//----- (0047A210) --------------------------------------------------------
void ScriptCmd_DeleteItem()
{
    ScriptObjectEntry* entry;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    if (entry->objectType > -1)
    {
        GlobalObject_DestroyInstance(entry->objectType);
        entry->scriptOpcode = SCRIPT_DECL_DESTROYED_OBJECT;
        Script_UnregisterTrackedObjectInline(entry->objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047A4A0) --------------------------------------------------------
void ScriptCmd_CreateCar()
{
    int32_t scriptVarId;
    ScriptObjectEntry* entry;
    int32_t vehicleId;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* driver;
    int32_t i;
    int32_t scoreAmount;
    int32_t v11;
    MissionInstruction* v12;
    int32_t v13;

    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    vehicleId = Vehicle_SpawnAmbientOnTile(
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6,
        entry->objectType,
        entry->firstParsedArg,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    if (vehicleId > -1)
    {
        Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, vehicleId, entry->objectType, entry->firstParsedArg);
        entry->objectType = vehicleId;
        vehicle = Vehicle_GetFromId(vehicleId);
        vehicle->currentDriverEntityHandle = vehicle->vehicle_id + 200;
        vehicle->scriptObjectType = scriptVarId;
        vehicle->entity_type = 0;
        driver = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
        driver->healthPercent = 100;
        driver->likelyFactionId = 0;
        Script_SetupMissionDriverInline(driver->entity_id, vehicle->vehicle_id);
        if (!entry->configObj.auxFlags)
            g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
        if (vehicle->model_id == 41 || vehicle->model_id == 3)
            Driver_SpawnForVehicle(vehicle);
        if (vehicle->model_id == 47)
            Vehicle_InitializeSpawnHealth(vehicleId, 3);
        entry->scriptOpcode = SCRIPT_DECL_CAR;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047A810) --------------------------------------------------------
void ScriptCmd_DisplayPagerBrief()
{
    int32_t param3; // eax
    int32_t v1; // edx
    MissionInstruction* v2; // ecx
    int32_t param2; // eax
    int16_t v6; // ax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    param3 = g_MissionScriptTable[g_ScriptInstructionPtr].param3;
    if (param3 < 0)
    {
        g_ScriptParsedArgs[0] = 0;
        g_ScriptParsedArgs[1] = -param3;
    }
    else
    {
        g_ScriptParsedArgs[1] = -1;
        g_ScriptParsedArgs[0] = param3;
    }
    HUD_DisplayBriefingMessagePager(
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount,
        g_ScriptParentThreadId);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047A970) --------------------------------------------------------
void ScriptCmd_Ped_SendTo()
{
    PedEntityStruct* v0; // esi

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    v0 = Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]].objectType);
    v0->spriteRemap = 25;
    v0->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v0->driverActionMode = ACTION_MODE_NORMAL;
    v0->combatState = COMBAT_STATE_NONE;
    v0->physics.angle = Math_Atan2_FixedPoint(
        (g_ParsedCoordY << 16) - v0->physics.worldY,
        (g_ParsedCoordX << 16) - v0->physics.worldX);
    v0->sourceX = g_ParsedCoordX << 16;
    v0->sourceY = g_ParsedCoordY << 16;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047AB60) --------------------------------------------------------
void ScriptCmd_CheckCharAtLocation()
{
    PedEntityStruct* ped;

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    ped = Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]].objectType);
    if (Ped_CheckTileProximity(ped->entity_id, g_ParsedCoordX >> 6, g_ParsedCoordY >> 6, g_ParsedCoordZ >> 6, 0) == 1)
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        ScriptEngine_ApplyParam2BranchInline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047AD20) --------------------------------------------------------
void ScriptCmd_OrderCharacterEnterCarAsPassenger()
{
    PedEntityStruct* ped;
    ScriptObjectEntry* passenger;
    ScriptObjectEntry* car;

    if (!Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].param4))
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        passenger = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]];
        ped = Pedestrian_GetFromId(passenger->objectType);
        car = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        Pedestrian_AssignPassengerBoarding(ped, car->objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047AF90) --------------------------------------------------------
void ScriptCmd_IsPedPassenger()
{
    int32_t v0; // edx
    MissionInstruction* v1; // ecx
    int32_t v2; // edi
    int32_t param3; // eax
    int16_t v5; // ax
    int32_t i; // edx
    int32_t scoreAmount; // eax
    int32_t v8; // edx
    MissionInstruction* v9; // ecx
    int32_t param2; // eax
    int16_t v11; // ax

    if (!(int16_t)Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId))
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else if (Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType)->ai_role == (PED_AI_ROLE_PASSENGER))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047B1E0) --------------------------------------------------------
void ScriptCmd_DoRepo()
{
    ScriptObjectEntry* entry;
    ScriptObjectEntry* passenger;
    PedEntityStruct* ped;
    VehicleEntityMaster* vehicle;
    int32_t i;
    int32_t scoreAmount;
    int32_t v2;

    if (Ped_IsPlayerDrivingVehicle(
        g_ScriptTrackerTargetNodeId,
        g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0
        && --g_MissionScriptTable[g_ScriptInstructionPtr].param4 == 0)
    {
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        passenger = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[entry->firstParsedArg]];
        ScriptEntity_ResolveLocation(
            entry->firstParsedArg,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        passenger->objectType = Ped_SpawnVehiclePassengerEntry(
            g_ParsedCoordX,
            g_ParsedCoordY,
            g_ParsedCoordZ,
            entry->objectType);
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 2;
    }
    else if (g_ScriptThreadExecState[g_CurrentScriptThreadId] == 2)
    {
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        ped = Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[entry->firstParsedArg]].objectType);
        if (ped->activeState < PED_STATE_CLIMB_INTO_CAR_1)
        {
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            vehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
            vehicle->is_handbrake_active = 0;
        }
    }
}

//----- (0047B460) --------------------------------------------------------
void ScriptCmd_WaitForExportList()
{
    ScriptObjectEntry* v0; // esi
    int16_t v1; // ax
    ExportVehicleListEntry* ExportListEntry; // eax
    int32_t v3; // edx
    MissionInstruction* v4; // ecx
    int32_t v5; // edi
    int32_t v6; // esi
    int32_t param2; // eax

    v0 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    v1 = g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (v1 == 1)
    {
        ExportListEntry = Crane_GetExportListEntry(v0->objectType);
        ExportListEntry->scriptInstructionIdx = g_ScriptInstructionPtr;
        Crane_LinkExportList(ExportListEntry->entryId, v0->objectType);
        ++g_ScriptThreadExecState[g_CurrentScriptThreadId];
    }
    else if (v1 == 2 && ExportList_IsCompleted(v0->objectType))
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047B5C0) --------------------------------------------------------
void ScriptCmd_StartModel()
{
    ScriptObjectEntry* entry;
    ScriptObjectEntry* data;
    int32_t* pSlot;
    PedEntityStruct* ped;
    VehicleEntityMaster* oldVehicle;
    VehicleEntityMaster* newVehicle;
    ScriptObjectRegisterIndex registerIdx;
    int32_t value;
    int32_t state;
    int32_t timer;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    if (!g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount)
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    entry->firstParsedArg = ScriptObject_FindFreeSlotInline();
    pSlot = &entry->firstParsedArg;

    ped = Pedestrian_GetFromId(Player_GetPedHandle(g_ScriptParentThreadId));
    if (ped->ai_role == PED_AI_ROLE_ARRESTED || ped->ai_role != PED_AI_ROLE_DRIVER
        || Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId) != ped->targetVehicleHandle
        || ped->occupant_anim_state == 1)
        return;

    value = Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId);
    data = &g_ScriptObjectsRegistry[*pSlot];
    data->scriptOpcode = SCRIPT_DECL_STORED_DATA;
    registerIdx = SCRIPT_OBJ_REG_1;
    switch (registerIdx) // inlined ScriptObject_StoreData
    {
    case SCRIPT_OBJ_REG_0:
        data->configObj.worldY = value;
        break;
    case SCRIPT_OBJ_REG_1:
        data->configObj.worldZ = value;
        break;
    case SCRIPT_OBJ_REG_2:
        data->configObj.config.worldZ = value;
        break;
    case SCRIPT_OBJ_REG_3:
        data->objectType = value;
        break;
    case SCRIPT_OBJ_REG_4:
        data->firstParsedArg = value;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_LOCATION_IN_STORE_DATA, 427, registerIdx);
    }
    state = Player_GetLastVehicleInteractionState(g_ScriptParentThreadId);
    data = &g_ScriptObjectsRegistry[*pSlot];
    data->scriptOpcode = SCRIPT_DECL_STORED_DATA;
    registerIdx = SCRIPT_OBJ_REG_0;
    switch (registerIdx) // inlined ScriptObject_StoreData
    {
    case SCRIPT_OBJ_REG_0:
        data->configObj.worldY = state;
        break;
    case SCRIPT_OBJ_REG_1:
        data->configObj.worldZ = state;
        break;
    case SCRIPT_OBJ_REG_2:
        data->configObj.config.worldZ = state;
        break;
    case SCRIPT_OBJ_REG_3:
        data->objectType = state;
        break;
    case SCRIPT_OBJ_REG_4:
        data->firstParsedArg = state;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_LOCATION_IN_STORE_DATA, 427, registerIdx);
    }
    oldVehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
    oldVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
    oldVehicle->entity_type = 0;
    g_ScriptParsedArgs[0] = oldVehicle->binned_heading_axis;
    g_ScriptParsedArgs[1] = oldVehicle->physics_state.angle;
    Vehicle_SetDoorsLocked(oldVehicle->vehicle_id);
    Vehicle_SetAutomatedParkingMode(oldVehicle->vehicle_id);
    ScriptObject_StoreData(*pSlot, SCRIPT_OBJ_REG_2, Player_GetWantedPoints(g_ScriptParentThreadId));
    entry->objectType = Vehicle_SpawnAmbientAtCoordinates(
        oldVehicle->physics_state.worldX,
        oldVehicle->physics_state.worldY,
        g_ParsedCoordZ >> 6,
        47,
        g_ParsedScriptHeading >> 6,
        0);
    if (entry->objectType == -1)
    {
        ScriptEngine_ApplyParam3KillBranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    entry->configObj.worldY = oldVehicle->physics_state.worldX >> 16;
    entry->configObj.worldZ = oldVehicle->physics_state.worldY >> 16;
    newVehicle = Vehicle_GetFromId(entry->objectType);
    newVehicle->binned_heading_axis = g_ScriptParsedArgs[0];
    newVehicle->physics_state.angle = g_ScriptParsedArgs[1];
    Vehicle_InitializeRuntimeState(entry->objectType);
    Vehicle_InitializeSpawnHealth(entry->objectType, 3);
    newVehicle->entity_type = 0;
    Player_SetLastVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, entry->objectType);
    Player_SetTargetVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, entry->objectType);
    Vehicle_AssignPlayerDriver(entry->objectType, g_ScriptParentThreadId);
    timer = ScriptObject_RetrieveDataInline(*pSlot, SCRIPT_OBJ_REG_1);
    Player_SetUnarrestableTimer(g_ScriptParentThreadId, timer);
    --g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount;
    ScriptEngine_ApplyParam2KillBranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline int32_t ScriptObject_RetrieveDataInline(int32_t objectIdx, ScriptObjectRegisterIndex registerIdx)
{
    ScriptObjectEntry* entry;
    int32_t result = 0;

    entry = &g_ScriptObjectsRegistry[objectIdx];
    switch (registerIdx)
    {
    case SCRIPT_OBJ_REG_0:
        result = entry->configObj.worldY;
        break;
    case SCRIPT_OBJ_REG_1:
        result = entry->configObj.worldZ;
        break;
    case SCRIPT_OBJ_REG_2:
        result = entry->configObj.config.worldZ;
        break;
    case SCRIPT_OBJ_REG_3:
        result = entry->objectType;
        break;
    case SCRIPT_OBJ_REG_4:
        result = entry->firstParsedArg;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_LOCATION_IN_RETRIEVE_DATA, 428, registerIdx);
    }
    return result;
}

//----- (0047BB90) --------------------------------------------------------
void ScriptCmd_UpdateModelTransformation()
{
    int32_t entryPc;
    PedEntityStruct* ped;
    ScriptObjectEntry* entry;
    int32_t vehicleId;
    VehicleEntityMaster* vehicle;
    VehicleEntityMaster* source;
    int32_t* entryVarId;
    int32_t scoreAmount;

    entryPc = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
    if (!ped->healthPercent)
    {
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[entryPc].scriptVarId]];
        g_ScriptParsedArgs[0] = ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_1);
        Player_SetLastVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
        Player_UpdateInteractionState(VINTERACTION_STATE_DRIVING, entry->objectType, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
        ScriptThread_TerminateInline(g_CurrentScriptThreadId);
        return;
    }
    if (ped->ai_role == PED_AI_ROLE_ARRESTED)
    {
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[entryPc].scriptVarId]];
        g_ScriptParsedArgs[0] = ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_1);
        Player_SetLastVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
        Player_UpdateInteractionState(VINTERACTION_STATE_DRIVING, entry->objectType, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
        ScriptThread_TerminateInline(g_CurrentScriptThreadId);
        return;
    }
    if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > -1
        && !Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].param4))
    {
        if (g_ScriptThreadExecState[g_CurrentScriptThreadId]++ >= 100)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    entryVarId = &g_MissionScriptTable[entryPc].scriptVarId;
    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[*entryVarId]];
    vehicleId = entry->objectType;
    vehicle = Vehicle_GetFromId(vehicleId);
    if (!Player_IsImmuneToArrest(g_ScriptParentThreadId))
    {
        if (vehicle->status != VEHICLE_STATUS_UNASSIGNED && ped->healthPercent)
            Vehicle_Teardown(vehicleId);
        Vehicle_SetDoorsUnlocked(vehicle->vehicle_id);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    if (vehicle->damagePercent < 100)
        return;
    g_ScriptParsedArgs[1] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
    if (g_ScriptThreadExecState[g_CurrentScriptThreadId]++ < 100)
        return;
    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 0;
    scoreAmount = g_MissionScriptTable[entryPc].scoreAmount;
    if (scoreAmount > 0)
    {
        g_MissionScriptTable[entryPc].scoreAmount = scoreAmount - 1;
        g_ScriptParsedArgs[1] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
        ScriptEntity_ResolveLocation(*entryVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        g_ScriptParsedArgs[0] = ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_1);
        source = Vehicle_GetFromId(g_ScriptParsedArgs[0]);
        entry->objectType = Vehicle_SpawnAmbientOnTile(
            source->physics_state.worldX >> 22,
            source->physics_state.worldY >> 22,
            g_ParsedCoordZ >> 6,
            47,
            g_ParsedScriptHeading,
            0);
        Vehicle_InitializeRuntimeState(entry->objectType);
        Vehicle_InitializeSpawnHealth(entry->objectType, 3);
        g_VehicleEntryPool[entry->objectType].entity_type = 0;
        g_ScriptParsedArgs[0] = ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_1);
        source = Vehicle_GetFromId(g_ScriptParsedArgs[0]);
        g_ScriptParsedArgs[0] = source->binned_heading_axis;
        g_ScriptParsedArgs[1] = source->physics_state.angle;
        vehicle = Vehicle_GetFromId(entry->objectType);
        vehicle->physics_state.angle = g_ScriptParsedArgs[1];
        vehicle->binned_heading_axis = g_ScriptParsedArgs[0];
        Player_SetLastVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, entry->objectType);
        Player_SetTargetVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, entry->objectType);
        Vehicle_AssignPlayerDriver(entry->objectType, g_ScriptParentThreadId);
        return;
    }
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047C390) --------------------------------------------------------
void ScriptCmd_StopModel()
{
    int32_t entryPc;
    PedEntityStruct* ped;
    int32_t registryIdx;
    ScriptObjectEntry* entry;
    VehicleEntityMaster* vehicle;

    entryPc = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
    registryIdx = g_ScriptVariableToRegistryMap[g_MissionScriptTable[entryPc].scriptVarId];
    if (ped->ai_role != PED_AI_ROLE_DRIVER)
    {
        Vehicle_SetDoorsUnlocked(g_ScriptObjectsRegistry[registryIdx].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    entry = &g_ScriptObjectsRegistry[registryIdx];
    vehicle = Vehicle_GetFromId(entry->objectType);
    vehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
    vehicle->is_handbrake_active = 1;
    vehicle->is_emergency_braking = 1;
    g_ScriptParsedArgs[0] = ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_1);
    if (g_ScriptParsedArgs[0] == -1)
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        ScriptEngine_ApplyParam2KillBranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        return;
    }
    Player_SetLastVehicleParams(g_ScriptParentThreadId, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
    Player_UpdateInteractionState(VINTERACTION_STATE_DRIVING, entry->objectType, VINTERACTION_STATE_DRIVING, g_ScriptParsedArgs[0]);
    Vehicle_AssignPlayerDriver(g_ScriptParsedArgs[0], g_ScriptParentThreadId);
    Player_AddWantedPointsByPedHandle(
        Player_GetPedHandle(g_ScriptParentThreadId),
        ScriptObject_RetrieveDataInline(entry->firstParsedArg, SCRIPT_OBJ_REG_2));
    Player_ClearUnarrestableTimer(g_ScriptParentThreadId);
    Vehicle_SetDoorsUnlocked(g_ScriptParsedArgs[0]);
    Camera_ResetToPlayer(g_ScriptParentThreadId);
    Vehicle_TryDespawnScriptVehicle(entry->objectType);
    ped->ai_role = PED_AI_ROLE_DRIVER;
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    ScriptEngine_ApplyParam2KillBranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline void Script_MarkMissionVehicleInactiveInline(int32_t vehicleId)
{
    int32_t index;
    int32_t* entry;
    index = 0;
    if (g_ActiveMissionVehicleCount > 0)
    {
        entry = g_ActiveMissionVehiclePool;
        do
        {
            if (*entry == vehicleId)
            {
                g_ActiveMissionVehiclePool[index] = -1;
                break;
            }
            ++entry;
            ++index;
        } while (g_ActiveMissionVehicleCount > index);
    }
}

//----- (0047C8B0) --------------------------------------------------------
void ScriptCmd_KillCar()
{
    int32_t v0; // ecx
    int32_t objectType; // esi

    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    objectType = g_ScriptObjectsRegistry[v0].objectType;
    if (objectType > -1)
    {
        if (Triggers_GetVehicleIsActive(g_ScriptObjectsRegistry[v0].objectType))
            Event_ClearEntityPathHook(objectType + 620);
        Script_MarkMissionVehicleInactiveInline(objectType);
        Vehicle_TryDespawnScriptVehicle(objectType);
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047CA50) --------------------------------------------------------
void ScriptCmd_RemapPed()
{
    int32_t objectId;

    objectId = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
    if (objectId > -1)
    {
        Ped_SetRemapAndPalette(objectId, (uint8_t)g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047CC70) --------------------------------------------------------
void ScriptCmd_RemapCar()
{
    ScriptObjectEntry* entry;
    int32_t scriptVarId;
    int32_t registryIdx;

    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    registryIdx = g_ScriptVariableToRegistryMap[scriptVarId];
    entry = &g_ScriptObjectsRegistry[registryIdx];
    if (entry->objectType > -1)
    {
        Vehicle_GetFromId(entry->objectType)->physics_state.paletteId = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

static __inline void ScriptEngine_ApplyParam3BranchInline(const MissionInstruction* instruction, int32_t currentPC)
{
    if (instruction->param3 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 1;
    if (instruction->param3 == -1)
    {
        ScriptThread_TerminateInline(g_CurrentScriptThreadId);
        g_ScriptInstructionPtr = 0;
    }
    else if (instruction->param3)
    {
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instruction->param3];
    }
    else
    {
        g_ScriptInstructionPtr = currentPC + 1;
    }
}

//----- (0047CEA0) --------------------------------------------------------
void ScriptCmd_AreBothOnscreen()
{
    int32_t objectType; // edi
    int32_t v1; // esi

    objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
    v1 = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]].objectType;
    if (v1 > -1
        && objectType > -1
        && Vehicle_IsWithinAnyPlayerView(Vehicle_GetFromId(objectType))
        && Vehicle_IsWithinAnyPlayerView(Vehicle_GetFromId(v1)))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        ScriptEngine_ApplyParam3BranchInline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047D120) --------------------------------------------------------
void ScriptCmd_ExplodeObjectTowardLocation()
{
    int32_t v0; // eax
    ScriptObjectEntry* v1; // esi

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    v1 = &g_ScriptObjectsRegistry[v0];
    Game_GetGlobalObjectById(v1->objectType);
    Object_ApplyImpulseTowardPoint(v1->objectType, g_ParsedCoordX << 16, g_ParsedCoordY << 16);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047D2D0) --------------------------------------------------------
void ScriptCmd_GoToDropoff()
{
    int16_t* v0;
    int32_t i;

    if (g_ScriptThreadExecState[g_CurrentScriptThreadId])
    {
#ifdef ATG_ENHANCEMENTS
        /* First tick only. param4 is the live step count and is consumed below. */
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
            g_MissionScriptTable[g_ScriptInstructionPtr].param4 +=
                Settings_ExtendMissionTimer(SETTINGS_EXTEND_TIMER_DROPOFF);
#endif
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 0;
    }
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    Ped_ValidateVehicleRequirement(g_ScriptTrackerTargetNodeId, -1);
    if (!g_CurrentScriptThreadTimer)
    {
        g_CurrentScriptThreadTimer = 7;
        if (!--g_MissionScriptTable[g_ScriptInstructionPtr].param4)
        {
            ScriptEngine_ApplyParam3BranchInline(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else if (Ped_IsNearLocationDefault(g_ScriptTrackerTargetNodeId, g_ParsedCoordX, g_ParsedCoordY))
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
    else
    {
        --g_CurrentScriptThreadTimer;
    }
}

static __inline int16_t ScriptThread_SpawnInline(int16_t parentThreadId, int16_t triggerIdx, int32_t entryPointIdx)
{
    int32_t i;

    if (triggerIdx > -1)
        ScriptTrigger_SetStateBusy(triggerIdx);
    for (i = 4; i < 32; ++i)
    {
        if (!g_ScriptThreadInUseFlags[i])
            break;
    }
    if (i == 32)
        return -1;
    g_ScriptThreadBoundTriggerIdx[i] = triggerIdx;
    g_ScriptThreadInstructionPtrs[i] = g_ScriptEntryPointTable[entryPointIdx];
    g_ScriptThreadExecState[i] = 1;
    g_ScriptThreadInUseFlags[i] = 1;
    g_ScriptThreadPriority[i] = g_ScriptThreadPriority[parentThreadId];
    g_ScriptThreadParentIdMap[i] = parentThreadId;
    return (int16_t)i;
}


//----- (0047D570) --------------------------------------------------------
void ScriptCmd_ModelHunt()
{
    ScriptObjectEntry* entry;
    int32_t vehicleId;
    VehicleEntityMaster* vehicle;
    int32_t destroyed;
    int32_t param2;
    int32_t i;

    g_ScriptBaseVariableId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    g_ScriptLoopCount = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
    if (g_ScriptThreadExecState[g_CurrentScriptThreadId] != 5)
    {
        for (i = 0; i < g_ScriptLoopCount; ++i)
        {
            g_ScriptParsedArgs[0] = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId + i;
            ScriptEntity_ResolveLocation(
                g_ScriptParsedArgs[0],
                &g_ParsedCoordX,
                &g_ParsedCoordY,
                &g_ParsedCoordZ,
                &g_ParsedScriptHeading);
            entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
            entry->objectType = Traffic_ScriptSpawnAmbientVehicle(g_ParsedCoordX >> 6, g_ParsedCoordY >> 6, g_ParsedCoordZ >> 6);
            if (entry->objectType > -1)
            {
                Vehicle_InitializeSpawnHealth(entry->objectType, 3);
                vehicle = Vehicle_GetFromId(entry->objectType);
                vehicle->scriptObjectType = entry->objectType;
                entry->scriptOpcode = SCRIPT_DECL_CAR;
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            Vehicle_AssignAIProfile(entry->objectType, g_ScriptTrackerTargetNodeId, 3);
        }
        param2 = g_MissionScriptTable[g_ScriptInstructionPtr].param2;
        if (!param2)
            g_ScriptParsedArgs[0] = g_ScriptInstructionPtr + 1;
        else if (param2 == -1)
            g_ScriptParsedArgs[0] = -1;
        else
            g_ScriptParsedArgs[0] = g_ScriptInstructionPtr;
        if (g_ScriptParsedArgs[0] != -1)
        {
            g_ScriptParsedArgs[1] = ScriptThread_SpawnInline(
                g_ScriptParentThreadId, -1, Script_FindEntryPointIndexInline(g_ScriptParsedArgs[0]));
            g_ScriptThreadInstructionPtrs[g_ScriptParsedArgs[1]] = g_ScriptParsedArgs[0];
        }
        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 5;
    }
    else
    {
        for (i = 0, destroyed = 0; i < g_ScriptLoopCount; ++i)
        {
            entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId + destroyed]];
            if (entry->objectType > -1 && Vehicle_IsDestroyed(entry->objectType))
            {
                vehicleId = entry->objectType;
                AI_ReleaseActorTracker(vehicleId);
                ++destroyed;
            }
        }
    }
}

//----- (0047D820) --------------------------------------------------------
void ScriptCmd_TrySpawnVehicle()
{
    int32_t scriptVarId;
    ScriptObjectEntry* entry;
    int32_t registryIdx;
    int32_t i;
    int32_t scoreAmount;
    int32_t v5;
    MissionInstruction* v6;

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    registryIdx = g_ScriptVariableToRegistryMap[scriptVarId];
    entry = &g_ScriptObjectsRegistry[registryIdx];
    g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
    entry->objectType = Traffic_ScriptSpawnAmbientVehicle(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ);
    if (g_ScriptObjectsRegistry[scriptVarId].objectType > -1)
    {
        Vehicle_InitializeSpawnHealth(entry->objectType, 3);
        Vehicle_GetFromId(entry->objectType)->scriptObjectType = scriptVarId;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047DAE0) --------------------------------------------------------
void ScriptCmd_StartHiredEscort()
{
    ScriptObjectEntry* target;

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    if (ActorTracker_RegisterVehicleDestination(
        target->objectType,
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6) != -1)
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047DC90) --------------------------------------------------------
void ScriptCmd_DummyOff()
{
    int32_t v0; // ecx

    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    if (g_ScriptObjectsRegistry[v0].objectType > -1)
    {
        Vehicle_GetFromId(g_ScriptObjectsRegistry[v0].objectType)->is_handbrake_active = 1;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        ScriptEngine_ApplyParam2BranchInline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}



//----- (0047DEB0) --------------------------------------------------------
void ScriptCmd_SpawnMapObject()
{
    ScriptObjectEntry* v0; // esi
    int32_t v1; // edx
    MissionInstruction* v2; // ecx

    v0 = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    MapObject_Create(
        v0->objectType,
        v0->firstParsedArg,
        g_ParsedCoordX << 16,
        g_ParsedCoordY << 16,
        (g_ParsedCoordZ << 16) - 1);
    v1 = g_ScriptInstructionPtr;
    v2 = &g_MissionScriptTable[g_ScriptInstructionPtr];
    ScriptEngine_ApplyParam2BranchInline(v2, v1);
}

//----- (0047DFF0) --------------------------------------------------------
void ScriptCmd_PlainExplodeBuilding()
{
    int32_t i; // edx
    int32_t scoreAmount; // eax
    int32_t v2; // edx
    MissionInstruction* v3; // ecx
    int32_t v4; // edi
    int32_t v5; // esi
    int32_t param2; // eax
    int16_t v7; // ax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    Script_SpawnDirectionalExplosionWrapped(
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        g_ScriptParentThreadId);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047E180) --------------------------------------------------------
void ScriptCmd_ChangeBlock()
{
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    Map_CallSetBlockType(
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6,
        g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047E320) --------------------------------------------------------
void ScriptCmd_ChangeBlockType()
{
    ScriptObjectEntry* targetEntry;
    int32_t v0; // eax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    targetEntry = &g_ScriptObjectsRegistry[v0];
    Map_SetBlockFaceGraphic(
        g_ParsedCoordX >> 6,
        g_ParsedCoordY >> 6,
        g_ParsedCoordZ >> 6,
        targetEntry->objectType,
        targetEntry->firstParsedArg);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047E4D0) --------------------------------------------------------
void ScriptCmd_ChangePedType()
{
    int32_t* pedId;
    PedEntityStruct* ped;
    int32_t objective;

    pedId = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
    ped = Pedestrian_GetFromId(*pedId);
    if (ped->healthPercent
        && ped->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C
        && ped->ai_role != PED_AI_ROLE_DEAD
        && ped->globalObjectsPoolIndex <= -1)
    {
        objective = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        if (objective >= 21 && objective <= 46)
        {
            g_ScriptParsedArgs[0] = *pedId;
            Ped_SetObjective_GangMemberType(
                g_ScriptParsedArgs[0],
                g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType,
                objective);
        }
        else
        {
            switch (objective)
            {
            case 0:
                Ped_SetObjective_Stationary(*pedId);
                break;
            case 1:
                g_ScriptParsedArgs[1] = *pedId;
                if (g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount >= 0)
                    g_ScriptParsedArgs[0] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType;
                else
                    g_ScriptParsedArgs[0] = g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount;
                Ped_SetObjective_ArmedGuard(g_ScriptParsedArgs[1], g_ScriptParsedArgs[0]);
                break;
            case 2:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_EnterCarPassenger(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 3:
                sys_FatalEngineError(ERR_HAMILTONS_NO_LONGER_EXIST, 345, Script_FindEntryPointIndexInline(g_ScriptInstructionPtr));
                break;
            case 4:
                Ped_SetObjective_RunWander(*pedId);
                break;
            case 5:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_RunFollower(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 6:
                Ped_SetObjective_Wander(*pedId);
                break;
            case 7:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_Fleeing(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 8:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_ArmedBodyguard(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 9:
                Ped_SetObjective_Wander(*pedId);
                break;
            case 10:
                Ped_SetObjective_FastWanderer(*pedId);
                break;
            case 11:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_GangBodyguard(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 12:
                g_ScriptParsedArgs[0] = *pedId;
                Ped_SetObjective_StationaryGuard(
                    g_ScriptParsedArgs[0],
                    g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType);
                break;
            case 13:
                g_ScriptParsedArgs[1] = *pedId;
                if (g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount >= 0)
                    g_ScriptParsedArgs[0] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount]].objectType;
                else
                    g_ScriptParsedArgs[0] = g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount;
                Ped_SetObjective_Follower_Remap57(g_ScriptParsedArgs[1], g_ScriptParsedArgs[0]);
                break;
            }
        }
        ScriptEngine_ApplyParam2BranchResultInline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047E9C0) --------------------------------------------------------
void ScriptCmd_OpenDoor()
{
    int32_t v0; // edx
    int32_t v1; // ecx
    int32_t scoreAmount; // eax
    int32_t v4; // edx
    int32_t v6; // edi
    int32_t v7; // esi
    int32_t param2; // eax
    int32_t v10; // ebx
    int32_t param3; // eax
    int16_t v12; // ax

    v0 = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
    if (g_ScriptObjectsRegistry[v0].objectType != -1)
    {
        Barrier_TriggerOpenSequence(g_ScriptObjectsRegistry[v0].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047EBE0) --------------------------------------------------------
void ScriptCmd_CloseDoor()
{
    ScriptObjectEntry* entry;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    if (entry->objectType != -1)
    {
        Barrier_TriggerCloseSequence(entry->objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

//----- (0047EE00) --------------------------------------------------------
void ScriptCmd_ProcessVehicleExit()
{
    ScriptObjectEntry* entry;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    switch (entry->scriptOpcode)
    {
    case 0:
        switch (g_ScriptThreadExecState[g_CurrentScriptThreadId])
        {
        case 1:
            if (entry->objectType != -1)
            {
                vehicle = Vehicle_GetFromId(entry->objectType);
                if (vehicle->currentDriverEntityHandle != -1)
                {
                    entry->firstParsedArg = vehicle->currentDriverEntityHandle;
                    g_ScriptParsedArgs[0] = Vehicle_TriggerOccupantExit(vehicle->vehicle_id);
                    if (g_ScriptParsedArgs[0] == 1)
                        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 2;
                    else if (g_ScriptParsedArgs[0] == -1)
                        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
                }
                else
                {
                    ped = Pedestrian_GetFromId(vehicle->vehicle_id + 200);
                    if (ped->entity_id)
                    {
                        entry->firstParsedArg = ped->entity_id;
                        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
                    }
                    else
                    {
                        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                    }
                }
            }
            break;
        case 2:
            if (entry->firstParsedArg)
            {
                ped = Pedestrian_GetFromId(entry->firstParsedArg);
                if (ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
                    && ped->ai_role != PED_AI_ROLE_DRIVER && ped->ai_role != PED_AI_ROLE_PASSENGER)
                    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
            }
            break;
        case 3:
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 489, g_ScriptThreadExecState[g_CurrentScriptThreadId]);
            break;
        }
        break;
    case SCRIPT_DECL_LIVE_PED:
        switch (g_ScriptThreadExecState[g_CurrentScriptThreadId])
        {
        case 1:
            if (entry->objectType != -1)
            {
                ped = Pedestrian_GetFromId(entry->objectType);
                if (ped->targetVehicleHandle != -1)
                {
                    entry->firstParsedArg = ped->targetVehicleHandle;
                    g_ScriptParsedArgs[0] = Vehicle_TriggerOccupantExit(ped->targetVehicleHandle);
                    if (g_ScriptParsedArgs[0] == 1)
                        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 2;
                    else if (g_ScriptParsedArgs[0] == -1)
                        g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
                }
                else
                {
                    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
                }
            }
            break;
        case 2:
            if (entry->firstParsedArg != -1)
            {
                ped = Pedestrian_GetFromId(entry->objectType);
                if (ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
                    && ped->ai_role != PED_AI_ROLE_DRIVER && ped->ai_role != PED_AI_ROLE_PASSENGER)
                    g_ScriptThreadExecState[g_CurrentScriptThreadId] = 3;
            }
            break;
        case 3:
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            break;
        }
        break;
    }
}

//----- (0047F370) --------------------------------------------------------
void ScriptCmd_BankRobbery()
{
    int32_t scriptVarId; // eax
    int32_t v1; // esi
    ScriptObjectEntry* targetEntry;

    Player_AddWantedPointsByPedHandle(g_ScriptTrackerTargetNodeId, 1000);
    Player_SetWantedLevelByPedHandle(g_ScriptTrackerTargetNodeId, 4);
    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    if (scriptVarId > -1)
    {
        v1 = g_ScriptVariableToRegistryMap[scriptVarId];
        targetEntry = &g_ScriptObjectsRegistry[v1];
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        Radio_DispatchScannerEvent(
            0,
            targetEntry->objectType,
            9,
            g_ParsedCoordX << 16,
            g_ParsedCoordY << 16,
            g_ParsedCoordZ << 16);
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047F530) --------------------------------------------------------
int ScriptCmd_DelayCrime()
{
    ScriptObjectEntry* entry;
    int32_t v6;
    int32_t v7;
    int16_t v9;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    switch (entry->scriptOpcode)
    {
    case SCRIPT_DECL_CAR:
    case SCRIPT_DECL_PARKED:
        g_ScriptParsedArgs[0] = 0;
        break;
    case SCRIPT_DECL_LIVE_PED:
        g_ScriptParsedArgs[0] = 1;
        break;
    default:
        g_ScriptParsedArgs[0] = 0;
        break;
    }
    Radio_LogDelayedCrimeIncident(
        g_ScriptParentThreadId,
        g_ScriptParsedArgs[0],
        entry->objectType,
        g_MissionScriptTable[g_ScriptInstructionPtr].param3,
        g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    return ScriptEngine_ApplyParam2BranchResultInline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047F6E0) --------------------------------------------------------
void ScriptCmd_GetDriverInfo()
{
    VehicleEntityMaster* vehicle;
    ScriptObjectEntry* entry;
    PedEntityStruct* ped;

    vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]];
    if (vehicle->currentDriverEntityHandle != -1)
    {
        Pedestrian_GetFromId(vehicle->currentDriverEntityHandle)->isImmuneToCulling = 1;
        entry->objectType = vehicle->currentDriverEntityHandle;
        entry->scriptOpcode = SCRIPT_DECL_LIVE_PED;
        if (!entry->configObj.auxFlags)
            g_TrackedScriptPedsList[g_TrackedScriptPedsCount++] = entry->objectType;
    }
    else
    {
        ped = Pedestrian_GetFromId(vehicle->vehicle_id + 200);
        if (ped->targetVehicleHandle == vehicle->vehicle_id
            && ped->ai_role != PED_AI_ROLE_UNKNOWN_5
            && ped->healthPercent > 0)
        {
            ped->isImmuneToCulling = 1;
            entry->objectType = ped->entity_id;
            entry->scriptOpcode = SCRIPT_DECL_LIVE_PED;
            if (!entry->configObj.auxFlags)
                g_TrackedScriptPedsList[g_TrackedScriptPedsCount++] = entry->objectType;
        }
        else
        {
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            return;
        }
    }
    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
    ScriptEngine_ApplyParam2BranchResultInline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

//----- (0047F9C0) --------------------------------------------------------
void ScriptCmd_FrenzyBrief()
{
    int32_t param3; // eax

    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    param3 = g_MissionScriptTable[g_ScriptInstructionPtr].param3;
    if (param3 < 0)
    {
        g_ScriptParsedArgs[0] = 0;
        g_ScriptParsedArgs[1] = -param3;
    }
    else
    {
        g_ScriptParsedArgs[1] = -1;
        g_ScriptParsedArgs[0] = param3;
    }
    HUD_DisplayObjectiveMessage(g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount, g_ScriptParentThreadId);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
        &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
}

static __inline void Script_UnregisterTrackedPedInline(int32_t pedId)
{
    int32_t index;
    int32_t count;
    int32_t* entry;

    index = 0;
    if (g_TrackedScriptPedsCount > 0)
    {
        entry = g_TrackedScriptPedsList;
        do
        {
            if (*entry == pedId)
            {
                g_TrackedScriptPedsList[index] = -1;
                count = g_TrackedScriptPedsCount;
                for (; index < count; ++index)
                    g_TrackedScriptPedsList[index] = g_TrackedScriptPedsList[index + 1];
                g_TrackedScriptPedsList[index] = -1;
                --g_TrackedScriptPedsCount;
                break;
            }
            ++entry;
            ++index;
        } while (g_TrackedScriptPedsCount > index);
    }
}

//----- (0047FB10) --------------------------------------------------------
void ScriptCmd_KillPed()
{
    ScriptObjectEntry* entry;

    entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
    if (entry->scriptOpcode == SCRIPT_DECL_LIVE_PED && entry->objectType > -1)
    {
        if (Pedestrian_GetFromId(entry->objectType)->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            Ped_TryDespawnScriptPed(entry->objectType);
            Trigger_CancelRoadblockPursuit(entry->objectType);
            Script_UnregisterTrackedPedInline(entry->objectType);
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
        {
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
    else
    {
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
}

static __inline ScriptObjectEntry* Script_GetVariableObjectInline(int32_t scriptVarId)
{
    return &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId]];
}

//----- (0047FE90) --------------------------------------------------------
void ScriptCmd_BankAlarmOn()
{
    ScriptObjectEntry* targetEntry;
    int32_t currentPC;
    MissionInstruction* instruction;

    targetEntry = Script_GetVariableObjectInline(g_MissionScriptTable[g_ScriptInstructionPtr].param4);
    ScriptEntity_ResolveLocation(
        g_MissionScriptTable[g_ScriptInstructionPtr].param4,
        &g_ParsedCoordX,
        &g_ParsedCoordY,
        &g_ParsedCoordZ,
        &g_ParsedScriptHeading);
    targetEntry->firstParsedArg = Audio_StartPositionalEmitter(
        (g_ParsedCoordX + 32) << 16,
        (g_ParsedCoordY + 32) << 16,
        g_ParsedCoordZ << 16);
    currentPC = g_ScriptInstructionPtr;
    instruction = &g_MissionScriptTable[g_ScriptInstructionPtr];
    ScriptEngine_ApplyParam2BranchInline(instruction, currentPC);
}

//----- (0047FFD0) --------------------------------------------------------
void ScriptCmd_IsPowerupDone()
{
    int32_t scriptVarId;
    ScriptObjectEntry* entry;
    int16_t* state;
    int32_t timeout;
    int32_t registryIdx;
    int16_t thread;

    scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
    registryIdx = g_ScriptVariableToRegistryMap[scriptVarId];
    entry = &g_ScriptObjectsRegistry[registryIdx];
    state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
    if (*state == 1)
    {
        timeout = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        if (timeout > 0)
            *state = timeout + 5;
        else
            *state = 0;
    }
    ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
    if (!MapObject_ExistsAtGrid(g_ParsedCoordX << 16, g_ParsedCoordY << 16))
    {
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 <= 0)
    {
        if (entry->objectType == 15)
            Audio_SetDefaultAmbientVolumes(12);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
            &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
    }
    else
    {
        thread = g_CurrentScriptThreadId;
        if (g_ScriptThreadExecState[thread] > 5 && --g_ScriptThreadExecState[thread] == 5)
        {
            if (entry->objectType == 15)
                Audio_SetDefaultAmbientVolumes(12);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3Inline(
                &g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
    }
}

//----- (00480380) --------------------------------------------------------
void ScriptSystem_ExecuteDeferredTrigger(int32_t command)
{
    VehicleEntityMaster* vehicle;
    int16_t vehicleId;

    g_ScriptCutsceneLockFlag = 0;
    if (command <= 0)
    {
        vehicleId = -(int16_t)command;
        vehicle = Vehicle_GetFromId(vehicleId);
        if (vehicle->spawnAIPhase == 3 && vehicle->damagePercent < 100)
        {
            Vehicle_SetDamageFull(vehicleId);
            vehicle->spawnAIPhase = 0;
        }
    }
    else
    {
        switch (command)
        {
        case 1:
            Game_SetLevelExit(1);
            break;
        case 9:
            g_ScriptCutsceneLockFlag = 1;
            break;
        case 10:
            g_ScriptCutsceneLockFlag = 1;
            break;
        case 20:
            Audio_SetDefaultAmbientVolumes(0);
            break;
        default:
            break;
        }
    }
    if (command >= 50 && command < 54)
        g_PlayerRCControlActiveMap[command - 50] = 0;
    if (command >= 200 && command <= 600 && Vehicle_GetFromId(command - 200)->status != VEHICLE_STATUS_UNASSIGNED)
        Vehicle_Teardown(command - 200);
}

//----- (00480480) --------------------------------------------------------
int32_t Game_SetupMissionEndText(char* outTextBuffer)
{
    int32_t bestPlayer;
    int32_t bestScore;
    char* winnerName;
    int32_t player;
    int32_t score;
    int32_t secondScore;
    int32_t secondPlayer;
    char* runnerUpName;
    int32_t localScore;

    bestPlayer = bestScore = secondScore = secondPlayer = -1;
    for (player = 0; player < 4; player++)
    {
        score = Player_GetScore(player);
        if (score > bestScore)
        {
            secondScore = bestScore;
            secondPlayer = bestPlayer;
            bestScore = score;
            bestPlayer = player;
        }
        else if (score > secondScore)
        {
            secondScore = score;
            secondPlayer = player;
        }
    }
    winnerName = Player_GetPlayerName(bestPlayer);
    localScore = Player_GetScore(g_LocalPlayerId);
    switch (g_MissionEndStatus)
    {
    case 1:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22success));
        return localScore;
    case 2:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22failed));
        return localScore;
    case 3:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22dead));
        return localScore;
    case 4:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22arrest));
        return localScore;
    case 5:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22timeout));
        return localScore;
    case 6:
        runnerUpName = Player_GetPlayerName(secondPlayer);
        sprintf(g_szStringScratchpad, GetLanguageTextString(s_Key_m22timeover),
            winnerName, bestScore, runnerUpName, secondScore);
        strcat(outTextBuffer, g_szStringScratchpad);
        return localScore;
    case 8:
        sprintf(g_szStringScratchpad, GetLanguageTextString(s_Key_m22score), winnerName, bestScore);
        strcat(outTextBuffer, g_szStringScratchpad);
        return localScore;
    case 10:
        sprintf(g_szStringScratchpad, GetLanguageTextString(s_Key_m22cannon), winnerName);
        strcat(outTextBuffer, g_szStringScratchpad);
        return localScore;
    case 11:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22demo));
        return localScore;
    default:
        strcat(outTextBuffer, GetLanguageTextString(s_Key_m22incomplete));
        return localScore;
    }
}

//----- (00489CF0) --------------------------------------------------------
void Mission_LoadLevelScript_Nullsub(int32_t stepCount) {}

//----- (00480820) --------------------------------------------------------
void Mission_LoadLevelScript()
{
    int32_t registryIdx;
    int32_t scriptVarId;
    int32_t optional;
    bool addToWorkingMemory;
    int32_t keywordIdx;
    int32_t declType;
    char** keyword;
    char** command;
    int32_t vehicleHandle;
    int32_t barrierIdx;
    VehicleEntityMaster* vehicle;
    int32_t playerId;
    int32_t driverId;
    int32_t pedHandle;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    uint8_t palette;
    ScriptObjectEntry* target;
    ScriptObjectEntry* current;
    ScriptObjectEntry* next;
    int32_t chainLength;
    bool chainContinues;
    int32_t instrCount;
    MissionInstruction* instr;
    int32_t entryPoint;
    int32_t cmdIdx;
    int32_t cmd;
    int32_t i;
    char token[32];

    Mission_InitializeNew();
    g_TotalScriptObjectCount = Mission_TextParseIntegerToken();
    g_LevelAmbientPoliceEnabled = Mission_TextParseIntegerToken();
    Mission_TextParseIntegerToken();
    Game_SetPoliceRoadblocksEnabled(Mission_TextParseIntegerToken());
    Game_SetLevelPursuitEnabled(Mission_TextParseIntegerToken());
    Mission_TextParseIntegerToken();
    g_CurrentScriptThreadId = PlayerList_GetFirstId();
    Script_InitializeActionGroups();
    g_CarBombEquipCost = 5000;
    g_UnknownLoadLevel1 = 5;
    Script_InitHellsAngels();
    g_SpecialScriptVariableCount = 0;
    registryIdx = -1;
    g_LevelTotalPhoneCount = 0;
    g_PrimaryObjectiveScriptObjectIdx = -1;
    g_SecondaryObjectiveScriptObjectIdx = -1;
    g_SecondaryObjectiveTargetTotal = -1;
    g_PrimaryObjectiveMissionTotal = -1;
    g_PrimaryObjectiveTargetTotal = -1;
    g_TrackedScriptStaticObjectsCount = 0;
    g_TrackedScriptPedsCount = 0;
    g_ActiveMissionVehicleCount = 0;
    memset(g_ScriptInstructionCacheMap, 0xFF, sizeof(g_ScriptInstructionCacheMap));
    memset(g_ScriptThreadFlags, 0, sizeof(g_ScriptThreadFlags));
    memset(g_PlayerParkedVehicleTable, 0xFF, sizeof(g_PlayerParkedVehicleTable));
    memset(g_PlayerRCControlActiveMap, 0, sizeof(g_PlayerRCControlActiveMap));
    memset(g_PlayerRespawnDelayTimers, 0, sizeof(g_PlayerRespawnDelayTimers));
    memset(g_ScriptEntryPointTable, 0xFF, sizeof(g_ScriptEntryPointTable));
    memset(g_ScriptVariableToRegistryMap, 0xFF, sizeof(g_ScriptVariableToRegistryMap));

    for (i = 0; i < 1400; ++i)
    {
        g_ScriptObjectsRegistry[i].configObj.worldY = -1;
        g_ScriptObjectsRegistry[i].configObj.worldZ = -1;
        g_ScriptObjectsRegistry[i].configObj.config.worldZ = -1;
        g_ScriptObjectsRegistry[i].scriptOpcode = -1;
        g_ScriptObjectsRegistry[i].objectType = -1;
        g_ScriptObjectsRegistry[i].firstParsedArg = -1;
    }
    for (i = 0; i < 5000; ++i)
        g_MissionScriptTable[i].opcode = 999;

    memset(g_ActiveMissionVehiclePool, 0xFF, sizeof(g_ActiveMissionVehiclePool));
    memset(g_TrackedScriptStaticObjectsList, 0xFF, sizeof(g_TrackedScriptStaticObjectsList));
    memset(g_TrackedScriptPedsList, 0xFF, sizeof(g_TrackedScriptPedsList));
    memset(g_ScriptThreadHandles, 0xFF, sizeof(g_ScriptThreadHandles));

    /* Object declarations: "id (optional) (x,y,z) TYPE orientation animSpeed ...", ended by a negative id. */
    while ((scriptVarId = Mission_TextParseIntegerToken()) >= 0)
    {
        ++registryIdx;
        addToWorkingMemory = false;
        optional = Script_ParseOptionalDigit();
        if (optional > -1)
        {
            g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags = 1;
            if (optional == 2)
                addToWorkingMemory = true;
        }
        else
        {
            g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags = 0;
        }
        Script_ParseVector3D(&g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ);
        g_ScriptVariableToRegistryMap[scriptVarId] = registryIdx;
        g_ScriptObjectsRegistry[registryIdx].configObj.worldY = g_ParsedCoordX;
        g_ScriptObjectsRegistry[registryIdx].configObj.worldZ = g_ParsedCoordY;
        g_ScriptObjectsRegistry[registryIdx].configObj.config.worldZ = g_ParsedCoordZ;
        keywordIdx = 0;
        declType = -1;
        g_ScriptObjectsRegistry[registryIdx].objectType = -1;
        Script_GetNextToken(token);
        keyword = g_ScriptTokenKeywordsTable;
        while (*keyword && declType == -1)
        {
            if (!strcmp(*keyword, token))
            {
                declType = keywordIdx;
            }
            else
            {
                keyword++;
                keywordIdx++;
            }
        }
        g_ScriptObjectsRegistry[registryIdx].scriptOpcode = declType;
        g_ScriptCompilerOrientation = Script_ParseInt(scriptVarId);
        g_ScriptCompilerAnimSpeed = Script_ParseInt(scriptVarId);
        switch (g_ScriptObjectsRegistry[registryIdx].scriptOpcode)
        {
        case SCRIPT_DECL_CAR:
            Script_SpawnMissionVehicle(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_PED:
            Script_ParseCreatePedCommand(registryIdx, (void*)scriptVarId);
            break;
        case SCRIPT_DECL_OBJECT:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
            g_ScriptObjectsRegistry[registryIdx].objectType = Object_SpawnAtTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                g_TrackedScriptStaticObjectsList[g_TrackedScriptStaticObjectsCount++] = g_ScriptObjectsRegistry[registryIdx].objectType;
            break;
        case SCRIPT_DECL_PLAYER:
            if (g_CurrentScriptThreadId != -1)
            {
                g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
                vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptCompilerOrientation]].objectType);
                playerId = g_CurrentScriptThreadId;
                pedHandle = Player_SpawnOnFootFromVehicle(playerId, g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                    vehicle->vehicle_id, g_ScriptCompilerAnimSpeed, Player_GetCharacterPalette(playerId));
                playerId = g_CurrentScriptThreadId;
                g_ScriptObjectsRegistry[registryIdx].objectType = pedHandle;
                g_ScriptThreadPriority[playerId] = pedHandle;
                g_CurrentScriptThreadId = PlayerList_GetNextId(playerId);
            }
            break;
        case SCRIPT_DECL_DRIVER:
            if (g_CurrentScriptThreadId != -1)
            {
                g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1, -1, -1);
                target = Script_GetVariableObjectInline(g_ScriptCompilerAnimSpeed);
                Player_InitializeVehicleOccupant(target->objectType, g_CurrentScriptThreadId);
                g_ScriptThreadPriority[g_CurrentScriptThreadId] = Vehicle_GetCurrentDriverPedHandle(target->objectType);
                driverId = g_CurrentScriptThreadId;
                palette = Player_GetCharacterPalette(driverId);
                Ped_SetRemapAndPalette(g_ScriptThreadPriority[driverId], palette);
                Player_SetLastVehicleParams(g_CurrentScriptThreadId, VINTERACTION_STATE_DRIVING, target->objectType);
                g_CurrentScriptThreadId = PlayerList_GetNextId(g_CurrentScriptThreadId);
            }
            break;
        case SCRIPT_DECL_PARKED:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            vehicleHandle = Vehicle_SpawnAmbientOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0);
            g_ScriptObjectsRegistry[registryIdx].objectType = vehicleHandle;
            if (vehicleHandle > -1)
            {
                vehicle = Vehicle_GetFromId(vehicleHandle);
                vehicle->scriptObjectType = scriptVarId;
                g_ScriptObjectsRegistry[registryIdx].scriptOpcode = SCRIPT_DECL_CAR;
                vehicle->entity_type = 0;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            break;
        case SCRIPT_DECL_MODEL:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            g_ScriptObjectsRegistry[registryIdx].objectType = Traffic_ScriptSpawnAmbientVehicle(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ);
            Vehicle_InitializeSpawnHealth(g_ScriptObjectsRegistry[registryIdx].objectType, 3);
            if (g_ScriptObjectsRegistry[registryIdx].objectType > -1)
            {
                vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIdx].objectType);
                vehicle->scriptObjectType = scriptVarId;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            break;
        case SCRIPT_DECL_TELEPHONE:
            worldX = (g_ParsedCoordX << 6) + 32;
            worldY = (g_ParsedCoordY << 6) + 32;
            worldZ = g_ParsedCoordZ << 6;
            g_ScriptObjectsRegistry[registryIdx].configObj.worldY = worldX;
            g_ScriptObjectsRegistry[registryIdx].configObj.worldZ = worldY;
            g_ScriptObjectsRegistry[registryIdx].configObj.config.worldZ = worldZ;
            g_ScriptObjectsRegistry[registryIdx].objectType = Object_SpawnAtTile(worldX, worldY, worldZ, 40, g_ScriptCompilerAnimSpeed);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            if (g_ScriptObjectsRegistry[registryIdx].firstParsedArg <= 0)
                g_ScriptObjectsRegistry[registryIdx].firstParsedArg = -1;
            if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                g_TrackedScriptStaticObjectsList[g_TrackedScriptStaticObjectsCount++] = g_ScriptObjectsRegistry[registryIdx].objectType;
            break;
        case SCRIPT_DECL_TRIGGER:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 4,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_DOOR:
            g_ScriptObjectsRegistry[registryIdx].objectType = Map_RegisterAnimatedBarrier(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                Script_SanitizeDoorOrientation(g_ScriptCompilerOrientation), 8, g_ScriptCompilerAnimSpeed,
                Script_ParseInt(scriptVarId), 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            if (g_ScriptObjectsRegistry[registryIdx].objectType == -1)
                sys_FatalEngineError(ERR_UNABLE_TO_OPEN_FILE, 1, 1);
            Barrier_InitializeScriptState(g_ScriptObjectsRegistry[registryIdx].objectType, 2);
            Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_TARGET:
        case SCRIPT_DECL_FUTURE:
        case SCRIPT_DECL_COUNTER:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_CRANE:
            g_ScriptObjectsRegistry[registryIdx].objectType = Crane_Declare(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, g_ScriptCompilerOrientation);
            break;
        case SCRIPT_DECL_CLOCK:
        case SCRIPT_DECL_INIT:
        case SCRIPT_DECL_MY_MODEL:
        case SCRIPT_DECL_SETUP_SPEED:
            break;
        case SCRIPT_DECL_DUMMY:
            /* Retail overwrites the orientation with the anim speed. */
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_SPRAY:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 3,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_BARRIER:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            barrierIdx = Map_RegisterAnimatedBarrier(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[0], 0, 1,
                g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            g_ScriptObjectsRegistry[registryIdx].objectType = barrierIdx;
            Barrier_InitializeScriptState(barrierIdx, 1);
            Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_ESCORT:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            g_ScriptObjectsRegistry[registryIdx].objectType = Vehicle_SpawnSpecialOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0);
            Vehicle_ConfigureAsEscortTarget(g_ScriptObjectsRegistry[registryIdx].objectType);
            if (g_ScriptObjectsRegistry[registryIdx].objectType > -1)
            {
                vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[registryIdx].objectType);
                vehicle->scriptObjectType = scriptVarId;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            break;
        case SCRIPT_DECL_CARBOMB:
            Script_SpawnParkedVehicle(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_BOMBSHOP:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 8,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_ESCORTED:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            vehicleHandle = Vehicle_SpawnSpecialOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0);
            g_ScriptObjectsRegistry[registryIdx].objectType = vehicleHandle;
            if (vehicleHandle > -1)
            {
                vehicle = Vehicle_GetFromId(vehicleHandle);
                vehicle->scriptObjectType = scriptVarId;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
                Vehicle_ConfigureAsEscortedTarget(g_ScriptObjectsRegistry[registryIdx].objectType);
            }
            break;
        case SCRIPT_DECL_STOPPED:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            vehicleHandle = Vehicle_SpawnSpecialOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0);
            g_ScriptObjectsRegistry[registryIdx].objectType = vehicleHandle;
            if (vehicleHandle > -1)
            {
                vehicle = Vehicle_GetFromId(vehicleHandle);
                vehicle->scriptObjectType = scriptVarId;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            break;
        case SCRIPT_DECL_FUTUREPED:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_CARTRIGGER:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 9,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_FUTUREDROP:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_HELLS:
            Script_SpawnHellsAngels(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_DRIVER_PARK:
            Script_SpawnDriverParkedVehicle(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_FUTURECAR:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_ONETRIGGER:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            if (g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]].scriptOpcode != SCRIPT_DECL_FUTURECAR)
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 10,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[0], g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 10,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
            break;
        case SCRIPT_DECL_MODEL_BARRIER:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].objectType = Map_RegisterAnimatedBarrier(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptParsedArgs[0], g_ScriptCompilerAnimSpeed, 0, 1,
                g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            Barrier_ConfigureModelTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 1, Script_ParseInt(scriptVarId));
            Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_MOVING_TRIG:
            Script_SpawnMovingTrigger(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_SPECIFIC_BARR:
            ScriptCmd_CreateAnimatedBarrier(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_MPHONES:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 12,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_MODEL_DOOR:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            g_ScriptParsedArgs[1] = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].objectType = Map_RegisterAnimatedBarrier(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptParsedArgs[0], g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[1], 0,
                g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            Barrier_ConfigureModelTrigger(g_ScriptObjectsRegistry[registryIdx].objectType, 2, g_ScriptParsedArgs[0]);
            Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_GTA_DEMAND:
            g_ParsedCoordX = Script_ParseInt(scriptVarId);
            g_ParsedCoordY = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].objectType = ExportList_RegisterEntry(g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed,
                g_ParsedCoordX, g_ParsedCoordY);
            break;
        case SCRIPT_DECL_BOMBSHOP_COST:
            g_CarBombEquipCost = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_PHONE_TOGG:
            g_ScriptParsedArgs[0] = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptCompilerOrientation]].objectType;
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 13,
                g_ScriptParsedArgs[0], g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_SPECIFIC_DOOR:
            Script_SpawnSpecificDoor(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_TARGET_SCORE:
            g_ObjectiveSingleTargetValue = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_DUM_MISSION_TRIG:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 14,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, target->objectType, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 14,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CORRECT_MOD_TRIG:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 15,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[0], g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CORRECT_CAR_TRIG:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 16,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CLOCK_START:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 17,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CLOCK_STOP:
            target = Script_GetVariableObjectInline(g_ScriptCompilerOrientation);
            target->firstParsedArg = registryIdx;
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 18,
                target->objectType, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            ScriptTrigger_SetPrimaryTargetEntity(target->objectType, g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_MIDPOINT_MULTI:
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 19,
                -1, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            Mission_RegisterRouteStep(g_MissionRouteStepCount, g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_MID_MULTI_SETUP:
            /* Link each midpoint to the next one in the chain until a non-midpoint is reached. */
            chainLength = 0;
            chainContinues = true;
            g_ScriptParsedArgs[0] = g_ScriptCompilerOrientation;
            do
            {
                ++chainLength;
                current = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
                next = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[current->firstParsedArg]];
                g_ScriptParsedArgs[0] = current->firstParsedArg;
                ScriptTrigger_SetPrimaryTargetEntity(current->objectType, next->objectType);
                if (next->scriptOpcode != SCRIPT_DECL_MIDPOINT_MULTI)
                    chainContinues = false;
            } while (chainContinues);
            Mission_LoadLevelScript_Nullsub(chainLength);
            break;
        case SCRIPT_DECL_FINAL_MULTI:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 20,
                -1, g_ScriptCompilerOrientation, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            Mission_RegisterRouteStep(g_MissionRouteStepCount, g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_POWERUP:
            g_ScriptObjectsRegistry[registryIdx].configObj.worldY = (g_ScriptObjectsRegistry[registryIdx].configObj.worldY << 6) + 32;
            g_ScriptObjectsRegistry[registryIdx].configObj.worldZ = (g_ScriptObjectsRegistry[registryIdx].configObj.worldZ << 6) + 32;
            g_ScriptObjectsRegistry[registryIdx].configObj.config.worldZ <<= 6;
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_BLOCK_INFO:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            break;
        case SCRIPT_DECL_SPECIFIC_DOOR_BOMB:
            ScriptCmd_CreateScriptGate(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_MOVING_TRIG_HIRED:
            target = Script_GetVariableObjectInline(g_ScriptCompilerOrientation);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
            {
                vehicle = Vehicle_GetFromId(target->objectType);
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 22,
                    vehicle->vehicle_id, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 22,
                    -1, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CARBOMB_TRIG:
            target = Script_GetVariableObjectInline(g_ScriptCompilerOrientation);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
            {
                vehicle = Vehicle_GetFromId(target->objectType);
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 24, g_ScriptCompilerAnimSpeed, 0,
                    vehicle->vehicle_id, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 24, g_ScriptCompilerAnimSpeed, 0, -1,
                    g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_DAMAGE_TRIG:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 25,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_GUN_TRIG:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 26,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_GUN_SCREEN_TRIG:
            target = Script_GetVariableObjectInline(g_ScriptCompilerAnimSpeed);
            if (target->scriptOpcode == SCRIPT_DECL_LIVE_PED)
            {
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 27,
                    g_ScriptCompilerOrientation, 0, target->objectType, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
            {
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 27,
                    g_ScriptCompilerOrientation, 0, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
                g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            }
            break;
        case SCRIPT_DECL_CARDESTROY_TRIG:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
            target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
            {
                vehicle = Vehicle_GetFromId(target->objectType);
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 28,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, vehicle->vehicle_id,
                    g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 28,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_CARWAIT_TRIG:
            target = Script_GetVariableObjectInline(g_ScriptCompilerAnimSpeed);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
            {
                vehicle = Vehicle_GetFromId(target->objectType);
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 29, g_ScriptCompilerOrientation, 0,
                    vehicle->vehicle_id, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 29, g_ScriptCompilerOrientation, 0, -1,
                    g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_PEDCAR_TRIG:
            Script_SpawnPedCarTrigger(registryIdx, scriptVarId);
            break;
        case SCRIPT_DECL_CANNON_START:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 31,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_DUM_PED_BLOCK_TRIG:
            g_ScriptParsedArgs[0] = Mission_TextParseIntegerToken();
            target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_ScriptParsedArgs[0]]];
            if (target->scriptOpcode != SCRIPT_DECL_LIVE_PED)
            {
                g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptParsedArgs[0];
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 21,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, target->objectType, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
            {
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 21,
                    g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, -1, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            break;
        case SCRIPT_DECL_PARKED_PIXELS:
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, -1,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed);
            vehicleHandle = Vehicle_SpawnAmbientAtCoordinates(g_ParsedCoordX << 16, g_ParsedCoordY << 16,
                g_ParsedCoordZ >> 6, g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0);
            g_ScriptObjectsRegistry[registryIdx].objectType = vehicleHandle;
            if (vehicleHandle > -1)
            {
                vehicle = Vehicle_GetFromId(vehicleHandle);
                vehicle->scriptObjectType = scriptVarId;
                g_ScriptObjectsRegistry[registryIdx].scriptOpcode = SCRIPT_DECL_CAR;
                vehicle->entity_type = 0;
                if (!g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags)
                    g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            }
            break;
        case SCRIPT_DECL_CHOPPER_ENDPOINT:
            ActiveScript_SetTarget2(g_ParsedCoordX << 16, g_ParsedCoordY << 16);
            break;
        case SCRIPT_DECL_MISSION_COUNTER:
            g_PrimaryObjectiveScriptObjectIdx = registryIdx;
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_PrimaryObjectiveMissionTotal = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_SECRET_MISSION_COUNTER:
            g_SecondaryObjectiveScriptObjectIdx = registryIdx;
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_SecondaryObjectiveTargetTotal = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_MISSION_TOTAL:
            g_ScriptObjectsRegistry[registryIdx].objectType = g_ScriptCompilerOrientation;
            g_PrimaryObjectiveTargetTotal = g_ScriptCompilerOrientation;
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerOrientation;
            break;
        case SCRIPT_DECL_CARSTUCK_TRIG:
            target = Script_GetVariableObjectInline(g_ScriptCompilerAnimSpeed);
            g_ScriptObjectsRegistry[registryIdx].firstParsedArg = g_ScriptCompilerAnimSpeed;
            if (target->scriptOpcode != SCRIPT_DECL_FUTURECAR)
            {
                vehicle = Vehicle_GetFromId(target->objectType);
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 32, g_ScriptCompilerOrientation, 0,
                    vehicle->vehicle_id, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            }
            else
                g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(0, 0, 0, 32, g_ScriptCompilerOrientation, 0, -1,
                    g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        case SCRIPT_DECL_BASIC_BARRIER:
            g_ScriptParsedArgs[0] = Script_ParseInt(scriptVarId);
            barrierIdx = Map_RegisterAnimatedBarrier(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, g_ScriptParsedArgs[0], 0, 0,
                g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            g_ScriptObjectsRegistry[registryIdx].objectType = barrierIdx;
            Barrier_InitializeScriptState(barrierIdx, 1);
            Barrier_WakeUp(g_ScriptObjectsRegistry[registryIdx].objectType);
            break;
        case SCRIPT_DECL_ALT_DAMAGE_TRIG:
            g_ScriptObjectsRegistry[registryIdx].objectType = ScriptEntity_AllocateLiveState(g_ParsedCoordX, g_ParsedCoordY, g_ParsedCoordZ, 33,
                g_ScriptCompilerOrientation, g_ScriptCompilerAnimSpeed, 0, g_ScriptObjectsRegistry[registryIdx].configObj.auxFlags);
            break;
        default:
            sys_FatalEngineError(ERR_IMPROPER_OBJECT_TYPE_IN_MISSION, 304, scriptVarId);
            break;
        }
        if (addToWorkingMemory == true && g_ScriptWorkingMemoryCount < 90000)
        {
            g_ScriptWorkingMemory[g_ScriptWorkingMemoryCount] = registryIdx;
            g_ScriptWorkingMemoryCount++;
        }
    }

    /* Instruction stream: "entryPoint COMMAND varId param2 param3 param4 score", ended by a negative entry point. */
    instrCount = 0;
    instr = g_MissionScriptTable;
    while ((entryPoint = Mission_TextParseIntegerToken()) >= 0)
    {
        cmdIdx = 0;
        g_ScriptEntryPointTable[entryPoint] = instrCount;
        cmd = -1;
        Script_GetNextToken(token);
        if (*g_ScriptCommandKeywords)
        {
            command = g_ScriptCommandKeywords;
            do
            {
                if (cmd != -1)
                    break;
                if (!strcmp(*command, token))
                {
                    cmd = cmdIdx;
                }
                else
                {
                    command++;
                    cmdIdx++;
                }
            } while (*command);
        }
#ifdef ATG_ENHANCEMENTS
        /* gta_uk.exe 004FED68: extra keywords 150/151, handlers 0045BB30/0045BBC0. */
        if (cmd == -1)
            cmd = Campaign_FindScriptCommand(token);
#endif
        instr->opcode = cmd;
        instr->scriptVarId = Mission_TextParseIntegerToken();
        instr->param2 = Mission_TextParseIntegerToken();
        instr->param3 = Mission_TextParseIntegerToken();
        instr++;
        instr[-1].param4 = Mission_TextParseIntegerToken();
        instr[-1].scoreAmount = Mission_TextParseIntegerToken();
        ++instrCount;
        if (instr[-1].opcode == SCRIPT_CMD_MISSION_END)
            ++g_LevelTotalPhoneCount;
    }
    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        g_ScriptThreadInstructionPtrs[i] = 0;
        g_ScriptThreadTimers[i] = 0;
        g_ScriptThreadExecState[i] = 1;
        g_ScriptThreadBoundTriggerIdx[i] = 0;
        g_ScriptThreadInUseFlags[i] = 1;
        g_ScriptThreadParentIdMap[i] = -1;
    }
    memset(&g_ScriptThreadInUseFlags[4], 0, 56);
    g_IsScriptFailureTriggered = 0;
    if (g_TotalScriptObjectCount)
        Vehicle_SyncPoolToRegistry(g_TotalScriptObjectCount);
    if (g_LevelAmbientPoliceEnabled == 1)
        Level_StartGameplaySystems();
}

//----- (00482090) --------------------------------------------------------
void ScriptSystem_UpdateScheduler()
{
    int32_t activeCount;
    int32_t i;
    int32_t j;
    int16_t instrPtr;
    int32_t player;
    int16_t status;

    activeCount = 0;
    Level_UpdateProximityTriggers();
    if (g_IsScriptCacheDirty)
    {
        for (i = 0; i < 32; i++)
        {
            if (g_ScriptThreadInUseFlags[i])
            {
                instrPtr = g_ScriptThreadInstructionPtrs[i];
                if (g_ScriptInstructionCacheMap[i] != instrPtr)
                {
                    for (j = 0; j < 65536; j++)
                    {
                        if (g_ScriptEntryPointTable[j] == instrPtr)
                            break;
                    }
                    g_ScriptInstructionCacheMap[i] = instrPtr;
                }
            }
        }
    }
    for (g_CurrentScriptThreadId = 0; g_CurrentScriptThreadId < 32; g_CurrentScriptThreadId++)
    {
        if (g_ScriptThreadInUseFlags[g_CurrentScriptThreadId])
            Game_MissionScriptDispatcher();
    }
    for (i = 0; i < 4; i++)
        activeCount += g_ScriptThreadInUseFlags[i];
    for (player = PlayerList_GetFirstId(); player >= 0; player = PlayerList_GetNextId(player))
    {
        if (Player_ShouldVehicleWreckKillDriver(player) && Ped_IsHealthZero(g_ScriptThreadPriority[player])
            && g_PlayerRespawnDelayTimers[player] != -1)
        {
            if (!g_PlayerRespawnDelayTimers[player])
            {
                if (!Player_ProcessDeathOrArrestSequence(player))
                {
                    g_ScriptThreadInUseFlags[player] = 0;
                    g_PlayerRespawnDelayTimers[player] = -1;
                    g_PlayerMissionStatus[player] = 3;
                }
                else
                {
                    g_PlayerRespawnDelayTimers[player] = 1;
                }
            }
            else
            {
                g_PlayerRespawnDelayTimers[player]++;
                if (g_PlayerRespawnDelayTimers[player]
                    >= (Player_GetLastVehicleInteractionState(player) == VINTERACTION_STATE_ON_FOOT ? 87 : 100))
                {
                    Player_ExecuteRespawnSequence(player);
                    g_PlayerRespawnDelayTimers[player] = 0;
                }
            }
        }
    }
    if (!activeCount && !g_IsScriptFailureTriggered)
    {
        status = g_PlayerMissionStatus[g_LocalPlayerId];
        if (status == 1)
            Alarm_ScheduleEvent(1, status);
        else
            Alarm_ScheduleEvent(90, status);
        g_IsScriptFailureTriggered = 1;
    }
}
static __inline void Script_DispatchBranch2(void)
{
    int32_t pc = g_ScriptInstructionPtr;
    MissionInstruction* instr;
    int32_t thread;

    instr = &g_MissionScriptTable[pc];
    if (instr->param2 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    thread = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[thread] = 1;
    if (instr->param2 == -1)
    {
        ScriptThread_Terminate(thread);
        g_ScriptInstructionPtr = 0;
    }
    else if (instr->param2)
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->param2];
    else
        g_ScriptInstructionPtr = pc + 1;
}
static __inline void Script_DispatchBranch3(void)
{
    int32_t pc = g_ScriptInstructionPtr;
    MissionInstruction* instr;
    int32_t thread;

    instr = &g_MissionScriptTable[pc];
    if (instr->param3 < 0)
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
    thread = g_CurrentScriptThreadId;
    g_ScriptThreadExecState[thread] = 1;
    if (instr->param3 == -1)
    {
        ScriptThread_Terminate(thread);
        g_ScriptInstructionPtr = 0;
    }
    else if (instr->param3)
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->param3];
    else
        g_ScriptInstructionPtr = pc + 1;
}
static __inline void Script_DispatchThreadBranch3(int32_t thread)
{
    int32_t pc = g_ScriptInstructionPtr;
    MissionInstruction* instr = &g_MissionScriptTable[pc];

    if (instr->param3 < 0)
        g_ScriptThreadInUseFlags[thread] = 0;
    g_ScriptThreadExecState[thread] = 1;
    if (instr->param3 == -1)
    {
        ScriptThread_Terminate(thread);
        g_ScriptInstructionPtr = 0;
    }
    else if (instr->param3)
        g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->param3];
    else
        g_ScriptInstructionPtr = pc + 1;
}
static __inline void Script_KillProcessThread(ScriptObjectRegisterIndex registerIdx)
{
    int32_t thread;

    if (ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[0]].param4, registerIdx) != -1)
    {
        thread = ScriptObject_RetrieveDataInline(g_MissionScriptTable[g_ScriptParsedArgs[0]].param4, registerIdx);
        ScriptThread_Deactivate(thread);
        g_ScriptThreadInstructionPtrs[thread] = 0;
        g_ScriptThreadFlags[thread] = 0;
        g_ScriptThreadTimers[thread] = 0;
        g_ScriptThreadBoundTriggerIdx[thread] = 0;
        g_ScriptThreadHandles[thread] = -1;
        ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[0]].param4, registerIdx, -1);
    }
}
static __inline int32_t ScriptObject_FindFreeDataSlotInline(void)
{
    int32_t* data;
    int32_t i;

    /* data walks register 0 of each entry: data[0..2] are registers 0-2
     * and data[-4] is the entry's declaration type. */
    i = 1399;
    data = &g_ScriptObjectsRegistry[1399].configObj.worldY;
    while (data[0] != -1 || data[1] != -1 || data[2] != -1 || data[-4] != -1)
    {
        data = (int32_t*)((uint8_t*)data - sizeof(ScriptObjectEntry));
        --i;
        if (data < &g_ScriptObjectsRegistry[0].configObj.worldY)
            return -1;
    }
    return i;
}

//----- (00482250) --------------------------------------------------------
void Game_MissionScriptDispatcher()
{
    MissionInstruction* instr;
    int16_t status;
    uint32_t opcode;
    ScriptObjectEntry* entry;
    VehicleEntityMaster* vehicle;
    ScriptObjectEntry* target;
    PedEntityStruct* driver;
    int32_t objectType;
    int32_t thread;
    ScriptObjectRegisterIndex registerIdx;
    int32_t newThread;
    TrackingTargetContext* tracker;
    MapRect* view;
    int32_t scriptVarId;
    PedEntityStruct* ped;
    int32_t registryIdx;
    int32_t nextPC;
    int16_t briefPC;
    int32_t radius;
    int32_t tileX;
    int32_t tileY;
    int32_t slot;
    int32_t i;
    int16_t vehicleId;
    int32_t outHeading;
    int16_t execState;
    int16_t* state;
    int32_t outWorldZ;
    int32_t outWorldY;
    int32_t outWorldX;
    int16_t parentId;

    thread = g_CurrentScriptThreadId;
    g_ScriptInstructionPtr = g_ScriptThreadInstructionPtrs[thread];
    g_CurrentScriptThreadTimer = g_ScriptThreadTimers[thread];
    g_ScriptTrackerTargetNodeId = g_ScriptThreadPriority[thread];
    parentId = g_ScriptThreadParentIdMap[thread];
    g_ScriptParentThreadId = thread;
    if (parentId > -1)
    {
        do
            g_ScriptParentThreadId = g_ScriptThreadParentIdMap[g_ScriptParentThreadId];
        while (g_ScriptThreadParentIdMap[g_ScriptParentThreadId] > -1);
    }
    instr = &g_MissionScriptTable[g_ScriptInstructionPtr];
    // Retail loads the opcode as an unsigned word before the jump-table bound check.
    opcode = (uint16_t)instr->opcode;
#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 0045F5B0 dispatches the additional moving red-arrow commands. */
    if (Campaign_ExecuteScriptCommand(opcode))
        opcode = SCRIPT_CMD_DONOWT;
#endif
    switch (opcode)
    {
    default:
        sys_FatalEngineError(ERR_INVALID_MISSION_PROCESSING_STATE, 228, Script_FindEntryPointIndexInline(g_ScriptInstructionPtr));
        break;
    case SCRIPT_CMD_LOCATE_STOPPED:
        ScriptCmd_LocateStopped();
        break;
    case SCRIPT_CMD_DESTROY:
        ScriptCmd_Destroy();
        break;
    case SCRIPT_CMD_ANSWER:
        ScriptCmd_Answer();
        break;
    case SCRIPT_CMD_STEAL:
        ScriptCmd_Steal();
        break;
    case SCRIPT_CMD_SURVIVE:
        ScriptCmd_Survive();
        break;
    case SCRIPT_CMD_HUNTON:
        ScriptCmd_HuntOn();
        break;
    case SCRIPT_CMD_HUNTOFF:
        AI_ReleaseActorTracker(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_DRIVEON:
    case SCRIPT_CMD_DONOWT:
    case SCRIPT_CMD_DUMMY_7A:
    case SCRIPT_CMD_DUMMY_7B:
        break;
    case SCRIPT_CMD_DUMMYON:
        ScriptOpcode_FinalizeVehicleObjective();
        break;
    case SCRIPT_CMD_SENDTO:
        ScriptOpcode_CreateMissionVehicle();
        break;
    case SCRIPT_CMD_END:
        status = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
        g_PlayerMissionStatus[thread] = status;
        if (parentId > -1)
        {
            do
            {
                g_CurrentScriptThreadId = g_ScriptThreadParentIdMap[g_CurrentScriptThreadId];
                g_PlayerMissionStatus[g_CurrentScriptThreadId] = status;
                g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
            } while (g_ScriptThreadParentIdMap[g_CurrentScriptThreadId] > -1);
        }
        break;
    case SCRIPT_CMD_MAKEOBJ:
        ScriptCmd_SpawnObjectAtTile();
        break;
    case SCRIPT_CMD_EXPLODE:
        ScriptCmd_Explode();
        break;
    case SCRIPT_CMD_OBTAIN:
        ScriptCmd_AttachObjectToPed();
        break;
    case SCRIPT_CMD_THROW:
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        ScriptCmd_ThrowObjectAtVehicle(
            objectType,
            g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]].objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_BRIEF:
        ScriptCmd_Brief();
        break;
    case SCRIPT_CMD_MPHONE:
        ScriptCmd_AnswerMultiPayphone();
        break;
    case SCRIPT_CMD_DISABLE:
        ScriptTrigger_Disable(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        g_ScriptThreadBoundTriggerIdx[g_CurrentScriptThreadId] = -1;
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_ENABLE:
        ScriptCmd_Enable();
        break;
    case SCRIPT_CMD_DECCOUNT:
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
#ifdef ATG_ENHANCEMENTS
        GameMode_NoteCounter((int32_t)(entry - g_ScriptObjectsRegistry), -1, 0, entry->objectType);
#endif
        if (--entry->objectType > 0)
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        else
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_GOTO:
        ScriptCmd_Goto();
        break;
    case SCRIPT_CMD_CRANE:
        ScriptCmd_Crane();
        break;
    case SCRIPT_CMD_PARK:
        ScriptCmd_Park();
        break;
    case SCRIPT_CMD_SETBOMB:
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        Vehicle_InitializeSpawnHealth(objectType, g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_ESCORT:
        ScriptOpcode_CreateConvoyFollower();
        break;
    case SCRIPT_CMD_ARROW:
        ScriptCmd_PointArrow();
        break;
    case SCRIPT_CMD_LOCK_DOOR:
        Vehicle_SetDoorsLocked(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_UNLOCK_DOOR:
        Vehicle_SetDoorsUnlocked(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_EXPL_LAST:
        ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
        if (ped->targetVehicleHandle > -1
            && Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) != VINTERACTION_STATE_IN_TRAIN)
        {
            Vehicle_SetDamageFull(ped->targetVehicleHandle);
        }
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_DROP_ON:
        ScriptCmd_DropItemOnTileCenter();
        break;
    case SCRIPT_CMD_PED_ON:
        ScriptCmd_CreatePed();
        break;
    case SCRIPT_CMD_KILL_DROP:
        ScriptCmd_DeleteItem();
        break;
    case SCRIPT_CMD_CAR_ON:
        ScriptCmd_CreateCar();
        break;
    case SCRIPT_CMD_ARMEDMESS:
        HUD_PrintTextMessage(GetLanguageTextString(s_Text_BombArmed), 0);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_DISARMMESS:
        HUD_PrintTextMessage(GetLanguageTextString("bomb_off"), 0);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_ARROW_OFF:
        HUD_DisableObjectiveArrow();
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_P_BRIEF:
        ScriptCmd_DisplayPagerBrief();
        break;
    case SCRIPT_CMD_PED_SENDTO:
        ScriptCmd_Ped_SendTo();
        break;
    case SCRIPT_CMD_WAIT_FOR_PED:
        ScriptCmd_CheckCharAtLocation();
        break;
    case SCRIPT_CMD_PED_BACK:
        ScriptCmd_OrderCharacterEnterCarAsPassenger();
        break;
    case SCRIPT_CMD_SETUP_REPO:
        g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].firstParsedArg = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_DO_REPO:
        ScriptCmd_DoRepo();
        break;
    case SCRIPT_CMD_KILL_OBJ:
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        entry->scriptOpcode = SCRIPT_DECL_DESTROYED_OBJECT;
        GlobalObject_TryDestroyInstance(entry->objectType);
        Script_UnregisterTrackedObject(entry->objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_DO_GTA:
        ScriptCmd_WaitForExportList();
        break;
    case SCRIPT_CMD_MISSION_END:
        if (parentId > -1)
        {
            do
                thread = g_ScriptThreadParentIdMap[thread];
            while (g_ScriptThreadParentIdMap[thread] > -1);
        }
        if (instr->scoreAmount > 0)
            Player_AddScore(thread, instr->scoreAmount, 100, 100, 100, 0);
        Player_PickupAddScoreMultiplier(g_ScriptParentThreadId, 1);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_EXPLODE_CAR:
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        if (objectType > -1)
            Vehicle_SetDamageFull(objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_START_MODEL:
        ScriptCmd_StartModel();
        break;
    case SCRIPT_CMD_DO_MODEL:
        ScriptCmd_UpdateModelTransformation();
        break;
    case SCRIPT_CMD_RETURN_CONTROL:
        ScriptCmd_StopModel();
        break;
    case SCRIPT_CMD_KILL_CAR:
        ScriptCmd_KillCar();
        break;
    case SCRIPT_CMD_ARROWPED:
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        if (objectType > -1)
            Script_SetObjectiveArrowToLocation(objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_ARROWCAR:
        registryIdx = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        if (g_ScriptObjectsRegistry[registryIdx].objectType > -1)
            Script_SetObjectiveArrowToVehicle(g_ScriptObjectsRegistry[registryIdx].objectType);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_REMAP_PED:
        ScriptCmd_RemapPed();
        break;
    case SCRIPT_CMD_REMAP_CAR:
        ScriptCmd_RemapCar();
        break;
    case SCRIPT_CMD_ARE_BOTH_ONSCREEN:
        ScriptCmd_AreBothOnscreen();
        break;
    case SCRIPT_CMD_THROW_TO_POINT:
        ScriptCmd_ExplodeObjectTowardLocation();
        break;
    case SCRIPT_CMD_GOTO_DROPOFF:
        ScriptCmd_GoToDropoff();
        break;
    case SCRIPT_CMD_MODEL_HUNT:
        ScriptCmd_ModelHunt();
        break;
    case SCRIPT_CMD_MODEL_FUTURE:
        ScriptCmd_TrySpawnVehicle();
        break;
    case SCRIPT_CMD_STARTUP:
        if (!g_SpecialScriptVariableCount)
        {
            Alarm_Register(10, 0, 20);
            ScriptTrigger_SetStateBusy(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
            g_SpecialScriptVariableCount = 1;
        }
        break;
    case SCRIPT_CMD_CHECK_PEDBACK:
        ScriptCmd_IsPedPassenger();
        break;
    case SCRIPT_CMD_START_HIRED_ESC:
        ScriptCmd_StartHiredEscort();
        break;
    case SCRIPT_CMD_DUMMY_OFF:
        ScriptCmd_DummyOff();
        break;
    case SCRIPT_CMD_POWERUP_ON:
        ScriptCmd_SpawnMapObject();
        break;
    case SCRIPT_CMD_PLAIN_EXPL_BUILDING:
        ScriptCmd_PlainExplodeBuilding();
        break;
    case SCRIPT_CMD_CHANGE_BLOCK:
        ScriptCmd_ChangeBlock();
        break;
    case SCRIPT_CMD_CHANGE_TYPE:
        ScriptCmd_ChangeBlockType();
        break;
    case SCRIPT_CMD_P_BRIEF_TIMED:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
#ifdef ATG_ENHANCEMENTS
        {
            int32_t briefSeconds = g_MissionScriptTable[g_ScriptInstructionPtr].param4;

            if (briefSeconds > 0)
            {
                briefSeconds += Settings_ExtendMissionTimer(SETTINGS_EXTEND_TIMER_SECONDS);
                if (briefSeconds > 65535)
                    briefSeconds = 65535;
            }
            HUD_DisplayTimedBrief(
                (uint16_t)briefSeconds,
                g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount,
                g_ScriptParentThreadId);
        }
#else
        HUD_DisplayTimedBrief(
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount,
            g_ScriptParentThreadId);
#endif
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_CHANGE_PED_TYPE:
        ScriptCmd_ChangePedType();
        break;
    case SCRIPT_CMD_DOOR_ON:
        if (Barrier_ResetState(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType))
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_DOOR_OFF:
        if (Barrier_WakeUp(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType))
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_WRECK_CURR_TRAIN:
        g_ScriptParsedArgs[0] = Player_GetOccupiedTrainHandle(g_ScriptParentThreadId);
        if (g_ScriptParsedArgs[0] == -1)
        {
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
        {
            Train_ForceDerailment(g_ScriptParsedArgs[0]);
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_OPEN_DOOR:
        ScriptCmd_OpenDoor();
        break;
    case SCRIPT_CMD_CLOSE_DOOR:
        ScriptCmd_CloseDoor();
        break;
    case SCRIPT_CMD_PED_OUT_OF_CAR:
        ScriptCmd_ProcessVehicleExit();
        break;
    case SCRIPT_CMD_BANK_ROBBERY:
        ScriptCmd_BankRobbery();
        break;
    case SCRIPT_CMD_DELAY_CRIME:
        ScriptCmd_DelayCrime();
        break;
    case SCRIPT_CMD_GET_DRIVER_INFO:
        ScriptCmd_GetDriverInfo();
        break;
    case SCRIPT_CMD_KILL_PED:
        ScriptCmd_KillPed();
        break;
    case SCRIPT_CMD_BANK_ALARM_ON:
        ScriptCmd_BankAlarmOn();
        break;
    case SCRIPT_CMD_BANK_ALARM_OFF:
        Audio_FreeFireOrAlarmEmitterSlot(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].firstParsedArg);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_GARAGE_SEND:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        if (ActorTracker_RegisterEntity_Priority10(
            objectType,
            g_ParsedCoordX >> 6,
            g_ParsedCoordY >> 6,
            g_ParsedCoordZ >> 6) != -1)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_DUMMY_DRIVE_ON:
        ScriptCmd_StartDriver();
        break;
    case SCRIPT_CMD_PLAYER_ARE_BOTH_ONSCREEN:
        vehicleId = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        if (!Player_GetLastVehicleInteractionState(g_ScriptParentThreadId))
            g_ScriptParsedArgs[0] = Vehicle_IsWithinAnyPlayerView(Vehicle_GetFromId(Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId)));
        else if (Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) == VINTERACTION_STATE_ON_FOOT)
            g_ScriptParsedArgs[0] = Entity_CheckCameraVisibility(Pedestrian_GetFromId(Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId)));
        else
            g_ScriptParsedArgs[0] = 0;
        if (g_ScriptParsedArgs[0] && Vehicle_IsWithinAnyPlayerView(Vehicle_GetFromId(vehicleId)))
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_CHECK_CAR:
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        if (entry->objectType > -1
            && !Player_GetLastVehicleInteractionState(g_ScriptParentThreadId)
            && Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId) == entry->objectType)
        {
            if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > -1)
            {
                if (Vehicle_GetFromId(Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId))->palette_index == g_MissionScriptTable[g_ScriptInstructionPtr].param4)
                {
                    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
                    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                    break;
                }
            }
            else
            {
                Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
                g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
                break;
            }
        }
        Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_WAIT_FOR_PLAYER:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        tracker = Player_ResolveLastValidTrackingContext(g_ScriptParentThreadId);
        tileX = tracker->world_pos_x >> 22;
        radius = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        tileY = g_ParsedCoordY >> 6;
        if ((g_ParsedCoordX >> 6) - radius > tileX
            || (radius + (g_ParsedCoordX >> 6) < tileX && tracker->world_pos_y >> 22 < tileY - radius)
            || tracker->world_pos_y >> 22 > tileY + radius)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        break;
    case SCRIPT_CMD_EXPL_PED:
        Pedestrian_Explode(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_PARKED_ON:
        scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        vehicleId = Vehicle_SpawnAmbientOnTile(
            g_ParsedCoordX >> 6,
            g_ParsedCoordY >> 6,
            g_ParsedCoordZ >> 6,
            entry->objectType,
            entry->firstParsedArg,
            g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        if (vehicleId > -1)
        {
            Map_EvictObjectsOnTile(
                g_ParsedCoordX + 32,
                g_ParsedCoordY + 32,
                g_ParsedCoordZ,
                vehicleId,
                entry->objectType,
                entry->firstParsedArg);
            entry->objectType = vehicleId;
            vehicle = Vehicle_GetFromId(vehicleId);
            vehicle->scriptObjectType = scriptVarId;
            vehicle->entity_type = 0;
            entry->scriptOpcode = SCRIPT_DECL_CAR;
            if (!entry->configObj.auxFlags)
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_KICKSTART:
        g_ScriptParsedArgs[0] = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        g_ScriptParsedArgs[1] = ScriptThread_Spawn(g_ScriptParentThreadId, -1, g_ScriptParsedArgs[0]);
        g_ScriptParsedArgs[0] = !g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId
            ? g_ScriptInstructionPtr + 1
            : g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        g_ScriptThreadInstructionPtrs[g_ScriptParsedArgs[1]] = g_ScriptParsedArgs[0];
        g_ScriptThreadFlags[g_ScriptParsedArgs[1]] = g_ScriptThreadFlags[g_CurrentScriptThreadId];
        g_ScriptThreadExecState[g_ScriptParsedArgs[1]] = 1;
        g_ScriptThreadInUseFlags[g_ScriptParsedArgs[1]] = 1;
        g_ScriptParsedArgs[0] = g_ScriptInstructionPtr;
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        g_MissionScriptTable[g_ScriptParsedArgs[0]].param4 = ScriptObject_FindFreeDataSlotInline();
        ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[0]].param4, SCRIPT_OBJ_REG_0, g_ScriptParsedArgs[1]);
        g_MissionScriptTable[g_ScriptParsedArgs[0]].scoreAmount = g_CurrentScriptThreadId;
        break;
    case SCRIPT_CMD_IS_PED_IN_CAR:
        registryIdx = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        if (g_ScriptObjectsRegistry[registryIdx].objectType > -1)
        {
            ped = Pedestrian_GetFromId(g_ScriptObjectsRegistry[registryIdx].objectType);
            if (ped->ai_role == PED_AI_ROLE_DRIVER || ped->ai_role == PED_AI_ROLE_PASSENGER)
            {
                if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > -1
                    && Vehicle_GetFromId(ped->targetVehicleHandle)->model_id != g_MissionScriptTable[g_ScriptInstructionPtr].param4)
                {
                    Script_DispatchBranch3();
                }
                else
                {
                    Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
                    Script_DispatchBranch2();
                }
                break;
            }
        }
        Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_CANCEL_BRIEFING:
        briefPC = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        Audio_SetMuteSystemFlagFalse();
        HUD_DismissMessageByAssociatedId(g_MissionScriptTable[briefPC].scoreAmount);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_FREEZE_TIMED:
        Player_SetInvincibilityTime(g_ScriptParentThreadId, g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_FREEZE_ENTER:
        Player_SetDisableInteractionProcessing(g_ScriptParentThreadId, 1);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_UNFREEZE_ENTER:
        Player_SetDisableInteractionProcessing(g_ScriptParentThreadId, 0);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_EXPL_NO_FIRE:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        Script_SpawnSingleExplosionWrapped(
            g_ParsedCoordX >> 6,
            g_ParsedCoordY >> 6,
            g_ParsedCoordZ >> 6,
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            g_ScriptParentThreadId);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_KILL_PROCESS:
        g_ScriptParsedArgs[0] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        Script_KillProcessThread(SCRIPT_OBJ_REG_0);
        Script_KillProcessThread(SCRIPT_OBJ_REG_1);
        Script_KillProcessThread(SCRIPT_OBJ_REG_2);
        Script_KillProcessThread(SCRIPT_OBJ_REG_3);
        if (g_MissionScriptTable[g_ScriptParsedArgs[0]].scoreAmount > -1)
            g_MissionScriptTable[g_ScriptParsedArgs[0]].scoreAmount = -1;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_NEXT_KICK:
        g_ScriptParsedArgs[0] = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        newThread = ScriptThread_Spawn(g_ScriptParentThreadId, -1, g_ScriptParsedArgs[0]);
        g_ScriptParsedArgs[0] = !g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId
            ? g_ScriptInstructionPtr + 1
            : g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        g_ScriptThreadInstructionPtrs[newThread] = g_ScriptParsedArgs[0];
        g_ScriptThreadExecState[newThread] = 1;
        g_ScriptThreadInUseFlags[newThread] = 1;
        g_ScriptThreadFlags[newThread] = g_ScriptThreadFlags[g_CurrentScriptThreadId];
        g_ScriptParsedArgs[1] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
        if (ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_0) == -1)
            ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_0, newThread);
        else if (ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_1) == -1)
            ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_1, newThread);
        else if (ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_2) == -1)
            ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_2, newThread);
        else if (ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_3) == -1)
            ScriptObject_StoreData(g_MissionScriptTable[g_ScriptParsedArgs[1]].param4, SCRIPT_OBJ_REG_3, newThread);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KILL_SIDE_PROC:
        g_ScriptParsedArgs[0] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        Script_KillProcessThread(SCRIPT_OBJ_REG_0);
        Script_KillProcessThread(SCRIPT_OBJ_REG_1);
        Script_KillProcessThread(SCRIPT_OBJ_REG_2);
        Script_KillProcessThread(SCRIPT_OBJ_REG_3);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_SET_KILLTRIG:
        registryIdx = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        registerIdx = g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount - 1;
        g_ScriptParsedArgs[0] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].param4];
        g_ScriptParsedArgs[1] = ScriptObject_RetrieveData(g_MissionScriptTable[g_ScriptParsedArgs[0]].param4, registerIdx);
        ScriptTrigger_SetKillThreadId(g_ScriptObjectsRegistry[registryIdx].objectType, g_ScriptParsedArgs[1]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_POWERUP_OFF:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        MapObject_RemoveAtGrid(g_ParsedCoordX << 16, g_ParsedCoordY << 16);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KILL_SPEC_PROC:
        slot = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        g_ScriptParsedArgs[0] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        switch (slot)
        {
        case 1:
            Script_KillProcessThread(SCRIPT_OBJ_REG_0);
            break;
        case 2:
            Script_KillProcessThread(SCRIPT_OBJ_REG_1);
            break;
        case 3:
            Script_KillProcessThread(SCRIPT_OBJ_REG_2);
            break;
        case 4:
            Script_KillProcessThread(SCRIPT_OBJ_REG_3);
            break;
        default:
            if (g_MissionScriptTable[g_ScriptParsedArgs[0]].scoreAmount > -1)
                g_MissionScriptTable[g_ScriptParsedArgs[0]].scoreAmount = -1;
            break;
        }
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_SCORE_CHECK:
        if (Player_GetCurrentScore(g_ScriptParentThreadId) >= g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId)
        {
            Player_SetTargetScoreMet(g_ScriptParentThreadId);
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_FRENZY_SET:
        g_ScriptParsedArgs[0] = g_ScriptEntryPointTable[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
        g_MissionScriptTable[g_ScriptParsedArgs[0]].param4 = Player_GetCurrentScore(g_ScriptParentThreadId);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_FRENZY_CHECK:
        g_ScriptParsedArgs[0] = Player_GetCurrentScore(g_ScriptParentThreadId);
        if (g_ScriptParsedArgs[0] - g_MissionScriptTable[g_ScriptInstructionPtr].param4 >= g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId)
        {
            Audio_SetDefaultAmbientVolumes(4);
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_IS_GOAL_DEAD:
        if (!Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId))
        {
            entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
            scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
            if (scriptVarId > 0 && entry->scriptOpcode == SCRIPT_DECL_LIVE_PED)
            {
                /* The goal must have been killed by the named ped. */
                registryIdx = g_ScriptVariableToRegistryMap[scriptVarId];
                if (Pedestrian_GetFromId(entry->objectType)->killerPedHandle != g_ScriptObjectsRegistry[registryIdx].objectType)
                {
                    Script_DispatchBranch3();
                    break;
                }
            }
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_GENERAL_ONSCREEN:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        view = Player_GetViewBoundsPtr(g_ScriptParentThreadId);
        if (!(view->min_x > g_ParsedCoordX
            || view->min_y > g_ParsedCoordY
            || view->max_x < g_ParsedCoordX
            || view->max_y < g_ParsedCoordY))
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_GET_CAR_INFO:
        ped = Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        target = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].param4]];
        if (ped->targetVehicleHandle != -1)
        {
            target->objectType = ped->targetVehicleHandle;
            target->scriptOpcode = SCRIPT_DECL_CAR;
            vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
            vehicle->scriptObjectType = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
            vehicle->entity_type = 0;
            if (target->configObj.auxFlags == 1)
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_START_CHOPPER:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &outWorldX,
            &outWorldY,
            &outWorldZ,
            &outHeading);
        ActiveScript_SpawnHelicopter(
            outWorldX << 16,
            outWorldY << 16,
            outWorldZ << 16,
            outHeading,
            g_ParsedCoordX << 16,
            g_ParsedCoordY << 16,
            g_ParsedCoordZ << 16);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_LOCATE:
        ScriptEntity_ResolveLocation(
            g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId,
            &g_ParsedCoordX,
            &g_ParsedCoordY,
            &g_ParsedCoordZ,
            &g_ParsedScriptHeading);
        ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
        state = &g_ScriptThreadExecState[g_CurrentScriptThreadId];
        if (*state == 1)
        {
            /* First pass: start the optional countdown. */
            if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > 0)
                *state = g_MissionScriptTable[g_ScriptInstructionPtr].param4 + 5;
            else
                ++*state;
        }
        if (Ped_CheckProximityToLocation(
                g_ScriptTrackerTargetNodeId,
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount)
            && ped->ai_role != PED_AI_ROLE_DRIVER
            && ped->ai_role != PED_AI_ROLE_PASSENGER)
        {
            Script_DispatchBranch2();
        }
        else
        {
            thread = g_CurrentScriptThreadId;
            execState = g_ScriptThreadExecState[thread];
            if (execState > 5 && (g_ScriptThreadExecState[thread] = --execState) == 5)
                Script_DispatchThreadBranch3(thread);
        }
        break;
    case SCRIPT_CMD_SPEECH_BRIEF:
        HUD_DisplayMissionSubtitle(g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount, g_ScriptParentThreadId);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_MOBILE_BRIEF:
        HUD_DisplayMobileBrief(g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount, g_ScriptParentThreadId);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_PIXEL_CAR_ON:
        scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        vehicleId = Vehicle_SpawnAmbientAtCoordinates(
            g_ParsedCoordX << 16,
            g_ParsedCoordY << 16,
            g_ParsedCoordZ >> 6,
            entry->objectType,
            entry->firstParsedArg,
            g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        if (vehicleId > -1)
        {
            Map_EvictObjectsOnTile(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                vehicleId,
                entry->objectType,
                entry->firstParsedArg);
            entry->objectType = vehicleId;
            vehicle = Vehicle_GetFromId(vehicleId);
            vehicle->currentDriverEntityHandle = vehicle->vehicle_id + 200;
            vehicle->scriptObjectType = scriptVarId;
            driver = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
            driver->likelyFactionId = 0;
            Script_SetupMissionDriverInline(driver->entity_id, vehicle->vehicle_id);
            vehicle->entity_type = 0;
            if (vehicle->model_id == 41 || vehicle->model_id == 3)
                Driver_SpawnForVehicle(vehicle);
            if (vehicle->model_id == 47)
                Vehicle_InitializeSpawnHealth(vehicleId, 3);
            entry->scriptOpcode = SCRIPT_DECL_CAR;
            if (!entry->configObj.auxFlags)
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_SET_NO_COLLIDE:
        Vehicle_SetAutomatedParkingMode(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_PED_WEAPON:
        objectType = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType;
        Ped_SetEquipedWeaponType(objectType, g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_FREEUP_CAR:
        vehicle = Vehicle_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        vehicle->scriptObjectType = -1;
        vehicle->entity_type = 1;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_MESSAGE_BRIEF:
#ifdef ATG_ENHANCEMENTS
        if (g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount == 2501)
            GameMode_MissionFailed();
        else if (g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount == 2500)
            GameMode_MissionSucceeded();
#endif
        _itoa(g_MissionScriptTable[g_ScriptInstructionPtr].scoreAmount, g_szStringScratchpad, 10);
        HUD_TriggerSubtitleWrapped(GetLanguageTextString(g_szStringScratchpad));
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_PARKED_PIXELS_ON:
        scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
        vehicleId = Vehicle_SpawnAmbientAtCoordinates(
            g_ParsedCoordX << 16,
            g_ParsedCoordY << 16,
            g_ParsedCoordZ >> 6,
            entry->objectType,
            entry->firstParsedArg,
            g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        if (vehicleId > -1)
        {
            Map_EvictObjectsOnTile(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                vehicleId,
                entry->objectType,
                entry->firstParsedArg);
            entry->objectType = vehicleId;
            vehicle = Vehicle_GetFromId(vehicleId);
            vehicle->scriptObjectType = scriptVarId;
            vehicle->entity_type = 0;
            if (!entry->configObj.auxFlags)
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            entry->scriptOpcode = SCRIPT_DECL_CAR;
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        break;
    case SCRIPT_CMD_PED_POLICE:
        Pedestrian_SetPaletteZeroFaction1(Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType));
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_DROP_WANTED_LEVEL:
        ped = Pedestrian_GetFromId(g_ScriptTrackerTargetNodeId);
        if (ped->ai_role != PED_AI_ROLE_ARRESTED && !ped->occupant_anim_state)
        {
            Player_ResetWantedPointsByPedHandle(g_ScriptTrackerTargetNodeId);
            Player_ResetWantedLevelByPedHandle(g_ScriptTrackerTargetNodeId);
        }
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_IS_PED_ARRESTED:
        if (Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType)->ai_role == PED_AI_ROLE_ARRESTED)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_HELL_ON:
        scriptVarId = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[scriptVarId]];
        ScriptEntity_ResolveLocation(scriptVarId, &g_ParsedCoordX, &g_ParsedCoordY, &g_ParsedCoordZ, &g_ParsedScriptHeading);
        entry->objectType = Vehicle_SpawnAmbientOnTile(
            g_ParsedCoordX >> 6,
            g_ParsedCoordY >> 6,
            g_ParsedCoordZ >> 6,
            3,
            entry->firstParsedArg,
            0);
        if (entry->objectType > -1)
        {
            g_ScriptParsedArgs[0] = Map_EvictObjectsOnTile(
                g_ParsedCoordX,
                g_ParsedCoordY,
                g_ParsedCoordZ,
                entry->objectType,
                3,
                entry->firstParsedArg);
            vehicle = Vehicle_GetFromId(entry->objectType);
            vehicle->scriptObjectType = g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId;
            Driver_SpawnForVehicle(vehicle);
            entry->scriptOpcode = SCRIPT_DECL_HELLS;
            Pursuit_Initialize_HellsAngels(vehicle->vehicle_id);
            driver = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
            Ped_SetRemapAndPalette(vehicle->currentDriverEntityHandle, 33);
            driver->likelyFactionId = 0;
            Script_SetupMissionDriverInline(driver->entity_id, vehicle->vehicle_id);
            if (!entry->configObj.auxFlags)
                g_ActiveMissionVehiclePool[g_ActiveMissionVehicleCount++] = vehicle->vehicle_id;
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
            vehicle->entity_type = 0;
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_SET_PED_SPEED:
        Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType)->nativeRunSpeed = g_MissionScriptTable[g_ScriptInstructionPtr].param4;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_IS_PLAYER_ON_TRAIN:
        if (Player_GetLastVehicleInteractionState(g_ScriptParentThreadId) == VINTERACTION_STATE_IN_TRAIN)
        {
            registryIdx = g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId];
            g_ScriptObjectsRegistry[registryIdx].objectType = Player_GetLastVehiclePoolIndex(g_ScriptParentThreadId);
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_WRECK_A_TRAIN:
        Train_ForceDerailment(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_INCCOUNT:
        entry = &g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]];
#ifdef ATG_ENHANCEMENTS
        GameMode_NoteCounter(
            (int32_t)(entry - g_ScriptObjectsRegistry),
            1,
            g_MissionScriptTable[g_ScriptInstructionPtr].param4,
            entry->objectType);
#endif
        ++entry->objectType;
        if (g_MissionScriptTable[g_ScriptInstructionPtr].param4 > -1 && g_MissionScriptTable[g_ScriptInstructionPtr].param4 <= entry->objectType)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_COMPARE:
        if (g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType == g_MissionScriptTable[g_ScriptInstructionPtr].param4)
        {
            if (parentId > -1)
            {
                do
                    thread = g_ScriptThreadParentIdMap[thread];
                while (g_ScriptThreadParentIdMap[thread] > -1);
            }
            if (instr->scoreAmount > 0)
                Player_AddScore(thread, instr->scoreAmount, 100, 100, 100, 0);
            Script_DispatchBranch2();
        }
        else
        {
            nextPC = g_ScriptInstructionPtr;
            if (instr->param3 < 0)
                g_ScriptThreadInUseFlags[thread] = 0;
            g_ScriptThreadExecState[thread] = 1;
            if (instr->param3 == -1)
            {
                ScriptThread_Terminate(thread);
                g_ScriptInstructionPtr = 0;
            }
            else if (instr->param3)
                g_ScriptInstructionPtr = g_ScriptEntryPointTable[instr->param3];
            else
                g_ScriptInstructionPtr = nextPC + 1;
        }
        break;
    case SCRIPT_CMD_RESET:
        for (i = 3; i < 32; ++i)
        {
            if (i != thread && g_ScriptThreadInUseFlags[i]
                && g_ScriptThreadFlags[i] != 1
                && g_ScriptThreadFlags[i] != 2
                && g_MissionScriptTable[g_ScriptThreadInstructionPtrs[i]].opcode != SCRIPT_CMD_MPHONE)
            {
                ScriptThread_Terminate(i);
            }
        }
        Script_CleanupTrackedPeds();
        Script_CleanupTrackedVehicles();
        Script_CleanupOffscreenObjects();
        ScriptTrigger_ResetUnflaggedEntities();
        Barrier_ResetDefaults();
        HUD_DisableObjectiveArrow();
        Audio_StopAllFireEmitters();
        Audio_DeactivateAllAmbientEmitters();
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_KEEP_THIS_PROC:
        g_ScriptThreadFlags[g_CurrentScriptThreadId] = 1;
        if (parentId > -1)
        {
            do
                thread = g_ScriptThreadParentIdMap[thread];
            while (g_ScriptThreadParentIdMap[thread] > -1);
        }
        if (instr->scoreAmount > 0)
            Player_AddScore(thread, instr->scoreAmount, 100, 100, 100, 0);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_SET_COLLIDE:
        Vehicle_EnableCollision(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_DEAD_ARRESTED:
        if (Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType)->ai_role == PED_AI_ROLE_ARRESTED)
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else if (!Script_GetEntityHealth(g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId))
        {
            Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            Script_DispatchBranch2();
        }
        else
            Script_DispatchBranch3();
        break;
    case SCRIPT_CMD_IS_POWERUP_DONE:
        ScriptCmd_IsPowerupDone();
        break;
    case SCRIPT_CMD_STOP_FRENZY:
        Player_RestoreInventoryAfterFrenzy(g_ScriptParentThreadId);
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_FRENZY_BRIEF:
        ScriptCmd_FrenzyBrief();
        break;
    case SCRIPT_CMD_ADD_A_LIFE:
        Player_AddLife(g_ScriptParentThreadId);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KF_BRIEF_TIMED:
        Player_SetMissionTimer(g_ScriptParentThreadId, 25 * g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        Audio_SetDefaultAmbientVolumes(3);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KF_CANCEL_BRIEFING:
        Player_SetMissionTimer(g_ScriptParentThreadId, -1);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KF_BRIEF_GENERAL:
        Player_SetKillFrenzyTimer(g_ScriptParentThreadId, 25 * g_MissionScriptTable[g_ScriptInstructionPtr].param4);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KF_CANCEL_GENERAL:
        Player_SetKillFrenzyTimer(g_ScriptParentThreadId, -1);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_KF_PROCESS:
        Script_KFProcessVehicles();
        g_ScriptThreadFlags[g_CurrentScriptThreadId] = 2;
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_RESET_KF:
        Script_KFResetVehicles();
        ScriptThread_ReapTerminatedThreads(g_CurrentScriptThreadId);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_WAIT_FOR_PLAYERS:
        if (Mission_HaveAllPlayersReachedCheckpoint(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType))
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_RED_ARROW:
        ScriptCmd_PointRedArrow();
        break;
    case SCRIPT_CMD_RESET_WITH_BRIEFS:
        for (i = 3; i < 32; ++i)
        {
            if (i != thread && g_ScriptThreadInUseFlags[i]
                && g_ScriptThreadFlags[i] != 1
                && g_ScriptThreadFlags[i] != 2
                && g_MissionScriptTable[g_ScriptThreadInstructionPtrs[i]].opcode != SCRIPT_CMD_MPHONE)
            {
                ScriptThread_Terminate(i);
            }
        }
        Script_CleanupTrackedPeds();
        Script_CleanupTrackedVehicles();
        Script_CleanupOffscreenObjects();
        ScriptTrigger_ResetUnflaggedEntities();
        Barrier_ResetDefaults();
        HUD_CancelEmergencyDispatches();
        HUD_InitMessageSystem();
        HUD_DisableObjectiveArrow();
        Audio_StopAllFireEmitters();
        Script_AwardScore(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        Script_DispatchBranch2();
        break;
    case SCRIPT_CMD_RED_ARROW_OFF:
        Script_ClearSecondaryArrow();
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_IS_A_TRAIN_WRECKED:
        if (Train_AnyTrainDerailed())
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_INC_HEADS:
        Player_IncreaseWantedLevel(g_ScriptParentThreadId, g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId);
        ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    case SCRIPT_CMD_IS_PED_STUNNED:
        if (Pedestrian_GetFromId(g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[g_MissionScriptTable[g_ScriptInstructionPtr].scriptVarId]].objectType)->activeState == PED_STATE_STAND_UP_COOLDOWN)
        {
            ScriptCmd_AwardScoreToRootPlayer(&g_MissionScriptTable[g_ScriptInstructionPtr]);
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        }
        else
            g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam3(&g_MissionScriptTable[g_ScriptInstructionPtr], g_ScriptInstructionPtr);
        break;
    }
    if (Net_IsScoreLimitReached())
    {
        g_ScriptThreadInUseFlags[g_CurrentScriptThreadId] = 0;
        g_PlayerMissionStatus[g_CurrentScriptThreadId] = 8;
        memset(g_ScriptThreadInUseFlags, 0, sizeof(g_ScriptThreadInUseFlags));
        for (i = 0; i < 32; ++i)
            g_PlayerMissionStatus[i] = 8;
    }
    g_ScriptThreadInstructionPtrs[g_CurrentScriptThreadId] = g_ScriptInstructionPtr;
    g_ScriptThreadTimers[g_CurrentScriptThreadId] = g_CurrentScriptThreadTimer;
}

/* Keep these wrappers after the command definitions: earlier inline expansions
 * change MSVC 4.2 register allocation in the commands. The retained branch
 * locals also preserve the original out-of-line instruction sequence. */
//----- (004748F0) --------------------------------------------------------
void ScriptThread_Terminate(int threadIdx)
{
    ScriptThread_TerminateInline(threadIdx);
}

//----- (00474950) --------------------------------------------------------
int ScriptEngine_ProcessBranchInstructionParam2(MissionInstruction* pInstruction, int currentPC)
{
    int v3;
    int param2;
    return ScriptEngine_ProcessBranchInstructionParam2Inline(pInstruction, currentPC);
}

//----- (004749F0) --------------------------------------------------------
int ScriptEngine_ProcessBranchInstructionParam3(MissionInstruction* pInstruction, int currentPC)
{
    int param3;
    int16_t v5;
    return ScriptEngine_ProcessBranchInstructionParam3Inline(pInstruction, currentPC);
}

