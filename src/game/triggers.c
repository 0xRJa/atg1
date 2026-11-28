#include "triggers.h"
#include "animface.h"
#include "system.h"
#include "ped.h"
#include "road.h"
#include "traffic.h"
#include "pathing.h"
#include "crime.h"
#include "gmath.h"
#include "asmutil.h"
#include "prop.h"
#include "angels.h"
#include "menu.h"
#include "netplayer.h"
#include "vehiclehit.h"
#include "hunt.h"
#include "player.h"
#include "train.h"
#include "alarms.h"
#include "map.h"
#include "script.h"
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#include "campaign_game.h"
#endif
#include "text.h"
#include "language.h"
#include "hud.h"
#include "sound.h"
#include "graphics.h"
#include "radio.h"
#include <memory.h>
#include <stdlib.h>
#include <string.h>
#include "fx.h"
#include "vehicleai.h"
/* TU-state: includes shift MSVC 4.2 tie-breaks; enable Ped_IsVisibleToAnyPlayer, Crane_Declare */
#include "files.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
#include "kanji.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */
#include "scriptparse.h" /* TU-state: unused include; realigns MSVC 4.2 tie-breaks after the world-trigger rewrite */
#include "pickup.h" /* TU-state: unused include; realigns MSVC 4.2 tie-breaks after the spawn-node rewrite */





char g_CityActiveFlagTable[512]; // weak

ScriptEntity g_LiveScriptTriggers[210];




int g_PlayerCheckpointIndex[4];

ExportVehicleListEntry g_ExportVehicleList[10];

char g_MissionRouteStepCount;

char g_MissionCheckpointRoute[20];
//int g_UnknownMissionInit2[4];

int g_ActiveAnimatedBarrierCount;
int g_PendingScriptBarriersCount;

uint8_t g_TextureCollisionAttributeTable[512];
uint8_t g_TexturePassableTable[512];

AnimatedBarrierNode g_AnimatedBarrierPool[64];

int g_PlayerUnarrestableTimers[4];

/* ---- merged from scriptdispatch.c ---- */
char aCraneScrewed[] = "crane_screwed"; // idb
char aBombSet[] = "bomb_set"; // idb

//----- (00489B70) --------------------------------------------------------
bool Radio_LogDelayedCrimeIncident(
    int16_t playerId,
    int16_t eventClass,
    int16_t sourceEntityId,
    int16_t incidentCode,
    int16_t delayTicks)
{
    if (g_IncidentHistoryLog[playerId].incidentCode != -1)
        return 0;
    g_IncidentHistoryLog[playerId].eventClass = eventClass;
    g_IncidentHistoryLog[playerId].sourceEntityId = sourceEntityId;
    g_IncidentHistoryLog[playerId].incidentCode = incidentCode;
    g_IncidentHistoryLog[playerId].notificationStatus = 0;
    g_IncidentHistoryLog[playerId].padding = delayTicks;
    return 1;
}

//----- (00489BD0) --------------------------------------------------------
void Radio_UpdateDispatchQueue()
{
    int16_t i;
    uint8_t delay;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;

    for (i = 0; i < 4; ++i)
    {
        if (g_IncidentHistoryLog[i].notificationStatus == 1)
        {
            delay = g_IncidentHistoryLog[i].padding--;
            worldZ = 0;
            if (!delay)
            {
                switch (g_IncidentHistoryLog[i].eventClass)
                {
                case 0:
                    vehicle = Vehicle_GetFromId(g_IncidentHistoryLog[i].sourceEntityId);
                    worldX = vehicle->physics_state.worldX;
                    worldY = vehicle->physics_state.worldY;
                    worldZ = vehicle->physics_state.worldZ;
                    break;
                case 1:
                    ped = Pedestrian_GetFromId(g_IncidentHistoryLog[i].sourceEntityId);
                    worldX = ped->physics.worldX;
                    worldY = ped->physics.worldY;
                    worldZ = ped->physics.worldZ;
                    break;
                default:
                    worldY = 0;
                    worldX = 0;
                    break;
                }
                g_IncidentHistoryLog[i].notificationStatus = 2;
                Radio_DispatchScannerEvent(
                    g_IncidentHistoryLog[i].eventClass,
                    g_IncidentHistoryLog[i].sourceEntityId,
                    g_IncidentHistoryLog[i].incidentCode,
                    worldX,
                    worldY,
                    worldZ);
                g_IncidentHistoryLog[i].incidentCode = -1;
                g_IncidentHistoryLog[i].sourceEntityId = -1;
                g_IncidentHistoryLog[i].eventClass = -1;
                g_IncidentHistoryLog[i].padding = -1;
            }
        }
    }
}
//----- (00489CD0) --------------------------------------------------------
void Mission_RegisterRouteStep(int8_t a1, int8_t a2)
{
    g_MissionCheckpointRoute[a1] = a2;
    ++g_MissionRouteStepCount;
}

//----- (00489D00) --------------------------------------------------------
bool Mission_HaveAllPlayersReachedCheckpoint(int32_t targetStep)
{
    int32_t i; // eax

    for (i = PlayerList_GetFirstId(); ; i = PlayerList_GetNextId(i))
    {
        if (i < 0)
            return 1;
        if (g_MissionCheckpointRoute[g_PlayerCheckpointIndex[(int8_t)i]] <= targetStep)
            break;
    }
    return 0;
}

//----- (00489D40) --------------------------------------------------------
int16_t Map_IsLidOffroadSurface(int16_t lidTextureId)
{
    return g_CityActiveFlagTable[lidTextureId] == 1;
}

//----- (00489D60) --------------------------------------------------------
int16_t Map_GetTextureCollisionType(uint8_t param_1)
{
    return g_TextureCollisionAttributeTable[param_1];
}

//----- (00489D80) --------------------------------------------------------
uint16_t Map_GetTexturePassableType(uint8_t a1)
{
    return g_TexturePassableTable[a1];
}

//----- (00489DA0) --------------------------------------------------------
ScriptEntity* LiveScriptTrigger_GetFromId(int32_t triggerSlotIdx)
{
    return &g_LiveScriptTriggers[triggerSlotIdx];
}

//----- (004898B0) --------------------------------------------------------
char Ped_IsVisibleToAnyPlayer(PedEntityStruct* pPed)
{
    char visible;
    int32_t x;
    int32_t y;
    int16_t playerId;
    MapRect* bounds;

    visible = 0;
    x = pPed->physics.worldX >> 16;
    y = pPed->physics.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        bounds = Player_GetViewBoundsPtr(playerId);
        if (bounds->min_x <= x && bounds->min_y <= y && bounds->max_x >= x && bounds->max_y >= y
            && x >= 16 && y >= 16 && x <= 16368 && y <= 16368)
        {
            visible = 1;
            break;
        }
        playerId = PlayerList_GetNextId(playerId);
    }
    if (pPed->physics.worldX <= 0x100000 || pPed->physics.worldY <= 0x100000
        || pPed->physics.worldX >= 0x3FF00000 || pPed->physics.worldY >= 0x3FF00000)
        visible = 0;
    return visible;
}

//----- (0048F310) --------------------------------------------------------
int8_t Player_GetOccupiedTrainHandle(uint8_t playerId)
{
    int16_t train;
    int16_t trainCount;
    int16_t pedId;

    if (Player_GetLastVehicleInteractionState(playerId) != VINTERACTION_STATE_IN_TRAIN)
        return -1;

    pedId = Player_GetPedHandle(playerId);
    train = 0;
    trainCount = Train_GetMaxSpawnTrainCount();
    if (trainCount > 0)
    {
        do
        {
            if (Train_GetStateForIndex(train)->activePassengerPedId == pedId)
                return train;
            ++train;
        } while (train < trainCount);
    }
    return -1;
}

//----- (0048F370) --------------------------------------------------------
void Train_ForceDerailment(int8_t trainHandle)
{
    Train_TriggerCarriageDerailment(trainHandle, 2u);
    Train_TriggerCarriageDerailment(trainHandle, 1u);
}

//----- (0048F390) --------------------------------------------------------
void ScoreSystem_OnEntityDestroyed(PedEntityStruct* pEntity, int killStyleModifier)
{
    int8_t playerIdx;
    PedEntityStruct* pKiller;
    AiRole killerRole;
    int16_t model_id;
    int16_t persistenceTier;

    if (killStyleModifier == 3)
    {
        if (pEntity->ownerEntityHandle > -1)
            playerIdx = Player_FindWithPedHandle(pEntity->ownerEntityHandle);
        else
            playerIdx = -1;
    }
    else if (pEntity->killerPedHandle > -1)
    {
        playerIdx = Player_FindWithPedHandle(pEntity->killerPedHandle);
        pKiller = Pedestrian_GetFromId(pEntity->killerPedHandle);
        if (pKiller->persistenceTier == 1)
        {
            killStyleModifier = 7;
        }
        else
        {
            killerRole = pKiller->ai_role;
            if (killerRole == PED_AI_ROLE_DRIVER && pEntity->entity_id - pKiller->targetVehicleHandle == 200)
            {
                killStyleModifier = 4;
            }
            else if (playerIdx > -1
                && (pEntity->activeState == PED_STATE_PROJECTILE_DEATH_BACKWARD_FINISH
                    || pEntity->activeState == PED_STATE_PROJECTILE_DEATH_FORWARD_FINISH))
            {
                killStyleModifier = 5;
            }
            else if (killStyleModifier != 2 && pKiller->targetVehicleHandle > -1 && killerRole == PED_AI_ROLE_DRIVER)
            {
                model_id = Vehicle_GetFromId(pKiller->targetVehicleHandle)->model_id;
                if (model_id == 4 || model_id == 5 || model_id == 16 || model_id == 15 || model_id == 32 || model_id == 42)
                    killStyleModifier = 6;
            }
        }
    }
    else
    {
        playerIdx = -1;
    }

    if (pEntity->ai_role == PED_AI_ROLE_DRIVER)
        Entity_SyncPhysicsToWorld(pEntity->entity_id);
    if (playerIdx == -1 && g_GamePlayerCount == 1
        && Player_GetPedHandle(PlayerList_GetFirstId()) != pEntity->entity_id
        && Entity_IsVisibleToAnyPlayer(pEntity))
    {
        playerIdx = PlayerList_GetFirstId();
    }
    if (playerIdx > -1)
    {
        if (pEntity->persistenceTier == 1)
            Player_AddWantedPointsByPedHandle(pEntity->entity_id, 100);
        persistenceTier = pEntity->persistenceTier;
        if (persistenceTier != 0 && persistenceTier != -1)
        {
            switch (persistenceTier)
            {
            case 1:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 2:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_TIER_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 6:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_TIER_06, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 8:
            case 9:
            case 10:
            case 11:
                if (pEntity->killerPedHandle != pEntity->entity_id)
                    Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_0A, pEntity->physics.worldX, pEntity->physics.worldY,
                        pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            }
        }
        else
        {
            switch (pEntity->spriteRemap)
            {
            case 0x14:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_14, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x15:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_GOURANGA_STRIKE, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x16:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_GOURANGA_STRIKE, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x17:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_17, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x18:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1A:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1B:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1C:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1D:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1E:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_GROUP_09, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x1F:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x20:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x21:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x22:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_22, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x23:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_DEFAULT, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x24:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_DEFAULT, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x25:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_0A, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x27:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x28:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x29:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x2A:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_GOURANGA_STRIKE, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x2B:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x2C:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x2D:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x2E:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x2F:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x30:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_30, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x31:
                Player_DeductScore(playerIdx, 10000);
                return;
            case 0x32:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x33:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x36:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_REMAP_36, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            case 0x37:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_SPECIAL_02, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            default:
                Player_AwardScoreEvent((int32_t)playerIdx, SCORE_PED_KILL_DEFAULT, pEntity->physics.worldX, pEntity->physics.worldY,
                    pEntity->physics.worldZ, 1, killStyleModifier);
                return;
            }
        }
    }
}

static __inline int32_t Fixed_Max(int32_t a, int32_t b)
{
    return a > b ? a : b;
}

//----- (0048FBA0) --------------------------------------------------------
char Spawn_SelectBestNode(PedEntityStruct* pPlayerPed, int16_t loopAttempt)
{
    int16_t j;
    int16_t next;
    int16_t deathTileDistance[6];
    TileCoord3D* pSpawnNode;
    TrackingTargetContext* context;
    int16_t nodesSortedByDeathDist[6];
    int16_t minDistance;
    int16_t minRivalDistance[6];
    int16_t node;
    int16_t nodesSortedByRivalDist[6];
    int16_t playerId;
    int8_t isNodeSafe[6];
    uint8_t tileY;
    uint8_t tileX;
    int16_t activeNodeCount;
    TileCoord3D* pHospitalNode;
    int16_t i;
    int16_t maxDistance;
    bool sorted;
    int16_t distance;

    i = 0;
    if (g_ActiveHospitalCount > 0)
    {
        memset(isNodeSafe, 0, (uint16_t)g_ActiveHospitalCount);
        do
        {
            deathTileDistance[i] = -1;
            nodesSortedByDeathDist[i] = -1;
            minRivalDistance[i] = -1;
            nodesSortedByRivalDist[i] = i;
            i++;
        } while (i < g_ActiveHospitalCount);
    }

    pHospitalNode = g_GameSpawnPointTable->hospital;
    activeNodeCount = 0;
    pSpawnNode = pHospitalNode;
    tileX = (uint8_t)(pPlayerPed->physics.worldX >> 22);
    tileY = (uint8_t)(pPlayerPed->physics.worldY >> 22);
    for (activeNodeCount = 0; activeNodeCount < g_ActiveHospitalCount; activeNodeCount++)
    {
        deathTileDistance[activeNodeCount] = Fixed_Max(abs(tileY - pSpawnNode->y), abs(tileX - pSpawnNode->x));
        pSpawnNode++;
        nodesSortedByDeathDist[activeNodeCount] = activeNodeCount;
    }

    do
    {
        sorted = true;
        for (i = 0; i < activeNodeCount - 1; i++)
        {
            node = nodesSortedByDeathDist[i];
            if (deathTileDistance[nodesSortedByDeathDist[i]] > deathTileDistance[nodesSortedByDeathDist[i + 1]])
            {
                sorted = false;
                nodesSortedByDeathDist[i] = nodesSortedByDeathDist[i + 1];
                nodesSortedByDeathDist[i + 1] = node;
            }
        }
    } while (!sorted);

    for (j = 0; j < activeNodeCount; j++)
    {
        minDistance = 0x7FFF;
        playerId = PlayerList_GetFirstId();
        while (playerId >= 0)
        {
            context = Player_ResolveLastValidTrackingContext(playerId);
            distance = Fixed_Max(abs((context->world_pos_y >> 22) - pHospitalNode->y),
                abs((context->world_pos_x >> 22) - pHospitalNode->x));
            if (minDistance > distance)
                minDistance = distance;
            playerId = PlayerList_GetNextId(playerId);
        }
        minRivalDistance[j] = minDistance;
        pHospitalNode++;
    }

    for (i = 0; i < activeNodeCount; i++)
    {
        if (minRivalDistance[i] > 20)
            isNodeSafe[i] = 1;
    }

    for (i = loopAttempt; i < activeNodeCount; i++)
    {
        if (isNodeSafe[nodesSortedByDeathDist[i]] == 1)
            return (char)nodesSortedByDeathDist[i];
    }

    maxDistance = minRivalDistance[nodesSortedByDeathDist[0]];
    for (i = 0; i < activeNodeCount; i++)
    {
        if (maxDistance < minRivalDistance[nodesSortedByDeathDist[i]])
            maxDistance = minRivalDistance[nodesSortedByDeathDist[i]];
    }

    do
    {
        sorted = true;
        for (i = 0; i < activeNodeCount - 1; i++)
        {
            next = nodesSortedByRivalDist[i + 1];
            node = nodesSortedByRivalDist[i];
            if (minRivalDistance[next] > minRivalDistance[node])
            {
                /* Retail writes the death-distance list here (original bug). */
                nodesSortedByDeathDist[i] = next;
                sorted = false;
                nodesSortedByRivalDist[i + 1] = node;
            }
        }
    } while (!sorted);

    for (i = 0; i < activeNodeCount; i++)
    {
        if (nodesSortedByRivalDist[i] != nodesSortedByDeathDist[0])
            return (char)i;
    }
    return (char)nodesSortedByDeathDist[activeNodeCount - 1];
}

char s_LanguageKey_LostRace[] = "lost_race"; // idb
char s_LanguageKey_WinRace[] = "win_race"; // idb
char aSecondCheckpoi[18] = "second_checkpoint"; // weak
char s_LanguageKey_FirstOverCheckpoint[] = "1st_over_checkpoint"; // idb
char s_Text_BombAdded[11] = "bomb_added";
char s_LanguageKey_NoEmergencyRespray[] = "no_emerg_respray"; // idb
char aNoTankRespray[] = "no_tank_respray"; // idb
char aCleanDone[] = "clean_done"; // idb
char s_LanguageKey_BombCost[] = "bomb_cost"; // idb
char s_LanguageKey_AllYour[9] = "all_your";
char s_LanguageKey_ResprayDone[12] = "resray_done";
char s_LanguageKey_NoRespray[11] = "no_respray";
char s_Text_NoModelCarRespray[20] = "no_modelcar_respray";
uint8_t g_CityStyleSpecialTextureTable[4] = { 0u, 97u, 21u, 140u };
int16_t g_OffroadTextures_LibertyCity[12] = { 10, 58, 78, 79, 83, 107, 108, 116, -1, 0, 0, 0 };
int16_t g_OffroadTextures_SanAndreas[24] =
{
  10,
  13,
  59,
  70,
  78,
  79,
  83,
  88,
  93,
  94,
  98,
  106,
  107,
  111,
  128,
  129,
  130,
  131,
  132,
  133,
  141,
  143,
  162,
  -1
};
int16_t g_OffroadTextures_Vice[22] =
{
  10,
  17,
  18,
  29,
  30,
  31,
  32,
  33,
  35,
  52,
  53,
  78,
  79,
  107,
  108,
  121,
  122,
  123,
  124,
  125,
  132,
  -1
};
char aShighest[] = "shighest"; // idb
char aDidNotFinish[] = "did-not-finish"; // idb
int8_t g_RaceFinishedLeaderboard[4];
char g_FireAudioSlotActive[5];
MissionObjectivePair g_LevelTargetEntityPairs[25];
int g_ActiveExportListCount;
int g_CraneCount;
LevelCrane g_CranePool[4];
int32_t g_AmbientAudioObjectIds[4];
int g_PlayerRaceFinishTimes[4];
char g_IsRaceExecutionSuspended;
char g_IsRaceStandingsSorted;
int32_t g_LiveEntityScriptStatesCount;
int16_t g_RacePlacements[4];

//----- (0048FEA0) -------------------------------------------------------- 100%
void Player_ExecuteRespawnSequence(int playerId)
{
    int16_t PedHandle; // ax
    PedEntityStruct* v2; // esi
    int16_t globalObjectsPoolIndex; // ax

    PedHandle = Player_GetPedHandle(playerId);
    v2 = Pedestrian_GetFromId(PedHandle);
    
    if (g_GamePlayerCount > 1)
        Player_ResolveMultiplayerSpawnLocation(v2);
    else
        Player_ResolveSpawnLocation(v2, 1);

    Player_SetTargetVehicleParams(playerId, VINTERACTION_STATE_ON_FOOT, v2->entity_id);
    Player_SetLastVehicleParams(playerId, VINTERACTION_STATE_ON_FOOT, v2->entity_id);
    Player_ResetWantedLevelByPedHandle(v2->entity_id);
    Player_ResetWantedPointsByPedHandle(v2->entity_id);
    Camera_ResetToPlayer(playerId);
    v2->ai_role = PED_AI_ROLE_WANDERER;
    v2->healthPercent = 100;
    globalObjectsPoolIndex = v2->globalObjectsPoolIndex;
    if (globalObjectsPoolIndex > -1)
    {
        GlobalObject_DestroyInstance(globalObjectsPoolIndex);
        v2->globalObjectsPoolIndex = -1;
    }
#ifdef ATG_ENHANCEMENTS
    GameMode_ApplySpawnHearts(playerId);
#endif
}

//----- (0048FF40) --------------------------------------------------------
void Player_IncreaseWantedLevel(int32_t playerId, int32_t headsToAdd)
{
    int32_t targetPoints;
    int32_t pedHandle;
    int32_t styleId;
    int32_t currentPoints;
    int32_t wantedLevel;
    int16_t pointsToAdd;

    targetPoints = 0;
    pedHandle = Player_GetPedHandle(playerId);
    styleId = World_GetCurrentStyleIdForCity();
    currentPoints = Player_GetWantedPointsByPedHandle(pedHandle);
    wantedLevel = Player_GetWantedLevelByPedHandle(pedHandle);
    if (wantedLevel == 4)
        return;
    switch (wantedLevel)
    {
    case 0:
        switch (headsToAdd)
        {
        case 1:
            switch (styleId)
            {
            case 1:
                targetPoints = 152;
                break;
            case 2:
                targetPoints = 102;
                break;
            case 3:
                targetPoints = 102;
                break;
            }
            break;
        case 2:
            switch (styleId)
            {
            case 1:
                targetPoints = 252;
                break;
            case 2:
                targetPoints = 202;
                break;
            case 3:
                targetPoints = 177;
                break;
            }
            break;
        case 3:
            switch (styleId)
            {
            case 1:
                targetPoints = 352;
                break;
            case 2:
                targetPoints = 252;
                break;
            case 3:
                targetPoints = 252;
                break;
            }
            break;
        default:
            switch (styleId)
            {
            case 1:
                targetPoints = 502;
                break;
            case 2:
                targetPoints = 377;
                break;
            case 3:
                targetPoints = 352;
                break;
            }
            break;
        }
        break;
    case 1:
        switch (headsToAdd)
        {
        case 1:
            switch (styleId)
            {
            case 1:
                targetPoints = 252;
                break;
            case 2:
                targetPoints = 202;
                break;
            case 3:
                targetPoints = 177;
                break;
            }
            break;
        case 2:
            switch (styleId)
            {
            case 1:
                targetPoints = 352;
                break;
            case 2:
                targetPoints = 252;
                break;
            case 3:
                targetPoints = 252;
                break;
            }
            break;
        default:
            switch (styleId)
            {
            case 1:
                targetPoints = 502;
                break;
            case 2:
                targetPoints = 377;
                break;
            case 3:
                targetPoints = 352;
                break;
            }
            break;
        }
        break;
    case 2:
        switch (headsToAdd)
        {
        case 1:
            switch (styleId)
            {
            case 1:
                targetPoints = 352;
                break;
            case 2:
                targetPoints = 252;
                break;
            case 3:
                targetPoints = 252;
                break;
            }
            break;
        default:
            switch (styleId)
            {
            case 1:
                targetPoints = 502;
                break;
            case 2:
                targetPoints = 377;
                break;
            case 3:
                targetPoints = 352;
                break;
            }
            break;
        }
        break;
    }
    pointsToAdd = targetPoints - currentPoints;
    Player_AddWantedPointsByPedHandle(pedHandle, pointsToAdd);
    Radio_DispatchScannerEvent(1, pedHandle, 7, 0, 0, 0);
}

//----- (004903D0) --------------------------------------------------------
void Mission_InitializeTextureAttributes()
{
    int CurrentStyleIdForCity; // edx

    CurrentStyleIdForCity = World_GetCurrentStyleIdForCity();
    memset(g_TexturePassableTable, 1u, sizeof(g_TexturePassableTable));
    memset(g_TextureCollisionAttributeTable, 0, sizeof(g_TextureCollisionAttributeTable));
#ifdef ATG_ENHANCEMENTS
    /* gta_uk.exe 004A1F50; style 1 additions at 004A20B1; table 004F7408. */
    Campaign_ApplyTextureAttributes(CurrentStyleIdForCity);
#endif
    switch (CurrentStyleIdForCity)
    {
    case 1:
        g_TextureCollisionAttributeTable[46] = 1;
        g_TextureCollisionAttributeTable[55] = 1;
        g_TextureCollisionAttributeTable[51] = 1;
        g_TextureCollisionAttributeTable[56] = 1;
        g_TextureCollisionAttributeTable[108] = 1;
        g_TextureCollisionAttributeTable[114] = 1;
        g_TextureCollisionAttributeTable[168] = 1;
        g_TextureCollisionAttributeTable[187] = 1;
        g_TextureCollisionAttributeTable[190] = 1;
        g_TextureCollisionAttributeTable[194] = 1;
        g_TexturePassableTable[108] = 0;
        g_TexturePassableTable[109] = 0;
        g_TexturePassableTable[110] = 0;
        g_TexturePassableTable[168] = 0;
        g_TexturePassableTable[190] = 0;
        g_TexturePassableTable[194] = 0;
        g_TexturePassableTable[g_CityStyleSpecialTextureTable[1]] = 0;
        break;
    case 2:
        g_TextureCollisionAttributeTable[6] = 1;
        g_TextureCollisionAttributeTable[48] = 1;
        g_TextureCollisionAttributeTable[51] = 1;
        g_TextureCollisionAttributeTable[108] = 1;
        g_TextureCollisionAttributeTable[111] = 1;
        g_TextureCollisionAttributeTable[112] = 1;
        g_TextureCollisionAttributeTable[126] = 1;
        g_TextureCollisionAttributeTable[142] = 1;
        g_TextureCollisionAttributeTable[160] = 1;
        g_TextureCollisionAttributeTable[193] = 1;
        g_TexturePassableTable[20] = 0;
        g_TexturePassableTable[58] = 0;
        g_TexturePassableTable[108] = 0;
        g_TexturePassableTable[112] = 0;
        g_TexturePassableTable[126] = 0;
        g_TexturePassableTable[160] = 0;
        g_TexturePassableTable[188] = 0;
        g_TexturePassableTable[193] = 0;
        g_TexturePassableTable[g_CityStyleSpecialTextureTable[2]] = 0;
        break;
    case 3:
        g_TextureCollisionAttributeTable[69] = 1;
        g_TextureCollisionAttributeTable[70] = 1;
        g_TextureCollisionAttributeTable[100] = 1;
        g_TextureCollisionAttributeTable[101] = 1;
        g_TextureCollisionAttributeTable[102] = 1;
        g_TextureCollisionAttributeTable[106] = 1;
        g_TextureCollisionAttributeTable[124] = 1;
        g_TextureCollisionAttributeTable[125] = 1;
        g_TextureCollisionAttributeTable[155] = 1;
        g_TextureCollisionAttributeTable[156] = 1;
        g_TextureCollisionAttributeTable[159] = 1;
        g_TextureCollisionAttributeTable[160] = 1;
        g_TextureCollisionAttributeTable[161] = 1;
        g_TextureCollisionAttributeTable[162] = 1;
        g_TextureCollisionAttributeTable[163] = 1;
        g_TextureCollisionAttributeTable[164] = 1;
        g_TextureCollisionAttributeTable[169] = 1;
        g_TextureCollisionAttributeTable[170] = 1;
        g_TextureCollisionAttributeTable[184] = 1;
        g_TextureCollisionAttributeTable[185] = 1;
        g_TextureCollisionAttributeTable[186] = 1;
        g_TextureCollisionAttributeTable[197] = 1;
        g_TexturePassableTable[101] = 0;
        g_TexturePassableTable[102] = 0;
        g_TexturePassableTable[140] = 0;
        g_TexturePassableTable[171] = 0;
        g_TexturePassableTable[197] = 0;
        g_TexturePassableTable[g_CityStyleSpecialTextureTable[3]] = 0;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 333, CurrentStyleIdForCity);
    }
}

//----- (00490150) --------------------------------------------------------
void Mission_InitializeNew()
{
    int style;
    int16_t i;
    int16_t m;
    char p;
    int n;
    int16_t k;

#ifdef ATG_ENHANCEMENTS
    GameMode_ClearMissionAttempt();
#endif

    Mission_InitializeTextureAttributes();
    style = World_GetCurrentStyleIdForCity();
    memset(g_CityActiveFlagTable, 0, sizeof(g_CityActiveFlagTable));
    switch (style)
    {
    case 1:
        for (i = 0; g_OffroadTextures_LibertyCity[i] != -1; i++)
            g_CityActiveFlagTable[g_OffroadTextures_LibertyCity[i]] = 1;
        break;
    case 2:
        for (i = 0; g_OffroadTextures_SanAndreas[i] != -1; i++)
            g_CityActiveFlagTable[g_OffroadTextures_SanAndreas[i]] = 1;
        break;
    case 3:
        for (i = 0; g_OffroadTextures_Vice[i] != -1; i++)
            g_CityActiveFlagTable[g_OffroadTextures_Vice[i]] = 1;
        break;
    /* TU-state: this and three later default: cases add the +4 symbols that Ped_SpawnVehiclePassengerEntry needs */
    default:
        break;
    }

    g_ActiveAnimatedBarrierCount = 0;
    g_PendingScriptBarriersCount = 0;
    g_LiveEntityScriptStatesCount = 0;
    g_IsRaceExecutionSuspended = 0;

    *(int*)g_RaceFinishedLeaderboard = -1;

    for (p = 0; p < 4; p++)
        g_PlayerRaceFinishTimes[p] = -1;

    for (n = 0; n < 4; ++n)
    {
        g_CranePool[n].craneState = 9;
        g_CranePool[n].exportListId = -1;
        g_CranePool[n].storedVehicleCount = 0;
        memset(g_CranePool[n].storedVehicleIds, -1, sizeof(g_CranePool[n].storedVehicleIds));
        g_CranePool[n].grabbedVehicleId = -1;
    }

    g_CraneCount = 0;
    g_ActiveExportListCount = 0;

    for (k = 0; k < 10; ++k)
    {
        g_ExportVehicleList[k].entryId = -1;
        g_ExportVehicleList[k].requiredModelId = -1;
        g_ExportVehicleList[k].requiredPaletteId = -1;
        g_ExportVehicleList[k].requiredCount = -1;
        g_ExportVehicleList[k].deliveredCount = 0;
    }

    g_MissionRouteStepCount = 0;
    g_IsRaceStandingsSorted = 0;

    memset(g_MissionCheckpointRoute, -1, sizeof(g_MissionCheckpointRoute));

    for (p = 0; p < 4; p++)
        g_PlayerCheckpointIndex[p] = -1;

    for (n = PlayerList_GetFirstId(); n >= 0; n = PlayerList_GetNextId(n))
        g_PlayerCheckpointIndex[n] = 0;

    for (m = 0; m < 4; m++)
    {
        g_IncidentHistoryLog[m].incidentCode = -1;
        g_IncidentHistoryLog[m].notificationStatus = 0;
        g_IncidentHistoryLog[m].sourceEntityId = -1;
        g_IncidentHistoryLog[m].eventClass = -1;
        g_IncidentHistoryLog[m].padding = -1;
    }

    memset(g_FireAudioSlotActive, 0, sizeof(g_FireAudioSlotActive));

    for (n = 0; n< 25; n++)
    {
        g_LevelTargetEntityPairs[n].entityHandle = -1;
        g_LevelTargetEntityPairs[n].objectiveConfigId = -1;
    }

    for (p = 0; p < 4; p++)
        g_AmbientAudioObjectIds[p] = -1;

    memset(g_PlayerUnarrestableTimers, -1, sizeof(g_PlayerUnarrestableTimers));
}

static __inline bool Vehicle_IsInAnyPlayerViewInline(int32_t vehicleId)
{
    VehicleEntityMaster* pVehicle;
    MapRect* bounds;
    int32_t x;
    int32_t y;
    int8_t playerId;
    bool visible;

    visible = false;
    pVehicle = Vehicle_GetFromId(vehicleId);
    x = pVehicle->physics_state.worldX >> 16;
    y = pVehicle->physics_state.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        bounds = Player_GetViewBoundsPtr(playerId);
        if (bounds->min_x <= x && bounds->min_y <= y && bounds->max_x >= x && bounds->max_y >= y
            && x >= 16 && y >= 16 && x <= 16368 && y <= 16368)
        {
            visible = true;
            break;
        }
        playerId = PlayerList_GetNextId(playerId);
    }
    return visible;
}

//----- (0048A6B0) --------------------------------------------------------
uint8_t Barrier_CheckIsPlayerObstructing(int barrierPoolIdx)
{
    int32_t playerX;
    int32_t playerY;
    int32_t playerId;
    int32_t tileY;
    TrackingTargetContext* context;
    int32_t tileX;

    tileX = g_AnimatedBarrierPool[barrierPoolIdx].tileX;
    tileY = g_AnimatedBarrierPool[barrierPoolIdx].tileY;
    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        context = Player_ResolveLastValidTrackingContext(playerId);
        playerX = context->world_pos_x >> 22;
        playerY = context->world_pos_y >> 22;
        switch (g_AnimatedBarrierPool[barrierPoolIdx].orientation)
        {
        case 0:
            if (tileY == playerY && tileX <= playerX && tileX + 3 >= playerX)
                return 1;
            break;
        case 1:
            if (tileY == playerY && tileX - 3 <= playerX && tileX >= playerX)
                return 1;
        case 2:
            if (tileX == playerX && tileY <= playerY && tileY + 3 >= playerY)
                return 1;
            break;
        case 3:
            if (tileX == playerX && tileY - 3 <= playerY && tileY >= playerY)
                return 1;
            break;
        default: /* TU-state: +1, see Mission_InitializeNew */
            break;
        }
    }
    return 0;
}

//----- (00489970) --------------------------------------------------------
int8_t Vehicle_IsVisibleToAnyPlayer(int32_t simIndex)
{
    bool v1; // bl
    VehicleEntityMaster* v2; // eax
    int32_t v3; // edi
    int32_t v4; // ebp
    int8_t FirstId; // al
    int32_t v6; // esi
    MapRect* ViewBoundsPtr; // eax

    v1 = 0;
    v2 = Vehicle_GetFromId(simIndex);
    v3 = v2->physics_state.worldX >> 16;
    v4 = v2->physics_state.worldY >> 16;
    FirstId = PlayerList_GetFirstId();
    if (FirstId >= 0)
    {
        while (1)
        {
            v6 = FirstId;
            ViewBoundsPtr = Player_GetViewBoundsPtr(FirstId);
            if (ViewBoundsPtr->min_x <= v3
                && ViewBoundsPtr->min_y <= v4
                && ViewBoundsPtr->max_x >= v3
                && ViewBoundsPtr->max_y >= v4
                && v3 >= 16
                && v4 >= 16
                && v3 <= 16368
                && v4 <= 16368)
            {
                break;
            }
            FirstId = PlayerList_GetNextId(v6);
            if (FirstId < 0)
                goto done;
        }
        v1 = 1;
    }
done:
    return v1;
}

//----- (00489A00) --------------------------------------------------------
int Script_SanitizeDoorOrientation(char rawOrientation)
{
    int result; // eax

    switch (rawOrientation)
    {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    case 3:
        result = 3;
        break;
    case 4:
        result = 4;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

//----- (00489A50) --------------------------------------------------------
int32_t Math_ClampWorldCoordinate(int32_t coordinate)
{
    int32_t result; // eax

    if (coordinate < 0)
        return 0;
    result = 0x3FC00000;
    if (coordinate < 0x40000000)
        result = coordinate;
    return result;
}

//----- (00489A70) --------------------------------------------------------
void Player_SetUnarrestableTimer(int8_t playerId, int32_t durationTicks)
{
    g_PlayerUnarrestableTimers[playerId] = durationTicks;
}

//----- (00489A90) --------------------------------------------------------
void Player_ClearUnarrestableTimer(char playerId)
{
    g_PlayerUnarrestableTimers[playerId] = -1;
}

//----- (00489AB0) --------------------------------------------------------
int Player_GetUnarrestableTimer(char playerId)
{
    return g_PlayerUnarrestableTimers[playerId];
}

//----- (00489AC0) --------------------------------------------------------
bool Player_IsImmuneToArrest(char playerId)
{
    return g_PlayerUnarrestableTimers[playerId] > -1;
}

//----- (004905A0) --------------------------------------------------------
//void Level_UpdateProximityTriggers()
//{
//    int v0; // ebx
//    int16_t* p_linkedSwitchObjId; // edi
//    int i; // esi
//    TrackingTargetContext* ValidTrackingContext; // ebp
//    VehicleInteractionState LastVehicleInteractionState; // eax
//    int v5; // edx
//    int v6; // ecx
//    int v7; // ebp
//    int v8; // ecx
//    int v9; // ebp
//    int16_t LastVehiclePoolIndex; // ax
//    VehicleEntityMaster* v11; // eax
//    int16_t model_id; // cx
//    int16_t v13; // ax
//    VehicleEntityMaster* v14; // eax
//    int16_t v15; // dx
//    int16_t TargetVehiclePoolIndex; // ax
//    int16_t v17; // ax
//    VehicleEntityMaster* v18; // eax
//    int v19; // esi
//    ScriptEntity* v20; // edi
//    int j; // esi
//    int k; // eax
//    char v23; // dl
//    uint8_t out_winConditionType[4]; // [esp+10h] [ebp-8h] BYREF
//    int out_targetLimitValue; // [esp+14h] [ebp-4h] BYREF
//
//    if (g_PendingScriptBarriersCount)
//    {
//        v0 = 0;
//        if (g_ActiveAnimatedBarrierCount > 0)
//        {
//            p_linkedSwitchObjId = &g_AnimatedBarrierPool[0].linkedSwitchObjId;
//            do
//            {
//                /* stateFlags == 0 and isActive is 0 or 1. The listing checks the two
//                   dwords separately; Hex-Rays had folded them into an unsigned 64-bit compare. */
//                if (*(int*)((char*)p_linkedSwitchObjId - 25) == 0
//                    && (*(int*)((char*)p_linkedSwitchObjId - 29) == 0
//                        || *(int*)((char*)p_linkedSwitchObjId - 29) == 1))
//                {
//                    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
//                    {
//                        ValidTrackingContext = Player_ResolveLastValidTrackingContext(i);
//                        LastVehicleInteractionState = Player_GetLastVehicleInteractionState(i);
//                        v5 = ValidTrackingContext->world_pos_x >> 22;
//                        v6 = ValidTrackingContext->world_pos_y >> 22;
//                        v7 = *(int*)((char*)p_linkedSwitchObjId - 21);
//                        *(int*)out_winConditionType = v6;
//                        v8 = *((uint8_t*)p_linkedSwitchObjId - 13);
//                        out_targetLimitValue = v8 - v7;
//                        if (v8 - v7 > v5
//                            || (v9 = *(int*)((char*)p_linkedSwitchObjId - 21), v9 + v8 < v5)
//                            || *((uint8_t*)p_linkedSwitchObjId - 12) - v9 > *(int*)out_winConditionType
//                            || *(int*)((char*)p_linkedSwitchObjId - 21) + *((uint8_t*)p_linkedSwitchObjId - 12) < *(int*)out_winConditionType)
//                        {
//                            if (!*(int*)((char*)p_linkedSwitchObjId - 29) && !Barrier_CheckIsPlayerObstructing(v0))
//                                Barrier_TriggerCloseSequence(v0);
//                        }
//                        else if (*(int*)((char*)p_linkedSwitchObjId - 29) == 1)
//                        {
//                            switch (*(p_linkedSwitchObjId - 1))
//                            {
//                            case 0:
//                                if (LastVehicleInteractionState == VINTERACTION_STATE_DRIVING)
//                                    goto LABEL_36;
//                                break;
//                            case 1:
//                                if (LastVehicleInteractionState == VINTERACTION_STATE_DRIVING)
//                                {
//                                    LastVehiclePoolIndex = Player_GetLastVehiclePoolIndex(i);
//                                    v11 = Vehicle_GetFromId(LastVehiclePoolIndex);
//                                    model_id = v11->model_id;
//                                    if (model_id == 5
//                                        || model_id == 4
//                                        || model_id == 15
//                                        || model_id == 32
//                                        || model_id == 16
//                                        || model_id == 44
//                                        || v11->car_vtype == (V_UNKNOWN_0E))
//                                    {
//                                        goto LABEL_36;
//                                    }
//                                }
//                                break;
//                            case 2:
//                                if (LastVehicleInteractionState == VINTERACTION_STATE_DRIVING)
//                                {
//                                    v13 = Player_GetLastVehiclePoolIndex(i);
//                                    v14 = Vehicle_GetFromId(v13);
//                                    if (*p_linkedSwitchObjId == -1 || v14->vehicle_id == *p_linkedSwitchObjId)
//                                    {
//                                        v15 = p_linkedSwitchObjId[1];
//                                        if (v15 == -1 || v14->palette_index == v15)
//                                            goto LABEL_36;
//                                    }
//                                }
//                                break;
//                            case 3:
//                                if (LastVehicleInteractionState == VINTERACTION_STATE_DRIVING)
//                                {
//                                    TargetVehiclePoolIndex = Player_GetTargetVehiclePoolIndex(i);
//                                    if (Vehicle_GetFromId(TargetVehiclePoolIndex)->model_id == *p_linkedSwitchObjId)
//                                        goto LABEL_36;
//                                }
//                                break;
//                            case 5:
//                                if (LastVehicleInteractionState == VINTERACTION_STATE_DRIVING)
//                                {
//                                    v17 = Player_GetLastVehiclePoolIndex(i);
//                                    v18 = Vehicle_GetFromId(v17);
//                                    if (*p_linkedSwitchObjId == -1 || v18->scriptObjectType == *p_linkedSwitchObjId)
//                                    {
//                                        if (v18->spawnAIPhase)
//                                            LABEL_36:
//                                        Barrier_TriggerOpenSequence(v0);
//                                    }
//                                }
//                                break;
//                            default:
//                                continue;
//                            }
//                        }
//                    }
//                }
//                p_linkedSwitchObjId += 18;
//                ++v0;
//            } while (v0 < g_ActiveAnimatedBarrierCount);
//        }
//    }
//    v19 = 0;
//    if (g_LiveEntityScriptStatesCount > 0)
//    {
//        v20 = g_LiveScriptTriggers;
//        do
//        {
//            if (v20->triggerState != TRIGGER_STATE_DISABLED)
//                ScriptTrigger_ProcessWorldTriggers(v19);
//            ++v20;
//            ++v19;
//        } while (v19 < g_LiveEntityScriptStatesCount);
//    }
//    for (j = 0; g_CraneCount > j; ++j)
//        Crane_Tick(j);
//    Pursuit_HellsAngels_TickManager();
//    Radio_UpdateDispatchQueue();
//    if (g_GamePlayerCount > 1)
//    {
//        PlayerSettings_GetSessionWinConditions(out_winConditionType, &out_targetLimitValue);
//        if (out_winConditionType[0] == 2)
//        {
//            for (k = PlayerList_GetFirstId(); k >= 0; k = PlayerList_GetNextId(k))
//            {
//                v23 = 0;
//                while (g_RaceFinishedLeaderboard[v23] != (uint8_t)k)
//                {
//                    if (++v23 >= 4)
//                        return;
//                }
//            }
//            Alarm_ScheduleEvent(70, 10);
//        }
//    }
//}
static __inline bool Crane_IsVehicleClaimed(int32_t vehicleId)
{
    int32_t c;
    int32_t slot;

    for (c = 0; c < 4; c++)
    {
        if (g_CranePool[c].grabbedVehicleId == vehicleId)
            return true;
        for (slot = 0; slot < 6; slot++)
        {
            if (g_CranePool[c].storedVehicleIds[slot] == vehicleId)
                return true;
        }
    }
    return false;
}
static __inline bool Crane_IsVehicleOnYardTile(LevelCrane* crane, int32_t vehicleId)
{
    int32_t gridY;
    int32_t gridX;
    VehicleEntityMaster* vehicle;

    gridY = crane->targetGridY >> 6;
    gridX = crane->targetGridX >> 6;
    vehicle = Vehicle_GetFromId(vehicleId);
    if (gridX <= vehicle->physics_state.worldX >> 22)
    {
        if (gridY <= vehicle->physics_state.worldY >> 22)
        {
            gridY++;
            gridX += 3;
            if (gridX >= vehicle->physics_state.worldX >> 22 && gridY >= vehicle->physics_state.worldY >> 22)
                return true;
        }
        return false;
    }
    return false;
}

void Level_UpdateProximityTriggers()
{
    int32_t b;
    int32_t playerId;
    int32_t i;
    int32_t racerId;
    int8_t slot;

    if (g_PendingScriptBarriersCount)
    {
        for (b = 0; b < g_ActiveAnimatedBarrierCount; b++)
        {
            if (g_AnimatedBarrierPool[b].stateFlags != 0
                || (g_AnimatedBarrierPool[b].isActive != 0 && g_AnimatedBarrierPool[b].isActive != 1))
                continue;

            for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
            {
                VehicleInteractionState state;
                TrackingTargetContext* ctx;
                int32_t x;
                int32_t y;

                ctx = Player_ResolveLastValidTrackingContext(playerId);
                state = Player_GetLastVehicleInteractionState(playerId);
                x = ctx->world_pos_x >> 22;
                y = ctx->world_pos_y >> 22;

                if (g_AnimatedBarrierPool[b].tileX - g_AnimatedBarrierPool[b].triggerRadius > x
                    || g_AnimatedBarrierPool[b].tileX + g_AnimatedBarrierPool[b].triggerRadius < x
                    || g_AnimatedBarrierPool[b].tileY - g_AnimatedBarrierPool[b].triggerRadius > y
                    || g_AnimatedBarrierPool[b].tileY + g_AnimatedBarrierPool[b].triggerRadius < y)
                {
                    /* player is outside the trigger area */
                    if (g_AnimatedBarrierPool[b].isActive == 0 && !Barrier_CheckIsPlayerObstructing(b))
                        Barrier_TriggerCloseSequence(b);
                }
                else if (g_AnimatedBarrierPool[b].isActive == 1)
                {
                    /* player is inside: open if they meet the barrier's requirement */
                    switch (g_AnimatedBarrierPool[b].triggerType)
                    {
                    case 0: /* any vehicle */
                        if (state == VINTERACTION_STATE_DRIVING)
                            Barrier_TriggerOpenSequence(b);
                        break;

                    case 1: /* specific vehicle classes */
                        if (state == VINTERACTION_STATE_DRIVING)
                        {
                            VehicleEntityMaster* vehicle;

                            vehicle = Vehicle_GetFromId(Player_GetLastVehiclePoolIndex(playerId));
                            if (vehicle->model_id == 5
                                || vehicle->model_id == 4
                                || vehicle->model_id == 15
                                || vehicle->model_id == 32
                                || vehicle->model_id == 16
                                || vehicle->model_id == 44
                                || vehicle->car_vtype == (V_UNKNOWN_0E))
                                Barrier_TriggerOpenSequence(b);
                        }
                        break;

                    case 2: /* specific vehicle and/or palette (-1 = any) */
                        if (state == VINTERACTION_STATE_DRIVING)
                        {
                            int32_t vehicleIdx;
                            VehicleEntityMaster* vehicle;

                            /* retail widens the pool index through an int here (movsx) */
                            vehicleIdx = Player_GetLastVehiclePoolIndex(playerId);
                            vehicle = Vehicle_GetFromId(vehicleIdx);
                            if ((g_AnimatedBarrierPool[b].linkedSwitchObjId == -1
                                || vehicle->vehicle_id == g_AnimatedBarrierPool[b].linkedSwitchObjId)
                                && (g_AnimatedBarrierPool[b].autoCloseTimer == -1
                                    || vehicle->palette_index == g_AnimatedBarrierPool[b].autoCloseTimer))
                                Barrier_TriggerOpenSequence(b);
                        }
                        break;

                    case 3: /* target vehicle model */
                        if (state == VINTERACTION_STATE_DRIVING)
                        {
                            if (Vehicle_GetFromId(Player_GetTargetVehiclePoolIndex(playerId))->model_id
                                == g_AnimatedBarrierPool[b].linkedSwitchObjId)
                                Barrier_TriggerOpenSequence(b);
                        }
                        break;

                    case 5: /* script object type, AI-spawned vehicles only */
                        if (state == VINTERACTION_STATE_DRIVING)
                        {
                            int32_t vehicleIdx;
                            VehicleEntityMaster* vehicle;

                            vehicleIdx = Player_GetLastVehiclePoolIndex(playerId);
                            vehicle = Vehicle_GetFromId(vehicleIdx);
                            if ((g_AnimatedBarrierPool[b].linkedSwitchObjId == -1
                                || vehicle->scriptObjectType == g_AnimatedBarrierPool[b].linkedSwitchObjId)
                                && vehicle->spawnAIPhase)
                                Barrier_TriggerOpenSequence(b);
                        }
                        break;
                    default: /* TU-state: +1, see Mission_InitializeNew */
                        break;
                    }
                }
            }
        }
    }

    for (i = 0; i < g_LiveEntityScriptStatesCount; i++)
    {
        if (g_LiveScriptTriggers[i].triggerState != TRIGGER_STATE_DISABLED)
            ScriptTrigger_ProcessWorldTriggers(i);
    }

    for (i = 0; i < g_CraneCount; i++)
        Crane_Tick(i);

    Pursuit_HellsAngels_TickManager();
    Radio_UpdateDispatchQueue();

    if (g_GamePlayerCount > 1)
    {
        uint8_t winConditionType;
        int32_t targetLimitValue;

        PlayerSettings_GetSessionWinConditions(&winConditionType, &targetLimitValue);
        if (winConditionType == 2)
        {
            /* fire the end-of-race event once every player is on the leaderboard */
            for (racerId = PlayerList_GetFirstId(); racerId >= 0; racerId = PlayerList_GetNextId(racerId))
            {
                slot = 0;
                while (g_RaceFinishedLeaderboard[slot] != (int8_t)racerId)
                {
                    if (++slot >= 4)
                        return; /* this player hasn't finished yet */
                }
            }
            Alarm_ScheduleEvent(70, 10);
        }
    }
}

//----- (004908C0) --------------------------------------------------------
void ScriptTrigger_ProcessWorldTriggers(int32_t scriptIndex)
{
    bool skip;
    int32_t playerId;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;
    int32_t simIndex;
    VehicleEntityMaster* trackedVehicle;
    bool inView;
    int32_t trackX;
    int32_t trackY;
    PedEntityStruct* targetPed;
    char resprayCostText[12];
    char bombCostText[12];
    char cleanCostText[52];
    char resprayMessage[100];
    char bombMessage[100];
    TrackingTargetContext* tracking;
    int32_t x;
    int32_t y;
    VehicleInteractionState state;
    int32_t classType;
    int32_t vehicleId;
    int16_t modelId;
    int32_t cost;
    int32_t paletteId;
    int16_t driver;
    int16_t channel;
    int32_t bombVehicleId;
    int16_t ownVehicleId;
    int32_t firstArg;
    int32_t* checkpointSlot;
    int32_t routeTrigger;
    int8_t playerSlot;
    int32_t i;
    int32_t radius;
    int32_t gridX;
    int32_t gridY;
    int32_t worldX;
    int32_t worldY;
    int8_t viewPlayerId;
    MapRect* view;
    VehicleEntityMaster* parked;
    int8_t killThreadId;
    bool inZone;
    int32_t checkpoint;

    trackX = 0;
    trackY = 0;
    vehicle = 0;
    trackedVehicle = 0;
    ped = 0;
    targetPed = 0;
    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        skip = false;
        inZone = false;
        tracking = Player_ResolveLastValidTrackingContext(playerId);
        x = tracking->world_pos_x >> 22;
        y = tracking->world_pos_y >> 22;
        state = Player_GetLastVehicleInteractionState(playerId);
        simIndex = Player_GetLastVehiclePoolIndex(playerId);
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            vehicle = Vehicle_GetFromId(simIndex);
            break;
        case VINTERACTION_STATE_IN_TRAIN:
            skip = true;
            break;
        case VINTERACTION_STATE_ON_FOOT:
            ped = Pedestrian_GetFromId(simIndex);
            break;
        default:
            return;
        }
        if (!skip)
        {
            switch (g_LiveScriptTriggers[scriptIndex].objectClassType)
            {
            case 3:
            case 8:
            case 9:
            case 23:
                if (state != VINTERACTION_STATE_DRIVING)
                    skip = true;
                break;
            case 10:
            case 24:
                if (state != VINTERACTION_STATE_DRIVING || g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
                    skip = true;
                break;
            case 11:
            case 22:
                if (g_LiveScriptTriggers[scriptIndex].firstArg == -1)
                {
                    skip = true;
                    break;
                }
                trackedVehicle = Vehicle_GetFromId(g_LiveScriptTriggers[scriptIndex].firstArg);
                trackX = trackedVehicle->physics_state.worldX >> 22;
                trackY = trackedVehicle->physics_state.worldY >> 22;
                break;
            case 12:
                if (state == VINTERACTION_STATE_DRIVING && vehicle->model_id == 47)
                    skip = true;
                if (g_LiveScriptTriggers[scriptIndex].triggerState == TRIGGER_STATE_IDLE)
                {
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    skip = true;
                }
                break;
            case 14:
            case 28:
            case 29:
            case 32:
                if (g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
                {
                    skip = true;
                    break;
                }
                vehicle = Vehicle_GetFromId(g_LiveScriptTriggers[scriptIndex].executionStatus);
                if (vehicle->currentDriverEntityHandle > -1)
                {
                    ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
                    if (ped->spriteRemap == 37)
                    {
                        skip = true;
                        break;
                    }
                }
                x = vehicle->physics_state.worldX >> 22;
                y = vehicle->physics_state.worldY >> 22;
                break;
            case 15:
            case 16:
                if (state != VINTERACTION_STATE_DRIVING || g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
                    skip = true;
                break;
            case 21:
                if (g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
                {
                    skip = true;
                    break;
                }
                ped = Pedestrian_GetFromId(g_LiveScriptTriggers[scriptIndex].executionStatus);
                if (ped->spriteRemap == 37)
                {
                    skip = true;
                    break;
                }
                x = ped->physics.worldX >> 22;
                y = ped->physics.worldY >> 22;
                break;
            case 25:
            case 33:
                if (g_LiveScriptTriggers[scriptIndex].executionStatus != -1)
                    vehicle = Vehicle_GetFromId(g_LiveScriptTriggers[scriptIndex].executionStatus);
                else if (state == VINTERACTION_STATE_DRIVING)
                    vehicle = Vehicle_GetFromId(simIndex);
                else
                    break;
                x = vehicle->physics_state.worldX >> 22;
                y = vehicle->physics_state.worldY >> 22;
                break;
            case 26:
                if (state != VINTERACTION_STATE_ON_FOOT)
                {
                    skip = true;
                    break;
                }
                ped = Pedestrian_GetFromId(simIndex);
                break;
            case 27:
                if (state != VINTERACTION_STATE_ON_FOOT || g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
                {
                    skip = true;
                    break;
                }
                ped = Pedestrian_GetFromId(simIndex);
                targetPed = Pedestrian_GetFromId(g_LiveScriptTriggers[scriptIndex].executionStatus);
                break;
            case 30:
                if (g_LiveScriptTriggers[scriptIndex].executionStatus == -1 || g_LiveScriptTriggers[scriptIndex].firstArg == -1)
                {
                    skip = true;
                    break;
                }
                ped = Pedestrian_GetFromId(g_LiveScriptTriggers[scriptIndex].executionStatus);
                if (ped->spriteRemap == 37)
                {
                    skip = true;
                    break;
                }
                x = ped->physics.worldX >> 22;
                y = ped->physics.worldY >> 22;
                vehicle = Vehicle_GetFromId(g_LiveScriptTriggers[scriptIndex].firstArg);
                break;
            default: /* TU-state: +1, see Mission_InitializeNew */
                break;
            }
        }
        if (skip)
            continue;

        classType = g_LiveScriptTriggers[scriptIndex].objectClassType;
        if (classType == 11 || classType == 22)
        {
            if (trackX - g_LiveScriptTriggers[scriptIndex].packedConfigD <= x
                && trackX + g_LiveScriptTriggers[scriptIndex].packedConfigD >= x
                && trackY - g_LiveScriptTriggers[scriptIndex].packedConfigD <= y
                && trackY + g_LiveScriptTriggers[scriptIndex].packedConfigD >= y)
                inZone = true;
        }
        else if (g_LiveScriptTriggers[scriptIndex].sectorGridX - g_LiveScriptTriggers[scriptIndex].packedConfigD <= x
            && g_LiveScriptTriggers[scriptIndex].sectorGridX + g_LiveScriptTriggers[scriptIndex].packedConfigD >= x
            && g_LiveScriptTriggers[scriptIndex].sectorGridY - g_LiveScriptTriggers[scriptIndex].packedConfigD <= y
            && g_LiveScriptTriggers[scriptIndex].sectorGridY + g_LiveScriptTriggers[scriptIndex].packedConfigD >= y)
        {
            inZone = true;
        }

        if (classType != 9 && classType != 26 && classType != 24 && classType != 10 && classType != 27
                && classType != 28 && classType != 29 && classType != 30 && classType != 32 && classType != 19
                && classType != 20 && classType != 11 && classType != 22 && classType != 16
                && (inZone || (state == VINTERACTION_STATE_DRIVING
                    && vehicle->vehicle_id == g_LiveScriptTriggers[scriptIndex].executionStatus && inZone))
            || classType == 9 && vehicle->scriptObjectType == g_LiveScriptTriggers[scriptIndex].packedConfigD
                && vehicle->scriptObjectType > -1
            || (classType == 11 || classType == 22) && inZone
            || classType == 24 && vehicle->vehicle_id == g_LiveScriptTriggers[scriptIndex].executionStatus
                && vehicle->spawnAIPhase > 0
            || classType == 26 && ped->isActivelyFiring == 1 && inZone && ped->equipped_weapon_type
            || classType == 27 && ped->isActivelyFiring == 1 && Ped_IsVisibleToAnyPlayer(targetPed)
                && ped->equipped_weapon_type
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 10 && inZone
                && vehicle->vehicle_id == g_LiveScriptTriggers[scriptIndex].executionStatus
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 28 && inZone && vehicle->damagePercent >= 100
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 29
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 32
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 19 && inZone
                && g_MissionCheckpointRoute[g_PlayerCheckpointIndex[(int8_t)playerId]] == scriptIndex
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 20 && inZone
                && g_MissionCheckpointRoute[g_PlayerCheckpointIndex[(int8_t)playerId]] == scriptIndex
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 30 && ped->targetVehicleHandle == vehicle->vehicle_id
                && ped->activeState >= PED_STATE_CLIMB_INTO_CAR_1
                && (ped->ai_role == PED_AI_ROLE_DRIVER || ped->ai_role == PED_AI_ROLE_PASSENGER)
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 16 && inZone && state == VINTERACTION_STATE_DRIVING
                && vehicle->vehicle_id == g_LiveScriptTriggers[scriptIndex].executionStatus
                && g_LiveScriptTriggers[scriptIndex].triggerState != TRIGGER_STATE_BUSY && !skip)
        {
            if (g_LiveScriptTriggers[scriptIndex].triggerState == TRIGGER_STATE_REARM_PENDING)
            {
                if (g_LiveScriptTriggers[scriptIndex].customAttrE > 0
                    && g_LiveScriptTriggers[scriptIndex].objectClassType != 29
                    && g_LiveScriptTriggers[scriptIndex].objectClassType != 32)
                {
                    Alarm_Register(g_LiveScriptTriggers[scriptIndex].customAttrE, 4, scriptIndex);
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_ALARM_PENDING;
                }
                else
                {
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_IDLE;
                }
            }
        }
        else if (g_LiveScriptTriggers[scriptIndex].objectClassType == 25
            || g_LiveScriptTriggers[scriptIndex].objectClassType == 33)
        {
            g_LiveScriptTriggers[scriptIndex].executionStatus = -1;
        }

        if (g_LiveScriptTriggers[scriptIndex].triggerState != TRIGGER_STATE_IDLE)
            continue;

        switch (g_LiveScriptTriggers[scriptIndex].objectClassType)
        {
        case 0:
            firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
            g_AnimatedBarrierPool[firstArg].isActive = 2;
            Map_ModifyBlockSlope(g_AnimatedBarrierPool[firstArg].tileX, g_AnimatedBarrierPool[firstArg].tileY,
                g_AnimatedBarrierPool[firstArg].tileZ, 0x40);
            g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 0;
            Animation_ConfigureCustomSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
            Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 2, firstArg);
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            break;
        case 1:
            firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
            g_AnimatedBarrierPool[firstArg].isActive = 3;
            Animation_PortraitInitializeSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
            Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 3, firstArg);
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 1;
            break;
        case 2:
            if (g_AnimatedBarrierPool[g_LiveScriptTriggers[scriptIndex].firstArg].isActive == 0)
            {
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
                firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
                g_AnimatedBarrierPool[firstArg].isActive = 3;
                Animation_PortraitInitializeSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                    g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
                Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 3, firstArg);
                g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 1;
            }
            else if (g_AnimatedBarrierPool[g_LiveScriptTriggers[scriptIndex].firstArg].isActive == 1)
            {
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
                firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
                g_AnimatedBarrierPool[firstArg].isActive = 2;
                Map_ModifyBlockSlope(g_AnimatedBarrierPool[firstArg].tileX, g_AnimatedBarrierPool[firstArg].tileY,
                    g_AnimatedBarrierPool[firstArg].tileZ, 0x40);
                g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 0;
                Animation_ConfigureCustomSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                    g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
                Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 2, firstArg);
            }
            break;
        case 3:
            if (Player_GetLastVehicleInteractionState(playerId) != VINTERACTION_STATE_DRIVING)
                break;
            vehicle = Vehicle_GetFromId(simIndex);
            modelId = vehicle->model_id;
            if (modelId != 4 && modelId != 5 && modelId != 16 && modelId != 15 && modelId != 32 && modelId != 42)
            {
                if (vehicle->scriptObjectType == -1)
                {
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                }
                else if (modelId == 47)
                {
                    if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                        HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_Text_NoModelCarRespray));
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    break;
                }
                else if (Vehicle_IsPaletteEntryValid(vehicle, g_LiveScriptTriggers[scriptIndex].firstArg)
                    && vehicle->palette_index != g_LiveScriptTriggers[scriptIndex].firstArg)
                {
                    cost = Vehicle_CalculateResprayCost(vehicle->vehicle_id, playerId);
                    if (Player_GetCurrentScore(playerId) < cost)
                    {
                        if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                            HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_NoRespray));
                    }
                    else
                    {
                        paletteId = g_LiveScriptTriggers[scriptIndex].firstArg;
                        if (Player_GetLastVehicleInteractionState(playerId) == VINTERACTION_STATE_DRIVING)
                        {
                            parked = Vehicle_GetFromId(Player_GetLastVehiclePoolIndex(playerId));
                            Vehicle_SetPaletteId(parked, paletteId);
                        }
                        Audio_PlaySpatialWorldSFX_IfInitialized(
                            (g_LiveScriptTriggers[scriptIndex].sectorGridX << 22) + 0x200000,
                            (g_LiveScriptTriggers[scriptIndex].sectorGridY << 22) + 0x200000,
                            (g_LiveScriptTriggers[scriptIndex].sectorGridX << 22) + 0x200000,
                            42);
                        if (playerId == g_LocalPlayerId)
                        {
                            HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_ResprayDone));
                            if (Player_GetCurrentScore(playerId) == cost)
                            {
                                HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_AllYour));
                            }
                            else
                            {
                                _itoa(cost, resprayCostText, 10);
                                sprintf(resprayMessage, GetLanguageTextString(s_LanguageKey_BombCost), resprayCostText);
                                HUD_AllocateMessageLine_Chat(resprayMessage);
                            }
                        }
                        Vehicle_ResetState(vehicle);
                        Player_DeductScore(playerId, cost);
                        Player_ResetWantedLevelByPedHandle(vehicle->currentDriverEntityHandle);
                        Player_ResetWantedPointsByPedHandle(vehicle->currentDriverEntityHandle);
                        driver = vehicle->currentDriverEntityHandle;
                        channel = Radio_FindChannelBySourceId(driver);
                        if (channel != -1)
                        {
                            Player_ResetWantedLevelByPedHandle(driver);
                            Player_ResetWantedPointsByPedHandle(driver);
                            Radio_ReleaseAudioStateChannel(channel);
                        }
                    }
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    break;
                }
                if (Player_GetWantedPointsByPedHandle(vehicle->currentDriverEntityHandle) > 0)
                {
                    cost = Vehicle_CalculateResprayCost(vehicle->vehicle_id, playerId);
                    if (cost > 0)
                    {
                        if (Player_GetCurrentScore(playerId) < cost)
                        {
                            if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                                HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_NoRespray));
                        }
                        else
                        {
                            if (playerId == g_LocalPlayerId)
                            {
                                HUD_AllocateMessageLine_Chat(GetLanguageTextString(aCleanDone));
                                if (Player_GetCurrentScore(playerId) == cost)
                                {
                                    HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_AllYour));
                                }
                                else
                                {
                                    _itoa(cost, cleanCostText, 10);
                                    sprintf(g_szStringScratchpad, GetLanguageTextString(s_LanguageKey_BombCost), cleanCostText);
                                    HUD_AllocateMessageLine_Chat(g_szStringScratchpad);
                                }
                            }
                            Vehicle_ResetState(vehicle);
                            Player_DeductScore(playerId, cost);
                            Player_ResetWantedLevelByPedHandle(vehicle->currentDriverEntityHandle);
                            Player_ResetWantedPointsByPedHandle(vehicle->currentDriverEntityHandle);
                            driver = vehicle->currentDriverEntityHandle;
                            channel = Radio_FindChannelBySourceId(driver);
                            if (channel != -1)
                            {
                                Player_ResetWantedLevelByPedHandle(driver);
                                Player_ResetWantedPointsByPedHandle(driver);
                                Radio_ReleaseAudioStateChannel(channel);
                            }
                        }
                    }
                }
            }
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
            break;
        case 4:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            break;
        case 8:
            if (Player_GetLastVehicleInteractionState(playerId) == VINTERACTION_STATE_DRIVING)
            {
                bombVehicleId = Player_GetLastVehiclePoolIndex(playerId);
                vehicle = Vehicle_GetFromId(bombVehicleId);
                modelId = vehicle->model_id;
                if (modelId == 47)
                {
                    if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                        HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_Text_NoModelCarRespray));
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    break;
                }
                if (modelId == 37)
                {
                    if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                        HUD_AllocateMessageLine_Chat(GetLanguageTextString(aNoTankRespray));
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    break;
                }
                if ((modelId == 4 || modelId == 5 || modelId == 16 || modelId == 15 || modelId == 32 || modelId == 42)
                    && modelId != 4 && modelId != 32)
                {
                    if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                        HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_NoEmergencyRespray));
                    g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                    break;
                }
                if (vehicle->spawnAIPhase == 0)
                {
                    if (Player_GetCurrentScore(playerId) < g_CarBombEquipCost)
                    {
                        if (playerId == g_LocalPlayerId && !HUD_GetNeedsRenderUpdate())
                            HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_NoRespray));
                    }
                    else
                    {
                        if (playerId == g_LocalPlayerId)
                        {
                            HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_Text_BombAdded));
                            if (Player_GetCurrentScore(playerId) == g_CarBombEquipCost)
                            {
                                HUD_AllocateMessageLine_Chat(GetLanguageTextString(s_LanguageKey_AllYour));
                            }
                            else
                            {
                                _itoa(g_CarBombEquipCost, bombCostText, 10);
                                sprintf(bombMessage, GetLanguageTextString(s_LanguageKey_BombCost), bombCostText);
                                HUD_AllocateMessageLine_Chat(bombMessage);
                            }
                        }
                        parked = Vehicle_GetFromId(bombVehicleId);
                        parked->spawnAIPhase = 1;
                        parked->damagePercent = 0;
                        parked->bombDetonationTimer = 125;
                        Player_DeductScore(playerId, g_CarBombEquipCost);
                    }
                }
            }
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
            break;
        case 9:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            break;
        case 10:
            if (g_AnimatedBarrierPool[g_LiveScriptTriggers[scriptIndex].firstArg].isActive == 0)
            {
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
                firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
                g_AnimatedBarrierPool[firstArg].isActive = 3;
                Animation_PortraitInitializeSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                    g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
                Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 3, firstArg);
                g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 1;
            }
            else if (g_AnimatedBarrierPool[g_LiveScriptTriggers[scriptIndex].firstArg].isActive == 1)
            {
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
                firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
                g_AnimatedBarrierPool[firstArg].isActive = 2;
                Map_ModifyBlockSlope(g_AnimatedBarrierPool[firstArg].tileX, g_AnimatedBarrierPool[firstArg].tileY,
                    g_AnimatedBarrierPool[firstArg].tileZ, 0x40);
                g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[firstArg].textureId] = 0;
                Animation_ConfigureCustomSequence(g_AnimatedBarrierPool[firstArg].animationFaceId, 15,
                    g_AnimatedBarrierPool[firstArg].triggerId, 2, g_AnimatedBarrierPool[firstArg].animationSpeed);
                Animation_RegisterCallback(g_AnimatedBarrierPool[firstArg].animationFaceId, 2, firstArg);
            }
            break;
        case 11:
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            switch (state)
            {
            case VINTERACTION_STATE_DRIVING:
                AI_RegisterActorTracker((int16_t)g_LiveScriptTriggers[scriptIndex].firstArg, vehicle->currentDriverEntityHandle,
                    (int16_t)g_LiveScriptTriggers[scriptIndex].executionStatus);
                break;
            case VINTERACTION_STATE_ON_FOOT:
                AI_RegisterActorTracker((int16_t)g_LiveScriptTriggers[scriptIndex].firstArg, ped->entity_id,
                    (int16_t)g_LiveScriptTriggers[scriptIndex].executionStatus);
                break;
            }
            break;
        case 12:
            if (!g_IsRaceExecutionSuspended && !Player_IsRCControlActive(playerId))
            {
                Script_SetThreadHandlerToScriptIndex(scriptIndex,
                    ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            }
            break;
        case 13:
            gridX = g_LiveScriptTriggers[scriptIndex].sectorGridX;
            radius = g_LiveScriptTriggers[scriptIndex].packedConfigD;
            if (gridX - radius <= x && radius + gridX >= x)
            {
                gridY = g_LiveScriptTriggers[scriptIndex].sectorGridY;
                if (gridY - radius <= y && radius + gridY >= y
                    && (gridX - 3 > x || gridX + 3 < x || gridY - 3 > y || gridY + 3 < y)
                    && g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].firstArg].triggerState == TRIGGER_STATE_BUSY)
                {
                    g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].firstArg].triggerState = TRIGGER_STATE_REARM_PENDING;
                }
            }
            break;
        case 14:
            if (vehicle->driverAIClass != VEHICLE_CONTROL_PARKED)
                Script_SetThreadHandlerToScriptIndex(scriptIndex,
                    ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            break;
        case 15:
            if (vehicle->model_id == g_LiveScriptTriggers[scriptIndex].executionStatus
                && state == VINTERACTION_STATE_DRIVING
                && Player_GetLastVehiclePoolIndex(playerId) == vehicle->vehicle_id)
            {
                Script_SetThreadHandlerToScriptIndex(scriptIndex,
                    ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            }
            break;
        case 16:
            ownVehicleId = vehicle->vehicle_id;
            if (ownVehicleId == g_LiveScriptTriggers[scriptIndex].executionStatus
                && state == VINTERACTION_STATE_DRIVING
                && Player_GetLastVehiclePoolIndex(playerId) == ownVehicleId)
            {
                Script_SetThreadHandlerToScriptIndex(scriptIndex,
                    ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            }
            break;
        case 17:
            g_LiveScriptTriggers[scriptIndex].firstArg = 0;
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].triggerState = TRIGGER_STATE_REARM_PENDING;
            break;
        case 18:
            g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].firstArg].triggerState = TRIGGER_STATE_DISABLED;
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            break;
        case 19:
            firstArg = g_LiveScriptTriggers[scriptIndex].firstArg;
            playerSlot = (int8_t)playerId;
            checkpointSlot = &g_PlayerCheckpointIndex[playerSlot];
            checkpoint = *checkpointSlot;
            routeTrigger = g_MissionCheckpointRoute[checkpoint];
            if (firstArg != -1)
            {
                if (routeTrigger != scriptIndex || playerId == firstArg)
                    break;
                *checkpointSlot = checkpoint + 1;
                if (Player_IsLocalPlayer(playerSlot))
                {
                    Audio_SetDefaultAmbientVolumes(16);
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(aSecondCheckpoi));
                    HUD_DisableObjectiveArrow();
                    HUD_EnableObjectiveArrow(
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].sectorGridX << 6,
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].sectorGridY << 6,
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].objectTypeModifier << 6);
                }
            }
            else
            {
                if (routeTrigger != scriptIndex)
                    break;
                *checkpointSlot = checkpoint + 1;
                g_LiveScriptTriggers[scriptIndex].firstArg = playerId;
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
                g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].triggerState = TRIGGER_STATE_REARM_PENDING;
                if (Player_IsLocalPlayer(playerSlot))
                {
                    Audio_SetDefaultAmbientVolumes(15);
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_LanguageKey_FirstOverCheckpoint));
                    HUD_DisableObjectiveArrow();
                    HUD_EnableObjectiveArrow(
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].sectorGridX << 6,
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].sectorGridY << 6,
                        g_LiveScriptTriggers[g_LiveScriptTriggers[scriptIndex].executionStatus].objectTypeModifier << 6);
                }
            }
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
            break;
        case 20:
            playerSlot = (int8_t)playerId;
            checkpoint = g_PlayerCheckpointIndex[playerSlot];
            checkpointSlot = &g_PlayerCheckpointIndex[playerSlot];
            if (g_MissionCheckpointRoute[checkpoint] != scriptIndex || playerId == g_LiveScriptTriggers[scriptIndex].firstArg)
                break;
            if (g_PlayerRaceFinishTimes[playerId] == -1)
                g_PlayerRaceFinishTimes[playerId] = g_EngineTickCounter;
            if (g_LiveScriptTriggers[scriptIndex].firstArg == -1)
            {
                g_LiveScriptTriggers[scriptIndex].firstArg = playerId;
                *checkpointSlot = checkpoint + 1;
                g_RaceFinishedLeaderboard[0] = playerSlot;
                if (Player_IsLocalPlayer(playerSlot))
                {
                    Audio_SetDefaultAmbientVolumes(4);
                    HUD_DisableObjectiveArrow();
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_LanguageKey_WinRace));
                }
                else
                {
                    Audio_SetDefaultAmbientVolumes(6);
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_LanguageKey_LostRace));
                }
            }
            else
            {
                if (g_MissionCheckpointRoute[checkpoint] != scriptIndex)
                    break;
                *checkpointSlot = checkpoint + 1;
                if (Player_IsLocalPlayer(playerSlot))
                {
                    HUD_TriggerDispatchNotification(1, GetLanguageTextString(s_LanguageKey_LostRace));
                    HUD_DisableObjectiveArrow();
                }
                for (i = 0; i < 4; i++)
                {
                    if (g_RaceFinishedLeaderboard[i] == -1)
                    {
                        g_RaceFinishedLeaderboard[i] = playerSlot;
                        break;
                    }
                }
            }
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_REARM_PENDING;
            break;
        case 21:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            break;
        case 22:
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
            ActorTracker_RegisterVehicleDestination(trackedVehicle->vehicle_id,
                (int16_t)g_LiveScriptTriggers[scriptIndex].sectorGridX, (int16_t)g_LiveScriptTriggers[scriptIndex].sectorGridY,
                (int16_t)g_LiveScriptTriggers[scriptIndex].objectTypeModifier);
            break;
        case 23:
            if (Player_GetLastVehicleInteractionState(playerId) == VINTERACTION_STATE_DRIVING && vehicle->spawnAIPhase > 0)
            {
                if (playerId == g_LocalPlayerId)
                    HUD_AllocateMessageLine_Chat(GetLanguageTextString("bomb_off"));
                Vehicle_GetFromId(vehicle->vehicle_id)->spawnAIPhase = 0;
            }
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            break;
        case 24:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            break;
        case 25:
        case 33:
            if (g_LiveScriptTriggers[scriptIndex].executionStatus == -1)
            {
                g_LiveScriptTriggers[scriptIndex].executionStatus = simIndex;
            }
            else if (vehicle->damagePercent >= 100)
            {
                Script_SetThreadHandlerToScriptIndex(scriptIndex,
                    ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            }
            break;
        case 26:
        case 27:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            break;
        case 28:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            break;
        case 29:
            if (vehicle->currentVelocitySigned == 0)
            {
                inView = false;
                vehicleId = vehicle->vehicle_id;
                parked = Vehicle_GetFromId(vehicleId);
                worldX = parked->physics_state.worldX >> 16;
                worldY = parked->physics_state.worldY >> 16;
                for (viewPlayerId = PlayerList_GetFirstId(); viewPlayerId >= 0; viewPlayerId = PlayerList_GetNextId(viewPlayerId))
                {
                    view = Player_GetViewBoundsPtr(viewPlayerId);
                    if (view->min_x <= worldX && view->min_y <= worldY && view->max_x >= worldX && view->max_y >= worldY
                        && worldX >= 16 && worldY >= 16 && worldX <= 16368 && worldY <= 16368)
                    {
                        inView = true;
                        break;
                    }
                }
                if (inView)
                {
                    if (vehicle->aiActionOverrideState == 2 && !vehicle->is_sleeping_flag)
                    {
                        if (++g_LiveScriptTriggers[scriptIndex].customAttrE >= 400)
                            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                    }
                    else if (++g_LiveScriptTriggers[scriptIndex].customAttrE >= 65)
                    {
                        Script_SetThreadHandlerToScriptIndex(scriptIndex,
                            ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
                    }
                    break;
                }
            }
            g_LiveScriptTriggers[scriptIndex].customAttrE = 0;
            break;
        case 30:
            Script_SetThreadHandlerToScriptIndex(scriptIndex,
                ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].packedConfigD));
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            break;
        case 31:
            g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_DISABLED;
            Audio_SetDefaultAmbientVolumes(14);
            break;
        case 32:
            vehicleId = vehicle->vehicle_id;
            parked = Vehicle_GetFromId(vehicleId);
            if ((g_WorldGridTileMapArray[(parked->physics_state.worldZ - 0x40000) >> 22]
                    [parked->physics_state.worldY >> 22][parked->physics_state.worldX >> 22] & 0xF) == 0
                && vehicle->currentVelocitySigned == 0
                && Vehicle_IsWithinAnyPlayerView(vehicle))
            {
                if (++g_LiveScriptTriggers[scriptIndex].customAttrE >= 65)
                    Script_SetThreadHandlerToScriptIndex(scriptIndex,
                        ScriptThread_Spawn(playerId, scriptIndex, g_LiveScriptTriggers[scriptIndex].firstArg));
            }
            else
            {
                g_LiveScriptTriggers[scriptIndex].customAttrE = 0;
            }
            break;
        }
        killThreadId = g_LiveScriptTriggers[scriptIndex].killThreadId;
        if (killThreadId > -1 && g_LiveScriptTriggers[scriptIndex].objectClassType != 33)
            ScriptThread_Terminate(killThreadId);
    }
}

//----- (00492460) --------------------------------------------------------
int32_t Vehicle_CalculateResprayCost(int32_t vehicleId, int32_t playerId)
{
    int32_t i;
    int32_t damagePercent;
    VehicleEntityMaster* vehicle;
    int32_t wantedLevel;
    uint32_t scoreMultiplier;
    int32_t wantedCost;
    int32_t carValue;

    vehicle = Vehicle_GetFromId(vehicleId);
    damagePercent = vehicle->damagePercent;
    carValue = 1000 * g_pCarInfoTableTrack[g_ModelToCarInfoLookup[Vehicle_GetFromId(vehicle->vehicle_id)->model_id]]->value[0];
    wantedLevel = Player_GetWantedLevel(playerId);
    scoreMultiplier = Player_GetScoreMultiplier(playerId);
    if (wantedLevel > 0)
    {
        wantedCost = 1000;
        if (wantedLevel > 1)
        {
            for (i = wantedLevel - 1; i > 0; i--)
                wantedCost *= 2;
        }
    }
    else
    {
        wantedCost = 0;
    }
    if (carValue * damagePercent / 100 || wantedLevel)
        return (int32_t)((scoreMultiplier + 100) * (wantedCost + carValue * damagePercent / 100)) / 100;
    return 500;
}

//----- (00492520) --------------------------------------------------------
void ScriptTrigger_SetTriggerStateZero(int command)
{
    g_LiveScriptTriggers[command].triggerState = TRIGGER_STATE_IDLE;
}

//----- (00489AE0) --------------------------------------------------------
int8_t Audio_StartPositionalEmitter(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    char v3; // bl

    v3 = 0;
    while (g_FireAudioSlotActive[v3])
    {
        if (++v3 >= 5)
            return -1;
    }
    Audio_RegisterFireAudioEmitter(v3, worldX, worldY, worldZ);
    g_FireAudioSlotActive[v3] = 1;
    return v3;
}

//----- (00489B30) --------------------------------------------------------
void Audio_FreeFireOrAlarmEmitterSlot(uint8_t slotIndex)
{
    Audio_FreeFireAudioEmitter(slotIndex);
    g_FireAudioSlotActive[(char)slotIndex] = 0;
}

//----- (00489B50) --------------------------------------------------------
void Audio_StopAllFireEmitters()
{
    int i; // esi

    for (i = 0; i < 5; ++i)
    {
        Audio_FreeFireAudioEmitter(i);
        g_FireAudioSlotActive[i] = 0;
    }
}

//----- (0048A320) --------------------------------------------------------
void ScriptTrigger_SetKillThreadId(int triggerIndex, uint8_t threadId)
{
    g_LiveScriptTriggers[triggerIndex].killThreadId = threadId;
}

//----- (0048A340) --------------------------------------------------------
void ScriptTrigger_ResetUnflaggedEntities()
{
    uint8_t* p_auxFlags; // eax

    p_auxFlags = &g_LiveScriptTriggers[0].auxFlags;
    /* Retail compares against 0x739E86: the end of the 210-entry pool plus the
       auxFlags offset (28), so every entry is visited whatever global follows. */
    do
    {
        if (!*p_auxFlags)
            *((int*)p_auxFlags - 7) = 4;
        p_auxFlags += 29;
    } while (p_auxFlags < (uint8_t*)&g_LiveScriptTriggers[210] + 28);
}

//----- (0048A230) --------------------------------------------------------
int32_t ScriptEntity_AllocateLiveState(
    uint8_t rawParamA,
    uint8_t rawParamB,
    uint8_t rawParamC,
    int32_t objectClassType,
    int32_t firstArg,
    int32_t packedConfigD,
    int32_t customAttrE,
    uint8_t auxFlags)
{
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].sectorGridX = rawParamA;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].sectorGridY = rawParamB;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].objectTypeModifier = rawParamC;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].objectClassType = objectClassType;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].firstArg = firstArg;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].packedConfigD = packedConfigD;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].customAttrE = customAttrE;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].triggerState = TRIGGER_STATE_REARM_PENDING;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].executionStatus = -1;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].killThreadId = -1;
    g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].auxFlags = auxFlags;
    if (objectClassType == 10
        || objectClassType == 11
        || objectClassType == 14
        || objectClassType == 15
        || objectClassType == 16
        || objectClassType == 19
        || objectClassType == 21
        || objectClassType == 24
        || objectClassType == 27
        || objectClassType == 28
        || objectClassType == 29
        || objectClassType == 30
        || objectClassType == 25
        || objectClassType == 33)
    {
        g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].customAttrE = 0;
        g_LiveScriptTriggers[g_LiveEntityScriptStatesCount].executionStatus = customAttrE;
    }
    return g_LiveEntityScriptStatesCount++;
}

//----- (0048AA40) --------------------------------------------------------
bool TargetTracking_RegisterPair(int32_t entityHandle, int32_t objectiveEntityHandle)
{
    int32_t i;

    /* Find the first available slot (where entityHandle is -1) */
    for (i = 0; i < 25; ++i)
    {
        if (g_LevelTargetEntityPairs[i].entityHandle == -1)
        {
            g_LevelTargetEntityPairs[i].entityHandle = entityHandle;
            g_LevelTargetEntityPairs[i].objectiveConfigId = objectiveEntityHandle;
            return true;
        }
    }
    return false;
}

//----- (0048AA80) --------------------------------------------------------
void Mission_ResolveTargetObjectiveCollision(int32_t vehicleId, int32_t vehicleId2)
{
    int32_t i;
    int32_t playerId;

    for (i = 0; i < 25; ++i)
    {
        /* Check if this target pair matches the target vehicle */
        if (g_LevelTargetEntityPairs[i].objectiveConfigId == vehicleId)
        {
            /* Search for an active player interacting with vehicleId2 */
            for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
            {
                if (Player_GetLastVehicleInteractionState(playerId) == 0
                    && Player_GetLastVehiclePoolIndex(playerId) == vehicleId2
                    && g_LiveScriptTriggers[g_LevelTargetEntityPairs[i].entityHandle].triggerState != TRIGGER_STATE_DISABLED)
                {
                    ScriptEntity* trigger = &g_LiveScriptTriggers[g_LevelTargetEntityPairs[i].entityHandle];
                    g_LevelTargetEntityPairs[i].objectiveConfigId = -1;
                    g_LevelTargetEntityPairs[i].entityHandle = -1;
                    trigger->triggerState = TRIGGER_STATE_IDLE;
                    return;
                }
            }
        }
    }
}

//----- (0048AB30) --------------------------------------------------------
void ScriptTrigger_ResetSlotOpcode(int32_t slotId)
{
    g_LiveScriptTriggers[slotId].triggerState = TRIGGER_STATE_REARM_PENDING;
}

//----- (0048AB50) --------------------------------------------------------
void ScriptTrigger_SetStateBusy(int32_t scriptIndex)
{
    if (scriptIndex > -1 && scriptIndex < 210)
        g_LiveScriptTriggers[scriptIndex].triggerState = TRIGGER_STATE_BUSY;
    else
        sys_FatalEngineError(ERR_INVALID_TRIGGER_REQUEST, 421, scriptIndex);
}

//----- (0048AB90) --------------------------------------------------------
void ScriptTrigger_Disable(int32_t triggerSlotIdx)
{
    if (triggerSlotIdx > -1 && triggerSlotIdx < 210)
    {
        g_LiveScriptTriggers[triggerSlotIdx].triggerState = TRIGGER_STATE_DISABLED;
        return;
    }
    sys_FatalEngineError(ERR_INVALID_TRIGGER_REQUEST, 422, triggerSlotIdx);
}

//----- (0048ABD0) --------------------------------------------------------
void ScriptTrigger_SetPrimaryTargetEntity(int triggerHandle, int primaryEntityHandle)
{
    g_LiveScriptTriggers[triggerHandle].executionStatus = primaryEntityHandle;
}

//----- (0048ABF0) --------------------------------------------------------
void ScriptTrigger_SetSecondaryTargetEntity(int triggerHandle, int secondaryEntityHandle)
{
    g_LiveScriptTriggers[triggerHandle].firstArg = secondaryEntityHandle;
}

//----- (0048AC10) --------------------------------------------------------
char Crane_ValidateYardIntegrity(int32_t missionObjectiveIdx, int32_t ignoredEntityId)
{
    LevelCrane* crane;
    char valid;
    int32_t i;
    VehicleEntityMaster* vehicle;
    SpatialGridLinkNode* node;
    int32_t vehicleId;
    int32_t gridX;
    int32_t gridY;
    int32_t orientation;
    int32_t expectedY;
    VehicleEntityMaster* stored;
    VehicleEntityMaster* occupant;

    valid = 1;
    crane = &g_CranePool[missionObjectiveIdx];
    for (i = 0; i < crane->storedVehicleCount; i++)
    {
        SetSpatialQueryMutexLockZero();
        /* original indexes crane 0's slots here, not this crane's */
        if (g_CranePool[0].storedVehicleIds[i] == -1)
            continue;

        vehicle = Vehicle_GetFromId(crane->storedVehicleIds[i]);
        for (node = SpatialGrid_Query3x3Neighborhood(vehicle->physics_state.worldX, vehicle->physics_state.worldY, vehicle->vehicle_id);
            node;
            node = node->pNextNode)
        {
            vehicleId = node->pEntityStruct.pVehicle->vehicle_id;
            if (!Crane_IsVehicleClaimed(vehicleId) && vehicleId != ignoredEntityId
                && Crane_IsVehicleOnYardTile(crane, vehicleId))
            {
                valid = 0;
                break;
            }
        }

        if (valid == 1)
        {
            orientation = crane->orientation;
            gridY = crane->targetGridY >> 6;
            gridX = crane->targetGridX >> 6;
            stored = Vehicle_GetFromId(crane->storedVehicleIds[i]);
            expectedY = ((gridY + orientation * ((5 - i) / 3)) << 22) + 0x200000;
            if (((gridX + (5 - i) % 3) << 22) - stored->physics_state.worldX != 0xFFE00000
                || stored->physics_state.worldY != expectedY)
                valid = 0;
        }
    }

    if (crane->storedVehicleCount == 0)
    {
        for (node = SpatialGrid_Query3x3Neighborhood(crane->targetGridX << 16, crane->targetGridY << 16, crane->grabbedVehicleId);
            node;
            node = node->pNextNode)
        {
            occupant = node->pEntityStruct.pVehicle;
            if ((occupant->physics_state.worldX >> 22 << 6) == (crane->targetGridX >> 6 << 6)
                && (occupant->physics_state.worldY >> 22 << 6) == (crane->targetGridY >> 6 << 6)
                && occupant->vehicle_id != crane->grabbedVehicleId)
                valid = 0;
        }
    }
    SetSpatialQueryMutexLockZero();
    return valid;
}

//----- (0048AE70) --------------------------------------------------------
int32_t Crane_TryAssignVehicle(int32_t craneObjIdx, int32_t vehicleHandle)
{
    VehicleEntityMaster* v2; // eax

    v2 = Vehicle_GetFromId(vehicleHandle);
    if (g_CranePool[craneObjIdx].craneState)
        return 2;
    if (g_CranePool[craneObjIdx].storedVehicleCount == 6)
        return 1;
    if (v2->attachedChildCount > 0)
        return 3;
    if (v2->scriptObjectType > -1)
        return 4;
    g_CranePool[craneObjIdx].craneState = 1;
    g_CranePool[craneObjIdx].grabbedVehicleId = vehicleHandle;
    return 0;
}

//----- (0048AEF0) --------------------------------------------------------
void Crane_Tick(int craneIdx)
{
    int32_t craneState; // eax
    int32_t v2; // ebx
    int32_t v3; // edi
    VehicleEntityMaster* v4; // eax
    int32_t worldX; // edx
    int32_t worldY; // eax
    int32_t grabbedVehicleId; // eax
    VehicleEntityMaster* v14; // eax
    int16_t angle; // cx
    int16_t v16; // dx
    int16_t v17; // cx
    int16_t v18; // cx
    int32_t v19; // eax
    int16_t v25; // cx
    int32_t v26; // eax
    bool v27; // zf
    int16_t i; // bx
    int32_t v29; // eax
    int* v30; // ebp
    char* LanguageTextString; // eax
    VehicleEntityMaster* v32; // eax
    int32_t c;

    craneState = g_CranePool[craneIdx].craneState;
    if (craneState != 7
        && craneState != 8
        && g_CranePool[craneIdx].grabbedVehicleId > -1
        && !Crane_ValidateYardIntegrity(craneIdx, -1))
    {
        g_CranePool[craneIdx].craneState = 10;
    }
    switch (g_CranePool[craneIdx].craneState)
    {
    case 1:
        if (GlobalObject_InterpolateAxisStep(
            g_CranePool[craneIdx].entityHandle,
            g_CranePool[craneIdx].targetGridY - (g_CranePool[craneIdx].orientation << 7),
            -(int16_t)g_CranePool[craneIdx].orientation,
            1) == 1)
            ++g_CranePool[craneIdx].craneState;
        v2 = g_CranePool[craneIdx].targetGridX << 16;
        v3 = (g_CranePool[craneIdx].targetGridY - (g_CranePool[craneIdx].orientation << 7)) << 16;
        v4 = Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId);
        worldX = v4->physics_state.worldX;
        if (v2 - 0x200000 <= worldX)
        {
            worldY = v4->physics_state.worldY;
            if (v3 - 0x200000 <= worldY && v2 + 0x200000 >= worldX && v3 + 0x200000 >= worldY)
                goto LABEL_64;
        }
        grabbedVehicleId = g_CranePool[craneIdx].grabbedVehicleId;
        /* Original compared against g_AnimatedBarrierPool because that symbol
         * immediately followed g_CranePool in the 1997 BSS (00739F38 / 0073A028). */
        for (c = 0; c < 4; ++c)
        {
            if (g_CranePool[c].grabbedVehicleId == grabbedVehicleId)
                g_CranePool[c].grabbedVehicleId = -1;
        }
        goto LABEL_63;
    case 2:
        v2 = g_CranePool[craneIdx].targetGridX << 16;
        v3 = (g_CranePool[craneIdx].targetGridY - (g_CranePool[craneIdx].orientation << 7)) << 16;
        v4 = Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId);
        worldX = v4->physics_state.worldX;
        if (v2 - 0x200000 > worldX
            || (worldY = v4->physics_state.worldY, v3 - 0x200000 > worldY)
            || v2 + 0x200000 < worldX
            || v3 + 0x200000 < worldY)
        {
            v19 = g_CranePool[craneIdx].grabbedVehicleId;
            for (c = 0; c < 4; ++c)
            {
                if (g_CranePool[c].grabbedVehicleId == v19)
                    g_CranePool[c].grabbedVehicleId = -1;
            }
        LABEL_63:
            g_CranePool[craneIdx].craneState = 7;
        }
        else if (Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId)->currentDriverEntityHandle == -1)
        {
            Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId)->hasCollision = 99;
            Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId)->doors_locked = 1;
            v14 = Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId);
            angle = v14->physics_state.angle;
            v16 = angle - 256;
            if ((int16_t)(angle - 256) < -7 || v16 > 7)
            {
                if ((int16_t)(v16 + (v16 < 0 ? 0x400 : 0)) <= 512)
                    v17 = angle - 8;
                else
                    v17 = angle + 8;
                v14->physics_state.angle = v17;
            }
            else
            {
                v14->physics_state.angle = 256;
            }
            v18 = v14->physics_state.angle & 0x3FF;
            v14->physics_state.angle = v18;
            v14->visualHeadingAngle = v18;
            v14->front_wheel_angle = v14->physics_state.angle;
            if (Vehicle_InterpolatePositionStep(
                g_CranePool[craneIdx].grabbedVehicleId,
                g_CranePool[craneIdx].targetGridX,
                g_CranePool[craneIdx].targetGridY - (g_CranePool[craneIdx].orientation << 7),
                g_CranePool[craneIdx].baseElevationZ + 2,
                1))
            {
                ++g_CranePool[craneIdx].craneState;
            }
        }
        goto LABEL_64;
    case 3:
        if (GlobalObject_InterpolateAxisStep(
            g_CranePool[craneIdx].entityHandle,
            g_CranePool[craneIdx].targetGridY,
            g_CranePool[craneIdx].orientation,
            1) == 1)
            ++g_CranePool[craneIdx].craneState;
        Vehicle_InterpolateAxisStep(
            g_CranePool[craneIdx].grabbedVehicleId,
            g_CranePool[craneIdx].targetGridY,
            g_CranePool[craneIdx].orientation,
            1);
        v14 = Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId);
        angle = v14->physics_state.angle;
        v16 = angle - 256;
        if ((int16_t)(angle - 256) < -7 || v16 > 7)
        {
            if ((int16_t)(v16 + (v16 < 0 ? 0x400 : 0)) <= 512)
                v17 = angle - 8;
            else
                v17 = angle + 8;
            v14->physics_state.angle = v17;
        }
        else
        {
            v14->physics_state.angle = 256;
        }
        v25 = v14->physics_state.angle & 0x3FF;
        v14->physics_state.angle = v25;
        v14->visualHeadingAngle = v25;
        v14->front_wheel_angle = v14->physics_state.angle;
        goto LABEL_64;
    case 4:
        if (Vehicle_InterpolateAxisStep(
            g_CranePool[craneIdx].grabbedVehicleId,
            g_CranePool[craneIdx].baseElevationZ + 62,
            1,
            2) == 1)
            ++g_CranePool[craneIdx].craneState;
        goto LABEL_64;
    case 5:
        if (GlobalObject_InterpolateAxisStep(
            g_CranePool[craneIdx].entityHandle,
            g_CranePool[craneIdx].targetGridY - (g_CranePool[craneIdx].orientation << 6),
            -(int16_t)g_CranePool[craneIdx].orientation,
            1) == 1)
            ++g_CranePool[craneIdx].craneState;
        goto LABEL_64;
    case 6:
        if (Vehicle_SnapToStagingGridMatrix(
            g_CranePool[craneIdx].grabbedVehicleId,
            5 - LOWORD(g_CranePool[craneIdx].storedVehicleCount),
            g_CranePool[craneIdx].orientation) == 1)
        {
            g_CranePool[craneIdx].storedVehicleIds[g_CranePool[craneIdx].storedVehicleCount] = g_CranePool[craneIdx].grabbedVehicleId;
            g_CranePool[craneIdx].grabbedVehicleId = -1;
            g_CranePool[craneIdx].craneState = 0;
            ++g_CranePool[craneIdx].storedVehicleCount;
        }
        if (g_CranePool[craneIdx].storedVehicleCount == 6)
            g_CranePool[craneIdx].craneState = 8;
        goto LABEL_64;
    case 7:
        if (GlobalObject_InterpolateAxisStep(
            g_CranePool[craneIdx].entityHandle,
            g_CranePool[craneIdx].targetGridY,
            g_CranePool[craneIdx].orientation,
            1) != 1)
            goto LABEL_64;
        g_CranePool[craneIdx].craneState = 0;
        v26 = g_CranePool[craneIdx].grabbedVehicleId;
        v27 = v26 == -1;
        if (v26 <= -1)
            goto LABEL_65;
        Vehicle_GetFromId(g_CranePool[craneIdx].grabbedVehicleId)->doors_locked = 0;
    LABEL_64:
        v26 = g_CranePool[craneIdx].grabbedVehicleId;
        v27 = v26 == -1;
    LABEL_65:
        if (!v27)
        {
            v32 = Vehicle_GetFromId(v26);
            Vehicle_CommitCachedPosition(v32);
        }
        return;
    case 8:
        if (!Level_IsGridPointWithinPlayerStreamingRadius(
            g_CranePool[craneIdx].targetGridX,
            g_CranePool[craneIdx].targetGridY))
        {
            for (i = 0; i < g_CranePool[craneIdx].storedVehicleCount; *v30 = -1)
            {
                v29 = i++;
                v30 = &g_CranePool[craneIdx].storedVehicleIds[v29];
                Vehicle_Teardown(*v30);
            }
            g_CranePool[craneIdx].storedVehicleCount = 0;
            g_CranePool[craneIdx].craneState = 0;
        }
        goto LABEL_64;
    case 0xA:
        LanguageTextString = GetLanguageTextString(aCraneScrewed);
        HUD_TriggerDispatchNotification(1u, LanguageTextString);
        goto LABEL_63;
    default:
        goto LABEL_64;
    }
}

//----- (0048B4D0) --------------------------------------------------------
int Crane_Declare(int gridX, int gridY, int elevationZ, int orientation)
{
    int16_t entityHandle;
    int32_t index;

    entityHandle = GlobalObject_SpawnAmbientEntity(gridX << 16, gridY << 16, (elevationZ << 16) - 1, 30, 0);
    index = g_CraneCount;
    g_CranePool[index].entityHandle = entityHandle;
    g_CranePool[index].targetGridX = gridX;
    g_CranePool[index].targetGridY = gridY;
    g_CranePool[index].baseElevationZ = elevationZ;
    g_CranePool[index].craneState = 0;
    g_CranePool[index].orientation = orientation;
    return g_CraneCount++;
}

//----- (0048B560) --------------------------------------------------------
LevelCrane* Crane_GetCrane(int nodeIdx)
{
    return &g_CranePool[nodeIdx];
}

//----- (0048B580) --------------------------------------------------------
bool Crane_IsVehicleTargetedOrStored(int32_t vehicleHandle)
{
    int32_t bayIdx;
    int32_t* grabbedVehicleId;
    /* Retail scans four cranes, stopping at the next pool. */
    for (grabbedVehicleId = &g_CranePool[0].grabbedVehicleId;
         grabbedVehicleId < &g_CranePool[4].grabbedVehicleId;
         grabbedVehicleId = (int32_t*)((uint8_t*)grabbedVehicleId + sizeof(LevelCrane)))
    {
        if (*grabbedVehicleId == vehicleHandle)
            return 1;
        for (bayIdx = 0; bayIdx < 6; ++bayIdx)
        {
            if (grabbedVehicleId[bayIdx + 2] == vehicleHandle)
                return 1;
        }
    }
    return 0;
}

//----- (0048B5C0) --------------------------------------------------------
void FX_SpawnDirectionalExplosionWrapped(int tileX, int tileY, int tileZ, uint32_t direction, int attackerId)
{
    FX_SpawnDirectionalExplosion(tileX, tileY, tileZ, direction, attackerId);
}

//----- (0048B5F0) --------------------------------------------------------
void Script_SpawnSingleExplosionWrapped(int tileX, int tileY, int tileZ, uint32_t direction, int attackerId)
{
    Script_SpawnSingleExplosion(tileX, tileY, tileZ, direction, attackerId);
}

//----- (0048B620) --------------------------------------------------------
void Script_SpawnDirectionalExplosionWrapped(int tileX, int tileY, int tileZ, uint32_t direction, int attackerId)
{
    Script_SpawnDirectionalExplosion(tileX, tileY, tileZ, direction, attackerId);
}

//----- (0048B650) --------------------------------------------------------
void Vehicle_Steering_CheckAlignmentSnap(VehicleEntityMaster* pVehicle)
{
    int32_t wheelAngle;
    int16_t steerRate;
    int32_t rate;
    int32_t margin;
    int32_t wrapLower;
    int16_t snapped;
    int16_t heading;
    int32_t delta;
    int32_t drift;

    wheelAngle = pVehicle->front_wheel_angle;
    steerRate = pVehicle->steering_correction_rate;
    rate = abs(steerRate);
    margin = 2 * rate;
    /* snap the wheel to the nearest axis when within the correction margin */
    if (512 - margin <= wheelAngle && margin + 512 >= wheelAngle)
        pVehicle->front_wheel_angle = 512;
    else if (256 - margin <= wheelAngle && margin + 256 >= wheelAngle)
        pVehicle->front_wheel_angle = 256;
    else if (768 - margin <= wheelAngle && margin + 768 >= wheelAngle)
        pVehicle->front_wheel_angle = 768;
    else
    {
        wrapLower = 1024 - margin;
        if (wrapLower <= wheelAngle || margin >= wheelAngle)
            pVehicle->front_wheel_angle = 0;
    }
    snapped = pVehicle->front_wheel_angle;
    if (!(uint8_t)snapped)
    {
        heading = pVehicle->physics_state.angle;
        delta = heading - snapped;
        drift = abs(delta);
        if (drift <= rate)
        {
            pVehicle->steering_correction_rate = 0;
            pVehicle->is_auto_aligning = 0;
        }
    }
}

//----- (0048B720) --------------------------------------------------------
void Vehicle_SetDoorsLocked(int32_t simIndex)
{
    Vehicle_GetFromId(simIndex)->doors_locked = 1;
}

//----- (0048B740) --------------------------------------------------------
void Vehicle_SetDoorsUnlocked(int32_t simIndex)
{
    Vehicle_GetFromId(simIndex)->doors_locked = 0;
}

//----- (0048B760) --------------------------------------------------------
int16_t Vehicle_SpawnAmbientOnTile(int tileX, int tileY, int tileZ, int16_t modelId, int heading, uint8_t paletteIndex)
{
    int16_t v6; // di

    v6 = Vehicle_SpawnForcedOnGround(
        (tileX << 22) + 0x200000,
        (tileY << 22) + 0x200000,
        (tileZ << 22) - 0x20000,
        modelId,
        0,
        heading,
        paletteIndex);
    if (v6 == -1)
        sys_FatalEngineError(ERR_CREATE_CAR_FAILED, 83, modelId);
    g_VehicleEntryPool[v6].entity_type = 0;
    return v6;
}

//----- (0048B7E0) --------------------------------------------------------
int16_t Vehicle_SpawnAmbientAtCoordinates(
    int32_t worldX,
    int32_t worldY,
    int tileZ,
    int16_t modelId,
    int heading,
    uint8_t paletteIndex)
{
    int16_t v6; // di

    v6 = Vehicle_SpawnForcedOnGround(worldX, worldY, (tileZ << 22) - 0x20000, modelId, 0, heading, paletteIndex);
    if (v6 == -1)
        sys_FatalEngineError(ERR_CREATE_CAR_FAILED, 83, modelId);
    g_VehicleEntryPool[v6].entity_type = 0;
    return v6;
}

//----- (0048B850) --------------------------------------------------------
int16_t Vehicle_SpawnSpecialOnTile(
    int tileX,
    int tileY,
    int tileZ,
    int16_t modelId,
    int32_t heading,
    int32_t paletteIndex)
{
    int16_t v6; // di

    v6 = Vehicle_SpawnSafeAtAbsoluteZ(
        (tileX << 22) + 0x200000,
        (tileY << 22) + 0x200000,
        (tileZ << 22) - 0x20000,
        modelId,
        1,
        heading,
        paletteIndex);
    if (v6 == -1)
        sys_FatalEngineError(ERR_CREATE_CAR_FAILED, 83, modelId);
    g_VehicleEntryPool[v6].entity_type = 0;
    return v6;
}

//----- (0048B8D0) --------------------------------------------------------
int16_t Ped_SpawnVehiclePassengerEntry(int tileX, int tileY, int tileZ, int16_t vehicleHandle)
{
    VehicleEntityMaster* pVehicle;
    PedEntityStruct* pPed;
    int16_t pedId;

    pVehicle = Vehicle_GetFromId(vehicleHandle);
    pedId = pVehicle->vehicle_id + 200;
    pPed = Pedestrian_GetFromId(pedId);
    pPed->likelyFactionId = 0;
    Pedestrian_SpawnFromVehicle(tileX << 16, tileY << 16, tileZ << 16, 0, 0, 1, pedId, pVehicle->vehicle_id);
    Pedestrian_SendToVehiclePassengerDoor(pPed, vehicleHandle);
    pPed->isImmuneToCulling = 1;
    pPed->likelyFactionId = 0;
    return pedId;
}

//----- (0048B950) --------------------------------------------------------
/* TU-state: no IDA result temp/goto label here and in Ped_IsPlayerDrivingVehicle (-4 symbols) cancels the +4 added for
   Ped_SpawnVehiclePassengerEntry before the later functions. */
int16_t Player_SpawnOnFootFromVehicle(
    int playerId,
    int tileX,
    int tileY,
    int elevationZ,
    int16_t vehicleHandle,
    int16_t facingAngle,
    uint8_t remapIndex)
{
    int16_t vehicle_id; // ax
    int16_t v8; // si
    PedEntityStruct* v9; // eax

    vehicle_id = Vehicle_GetFromId(vehicleHandle)->vehicle_id;
    v8 = vehicle_id + 200;
    Pedestrian_SpawnFromVehicle(
        (tileX << 22) + 0x200000,
        (tileY << 22) + 0x200000,
        (elevationZ << 22) - 0x10000,
        0,
        facingAngle,
        1,
        vehicle_id + 200,
        vehicle_id);
    Ped_ConfigureAsPlayer(v8);
    Player_SetLastVehicleParams(playerId, VINTERACTION_STATE_ON_FOOT, v8);
    Player_LinkPedestrian(playerId, v8);
    Ped_SetRemapAndPaletteWithFaction(v8, 0, remapIndex);
    v9 = Pedestrian_GetFromId(v8);
    v9->spriteRemap = 37;
    switch (playerId)
    {
    case 0:
        v9->persistenceTier = 8;
        break;
    case 1:
        v9->persistenceTier = 9;
        break;
    case 2:
        v9->persistenceTier = 10;
        break;
    case 3:
        v9->persistenceTier = 11;
        break;
    default:
        break;
    }
    return v8;
}

//----- (0048BA40) --------------------------------------------------------
void Ped_SetRemapAndPalette(int32_t pedId, uint16_t palette)
{
    Ped_SetRemapAndPaletteWithFaction(pedId, 0, palette);
}

//----- (0048BA60) --------------------------------------------------------
void Vehicle_SpecialAssignAndLayerDriver(int16_t vehicleId)
{
    VehicleEntityMaster* v1; // edi
    PedEntityStruct* v2; // ebx

    v1 = Vehicle_GetFromId(vehicleId);
    v2 = Pedestrian_GetFromId(v1->vehicle_id + 200);
    Vehicle_SetEntityClassZero(v1->vehicle_id);
    v1->currentDriverEntityHandle = v1->vehicle_id + 200;
    v1->hasCollision = 1;
    v1->scriptSpawned = 1;
    v2->healthPercent = 100;
    v2->likelyFactionId = 0;
    v2->persistenceTier = 0;
    v2->equipped_weapon_type = 0;
    v2->spriteRemap = 25;
    v2->ai_role = PED_AI_ROLE_DRIVER;
    v2->driverActionMode = ACTION_MODE_NORMAL;
    v2->combatState = COMBAT_STATE_NONE;
    v1->is_engine_burning = 1;
    if (v1->car_vtype == V_MOTORCYCLE || (int16_t)Vehicle_GetIsConvertible(vehicleId) == 1)
    {
        v1->status = VEHICLE_STATUS_INITIALIZED;
        Driver_SpawnForVehicle(v1);
    }
}

//----- (0048BB10) --------------------------------------------------------
void Vehicle_SetAutomatedParkingMode(int16_t simIndex)
{
    Vehicle_GetFromId(simIndex)->hasCollision = 99;
}

//----- (0048BB30) --------------------------------------------------------
void Vehicle_EnableCollision(int16_t simIndex)
{
    Vehicle_GetFromId(simIndex)->hasCollision = 1;
}

//----- (0048BB50) --------------------------------------------------------
void Vehicle_ConfigureScriptDriver(int16_t simIndex)
{
    VehicleEntityMaster* v1; // eax

    v1 = Vehicle_GetFromId(simIndex);
    v1->driverAIClass = VEHICLE_CONTROL_DIRECT;
    v1->hasCollision = 1;
    v1->scriptSpawned = 1;
}

//----- (0048BB80) --------------------------------------------------------
void Player_InitializeVehicleOccupant(int16_t vehicleHandle, char playerIndex)
{
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;
    int32_t worldY;

    vehicle = Vehicle_GetFromId(vehicleHandle);
    vehicle->driverAIClass = VEHICLE_CONTROL_PARKED;
    vehicle->currentDriverEntityHandle = vehicle->vehicle_id + 200;
    vehicle->scriptSpawned = 1;
    vehicle->hasCollision = 1;
    Ped_ConfigureAsPlayer(vehicle->currentDriverEntityHandle);
    Player_SetLastVehicleParams(playerIndex, VINTERACTION_STATE_ON_FOOT, vehicle->currentDriverEntityHandle);
    Player_LinkPedestrian(playerIndex, vehicle->currentDriverEntityHandle);
    ped = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
    switch (playerIndex)
    {
    case 0:
        ped->persistenceTier = 8;
        break;
    case 1:
        ped->persistenceTier = 9;
        break;
    case 2:
        ped->persistenceTier = 10;
        break;
    case 3:
        ped->persistenceTier = 11;
        break;
    default:
        break;
    }
    worldY = g_SineTable[((vehicle->physics_state.angle + 256) & 0x3FF) + 256] * (vehicle->door_rpy + 6) + g_SineTable[(vehicle->physics_state.angle & 0x3FF) + 256] * vehicle->door_rpx + vehicle->physics_state.worldY;
    ped->physics.worldX = g_SineTable[(vehicle->physics_state.angle + 256) & 0x3FF] * (vehicle->door_rpy + 6) + g_SineTable[vehicle->physics_state.angle & 0x3FF] * vehicle->door_rpx + vehicle->physics_state.worldX;
    ped->physics.worldY = worldY;
    ped->renderOffsetY = 0;
    ped->renderOffsetX = 6;
    if (Vehicle_GetIsConvertible(vehicleHandle) == 1)
    {
        ped->attachmentType = 1;
        ped->parentVehicleId = vehicleHandle;
        ped->activeState = PED_STATE_CONVERTIBLE_SEATED;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_PED,
            ped->entity_id,
            ped,
            &ped->physics,
            ped->physics.worldX,
            ped->physics.worldY);
    }
    Player_FinalizeVehicleEntryHandshake(ped->entity_id, ped->targetVehicleHandle);
    if (!vehicle->is_sleeping_flag)
        Vehicle_UpdatePhysicsTransform(vehicle->vehicle_id);
}

//----- (0048BD30) --------------------------------------------------------
void Vehicle_AssignPlayerDriver(int16_t vehicleHandle, uint8_t playerId)
{
    VehicleEntityMaster* v2; // esi

    v2 = Vehicle_GetFromId(vehicleHandle);
    v2->driverAIClass = VEHICLE_CONTROL_PARKED;
    v2->currentDriverEntityHandle = Player_GetPedHandle((char)playerId);
    v2->scriptSpawned = 1;
    v2->hasCollision = 1;
    if (!v2->is_sleeping_flag)
        Vehicle_UpdatePhysicsTransform(v2->vehicle_id);
}

//----- (0048BD90) --------------------------------------------------------
uint32_t Crane_IsVehicleInDropZone(int16_t vehicleHandle, int32_t sectorX, int32_t sectorY, int32_t sectorZ)
{
    TrackingTargetContext* TrackingFromVehicle; // eax

    TrackingFromVehicle = Vehicle_GetTrackingFromVehicle(vehicleHandle);
    return TrackingFromVehicle->world_pos_x >> 22 == sectorX
        && TrackingFromVehicle->world_pos_y >> 22 == sectorY
        && TrackingFromVehicle->world_pos_z_delta >> 22 == sectorZ;
}

//----- (0048BDD0) --------------------------------------------------------
int32_t Ped_CheckTileProximity(
    int16_t pedHandle,
    int32_t targetSectorX,
    int32_t targetSectorY,
    int32_t targetSectorZ,
    int32_t toleranceRadius)
{
    TrackingTargetContext* TrackingFromPed; // eax
    int v6; // edi
    int v7; // edx
    bool result; // eax

    TrackingFromPed = Ped_GetTrackingFromPed(pedHandle);
    v6 = TrackingFromPed->world_pos_x >> 22;
    result = 0;
    if (targetSectorX - toleranceRadius <= v6)
    {
        v7 = TrackingFromPed->world_pos_y >> 22;
        if (targetSectorY - toleranceRadius <= v7
            && toleranceRadius + targetSectorX >= v6
            && toleranceRadius + targetSectorY >= v7
            && TrackingFromPed->world_pos_z_delta >> 22 == targetSectorZ)
        {
            return 1;
        }
    }
    return result;
}

//----- (0048BE40) --------------------------------------------------------
int Vehicle_IsDestroyed(int16_t vehicleId)
{
    return Vehicle_GetFromId(vehicleId)->damagePercent >= 100;
}

//----- (0048BE60) --------------------------------------------------------
int16_t Vehicle_GetDamagePercentage(int16_t simIndex)
{
    return Vehicle_GetFromId(simIndex)->damagePercent;
}

//----- (0048BE80) --------------------------------------------------------
void Vehicle_SyncPoolToRegistry(int32_t scriptObjectCount)
{
    int16_t allocatedCount;
    int16_t NextAvailableId; // si
    int32_t i; // edi

    NextAvailableId = Vehicle_GetNextAvailableId();
    Traffic_BatchAllocateEntities(scriptObjectCount);
    allocatedCount = Vehicle_GetNextAvailableId();
    i = allocatedCount + NextAvailableId;
    for (; NextAvailableId < i; ++NextAvailableId)
    {
        Vehicle_GetFromId(NextAvailableId)->currentDriverEntityHandle = NextAvailableId + 200;
        Pedestrian_GetFromId(NextAvailableId + 200)->targetVehicleHandle = NextAvailableId;
    }
}

//----- (0048BEE0) --------------------------------------------------------
void Level_StartGameplaySystems()
{
    bool v0; // al
    uint8_t out_winConditionType; // [esp+3h] [ebp-5h] BYREF
    int32_t out_targetLimitValue; // [esp+4h] [ebp-4h] BYREF

    if (g_LevelPursuitEngineEnabled)
    {
        if (g_DebugOptionTogglePolice)
        {
            PlayerSettings_GetSessionWinConditions(&out_winConditionType, &out_targetLimitValue);
            if (g_Cheat_NoPoliceActive || g_GamePlayerCount > 1)
                v0 = 1;
            else
                v0 = 0;
            g_ForceMuteDispatchAudioOverride = v0;
            if (!v0)
                Level_InitializePolicePatrols();
            Radio_InitializePlayerVoiceState();
            Traffic_InitializePlayerTrackers();
        }
    }
}

//----- (0048BF40) --------------------------------------------------------
int32_t Vehicle_GetCurrentDriverPedHandle(int16_t vehicleId)
{
    return Vehicle_GetFromId(vehicleId)->currentDriverEntityHandle;
}

//----- (0048BF60) --------------------------------------------------------
char Vehicle_TriggerOccupantExit(int16_t vehicleId)
{
    if (Vehicle_GetFromId(vehicleId)->currentDriverEntityHandle == -1)
        return -1;
    else
        return Vehicle_ProcessOccupantExit(vehicleId);
}

//----- (0048BF90) --------------------------------------------------------
int16_t Ped_IsPlayerDrivingVehicle(int32_t pedHandle, int32_t vehicleHandle)
{
    int16_t v2; // si
    PedEntityStruct* v4; // eax

    v2 = 0;
    if (vehicleHandle < 0)
        return 0;
    if (Vehicle_GetFromId(vehicleHandle)->currentDriverEntityHandle == pedHandle)
    {
        v4 = Pedestrian_GetFromId(pedHandle);
        if ((v4->ai_role == PED_AI_ROLE_DRIVER || v4->ai_role == (PED_AI_ROLE_PASSENGER))
            && v4->healthPercent > 0)
        {
            if (!v4->activeState || v4->activeState >= 127)
                v2 = 1;
        }
    }
    return v2;
}

static __inline void Vehicle_RecalculateInterpolatedAxles(VehicleEntityMaster* v7, RenderState* p_physics_state)
{
    v7->front_axle_pos_x = p_physics_state->worldX
        - (v7->wheelbase_total_length >> 1) * g_SineTable[v7->physics_state.angle];
    v7->front_axle_pos_y = v7->physics_state.worldY
        - (v7->wheelbase_total_length >> 1) * g_SineTable[v7->physics_state.angle + 256];
    v7->rear_axle_pos_x = p_physics_state->worldX
        + (v7->wheelbase_total_length >> 1) * g_SineTable[v7->physics_state.angle];
    v7->rear_axle_pos_y = v7->physics_state.worldY
        + (v7->wheelbase_total_length >> 1) * g_SineTable[v7->physics_state.angle + 256];
}

//----- (0048BFF0) --------------------------------------------------------
uint16_t Vehicle_InterpolateAxisStep(int16_t simIndex, int32_t a2, int16_t a3, int16_t a4)
{
    uint16_t v4; // di
    VehicleEntityMaster* v5; // eax
    RenderState* p_physics_state; // ebx
    VehicleEntityMaster* v7; // esi
    int32_t v8; // eax
    int32_t v9; // eax
    int32_t v10; // eax

    v4 = 0;
    v5 = Vehicle_GetFromId(simIndex);
    p_physics_state = &v5->physics_state;
    v7 = v5;
    Collision_UnregisterObjectFromGrid(v7, p_physics_state);
    switch (a4)
    {
    case 0:
        v8 = v7->cached_last_pos_x + (a3 << 16);
        v7->cached_last_pos_x = v8;
        if (v8 >> 16 == a2)
            v4 = 1;
        break;
    case 1:
        v9 = v7->cached_last_pos_y + (a3 << 16);
        v7->cached_last_pos_y = v9;
        if (v9 >> 16 == a2)
            v4 = 1;
        break;
    case 2:
        v10 = v7->cached_last_pos_z + (a3 << 16);
        v7->cached_last_pos_z = v10;
        if (v10 >> 16 == a2)
            v4 = 1;
        break;
    }
    Vehicle_CommitCachedPosition(v7);
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_VEHICLE,
        v7->vehicle_id,
        v7,
        p_physics_state,
        p_physics_state->worldX,
        v7->physics_state.worldY);
    Vehicle_RecalculateInterpolatedAxles(v7, p_physics_state);
    return v4;
}

//----- (0048C160) --------------------------------------------------------
int16_t Vehicle_InterpolatePositionStep(int16_t vehicleId, int32_t targetX, int32_t targetY, int32_t targetZ, int16_t stepDelta)
{
    int16_t arrived;
    VehicleEntityMaster* vehicle;
    RenderState* position;
    VehicleEntityMaster* entity;

    arrived = 0;
    vehicle = Vehicle_GetFromId(vehicleId);
    position = &vehicle->physics_state;
    entity = vehicle;
    Collision_UnregisterObjectFromGrid(vehicle, &vehicle->physics_state);
    if (targetX > position->worldX >> 16)
    {
        entity->cached_last_pos_x += stepDelta << 16;
    }
    else if (targetX < position->worldX >> 16)
    {
        entity->cached_last_pos_x -= stepDelta << 16;
    }
    else
    {
        arrived = 1;
    }
    if (entity->physics_state.worldY >> 16 < targetY)
    {
        entity->cached_last_pos_y += stepDelta << 16;
    }
    else if (entity->physics_state.worldY >> 16 > targetY)
    {
        entity->cached_last_pos_y -= stepDelta << 16;
    }
    else
    {
        ++arrived;
    }
    if (entity->physics_state.worldZ >> 16 < targetZ)
    {
        /* Retail 0048C22F..0048C243 adds, then overwrites cached Z. */
        entity->cached_last_pos_z += stepDelta << 16;
        entity->cached_last_pos_z = entity->physics_state.worldZ;
    }
    else if (entity->physics_state.worldZ >> 16 > targetZ)
    {
        entity->physics_state.worldZ -= stepDelta << 16;
        entity->cached_last_pos_z = entity->physics_state.worldZ;
    }
    else
    {
        ++arrived;
    }
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_VEHICLE,
        entity->vehicle_id,
        entity,
        position,
        position->worldX,
        entity->physics_state.worldY);
    Vehicle_RecalculateInterpolatedAxles(entity, position);
    return arrived == 3;
}

//----- (0048C330) --------------------------------------------------------
int16_t Ped_ValidateVehicleRequirement(int32_t pedHandle, int32_t requirementType)
{
    PedEntityStruct* ped;
    int16_t targetVehicleHandle;

    if (requirementType == -1)
        return 1;
    ped = Pedestrian_GetFromId(pedHandle);
    if (!requirementType)
    {
        targetVehicleHandle = ped->targetVehicleHandle;
        if (targetVehicleHandle >= 0 && targetVehicleHandle <= 500
            && Vehicle_GetFromId(targetVehicleHandle)->currentDriverEntityHandle == pedHandle)
        {
            return 1;
        }
    }
    if (requirementType == 1 && ped->targetVehicleHandle == 1000)
        return 1;
    if (requirementType == 2 &&
        (ped->activeState == PED_STATE_INACTIVE ||
            ped->ai_role == PED_AI_ROLE_DRIVER ||
            ped->ai_role == PED_AI_ROLE_PASSENGER))
        return 2;
    return 0;
}

//----- (0048C3C0) --------------------------------------------------------
int16_t Traffic_ScriptSpawnAmbientVehicle(int worldX, int worldY, int worldZ)
{
    return Traffic_ScriptSpawnAmbientVehicleOnRoad(worldX, worldY, worldZ);
}

//----- (0048C3E0) --------------------------------------------------------
void Vehicle_AssignAIProfile(int16_t vehiclePoolIdx, int16_t targetNodeId, uint8_t priorityClass)
{
    AI_RegisterActorTracker(vehiclePoolIdx, targetNodeId, priorityClass);
}

//----- (0048C400) --------------------------------------------------------
int Vehicle_GetBaseExportValue(int16_t vehicleHandle, int16_t craneTypeIdx)
{
    return 1000
        * g_pCarInfoTableTrack[g_ModelToCarInfoLookup[Vehicle_GetFromId(vehicleHandle)->model_id]]->value[craneTypeIdx];
}

//----- (0048C450) --------------------------------------------------------
void Vehicle_SetDamageFull(int16_t vehicleId)
{
    VehicleEntityMaster* v1; // eax

    v1 = Vehicle_GetFromId(vehicleId);
    v1->damagePercent = 100;
    if (v1->model_id == 47)
        v1->currentVelocitySigned = 0;
}

//----- (0048C480) --------------------------------------------------------
void Vehicle_ConfigureAsEscortTarget(int16_t simIndex)
{
    VehicleEntityMaster* v1; // eax

    v1 = Vehicle_GetFromId(simIndex);
    v1->bIsMissionCritical = 1;
    v1->trafficPacifierSpeedLimit = -5;
    v1->max_speed = 25;
}

//----- (0048C4B0) --------------------------------------------------------
void Vehicle_InitializeSpawnHealth(int16_t vehiclePoolIdx, int spawnAIPhase)
{
    VehicleEntityMaster* v2; // eax

    v2 = Vehicle_GetFromId(vehiclePoolIdx);
    v2->spawnAIPhase = spawnAIPhase;
    if (spawnAIPhase)
        v2->damagePercent = 0;
    v2->bombDetonationTimer = 125;
}

//----- (0048C4E0) --------------------------------------------------------
void Vehicle_ConfigureAsEscortedTarget(int16_t simIndex)
{
    VehicleEntityMaster* v1; // eax

    v1 = Vehicle_GetFromId(simIndex);
    v1->bIsMissionCritical = 2;
    v1->trafficPacifierSpeedLimit = -5;
    v1->max_speed = 25;
}

//----- (0048C510) --------------------------------------------------------
int32_t Vehicle_GetCardinalDirection(int32_t vehicleHandle)
{
    int16_t angle; // ax

    angle = Vehicle_GetFromId(vehicleHandle)->physics_state.angle;
    if (angle >= 896 || angle < 128)
        return 2;
    if (angle >= 640 && angle < 896)
        return 4;
    if (angle < 384 || angle >= 640)
        return 8;
    return 1;
}

//----- (0048C560) --------------------------------------------------------
void Vehicle_SetIsBurningZero(int16_t simIndex)
{
    Vehicle_GetFromId(simIndex)->is_engine_burning = 0;
}

//----- (0048C580) --------------------------------------------------------
int16_t Vehicle_SnapToStagingGridMatrix(int16_t vehicleEntityId, int16_t manifestSlotIdx, int16_t gridSpacingScale)
{
    VehicleEntityMaster* vehicle;
    int32_t worldX;
    int32_t worldY;
    int16_t moved;

    moved = 0;
    vehicle = Vehicle_GetFromId(vehicleEntityId);
    if (!Vehicle_IsWithinAnyPlayerView(vehicle))
    {
        worldX = ((manifestSlotIdx % 3) << 22) + (vehicle->physics_state.worldX & 0xFFC00000) + 0x200000;
        worldY = ((gridSpacingScale * (manifestSlotIdx / 3)) << 22) + (vehicle->physics_state.worldY & 0xFFC00000) + 0x200000;
        Collision_UnregisterObjectFromGrid(vehicle, &vehicle->physics_state);
        vehicle->cached_last_pos_x = worldX;
        vehicle->cached_last_pos_y = worldY;
        Collision_BuildBoundingMatrix(
            vehicle->cached_last_pos_x,
            worldY,
            vehicle->cached_last_pos_z,
            vehicle->chassis_half_width,
            vehicle->chassis_half_length,
            vehicle->visualHeadingAngle,
            vehicle->collision_filter_flags,
            &vehicle->collision_snapshot);
        vehicle->front_axle_pos_x = worldX - g_SineTable[vehicle->physics_state.angle] * (int16_t)(vehicle->wheelbase_total_length >> 1);
        vehicle->front_axle_pos_y = worldY - g_SineTable[vehicle->physics_state.angle + 256] * (int16_t)(vehicle->wheelbase_total_length >> 1);
        vehicle->rear_axle_pos_x = worldX + g_SineTable[vehicle->physics_state.angle] * (int16_t)(vehicle->wheelbase_total_length >> 1);
        vehicle->rear_axle_pos_y = worldY + g_SineTable[vehicle->physics_state.angle + 256] * (int16_t)(vehicle->wheelbase_total_length >> 1);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_VEHICLE,
            vehicle->vehicle_id,
            vehicle,
            &vehicle->physics_state,
            worldX,
            worldY);
        Vehicle_CommitCachedPosition(vehicle);
        moved = 1;
    }
    return moved;
}

//----- (0048C710) --------------------------------------------------------
uint8_t Player_ShouldVehicleWreckKillDriver(int32_t playerId)
{
    int16_t LastVehiclePoolIndex; // ax
    VehicleEntityMaster* v2; // edi
    int16_t PedHandle; // ax
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax
    AiRole ai_role; // eax

    if (!Player_GetLastVehicleInteractionState(playerId))
    {
        LastVehiclePoolIndex = Player_GetLastVehiclePoolIndex(playerId);
        v2 = Vehicle_GetFromId(LastVehiclePoolIndex);
        PedHandle = Player_GetPedHandle(playerId);
        v4 = Pedestrian_GetFromId(PedHandle);
        if (!v4->healthPercent)
        {
            targetVehicleHandle = v4->targetVehicleHandle;
            if (targetVehicleHandle > -1)
            {
                v6 = Vehicle_GetFromId(targetVehicleHandle);
                if (v6->damagePercent >= 100 && v6->model_id != 47)
                    return 1;
            }
        }
        if (((ai_role = v4->ai_role, ai_role == PED_AI_ROLE_DRIVER) || ai_role == (PED_AI_ROLE_PASSENGER))
            && v2->model_id == 47)
        {
            return 0;
        }
    }
    return 1;
}

//----- (0048C7A0) --------------------------------------------------------
uint8_t Traffic_ManagerTryDespawnVehicle(int32_t vehicleId)
{
    VehicleEntityMaster* pVehicle;

    pVehicle = Vehicle_GetFromId(vehicleId);
    if (!Vehicle_HasNoAttachedChildren(pVehicle)
        && pVehicle->entity_type == 1
        && pVehicle->scriptObjectType < 0
        && pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT)
    {
        if (pVehicle->model_id != 4
            && pVehicle->model_id != 5
            && pVehicle->model_id != 16
            && pVehicle->model_id != 15
            && pVehicle->model_id != 32
            && pVehicle->model_id != 42
            && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id)
            && !Vehicle_IsInAnyPlayerViewInline(pVehicle->vehicle_id))
        {
            if (pVehicle->car_vtype == V_MOTORCYCLE || Vehicle_GetIsConvertible(pVehicle->vehicle_id) == 1)
            {
                if (pVehicle->currentDriverEntityHandle > -1)
                {
                    Ped_DeactivatePoolEntry(pVehicle->currentDriverEntityHandle);
                    pVehicle->currentDriverEntityHandle = -1;
                }
            }
            Vehicle_Teardown(pVehicle->vehicle_id);
            return 1;
        }
    }
    return 0;
}

//----- (0048C920) --------------------------------------------------------
bool Vehicle_TryDespawnOffScreen(int32_t vehicleId)
{
    VehicleEntityMaster* pVehicle;

    pVehicle = Vehicle_GetFromId(vehicleId);
    if (pVehicle->entity_type == 1
        && pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT)
    {
        if (pVehicle->model_id != 4
            && pVehicle->model_id != 5
            && pVehicle->model_id != 16
            && pVehicle->model_id != 15
            && pVehicle->model_id != 32
            && pVehicle->model_id != 42
            && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id)
            && pVehicle->is_law_enforcement_lockable != 1
            && !Vehicle_IsInAnyPlayerViewInline(pVehicle->vehicle_id))
        {
            if (pVehicle->scriptObjectType > -1)
            {
                ScriptObject_DeregisterObjectType(pVehicle->scriptObjectType);
                pVehicle->scriptObjectType = -1;
            }
            if (pVehicle->car_vtype == V_MOTORCYCLE || Vehicle_GetIsConvertible(pVehicle->vehicle_id) == 1)
            {
                if (pVehicle->currentDriverEntityHandle > -1)
                {
                    Ped_DeactivatePoolEntry(pVehicle->currentDriverEntityHandle);
                    pVehicle->currentDriverEntityHandle = -1;
                }
            }
            Vehicle_Teardown(pVehicle->vehicle_id);
            return 1;
        }
    }
    return 0;
}

//----- (0048CAB0) --------------------------------------------------------
bool VehicleModel_IsExemptFromDespawn(int modelId)
{
    return modelId == 4 || modelId == 5 || modelId == 16 || modelId == 15 || modelId == 32 || modelId == 42;
}

//----- (0048CAE0) --------------------------------------------------------
bool SpatialGrid_BroadcastAlertToNeighbors(
    int32_t tileX,
    int32_t tileY,
    uint32_t selfVehicleId,
    uint8_t strictTileLineOnly,
    int32_t behaviorMode)
{
    bool result;
    SpatialGridLinkNode* node;
    struct VehicleEntityMaster* vehicle;

    result = 1;
    for (node = SpatialGrid_Query3x3Neighborhood(tileX << 16, tileY << 16, selfVehicleId); node; node = node->pNextNode)
    {
        vehicle = node->pEntityStruct.pVehicle;
        if (vehicle->vehicle_id == selfVehicleId
            || (behaviorMode != 1 || Player_IsVehiclePlayerControlled(selfVehicleId)) && behaviorMode)
        {
            continue;
        }
        if (strictTileLineOnly == 1)
        {
            if ((vehicle->physics_state.worldX & ~0x3F0000) >> 16 != (tileX & ~63)
                || (vehicle->physics_state.worldY & ~0x3F0000) >> 16 != (tileY & ~63))
            {
                continue;
            }
            if (!result)
                Vehicle_TryDespawnOffScreen(vehicle->vehicle_id);
            else
                result = Vehicle_TryDespawnOffScreen(vehicle->vehicle_id);
        }
        else
        {
            if (!result)
                Vehicle_TryDespawnOffScreen(vehicle->vehicle_id);
            else
                result = Vehicle_TryDespawnOffScreen(vehicle->vehicle_id);
        }
    }
    SetSpatialQueryMutexLockZero();
    return result;
}

//----- (0048CBC0) --------------------------------------------------------
uint8_t SpatialGrid_BroadcastAlertArea(int32_t centerCamGridX, int32_t centerCamGridY,
    int32_t tileZ, int32_t tileRadius, int32_t vehicleId, int32_t behaviorMode)
{
    bool result;
    int32_t x;
    int32_t y;

    result = true;
    for (x = centerCamGridX - (tileRadius << 6); x <= centerCamGridX + (tileRadius << 6); x += 64)
    {
        for (y = centerCamGridY - (tileRadius << 6); y < centerCamGridY + (tileRadius << 6); y += 64)
        {
            /* Retail repeats the center query for each loop position. */
            if (!SpatialGrid_BroadcastAlertToNeighbors(centerCamGridX, centerCamGridY, vehicleId, 0, behaviorMode)
                && result == true)
                result = false;
        }
    }
    return result;
}

//----- (0048CC60) --------------------------------------------------------
uint8_t Map_EvictSurroundingEntitiesForVehicle(
    int32_t tileX,
    int32_t tileY,
    int32_t tileLayerZ,
    int32_t spawnerEntityHandle,
    int32_t vehicleModelId,
    int16_t headingAngle)
{
    VehicleEntityMaster* pSpawner;
    VehicleEntityMaster* pVehicle;
    SpatialGridLinkNode* node;
    int32_t worldZ;
    int32_t offsetX;
    int32_t offsetY;

    if (spawnerEntityHandle != -1)
    {
        pSpawner = Vehicle_GetFromId(spawnerEntityHandle);
        for (node = SpatialGrid_QueryProximityArea_ForVehicle(pSpawner, pSpawner->physics_state.worldX,
                 pSpawner->physics_state.worldY, 6, spawnerEntityHandle);
            node;
            node = node->pNextNode)
        {
            if (spawnerEntityHandle != node->pEntityStruct.pVehicle->vehicle_id)
                Vehicle_TryDespawnOffScreen(node->pEntityStruct.pVehicle->vehicle_id);
        }
        SetSpatialQueryMutexLockZero();
    }

    worldZ = (tileLayerZ - 1) << 16;
    for (node = Collision_QuerySpatialGridNeighbors(tileX << 16, tileY << 16, worldZ, SPATIAL_TYPE_VEHICLE, spawnerEntityHandle);
        node;
        node = node->pNextNode)
    {
        pVehicle = node->pEntityStruct.pVehicle;
        if (pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT
            && pVehicle->model_id != 4
            && pVehicle->model_id != 5
            && pVehicle->model_id != 16
            && pVehicle->model_id != 15
            && pVehicle->model_id != 32
            && pVehicle->model_id != 42
            && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id)
            && pVehicle->is_law_enforcement_lockable != 1)
        {
            Vehicle_Teardown(pVehicle->vehicle_id);
        }
    }
    SetSpatialQueryMutexLockZero();

    if (vehicleModelId > -1 && g_pCarInfoTableTrack[g_ModelToCarInfoLookup[vehicleModelId]]->height > 64)
    {
        switch (headingAngle)
        {
        default:
            offsetX = 0;
            offsetY = 0;
            break;
        case 0:
        case 512:
            offsetX = 0;
            offsetY = -64;
            break;
        case 256:
        case 768:
            offsetX = -64;
            offsetY = 0;
            break;
        }

        for (node = Collision_QuerySpatialGridNeighbors((tileX + offsetX) << 16, (tileY + offsetY) << 16, worldZ,
                 SPATIAL_TYPE_VEHICLE, spawnerEntityHandle);
            node;
            node = node->pNextNode)
        {
            pVehicle = node->pEntityStruct.pVehicle;
            if (pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT
                && pVehicle->model_id != 4
                && pVehicle->model_id != 5
                && pVehicle->model_id != 16
                && pVehicle->model_id != 15
                && pVehicle->model_id != 32
                && pVehicle->model_id != 42
                && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id)
                && pVehicle->is_law_enforcement_lockable != 1)
            {
                Vehicle_Teardown(pVehicle->vehicle_id);
            }
        }
        SetSpatialQueryMutexLockZero();

        for (node = Collision_QuerySpatialGridNeighbors((tileX - offsetX) << 16, (tileY - offsetY) << 16, worldZ,
                 SPATIAL_TYPE_VEHICLE, spawnerEntityHandle);
            node;
            node = node->pNextNode)
        {
            pVehicle = node->pEntityStruct.pVehicle;
            if (pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT
                && pVehicle->model_id != 4
                && pVehicle->model_id != 5
                && pVehicle->model_id != 16
                && pVehicle->model_id != 15
                && pVehicle->model_id != 32
                && pVehicle->model_id != 42
                && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id)
                && pVehicle->is_law_enforcement_lockable != 1)
            {
                Vehicle_Teardown(pVehicle->vehicle_id);
            }
        }
        SetSpatialQueryMutexLockZero();
    }
    return 0;
}

//----- (0048CF00) --------------------------------------------------------
void GlobalObject_DestroyByTileLocation(int32_t tileX, int32_t tileY, int32_t tileZ, int32_t param_4)
{
    SpatialGridLinkNode* i; // ebp
    GlobalObjectEntry* pGlobalObj; // ecx

    for (i = Collision_QuerySpatialGridNeighbors(tileX << 16, tileY << 16, (tileZ << 16) - 1, SPATIAL_TYPE_OBJECT, param_4);
        i;
        i = i->pNextNode)
    {
        pGlobalObj = i->pEntityStruct.pGlobalObj;
        if ((pGlobalObj->physics.worldX & ~0x3F0000) >> 16 == (tileX & ~63)
            && (pGlobalObj->physics.worldY & ~0x3F0000) >> 16 == (tileY & ~63)
            && (pGlobalObj->physics.worldZ & ~0x3F0000) >> 16 == (tileZ & ~63))
        {
            GlobalObject_DestroyInstance(pGlobalObj->entityId);
        }
    }
    SetSpatialQueryMutexLockZero();
}

//----- (0048CFA0) --------------------------------------------------------
bool Map_IsInteractiveObjectPresent(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    if (!Map_FindInteractiveObjectAtTile(worldX, worldY, -1))
    {
        SetSpatialQueryMutexLockZero();
        return 0;
    }
    SetSpatialQueryMutexLockZero();
    return 1;
}

//----- (0048CFD0) --------------------------------------------------------
uint8_t Map_EvictObjectsOnTile(
    int32_t tileX,
    int32_t tileY,
    int32_t tileLayerZ,
    int32_t spawnerEntityHandle,
    int32_t vehicleModelId,
    int16_t headingAngle)
{
    SpatialGridLinkNode* node;
    GlobalObjectEntry* pGlobalObj;
    PedEntityStruct* pPed;

    for (node = Collision_QuerySpatialGridNeighbors(tileX << 16, tileY << 16, (tileLayerZ << 16) - 1,
             SPATIAL_TYPE_OBJECT, spawnerEntityHandle);
        node;
        node = node->pNextNode)
    {
        pGlobalObj = node->pEntityStruct.pGlobalObj;
        if ((pGlobalObj->physics.worldX & ~0x3F0000) >> 16 == (tileX & ~63)
            && (pGlobalObj->physics.worldY & ~0x3F0000) >> 16 == (tileY & ~63)
            && (pGlobalObj->physics.worldZ & ~0x3F0000) >> 16 == (tileLayerZ & ~63))
        {
            GlobalObject_DestroyInstance(pGlobalObj->entityId);
        }
    }
    SetSpatialQueryMutexLockZero();
    for (node = Collision_QuerySpatialGridNeighbors(tileX << 16, tileY << 16, (tileLayerZ << 16) - 1,
             SPATIAL_TYPE_PED, spawnerEntityHandle);
        node;
        node = node->pNextNode)
    {
        pPed = node->pEntityStruct.pMasterEntity;
        if (pPed->spriteRemap == 25
            && (pPed->physics.worldX & ~0x3F0000) >> 16 == (tileX & ~63)
            && (pPed->physics.worldY & ~0x3F0000) >> 16 == (tileY & ~63)
            && (pPed->physics.worldZ & ~0x3F0000) >> 16 == (tileLayerZ & ~63))
        {
            Ped_DeactivatePoolEntry(pPed->entity_id);
        }
    }
    SetSpatialQueryMutexLockZero();
    return Map_EvictSurroundingEntitiesForVehicle(tileX, tileY, tileLayerZ, spawnerEntityHandle, vehicleModelId, headingAngle);
}

//----- (0048D130) --------------------------------------------------------
uint8_t SpatialGrid_PurgeLinearCorridor(
    int32_t startCamGridX,
    int32_t startCamGridY,
    int32_t tileGridZ,
    int32_t vehicleId,
    int32_t sweepTileLength,
    int32_t vectorStepX,
    int32_t vectorStepY)
{
    SpatialGridLinkNode* node;
    PedEntityStruct* pPed;
    VehicleEntityMaster* pVehicle;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    int32_t i;

    if (vehicleId == 126)
        vehicleId = 126;
    worldZ = (tileGridZ << 16) - 1;
    worldY = startCamGridY << 16;
    worldX = startCamGridX << 16;
    for (node = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_OBJECT, vehicleId);
        node;
        node = node->pNextNode)
    {
        if ((node->pEntityStruct.pGlobalObj->physics.worldX & ~0x3F0000) >> 16 == (startCamGridX & ~63)
            && (node->pEntityStruct.pGlobalObj->physics.worldY & ~0x3F0000) >> 16 == (startCamGridY & ~63)
            && (node->pEntityStruct.pGlobalObj->physics.worldZ & ~0x3F0000) >> 16 == (tileGridZ & ~63))
        {
            GlobalObject_DestroyInstance(node->pEntityStruct.pGlobalObj->entityId);
        }
    }
    SetSpatialQueryMutexLockZero();
    for (node = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_PED, vehicleId);
        node;
        node = node->pNextNode)
    {
        pPed = node->pEntityStruct.pMasterEntity;
        if (pPed->spriteRemap == 25
            && (pPed->physics.worldX & ~0x3F0000) >> 16 == (startCamGridX & ~63)
            && (pPed->physics.worldY & ~0x3F0000) >> 16 == (startCamGridY & ~63)
            && (pPed->physics.worldZ & ~0x3F0000) >> 16 == (tileGridZ & ~63))
        {
            Ped_DeactivatePoolEntry(pPed->entity_id);
        }
    }
    SetSpatialQueryMutexLockZero();

    for (i = 0; i <= sweepTileLength; i++)
    {
        for (node = Collision_QuerySpatialGridNeighbors(worldX + (i * vectorStepX << 22), worldY + (i * vectorStepY << 22),
                 (tileGridZ - 1) << 16, SPATIAL_TYPE_VEHICLE, vehicleId);
            node;
            node = node->pNextNode)
        {
            pVehicle = node->pEntityStruct.pVehicle;
            if (pVehicle->scriptObjectType < 0
                && pVehicle->driverAIClass <= VEHICLE_CONTROL_DIRECT
                && pVehicle->model_id != 4
                && pVehicle->model_id != 5
                && pVehicle->model_id != 16
                && pVehicle->model_id != 15
                && pVehicle->model_id != 32
                && pVehicle->model_id != 42
                && !Triggers_GetVehicleIsActive(pVehicle->vehicle_id))
            {
                if (!Vehicle_IsInAnyPlayerViewInline(pVehicle->vehicle_id))
                    Vehicle_Teardown(pVehicle->vehicle_id);
            }
        }
        SetSpatialQueryMutexLockZero();
    }
    return 1;
}

//----- (0048D440) --------------------------------------------------------
void Pedestrian_Explode(int16_t pedHandle)
{
    PedEntityStruct* v1; // eax
    AiRole ai_role; // ecx
    VehicleEntityMaster* v3; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == PED_AI_ROLE_DRIVER || ai_role == (PED_AI_ROLE_PASSENGER))
    {
        v3 = Vehicle_GetFromId(v1->targetVehicleHandle);
        v3->damagePercent = 100;
        if (v3->model_id == 47)
            v3->currentVelocitySigned = 0;
    }
    else
    {
        FX_SpawnClusterExplosion(v1->physics.worldX, v1->physics.worldY, v1->physics.worldZ, -1);
    }
}

//----- (0048D4A0) --------------------------------------------------------
int Ped_IsHealthZero(int16_t masterEntityId)
{
    return Pedestrian_GetFromId(masterEntityId)->healthPercent == 0;
}

//----- (0048D4C0) --------------------------------------------------------
int16_t Pedestrian_PopKillerHandle(int16_t pedHandle)
{
    int16_t killerPedHandle; // si
    PedEntityStruct* v2; // eax

    killerPedHandle = -2;
    v2 = Pedestrian_GetFromId(pedHandle);
    if (!v2->healthPercent)
    {
        if (v2->killerPedHandle >= -1)
            killerPedHandle = v2->killerPedHandle;
        v2->killerPedHandle = -2;
    }
    return killerPedHandle;
}

//----- (0048D500) --------------------------------------------------------
bool Ped_TryDespawnScriptPed(int16_t pedHandle)
{
    PedEntityStruct* v1; // edi
    AiRole ai_role; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C || ai_role == (PED_AI_ROLE_DEAD))
        return 0;
    if ((ai_role == PED_AI_ROLE_DRIVER || ai_role == (PED_AI_ROLE_PASSENGER))
        && Vehicle_GetFromId(v1->targetVehicleHandle)->car_vtype != V_MOTORCYCLE
        && !(int16_t)Vehicle_GetIsConvertible(v1->targetVehicleHandle))
    {
        return 0;
    }
    Ped_DeactivatePoolEntry(pedHandle);
    Trigger_CancelRoadblockPursuit(pedHandle);
    if (v1->ai_role == PED_AI_ROLE_STATIONARY)
        v1->ai_role = PED_AI_ROLE_WANDERER;
    return 1;
}

//----- (0048D580) --------------------------------------------------------
bool Vehicle_TryDespawnScriptVehicle(int16_t vehicleHandle)
{
    VehicleEntityMaster* v1; // edi

    v1 = Vehicle_GetFromId(vehicleHandle);
    Event_ClearEntityPathHook(vehicleHandle + 620);
    if (v1->status <= VEHICLE_STATUS_UNASSIGNED || v1->attachedChildCount > 0 || v1->is_law_enforcement_lockable == 1)
        return 0;
    Vehicle_Teardown(vehicleHandle);
    return 1;
}

//----- (0048D5E0) --------------------------------------------------------
int16_t Ped_SpawnBasicStationary(int tileX, int tileY, int tileZ, int16_t headingAngle)
{
    int16_t v4; // si
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 136, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->likelyFactionId = 0;
    v5->ai_role = PED_AI_ROLE_STATIONARY;
    v5->combatState = PED_BEHAVIOR_COMBAT_READY;
    v5->behaviorTimer = 100;
    v5->isImmuneToCulling = 1;
    return v4;
}

//----- (0048D650) --------------------------------------------------------
int16_t Ped_SpawnArmedGuard(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->likelyFactionId = 0;
    v6->ai_role = PED_AI_ROLE_STATIONARY;
    v6->spriteRemap = 24;
    v6->combatState = PED_BEHAVIOR_COMBAT_READY;
    v6->isImmuneToCulling = 1;
    v6->equipped_weapon_type = 1;
    v6->ownerEntityHandle = ownerHandle;
    return v5;
}

//----- (0048D6D0) --------------------------------------------------------
int16_t Ped_SpawnArmedCompanion(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->likelyFactionId = 0;
    v6->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v6->spriteRemap = 28;
    v6->combatState = PED_BEHAVIOR_COMBAT_READY;
    v6->isImmuneToCulling = 1;
    v6->equipped_weapon_type = 1;
    v6->ownerEntityHandle = ownerHandle;
    return v5;
}

//----- (0048D750) --------------------------------------------------------
int16_t Ped_SpawnWalkingPed(int tileX, int tileY, int tileZ, int16_t headingAngle)
{
    int16_t v4; // di
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 1, headingAngle, 1, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->sourceX = 0;
    v5->sourceY = 0;
    v5->targetTileX = 0;
    v5->targetTileY = 0;
    v5->likelyFactionId = 0;
    v5->isImmuneToCulling = 1;
    v5->ai_role = PED_AI_ROLE_STATIONARY;
    v5->movementSpeed = 1;
    return v4;
}

//----- (0048D7C0) --------------------------------------------------------
int16_t Ped_SpawnAggressiveNpc(int tileX, int tileY, int tileZ, int16_t headingAngle)
{
    int16_t v4; // si
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 1, headingAngle, 1, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->likelyFactionId = 0;
    v5->ai_role = PED_AI_ROLE_WANDERER;
    v5->spriteRemap = 36;
    v5->combatState = 5;
    v5->isImmuneToCulling = 1;
    return v4;
}

//----- (0048D830) --------------------------------------------------------
int16_t Ped_SpawnUnarmedFollower(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 136, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->likelyFactionId = 0;
    v6->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v6->combatState = COMBAT_STATE_NONE;
    v6->ownerEntityHandle = ownerHandle;
    v6->isImmuneToCulling = 1;
    return v5;
}

//----- (0048D8B0) --------------------------------------------------------
int16_t Ped_SpawnEscortVIP(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 136, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->likelyFactionId = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->ai_role = PED_AI_ROLE_FLEEING;
    v6->combatState = 5;
    v6->ownerEntityHandle = ownerHandle;
    v6->isImmuneToCulling = 1;
    return v5;
}

//----- (0048D930) --------------------------------------------------------
int16_t Ped_SpawnStationaryNPC(int tileX, int tileY, int tileZ, int16_t headingAngle)
{
    int16_t v4; // si
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->ai_role = PED_AI_ROLE_STATIONARY;
    v5->spriteRemap = 34;
    v5->combatState = PED_BEHAVIOR_COMBAT_READY;
    v5->likelyFactionId = 0;
    v5->isImmuneToCulling = 1;
    return v4;
}

//----- (0048D9A0) --------------------------------------------------------
int16_t Ped_SpawnFastWanderingPed(int tileX, int tileY, int tileZ, int16_t headingAngle)
{
    int16_t v4; // si
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->ai_role = PED_AI_ROLE_WANDERER;
    v5->spriteRemap = 35;
    v5->likelyFactionId = 0;
    v5->combatState = 5;
    v5->isImmuneToCulling = 1;
    v5->behaviorTimer = 100;
    v5->movementSpeed = 3;
    return v4;
}

//----- (0048DA10) --------------------------------------------------------
int16_t Ped_SpawnArmedSpecialCompanion(
    int32_t tileX,
    int32_t tileY,
    int32_t tileZ,
    int16_t headingAngle,
    int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v6->spriteRemap = 49;
    v6->combatState = PED_BEHAVIOR_COMBAT_READY;
    v6->isImmuneToCulling = 1;
    v6->likelyFactionId = 0;
    v6->equipped_weapon_type = 1;
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->ownerEntityHandle = ownerHandle;
    return v5;
}

//----- (0048DA90) --------------------------------------------------------
int16_t Ped_SpawnArmedStationarySentry(
    int32_t tileX,
    int32_t tileY,
    int32_t tileZ,
    int16_t headingAngle,
    int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->ai_role = PED_AI_ROLE_STATIONARY;
    v6->spriteRemap = 48;
    v6->combatState = PED_BEHAVIOR_COMBAT_READY;
    v6->likelyFactionId = 0;
    v6->isImmuneToCulling = 1;
    v6->equipped_weapon_type = 1;
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->ownerEntityHandle = ownerHandle;
    return v5;
}

//----- (0048DB10) --------------------------------------------------------
int16_t Ped_SpawnGangMember(
    int32_t tileX,
    int32_t tileY,
    int32_t tileZ,
    int16_t headingAngle,
    int32_t ownerHandle,
    int32_t gangPedType)
{
    int16_t v6; // di
    PedEntityStruct* v7; // eax
    int16_t result; // ax

    v6 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 98, 0);
    v7 = Pedestrian_GetFromId(v6);
    v7->combatState = PED_BEHAVIOR_COMBAT_READY;
    v7->isImmuneToCulling = 1;
    v7->equipped_weapon_type = 1;
    v7->ownerEntityHandle = ownerHandle;
    v7->sourceX = 0;
    v7->sourceY = 0;
    v7->likelyFactionId = 0;
    v7->targetTileX = 0;
    v7->targetTileY = 0;
    switch (gangPedType)
    {
    case 21:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 24;
        result = v6;
        break;
    case 22:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 26;
        result = v6;
        break;
    case 23:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 27;
        result = v6;
        break;
    case 24:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 28;
        result = v6;
        break;
    case 25:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 29;
        result = v6;
        break;
    case 26:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 30;
        result = v6;
        break;
    case 41:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 41;
        result = v6;
        break;
    case 42:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 44;
        result = v6;
        break;
    case 43:
        v7->ai_role = PED_AI_ROLE_STATIONARY;
        v7->spriteRemap = 46;
        result = v6;
        break;
    case 44:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 43;
        result = v6;
        break;
    case 45:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 45;
        result = v6;
        break;
    case 46:
        v7->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        v7->spriteRemap = 47;
        goto LABEL_14;
    default:
    LABEL_14:
        result = v6;
        break;
    }
    return result;
}

//----- (0048DCE0) --------------------------------------------------------
int16_t Ped_SpawnSpecializedPed(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t headingAngle, int32_t ownerHandle)
{
    int16_t v5; // di
    PedEntityStruct* v6; // eax

    v5 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, headingAngle, 136, 0);
    v6 = Pedestrian_GetFromId(v5);
    v6->sourceX = 0;
    v6->sourceY = 0;
    v6->likelyFactionId = 0;
    v6->targetTileX = 0;
    v6->targetTileY = 0;
    v6->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v6->spriteRemap = 57;
    v6->driverActionMode = ACTION_MODE_NORMAL;
    v6->combatState = COMBAT_STATE_NONE;
    v6->ownerEntityHandle = ownerHandle;
    v6->isImmuneToCulling = 1;
    return v5;
}

//----- (0048DD60) --------------------------------------------------------
int16_t Ped_SpawnSpecialRailOrVehicleDriver(int32_t tileX, int32_t tileY, int32_t tileZ, int16_t heading)
{
    int16_t v4; // si
    PedEntityStruct* v5; // eax

    v4 = Ped_SpawnEntityDirect(tileX << 16, tileY << 16, (tileZ - 2) << 16, 0, heading, 136, 0);
    v5 = Pedestrian_GetFromId(v4);
    v5->ai_role = PED_AI_ROLE_STATIONARY;
    v5->spriteRemap = 56;
    v5->likelyFactionId = 0;
    v5->combatState = COMBAT_STATE_NONE;
    v5->driverActionMode = ACTION_MODE_NORMAL;
    v5->ownerEntityHandle = -1;
    v5->isImmuneToCulling = 1;
    return v4;
}

//----- (0048DDE0) --------------------------------------------------------
int32_t Ped_SetObjective_RunFollower(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v4->combatState = COMBAT_STATE_NONE;
    v4->ownerEntityHandle = ownerHandle;
    v4->isImmuneToCulling = 1;
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    return 1;
}

//----- (0048DEA0) --------------------------------------------------------
int32_t Ped_SetObjective_Fleeing(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->ai_role = PED_AI_ROLE_FLEEING;
    v4->combatState = 5;
    v4->ownerEntityHandle = ownerHandle;
    v4->isImmuneToCulling = 1;
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    return 1;
}

//----- (0048DF50) --------------------------------------------------------
int Ped_SetObjective_EnterCarPassenger(int16_t pedHandle, int16_t carHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    Pedestrian_SendToVehiclePassengerDoor(v4, carHandle);
    v4->isImmuneToCulling = 1;
    return 1;
}

//----- (0048E000) --------------------------------------------------------
int Ped_SetObjective_Stationary(int16_t pedHandle)
{
    PedEntityStruct* v1; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v3; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v5; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v1->healthPercent)
    {
        return 0;
    }
    v3 = Pedestrian_GetFromId(pedHandle);
    if (v3->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v3->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v5 = Vehicle_GetFromId(targetVehicleHandle);
            v5->is_law_enforcement_lockable = 0;
            v5->doors_locked = 0;
            v5->currentDriverEntityHandle = -1;
            v3->targetVehicleHandle = -1;
        }
    }
    v3->sourceX = 0;
    v3->sourceY = 0;
    v3->targetTileX = 0;
    v3->targetTileY = 0;
    v3->movementSpeed = 0;
    v3->ai_role = PED_AI_ROLE_STATIONARY;
    v3->combatState = PED_BEHAVIOR_COMBAT_READY;
    v3->behaviorTimer = 100;
    v3->isImmuneToCulling = 1;
    v3->spriteRemap = 25;
    v3->isActivelyFiring = 0;
    v3->driverActionMode = ACTION_MODE_NORMAL;
    return 1;
}

//----- (0048E0D0) --------------------------------------------------------
int Ped_SetObjective_RunWander(int16_t pedHandle)
{
    PedEntityStruct* v1; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v3; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v5; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v1->healthPercent)
    {
        return 0;
    }
    v3 = Pedestrian_GetFromId(pedHandle);
    if (v3->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v3->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v5 = Vehicle_GetFromId(targetVehicleHandle);
            v5->is_law_enforcement_lockable = 0;
            v5->doors_locked = 0;
            v5->currentDriverEntityHandle = -1;
            v3->targetVehicleHandle = -1;
        }
    }
    v3->sourceX = 0;
    v3->sourceY = 0;
    v3->targetTileX = 0;
    v3->targetTileY = 0;
    v3->ai_role = PED_AI_ROLE_STATIONARY;
    v3->combatState = COMBAT_STATE_NONE;
    v3->behaviorTimer = 100;
    v3->isImmuneToCulling = 1;
    v3->spriteRemap = 25;
    v3->isActivelyFiring = 0;
    v3->driverActionMode = ACTION_MODE_NORMAL;
    v3->movementSpeed = 1;
    return 1;
}

//----- (0048E1A0) --------------------------------------------------------
int Ped_SetObjective_Wander(int16_t pedHandle)
{
    PedEntityStruct* v1; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v3; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v5; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v1->healthPercent)
    {
        return 0;
    }
    v3 = Pedestrian_GetFromId(pedHandle);
    if (v3->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v3->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v5 = Vehicle_GetFromId(targetVehicleHandle);
            v5->is_law_enforcement_lockable = 0;
            v5->doors_locked = 0;
            v5->currentDriverEntityHandle = -1;
            v3->targetVehicleHandle = -1;
        }
    }
    v3->sourceX = 0;
    v3->sourceY = 0;
    v3->targetTileX = 0;
    v3->targetTileY = 0;
    v3->ai_role = PED_AI_ROLE_WANDERER;
    v3->spriteRemap = 36;
    v3->combatState = 5;
    v3->behaviorTimer = 100;
    v3->isImmuneToCulling = 1;
    v3->isActivelyFiring = 0;
    v3->driverActionMode = ACTION_MODE_NORMAL;
    return 1;
}

//----- (0048E270) --------------------------------------------------------
int32_t Ped_SetObjective_ArmedGuard(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    v4->ai_role = PED_AI_ROLE_STATIONARY;
    v4->equipped_weapon_type = 1;
    v4->combatState = PED_BEHAVIOR_COMBAT_READY;
    v4->behaviorTimer = 100;
    v4->spriteRemap = 24;
    v4->ownerEntityHandle = ownerHandle;
    v4->isImmuneToCulling = 1;
    return 1;
}

//----- (0048E340) --------------------------------------------------------
int32_t Ped_SetObjective_ArmedBodyguard(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    v4->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v4->combatState = PED_BEHAVIOR_COMBAT_READY;
    v4->equipped_weapon_type = 1;
    v4->behaviorTimer = 100;
    v4->spriteRemap = 28;
    v4->ownerEntityHandle = ownerHandle;
    v4->isImmuneToCulling = 1;
    return 1;
}

//----- (0048E410) --------------------------------------------------------
int Ped_SetObjective_FastWanderer(int16_t pedHandle)
{
    PedEntityStruct* v1; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v3; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v5; // eax

    v1 = Pedestrian_GetFromId(pedHandle);
    ai_role = v1->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v1->healthPercent)
    {
        return 0;
    }
    v3 = Pedestrian_GetFromId(pedHandle);
    if (v3->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v3->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v5 = Vehicle_GetFromId(targetVehicleHandle);
            v5->is_law_enforcement_lockable = 0;
            v5->doors_locked = 0;
            v5->currentDriverEntityHandle = -1;
            v3->targetVehicleHandle = -1;
        }
    }
    v3->sourceX = 0;
    v3->sourceY = 0;
    v3->targetTileX = 0;
    v3->targetTileY = 0;
    v3->ai_role = PED_AI_ROLE_WANDERER;
    v3->combatState = 5;
    v3->spriteRemap = 35;
    v3->isImmuneToCulling = 1;
    v3->movementSpeed = 3;
    return 1;
}

//----- (0048E4D0) --------------------------------------------------------
int32_t Ped_SetObjective_GangBodyguard(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    v4->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v4->combatState = PED_BEHAVIOR_COMBAT_READY;
    v4->behaviorTimer = 100;
    v4->spriteRemap = 49;
    v4->ownerEntityHandle = ownerHandle;
    v4->equipped_weapon_type = 1;
    v4->isImmuneToCulling = 1;
    return 1;
}

//----- (0048E5A0) --------------------------------------------------------
int32_t Ped_SetObjective_StationaryGuard(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v4; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    if (v2->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v2->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v4 = Vehicle_GetFromId(targetVehicleHandle);
            v4->is_law_enforcement_lockable = 0;
            v4->doors_locked = 0;
            v4->currentDriverEntityHandle = -1;
            v2->targetVehicleHandle = -1;
        }
    }
    v2->sourceX = 0;
    v2->sourceY = 0;
    v2->targetTileX = 0;
    v2->targetTileY = 0;
    v2->ai_role = PED_AI_ROLE_STATIONARY;
    v2->combatState = PED_BEHAVIOR_COMBAT_READY;
    v2->behaviorTimer = 100;
    v2->spriteRemap = 48;
    v2->ownerEntityHandle = ownerHandle;
    v2->equipped_weapon_type = 1;
    v2->isImmuneToCulling = 1;
    return 1;
}

//----- (0048E630) --------------------------------------------------------
int32_t Ped_SetObjective_GangMemberType(int16_t pedHandle, int32_t ownerHandle, int32_t gangTypeId)
{
    PedEntityStruct* v3; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v5; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v7; // eax
    int32_t result; // eax

    v3 = Pedestrian_GetFromId(pedHandle);
    ai_role = v3->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v3->healthPercent)
    {
        return 0;
    }
    v5 = Pedestrian_GetFromId(pedHandle);
    if (v5->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v5->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v7 = Vehicle_GetFromId(targetVehicleHandle);
            v7->is_law_enforcement_lockable = 0;
            v7->doors_locked = 0;
            v7->currentDriverEntityHandle = -1;
            v5->targetVehicleHandle = -1;
        }
    }
    v5->sourceX = 0;
    v5->sourceY = 0;
    v5->targetTileX = 0;
    v5->targetTileY = 0;
    v5->combatState = PED_BEHAVIOR_COMBAT_READY;
    v5->behaviorTimer = 100;
    v5->spriteRemap = 28;
    v5->ownerEntityHandle = ownerHandle;
    v5->isImmuneToCulling = 1;
    v5->equipped_weapon_type = 1;
    v5->driverActionMode = ACTION_MODE_NORMAL;
    switch (gangTypeId)
    {
    case 21:
        v5->spriteRemap = 24;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 22:
        v5->spriteRemap = 26;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 23:
        v5->spriteRemap = 27;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 24:
        v5->spriteRemap = 28;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        result = 1;
        break;
    case 25:
        v5->spriteRemap = 29;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        result = 1;
        break;
    case 26:
        v5->spriteRemap = 30;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        result = 1;
        break;
    case 41:
        v5->spriteRemap = 41;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 42:
        v5->spriteRemap = 44;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 43:
        v5->spriteRemap = 46;
        v5->ai_role = PED_AI_ROLE_STATIONARY;
        result = 1;
        break;
    case 44:
        v5->spriteRemap = 43;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        result = 1;
        break;
    case 45:
        v5->spriteRemap = 45;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        result = 1;
        break;
    case 46:
        v5->spriteRemap = 47;
        v5->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
        goto LABEL_22;
    default:
    LABEL_22:
        result = 1;
        break;
    }
    return result;
}

//----- (0048E870) --------------------------------------------------------
int32_t Ped_SetObjective_Follower_Remap57(int16_t pedHandle, int32_t ownerHandle)
{
    PedEntityStruct* v2; // eax
    AiRole ai_role; // ecx
    PedEntityStruct* v4; // esi
    int16_t targetVehicleHandle; // ax
    VehicleEntityMaster* v6; // eax

    v2 = Pedestrian_GetFromId(pedHandle);
    ai_role = v2->ai_role;
    if (ai_role == (PED_AI_ROLE_UNKNOWN_15)
        || ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18
        || ai_role == (PED_AI_ROLE_DEAD)
        || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C
        || !v2->healthPercent)
    {
        return 0;
    }
    v4 = Pedestrian_GetFromId(pedHandle);
    if (v4->combatState == PED_BEHAVIOR_VEHICLE_BOARDING)
    {
        targetVehicleHandle = v4->targetVehicleHandle;
        if (targetVehicleHandle > -1)
        {
            v6 = Vehicle_GetFromId(targetVehicleHandle);
            v6->is_law_enforcement_lockable = 0;
            v6->doors_locked = 0;
            v6->currentDriverEntityHandle = -1;
            v4->targetVehicleHandle = -1;
        }
    }
    v4->spriteRemap = 57;
    v4->driverActionMode = ACTION_MODE_NORMAL;
    v4->ai_role = PED_AI_ROLE_FOLLOW_TARGET;
    v4->combatState = COMBAT_STATE_NONE;
    v4->ownerEntityHandle = ownerHandle;
    v4->isImmuneToCulling = 1;
    v4->sourceX = 0;
    v4->sourceY = 0;
    v4->targetTileX = 0;
    v4->targetTileY = 0;
    return 1;
}

static __inline int16_t Ped_IsNearLocationDefaultInline(int16_t pedHandle, int16_t targetX, int16_t targetY)
{
    int16_t v3; // si
    PedEntityStruct* v4; // eax
    int32_t v5; // edx
    int32_t v6; // ecx

    v3 = 0;
    v4 = Pedestrian_GetFromId(pedHandle);
    v5 = v4->physics.worldX >> 16;
    if (v5 + 16 > targetX && v5 - 16 < targetX)
    {
        v6 = v4->physics.worldY >> 16;
        if (v6 + 16 > targetY && v6 - 16 < targetY)
            v3 = 1;
    }
    return v3;
}

//----- (0048E9A0) --------------------------------------------------------
int16_t Ped_CheckProximityToLocation(
    int16_t pedHandle,
    int16_t targetX,
    int16_t targetY,
    int16_t toleranceRadius)
{
    int16_t radius;
    int16_t result;
    PedEntityStruct* ped;
    int32_t pos;

    if (!toleranceRadius)
        radius = 16;
    else
        radius = toleranceRadius;
    result = 0;
    ped = Pedestrian_GetFromId(pedHandle);
    pos = ped->physics.worldX >> 16;
    if (radius + pos > targetX && pos - radius < targetX)
    {
        pos = ped->physics.worldY >> 16;
        if (radius + pos > targetY && pos - radius < targetY)
            result = 1;
    }
    return result;
}

//----- (0048EA10) --------------------------------------------------------
bool PedOrVehicle_CheckSectorProximity(
    int16_t pedHandle,
    int16_t targetSectorX,
    int16_t targetSectorY,
    int32_t targetSectorZ,
    int32_t toleranceRadius)
{
    PedEntityStruct* ped;
    int32_t worldY;
    int32_t sectorX;
    VehicleEntityMaster* vehicle;
    int32_t sectorY;

    ped = Pedestrian_GetFromId(pedHandle);
    if (ped->activeState == PED_STATE_INACTIVE
        || ped->ai_role == PED_AI_ROLE_DRIVER
        || ped->ai_role == PED_AI_ROLE_PASSENGER)
    {
        vehicle = Vehicle_GetFromId(ped->targetVehicleHandle);
        sectorX = vehicle->physics_state.worldX >> 22;
        worldY = vehicle->physics_state.worldY;
    }
    else
    {
        sectorX = ped->physics.worldX >> 22;
        worldY = ped->physics.worldY;
    }
    sectorY = worldY >> 22;
    return targetSectorX - toleranceRadius <= (int16_t)sectorX
        && toleranceRadius + targetSectorX >= (int16_t)sectorX
        && targetSectorY - toleranceRadius <= (int16_t)sectorY
        && toleranceRadius + targetSectorY >= (int16_t)sectorY;
}

//----- (0048EAA0) --------------------------------------------------------
int16_t Object_SpawnAtTile(int tileX, int tileY, int tileZ, uint16_t param_4, int16_t param_5)
{
    return GlobalObject_SpawnAmbientEntity(tileX << 16, tileY << 16, (tileZ << 16) - 1, param_4, param_5);
}

//----- (0048EAD0) --------------------------------------------------------
bool GlobalObject_TryDestroyInstance(int16_t globalObjectIndex)
{
    if (Game_GetGlobalObjectById(globalObjectIndex)->spriteOffsetIndex)
    {
        GlobalObject_DestroyInstance(globalObjectIndex);
        return 1;
    }
    return 0;
}

//----- (0048EB00) --------------------------------------------------------
void Game_SetPoliceRoadblocksEnabled(int16_t isRoadblocksEnabled)
{
    g_LevelRoadblocksEnabled = isRoadblocksEnabled;
}

//----- (0048EB10) --------------------------------------------------------
void Game_SetLevelPursuitEnabled(int16_t isLevelPursuitEnabled)
{
    g_LevelPursuitEngineEnabled = isLevelPursuitEnabled;
}

//----- (0048EB20) --------------------------------------------------------
int16_t Pedestrian_SpawnObjectAtFeet(int16_t pedId, int16_t objectTypeId, int16_t rotation)
{
    PedEntityStruct* v3; // eax

    v3 = Pedestrian_GetFromId(pedId);
    return GlobalObject_SpawnAmbientEntity(
        v3->physics.worldX,
        v3->physics.worldY,
        v3->physics.worldZ - 0x400000,
        objectTypeId,
        rotation);
}

//----- (0048EB60) --------------------------------------------------------
void ScriptCmd_ThrowObjectAtVehicle(int16_t objectHandle, int16_t vehicleHandle)
{
    VehicleEntityMaster* vehicle;
    GlobalObjectEntry* object;
    int32_t worldX;
    int32_t worldY;
    int16_t heading;
    int32_t dx;

    vehicle = Vehicle_GetFromId(vehicleHandle);
    object = Game_GetGlobalObjectById(objectHandle);
    worldX = vehicle->physics_state.worldX;
    worldY = vehicle->physics_state.worldY;
    dx = worldX - object->physics.worldX;
    heading = Math_Atan2_FixedPoint(worldY - object->physics.worldY, dx);
    Object_ApplyExplosionImpulse(worldX, worldY, objectHandle, 14, heading);
}

static __inline void Object_ApplySmallDirectionalImpulseInline(
    int32_t worldX, int32_t worldY, int16_t objectIndex, int16_t heading)
{
    Object_ApplyExplosionImpulse(worldX, worldY, objectIndex, 14, heading);
}

//----- (0048EBC0) --------------------------------------------------------
void Object_ApplyImpulseTowardPoint(int16_t globalObjectIndex, int32_t targetWorldX, int32_t targetWorldY)
{
    int16_t cached_globalObjectIndex = globalObjectIndex;

    GlobalObjectEntry* GlobalObjectById; // eax
    int32_t worldX; // esi
    int16_t v5; // ax

    GlobalObjectById = Game_GetGlobalObjectById(cached_globalObjectIndex);
    worldX = GlobalObjectById->physics.worldX;
    v5 = Math_Atan2_FixedPoint(targetWorldY - GlobalObjectById->physics.worldY, targetWorldX - worldX);
    Object_ApplySmallDirectionalImpulseInline(worldX, targetWorldY, cached_globalObjectIndex, v5);
}

//----- (0048EC10) --------------------------------------------------------
void Object_SetSpriteFrame(int16_t objectId, int16_t spriteOffsetIndex)
{
    Object_SetSpriteOffsetAndUpdateFrame(objectId, spriteOffsetIndex);
}

//----- (0048EC30) --------------------------------------------------------
void HUD_DisplayBriefingMessage(int32_t durationTicks, int16_t messageTextId, uint8_t playerId)
{
    int32_t seconds; // esi
    int32_t halfDuration; // eax
    int32_t displayDuration;

    seconds = durationTicks / 30;
    if (seconds % 10 < 5)
        halfDuration = 5 * (seconds / 10);
    else
        halfDuration = 5 * (seconds / 10) + 5;
    displayDuration = 2 * halfDuration;
    if (messageTextId >= 1000)
        HUD_DisplayLocalizedMessage(1, messageTextId, displayDuration, playerId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 340, messageTextId);
}

//----- (0048ECB0) --------------------------------------------------------
void HUD_DisplayBriefingMessagePager(int32_t durationInTicks, int16_t messageId, uint8_t playerThreadId)
{
    int32_t seconds; // esi
    int32_t halfDuration; // eax
    int32_t displayDuration;

    seconds = durationInTicks / 30;
    if (seconds % 10 < 5)
        halfDuration = 5 * (seconds / 10);
    else
        halfDuration = 5 * (seconds / 10) + 5;
    displayDuration = 2 * halfDuration;
    if (messageId >= 1000)
        HUD_DisplayLocalizedMessage(0, messageId, displayDuration, playerThreadId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 340, messageId);
}

//----- (0048ED30) --------------------------------------------------------
void HUD_DisplayTimedBrief(int32_t displayDuration, int16_t messageId, uint8_t playerId)
{
    if (messageId >= 1000)
        HUD_DisplayLocalizedMessage(2, messageId, displayDuration, playerId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 340, messageId);
}

//----- (0048ED70) --------------------------------------------------------
void HUD_DisplayMobileBrief(int16_t messageId, uint8_t playerId)
{
    if (messageId >= 1000)
        HUD_DisplayLocalizedMessage(3, messageId, 0, playerId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 340, messageId);
}

//----- (0048EDB0) --------------------------------------------------------
void HUD_DisplayMissionSubtitle(int16_t stringId, uint8_t playerId)
{
    if (stringId >= 1000)
        HUD_DisplayLocalizedMessage(4, stringId, 0, playerId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 340, stringId);
}

//----- (0048EDF0) --------------------------------------------------------
void HUD_DisplayObjectiveMessage(int16_t messageTextId, uint8_t playerId)
{
    if (messageTextId >= 1000)
        HUD_DisplayLocalizedMessage(5, messageTextId, 0, playerId);
    else
        sys_FatalEngineError(ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE, 463, messageTextId);
}

//----- (0048EE30) --------------------------------------------------------
void HUD_ShowBombSetNotification(int16_t rawTicks)
{
    int16_t seconds = rawTicks / 25;
    HUD_PrintFormattedMessage(GetLanguageTextString(aBombSet), seconds, 0xFFFFFFFF);
}

//----- (0048EE60) --------------------------------------------------------
void Phone_ToggleRingingAnimation(int16_t phoneObjectId)
{
    int16_t spriteOffsetIndex; // ax

    spriteOffsetIndex = Game_GetGlobalObjectById(phoneObjectId)->spriteOffsetIndex;
    if (spriteOffsetIndex == 2)
    {
        Object_SetSpriteOffsetAndUpdateFrame(phoneObjectId, 3);
    }
    else if (spriteOffsetIndex == 3)
    {
        Object_SetSpriteOffsetAndUpdateFrame(phoneObjectId, 2);
    }
}

//----- (0048EEA0) --------------------------------------------------------
int16_t GlobalObject_InterpolateAxisStep(int16_t propId, int32_t targetValue, int16_t stepDelta, int16_t axisSelect)
{
    int16_t reachedTarget; // si
    RenderState* physics; // edi
    GlobalObjectEntry* object; // ebx
    int32_t nextX; // eax
    int32_t nextZ; // eax

    reachedTarget = 0;
    object = Game_GetGlobalObjectById(propId);
    physics = &object->physics;
    Collision_UnregisterObjectFromGrid(object, physics);
    switch (axisSelect)
    {
    case 0:
        nextX = physics->worldX + (stepDelta << 16);
        physics->worldX = nextX;
        if (nextX >> 16 != targetValue)
            break;
    TARGET_REACHED:
        reachedTarget = 1;
        break;
    case 1:
        if (object->physics.worldY >> 16 != targetValue)
        {
            object->physics.worldY += stepDelta << 16;
            break;
        }
        goto TARGET_REACHED;
    case 2:
        nextZ = object->physics.worldZ + (stepDelta << 16);
        object->physics.worldZ = nextZ;
        if (nextZ >> 16 >= targetValue)
            goto TARGET_REACHED;
        break;
    }
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_OBJECT,
        object->entityId,
        object,
        physics,
        physics->worldX,
        object->physics.worldY);
    return reachedTarget;
}

//----- (0048EF50) --------------------------------------------------------
uint8_t Radio_KillScannerAndClearWantedState(int16_t playerPedHandle)
{
    int16_t ChannelBySourceId; // di

    ChannelBySourceId = Radio_FindChannelBySourceId(playerPedHandle);
    if (ChannelBySourceId == -1)
        return 0;
    Player_ResetWantedLevelByPedHandle(playerPedHandle);
    Player_ResetWantedPointsByPedHandle(playerPedHandle);
    Radio_ReleaseAudioStateChannel(ChannelBySourceId);
    return 1;
}

//----- (0048EF90) --------------------------------------------------------
void Map_SetBlockFaceGraphic(
    int32_t tileX,
    int32_t tileY,
    int32_t tileZ,
    uint8_t blockFaceIndex,
    int8_t newTextureId)
{
    Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ, blockFaceIndex, newTextureId);
}

//----- (0048EFC0) --------------------------------------------------------
void Map_CallSetBlockType(int32_t x, int32_t y, int32_t z, uint32_t newBlockId)
{
    Map_SetBlockType(x, y, z, newBlockId);
}

static __inline int32_t Player_GetRaceFinishPositionInline(int16_t playerId)
{
    int32_t position;

    for (position = 0; position < 4; position++)
    {
        if (g_RaceFinishedLeaderboard[position] == playerId)
            return position;
    }
    return 99;
}

//----- (0048EFE0) --------------------------------------------------------
void Audio_TryAllocateAmbientSlot(int32_t globalObjectId)
{
    GlobalObjectEntry* object;
    GlobalObjectEntry* other;
    int32_t i;
    int32_t distance;
    int32_t sampleIdx;
    bool found;

    sampleIdx = -1;
    found = false;
    object = Game_GetGlobalObjectById(globalObjectId);
    for (i = 0; !found; )
    {
        if (g_AmbientAudioObjectIds[i] == -1)
        {
            Audio_RegisterAmbientEmitter(i, object->physics.worldX, object->physics.worldY, object->physics.worldZ);
            found = true;
            g_AmbientAudioObjectIds[i] = globalObjectId;
        }
        if (++i >= 4)
            break;
    }
    if (!found)
    {
        for (i = 0; i < 4; i++)
        {
            if (g_AmbientAudioObjectIds[i] > -1)
            {
                other = Game_GetGlobalObjectById(g_AmbientAudioObjectIds[i]);
                distance = Fixed_Max(abs(object->physics.worldX - other->physics.worldX),
                    abs(object->physics.worldY - other->physics.worldY));
                if (distance > 0 && !Level_IsGridPointWithinPlayerStreamingRadius(other->physics.worldX, other->physics.worldY))
                    sampleIdx = i;
            }
        }
        if (sampleIdx > -1)
        {
            Audio_RegisterAmbientEmitter(sampleIdx, object->physics.worldX, object->physics.worldY, object->physics.worldZ);
            g_AmbientAudioObjectIds[sampleIdx] = globalObjectId;
        }
    }
}

//----- (0048F0F0) --------------------------------------------------------
void Audio_FreeAmbientSlotByObjectId(int objectId)
{
    int8_t i; // bl
    int32_t* v2; // esi

    for (i = 0; i < 4; ++i)
    {
        v2 = &g_AmbientAudioObjectIds[i];
        if (*v2 == objectId)
        {
            Audio_UnregisterAmbientEmitter(i);
            *v2 = -1;
        }
    }
}

//----- (0048F130) --------------------------------------------------------
void Audio_DeactivateAllAmbientEmitters()
{
    int8_t i; // bl
    int16_t* v1; // esi

    for (i = 0; i < 4; ++i)
    {
        v1 = (int16_t*)&g_AmbientAudioObjectIds[i];
        if (*(int*)v1 > -1)
        {
            Audio_UnregisterAmbientEmitter(i);
            Object_SetSpriteOffsetAndUpdateFrame(*v1, 1);
            *(uint32_t*)v1 = -1;
        }
    }
}

//----- (0048F180) --------------------------------------------------------
int32_t ExportList_RegisterEntry(int32_t entryId, int32_t modelId, int32_t paletteId, int32_t requiredCount)
{
    int32_t v5; // ecx

    v5 = g_ActiveExportListCount;
    g_ExportVehicleList[v5].entryId = entryId;
    g_ExportVehicleList[v5].requiredModelId = modelId;
    g_ExportVehicleList[v5].requiredPaletteId = paletteId;
    g_ExportVehicleList[v5].requiredCount = requiredCount;
    g_ExportVehicleList[v5].deliveredCount = 0;
    return g_ActiveExportListCount++;
}

//----- (0048F1D0) --------------------------------------------------------
ExportVehicleListEntry* Crane_GetExportListEntry(int index)
{
    return &g_ExportVehicleList[index];
}

//----- (0048F1E0) --------------------------------------------------------
int32_t Crane_LinkExportList(int32_t craneObjIdx, int32_t exportListIdx)
{
    LevelCrane* crane;

    crane = &g_CranePool[craneObjIdx];
    if (crane->exportListId != -1)
        return -1;
    crane->exportListId = exportListIdx;
    return 1;
}

/* 0048F254 compares the unsigned palette against a signed requirement. */
static __inline bool Crane_PaletteMatchesRequirementInline(uint8_t actual, int16_t required)
{
    return actual == required || required == -1;
}

//----- (0048F220) --------------------------------------------------------
int32_t Crane_ValidateVehicleMatchesExportList(int32_t vehicleHandle, int32_t exportListIdx)
{
    VehicleEntityMaster* v2; // eax
    ExportVehicleListEntry* v3; // edx
    int16_t requiredPaletteId; // cx

    v2 = Vehicle_GetFromId(vehicleHandle);
    v3 = &g_ExportVehicleList[exportListIdx];
    if (v2->model_id != v3->requiredModelId && v3->requiredModelId != -1)
        return -1;
    requiredPaletteId = v3->requiredPaletteId;
    if (Crane_PaletteMatchesRequirementInline(v2->physics_state.paletteId, requiredPaletteId))
        return 1;
    else
        return -1;
}

//----- (0048F280) --------------------------------------------------------
int32_t Crane_CountDuplicateCrushedModels(int16_t vehicleHandle, LevelCrane* pCraneNode)
{
    int32_t duplicates;
    VehicleEntityMaster* vehicle;
    int32_t i;
    int32_t* storedVehicleIds;

    duplicates = 0;
    vehicle = Vehicle_GetFromId(vehicleHandle);
    storedVehicleIds = pCraneNode->storedVehicleIds;
    for (i = 0; i < 6; ++i)
    {
        if (*storedVehicleIds == -1)
            break;
        if (Vehicle_GetFromId(*storedVehicleIds)->model_id == vehicle->model_id)
            ++duplicates;
        ++storedVehicleIds;
    }
    return duplicates;
}

//----- (0048F2D0) --------------------------------------------------------
bool ExportList_IsCompleted(int8_t listIdx)
{
    ExportVehicleListEntry* v1; // eax
    int16_t deliveredCount; // cx

    v1 = &g_ExportVehicleList[listIdx];
    deliveredCount = v1->deliveredCount;
    return deliveredCount > 0 && v1->requiredCount == deliveredCount;
}

//----- (0048A7B0) --------------------------------------------------------
bool Net_IsScoreLimitReached(void)
{
    int32_t FirstId; // esi
    uint8_t out_winConditionType; // [esp+Bh] [ebp-5h] BYREF
    int32_t out_targetLimitValue; // [esp+Ch] [ebp-4h] BYREF

    PlayerSettings_GetSessionWinConditions(&out_winConditionType, &out_targetLimitValue);
    if (out_winConditionType)
        goto failed;
    FirstId = PlayerList_GetFirstId();
    if (FirstId < 0)
        goto failed;
    while (1)
    {
        if (out_targetLimitValue > 0)
        {
            if (Player_GetCurrentScore(FirstId) >= out_targetLimitValue)
                goto reached;
        }
        FirstId = PlayerList_GetNextId(FirstId);
        if (FirstId < 0)
            goto failed;
    }
failed:
    return 0;
reached:
    return 1;
}

static __inline bool Player_HasRaceFinishEntryInline(int8_t playerId)
{
    int8_t position = 0;
    while (g_RaceFinishedLeaderboard[position] != playerId)
    {
        if (++position >= 4)
            return 0;
    }
    return 1;
}

//----- (0048A820) --------------------------------------------------------
int32_t Player_GetRaceFinishTime(int32_t playerId)
{
    if (!Player_HasRaceFinishEntryInline(playerId))
        return -1;
    return g_PlayerRaceFinishTimes[playerId];
}

//----- (0048A850) --------------------------------------------------------
void Player_CalculateRealTimeRaceStandings()
{
    int32_t currentDistance;
    int32_t i;
    int16_t* next;
    char sorted;
    int32_t nextPosition;
    char swap;
    int32_t currentPosition;
    TrackingTargetContext* currentContext;
    TrackingTargetContext* nextContext;
    int32_t targetX;
    int32_t targetY;
    int16_t* current;
    int32_t nextDistance;

    for (i = 0; i < 4; i++)
        g_RacePlacements[i] = i;
    g_IsRaceStandingsSorted = 1;
    do
    {
        sorted = 1;
        for (current = g_RacePlacements; current < &g_RacePlacements[3]; current++)
        {
            next = current + 1;
            swap = 0;
            if (g_PlayerCheckpointIndex[*next] > g_PlayerCheckpointIndex[*current])
            {
                swap = 1;
            }
            else if (g_PlayerCheckpointIndex[*next] == g_PlayerCheckpointIndex[*current])
            {
                currentPosition = Player_GetRaceFinishPositionInline(*current);
                nextPosition = Player_GetRaceFinishPositionInline(*next);
                if (currentPosition == nextPosition)
                {
                    currentContext = Player_ResolveLastValidTrackingContext(*current);
                    nextContext = Player_ResolveLastValidTrackingContext(*next);
                    if (g_PlayerCheckpointIndex[*current] >= 210)
                        sys_FatalEngineError(ERR_INVALID_TRIGGER_REQUEST, 419, g_PlayerCheckpointIndex[*current]);
                    targetX = g_LiveScriptTriggers[g_PlayerCheckpointIndex[*current]].sectorGridX;
                    targetY = g_LiveScriptTriggers[g_PlayerCheckpointIndex[*current]].sectorGridY;
                    /* Retail quirk: the Y term multiplies (y - targetX) by (y - targetY). */
                    currentDistance = ((currentContext->world_pos_x >> 22) - targetX) * ((currentContext->world_pos_x >> 22) - targetX)
                        + ((currentContext->world_pos_y >> 22) - targetX) * ((currentContext->world_pos_y >> 22) - targetY);
                    nextDistance = ((nextContext->world_pos_x >> 22) - targetX) * ((nextContext->world_pos_x >> 22) - targetX)
                        + ((nextContext->world_pos_y >> 22) - targetX) * ((nextContext->world_pos_y >> 22) - targetY);
                    if (currentDistance < nextDistance)
                        swap = 1;
                }
                else if (currentPosition > nextPosition)
                {
                    swap = 1;
                }
            }
            if (swap)
            {
                int16_t temp;

                sorted = 0;
                temp = *current;
                *current = *next;
                *next = temp;
            }
        }
    } while (!sorted);
}

//----- (0048AA00) --------------------------------------------------------
int Player_GetRacePlacement(char playerId)
{
    char v1; // dl

    if (!g_IsRaceStandingsSorted)
        Player_CalculateRealTimeRaceStandings();
    v1 = 0;
    while (g_RacePlacements[v1] != playerId)
    {
        if (++v1 >= 4)
            return -1;
    }
    return v1;
}

//----- (00489DC0) --------------------------------------------------------
int32_t Map_RegisterAnimatedBarrier(
    int32_t tileX,
    int32_t tileY,
    int32_t tileZ,
    uint32_t orientation,
    int32_t triggerId,
    int32_t animSpeed,
    int32_t baseTexture,
    int16_t rotationAngle,
    uint8_t auxiliaryData)
{
    int32_t textureId = 0;

    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].isActive = 1;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].orientation = orientation;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].tileX = tileX;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].tileY = tileY;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].tileZ = tileZ;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].triggerType = rotationAngle;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].auxData = auxiliaryData;
    if ((uint8_t)baseTexture)
    {
        switch (orientation)
        {
        case 0:
            Map_ModifyBlockFaceTextureId(tileX, tileY - 1, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX, tileY + 1, tileZ + 1, 4, baseTexture);
            break;
        case 1:
            Map_ModifyBlockFaceTextureId(tileX, tileY - 1, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX, tileY + 1, tileZ + 1, 4, baseTexture);
            break;
        case 2:
        case 3:
            Map_ModifyBlockFaceTextureId(tileX - 1, tileY, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ + 1, 4, baseTexture);
            Map_ModifyBlockFaceTextureId(tileX + 1, tileY, tileZ + 1, 4, baseTexture);
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 86, orientation);
            break;
        }
    }
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationSpeed = animSpeed;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].triggerId = triggerId;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].stateFlags = 1;
    switch (orientation)
    {
    case 0:
        g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId = Animation_RegisterFace(tileX, tileY, tileZ, 0);
        Animation_StartFacePlayback(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId, 2, animSpeed);
        textureId = Animation_GetFaceTextureId(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId);
        Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ, 1, textureId);
        Map_AddBlockFlags(tileX, tileY, tileZ, 0x80);
        break;
    case 1:
        g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId = Animation_RegisterFace(tileX + 1, tileY, tileZ, 1);
        Animation_StartFacePlayback(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId, 2, animSpeed);
        textureId = Animation_GetFaceTextureId(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId);
        Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ, 1, 0);
        Map_AddBlockFlags(tileX, tileY, tileZ, 0x80);
        Map_ModifyBlockFaceTextureId(tileX + 1, tileY, tileZ, 0, textureId);
        Map_AddBlockFlags(tileX + 1, tileY, tileZ, 0x80);
        break;
    case 2:
        g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId = Animation_RegisterFace(tileX, tileY, tileZ, 2);
        Animation_StartFacePlayback(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId, 2, animSpeed);
        textureId = Animation_GetFaceTextureId(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId);
        Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ, 3, textureId);
        Map_AddBlockFlags(tileX, tileY, tileZ, 0x80);
        break;
    case 3:
        g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId = Animation_RegisterFace(tileX, tileY + 1, tileZ, 3);
        Animation_StartFacePlayback(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId, 2, animSpeed);
        textureId = Animation_GetFaceTextureId(g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].animationFaceId);
        Map_ModifyBlockFaceTextureId(tileX, tileY, tileZ, 3, 0);
        Map_AddBlockFlags(tileX, tileY, tileZ, 0x80);
        Map_ModifyBlockFaceTextureId(tileX, tileY + 1, tileZ, 2, textureId);
        Map_AddBlockFlags(tileX, tileY + 1, tileZ, 0x80);
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 86, orientation);
        break;
    }
    g_TextureCollisionAttributeTable[(uint8_t)textureId] = 1;
    g_AnimatedBarrierPool[g_ActiveAnimatedBarrierCount].textureId = textureId;
    return g_ActiveAnimatedBarrierCount++;
}

//----- (0048A360) -------------------------------------------------------- 100%
void Barrier_ResetDefaults(void)
{
    int i;

    for (i = 0; i < 64; ++i)
    {
        if (g_AnimatedBarrierPool[i].auxData == 0)
        {
            g_AnimatedBarrierPool[i].isActive = 1;
            g_AnimatedBarrierPool[i].stateFlags = 1;
        }
    }
}

//----- (0048A390) -------------------------------------------------------- 100%
void Barrier_TriggerOpenSequence(uint32_t barrierPoolIdx)
{
    g_AnimatedBarrierPool[barrierPoolIdx].isActive = 2;
    Map_ModifyBlockSlope(
        g_AnimatedBarrierPool[barrierPoolIdx].tileX,
        g_AnimatedBarrierPool[barrierPoolIdx].tileY,
        g_AnimatedBarrierPool[barrierPoolIdx].tileZ,
        0x40u);
    g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[barrierPoolIdx].textureId] = 0;
    Animation_ConfigureCustomSequence(
        g_AnimatedBarrierPool[barrierPoolIdx].animationFaceId,
        15,
        g_AnimatedBarrierPool[barrierPoolIdx].triggerId,
        2,
        g_AnimatedBarrierPool[barrierPoolIdx].animationSpeed);
    Animation_RegisterCallback(g_AnimatedBarrierPool[barrierPoolIdx].animationFaceId, 2, barrierPoolIdx);
}

//----- (0048A420) -------------------------------------------------------- 100%
void Barrier_TriggerCloseSequence(uint32_t barrierPoolIdx)
{
    g_AnimatedBarrierPool[barrierPoolIdx].isActive = 3;
    Animation_PortraitInitializeSequence(
        g_AnimatedBarrierPool[barrierPoolIdx].animationFaceId,
        15,
        g_AnimatedBarrierPool[barrierPoolIdx].triggerId,
        2,
        g_AnimatedBarrierPool[barrierPoolIdx].animationSpeed);
    Animation_RegisterCallback(g_AnimatedBarrierPool[barrierPoolIdx].animationFaceId, 3, barrierPoolIdx);
    g_TextureCollisionAttributeTable[g_AnimatedBarrierPool[barrierPoolIdx].textureId] = 1;
}

//----- (0048A480) -------------------------------------------------------- 100%
void Barrier_InitializeScriptState(int32_t barrierHandle, int32_t playbackType)
{
    ++g_PendingScriptBarriersCount;
    g_AnimatedBarrierPool[barrierHandle].stateFlags = 1;
    g_AnimatedBarrierPool[barrierHandle].triggerRadius = playbackType;
    g_AnimatedBarrierPool[barrierHandle].linkedSwitchObjId = -1;
    g_AnimatedBarrierPool[barrierHandle].autoCloseTimer = -1;
}

//----- (0048A4C0) --------------------------------------------------------
void Barrier_ConfigureTrigger(int poolIdx, int playbackType, int16_t switchId, int16_t closeDelay)
{
    g_AnimatedBarrierPool[poolIdx].stateFlags = 0;
    g_AnimatedBarrierPool[poolIdx].triggerRadius = playbackType;
    if (switchId > -2)
        g_AnimatedBarrierPool[poolIdx].linkedSwitchObjId = switchId;
    if (closeDelay >= -1)
        g_AnimatedBarrierPool[poolIdx].autoCloseTimer = closeDelay;
    g_AnimatedBarrierPool[poolIdx].triggerType = 2;
    ++g_PendingScriptBarriersCount;
}

//----- (0048A520) --------------------------------------------------------
void Barrier_ConfigureGateTrigger(int poolIdx, int playbackMode, int16_t switchId)
{
    g_AnimatedBarrierPool[poolIdx].stateFlags = 0;
    g_AnimatedBarrierPool[poolIdx].triggerRadius = playbackMode;
    if (switchId > -2)
        g_AnimatedBarrierPool[poolIdx].linkedSwitchObjId = switchId;
    g_AnimatedBarrierPool[poolIdx].triggerType = 5;
    ++g_PendingScriptBarriersCount;
}

//----- (0048A560) --------------------------------------------------------
void Barrier_ConfigureModelTrigger(int barrierHandle, int playbackType, int16_t switchObjId)
{
    g_AnimatedBarrierPool[barrierHandle].stateFlags = 0;
    g_AnimatedBarrierPool[barrierHandle].triggerRadius = playbackType;
    if (switchObjId > -2)
        g_AnimatedBarrierPool[barrierHandle].linkedSwitchObjId = switchObjId;
    g_AnimatedBarrierPool[barrierHandle].autoCloseTimer = -1;
    g_AnimatedBarrierPool[barrierHandle].triggerType = 3;
    ++g_PendingScriptBarriersCount;
}

//----- (0048A5B0) --------------------------------------------------------
uint8_t Barrier_WakeUp(int poolIdx)
{
    if (g_AnimatedBarrierPool[poolIdx].isActive == 3 || g_AnimatedBarrierPool[poolIdx].isActive == 2)
        return 0;
    if (!g_AnimatedBarrierPool[poolIdx].stateFlags)
        --g_PendingScriptBarriersCount;
    g_AnimatedBarrierPool[poolIdx].stateFlags = 1;
    return 1;
}

//----- (0048A5F0) --------------------------------------------------------
uint8_t Barrier_ResetState(int barrierHandle)
{
    if (g_AnimatedBarrierPool[barrierHandle].isActive == 3 || g_AnimatedBarrierPool[barrierHandle].isActive == 2)
        return 0;
    if (g_AnimatedBarrierPool[barrierHandle].stateFlags)
        ++g_PendingScriptBarriersCount;
    g_AnimatedBarrierPool[barrierHandle].stateFlags = 0;
    return 1;
}

//----- (0048A630) --------------------------------------------------------
void Barrier_DeactivateAndPlayCloseSFX(int barrierPoolIdx)
{
    g_AnimatedBarrierPool[barrierPoolIdx].isActive = 0;
    Audio_PlaySpatialWorldSFXWithoutZ(
        g_AnimatedBarrierPool[barrierPoolIdx].tileX,
        g_AnimatedBarrierPool[barrierPoolIdx].tileY,
        38);
}

//----- (0048A670) --------------------------------------------------------
void Barrier_ActivateAndPlayOpenSFX(int param_1)
{
    g_AnimatedBarrierPool[param_1].isActive = 1;
    Audio_PlaySpatialWorldSFXWithoutZ(g_AnimatedBarrierPool[param_1].tileX, g_AnimatedBarrierPool[param_1].tileY, 38);
}



/* Keep this wrapper after the implementations: earlier inline expansion
 * changes MSVC 4.2 register allocation in previously matched methods. */
//----- (0048E940) --------------------------------------------------------
int16_t Ped_IsNearLocationDefault(int16_t pedHandle, int16_t targetX, int16_t targetY)
{
    int16_t result;
    PedEntityStruct* ped;
    int32_t pedX;
    int32_t pedY;

    result = 0;
    ped = Pedestrian_GetFromId(pedHandle);
    pedX = ped->physics.worldX >> 16;
    if (pedX + 16 > targetX && pedX - 16 < targetX)
    {
        pedY = ped->physics.worldY >> 16;
        if (pedY + 16 > targetY && pedY - 16 < targetY)
            result = 1;
    }
    return result;
}
