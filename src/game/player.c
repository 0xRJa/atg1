#include "player.h"
#include "system.h"
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#include "campaign_driveby.h"
#endif
#include "vehicle.h"
#include "netplayer.h"
#include "ped.h"
#include "triggers.h"
#include "road.h"
#include "hud.h"
#include "train.h"
#include "menu.h"
#include "sound.h"
#include "game.h"
#include "radio.h"
#include "scriptobj.h"
#include "alarms.h"
#include <stdio.h>
#include "language.h"
#ifdef ATG_ENHANCEMENTS
#include "debuglog.h"
#endif

char g_ScriptPedPaletteSelection[32] =
{
  '\x95',
  '\x96',
  '\x97',
  '\x98',
  '\0',
  '\x04',
  '\x03',
  '\x05',
  '\x99',
  '\x9A',
  '\x9B',
  '\x9C',
  '\x9D',
  '\x9E',
  '\x9F',
  '\xA0',
  '\xA1',
  '\xA2',
  '\xA3',
  '\xA4',
  '\xA5',
  '\xA6',
  '\xA7',
  '\xA8',
  '\xA9',
  '\xAA',
  '\xAB',
  '\xAC',
  '\xAD',
  '\xAE',
  '\xAF',
  '\xB0'
}; // weak

char a8787[] = "8787"; // idb

char s_TextKey_Blue[] = "blue"; // idb
char s_TextKey_Red[] = "red"; // idb
char s_TextKey_Green[] = "green"; // idb
char s_TextKey_Yellow[] = "yellow"; // idb

char g_GlobalHudColorsArray[4] = { '\x04', '\x05', '\x06', '\a' };

PlayerStruct g_SessionPlayers[4];

int g_ActiveProcessingPlayerId; // idb



static __inline int16_t Player_FindWithPedHandleInline(int16_t pedHandle)
{
    int32_t playerId;
    int16_t result;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        if (g_SessionPlayers[playerId].player_ped_handle == pedHandle)
        {
            result = (int16_t)playerId;
            return result;
        }
    }
    return -1;
}

static __inline void Player_ClearHandControlsInline(int16_t playerId)
{
    g_SessionPlayers[playerId].isHandbrakePressed = 0;
    g_SessionPlayers[playerId].is_horn_taunt_pressed = 0;
}

//----- (004620E0) --------------------------------------------------------
char* UI_GetNetPlayerColorString()
{
    char* result; // eax

    switch (g_LocalPlayerId)
    {
    case 0:
        result = GetLanguageTextString(s_TextKey_Yellow);
        break;
    case 1:
        result = GetLanguageTextString(s_TextKey_Green);
        break;
    case 2:
        result = GetLanguageTextString(s_TextKey_Red);
        break;
    case 3:
        result = GetLanguageTextString(s_TextKey_Blue);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

//----- (00462140) --------------------------------------------------------
uint8_t Player_GetHudColorStyle(int playerId)
{
    return g_GlobalHudColorsArray[playerId];
}

//----- (00462150) --------------------------------------------------------
uint8_t Player_GetCharacterPalette(int32_t playerId)
{
    return g_ScriptPedPaletteSelection[4 * g_SessionPlayers[playerId].selectedCharacterIndex + playerId];
}

//----- (00462170) --------------------------------------------------------
void Game_SetActiveProcessingPlayer(int playerId)
{
    g_ActiveProcessingPlayerId = playerId;
}

//----- (00462180) --------------------------------------------------------
int Game_GetActiveProcessingPlayer()
{
    return g_ActiveProcessingPlayerId;
}

//----- (00462190) --------------------------------------------------------
int Player_IsActiveProcessingLocalPlayer()
{
    return g_LocalPlayerId == g_ActiveProcessingPlayerId;
}

//----- (004621B0) --------------------------------------------------------
int Player_IsLocalPlayer(char playerId)
{
    return playerId == g_LocalPlayerId;
}

//----- (004621D0) --------------------------------------------------------
void Player_ResetWantedPointsByPedHandle(uint16_t targetPedHandle)
{
    int8_t playerId;

    playerId = PlayerList_GetFirstId();
    if (playerId >= 0)
    {
        do
        {
            if ((uint16_t)g_SessionPlayers[playerId].player_ped_handle == targetPedHandle)
                g_SessionPlayers[playerId].wanted_points = 0;
            playerId = PlayerList_GetNextId(playerId);
        } while (playerId >= 0);
    }
}

//----- (00462220) --------------------------------------------------------
int32_t Player_AddWantedPointsByPedHandle(int16_t pedHandle, int16_t wantedPoints)
{
    int32_t result; // eax
    int32_t v3; // edx
    int32_t v4; // ecx
    int16_t v5; // ax

    for (result = PlayerList_GetFirstId(); (int8_t)result >= 0; result = PlayerList_GetNextId(v3))
    {
        v3 = (int8_t)result;
        v4 = (int8_t)result;
        if (g_SessionPlayers[v4].player_ped_handle == pedHandle)
        {
            v5 = wantedPoints + g_SessionPlayers[(int8_t)result].wanted_points;
            g_SessionPlayers[v4].wanted_points = v5;
            if (v5 > 2000)
                g_SessionPlayers[v4].wanted_points = 2000;
        }
    }
    return result;
}

//----- (00462280) --------------------------------------------------------
int16_t Player_GetWantedPointsByPedHandle(uint16_t pedHandle)
{
    int8_t playerId;

    playerId = PlayerList_GetFirstId();
    if (playerId >= 0)
    {
        do
        {
            if ((uint16_t)g_SessionPlayers[playerId].player_ped_handle == pedHandle)
                return g_SessionPlayers[playerId].wanted_points;
            playerId = PlayerList_GetNextId(playerId);
        } while (playerId >= 0);
    }
    return -1;
}

//----- (004622D0) --------------------------------------------------------
void Player_ResetWantedLevelByPedHandle(uint16_t pedId)
{
    int8_t playerId;

    playerId = PlayerList_GetFirstId();
    if (playerId >= 0)
    {
        do
        {
            if ((uint16_t)g_SessionPlayers[playerId].player_ped_handle == pedId)
                g_SessionPlayers[playerId].wantedLevel = 0;
            playerId = PlayerList_GetNextId(playerId);
        } while (playerId >= 0);
    }
}

//----- (00462320) --------------------------------------------------------
bool Player_IsAnyPlayerInHighPursuit()
{
    int8_t playerId;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        if (g_SessionPlayers[playerId].wantedLevel > 2)
            return true;
    }
    return false;
}

//----- (00462360) --------------------------------------------------------
void Player_SetWantedLevelByPedHandle(uint16_t pedHandle, int wantedLevel)
{
    int8_t playerId;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId)) /**/
        if ((uint16_t)g_SessionPlayers[playerId].player_ped_handle == pedHandle)
            g_SessionPlayers[playerId].wantedLevel = wantedLevel;
}

//----- (004623B0) --------------------------------------------------------
int32_t Player_GetWantedLevelByPedHandle(int16_t pedHandle)
{
    int8_t playerId;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        if (g_SessionPlayers[playerId].player_ped_handle == pedHandle)
            return g_SessionPlayers[playerId].wantedLevel;
    }
    return 5;
}

//----- (00462400) --------------------------------------------------------
int32_t Player_GetWantedLevel(int32_t playerId)
{
    return g_SessionPlayers[playerId].wantedLevel;
}

//----- (00462420) --------------------------------------------------------
int16_t Player_GetWantedPoints(int32_t playerId)
{
    return g_SessionPlayers[playerId].wanted_points;
}

//----- (00462440) --------------------------------------------------------
void Player_CycleWeaponBackward(int32_t a1)
{
    int32_t current_weapon_slot; // ecx
    int32_t v2; // eax

    current_weapon_slot = g_SessionPlayers[a1].current_weapon_slot;
    if (g_SessionPlayers[a1].weapon_slots[current_weapon_slot - 1] != 100)
    {
        v2 = 0;
        if (!current_weapon_slot)
            current_weapon_slot = 5;
        do
        {
            --current_weapon_slot;
            if (!current_weapon_slot)
            {
                g_SessionPlayers[a1].current_weapon_slot = 0;
                goto LABEL_8;
            }
            if (g_SessionPlayers[a1].weapon_slots[current_weapon_slot - 1] > 0)
            {
                g_SessionPlayers[a1].current_weapon_slot = current_weapon_slot;
                goto LABEL_8;
            }
            goto LABEL_9;
        LABEL_8:
            v2 = 1;
        LABEL_9:
            ;
        } while (!v2);
        Ped_SetEquipedWeaponType(g_SessionPlayers[a1].player_ped_handle, g_SessionPlayers[a1].current_weapon_slot);
    }
}

//----- (004624B0) --------------------------------------------------------
int Player_GetCurrentWeapon(int playerId)
{
    return g_SessionPlayers[playerId].current_weapon_slot;
}

//----- (004624D0) --------------------------------------------------------
uint8_t Player_GetWeaponAmmo(int playerId, int weaponType)
{
    return g_SessionPlayers[playerId].weapon_slots[weaponType - 1];
}

//----- (004624F0) --------------------------------------------------------
void Player_AddWeaponAmmo(int32_t playerId, int32_t weaponId, uint8_t ammoPayload)
{
    uint8_t ammo;
    uint8_t newAmmo;

    ammo = g_SessionPlayers[playerId].weapon_slots[weaponId - 1];
    if (ammo != 100)
    {
        newAmmo = ammo + ammoPayload;
        g_SessionPlayers[playerId].weapon_slots[weaponId - 1] = newAmmo;
        if (newAmmo > 99)
            g_SessionPlayers[playerId].weapon_slots[weaponId - 1] = 99;
        if (weaponId == 2)
            g_SessionPlayers[playerId].machinegun_burst_counter = 5;
        if (weaponId == 4)
            g_SessionPlayers[playerId].flamethrower_stream_scale = 5;
        if (g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1] != 100)
        {
            g_SessionPlayers[playerId].current_weapon_slot = weaponId;
            Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, weaponId);
        }
    }
}

//----- (00462570) --------------------------------------------------------
void Player_StartKillFrenzy(int32_t playerId, int32_t weaponId, int32_t targetKillsCount)
{
    Audio_SetDefaultAmbientVolumes(3);
    g_SessionPlayers[playerId].backup_weapon_slot_cache = g_SessionPlayers[playerId].current_weapon_slot;
    g_SessionPlayers[playerId].frenzy_backup_subframe = g_SessionPlayers[playerId].machinegun_burst_counter;
    g_SessionPlayers[playerId].frenzy_backup_ammo = g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1];
    g_SessionPlayers[playerId].frenzy_backup_seconds = g_SessionPlayers[playerId].flamethrower_stream_scale;
    g_SessionPlayers[playerId].weapon_slots[weaponId - 1] = 100;

    g_SessionPlayers[playerId].frenzy_kills_remaining = targetKillsCount;
    g_SessionPlayers[playerId].current_weapon_slot = weaponId;
    Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, weaponId);
}

//----- (00462600) --------------------------------------------------------
int16_t Player_GetFrenzyKillsRemaining(int16_t playerId)
{
    return g_SessionPlayers[playerId].frenzy_kills_remaining;
}

//----- (00462620) --------------------------------------------------------
void Player_RestoreInventoryAfterFrenzy(int playerId)
{
    int v1; // edi
    int v2; // ebx
    int current_weapon_slot; // ebp

    v1 = 0;
    v2 = playerId;
    do
    {
        if (g_SessionPlayers[v2].weapon_slots[v1] == 100)
        {
            g_SessionPlayers[v2].weapon_slots[v1] = 0;
            g_SessionPlayers[playerId].frenzy_kills_remaining = 0;
            g_SessionPlayers[playerId].current_weapon_slot = g_SessionPlayers[playerId].backup_weapon_slot_cache;
            g_SessionPlayers[playerId].machinegun_burst_counter = g_SessionPlayers[playerId].frenzy_backup_subframe;
            g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1] = g_SessionPlayers[playerId].frenzy_backup_ammo;
            g_SessionPlayers[playerId].flamethrower_stream_scale = g_SessionPlayers[playerId].frenzy_backup_seconds;
            current_weapon_slot = g_SessionPlayers[playerId].current_weapon_slot;
            Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, current_weapon_slot);
            if (current_weapon_slot)
            {
                if (!g_SessionPlayers[v2].weapon_slots[current_weapon_slot - 1])
                    Player_CycleWeaponBackward(playerId);
            }
        }
        ++v1;
    } while (v1 < 4);
}

static __inline void Player_SelectFallbackWeaponInline(PlayerStruct* player)
{
    uint8_t firstAmmo;
    if (!player->weapon_slots[player->current_weapon_slot - 1])
    {
        firstAmmo = player->weapon_slots[0];
        player->current_weapon_slot = 1;
        if (!firstAmmo)
            player->current_weapon_slot = 0;
        Ped_SetEquipedWeaponType(
            player->player_ped_handle,
            player->current_weapon_slot);
    }
}

//----- (004626D0) --------------------------------------------------------
void Player_ProcessAmmoConsumption(int32_t playerId)
{
    uint8_t ammo;
    uint8_t* pAmmo;
    int32_t weaponSlot;

    weaponSlot = g_SessionPlayers[playerId].current_weapon_slot;
    pAmmo = &g_SessionPlayers[playerId].weapon_slots[weaponSlot - 1];
    ammo = *pAmmo;
    if (ammo != 100)
    {
        if (ammo)
        {
            if (weaponSlot == 2)
            {
                if (!--g_SessionPlayers[playerId].machinegun_burst_counter)
                {
                    g_SessionPlayers[playerId].machinegun_burst_counter = 5;
                    --g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1];
                }
            }
            else if (weaponSlot == 4)
            {
                if (!--g_SessionPlayers[playerId].flamethrower_stream_scale)
                {
                    g_SessionPlayers[playerId].flamethrower_stream_scale = 5;
                    --g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1];
                }
            }
            else
            {
                *pAmmo = ammo - 1;
            }
        }
        Player_SelectFallbackWeaponInline(&g_SessionPlayers[playerId]);
    }
}

//----- (004627B0) --------------------------------------------------------
void Player_SetSteeringForceByPedHandle(int32_t pedHandle, int16_t steeringForce)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    g_SessionPlayers[playerId].steeringTargetForce = steeringForce;
}

//----- (00462800) --------------------------------------------------------
int16_t Player_GetSteeringForceByPedHandle(int32_t pedId)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedId);
    return g_SessionPlayers[playerId].steeringTargetForce;
}

//----- (00462850) -------------------------------------------------------- 100%
void Player_LinkPedestrian(int playerIdx, int16_t pedHandle)
{
    g_SessionPlayers[playerIdx].player_ped_handle = pedHandle;
    Ped_SetPersistenceTier(pedHandle, 8);
#ifdef ATG_ENHANCEMENTS
    GameMode_ApplySpawnHearts(playerIdx);
#endif
}

//----- (00462880) --------------------------------------------------------
int16_t Player_GetPedHandle(int playerId)
{
    return g_SessionPlayers[playerId].player_ped_handle;
}

//----- (004628A0) --------------------------------------------------------
void Player_GetHudRenderPointers(
    int32_t playerIdx,
    char** ppScoreStr,
    int16_t** ppScrollOffsets,
    char** ppLivesStr)
{
    *ppScoreStr = g_SessionPlayers[playerIdx].hud_string_score;
    *ppScrollOffsets = g_SessionPlayers[playerIdx].score_digit_offsets;
    *ppLivesStr = g_SessionPlayers[playerIdx].hud_string_lives;
}

//----- (004628E0) --------------------------------------------------------
void Player_AddScore(
    int playerIdx,
    int baseScore,
    int worldX,
    int worldY,
    int worldZ,
    int16_t showFloatingScore)
{
    int v6; // eax

    v6 = g_SessionPlayers[playerIdx].currentScore + baseScore * g_SessionPlayers[playerIdx].scoreMultiplier;
    g_SessionPlayers[playerIdx].currentScore = v6;
    if (v6 > 999999999)
        g_SessionPlayers[playerIdx].currentScore = 999999999;
    if (showFloatingScore)
        HUD_QueueFloatingScoreText(
            worldX,
            worldY,
            worldZ,
            baseScore * g_SessionPlayers[playerIdx].scoreMultiplier,
            playerIdx);
}

//----- (00462960) --------------------------------------------------------
void Player_DeductScore(int32_t playerId, int32_t score)
{
    int32_t balance;
    int32_t* p_currentScore; // edx

    p_currentScore = &g_SessionPlayers[playerId].currentScore;
    balance = *p_currentScore - score;
    *p_currentScore = balance;
    if (balance < 0)
        *p_currentScore = 0;
}

//----- (00462990) --------------------------------------------------------
uint8_t Player_GetKeepWeaponsPerk(int playerId)
{
    return g_SessionPlayers[playerId].keep_weapons_perk;
}

//----- (004629B0) --------------------------------------------------------
void Player_SetKeepWeaponsTrue(int playerId)
{
    g_SessionPlayers[playerId].keep_weapons_perk = 1;
}

//----- (004629D0) --------------------------------------------------------
void Player_AwardScoreEvent(
    int32_t playerIdx,
    ScoreEventType scoreType,
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t showOnHud,
    int32_t comboContext)
{
    int32_t i;
    int32_t comboCount;
    int32_t multiplier;
    bool scored;

    scored = false;
    switch (comboContext)
    {
    case 2:
        multiplier = 3;
        break;
    case 3:
        multiplier = 10;
        break;
    case 4:
        multiplier = 7;
        break;
    case 5:
        multiplier = 2;
        break;
    case 6:
        multiplier = 2;
        break;
    case 7:
        multiplier = 10;
        break;
    case 8:
        multiplier = 10;
        break;
    default:
        multiplier = 1;
        break;
    }
    if (g_SessionPlayers[playerIdx].lastScoreEventType == scoreType)
        ++g_SessionPlayers[playerIdx].currentComboCount;
    else
    {
        g_SessionPlayers[playerIdx].lastScoreEventType = scoreType;
        g_SessionPlayers[playerIdx].currentComboCount = 1;
    }
    g_SessionPlayers[playerIdx].comboExpiryTimer = 13;
    comboCount = g_SessionPlayers[playerIdx].currentComboCount;
    if (scoreType != SCORE_PED_KILL_DEFAULT)
    {
        for (i = comboCount - 1; i > 0; i--)
            multiplier *= 2;
        if (multiplier > 1)
            comboCount = multiplier;
    }
    else
    {
        multiplier *= comboCount;
        comboCount = multiplier;
    }
    switch (scoreType)
    {
    case SCORE_PED_KILL_DEFAULT:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_SPECIAL_02:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 1000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 1000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_TIER_02:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_TIER_06:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_REMAP_14:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 500 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 500 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_06:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 150 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 150 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_GOURANGA_STRIKE:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        if (g_SessionPlayers[playerIdx].currentComboCount == 7)
        {
            g_SessionPlayers[playerIdx].currentScore += 12300 * g_SessionPlayers[playerIdx].scoreMultiplier;
            if (g_SessionPlayers[playerIdx].currentScore > 999999999)
                g_SessionPlayers[playerIdx].currentScore = 999999999;
            if (showOnHud)
                HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 12300 * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
            HUD_TriggerSubtitleWrapped(GetLanguageTextString(a8787));
        }
        break;
    case SCORE_PED_KILL_REMAP_17:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_REMAP_GROUP_09:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_SPECIAL_0A:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_0B:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_REMAP_22:
        scored = true;
        g_SessionPlayers[playerIdx].currentScore += 5000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 5000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_PED_KILL_REMAP_30:
        scored = true;
        Player_AddScore(playerIdx, 500 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_PED_KILL_REMAP_36:
        scored = true;
        Player_AddScore(playerIdx, 100 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_EVENT_0F:
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_10:
        g_SessionPlayers[playerIdx].currentScore += 10 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 10 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_11:
        g_SessionPlayers[playerIdx].currentScore += 10 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 10 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_12:
        g_SessionPlayers[playerIdx].currentScore += 150 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 150 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_VEHICLE_DESTROY_DEFAULT:
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_15:
        g_SessionPlayers[playerIdx].currentScore += 1000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 1000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_16:
        g_SessionPlayers[playerIdx].currentScore += 0;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 0, playerIdx);
        break;
    case SCORE_EVENT_17:
        g_SessionPlayers[playerIdx].currentScore += 0;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 0, playerIdx);
        break;
    case SCORE_EVENT_18:
        comboCount = 10 * g_SessionPlayers[playerIdx].stunt_air_time_ticks;
        g_SessionPlayers[playerIdx].currentScore += comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_19:
        g_SessionPlayers[playerIdx].currentScore += 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 10000 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_1A:
        g_SessionPlayers[playerIdx].currentScore += 20 * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 20 * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_1B:
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_VEHICLE_ACQUIRE_DEFAULT:
        g_SessionPlayers[playerIdx].currentScore += 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 100 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_1D:
        Player_AddScore(playerIdx, 50 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODELS_03_29:
        Player_AddScore(playerIdx, 100 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODEL_2B:
        Player_AddScore(playerIdx, 50 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODEL_23:
        Player_AddScore(playerIdx, 250 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODELS_09_0B_0C:
        Player_AddScore(playerIdx, 100 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODELS_05_0F_10:
        Player_AddScore(playerIdx, 200 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODELS_04_20:
        Player_AddScore(playerIdx, 250 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_ACQUIRE_MODEL_2A:
        Player_AddScore(playerIdx, 150 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_SCANNER_INCIDENT_06:
        Player_AddScore(playerIdx, 1000 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_EVENT_26:
        Player_AddScore(playerIdx, 100 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_EVENT_27:
        Player_AddScore(playerIdx, 100 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_VEHICLE_DESTROY_MODELS_04_20:
        g_SessionPlayers[playerIdx].currentScore += 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_VEHICLE_DESTROY_MODEL_05:
        g_SessionPlayers[playerIdx].currentScore += 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_VEHICLE_DESTROY_MODEL_2A:
        g_SessionPlayers[playerIdx].currentScore += 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier;
        if (g_SessionPlayers[playerIdx].currentScore > 999999999)
            g_SessionPlayers[playerIdx].currentScore = 999999999;
        if (showOnHud)
            HUD_QueueFloatingScoreText(worldX, worldY, worldZ, 300 * comboCount * g_SessionPlayers[playerIdx].scoreMultiplier, playerIdx);
        break;
    case SCORE_EVENT_2B:
        Player_AddScore(playerIdx, 500000 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    case SCORE_EVENT_2D:
        Player_AddScore(playerIdx, 1000 * comboCount, worldX, worldY, worldZ, showOnHud);
        break;
    default:
        Player_AddScore(playerIdx, 100, worldX, worldY, worldZ, showOnHud);
        break;
    }
    if (scored && g_LocalPlayerId == playerIdx)
    {
        /* retail inlines Player_HasInfiniteAmmo (00465D70) here, which indexes with (int16_t)playerId */
        if (g_SessionPlayers[(int16_t)playerIdx].missionTimer == -1)
        {
            i = 0;
            while (g_SessionPlayers[playerIdx].weapon_slots[i] != 100)
            {
                if (++i >= 4)
                    return;
            }
        }
        Audio_UpdateAmbientCitySounds();
    }
}

char aKillBy[] = "kill-by"; // idb

char aYouKill[] = "you-kill"; // idb

char s_LanguageKey_4003[5] = "4003";

char s_LanguageKey_4004[] = "4004"; // idb

char g_PlayerSystemInitializedFlag;

TrackingTargetContext g_PlayerFallbackContextProxy;

//----- (00463B50) --------------------------------------------------------
int16_t Player_GetHistoricalCrimeCount(int playerIdx, CrimeType crimeType)
{
    return g_SessionPlayers[playerIdx].historical_crime_stats[crimeType];
}

//----- (00463B70) --------------------------------------------------------
int16_t Player_GetCrimeCount(int playerId, int crimeId)
{
    return g_SessionPlayers[playerId].session_crime_stats[crimeId];
}

//----- (00463B90) --------------------------------------------------------
void Player_SetAllCrimeCountersZero(int playerId)
{
    int16_t* session_crime_stats; // eax

    session_crime_stats = g_SessionPlayers[playerId].session_crime_stats;
    *(int*)session_crime_stats = 0;
    *((int*)session_crime_stats + 1) = 0;
    *((int*)session_crime_stats + 2) = 0;
    *((int*)session_crime_stats + 3) = 0;
    *((int*)session_crime_stats + 4) = 0;
}

//----- (00463C10) --------------------------------------------------------
void Player_SetOccupiedVehicleId(int playerId, int vehicleId)
{
    g_SessionPlayers[playerId].occupiedVehicleId = vehicleId;
}

//----- (00463C30) --------------------------------------------------------
bool Player_IsVehiclePlayerControlled(int vehicleId)
{
    char i; // al

    for (i = PlayerList_GetFirstId(); ; i = PlayerList_GetNextId(i))
    {
        if (i < 0)
            return 0;
        if (g_SessionPlayers[i].occupiedVehicleId == vehicleId)
            break;
    }
    return 1;
}

//----- (00463C70) --------------------------------------------------------
bool Player_IsVehicleOccupied(int vehicleIdx)
{
    int16_t i; // ax

    if (!g_PlayerSystemInitializedFlag)
        return 0;
    for (i = PlayerList_GetFirstId(); ; i = PlayerList_GetNextId(i))
    {
        if (i < 0)
            return 0;
        if (g_SessionPlayers[i].player_ped_handle - vehicleIdx == 200)
            break;
    }
    return 1;
}

//----- (00463CC0) --------------------------------------------------------
bool Player_IsEnteringVehicle(int32_t vehicleId)
{
    int16_t FirstId; // ax
    int32_t v3; // ecx
    int32_t v5; // edx

    if (!g_PlayerSystemInitializedFlag)
        return 0;
    FirstId = PlayerList_GetFirstId();
    if (FirstId >= 0)
    {
        do
        {
            v3 = FirstId;
            v5 = g_SessionPlayers[v3].current_interaction.state;
            if (!v5 && g_SessionPlayers[v3].current_interaction.poolIdx == vehicleId)
                return 1;
            FirstId = PlayerList_GetNextId(v3);

        } while (FirstId >= 0);
    }
    return 0;
}

//----- (00463D20) --------------------------------------------------------
void Player_TickOdometerAnimations()
{
    int8_t id;
    int16_t digit;

    /* each HUD score digit rolls towards the target score */
    for (id = PlayerList_GetFirstId(); id >= 0; id = PlayerList_GetNextId(id))
    {
        sprintf(g_SessionPlayers[id].hud_string_target_score, "%09d", g_SessionPlayers[id].currentScore);
        for (digit = 0; digit < 9; digit++)
        {
            if (g_SessionPlayers[id].hud_string_target_score[digit] != g_SessionPlayers[id].hud_string_score[digit]
                || g_SessionPlayers[id].score_digit_offsets[digit])
            {
                g_SessionPlayers[id].score_digit_offsets[digit] += 2;
                if (g_SessionPlayers[id].score_digit_offsets[digit] >= 16)
                {
                    if (g_SessionPlayers[id].hud_string_score[digit] < '9')
                        g_SessionPlayers[id].hud_string_score[digit]++;
                    else
                        g_SessionPlayers[id].hud_string_score[digit] = '0';
                    g_SessionPlayers[id].score_digit_offsets[digit] = 0;
                }
            }
        }
        sprintf(g_SessionPlayers[id].hud_string_lives, "%02d", g_SessionPlayers[id].scoreMultiplier);
    }
}


//----- (00463E00) --------------------------------------------------------
int Player_GetScore(int playerId)
{
    return g_SessionPlayers[playerId].currentScore;
}

//----- (00463E20) --------------------------------------------------------
void Player_SelectCharacter(int playerId, char* characterName, uint8_t playerIndex)
{
    strcpy(g_SessionPlayers[playerId].playerName, characterName);
    g_SessionPlayers[playerId].selectedCharacterIndex = playerIndex;
}

//----- (00463E70) --------------------------------------------------------
char* Player_GetPlayerName(int playerIndex)
{
    return g_SessionPlayers[playerIndex].playerName;
}

//----- (00463E90) --------------------------------------------------------
uint8_t Player_GetSelectedCharacter(int param_1)
{
    return g_SessionPlayers[param_1].selectedCharacterIndex;
}

//----- (00463EB0) --------------------------------------------------------
char* ActivePlayer_GetProcessingPlayerName()
{
    return g_SessionPlayers[g_ActiveProcessingPlayerId].playerName;
}

//----- (00463ED0) --------------------------------------------------------
MapRect* Player_GetViewBoundsPtr(int playerId)
{
    return &g_SessionPlayers[playerId].view_bounds;
}

//----- (00463EF0) --------------------------------------------------------
void Player_SetLastVehicleParams(int playerId, VehicleInteractionState interactionState, int lastVehiclePoolIndex)
{
    int v3; // ecx

    v3 = playerId;
    g_SessionPlayers[v3].last_interaction.state = interactionState;
    g_SessionPlayers[v3].last_interaction.poolIdx = lastVehiclePoolIndex;
}

//----- (00463F20) --------------------------------------------------------
void Player_SetTargetVehicleParams(int playerId, VehicleInteractionState interactionState, int vehiclePoolIndex)
{
    int v3; // ecx

    v3 = playerId;
    g_SessionPlayers[v3].current_interaction.state = interactionState;
    g_SessionPlayers[v3].current_interaction.poolIdx = vehiclePoolIndex;
}

//----- (00463F50) --------------------------------------------------------
void Player_WarpToCoordinates(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t playerIdx)
{
    int32_t v4; // ecx

    v4 = playerIdx;
    g_SessionPlayers[v4].current_interaction.state = VINTERACTION_STATE_COORDINATES_03;
    g_SessionPlayers[v4].current_interaction.poolIdx = 0;
    g_SessionPlayers[v4].world_pos_x = worldX;
    g_SessionPlayers[v4].world_pos_y = worldY;
    g_SessionPlayers[v4].world_pos_z = worldZ;
}

//----- (00463FA0) --------------------------------------------------------
void Player_SetWorldXYZ(int worldX, int worldY, int worldZ, int playerId)
{
    int v4; // ecx

    v4 = playerId;
    g_SessionPlayers[v4].current_interaction.state = VINTERACTION_STATE_COORDINATES_04;
    g_SessionPlayers[v4].current_interaction.poolIdx = 0;
    g_SessionPlayers[v4].world_pos_x = worldX;
    g_SessionPlayers[v4].world_pos_y = worldY;
    g_SessionPlayers[v4].world_pos_z = worldZ;
}

//----- (00463FF0) --------------------------------------------------------
TrackingTargetContext* Player_GetAttachmentData(int32_t playerId)
{
    TrackingTargetContext* result = 0; // eax

    switch (g_SessionPlayers[playerId].current_interaction.state)
    {
    case VINTERACTION_STATE_DRIVING:
        result = Vehicle_GetTrackingFromVehicle(g_SessionPlayers[playerId].current_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_IN_TRAIN:
        result = Train_Vehicle_GetTrackingFromTrain(g_SessionPlayers[playerId].current_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_ON_FOOT:
        result = Ped_GetTrackingFromPed(g_SessionPlayers[playerId].current_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_COORDINATES_03:
    case VINTERACTION_STATE_COORDINATES_04:
        result = &g_PlayerFallbackContextProxy;
        result->current_speed = 0;
        result->world_pos_x = g_SessionPlayers[playerId].world_pos_x;
        result->world_pos_y = g_SessionPlayers[playerId].world_pos_y;
        result->world_pos_z_delta = g_SessionPlayers[playerId].world_pos_z;
        break;
    case VINTERACTION_STATE_TrackingFromScript:
        result = ActiveScript_GetTrackingFromScript();
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 290, g_SessionPlayers[playerId].current_interaction.state);
    }
    return result;
}

//----- (004640D0) --------------------------------------------------------
TrackingTargetContext* Player_ResolveTrackingContext(int32_t playerId)
{
    TrackingTargetContext* result = 0; // eax

    switch (g_SessionPlayers[playerId].current_interaction.state)
    {
    case VINTERACTION_STATE_DRIVING:
    case VINTERACTION_STATE_IN_TRAIN:
    case VINTERACTION_STATE_ON_FOOT:
    case VINTERACTION_STATE_TrackingFromScript:
        result = Player_GetAttachmentData(playerId);
        break;
    case VINTERACTION_STATE_COORDINATES_03:
    case VINTERACTION_STATE_COORDINATES_04:
        /* Retail 0046411A starts the nested lookup with a null result. */
        result = 0;
        switch (g_SessionPlayers[playerId].last_interaction.state)
        {
        case VINTERACTION_STATE_DRIVING:
            result = Vehicle_GetTrackingFromVehicle(g_SessionPlayers[playerId].last_interaction.poolIdx);
            break;
        case VINTERACTION_STATE_IN_TRAIN:
            result = Train_Vehicle_GetTrackingFromTrain(g_SessionPlayers[playerId].last_interaction.poolIdx);
            break;
        case VINTERACTION_STATE_ON_FOOT:
            result = Ped_GetTrackingFromPed(g_SessionPlayers[playerId].last_interaction.poolIdx);
            break;
        case VINTERACTION_STATE_TrackingFromScript:
            result = ActiveScript_GetTrackingFromScript();
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 291, g_SessionPlayers[playerId].last_interaction.state);
        }
        return result;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 450, g_SessionPlayers[playerId].current_interaction.state);
    }
    return result;
}

static __inline bool Player_HasStandardCameraAspectInline(int32_t width, int32_t height)
{
    return 3 * width == 4 * height;
}

//----- (004641C0) --------------------------------------------------------
TrackingTargetContext* Player_ResolveLastValidTrackingContext(int32_t playerId)
{
    TrackingTargetContext* result = 0; // eax

    switch (g_SessionPlayers[playerId].last_interaction.state)
    {
    case VINTERACTION_STATE_DRIVING:
        result = Vehicle_GetTrackingFromVehicle(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_IN_TRAIN:
        result = Train_Vehicle_GetTrackingFromTrain(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_ON_FOOT:
        result = Ped_GetTrackingFromPed(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_TrackingFromScript:
        result = ActiveScript_GetTrackingFromScript();
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 291, g_SessionPlayers[playerId].last_interaction.state);
    }
    return result;
}

//----- (00464260) --------------------------------------------------------
VehicleInteractionState Player_GetVehicleInteractionState(int playerId)
{
    return g_SessionPlayers[playerId].current_interaction.state;
}

//----- (00464280) -------------------------------------------------------- 100%
int16_t Player_GetTargetVehiclePoolIndex(int32_t playerId)
{
    return g_SessionPlayers[playerId].current_interaction.poolIdx;
}

//----- (004642A0) --------------------------------------------------------
VehicleInteractionState Player_GetLastVehicleInteractionState(int playerId)
{
    return g_SessionPlayers[playerId].last_interaction.state;
}

//----- (004642C0) --------------------------------------------------------
int16_t Player_GetLastVehiclePoolIndex(int playerId)
{
    return g_SessionPlayers[playerId].last_interaction.poolIdx;
}

//----- (004642E0) --------------------------------------------------------
void Player_CacheActiveInteraction(int32_t player_id)
{
    enum VehicleInteractionState state; // eax

    state = g_SessionPlayers[player_id].current_interaction.state;
    if (state != VINTERACTION_STATE_COORDINATES_03 && state != VINTERACTION_STATE_COORDINATES_04)
    {
        g_SessionPlayers[player_id].last_interaction.state = state;
        g_SessionPlayers[player_id].last_interaction.poolIdx = g_SessionPlayers[player_id].current_interaction.poolIdx;
    }
}

//----- (00464320) --------------------------------------------------------
void Player_RestoreCachedInteraction(int32_t playerId)
{
    int32_t v1; // ecx

    v1 = playerId;
    g_SessionPlayers[v1].current_interaction.state = g_SessionPlayers[playerId].last_interaction.state;
    g_SessionPlayers[v1].current_interaction.poolIdx = g_SessionPlayers[playerId].last_interaction.poolIdx;
}

//----- (00464350) --------------------------------------------------------
void Player_PickupAddScoreMultiplier(int16_t playerId, int16_t multiplier)
{
    g_SessionPlayers[playerId].scoreMultiplier += multiplier;
}

//----- (00464370) --------------------------------------------------------
uint32_t Player_GetScoreMultiplier(int16_t playerId)
{
    return g_SessionPlayers[playerId].scoreMultiplier;
}

//----- (00464390) --------------------------------------------------------
void Player_AddLife(char playerId)
{
    uint8_t* p_lives_count; // eax
    uint8_t v2; // cl

    p_lives_count = &g_SessionPlayers[playerId].lives_count;
    v2 = *p_lives_count;
    if (*p_lives_count != 99 && v2 != 255)
        *p_lives_count = v2 + 1;
}

//----- (004643C0) --------------------------------------------------------
uint8_t Player_GetLivesCount(char a1)
{
    return g_SessionPlayers[a1].lives_count;
}

static __inline void Player_RestoreFrenzyWeaponSlotInline(int32_t playerId, int32_t weaponSlot)
{
    int32_t equippedWeapon;
    if (g_SessionPlayers[playerId].weapon_slots[weaponSlot] == 100)
    {
        g_SessionPlayers[playerId].weapon_slots[weaponSlot] = 0;
        g_SessionPlayers[playerId].frenzy_kills_remaining = 0;
        g_SessionPlayers[playerId].current_weapon_slot = g_SessionPlayers[playerId].backup_weapon_slot_cache;
        g_SessionPlayers[playerId].machinegun_burst_counter = g_SessionPlayers[playerId].frenzy_backup_subframe;
        g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1] = g_SessionPlayers[playerId].frenzy_backup_ammo;
        g_SessionPlayers[playerId].flamethrower_stream_scale = g_SessionPlayers[playerId].frenzy_backup_seconds;
        equippedWeapon = g_SessionPlayers[playerId].current_weapon_slot;
        Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, equippedWeapon);
        if (equippedWeapon)
        {
            if (!g_SessionPlayers[playerId].weapon_slots[equippedWeapon - 1])
                Player_CycleWeaponBackward(playerId);
        }
    }
}

//----- (004643E0) --------------------------------------------------------
bool Player_ProcessDeathOrArrestSequence(int8_t playerId)
{
    char* LanguageTextString; // eax
    int32_t weaponSlot; // ebx
    int8_t lives_count; // al

    Audio_SetDefaultAmbientVolumes(12);
    if (g_LocalPlayerId == playerId)
    {
        LanguageTextString = GetLanguageTextString(s_LanguageKey_4004);
        HUD_TriggerVoiceSubtitle_Wrapped(LanguageTextString);
    }
    for (weaponSlot = 0; weaponSlot < 4; ++weaponSlot)
    {
        Player_RestoreFrenzyWeaponSlotInline(playerId, weaponSlot);
    }
    if (g_SessionPlayers[playerId].is_arrest_locked_time)
    {
        g_SessionPlayers[playerId].is_arrest_locked_time = 0;
        Pedestrian_SetSurrenderLockState(Pedestrian_GetFromId(g_SessionPlayers[playerId].player_ped_handle), 0);
    }
    if (g_SessionPlayers[playerId].is_invincible)
    {
        g_SessionPlayers[playerId].is_invincible = 0;
        Pedestrian_SetRunSpeed(Pedestrian_GetFromId(g_SessionPlayers[playerId].player_ped_handle), 0);
    }
    g_SessionPlayers[playerId].missionTimer = -1;
    memset(g_SessionPlayers[playerId].weapon_slots, 0, sizeof(g_SessionPlayers[playerId].weapon_slots));
    g_SessionPlayers[playerId].current_weapon_slot = 0;
    Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, 0);
    Radio_KillScannerAndClearWantedState(g_SessionPlayers[playerId].player_ped_handle);
    lives_count = g_SessionPlayers[playerId].lives_count;
    if (lives_count > 0)
    {
        g_SessionPlayers[playerId].lives_count = lives_count - 1;
        return 1;
    }
    return lives_count == -1;
}


static __inline void Player_ClearTimedEffects(int16_t playerId)
{
    if (g_SessionPlayers[playerId].is_arrest_locked_time)
    {
        g_SessionPlayers[playerId].is_arrest_locked_time = 0;
        Pedestrian_SetSurrenderLockState(Pedestrian_GetFromId(g_SessionPlayers[playerId].player_ped_handle), 0);
    }
    if (g_SessionPlayers[playerId].is_invincible)
    {
        g_SessionPlayers[playerId].is_invincible = 0;
        Pedestrian_SetRunSpeed(Pedestrian_GetFromId(g_SessionPlayers[playerId].player_ped_handle), 0);
    }
    g_SessionPlayers[playerId].missionTimer = -1;
}

static __inline void Player_ApplyDeathPenaltyAndResetInline(int32_t playerId)
{
    int32_t weaponSlot; // edi
    int32_t equippedWeapon; // ebp
    uint16_t scoreMultiplier; // ax

    for (weaponSlot = 0; weaponSlot < 4; ++weaponSlot)
    {
        if (g_SessionPlayers[playerId].weapon_slots[weaponSlot] == 100)
        {
            g_SessionPlayers[playerId].weapon_slots[weaponSlot] = 0;
            g_SessionPlayers[playerId].frenzy_kills_remaining = 0;
            g_SessionPlayers[playerId].current_weapon_slot = g_SessionPlayers[playerId].backup_weapon_slot_cache;
            g_SessionPlayers[playerId].machinegun_burst_counter = g_SessionPlayers[playerId].frenzy_backup_subframe;
            g_SessionPlayers[playerId].weapon_slots[g_SessionPlayers[playerId].current_weapon_slot - 1] = g_SessionPlayers[playerId].frenzy_backup_ammo;
            g_SessionPlayers[playerId].flamethrower_stream_scale = g_SessionPlayers[playerId].frenzy_backup_seconds;
            equippedWeapon = g_SessionPlayers[playerId].current_weapon_slot;
            Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, equippedWeapon);
            if (equippedWeapon)
            {
                if (!g_SessionPlayers[playerId].weapon_slots[equippedWeapon - 1])
                    Player_CycleWeaponBackward(playerId);
            }
        }
    }
    g_SessionPlayers[(int16_t)playerId].missionTimer = -1;
    if (g_SessionPlayers[playerId].keep_weapons_perk)
    {
        g_SessionPlayers[playerId].keep_weapons_perk = 0;
    }
    else
    {
#ifdef ATG_ENHANCEMENTS
        if (GameMode_IsModern())
        {
            if (g_SessionPlayers[(int16_t)playerId].scoreMultiplier > 1)
                g_SessionPlayers[(int16_t)playerId].scoreMultiplier =
                    (uint16_t)(g_SessionPlayers[(int16_t)playerId].scoreMultiplier - 1);
        }
        else
#endif
        {
            scoreMultiplier = g_SessionPlayers[(int16_t)playerId].scoreMultiplier >> 1;
            g_SessionPlayers[(int16_t)playerId].scoreMultiplier = scoreMultiplier;
            if (!scoreMultiplier)
                g_SessionPlayers[(int16_t)playerId].scoreMultiplier = 1;
        }
        Player_ClearTimedEffects((int16_t)playerId);
        memset(g_SessionPlayers[playerId].weapon_slots, 0, sizeof(g_SessionPlayers[playerId].weapon_slots));
        g_SessionPlayers[playerId].current_weapon_slot = 0;
        Ped_SetEquipedWeaponType(g_SessionPlayers[playerId].player_ped_handle, 0);
    }
}

/* Retail 00463BE2/00463BFD compare each signed word against 0x8000.
 * Keep the bound as a helper argument so MSVC 4.2 retains those checks. */
static __inline void Player_IncrementCrimeCounter(int16_t* counter, int32_t limit)
{
    if (*counter < limit)
        ++*counter;
}

//----- (00464570) --------------------------------------------------------
void Player_ApplyDeathPenaltyAndReset(int32_t playerId)
{
    Player_ApplyDeathPenaltyAndResetInline(playerId);
}

//----- (004646F0) --------------------------------------------------------
void SetPlayerSystemNotInitialized()
{
    g_PlayerSystemInitializedFlag = 0;
}



static __inline void Player_ResetInputState(int16_t playerId)
{
    g_SessionPlayers[playerId].is_throttle_active = 0;
    g_SessionPlayers[playerId].isFootbrakePressed = 0;
    g_SessionPlayers[playerId].isHandbrakePressed = 0;
    g_SessionPlayers[playerId].steering_axis_dir = 0;
    g_SessionPlayers[playerId].throttle_axis_dir = 0;
    g_SessionPlayers[playerId].is_horn_taunt_pressed = 0;
}

//----- (00464700) --------------------------------------------------------
void Player_InitializeRuntimeState()
{
    int32_t i;
    int32_t slot;
    int32_t weaponSlot;
    int32_t playerCount;
    char maxPointsCheat;
    char tenTimesScoreCheat;

    for (i = 0; i < 4; i++)
    {
        memset(g_SessionPlayers[i].session_crime_stats, 0, sizeof(g_SessionPlayers[i].session_crime_stats));
        memset(g_SessionPlayers[i].historical_crime_stats, 0, sizeof(g_SessionPlayers[i].historical_crime_stats));

        /* end any kill frenzy still running and restore the weapon it replaced */
        for (slot = 0; slot < 4; slot++)
        {
            if (g_SessionPlayers[i].weapon_slots[slot] == 100)
            {
                g_SessionPlayers[i].weapon_slots[slot] = 0;
                g_SessionPlayers[i].frenzy_kills_remaining = 0;
                g_SessionPlayers[i].current_weapon_slot = g_SessionPlayers[i].backup_weapon_slot_cache;
                g_SessionPlayers[i].machinegun_burst_counter = g_SessionPlayers[i].frenzy_backup_subframe;
                g_SessionPlayers[i].weapon_slots[g_SessionPlayers[i].current_weapon_slot - 1] = g_SessionPlayers[i].frenzy_backup_ammo;
                g_SessionPlayers[i].flamethrower_stream_scale = g_SessionPlayers[i].frenzy_backup_seconds;
                weaponSlot = g_SessionPlayers[i].current_weapon_slot;
                Ped_SetEquipedWeaponType(g_SessionPlayers[i].player_ped_handle, weaponSlot);
                if (weaponSlot && !g_SessionPlayers[i].weapon_slots[weaponSlot - 1])
                    Player_CycleWeaponBackward(i);
            }
        }

        Player_ClearTimedEffects(i);

        memset(g_SessionPlayers[i].weapon_slots, 0, sizeof(g_SessionPlayers[i].weapon_slots));
        g_SessionPlayers[i].current_weapon_slot = 0;
        Ped_SetEquipedWeaponType(g_SessionPlayers[i].player_ped_handle, 0);

        playerCount = g_GamePlayerCount;
        maxPointsCheat = g_Cheat_InstantMaxPoints;
        tenTimesScoreCheat = g_Cheat_TenTimesScore;

        if (g_Cheat_AllItemsBundle && playerCount == 1)
        {
            memset(g_SessionPlayers[i].weapon_slots, 99, sizeof(g_SessionPlayers[i].weapon_slots));
            g_SessionPlayers[i].current_weapon_slot = 0;
            g_SessionPlayers[i].keep_weapons_perk = 1;
            g_SessionPlayers[i].is_arrest_locked_time = 3;
        }
        else
        {
            memset(g_SessionPlayers[i].weapon_slots, 0, sizeof(g_SessionPlayers[i].weapon_slots));
            g_SessionPlayers[i].current_weapon_slot = 0;
            g_SessionPlayers[i].keep_weapons_perk = 0;
            g_SessionPlayers[i].is_arrest_locked_time = 0;
        }

        g_SessionPlayers[i].vehicle_abandonment_timer = 300;
        g_SessionPlayers[i].respawnState = 0;
        g_SessionPlayers[i].is_target_score_met = 0;
        g_SessionPlayers[i].wantedLevel = 0;
        g_SessionPlayers[i].wanted_points = 0;
        g_SessionPlayers[i].activeInputLineIdx = -1;
        g_SessionPlayers[i].currentScore = -1;
        g_SessionPlayers[i].frag_count = 0;
        g_SessionPlayers[i].is_control_disabled = 0;
        *(int32_t*)&g_SessionPlayers[i].field87_0x169 = -1;
        *(int16_t*)&g_SessionPlayers[i].field91_0x16d = 0;
        *(int16_t*)&g_SessionPlayers[i].field93_0x16f = -1;
        g_SessionPlayers[i].stunt_air_time_ticks = 1;
        g_SessionPlayers[i].is_invincible = 0;
        g_SessionPlayers[i].frenzy_kills_remaining = 0;
        g_SessionPlayers[i].missionTimer = -1;
        g_SessionPlayers[i].killFrenzyTimer = -1;
        g_SessionPlayers[i].occupiedVehicleId = -1;

        if (tenTimesScoreCheat && playerCount == 1)
            g_SessionPlayers[i].scoreMultiplier = 10;
        else
            g_SessionPlayers[i].scoreMultiplier = 1;

        if (maxPointsCheat && playerCount == 1)
        {
            sprintf(g_SessionPlayers[i].hud_string_lives, "%02d", 999999999);
            sprintf(g_SessionPlayers[i].hud_string_target_score, "%09d", 999999999);
            sprintf(g_SessionPlayers[i].hud_string_score, "%09d", 999999999);
            g_SessionPlayers[i].currentScore = 999999999;
            /* every score digit shows 9 */
            *(int32_t*)&g_SessionPlayers[i].score_digit_offsets[0] = 0x00090009;
            *(int32_t*)&g_SessionPlayers[i].score_digit_offsets[2] = 0x00090009;
            *(int32_t*)&g_SessionPlayers[i].score_digit_offsets[4] = 0x00090009;
            *(int32_t*)&g_SessionPlayers[i].score_digit_offsets[6] = 0x00090009;
            g_SessionPlayers[i].score_digit_offsets[8] = 9;
        }
        else
        {
            sprintf(g_SessionPlayers[i].hud_string_lives, "%02d", 0);
            sprintf(g_SessionPlayers[i].hud_string_target_score, "%09d", 0);
            sprintf(g_SessionPlayers[i].hud_string_score, "%09d", 0);
            memset(g_SessionPlayers[i].score_digit_offsets, 0, sizeof(g_SessionPlayers[i].score_digit_offsets));
        }

        g_SessionPlayers[i].isMenuOverlayOpen = 0;
        g_SessionPlayers[i].isDialogPromptOpen = 0;
        Player_ResetInputState(i);
    }

    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        if (g_GamePlayerCount > 1 || g_Cheat_InfiniteLivesActive
#ifdef ATG_ENHANCEMENTS
            || GameMode_IsModern()
#endif
            )
            g_SessionPlayers[i].lives_count = -1; /* unlimited */
        else
            g_SessionPlayers[i].lives_count = 4;
#ifdef ATG_ENHANCEMENTS
        GameMode_ApplySpawnHearts(i);
#endif
        g_SessionPlayers[i].invincibility_timer = 0;
        g_SessionPlayers[i].disable_interaction_processing = 0;
        g_SessionPlayers[i].current_interaction.state = g_SessionPlayers[i].last_interaction.state;
        g_SessionPlayers[i].current_interaction.poolIdx = g_SessionPlayers[i].last_interaction.poolIdx;
        if (g_SessionPlayers[i].last_interaction.state == VINTERACTION_STATE_DRIVING)
            Vehicle_ConfigureParkedTraffic(g_SessionPlayers[i].last_interaction.poolIdx);
        if (g_SessionPlayers[i].currentScore == -1)
            g_SessionPlayers[i].currentScore = 0;
    }

    g_PlayerSystemInitializedFlag = 1;
}

//----- (00464B70) --------------------------------------------------------
int16_t Player_GetIsArrestLockedTime(int16_t playerId)
{
    return g_SessionPlayers[playerId].is_arrest_locked_time;
}

//----- (00464B90) --------------------------------------------------------
void Player_DecrementArrestLocked(int16_t playerId)
{
    int16_t value;
    int16_t* p_is_arrest_locked_time; // ecx

    p_is_arrest_locked_time = &g_SessionPlayers[playerId].is_arrest_locked_time;
    value = *p_is_arrest_locked_time - 1;
    *p_is_arrest_locked_time = value;
    if (value < 0)
        *p_is_arrest_locked_time = 0;
}

//----- (00464BC0) --------------------------------------------------------
void Player_SetIsArrestLockedTime(int16_t playerId, int16_t isArrestLocked)
{
    g_SessionPlayers[playerId].is_arrest_locked_time = isArrestLocked;
}

//----- (00464BE0) --------------------------------------------------------
int16_t Player_GetIsInvincible(int16_t a1)
{
    return g_SessionPlayers[a1].is_invincible;
}

//----- (00464C00) --------------------------------------------------------
void Player_SetInvincibility(int16_t playerId, int16_t isInvincible)
{
    g_SessionPlayers[playerId].is_invincible = isInvincible;
}

//----- (00464C20) --------------------------------------------------------
void Player_SetMissionTimer(int16_t playerId, int16_t weaponState)
{
    g_SessionPlayers[playerId].missionTimer = weaponState;
}

//----- (00464C40) --------------------------------------------------------
int16_t Player_GetMissionTimer(int16_t playerId)
{
    return g_SessionPlayers[playerId].missionTimer;
}

//----- (00464C60) --------------------------------------------------------
void Player_SetKillFrenzyTimer(int16_t playerId, int16_t bufferCooldown)
{
    g_SessionPlayers[playerId].killFrenzyTimer = bufferCooldown;
}

//----- (00464C80) --------------------------------------------------------
int16_t Player_GetKillFrenzyTimer(int16_t playerId)
{
    return g_SessionPlayers[playerId].killFrenzyTimer;
}

//----- (00464CA0) --------------------------------------------------------
void Player_SetTargetScoreMet(int32_t playerId)
{
    g_SessionPlayers[playerId].is_target_score_met = 1;
}

//----- (00464CC0) --------------------------------------------------------
bool Player_IsTargetScoreMet(int32_t playerId)
{
    return g_SessionPlayers[playerId].is_target_score_met;
}

//----- (00464CE0) --------------------------------------------------------
void ActivePlayer_SetMenuOverlayOpen(uint8_t isOpen)
{
    g_SessionPlayers[g_ActiveProcessingPlayerId].isMenuOverlayOpen = isOpen;
}

//----- (00464D00) --------------------------------------------------------
uint8_t ActivePlayer_IsMenuOverlayOpen()
{
    return g_SessionPlayers[g_ActiveProcessingPlayerId].isMenuOverlayOpen;
}

//----- (00464D20) --------------------------------------------------------
uint8_t LocalPlayer_IsMenuOverlayOpen()
{
    return g_SessionPlayers[g_LocalPlayerId].isMenuOverlayOpen;
}

//----- (00464D40) --------------------------------------------------------
void AcitvePlayer_SetIsDialogPromptOpen(uint8_t isPromptOpen)
{
    g_SessionPlayers[g_ActiveProcessingPlayerId].isDialogPromptOpen = isPromptOpen;
}

//----- (00464D60) --------------------------------------------------------
uint8_t ActivePlayer_IsDialogPromptOpen()
{
    return g_SessionPlayers[g_ActiveProcessingPlayerId].isDialogPromptOpen;
}

//----- (00464D80) --------------------------------------------------------
uint8_t LocalPlayer_IsDialogPromptOpen()
{
    return g_SessionPlayers[g_LocalPlayerId].isDialogPromptOpen;
}

//----- (00464DA0) --------------------------------------------------------
void ActivePlayer_SetActiveInputLineIdx(int chatTarget)
{
    g_SessionPlayers[g_ActiveProcessingPlayerId].activeInputLineIdx = chatTarget;
}

//----- (00464DC0) --------------------------------------------------------
int ActivePlayer_GetActiveInputLineIdx()
{
    return g_SessionPlayers[g_ActiveProcessingPlayerId].activeInputLineIdx;
}

//----- (00464DE0) --------------------------------------------------------
int LocalPlayer_GetActiveChatTarget()
{
    return g_SessionPlayers[g_LocalPlayerId].activeInputLineIdx;
}

//----- (00464E00) --------------------------------------------------------
void Player_UpdateSteeringInput(int32_t playerId, int32_t inputDirection)
{
    if (g_SessionPlayers[playerId].last_interaction.state == VINTERACTION_STATE_ON_FOOT)
    {
        switch (inputDirection)
        {
        case -1:
            if (g_SessionPlayers[playerId].steeringTargetForce <= 0)
                g_SessionPlayers[playerId].steeringTargetForce = 4;
            break;
        case 0:
            g_SessionPlayers[playerId].steeringTargetForce = 0;
            break;
        case 1:
            if (g_SessionPlayers[playerId].steeringTargetForce >= 0)
                g_SessionPlayers[playerId].steeringTargetForce = -4;
            break;
        }
        Pedestrian_ApplySteeringFilter(&g_SessionPlayers[playerId].steeringTargetForce,
                                      g_SessionPlayers[playerId].last_interaction.poolIdx);
    }
}

//----- (00464E80) --------------------------------------------------------
void Player_FinalizeVehicleEntryHandshake(int16_t occupantHandle, int16_t finalVehicleHandle)
{
    int32_t id;

    for (id = PlayerList_GetFirstId(); id >= 0; id = PlayerList_GetNextId(id))
    {
        if (g_SessionPlayers[id].last_interaction.state == VINTERACTION_STATE_ON_FOOT
            && g_SessionPlayers[id].last_interaction.poolIdx == occupantHandle)
        {
            if (g_SessionPlayers[id].last_interaction.state == g_SessionPlayers[id].current_interaction.state
                && g_SessionPlayers[id].last_interaction.poolIdx == g_SessionPlayers[id].current_interaction.poolIdx)
            {
                g_SessionPlayers[id].current_interaction.state = VINTERACTION_STATE_DRIVING;
                g_SessionPlayers[id].current_interaction.poolIdx = finalVehicleHandle;
                Vehicle_GetFromId(finalVehicleHandle)->driverAIClass = VEHICLE_CONTROL_PARKED;
                Player_SnapToVehicle(id);
                if (g_LocalPlayerId == id)
                    HUD_ShowVehicleNameNotification(finalVehicleHandle);
            }
            Player_ClearHandControlsInline((int16_t)id);
            g_SessionPlayers[id].last_interaction.state = VINTERACTION_STATE_DRIVING;
            g_SessionPlayers[id].last_interaction.poolIdx = finalVehicleHandle;
            return;
        }
    }
}

//----- (00464F80) --------------------------------------------------------
void Player_UpdateInteractionState(
    VehicleInteractionState oldState,
    int16_t oldVehicleId,
    VehicleInteractionState newState,
    int16_t newVehicleIndex)
{
    int i; // ebp

    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        if (g_SessionPlayers[i].current_interaction.state == oldState
            && oldVehicleId == g_SessionPlayers[i].current_interaction.poolIdx)
        {
            g_SessionPlayers[i].current_interaction.state = newState;
            g_SessionPlayers[i].current_interaction.poolIdx = newVehicleIndex;
            Player_SnapToVehicle(i);
        }
    }
}

//----- (00464FF0) --------------------------------------------------------
bool Train_KillRidingPassengers(uint8_t trainIdx)
{
    int32_t i;
    bool killed;

    killed = false;
    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        if (g_SessionPlayers[i].last_interaction.state == VINTERACTION_STATE_IN_TRAIN
            && g_SessionPlayers[i].last_interaction.poolIdx == trainIdx)
        {
            killed = true;
            Pedestrian_GetFromId(g_SessionPlayers[i].player_ped_handle)->healthPercent = 0;
        }
    }
    return killed;
}

//----- (00465060) --------------------------------------------------------
void Player_OnVehicleToggleButtonPressed(int32_t playerId)
{
    int16_t v1; // eax

    Player_ProcessVehicleContextSwitch(&g_SessionPlayers[playerId].last_interaction);
    if (g_SessionPlayers[playerId].current_interaction.state == VINTERACTION_STATE_COORDINATES_03)
        g_SessionPlayers[playerId].current_interaction.state = VINTERACTION_STATE_COORDINATES_04;
    v1 = (int16_t)playerId;
    g_SessionPlayers[v1].isHandbrakePressed = 0;
    g_SessionPlayers[v1].is_horn_taunt_pressed = 0;
}

//----- (004650C0) --------------------------------------------------------


void Player_FinalizeVehicleExitHandshake(int16_t driverPedHandle, int16_t vehicleId)
{
    int32_t FirstId; // edi
    VehicleEntityMaster* v3; // eax

    FirstId = PlayerList_GetFirstId();
    if (FirstId >= 0)
    {
        while (1)
        {
            if (g_SessionPlayers[FirstId].player_ped_handle == driverPedHandle)
            {
                Ped_ConfigureAsPlayer(driverPedHandle);
                Ped_SetEquipedWeaponType(driverPedHandle, g_SessionPlayers[FirstId].current_weapon_slot);
            }
            if (g_SessionPlayers[FirstId].last_interaction.state == VINTERACTION_STATE_DRIVING
                && g_SessionPlayers[FirstId].last_interaction.poolIdx == vehicleId)
            {
                break;
            }
            FirstId = PlayerList_GetNextId(FirstId);
            if (FirstId < 0)
                return;
        }
        if (g_SessionPlayers[FirstId].last_interaction.state == g_SessionPlayers[FirstId].current_interaction.state
            && g_SessionPlayers[FirstId].last_interaction.poolIdx == g_SessionPlayers[FirstId].current_interaction.poolIdx)
        {
            g_SessionPlayers[FirstId].current_interaction.state = VINTERACTION_STATE_ON_FOOT;
            g_SessionPlayers[FirstId].current_interaction.poolIdx = driverPedHandle;
            v3 = Vehicle_GetFromId(vehicleId);
            if (v3->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
                v3->driverAIClass = VEHICLE_CONTROL_DISABLED;
            Player_SnapToVehicle(FirstId);
        }
        g_SessionPlayers[FirstId].last_interaction.state = VINTERACTION_STATE_ON_FOOT;
        g_SessionPlayers[FirstId].last_interaction.poolIdx = driverPedHandle;
        g_SessionPlayers[FirstId].throttle_axis_dir = 1;
        Player_ClearHandControlsInline((int16_t)FirstId);
    }
}

//----- (004651E0) --------------------------------------------------------
void Player_FinalizeTrainEntryHandshake(int16_t pedIdx)
{
    PedEntityStruct* ped;
    int16_t playerId;

    ped = Pedestrian_GetFromId(pedIdx);
    playerId = Player_FindWithPedHandleInline(pedIdx);
    g_SessionPlayers[playerId].current_interaction.state = VINTERACTION_STATE_IN_TRAIN;
    g_SessionPlayers[playerId].last_interaction.state = VINTERACTION_STATE_IN_TRAIN;
    g_SessionPlayers[playerId].current_interaction.poolIdx = (int8_t)ped->trainIdx;
    g_SessionPlayers[playerId].last_interaction.poolIdx = (int8_t)ped->trainIdx;
}

//----- (00465260) --------------------------------------------------------
void Player_FinalizeTrainExitHandshake(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    g_SessionPlayers[playerId].current_interaction.state = VINTERACTION_STATE_ON_FOOT;
    g_SessionPlayers[playerId].last_interaction.state = VINTERACTION_STATE_ON_FOOT;
    g_SessionPlayers[playerId].current_interaction.poolIdx = pedHandle;
    g_SessionPlayers[playerId].last_interaction.poolIdx = pedHandle;
    Ped_ConfigureAsPlayer(pedHandle);
    Player_ClearHandControlsInline(playerId);
}

//----- (004652E0) --------------------------------------------------------
void Player_ReleaseSessionOwnership(int playerId)
{
    Pedestrian_ConvertPlayerToCivilianAI(g_SessionPlayers[playerId].player_ped_handle);
    switch (g_SessionPlayers[playerId].last_interaction.state)
    {
    case VINTERACTION_STATE_DRIVING:
        Vehicle_SetEntityClassZero(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_IN_TRAIN:
    case VINTERACTION_STATE_ON_FOOT:
    case VINTERACTION_STATE_TrackingFromScript:
        return;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 312, g_SessionPlayers[playerId].last_interaction.state);
    }
}

//todo: objdiff
//----- (00465350) --------------------------------------------------------
void Input_ProcessCommandBuffer(uint32_t command)
{
    int8_t steering;
    uint8_t horn;
    uint8_t handbrake;
    enum VehicleInteractionState state;
    int16_t playerIdx;
    bool paused;
    bool frozen;
    uint8_t throttle;
    uint8_t brake;
    int32_t found;
    int32_t slot;

#ifdef ATG_ENHANCEMENTS
    if (g_DebugInfoLog && (command & (1 | 2 | 0x80))) {
        printf("[CmdBuffer] Cmd: 0x%08X | Player %d State: %d\n",
            command, g_ActiveProcessingPlayerId,
            g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state);
    }
#endif
    if (command & 1)
    {
        if ((command & 0x1E00) > 0x1000)
            steering = ((command >> 9) & 0xF) - 16;
        else
            steering = (command >> 9) & 0xF;

        state = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state;
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            g_SessionPlayers[g_ActiveProcessingPlayerId].steering_axis_dir = steering;
            break;
        case VINTERACTION_STATE_ON_FOOT:
            g_SessionPlayers[g_ActiveProcessingPlayerId].steering_axis_dir = steering;
            break;
        }
    }

    if (command & 2)
    {
        state = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state;
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            throttle = (command >> 15) & 3;
            g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active = throttle;
            g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir = 1;
#ifdef ATG_ENHANCEMENTS
            if (g_DebugInfoLog)
                printf("[CmdBuffer] UP (Driving): dir=%d active=%d\n",
                    g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir, g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active);
#endif
            break;
        case VINTERACTION_STATE_IN_TRAIN:
            throttle = (command >> 15) & 3;
            if (throttle > 0)
                Train_DispatchEntityMessage(3, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx);
            break;
        case VINTERACTION_STATE_ON_FOOT:
            throttle = (command >> 15) & 3;
            g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active = throttle;
            g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir = 1;
#ifdef ATG_ENHANCEMENTS
            if (g_DebugInfoLog)
                printf("[CmdBuffer] UP (OnFoot): dir=%d active=%d\n",
                    g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir, g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active);
#endif
            Vehicle_InitiateExitSequence(throttle / 3, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx);
            break;
#ifdef ATG_ENHANCEMENTS
        default:
            if (g_DebugInfoLog)
                printf("[CmdBuffer] WARNING: UP pressed but state %d did not match switch!\n", state);
            break;
#endif
        }
    }

    if (command & 0x80)
    {
        state = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state;
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir = -1;
            brake = (command >> 13) & 3;
            g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active = brake;
#ifdef ATG_ENHANCEMENTS
            if (g_DebugInfoLog)
                printf("[CmdBuffer] DOWN: dir=%d active=%d\n",
                    g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir, g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active);
#endif
            break;
        case VINTERACTION_STATE_IN_TRAIN:
            brake = (command >> 13) & 3;
            if (brake > 0)
                Train_DispatchEntityMessage(4, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx);
            break;
        case VINTERACTION_STATE_ON_FOOT:
            g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir = -1;
            brake = (command >> 13) & 3;
            g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active = brake;
#ifdef ATG_ENHANCEMENTS
            if (g_DebugInfoLog)
                printf("[CmdBuffer] DOWN: dir=%d active=%d\n",
                    g_SessionPlayers[g_ActiveProcessingPlayerId].throttle_axis_dir, g_SessionPlayers[g_ActiveProcessingPlayerId].is_throttle_active);
#endif
            break;
        }
    }

    if (command & 4)
    {
        if (g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state == VINTERACTION_STATE_DRIVING
            || g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state == VINTERACTION_STATE_ON_FOOT)
        {
            handbrake = (command >> 20) & 1;
            g_SessionPlayers[g_ActiveProcessingPlayerId].isHandbrakePressed = handbrake;
        }
    }

    if (command & 8)
        Player_ProcessAttackOrVehicleActionInput(command & 0x200000);

    if ((command & 0x400000) && !g_SessionPlayers[g_ActiveProcessingPlayerId].disable_interaction_processing)
    {
        paused = Game_CheckPauseMenuState();
        if (!paused)
        {
            frozen = Game_IsFreezeTimerActive();
            if (!frozen)
            {
                if (g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state == VINTERACTION_STATE_ON_FOOT
                    && g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.state == VINTERACTION_STATE_IN_TRAIN)
                    g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state = VINTERACTION_STATE_IN_TRAIN;

                if (g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.state == g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state
                    && g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx == g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.poolIdx)
                {
                    Pedestrian_HandleInteractiveVehicleCommand(&g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction,
                        g_SessionPlayers[g_ActiveProcessingPlayerId].player_ped_handle);
                    if (g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.state != g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state
                        || g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx != g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.poolIdx)
                    {
                        g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.state = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state;
                        g_SessionPlayers[g_ActiveProcessingPlayerId].current_interaction.poolIdx = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx;
                        Player_SnapToVehicle(g_ActiveProcessingPlayerId);
                    }
                }
                else
                {
                    Pedestrian_HandleInteractiveVehicleCommand(&g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction,
                        g_SessionPlayers[g_ActiveProcessingPlayerId].player_ped_handle);
                }
                playerIdx = (int16_t)g_ActiveProcessingPlayerId;
                g_SessionPlayers[playerIdx].isHandbrakePressed = 0;
                g_SessionPlayers[playerIdx].is_horn_taunt_pressed = 0;
            }
        }
    }

    if ((command & 0x10) && (command & 0x40000))
    {
        slot = g_SessionPlayers[g_ActiveProcessingPlayerId].current_weapon_slot;
        if (g_SessionPlayers[g_ActiveProcessingPlayerId].weapon_slots[slot - 1] != 100)
        {
            found = 0;
            do
            {
                ++slot;
                if (slot == 5)
                {
                    g_SessionPlayers[g_ActiveProcessingPlayerId].current_weapon_slot = 0;
                    found = 1;
                }
                else if (g_SessionPlayers[g_ActiveProcessingPlayerId].weapon_slots[slot - 1])
                {
                    g_SessionPlayers[g_ActiveProcessingPlayerId].current_weapon_slot = slot;
                    found = 1;
                }
            } while (!found);
            Ped_SetEquipedWeaponType(g_SessionPlayers[g_ActiveProcessingPlayerId].player_ped_handle,
                g_SessionPlayers[g_ActiveProcessingPlayerId].current_weapon_slot);
        }
    }

    if ((command & 0x100) && (command & 0x20000))
        Player_CycleWeaponBackward(g_ActiveProcessingPlayerId);

    if (command & 0x20)
    {
        horn = (command >> 19) & 1;
        g_SessionPlayers[g_ActiveProcessingPlayerId].is_horn_taunt_pressed = horn;
        state = g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state;
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
            Vehicle_SetHornState(g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx, (command & 0x80000) >> 19);
            break;
        case VINTERACTION_STATE_ON_FOOT:
            if (command & 0x80000)
                Player_PerformFartOrBurp(g_ActiveProcessingPlayerId);
            break;
        }
    }
}

//----- (00465730) --------------------------------------------------------
void Player_ProcessAttackOrVehicleActionInput(uint32_t isActionKeyPressed)
{
    bool otherDriver;
    int32_t vehicleId;
    int32_t i;
    int32_t playerId;

#ifdef ATG_ENHANCEMENTS
    /* Host held-fire state; shot scheduling runs in PlayerManager_UpdateSystems. */
    Campaign_SetDriveByFireHeld(g_ActiveProcessingPlayerId, isActionKeyPressed != 0);
#endif
    otherDriver = 0;
    if (isActionKeyPressed)
    {
        switch (g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state)
        {
        case VINTERACTION_STATE_DRIVING:
            vehicleId = (int16_t)g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx;
            if (Vehicle_GetFromId(vehicleId)->currentDriverEntityHandle != -1)
                Player_StartFiringWeapon(&g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction);
            Vehicle_ProcessSirenOrAlarmTrigger(vehicleId);
            break;
        case VINTERACTION_STATE_IN_TRAIN:
            if (Train_IsLocomotiveCarriage(g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx) == 1)
            {
                for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
                {
                    if (g_SessionPlayers[i].is_driving_train == 1 && i != isActionKeyPressed)
                        otherDriver = 1;
                }
                if (!otherDriver)
                {
                    Train_DispatchEntityMessage(2u, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx);
                    g_SessionPlayers[g_ActiveProcessingPlayerId].is_driving_train = 0;
                }
            }
            else
            {
                Pedestrian_GetFromId(g_SessionPlayers[g_ActiveProcessingPlayerId].player_ped_handle);
                Train_DispatchEntityMessage(1u, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.poolIdx);
                playerId = g_ActiveProcessingPlayerId;
                g_SessionPlayers[playerId].is_driving_train = 1;
                Radio_DispatchScannerEvent(2, g_SessionPlayers[playerId].player_ped_handle, 4, 0, 0, 0);
            }
            /* fall through */
        case VINTERACTION_STATE_ON_FOOT:
            Player_StartFiringWeapon(&g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction);
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 494, g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction.state);
            break;
        }
    }
    else
    {
        Player_StopFiringWeapon(&g_SessionPlayers[g_ActiveProcessingPlayerId].last_interaction);
    }
}

//----- (00465910) --------------------------------------------------------
uint32_t Input_GetCommandActionId(uint32_t commandPacket)
{
    if ((commandPacket & 0x40) != 0)
        return commandPacket >> 23;
    else
        return 0;
}

//----- (00465920) --------------------------------------------------------
int Player_GetCurrentScore(int playerId)
{
    return g_SessionPlayers[playerId].currentScore;
}

//----- (00465940) --------------------------------------------------------
void Player_ClearControlLockByPedHandle(int16_t pedId)
{
    int32_t playerId;

    playerId = Player_FindWithPedHandleInline(pedId);
    if (playerId != -1)
        g_SessionPlayers[playerId].is_control_disabled = 0;
}

//----- (004659A0) --------------------------------------------------------
int32_t Player_GetFragCount(int playerId)
{
    return g_SessionPlayers[playerId].frag_count;
}

//----- (004659C0) --------------------------------------------------------
int16_t Player_FindWithPedHandle(int16_t pedHandle)
{
    return Player_FindWithPedHandleInline(pedHandle);
}

//----- (00465A00) --------------------------------------------------------
char Player_GetCameraProfileIndex(int playerId)
{
    return g_SessionPlayers[playerId].current_camera_profile_id;
}

//----- (00465A20) --------------------------------------------------------
void Player_SetCameraProfile(int32_t playerId, int8_t cameraProfileId)
{
    if (cameraProfileId < 0 || cameraProfileId > 2)
        sys_FatalEngineError(ERR_INVALID_CONFIG_NUMBER, 247, cameraProfileId);
    g_SessionPlayers[playerId].current_camera_profile_id = cameraProfileId;
}

//----- (00465A60) --------------------------------------------------------
PlayerCamera* Player_GetCameraContext(int playerId)
{
    return &g_SessionPlayers[playerId].player_camera;
}


//----- (00465A80) --------------------------------------------------------
void Player_SetupPlayerCamera(int32_t playerId, int32_t screenWidth, int32_t screenHeight)
{
    int32_t v3; // esi

    v3 = playerId;
    g_SessionPlayers[v3].player_camera.screen_width_px = screenWidth;
    g_SessionPlayers[v3].player_camera.screen_height_px = screenHeight;
    g_SessionPlayers[v3].player_camera.viewport_width = g_SessionPlayers[v3].player_camera.screen_width_px << 16;
    g_SessionPlayers[v3].player_camera.viewport_height = g_SessionPlayers[v3].player_camera.screen_height_px << 16;
    g_SessionPlayers[v3].player_camera.position_x = g_SessionPlayers[playerId].player_camera.screen_width_px / 2;
    g_SessionPlayers[v3].player_camera.position_y = g_SessionPlayers[playerId].player_camera.screen_height_px / 2;
    if (Player_HasStandardCameraAspectInline(screenWidth, screenHeight))
        g_SessionPlayers[playerId].player_camera.is_widescreen_mode = 0;
    else
        g_SessionPlayers[playerId].player_camera.is_widescreen_mode = 1;
}

//----- (00465B10) --------------------------------------------------------
CameraFollowState* Player_GetWorldTransform(int playerId)
{
    return &g_SessionPlayers[playerId].camera_follow_state;
}

//----- (00465B30) --------------------------------------------------------
PlayerControlState* Player_GetControlStateBuffer(int playerId)
{
    return &g_SessionPlayers[playerId].controller_state;
}

//----- (00465B50) --------------------------------------------------------
int16_t Player_GetIsThrottleActiveByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].is_throttle_active;
}

//----- (00465BA0) --------------------------------------------------------
int16_t Player_GetIsFootbrakePressedByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].isFootbrakePressed;
}

//----- (00465BF0) --------------------------------------------------------
int16_t Player_GetIsHandbrakePressedByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].isHandbrakePressed;
}

//----- (00465C40) --------------------------------------------------------
int16_t Player_GetSteeringAxisDirectionByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].steering_axis_dir;
}

//----- (00465C90) --------------------------------------------------------
int16_t Player_GetThrottleDirectionByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].throttle_axis_dir;
}

//----- (00465CE0) --------------------------------------------------------
int16_t Player_GetIsHornTauntPressedByPedHandle(int16_t pedHandle)
{
    int16_t playerId;

    playerId = Player_FindWithPedHandleInline(pedHandle);
    return g_SessionPlayers[playerId].is_horn_taunt_pressed;
}

//----- (00465D30) --------------------------------------------------------
void Player_SetInvincibilityTime(int playerId, int invincibilityTime)
{
    g_SessionPlayers[playerId].invincibility_timer = invincibilityTime;
}

//----- (00465D50) --------------------------------------------------------
void Player_SetDisableInteractionProcessing(int playerId, uint8_t isInteractionEnabled)
{
    g_SessionPlayers[playerId].disable_interaction_processing = isInteractionEnabled;
}

//----- (00465D70) --------------------------------------------------------
bool Player_HasInfiniteAmmo(int32_t playerId)
{
    int32_t v1; // ecx

    if (g_SessionPlayers[(int16_t)playerId].missionTimer == -1)
    {
        v1 = 0;
        while (g_SessionPlayers[playerId].weapon_slots[v1] != 100)
        {
            if (++v1 >= 4)
                return 0;
        }
    }
    return 1;
}

//----- (00465DC0) --------------------------------------------------------
void Player_TriggerBustedSequence(int32_t playerId)
{
    char* LanguageTextString; // eax

    if (!g_SessionPlayers[playerId].respawnState)
    {
        g_SessionPlayers[playerId].respawnState = 1;
        Audio_SetDefaultAmbientVolumes(12);
        if (g_LocalPlayerId == playerId)
        {
            LanguageTextString = GetLanguageTextString(s_LanguageKey_4003);
            HUD_TriggerVoiceSubtitle_Wrapped(LanguageTextString);
        }
        Game_SetFreezeIfSinglePlayer(50);
    }
}

static __inline void PlayerManager_TickScoreCombos(void)
{
    int8_t n;
    /* score combos expire when their timer runs out */
    for (n = PlayerList_GetFirstId(); n >= 0; n = PlayerList_GetNextId(n))
    {
        if (g_SessionPlayers[n].comboExpiryTimer > 0)
        {
            g_SessionPlayers[n].comboExpiryTimer--;
        }
        else
        {
            g_SessionPlayers[n].lastScoreEventType = 0;
            g_SessionPlayers[n].currentComboCount = 0;
        }
    }

}

static __inline void PlayerManager_FinishVehicleTransitionsInline(void)
{
    int32_t k;

    for (k = PlayerList_GetFirstId(); k >= 0; k = PlayerList_GetNextId(k))
    {
        if (g_SessionPlayers[k].current_interaction.state == VINTERACTION_STATE_COORDINATES_03
            && !Player_IsVehicleWithinInteractionViewport(k))
        {
            g_SessionPlayers[k].current_interaction.state = g_SessionPlayers[k].last_interaction.state;
            g_SessionPlayers[k].current_interaction.poolIdx = g_SessionPlayers[k].last_interaction.poolIdx;
            Player_SnapToVehicle(k);
        }
    }
}

//----- (00465E20) --------------------------------------------------------
void PlayerManager_UpdateSystems()
{
    enum VehicleInteractionState state;
    int32_t i;
    int32_t v;
    int16_t m;
    int8_t j;
    int8_t p;
    int16_t pedHandle;
    int16_t poolIdx;
    VehicleEntityMaster* vehicle;
    enum VehicleInteractionState lastState;
    uint8_t respawnState;


    /* respawn state machine: 1 = waiting one frame, 2 = respawn now */
    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(i))
    {
        respawnState = g_SessionPlayers[i].respawnState;
        switch (respawnState)
        {
        case 0:
            break;

        case 1:
            g_SessionPlayers[i].respawnState = 2;
            break;

        case 2:
            Player_ApplyDeathPenaltyAndReset(i);

            /* clear wanted points tied to this player's ped */
            pedHandle = g_SessionPlayers[i].player_ped_handle;
            for (j = PlayerList_GetFirstId(); j >= 0; j = PlayerList_GetNextId(j))
            {
                if (g_SessionPlayers[j].player_ped_handle == pedHandle)
                    g_SessionPlayers[j].wanted_points = 0;
            }

            Player_ResetWantedLevelByPedHandle(g_SessionPlayers[i].player_ped_handle);
            Player_ResolveSpawnLocation(Pedestrian_GetFromId(g_SessionPlayers[i].player_ped_handle), 2);
#ifdef ATG_ENHANCEMENTS
            GameMode_ApplySpawnHearts(i);
#endif
            Camera_ResetToPlayer(0);
            HUD_CompileAndDisplayLocalPlayerRapSheet();
            g_SessionPlayers[i].respawnState = 0;
            break;

        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 508, g_SessionPlayers[i].respawnState);
            break;
        }
    }

    /* finish vehicle enter/exit transitions once the vehicle is off screen */
    PlayerManager_FinishVehicleTransitionsInline();

    for (m = PlayerList_GetFirstId(); m >= 0; m = PlayerList_GetNextId(m))
    {
#ifdef ATG_ENHANCEMENTS
        /* Host extension of 1961 00484E50: fire held weapons even when this
           simulation tick has no input transition packet. */
        Campaign_ProcessDriveBy(m);
#endif
        if (g_SessionPlayers[m].invincibility_timer > 0)
            g_SessionPlayers[m].invincibility_timer--;
    }

    PlayerManager_TickScoreCombos();

    for (p = PlayerList_GetFirstId(); p >= 0; p = PlayerList_GetNextId(p))
    {
        if (g_SessionPlayers[p].frenzy_kills_remaining && --g_SessionPlayers[p].frenzy_kills_remaining == 0)
            Player_RestoreInventoryAfterFrenzy(p);
        if (g_SessionPlayers[p].missionTimer >= 0)
            g_SessionPlayers[p].missionTimer--;
        if (g_SessionPlayers[p].killFrenzyTimer >= 0)
            g_SessionPlayers[p].killFrenzyTimer--;

        poolIdx = g_SessionPlayers[p].last_interaction.poolIdx;
        state = g_SessionPlayers[p].last_interaction.state;
        switch (state)
        {
        case VINTERACTION_STATE_DRIVING:
        case VINTERACTION_STATE_IN_TRAIN:
            break;

        case VINTERACTION_STATE_ON_FOOT: /* timed on-foot pickups wear off */
            if (g_SessionPlayers[p].is_invincible && --g_SessionPlayers[p].is_invincible == 0)
                Pedestrian_SetRunSpeed(Pedestrian_GetFromId(poolIdx), 0);
            if (g_SessionPlayers[p].is_arrest_locked_time <= 0)
                Pedestrian_SetSurrenderLockState(Pedestrian_GetFromId(poolIdx), 0);
            break;

        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 352, state);
            break;
        }
    }

    /* reset a driven vehicle's attachments once its abandonment timer runs out */
    v = PlayerList_GetFirstId();
    for (;;)
    {
        if (v < 0)
            break;

        lastState = g_SessionPlayers[v].last_interaction.state;
        if (lastState == VINTERACTION_STATE_DRIVING)
        {
            vehicle = Vehicle_GetFromId(g_SessionPlayers[v].last_interaction.poolIdx);
            if (g_SessionPlayers[v].vehicle_abandonment_timer < 0)
                Vehicle_ResetAttachedObjects(vehicle);
            if (vehicle->childAttachmentObject2 == 1)
                g_SessionPlayers[v].vehicle_abandonment_timer--;
            else
                g_SessionPlayers[v].vehicle_abandonment_timer = 300;
        }

        v = PlayerList_GetNextId(v);
    }

    if (g_GamePlayerCount > 1)
        Player_ResolvePlayerDeathsAndFrags();
}

//----- (00466180) --------------------------------------------------------
bool Player_IsVehicleWithinInteractionViewport(int playerId)
{
    TrackingTargetContext* pTracking;
    int32_t trackX;
    struct MapRect* pBounds;
    int32_t trackY;

    pTracking = NULL;
    switch (g_SessionPlayers[playerId].last_interaction.state)
    {
    case VINTERACTION_STATE_DRIVING:
        pTracking = Vehicle_GetTrackingFromVehicle(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_IN_TRAIN:
        pTracking = Train_Vehicle_GetTrackingFromTrain(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_ON_FOOT:
        pTracking = Ped_GetTrackingFromPed(g_SessionPlayers[playerId].last_interaction.poolIdx);
        break;
    case VINTERACTION_STATE_TrackingFromScript:
        pTracking = ActiveScript_GetTrackingFromScript();
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 291, g_SessionPlayers[playerId].last_interaction.state);
    }
    trackX = pTracking->world_pos_x >> 16;
    trackY = pTracking->world_pos_y >> 16;
    pBounds = &g_SessionPlayers[playerId].view_bounds;
    return pBounds->min_x + 64 <= trackX
        && pBounds->min_y + 64 <= trackY
        && pBounds->max_x - 64 >= trackX
        && pBounds->max_y - 64 >= trackY;
}

//----- (00466250) --------------------------------------------------------
void Player_ResolvePlayerDeathsAndFrags()
{
    int16_t killerId;
    int32_t killerFrags;
    int32_t targetLimitValue;
    int16_t playerId;
    uint8_t winConditionType;
    int16_t killerPedHandle;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        if (g_SessionPlayers[playerId].is_control_disabled)
            continue;

        killerPedHandle = Pedestrian_PopKillerHandle(g_SessionPlayers[playerId].player_ped_handle);
        if (killerPedHandle >= 0)
        {
            g_SessionPlayers[playerId].is_control_disabled = 1;
            killerId = Player_FindWithPedHandleInline(killerPedHandle);
            if (killerId == -1 || playerId == killerId)
            {
                if (g_SessionPlayers[playerId].frag_count > 0)
                    g_SessionPlayers[playerId].frag_count--;
            }
            else
            {
                killerFrags = ++g_SessionPlayers[killerId].frag_count;
                PlayerSettings_GetSessionWinConditions(&winConditionType, &targetLimitValue);
                if (winConditionType == 1 && targetLimitValue <= killerFrags)
                    Alarm_ScheduleEvent(30, -1);
                if (g_LocalPlayerId == killerId)
                {
                    sprintf(g_szStringScratchpad, GetLanguageTextString(aYouKill), g_SessionPlayers[playerId].playerName);
                    HUD_PrintTextMessage(g_szStringScratchpad, 0xC7);
                }
                else if (g_LocalPlayerId == playerId)
                {
                    sprintf(g_szStringScratchpad, GetLanguageTextString(aKillBy), g_SessionPlayers[killerId].playerName);
                    HUD_PrintTextMessage(g_szStringScratchpad, 0xC7);
                }
            }
        }
        else if (killerPedHandle != -2)
        {
            if (g_SessionPlayers[playerId].frag_count > 0)
                g_SessionPlayers[playerId].frag_count--;
            g_SessionPlayers[playerId].is_control_disabled = 1;
        }
    }
}

/* Keep this wrapper after the implementations: earlier inline expansion
 * changes MSVC 4.2 register allocation in previously matched methods. */
//----- (00463BC0) --------------------------------------------------------
void Player_IncrementCrimeStatistics(int32_t playerId, CrimeType crimeType)
{
    Player_IncrementCrimeCounter(&g_SessionPlayers[playerId].session_crime_stats[crimeType], 32768);
    Player_IncrementCrimeCounter(&g_SessionPlayers[playerId].historical_crime_stats[crimeType], 32768);
}

