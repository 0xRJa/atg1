#include "projectile.h"
#include "system.h"
#include "collision.h"
#include "prop.h"
#include "fx.h"
#include "ped.h"
#include "gmath.h"
#include "vehicle.h"
#include "triggers.h"
#include "sound.h"
#include "pickup.h"
#include "scriptparse.h"
#include "radio.h"
#include "road.h"
#include "map.h"
#include "vehiclehit.h"
#include "player.h"
#include "tileattr.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Weapon_FireFlameEmitter */

CollisionFootprint3D pBox; // idb

int16_t g_ActiveProjectileCount;
int16_t g_ActiveProjectilesPool[40];

//----- (00424870) --------------------------------------------------------
void Projectile_SetActiveProjectileCountZero()
{
    g_ActiveProjectileCount = 0;
}

//----- (00424880) --------------------------------------------------------
void Projectile_RemoveFromActivePool(int16_t projectileId)
{
    GlobalObjectEntry* GlobalObjectById; // eax
    int16_t i; // di
    int16_t v3; // cx
    int16_t* v4; // eax

    GlobalObjectById = Game_GetGlobalObjectById(projectileId);
    if (!GlobalObjectById->actionTimer)
    {
        GlobalObjectById->actionTimer = 1;
        if (g_ActiveProjectileCount > 1)
        {
            for (i = 0; i < g_ActiveProjectileCount; ++i)
            {
                if (g_ActiveProjectilesPool[i] == projectileId)
                {
                    v3 = g_ActiveProjectilesPool[g_ActiveProjectileCount - 1];
                    v4 = &g_ActiveProjectilesPool[g_ActiveProjectileCount - 1];
                    --g_ActiveProjectileCount;
                    g_ActiveProjectilesPool[i] = v3;
                    *v4 = -1;
                    Projectile_DestroyEntity(projectileId);
                }
            }
        }
        else
        {
            if (g_ActiveProjectileCount == 1)
            {
                --g_ActiveProjectileCount;
                if (projectileId == g_ActiveProjectilesPool[0])
                {
                    g_ActiveProjectilesPool[0] = -1;
                    Projectile_DestroyEntity(projectileId);
                }
            }
        }
    }
}

/* Inlined into Projectile_UpdateAll (no separate retail function). Retail returns the
   hit flag in AL and shares the HandleTileCollision call between both hit paths. */
static __inline bool Projectile_TestTileHit(GlobalObjectEntry* obj, CollisionFootprint3D* box)
{
    int32_t tileX;
    uint8_t tileY;
    uint8_t tileZ;
    int32_t outTileX;
    FixedUnion outTileY;
    int32_t outLayer;

    tileX = obj->physics.worldX >> 22;
    tileY = obj->physics.worldY >> 22;
    if (obj->physics.worldZ < 0)
        tileZ = 0;
    else
        tileZ = obj->physics.worldZ >> 22;
    if ((g_WorldGridTileMapArray[tileZ][tileY][(uint8_t)tileX] & 0x70) == 0x50)
    {
        Projectile_HandleTileCollision(obj, tileX, tileY, tileZ);
        return 1;
    }
    Collision_UpdateActiveAABB(box);
    if (Collision_TestWallsWithTileOutput(box, 0, &outTileX, &outTileY, &outLayer) == -1)
        return 0;
    Projectile_HandleTileCollision(obj, outTileX, outTileY.fpAsInt, outLayer);
    return 1;
}

//----- (00424930) --------------------------------------------------------
void Projectile_UpdateAll()
{
    GlobalObjectEntry* obj;
    object_info_struct* info;
    CollisionFootprint3D* box;
    SpatialGridLinkNode* node;
    PedEntityStruct* shooter;
    PedEntityStruct* ped;
    PedEntityStruct* driver;
    VehicleEntityMaster* vehicle;
    int32_t x;
    int32_t y;
    int32_t groundZ;
    int32_t player;
    int32_t score;
    int16_t playerId;
    int16_t i;
    int16_t attackerId;
    int16_t shooterId;
    int16_t damage;
    int16_t objectId;
    int16_t wantedPoints;
    bool remove;
    bool ignoreVehicle;
    bool damageVehicle;
    bool targetIsCop;
    bool shooterIsCop;
    bool targetIsGang;
    bool shooterIsGang;

    ignoreVehicle = 0;
    box = 0;
    if (g_ActiveProjectileCount > 0)
    {
        for (i = 0; i < g_ActiveProjectileCount; i++)
        {
            remove = 0;
            obj = Game_GetGlobalObjectById(g_ActiveProjectilesPool[i]);
            info = g_pObjectInfoTableTrack[obj->objectTypeId];
            AI_AlertPedestriansToThreat(
                obj->physics.worldX,
                obj->physics.worldY,
                obj->physics.worldZ,
                obj->parent_entity_id);
            attackerId = Player_FindWithPedHandle(obj->parent_entity_id);
            if (obj->spriteOffsetIndex != 0
                && (int32_t)(obj->physics.worldX & 0xFFC00000) > 0
                && (int32_t)(obj->physics.worldX & 0xFFC00000) < 0x3FC00000
                && (int32_t)(obj->physics.worldY & 0xFFC00000) > 0
                && (int32_t)(obj->physics.worldY & 0xFFC00000) < 0x3FC00000)
            {
                Collision_UnregisterObjectFromGrid(obj, &obj->physics);
                x = obj->physics.worldX + obj->currentSpeed * g_SineTable[obj->movementAngle];
                y = obj->physics.worldY + obj->currentSpeed * g_SineTable[obj->movementAngle + 256];
                obj->physics.worldX = x;
                obj->physics.worldY = y;
                if (obj->hasAirborneDecoupledFlag)
                    obj->hasAirborneDecoupledFlag--;
                else
                    SpatialGrid_RegisterObject(SPATIAL_TYPE_OBJECT, obj->entityId, obj, &obj->physics, x, y);

                switch (obj->objectType)
                {
                case 31:
                    groundZ = Map_GetTerrainHeightAt(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ - 0x200000) - 0x30000;
                    if (obj->physics.worldZ + 0x200000 > groundZ)
                        obj->physics.worldZ = groundZ;
                    RenderState_ResolveGroundZ(&obj->physics);
                    box = Collision_BuildBoundingMatrix(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ,
                        4,
                        obj->currentSpeed,
                        obj->physics.angle,
                        16,
                        &pBox);
                    if (obj->actionTimer >= 25)
                    {
                        obj->actionTimer = 0;
                        groundZ = Map_GetTerrainHeightAt(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ) - 0x20000;
                        FX_SpawnClusterExplosion(
                            obj->physics.worldX,
                            obj->physics.worldY,
                            groundZ,
                            Player_FindWithPedHandle(obj->parent_entity_id));
                        remove = 1;
                        break;
                    }
                    obj->spriteOffsetIndex++;
                    if (obj->spriteOffsetIndex == 4)
                        obj->spriteOffsetIndex = 1;
                    Traffic_SetSpriteIdAndInfo(&obj->physics, info->spr_num + obj->spriteOffsetIndex);
                    if (obj->currentSpeed < 15)
                        obj->currentSpeed += 3;
                    shooter = Pedestrian_GetFromId(obj->parent_entity_id);
                    node = SpatialGrid_QueryProximityArea(box, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node)
                    {
                        if (node->pEntityStruct.pGlobalObj->objectTypeId == 84)
                        {
                            MapObject_SetDestroyedState(
                                node->pEntityStruct.pGlobalObj->physics.worldX,
                                node->pEntityStruct.pGlobalObj->physics.worldY);
                            SetSpatialQueryMutexLockZero();
                            FX_SpawnClusterExplosion(
                                obj->physics.worldX,
                                obj->physics.worldY,
                                obj->physics.worldZ,
                                Player_FindWithPedHandle(obj->parent_entity_id));
                            remove = 1;
                            obj->actionTimer = 0;
                        }
                        else
                        {
                            SetSpatialQueryMutexLockZero();
                        }
                    }
                    else
                    {
                        SetSpatialQueryMutexLockZero();
                        node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                        if (node)
                        {
                            SetSpatialQueryMutexLockZero();
                            do
                            {
                                ped = node->pEntityStruct.pMasterEntity;
                                if (ped->globalObjectsPoolIndex < 0
                                    && obj->parent_entity_id != ped->entity_id
                                    && ped->healthPercent > 0
                                    && !shooter->is_surrender_locked
                                    && ped->ai_role != PED_AI_ROLE_DRIVER
                                    && ped->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
                                    && ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
                                {
                                    FX_SpawnClusterExplosion(
                                        obj->physics.worldX,
                                        obj->physics.worldY,
                                        obj->physics.worldZ,
                                        Player_FindWithPedHandle(obj->parent_entity_id));
                                    remove = 1;
                                    break;
                                }
                                node = node->pNextNode;
                            } while (node);
                        }
                        SetSpatialQueryMutexLockZero();
                    }
                    SetSpatialQueryMutexLockZero();
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    SetSpatialQueryMutexLockZero();
                    if (node)
                    {
                        vehicle = node->pEntityStruct.pVehicle;
                        if (vehicle->currentDriverEntityHandle == -1 || obj->parent_entity_id != vehicle->currentDriverEntityHandle)
                        {
                            damage = vehicle->damagePercent;
                            score = 0;
                            vehicle->damagePercent = damage + 25;
                            if (vehicle->damagePercent >= 100 || vehicle->model_id != 37)
                            {
                                vehicle->damagePercent = 100;
                                if (obj->parent_entity_id > -1)
                                    vehicle->attacking_player_id = Player_FindWithPedHandle(obj->parent_entity_id);
                            }
                            if (vehicle->model_id != 47)
                            {
                                if (vehicle->currentDriverEntityHandle != -1)
                                {
                                    Pedestrian_SetHealthPercentage(vehicle->currentDriverEntityHandle, 0);
                                    driver = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
                                    if (driver->killerPedHandle == -1)
                                        driver->killerPedHandle = obj->parent_entity_id;
                                }
                                player = Player_FindWithPedHandle(obj->parent_entity_id);
                                if (damage < 100)
                                {
                                    if (player != -1)
                                    {
                                        switch (obj->objectType)
                                        {
                                        case 31:
                                            score = 100;
                                            break;
                                        default:
                                            sys_FatalEngineError(ERR_INVALID_CASE, 379, obj->objectType);
                                        }
                                        if (vehicle->damagePercent != 100)
                                            Player_AddScore(
                                                player,
                                                score,
                                                obj->physics.worldX,
                                                obj->physics.worldY,
                                                obj->physics.worldZ,
                                                1);
                                    }
                                    FX_SpawnClusterExplosion(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, player);
                                }
                                else
                                {
                                    FX_SpawnClusterExplosion(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, player);
                                    vehicle->damagePercent = damage;
                                }
                                remove = 1;
                                obj->actionTimer = 0;
                            }
                        }
                    }
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    SetSpatialQueryMutexLockZero();
                    if (node)
                    {
                        switch (obj->objectType)
                        {
                        case 31:
                            break;
                        case 74:
                            GlobalObject_SpawnAmbientEntity(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 13, 0);
                            Audio_PlaySpatialWorldSFX_IfInitialized(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 43);
                            break;
                        case 75:
                            break;
                        default:
                            sys_FatalEngineError(ERR_INVALID_CASE, 380, obj->objectType);
                        }
                        obj->actionTimer = 0;
                        remove = 1;
                    }
                    break;

                case 74:
                    groundZ = Map_GetTerrainHeightAt(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ - 0x200000) - 0x30000;
                    if (obj->physics.worldZ + 0x200000 > groundZ)
                        obj->physics.worldZ = groundZ;
                    RenderState_ResolveGroundZ(&obj->physics);
                    box = Collision_BuildBoundingMatrix(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ,
                        2,
                        obj->currentSpeed,
                        obj->physics.angle,
                        16,
                        &pBox);
                    node = SpatialGrid_QueryProximityArea(box, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node && node->pEntityStruct.pGlobalObj->objectTypeId == 84)
                    {
                        MapObject_SetDestroyedState(
                            node->pEntityStruct.pGlobalObj->physics.worldX,
                            node->pEntityStruct.pGlobalObj->physics.worldY);
                        SetSpatialQueryMutexLockZero();
                        remove = 1;
                        obj->actionTimer = 0;
                    }
                    else
                    {
                        SetSpatialQueryMutexLockZero();
                    }
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node)
                    {
                        shooterId = obj->parent_entity_id;
                        ped = node->pEntityStruct.pMasterEntity;
                        if (ped->entity_id == shooterId)
                        {
                            do
                            {
                                ped = node->pEntityStruct.pMasterEntity;
                                node = node->pNextNode;
                            } while (node);
                        }
                        if (ped->entity_id != shooterId
                            && ped->ai_role != PED_AI_ROLE_DRIVER
                            && ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13
                            && ped->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
                            && (ped->healthPercent > 0 || ped->ai_role == PED_AI_ROLE_ARRESTED)
                            && (ped->likelyFactionId != 2 || ped->targetVehicleHandle == -1))
                        {
                            shooter = Pedestrian_GetFromId(shooterId);
                            targetIsCop = 0;
                            shooterIsCop = 0;
                            targetIsGang = 0;
                            shooterIsGang = 0;
                            switch (ped->spriteRemap)
                            {
                            case 24:
                            case 26:
                            case 27:
                            case 28:
                            case 29:
                            case 30:
                            case 34:
                            case 48:
                            case 57:
                                targetIsCop = 1;
                                break;
                            case 37:
                            case 41:
                            case 43:
                            case 44:
                            case 45:
                            case 46:
                            case 47:
                                targetIsGang = 1;
                                break;
                            }
                            if (shooter->isPlayerControlled == 1)
                            {
                                shooterIsGang = 1;
                                if (ped->isPlayerControlled == 1)
                                    targetIsGang = 0;
                            }
                            switch (shooter->spriteRemap)
                            {
                            case 24:
                            case 26:
                            case 27:
                            case 28:
                            case 29:
                            case 30:
                            case 34:
                            case 48:
                            case 57:
                                shooterIsCop = 1;
                                break;
                            case 41:
                            case 43:
                            case 44:
                            case 45:
                            case 46:
                            case 47:
                                shooterIsGang = 1;
                                break;
                            }
                            if ((ped->likelyFactionId != 1 || shooter->likelyFactionId != 1)
                                && (targetIsCop != 1 || shooterIsCop != 1)
                                && (targetIsGang != 1 || shooterIsGang != 1))
                            {
                                objectId = GlobalObject_SpawnAmbientEntity(
                                    obj->physics.worldX,
                                    obj->physics.worldY,
                                    obj->physics.worldZ,
                                    13,
                                    0);
                                if (objectId > -1)
                                    Game_GetGlobalObjectById(objectId)->physics.paletteId = 15;
                                if (ped->is_surrender_locked == 1)
                                {
                                    /* Retail (00425049) also pushes a second argument 1, which the callee ignores. */
                                    if (ped->spriteRemap == 37)
                                        ((void (*)(int16_t, int32_t))Player_DecrementArrestLocked)(Player_FindWithPedHandle(ped->entity_id), 1);
                                }
                                else if (ped->activeState < PED_STATE_PROJECTILE_DEATH_BACKWARD_1)
                                {
                                    if ((abs(ped->physics.angle - obj->physics.angle) & 0x3FF) > 0x100)
                                    {
                                        ped->activeState = PED_STATE_PROJECTILE_DEATH_BACKWARD_1;
                                        ped->physics.angle = (obj->physics.angle + 512) & 0x3FF;
                                    }
                                    else
                                    {
                                        ped->activeState = PED_STATE_PROJECTILE_DEATH_FORWARD_1;
                                        ped->physics.angle = obj->physics.angle;
                                    }
                                    ped->ai_role = PED_AI_ROLE_UNKNOWN_5;
                                    ped->combatState = COMBAT_STATE_NONE;
                                    ped->movementSpeed = 25 - obj->actionTimer;
                                    ped->attachmentType = 0;
                                    ped->parentVehicleId = 0;
                                    ped->killerPedHandle = obj->parent_entity_id;
                                    Radio_DispatchScannerEvent(
                                        1,
                                        obj->parent_entity_id,
                                        8,
                                        ped->physics.worldX,
                                        ped->physics.worldY,
                                        ped->physics.worldZ);
                                }
                                obj->actionTimer = 0;
                            }
                            remove = 1;
                        }
                    }
                    SetSpatialQueryMutexLockZero();
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node)
                    {
                        damageVehicle = 1;
                        vehicle = node->pEntityStruct.pVehicle;
                        shooter = Pedestrian_GetFromId(obj->parent_entity_id);
                        if ((shooter->persistenceTier == 1 && (vehicle->model_id == 4 || vehicle->model_id == 32))
                            || vehicle->model_id == 47)
                        {
                            if (vehicle->currentDriverEntityHandle > -1)
                            {
                                if (Pedestrian_GetFromId(vehicle->currentDriverEntityHandle)->isPlayerControlled == 1)
                                {
                                    ignoreVehicle = 0;
                                }
                                else
                                {
                                    if (shooter->spriteRemap != 51)
                                        ignoreVehicle = 1;
                                    if (vehicle->model_id == 47)
                                        ignoreVehicle = 0;
                                }
                            }
                            else if (vehicle->currentDriverEntityHandle == shooter->entity_id
                                || shooter->targetVehicleHandle == shooter->entity_id
                                || vehicle->vehicle_id == shooter->targetVehicleHandle)
                            {
                                ignoreVehicle = 1;
                            }
                        }
                        else
                        {
                            switch (shooter->spriteRemap)
                            {
                            case 24:
                            case 26:
                            case 27:
                            case 28:
                            case 29:
                            case 30:
                            case 31:
                            case 32:
                            case 41:
                            case 43:
                            case 44:
                            case 45:
                            case 46:
                            case 47:
                                damageVehicle = 0;
                                if (vehicle->currentDriverEntityHandle != -1)
                                {
                                    if (Pedestrian_GetFromId(vehicle->currentDriverEntityHandle)->isPlayerControlled == 1)
                                    {
                                        if (vehicle->driverAIClass == VEHICLE_CONTROL_DIRECT)
                                        {
                                            damageVehicle = 0;
                                        }
                                        else
                                        {
                                            ignoreVehicle = 0;
                                            damageVehicle = 1;
                                        }
                                    }
                                    else
                                    {
                                        damageVehicle = 0;
                                        ignoreVehicle = 0;
                                    }
                                }
                                break;
                            case 48:
                            case 57:
                                ignoreVehicle = 0;
                                break;
                            }
                        }
                        if (!ignoreVehicle)
                        {
                            damage = vehicle->damagePercent;
                            if (damage < 75)
                            {
                                if (damageVehicle == 1)
                                {
                                    if (vehicle->car_vtype == V_BUS
                                        || vehicle->car_vtype == V_FRONT_OF_JUGGERNAUT
                                        || vehicle->car_vtype == V_BACK_OF_JUGGERNAUT
                                        || vehicle->model_id == 26)
                                        damage += 2;
                                    else
                                        damage += 5;
                                    vehicle->damagePercent = damage;
                                    Audio_PlaySpatialWorldSFX_IfInitialized(
                                        vehicle->physics_state.worldX,
                                        vehicle->physics_state.worldY,
                                        vehicle->physics_state.worldZ,
                                        43);
                                }
                                if (shooter->spriteRemap == 37 && vehicle->model_id == 4
                                    && !Player_GetWantedLevel(Player_FindWithPedHandle(shooter->entity_id)))
                                {
                                    wantedPoints = Player_GetWantedPoints(Player_FindWithPedHandle(shooter->entity_id));
                                    switch (Game_GetOverridenMissionId())
                                    {
                                    case 1:
                                    case 2:
                                        if (wantedPoints <= 151)
                                        {
                                            Player_SetWantedLevelByPedHandle(shooter->entity_id, 1);
                                            Player_ResetWantedPointsByPedHandle(shooter->entity_id);
                                            Player_AddWantedPointsByPedHandle(shooter->entity_id, 152);
                                        }
                                        break;
                                    case 102:
                                    case 103:
                                        if (wantedPoints <= 101)
                                        {
                                            Player_SetWantedLevelByPedHandle(shooter->entity_id, 1);
                                            Player_ResetWantedPointsByPedHandle(shooter->entity_id);
                                            Player_AddWantedPointsByPedHandle(shooter->entity_id, 102);
                                        }
                                        break;
                                    default:
                                        if (wantedPoints <= 101)
                                        {
                                            Player_SetWantedLevelByPedHandle(shooter->entity_id, 1);
                                            Player_ResetWantedPointsByPedHandle(shooter->entity_id);
                                            Player_AddWantedPointsByPedHandle(shooter->entity_id, 102);
                                        }
                                        break;
                                    }
                                }
                                Radio_DispatchScannerEvent(
                                    1,
                                    obj->parent_entity_id,
                                    7,
                                    vehicle->physics_state.worldX,
                                    vehicle->physics_state.worldY,
                                    vehicle->physics_state.worldZ);
                                GlobalObject_SpawnAmbientEntity(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 13, 0);
                                if (Player_FindWithPedHandle(obj->parent_entity_id) > -1)
                                    Player_AddScore(
                                        Player_FindWithPedHandle(obj->parent_entity_id),
                                        10,
                                        vehicle->physics_state.worldX,
                                        vehicle->physics_state.worldY,
                                        vehicle->physics_state.worldZ,
                                        1);
                                if (vehicle->driverAIClass == VEHICLE_CONTROL_DIRECT)
                                {
                                    if (vehicle->currentVelocitySigned > 0)
                                    {
                                        vehicle->current_applied_force = 20;
                                    }
                                    else if (vehicle->currentDriverEntityHandle != -1)
                                    {
                                        driver = Pedestrian_GetFromId(vehicle->currentDriverEntityHandle);
                                        if (Math_GetRandomShort() > 10000)
                                        {
                                            SetSpatialQueryMutexLockZero();
                                            driver->ownerEntityHandle = obj->parent_entity_id;
                                            if (driver->isPlayerControlled != 1 && vehicle->scriptObjectType < 0)
                                                Vehicle_ProcessOccupantExit(vehicle->vehicle_id);
                                        }
                                        else if (driver->isPlayerControlled != 1)
                                        {
                                            Vehicle_ParkEntity(vehicle->vehicle_id);
                                        }
                                    }
                                }
                            }
                            else if (damage < 100 && damage >= 75)
                            {
                                vehicle->damagePercent = 100;
                                vehicle->attacking_player_id = attackerId;
                                Radio_DispatchScannerEvent(
                                    1,
                                    obj->parent_entity_id,
                                    7,
                                    vehicle->physics_state.worldX,
                                    vehicle->physics_state.worldY,
                                    vehicle->physics_state.worldZ);
                                playerId = Player_FindWithPedHandle(obj->parent_entity_id);
                                if (playerId > -1)
                                    Player_AddScore(
                                        playerId,
                                        150,
                                        vehicle->physics_state.worldX,
                                        vehicle->physics_state.worldY,
                                        vehicle->physics_state.worldZ,
                                        1);
                            }
                            else if (damage >= 100)
                            {
                                GlobalObject_SpawnAmbientEntity(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 13, 0);
                            }
                            remove = 1;
                            obj->actionTimer = 0;
                        }
                    }
                    SetSpatialQueryMutexLockZero();
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    SetSpatialQueryMutexLockZero();
                    if (node)
                    {
                        switch (obj->objectType)
                        {
                        case 31:
                            break;
                        case 74:
                            GlobalObject_SpawnAmbientEntity(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 13, 0);
                            Audio_PlaySpatialWorldSFX_IfInitialized(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 43);
                            break;
                        case 75:
                            break;
                        default:
                            sys_FatalEngineError(ERR_INVALID_CASE, 380, obj->objectType);
                        }
                        remove = 1;
                        obj->actionTimer = 0;
                    }
                    obj->actionTimer--;
                    if (obj->actionTimer <= 0)
                        remove = 1;
                    break;

                case 75:
                    groundZ = Map_GetTerrainHeightAt(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ - 0x200000) - 0x30000;
                    if (obj->physics.worldZ + 0x200000 > groundZ)
                        obj->physics.worldZ = groundZ;
                    RenderState_ResolveGroundZ(&obj->physics);
                    box = Collision_BuildBoundingMatrix(
                        obj->physics.worldX,
                        obj->physics.worldY,
                        obj->physics.worldZ,
                        4,
                        obj->currentSpeed,
                        obj->physics.angle,
                        16,
                        &pBox);
                    if (++obj->spriteOffsetIndex == 11)
                    {
                        obj->actionTimer = 0;
                        remove = 1;
                        break;
                    }
                    Traffic_SetSpriteIdAndInfo(&obj->physics, info->spr_num + obj->spriteOffsetIndex);
                    if (obj->currentSpeed < 7)
                    {
                        obj->currentSpeed += 2;
                        if (obj->currentSpeed > 7)
                            obj->currentSpeed = 7;
                    }
                    shooter = Pedestrian_GetFromId(obj->parent_entity_id);
                    node = SpatialGrid_QueryProximityArea(box, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node && node->pEntityStruct.pGlobalObj->objectTypeId == 84)
                    {
                        MapObject_SetDestroyedState(
                            node->pEntityStruct.pGlobalObj->physics.worldX,
                            node->pEntityStruct.pGlobalObj->physics.worldY);
                        SetSpatialQueryMutexLockZero();
                        remove = 1;
                        obj->actionTimer = 0;
                    }
                    else
                    {
                        SetSpatialQueryMutexLockZero();
                    }
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (node
                        && (vehicle = node->pEntityStruct.pVehicle)->model_id != 47
                        && obj->parent_entity_id != vehicle->vehicle_id
                        && vehicle->damagePercent < 100)
                    {
                        vehicle->damagePercent += 15;
                        if (vehicle->damagePercent >= 100)
                        {
                            vehicle->damagePercent = 100;
                            vehicle->attacking_player_id = attackerId;
                        }
                        if (vehicle->currentDriverEntityHandle != -1
                            && vehicle->driverAIClass != VEHICLE_CONTROL_PARKED
                            && vehicle->scriptObjectType < 0
                            && vehicle->model_id != 4)
                        {
                            SetSpatialQueryMutexLockZero();
                            Vehicle_ProcessOccupantExit(vehicle->vehicle_id);
                            vehicle->is_emergency_braking = 1;
                        }
                        obj->actionTimer = 0;
                        SetSpatialQueryMutexLockZero();
                        playerId = Player_FindWithPedHandle(shooter->entity_id);
                        if (playerId > -1)
                            Player_AddScore(
                                playerId,
                                10,
                                obj->physics.worldX,
                                obj->physics.worldY,
                                obj->physics.worldZ,
                                1);
                        remove = 1;
                        break;
                    }
                    SetSpatialQueryMutexLockZero();
                    for (node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                        node;
                        node = node->pNextNode)
                    {
                        ped = node->pEntityStruct.pMasterEntity;
                        if (ped->globalObjectsPoolIndex < 0
                            && obj->parent_entity_id != ped->entity_id
                            && ped->healthPercent > 0
                            && ped->ai_role != PED_AI_ROLE_DRIVER
                            && ped->combatState != PED_BEHAVIOR_VEHICLE_BOARDING
                            && ped->combatState != PED_BEHAVIOR_VEHICLE_TRANSITION_13)
                        {
                            ped->globalObjectsPoolIndex = Object_SpawnDynamicEventDrop(
                                ped->physics.worldX,
                                ped->physics.worldY,
                                ped->physics.worldZ - 0x10000,
                                46,
                                ped->entity_id,
                                2);
                            ped->killerPedHandle = obj->parent_entity_id;
                            Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 24);
                            if (ped->isPlayerControlled != 1)
                            {
                                ped->ai_role = PED_AI_ROLE_FLEEING;
                                ped->ownerEntityHandle = -1;
                                if (obj->parent_entity_id > -1)
                                {
                                    driver = Pedestrian_GetFromId(obj->parent_entity_id);
                                    ped->sourceX = driver->physics.worldX;
                                    ped->sourceY = driver->physics.worldY;
                                    ped->physics.angle = driver->physics.angle;
                                }
                                else
                                {
                                    ped->sourceX = ped->physics.worldX;
                                    ped->sourceY = ped->physics.worldY;
                                }
                                ped->movementSpeed = 4;
                                Radio_DispatchScannerEvent(
                                    1,
                                    obj->parent_entity_id,
                                    8,
                                    ped->physics.worldX,
                                    ped->physics.worldY,
                                    ped->physics.worldZ);
                            }
                            playerId = Player_FindWithPedHandle(obj->parent_entity_id);
                            remove = 1;
                            if (playerId > -1)
                                ScoreSystem_OnEntityDestroyed(ped, 8);
                        }
                    }
                    SetSpatialQueryMutexLockZero();
                    node = SpatialGrid_FindNearestEntity(box, SPATIAL_TYPE_TRAIN_CARRIAGE, SPATIAL_TYPE_OBJECT, obj->entityId);
                    SetSpatialQueryMutexLockZero();
                    if (node)
                    {
                        switch (obj->objectType)
                        {
                        case 31:
                            break;
                        case 74:
                            GlobalObject_SpawnAmbientEntity(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 13, 0);
                            Audio_PlaySpatialWorldSFX_IfInitialized(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, 43);
                            break;
                        case 75:
                            break;
                        default:
                            sys_FatalEngineError(ERR_INVALID_CASE, 380, obj->objectType);
                        }
                        obj->actionTimer = 0;
                        remove = 1;
                    }
                    break;
                }

                if (Projectile_TestTileHit(obj, box))
                    remove = 1;
                Collision_UpdateActiveAABB(box);
                if (Collision_CheckOBBAgainstTilemap(box) != -1)
                    remove = 1;
            }
            else
            {
                obj->actionTimer = 0;
                remove = 1;
            }
            if (remove == 1)
            {
                obj->actionTimer = 0;
                Projectile_RemoveFromActivePool(g_ActiveProjectilesPool[i]);
            }
        }
    }
}

//----- (00425C00) --------------------------------------------------------
void Projectile_HandleTileCollision(
    GlobalObjectEntry* projectile,
    uint8_t tileX,
    uint8_t tileY,
    uint8_t layerZ)
{
    uint16_t cached_tileY;
    uint16_t cached_layerZ;
    int32_t v4; // edi
    int32_t objectType; // eax
    bool v6; // al
    bool v7; // [esp+Dh] [ebp-Bh]
    bool v8; // [esp+Eh] [ebp-Ah]
    bool v9; // [esp+Fh] [ebp-9h]

    projectile->actionTimer = 0;
    v4 = Player_FindWithPedHandle(projectile->parent_entity_id);
    objectType = projectile->objectType;
    switch (objectType)
    {
    case 31:
    cached_layerZ = layerZ;
    cached_tileY = tileY;
        v7 = Obj_TrySpawnPropOnTileEdge(tileX, cached_tileY, cached_layerZ, 0, v4);
        v8 = Obj_TrySpawnPropOnTileEdge(tileX, cached_tileY, cached_layerZ, 1, v4);
        v9 = Obj_TrySpawnPropOnTileEdge(tileX, cached_tileY, cached_layerZ, 2, v4);
        v6 = Obj_TrySpawnPropOnTileEdge(tileX, cached_tileY, cached_layerZ, 3, v4);
        if (!v7 && !v8 && !v9 && !v6)
            FX_SpawnClusterExplosion(projectile->physics.worldX, projectile->physics.worldY, projectile->physics.worldZ, v4);
        break;
    case 74:
        GlobalObject_SpawnAmbientEntity(
            projectile->physics.worldX,
            projectile->physics.worldY,
            projectile->physics.worldZ,
            13,
            0);
        Audio_PlaySpatialWorldSFX_IfInitialized(
            projectile->physics.worldX,
            projectile->physics.worldY,
            projectile->physics.worldZ,
            43);
        break;
    case 75:
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_CASE, 378, projectile->objectType);
    }
}

//----- (00425D40) --------------------------------------------------------
char RenderState_ResolveGroundZ(RenderState* state)
{
    uint8_t upperTile;
    int32_t layer;
    int32_t tileX;
    int32_t tileY;
    int32_t worldZ;
    int32_t index;
    uint8_t tile;

    upperTile = 0;
    worldZ = state->worldZ;
    if (worldZ < 0)
        layer = 0;
    else
        layer = worldZ >> 22;
    tileX = state->worldX >> 22;
    tileY = state->worldY >> 22;
    index = (((layer << 8) + tileY) << 8) + tileX;
    tile = g_WorldGridTileMapArray[0][0][index];
    if (layer <= 4)
        upperTile = g_WorldGridTileMapArray[1][0][index];
    if ((tile & 0x80) || (upperTile & 0x80))
        state->groundZ = worldZ - 0x640000;
    else
        state->groundZ = worldZ - 0x100000;
    if (state->groundZ <= 0)
        state->groundZ = 1;
    return tile;
}

//----- (00425DB0) --------------------------------------------------------
void Ped_ProcessBulletFire(PedEntityStruct* a1)
{
    int32_t backY;
    int32_t muzzleY;
    int32_t backX;
    int32_t bulletX;
    CollisionFootprint3D box;
    int32_t bulletY;
    CollisionFootprint3D* pFootprint;
    int32_t originX;
    int16_t angle;
    GlobalObjectEntry* pBullet;
    int32_t originY;
    int32_t centerZ;
    int16_t objectId;
    int32_t originZ;
    int32_t sideX;
    int32_t muzzleX;
    int32_t sideY;

    if (g_ActiveProjectileCount < 40 && a1->healthPercent > 0)
    {
        angle = a1->physics.angle;
        originX = a1->physics.worldX;
        originY = a1->physics.worldY;
        originZ = a1->physics.worldZ;
        centerZ = originZ - 0x10000;
        if (a1->movementSpeed <= 2)
        {
            muzzleX = 2 * g_SineTable[angle];
            muzzleY = 2 * g_SineTable[angle + 256];
            bulletX = originX - muzzleX;
            bulletY = originY - muzzleY;
        }
        else
        {
            backX = 3 * g_SineTable[angle];
            sideX = 4 * g_SineTable[(angle - 256) & 0x3FF];
            backY = 3 * g_SineTable[angle + 256];
            sideY = 4 * g_SineTable[((angle - 256) & 0x3FF) + 256];
            bulletX = originX - backX + sideX;
            bulletY = originY - backY + sideY;
        }
        pFootprint = Collision_BuildBoundingMatrix(bulletX, bulletY, centerZ, 2, 15, angle, 16, &box);
        Collision_UpdateActiveAABB(pFootprint);
        if (Collision_CheckOBBAgainstTilemap(pFootprint) == -1)
        {
            objectId = GlobalObject_SpawnAmbientEntity(bulletX, bulletY, centerZ, 74, angle);
            if (objectId > -1)
            {
                g_ActiveProjectilesPool[g_ActiveProjectileCount++] = objectId;
                if (objectId != -1)
                {
                    pBullet = Game_GetGlobalObjectById(objectId);
                    pBullet->currentSpeed = 15;
                    pBullet->movementAngle = angle & 0x3FF;
                    pBullet->actionTimer = 20;
                    pBullet->parent_entity_id = a1->entity_id;
                    pBullet->objectType = 74;
                    a1->attack_cooldown = 10;
                    if (a1->isPlayerControlled != 1)
                        a1->attack_cooldown = 15;
                    if (a1->movementSpeed > 2)
                        pBullet->hasAirborneDecoupledFlag = 2;
                    Collision_UnregisterObjectFromGrid(pBullet, &pBullet->physics);
                }
            }
        }
    }
}

//----- (00425F30) --------------------------------------------------------
void Weapon_FireMachineGun(PedEntityStruct* param_1)
{
    Ped_ProcessBulletFire(param_1);
    param_1->attack_cooldown = 1;
}

//----- (00425F50) --------------------------------------------------------
void Weapon_FireFlameEmitter(PedEntityStruct* param_1)
{
    int16_t angle;
    int32_t originX;
    int32_t originY;
    int32_t centerZ;
    int32_t flameX;
    int32_t flameY;
    CollisionFootprint3D* pFootprint;
    int16_t objectId;
    GlobalObjectEntry* pFlame;
    CollisionFootprint3D box;

    if (g_ActiveProjectileCount < 40 && param_1->healthPercent > 0)
    {
        angle = param_1->physics.angle;
        originX = param_1->physics.worldX;
        originY = param_1->physics.worldY;
        centerZ = param_1->physics.worldZ - 0x10000;
        if (param_1->movementSpeed <= 2)
        {
            flameX = originX + 12 * g_SineTable[angle];
            flameY = originY + 12 * g_SineTable[angle + 256];
        }
        else
        {
            flameX = originX + 6 * (g_SineTable[(angle - 256) & 0x3FF] + 3 * g_SineTable[angle]);
            flameY = originY + 6 * (g_SineTable[((angle - 256) & 0x3FF) + 256] + 3 * g_SineTable[angle + 256]);
        }
        pFootprint = Collision_BuildBoundingMatrix(originX, originY, centerZ, 2, 30, angle, 16, &box);
        Collision_UpdateActiveAABB(pFootprint);
        if (Collision_CheckOBBAgainstTilemap(pFootprint) == -1)
        {
            objectId = GlobalObject_SpawnAmbientEntity(flameX, flameY, centerZ, 75, angle);
            if (objectId > -1)
            {
                g_ActiveProjectilesPool[g_ActiveProjectileCount++] = objectId;
                pFlame = Game_GetGlobalObjectById(objectId);
                pFlame->currentSpeed = param_1->movementSpeed + 4;
                pFlame->physics.angle = (angle + 512) & 0x3FF;
                pFlame->movementAngle = angle & 0x3FF;
                pFlame->actionTimer = 1;
                pFlame->spriteOffsetIndex = 1;
                pFlame->parent_entity_id = param_1->entity_id;
                pFlame->objectType = 75;
                param_1->attack_cooldown = 1;
            }
        }
    }
}

//----- (004260D0) --------------------------------------------------------
void Weapon_FireRocketProjectile(PedEntityStruct* a1)
{
    int16_t angle;
    int32_t originX;
    int32_t originY;
    int32_t centerZ;
    int32_t rocketX;
    int32_t rocketY;
    CollisionFootprint3D* pFootprint;
    int16_t objectId;
    GlobalObjectEntry* pRocket;
    CollisionFootprint3D box;

    if (g_ActiveProjectileCount < 40 && a1->healthPercent > 0)
    {
        angle = a1->physics.angle;
        originX = a1->physics.worldX;
        originY = a1->physics.worldY;
        centerZ = a1->physics.worldZ - 0x10000;
        if (a1->movementSpeed <= 2)
        {
            rocketX = originX + 2 * (g_SineTable[(angle - 256) & 0x3FF] + 6 * g_SineTable[angle]);
            rocketY = originY + 2 * (g_SineTable[((angle - 256) & 0x3FF) + 256] + 6 * g_SineTable[angle + 256]);
        }
        else
        {
            rocketX = originX + 2 * (g_SineTable[angle] + 3 * g_SineTable[(angle - 256) & 0x3FF]);
            rocketY = originY + 2 * (g_SineTable[angle + 256] + 3 * g_SineTable[((angle - 256) & 0x3FF) + 256]);
        }
        pFootprint = Collision_BuildBoundingMatrix(rocketX, rocketY, centerZ, 2, 10, angle, 16, &box);
        Collision_UpdateActiveAABB(pFootprint);
        if (Collision_CheckOBBAgainstTilemap(pFootprint) == -1)
        {
            objectId = GlobalObject_SpawnAmbientEntity(rocketX, rocketY, centerZ, 31, angle);
            if (objectId > -1)
            {
                g_ActiveProjectilesPool[g_ActiveProjectileCount++] = objectId;
                pRocket = Game_GetGlobalObjectById(objectId);
                pRocket->currentSpeed = 10;
                pRocket->physics.angle = (angle + 512) & 0x3FF;
                pRocket->movementAngle = angle & 0x3FF;
                pRocket->actionTimer = 1;
                pRocket->parent_entity_id = a1->entity_id;
                pRocket->objectType = 31;
                a1->attack_cooldown = 20;
                pRocket->physics.groundZ -= 0x100000;
                if (pRocket->physics.groundZ <= 0)
                    pRocket->physics.groundZ = 0x10000;
                if (a1->movementSpeed > 2)
                {
                    pRocket->hasAirborneDecoupledFlag = 1;
                    Collision_UnregisterObjectFromGrid(pRocket, &pRocket->physics);
                }
            }
        }
    }
}

//----- (00426290) --------------------------------------------------------
void Vehicle_TryFireWeapon(VehicleEntityMaster* vehicle)
{
    int16_t playerId;
    GlobalObjectEntry* turret;
    int16_t angle;
    int32_t worldX;
    int32_t worldY;
    int16_t projectileId;
    GlobalObjectEntry* projectile;
    int16_t projectileSpeed;
    int32_t muzzleX;
    int32_t muzzleY;
    int32_t muzzleZ;

    playerId = Player_FindWithPedHandle(vehicle->currentDriverEntityHandle);
    if (playerId != -1
        && Player_GetMissionTimer(playerId) != -1
        && g_ActiveProjectileCount < 40
        && vehicle->damagePercent < 100
        && vehicle->weaponCooldownTimer > 15)
    {
        Audio_PlaySpatialWorldSFXWithoutZ(vehicle->physics_state.worldX, vehicle->physics_state.worldY, 36);
        if (vehicle->model_id == 37)
        {
            turret = Game_GetGlobalObjectById(vehicle->childAttachmentObject2);
            angle = turret->physics.angle;
            worldX = turret->physics.worldX;
            worldY = turret->physics.worldY;
        }
        else
        {
            angle = vehicle->physics_state.angle;
            worldX = vehicle->physics_state.worldX;
            worldY = vehicle->physics_state.worldY;
        }
        muzzleZ = vehicle->physics_state.worldZ + 0x10000;
        muzzleX = 60 * g_SineTable[angle] + worldX;
        muzzleY = worldY + 60 * g_SineTable[angle + 256];
        projectileId = GlobalObject_SpawnAmbientEntity(muzzleX, muzzleY, muzzleZ, 31, angle);
        if (projectileId > -1)
        {
            g_ActiveProjectilesPool[g_ActiveProjectileCount++] = projectileId;
            if (projectileId != -1)
            {
                projectile = Game_GetGlobalObjectById(projectileId);
                projectileSpeed = vehicle->currentVelocitySigned + 2;
                projectile->currentSpeed = projectileSpeed;
                if (projectileSpeed < 4)
                    projectile->currentSpeed = 4;
                projectile->physics.angle = (angle + 512) & 0x3FF;
                projectile->movementAngle = angle & 0x3FF;
                projectile->actionTimer = 1;
                projectile->parent_entity_id = vehicle->currentDriverEntityHandle;
                projectile->objectType = 31;
            }
            vehicle->weaponCooldownTimer = 0;
        }
    }
}