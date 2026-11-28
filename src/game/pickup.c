#include "pickup.h"
#include "map.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Player_CollectMapObjectPickup */
#include "menu.h"
#include "globals.h"
#include "system.h"
#include "player.h"
#include "ped.h"
#include "sound.h"
#include "hud.h"
#include "vehicle.h"
#include "prop.h"
#include "text.h"
#include "language.h"
#ifdef ATG_ENHANCEMENTS
#include "game_mode.h"
#endif
#include <stdio.h>

MapObjectEntry g_MapObjectTable[256];

WeaponDefaultBalance g_WeaponDefaultBalances[4] =
{
  { "pistol", 20u },
  { "machine-gun", 20u },
  { "rocket", 5u },
  { "flame", 10u }
};

char aLife[] = "life+"; // idb
char aJailFree[] = "jail-free"; // idb
char aMultiplier[] = "multiplier+"; // idb
char aArmour[] = "armour"; // idb
char aBribe[] = "bribe"; // idb
char aCarSpeed[] = "car-speed+"; // idb
char aSpeed[] = "speed+"; // idb

//----- (0040BD30) --------------------------------------------------------
void MapObject_InitializeTable()
{
    int i;

    for (i = 0; i < 256; ++i)
    {
        g_MapObjectTable[i].gridX = 0;
        g_MapObjectTable[i].gridY = 0;
        g_MapObjectTable[i].gridZ = 0;
        g_MapObjectTable[i].instanceHandle = -1;
        g_MapObjectTable[i].state = 0;
        g_MapObjectTable[i].objectType = 0;
        g_MapObjectTable[i].pickupPayload = 0;
    }
}

//----- (0040BD60) --------------------------------------------------------
int32_t MapObject_Create(int32_t objectType, int32_t unknownAttr, int32_t worldX, int32_t worldY, int32_t worldZ)
{
    int32_t cached_objectType = objectType;

    int32_t slot = -1;
    int32_t i;
    int32_t modelId;
    int32_t state;

    // Find first available slot in table
    for (i = 0; i < 256; ++i)
    {
        if (g_MapObjectTable[i].instanceHandle == -1)
        {
            slot = i;
            break;
        }
    }

    if (slot == -1)
        goto failed;

    if (cached_objectType == 14)
    {
        modelId = 95;
        state = 2;
    }
    else
    {
        modelId = 84;
        state = 1;
    }

    g_MapObjectTable[slot].instanceHandle = GlobalObject_SpawnAmbientEntity(worldX, worldY, worldZ, modelId, 0);

    if (g_MapObjectTable[slot].instanceHandle == -1)
        goto failed;

    g_MapObjectTable[slot].state = state;
    g_MapObjectTable[slot].objectType = cached_objectType;
    g_MapObjectTable[slot].pickupPayload = unknownAttr;
    g_MapObjectTable[slot].gridX = worldX;
    g_MapObjectTable[slot].gridY = worldY;
    g_MapObjectTable[slot].gridZ = worldZ;

    return 1;
failed:
    return 0;
}

//----- (0040BE30) --------------------------------------------------------
void MapObject_SetDestroyedState(int32_t gridX, int32_t gridY)
{
    int i;

    for (i = 0; i < 256; i++)
    {
        if (g_MapObjectTable[i].gridX == gridX && g_MapObjectTable[i].gridY == gridY)
            goto found;
    }
    return; /* no object at these coordinates */

found:
#ifdef ATG_ENHANCEMENTS
    /* A punch keeps overlapping the crate. Smashing an already-open one plays the
       break sound and spawns another shell on every hit. */
    if (GameMode_IsModern() && g_MapObjectTable[i].state == 2)
        return;
    if (GameMode_IsModern())
        GameMode_NoteCrateBroken(
            g_MapObjectTable[i].objectType,
            g_MapObjectTable[i].pickupPayload,
            g_MapObjectTable[i].gridX,
            g_MapObjectTable[i].gridY,
            g_MapObjectTable[i].gridZ);
#endif

    GlobalObject_DestroyInstance(g_MapObjectTable[i].instanceHandle);
    Audio_PlaySpatialWorldSFX_IfInitialized(
        g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 11);

    /* swap the intact object for its broken model */
    switch (g_MapObjectTable[i].objectType)
    {
    case 1:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 78, 0);
        break;
    case 2:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 79, 0);
        break;
    case 3:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 80, 0);
        break;
    case 4:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 81, 0);
        break;
    case 6:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 97, 0);
        break;
    case 9:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 101, 0);
        break;
    case 10:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 96, 0);
        break;
    case 11:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 100, 0);
        break;
    case 12:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 98, 0);
        break;
    case 13:
    case 15:
        g_MapObjectTable[i].instanceHandle = GlobalObject_SpawnAmbientEntity(
            g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ, 99, 0);
        break;
    default:
        g_MapObjectTable[i].instanceHandle = -1;
        break;
    }

    /* debris one level below */
    GlobalObject_SpawnAmbientEntity(
        g_MapObjectTable[i].gridX, g_MapObjectTable[i].gridY, g_MapObjectTable[i].gridZ - 1, 85, 0);

    if (g_MapObjectTable[i].instanceHandle == -1)
    {
        /* nothing replaced it, so free the slot */
        g_MapObjectTable[i].gridX = 0;
        g_MapObjectTable[i].gridY = 0;
        g_MapObjectTable[i].gridZ = 0;
        g_MapObjectTable[i].state = 0;
        g_MapObjectTable[i].objectType = 0;
    }
    else
    {
        g_MapObjectTable[i].state = 2;
    }
}

//----- (0040BFD0) --------------------------------------------------------
int32_t MapObject_RemoveAtGrid(int32_t gridX, int32_t gridY)
{
    int32_t i;

    for (i = 0; i < 256; ++i)
    {
        if (g_MapObjectTable[i].gridX == gridX &&
            g_MapObjectTable[i].gridY == gridY &&
            g_MapObjectTable[i].instanceHandle != -1)
        {
            GlobalObject_DestroyInstance(g_MapObjectTable[i].instanceHandle);

            g_MapObjectTable[i].pickupPayload = 0;
            g_MapObjectTable[i].gridX = 0;
            g_MapObjectTable[i].gridY = 0;
            g_MapObjectTable[i].gridZ = 0;
            g_MapObjectTable[i].instanceHandle = -1;
            g_MapObjectTable[i].state = 0;
            g_MapObjectTable[i].objectType = 0;

            return 1;
        }
    }

    return 0;
}

static __inline int32_t MapObject_ExistsAtGridInline(int32_t tileX, int32_t tileY)
{
    int32_t i;

    for (i = 0; i < 256; ++i)
    {
        if (g_MapObjectTable[i].gridX == tileX &&
            g_MapObjectTable[i].gridY == tileY &&
            g_MapObjectTable[i].instanceHandle != -1)
        {
            return 1;
        }
    }

    return 0;
}

//----- (0040C070) --------------------------------------------------------
int32_t MapObject_ExistsAtGrid(int32_t tileX, int32_t tileY)
{
    return MapObject_ExistsAtGridInline(tileX, tileY);
}

static __inline char Player_CanCollectMapObject(int playerId, int objectType, int pickupPayload)
{
    switch (objectType)
    {
    case 1:
    case 2:
    case 3:
    case 4: /* weapon: blocked if ammo is already full */
        if ((pickupPayload <= 99 && Player_GetWeaponAmmo(playerId, objectType) == 99)
            || (pickupPayload >= 100 && Player_HasInfiniteAmmo(playerId)))
            return 0;
        break;

    case 10: /* armour: blocked at full charges */
#ifdef ATG_ENHANCEMENTS
        if (!GameMode_IsModern() && Player_GetIsArrestLockedTime(playerId) == 3)
#else
        if (Player_GetIsArrestLockedTime(playerId) == 3)
#endif
            return 0;
        break;

    case 12: /* get out of jail free: blocked if already held */
        if (Player_GetKeepWeaponsPerk(playerId))
            return 0;
        break;
    }
    return 1;
}

static __inline void Player_ApplyMapObjectPickupInline(int32_t playerId, int32_t worldX, int32_t worldY)
{
    int32_t i;
    int32_t objectType;
    int32_t pickupPayload;
    VehicleInteractionState lastVehicleState;
    int16_t lastVehiclePoolIdx;
    uint16_t pedHandle;
    PedEntityStruct* pPed;

    /* find a live pickup at these coordinates that this player is allowed to take */
    for (i = 0; i < 256; i++)
    {
        if (g_MapObjectTable[i].gridX == worldX
            && g_MapObjectTable[i].gridY == worldY
            && g_MapObjectTable[i].instanceHandle != -1)
        {
            objectType = g_MapObjectTable[i].objectType;
            pickupPayload = g_MapObjectTable[i].pickupPayload;

            if (Player_CanCollectMapObject(playerId, objectType, pickupPayload))
                goto found;
        }
    }
    return; /* nothing collectable here */

found:
    GlobalObject_DestroyInstance(g_MapObjectTable[i].instanceHandle);

    switch (objectType)
    {
    case 1:
    case 2:
    case 3:
    case 4:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString((char*)g_WeaponDefaultBalances[objectType - 1].pszWeaponName), 0);
        if (pickupPayload == 0)
            Player_AddWeaponAmmo(playerId, objectType, g_WeaponDefaultBalances[objectType - 1].defaultAmmoCount);
        else if (pickupPayload <= 99)
            Player_AddWeaponAmmo(playerId, objectType, pickupPayload);
        else
            Player_StartKillFrenzy(playerId, objectType, pickupPayload - 100);
        break;

    case 6:
    case 7:
    case 8:
        lastVehicleState = Player_GetLastVehicleInteractionState((int16_t)playerId);
        lastVehiclePoolIdx = Player_GetLastVehiclePoolIndex((int16_t)playerId);
        switch (lastVehicleState)
        {
        case VINTERACTION_STATE_DRIVING:
            if (g_LocalPlayerId == (int16_t)playerId)
                HUD_PrintTextMessage(GetLanguageTextString(aCarSpeed), 0);
            Vehicle_PickupSpeedBoost(Vehicle_GetFromId(lastVehiclePoolIdx));
            break;

        case VINTERACTION_STATE_IN_TRAIN:
            break;

        case VINTERACTION_STATE_ON_FOOT:
            if (g_LocalPlayerId == (int16_t)playerId)
                HUD_PrintTextMessage(GetLanguageTextString(aSpeed), 0);
            Pedestrian_SetRunSpeed(Pedestrian_GetFromId(lastVehiclePoolIdx), 1);
            Player_SetInvincibility(playerId, 375);
            break;

        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 347, lastVehicleState);
            break;
        }
        break;

    case 9:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString(aBribe), 0);
        pedHandle = Player_GetPedHandle(playerId);
        Player_ResetWantedLevelByPedHandle(pedHandle);
        Player_ResetWantedPointsByPedHandle(pedHandle);
        break;

    case 10:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString(aArmour), 0);
        pPed = Pedestrian_GetFromId(Player_GetPedHandle((int16_t)playerId));
        Pedestrian_SetSurrenderLockState(pPed, 1);
#ifdef ATG_ENHANCEMENTS
        if (GameMode_IsModern())
            Player_SetIsArrestLockedTime(playerId, (int16_t)GameMode_AddVestCharges(Player_GetIsArrestLockedTime(playerId)));
        else
#endif
            Player_SetIsArrestLockedTime(playerId, 3);
        break;

    case 11:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString(aMultiplier), 0);
        Player_PickupAddScoreMultiplier(playerId, 1);
        break;

    case 12:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString(aJailFree), 0);
        Player_SetKeepWeaponsTrue(playerId);
        break;

    case 13:
        if (g_LocalPlayerId == playerId)
            HUD_PrintTextMessage(GetLanguageTextString(aLife), 0);
        Player_AddLife(playerId);
        break;

    case 14: /* help sign */
        sprintf(g_szStringScratchpad, "help%d", pickupPayload);
        HUD_TriggerDispatchNotification(3u, GetLanguageTextString(g_szStringScratchpad));
        break;

    case 15:
        if (g_LocalPlayerId == playerId)
        {
            HUD_PrintTextMessage(GetLanguageTextString(aLife), 0);
            Audio_SetDefaultAmbientVolumes(11);
        }
        Player_AddLife(playerId);
        break;
    }

    /* pickup sound: 2 for weapons, otherwise 3/4 alternating by type */
    if (g_MapObjectTable[i].objectType >= 1 && g_MapObjectTable[i].objectType <= 4)
        Audio_PlaySpatialWorldSFX_IfInitialized(worldX, worldY, g_MapObjectTable[i].gridZ, 2);
    else if (g_MapObjectTable[i].objectType % 2)
        Audio_PlaySpatialWorldSFX_IfInitialized(worldX, worldY, g_MapObjectTable[i].gridZ, 3);
    else
        Audio_PlaySpatialWorldSFX_IfInitialized(worldX, worldY, g_MapObjectTable[i].gridZ, 4);

    /* free the slot */
    g_MapObjectTable[i].pickupPayload = 0;
    g_MapObjectTable[i].gridX = 0;
    g_MapObjectTable[i].gridY = 0;
    g_MapObjectTable[i].gridZ = 0;
    g_MapObjectTable[i].instanceHandle = -1;
    g_MapObjectTable[i].state = 0;
    g_MapObjectTable[i].objectType = 0;
}

//----- (0040C0B0) -------------------------------------------------------- 100%
// pickupSource is unused here; retail callers pass 0 (vehicle hit) or 2 (ped contact).
void Player_CollectMapObjectPickup(int32_t playerId, int32_t worldX, int32_t worldY, int32_t pickupSource)
{
    Player_ApplyMapObjectPickupInline(playerId, worldX, worldY);
}
