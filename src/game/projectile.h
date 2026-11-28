#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "compat_stdint.h"
#include "prop.h"
#include "renderstate.h"
#include "ped.h"

void Projectile_UpdateAll();
void Projectile_SetActiveProjectileCountZero();
char RenderState_ResolveGroundZ(RenderState* a1);
void Ped_ProcessBulletFire(PedEntityStruct* a1);
void Weapon_FireMachineGun(PedEntityStruct* param_1);
void Weapon_FireFlameEmitter(PedEntityStruct* param_1);
void Weapon_FireRocketProjectile(PedEntityStruct* a1);
void Vehicle_TryFireWeapon(VehicleEntityMaster* param_1);
void Projectile_HandleTileCollision(
    GlobalObjectEntry* projectile,
    uint8_t tileX,
    uint8_t tileY,
    uint8_t layerZ);

#endif
