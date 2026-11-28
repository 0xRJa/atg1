#include "campaign_driveby.h"
#include "campaign.h"
#include "vehicle.h"
#include "player.h"
#include "netplayer.h"
#include "ped.h"
#include "gmath.h"
#include <string.h>

/* Gta_61.exe: vehicle DWORD +0, stride 668; host sidecar keeps retail's
   664-byte vehicle record unchanged. Handlers 0045C160/0045C1D0. */
static bool vehicleDriveBy[MAX_VEHICLES];
static bool playerDriveBy;
static bool fireHeld[4];
static int16_t fireCooldown[4];

void Campaign_SetDriveByFireHeld(int32_t playerId, bool pressed)
{
    if (Campaign_IsLondon61() && (uint32_t)playerId < 4)
        fireHeld[playerId] = pressed;
}

void Campaign_SetPlayerDriveBy(bool enabled)
{
    /* 1961 0045C0E0/0045C120 set global 00571ADC. */
    if (Campaign_IsLondon61()) playerDriveBy = enabled;
}

void Campaign_SetVehicleDriveBy(int16_t vehicleId, bool enabled)
{
    if (Campaign_IsLondon61() && (uint16_t)vehicleId < MAX_VEHICLES)
        vehicleDriveBy[vehicleId] = enabled;
}

void Campaign_ResetVehicleDriveBy(int16_t vehicleId)
{
    /* 1961 runtime initializer 0040BEAA clears the flag. Also clear on slot
       allocation as a host lifetime rule, so flags cannot follow reused IDs. */
    if ((uint16_t)vehicleId < MAX_VEHICLES) vehicleDriveBy[vehicleId] = false;
}

void Campaign_ResetDriveBy(void)
{
    /* Host campaign lifetime boundary; no equivalent 1961 routine claimed. */
    memset(vehicleDriveBy, 0, sizeof(vehicleDriveBy));
    playerDriveBy = false;
    memset(fireHeld, 0, sizeof(fireHeld));
    memset(fireCooldown, 0, sizeof(fireCooldown));
}

void Campaign_ProcessDriveBy(int32_t playerId)
{
    int16_t vehicleId;
    int32_t heading;
    int32_t sideHeading;
    int32_t weapon;
    VehicleEntityMaster* vehicle;
    PedEntityStruct shot;
    if (!Campaign_IsLondon61() || (uint32_t)playerId >= 4)
        return;
    if (Player_GetLastVehicleInteractionState(playerId) != VINTERACTION_STATE_DRIVING)
    {
        fireHeld[playerId] = false;
        fireCooldown[playerId] = 0;
        return;
    }
    /* Host adaptation: input packets report button transitions, not every held
       frame. Tick the retained fire state and weapon cooldown independently. */
    if (fireCooldown[playerId] > 0)
        --fireCooldown[playerId];
    if (!fireHeld[playerId] || fireCooldown[playerId] > 0)
        return;
    vehicleId = Player_GetLastVehiclePoolIndex(playerId);
    if ((uint16_t)vehicleId >= MAX_VEHICLES || (!playerDriveBy && !vehicleDriveBy[vehicleId]))
        return;
    weapon = Player_GetCurrentWeapon(playerId);
    if (weapon < 1 || weapon > 4)
        return;
    /* 1961 00484E9C..00484FA2 (1969 cheat path 00484580): copy the driver,
       move the temporary firing origin to the door, then run weapon logic.
       g_SineTable stores the X basis; +256 is the Y basis. */
    vehicle = Vehicle_GetFromId(vehicleId);
    shot = *Pedestrian_GetFromId(Player_GetPedHandle(playerId));
    /* Host correction: the real dispatcher (1961 0046DE40, GTA1 004470B0)
       rejects a positive cooldown or an unset firing flag. Driver pedestrians
       skip the on-foot cooldown tick, so copying a machine-gun cooldown of 1
       can suppress car shots. This tick represents an active held-fire request
       whose sidecar cooldown has elapsed: prepare only the temporary shot.
       This normalization is a host adaptation, not an asserted EXE match. */
    shot.equipped_weapon_type = weapon;
    shot.attack_cooldown = 0;
    shot.isActivelyFiring = 1;
    heading = vehicle->physics_state.angle & 1023;
    sideHeading = (heading + 256) & 1023;
    shot.physics.worldX = vehicle->physics_state.worldX +
        (vehicle->door_rpy + 2) * g_SineTable[sideHeading] + vehicle->door_rpx * g_SineTable[heading];
    shot.physics.worldY = vehicle->physics_state.worldY +
        (vehicle->door_rpy + 2) * g_SineTable[sideHeading + 256] + vehicle->door_rpx * g_SineTable[heading + 256];
    shot.physics.worldZ = vehicle->physics_state.worldZ;
    shot.physics.angle = (int16_t)((heading - 128) & 1023);
    shot.healthPercent = 100;
    AI_ProcessFireWeapon(&shot);
    /* Preserve the weapon helper's cadence across temporary copies: pistol 10,
       machine gun 1, rockets 20, flamethrower 1 (player-controlled shooter).
       A declined spawn (pool full, origin in a wall) leaves cooldown 0 and is
       still charged, as on foot: Gta_61.exe pistol helper 004B5200 sets +5D
       only after a successful spawn (failures jump to 004B5382), 004B5400 sets
       1 unconditionally, and every dispatcher case reaches 0046DFAB, the
       position of GTA1's ammo-consumption call. GTA1 Ped_ProcessBulletFire and
       Weapon_FireRocketProjectile agree. Retrying on each held tick follows
       from the host scheduling adaptation above, not from the EXE. */
    fireCooldown[playerId] = shot.attack_cooldown;
}
