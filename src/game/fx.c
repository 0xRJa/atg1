#include "fx.h"
#include "system.h"
#include "collision.h"
#include "globals.h"
#include "vehicle.h"
#include "ped.h"
#include "prop.h"
#include "map.h"
#include "pickup.h"
#include "gmath.h"
#include "asmutil.h"
#include "player.h"
#include "sound.h"
#include "triggers.h"
#include "netplayer.h"
#include "radio.h"

ProjectileControl g_ProjectileControlPool[25];
CollisionFootprint3D g_GlobalCollisioonFootprint;
PhysicalProjectile g_ProjectilePhysicsPool[25];

static __inline int32_t Weapon_GetBlastQueryDepthInline(int32_t worldZ)
{
    return (worldZ & 0xFFC00000) - 0x10000;
}

//----- (00404D50) --------------------------------------------------------
void Weapon_ApplyExplosionBlastRadius(int32_t cellWorldX, int32_t cellWorldY, int32_t searchWorldZ, int32_t playerId)
{
    PedEntityStruct* ped;
    AiRole role;
    int32_t pedDeltaX;
    int32_t pedDeltaY;
    GlobalObjectEntry* object;
    int32_t projectileZ;
    int16_t slot;
    int32_t slotIndex;
    SpatialGridLinkNode* vehicleHit;
    VehicleEntityMaster* vehicle;
    int32_t vehicleDeltaX;
    int32_t vehicleDeltaY;
    int16_t damagePercent;
    SpatialGridLinkNode* hit;
    int32_t objectX;
    int32_t objectY;

    searchWorldZ = Weapon_GetBlastQueryDepthInline(searchWorldZ);
    hit = Collision_GatherEntitiesInArea(cellWorldX, cellWorldY, searchWorldZ, SPATIAL_QUERY_ANY);
    while (hit)
    {
        if (hit->entityType == SPATIAL_TYPE_PED)
        {
            ped = Pedestrian_GetFromId(hit->pEntityStruct.pMasterEntity->entity_id);
            role = ped->ai_role;
            if (role == PED_AI_ROLE_DEAD
                || ped->healthPercent <= 0
                || role == PED_AI_ROLE_DRIVER
                || role == PED_AI_ROLE_PASSENGER
                || (int32_t)(ped->physics.worldZ & 0xFFC00000) < (int32_t)(searchWorldZ & 0xFFC00000))
                goto nextHit;
            pedDeltaX = (ped->physics.worldX - cellWorldX) >> 16;
            pedDeltaY = (ped->physics.worldY - cellWorldY) >> 16;
            if (pedDeltaX < -60 || pedDeltaY < -60 || pedDeltaX > 60 || pedDeltaY > 60)
                goto nextHit;
            ped->dwell_frame_timer = 0;
            ped->tickCounter = 0;
            ped->movementSpeed = 16;
            if (ped->physics.worldX <= cellWorldX)
                ped->physics.angle = 768;
            if (ped->physics.worldX > cellWorldX)
                ped->physics.angle = 256;
            if (ped->physics.worldY <= cellWorldY)
                ped->physics.angle = 512;
            if (ped->physics.worldY > cellWorldY)
                ped->physics.angle = 0;
            if (ped->physics.worldX < cellWorldX && ped->physics.worldY < cellWorldY)
                ped->physics.angle = 640;
            if (ped->physics.worldX > cellWorldX && ped->physics.worldY < cellWorldY)
                ped->physics.angle = 384;
            if (ped->physics.worldX < cellWorldX && ped->physics.worldY > cellWorldY)
                ped->physics.angle = 896;
            if (ped->physics.worldX > cellWorldX && ped->physics.worldY > cellWorldY)
                ped->physics.angle = 128;
            if (pedDeltaX >= -35 && pedDeltaY >= -35 && pedDeltaX <= 35 && pedDeltaY <= 35)
            {
                if (ped->activeState != PED_STATE_STAND_UP_COOLDOWN
                    && ped->ai_role != PED_AI_ROLE_DEAD
                    && ped->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                {
                    ped->activeState = PED_STATE_STRUGGLE_STAND_UP_1;
                    ped->ai_role = PED_AI_ROLE_WANDERER;
                    ped->combatState = COMBAT_STATE_NONE;
                }
                else if (ped->ai_role != PED_AI_ROLE_DEAD
                    && ped->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                {
                    ped->activeState = PED_STATE_CORPSE_DISSOLVE_2;
                }
                if (g_GamePlayerCount == 1)
                {
                    if (Entity_CheckCameraVisibility(ped))
                        playerId = PlayerList_GetFirstId();
                }
                if (playerId > -1)
                {
                    ped->killerPedHandle = Player_GetPedHandle(playerId);
                    ScoreSystem_OnEntityDestroyed(ped, 2);
                    Radio_DispatchScannerEvent(
                        1,
                        ped->killerPedHandle,
                        8,
                        ped->physics.worldX,
                        ped->physics.worldY,
                        ped->physics.worldZ);
                }
                ped->healthPercent = 0;
            }
            else
            {
                if (ped->globalObjectsPoolIndex == -1)
                {
                    ped->globalObjectsPoolIndex = Object_SpawnDynamicEventDrop(
                        ped->physics.worldX,
                        ped->physics.worldY,
                        ped->physics.worldZ - 0x10000,
                        46,
                        ped->entity_id,
                        2);
                    Audio_PlaySpatialWorldSFX_IfInitialized(ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ, 24);
                    if (ped->isPlayerControlled != 1)
                    {
                        ped->ai_role = PED_AI_ROLE_FLEEING;
                        ped->sourceX = ped->physics.worldX;
                        ped->sourceY = ped->physics.worldY;
                        ped->ownerEntityHandle = -1;
                    }
                    if (ped->globalObjectsPoolIndex != -1)
                        ped->physics.angle = Math_Atan2_FixedPoint(ped->physics.worldY - cellWorldY, ped->physics.worldX - cellWorldX);
                    if (g_GamePlayerCount == 1)
                    {
                        if (Entity_CheckCameraVisibility(ped))
                            playerId = PlayerList_GetFirstId();
                    }
                    if (playerId > -1)
                    {
                        ped->killerPedHandle = Player_GetPedHandle(playerId);
                        ScoreSystem_OnEntityDestroyed(ped, 2);
                        Radio_DispatchScannerEvent(
                            1,
                            ped->killerPedHandle,
                            8,
                            ped->physics.worldX,
                            ped->physics.worldY,
                            ped->physics.worldZ);
                    }
                }
                ped->healthPercent -= 10;
            }
            Driver_UpdateSpriteAnimation(ped);
        }
        else if (hit->entityType == SPATIAL_TYPE_OBJECT)
        {
            object = hit->pEntityStruct.pGlobalObj;
            switch (object->objectTypeId)
            {
            case 0x1A:
            case 0x1B:
            case 0x1C:
            case 0x1E:
            case 0x28:
            case 0x29:
            case 0x4E:
            case 0x4F:
            case 0x50:
            case 0x51:
            case 0x52:
            case 0x53:
            case 0x5E:
            case 0x5F:
            case 0x60:
            case 0x61:
            case 0x62:
            case 0x63:
            case 0x64:
            case 0x65:
                goto releaseObjectQuery;
            case 0x54:
                MapObject_SetDestroyedState(object->physics.worldX, object->physics.worldY);
            releaseObjectQuery:
                SetSpatialQueryMutexLockZero();
                break;
            default:
                if (object->ownerHandle == -1 && !object->currentSpeed)
                {
                    objectX = (object->physics.worldX - cellWorldX) >> 16;
                    objectY = (object->physics.worldY - cellWorldY) >> 16;
                    if (objectX >= -74 && objectY >= -74 && objectX <= 74 && objectY <= 74)
                    {
                        if (cellWorldX >= object->physics.worldX)
                            object->physics.angle = 768;
                        if (object->physics.worldX > cellWorldX)
                            object->physics.angle = 256;
                        if (object->physics.worldY <= cellWorldY)
                            object->physics.angle = 512;
                        if (object->physics.worldY > cellWorldY)
                            object->physics.angle = 0;
                        if (object->physics.worldX < cellWorldX && object->physics.worldY < cellWorldY)
                            object->physics.angle = 640;
                        if (object->physics.worldX > cellWorldX && object->physics.worldY < cellWorldY)
                            object->physics.angle = 384;
                        if (object->physics.worldX < cellWorldX && object->physics.worldY > cellWorldY)
                            object->physics.angle = 896;
                        if (object->physics.worldX > cellWorldX && object->physics.worldY > cellWorldY)
                            object->physics.angle = 128;
                        object->physics.angle = Math_Atan2_FixedPoint(
                            object->physics.worldY - cellWorldY,
                            object->physics.worldX - cellWorldX);
                        SetSpatialQueryMutexLockZero();
                        Object_ApplyExplosionImpulse(
                            object->physics.worldX,
                            object->physics.worldY,
                            object->entityId,
                            10,
                            object->physics.angle);
                        if (objectX >= -24
                            && objectY >= -24
                            && objectX <= 24
                            && objectY <= 24
                            && object->objectTypeId == 69
                            && object->spriteOffsetIndex == 1)
                        {
                            projectileZ = object->physics.worldZ - 0x50000;
                            objectY = object->physics.worldY;
                            objectX = object->physics.worldX;
                            for (slot = 0; slot < 25; ++slot)
                            {
                                if (!g_ProjectileControlPool[slot].lifeTimerTicks)
                                    break;
                            }
                            if (slot != 25)
                            {
                                slotIndex = slot;
                                g_ProjectileControlPool[slotIndex].lifeTimerTicks = 5;
                                g_ProjectileControlPool[slotIndex].vectorX = objectX;
                                g_ProjectileControlPool[slotIndex].vectorY = objectY;
                                g_ProjectileControlPool[slotIndex].vectorZ = projectileZ;
                                g_ProjectileControlPool[slotIndex].homingTargetId = playerId;
                            }
                            object->spriteOffsetIndex = 7;
                        }
                    }
                }
                break;
            }
        }
    nextHit:
        hit = hit->pNextNode;
    }
    SetSpatialQueryMutexLockZero();
    for (vehicleHit = Collision_GatherEntitiesInArea(cellWorldX, cellWorldY, searchWorldZ, SPATIAL_TYPE_VEHICLE); vehicleHit; vehicleHit = vehicleHit->pNextNode)
    {
        if (vehicleHit->entityType == SPATIAL_TYPE_VEHICLE)
        {
            vehicle = vehicleHit->pEntityStruct.pVehicle;
            if (vehicle->model_id != 37)
            {
                if (vehicle->damagePercent < 100)
                {
                    vehicleDeltaX = (vehicle->physics_state.worldX - cellWorldX) >> 16;
                    vehicleDeltaY = (vehicle->physics_state.worldY - cellWorldY) >> 16;
                    if (vehicleDeltaX >= -64 && vehicleDeltaY >= -64 && vehicleDeltaX <= 64 && vehicleDeltaY <= 64)
                    {
                        vehicle->damagePercent = 100;
                        vehicle->wreckExplosionDelayTimer = 10;
                        vehicle->attacking_player_id = playerId;
                        if (playerId > -1)
                        {
                            Radio_DispatchScannerEvent(
                                1,
                                Player_GetPedHandle(playerId),
                                7,
                                vehicle->physics_state.worldX,
                                vehicle->physics_state.worldY,
                                vehicle->physics_state.worldZ);
                        }
                    }
                }
            }
            else
            {
                damagePercent = vehicle->damagePercent;
                if (damagePercent <= 96)
                    vehicle->damagePercent = damagePercent + 4;
            }

        }
    }

    SetSpatialQueryMutexLockZero();
}

//----- (00404100) --------------------------------------------------------
void FX_SpawnClusterExplosion(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t attackerId)
{
    int16_t i;
    int32_t heightOffset;

    for (i = 0; i < 22; ++i)
    {
        if (g_ProjectilePhysicsPool[i].animFrameIndex == 0
            && g_ProjectilePhysicsPool[i + 1].animFrameIndex == 0
            && g_ProjectilePhysicsPool[i + 2].animFrameIndex == 0
            && g_ProjectilePhysicsPool[i + 3].animFrameIndex == 0)
            break;
    }
    if (g_ProjectilePhysicsPool[i].animFrameIndex != 0 || i == 22)
        return;

    heightOffset = (Math_GetRandomShort() % 16 + 16) << 16;
    Audio_PlaySpatialWorldSFXWithoutZ(worldX, worldY, 39);
    Weapon_ApplyExplosionBlastRadius(worldX, worldY, worldZ, attackerId);
    worldX -= 0x200000;
    worldY -= 0x200000;
    if (worldX > 0 && worldX < 0x40000000 && worldY > 0 && worldY < 0x40000000)
    {
        g_ProjectilePhysicsPool[i].animFrameIndex = 1;
        g_ProjectilePhysicsPool[i].physics.worldX = worldX;
        g_ProjectilePhysicsPool[i].physics.worldY = worldY;
        if (heightOffset >= worldZ)
        {
            g_ProjectilePhysicsPool[i].physics.worldZ = 0x10000;
            g_ProjectilePhysicsPool[i].physics.groundZ = 0x10000;
        }
        else
        {
            g_ProjectilePhysicsPool[i].physics.worldZ = worldZ - heightOffset;
            g_ProjectilePhysicsPool[i].physics.groundZ = g_ProjectilePhysicsPool[i].physics.worldZ - 0x400000;
            if (g_ProjectilePhysicsPool[i].physics.groundZ <= 0)
                g_ProjectilePhysicsPool[i].physics.groundZ = 0x10000;
        }
        g_ProjectilePhysicsPool[i].animFrameDelayClock = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_EXPLOSION_FX, i, &g_ProjectilePhysicsPool[i], &g_ProjectilePhysicsPool[i].physics, worldX, worldY);
        Traffic_SetSpriteIdAndInfo(
            &g_ProjectilePhysicsPool[i].physics,
            g_SpriteBaseIndex_WCar + g_ProjectilePhysicsPool[i].animFrameIndex - 1);
    }
    worldX += 0x3F0000;
    if (worldX > 0 && worldX < 0x40000000 && worldY > 0 && worldY < 0x40000000)
    {
        g_ProjectilePhysicsPool[i + 1].animFrameIndex = 13;
        g_ProjectilePhysicsPool[i + 1].physics.worldX = worldX;
        g_ProjectilePhysicsPool[i + 1].physics.worldY = worldY;
        g_ProjectilePhysicsPool[i + 1].physics.worldZ = g_ProjectilePhysicsPool[i].physics.worldZ;
        g_ProjectilePhysicsPool[i + 1].physics.groundZ = g_ProjectilePhysicsPool[i].physics.groundZ;
        g_ProjectilePhysicsPool[i + 1].animFrameDelayClock = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_EXPLOSION_FX, i + 1, &g_ProjectilePhysicsPool[i + 1], &g_ProjectilePhysicsPool[i + 1].physics, worldX, worldY);
        Traffic_SetSpriteIdAndInfo(
            &g_ProjectilePhysicsPool[i + 1].physics,
            g_SpriteBaseIndex_WCar + g_ProjectilePhysicsPool[i + 1].animFrameIndex - 1);
    }
    worldX -= 0x3F0000;
    worldY += 0x400000;
    if (worldX > 0 && worldX < 0x40000000 && worldY > 0 && worldY < 0x40000000)
    {
        g_ProjectilePhysicsPool[i + 2].animFrameIndex = 25;
        g_ProjectilePhysicsPool[i + 2].physics.worldX = worldX;
        g_ProjectilePhysicsPool[i + 2].physics.worldY = worldY;
        g_ProjectilePhysicsPool[i + 2].physics.worldZ = g_ProjectilePhysicsPool[i].physics.worldZ;
        g_ProjectilePhysicsPool[i + 2].physics.groundZ = g_ProjectilePhysicsPool[i].physics.groundZ;
        g_ProjectilePhysicsPool[i + 2].animFrameDelayClock = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_EXPLOSION_FX, i + 2, &g_ProjectilePhysicsPool[i + 2], &g_ProjectilePhysicsPool[i + 2].physics, worldX, worldY);
        Traffic_SetSpriteIdAndInfo(
            &g_ProjectilePhysicsPool[i + 2].physics,
            g_SpriteBaseIndex_WCar + g_ProjectilePhysicsPool[i + 2].animFrameIndex - 1);
    }
    worldX += 0x3F0000;
    if (worldX > 0 && worldX < 0x40000000 && worldY > 0 && worldY < 0x40000000)
    {
        g_ProjectilePhysicsPool[i + 3].animFrameIndex = 37;
        g_ProjectilePhysicsPool[i + 3].physics.worldX = worldX;
        g_ProjectilePhysicsPool[i + 3].physics.worldY = worldY;
        g_ProjectilePhysicsPool[i + 3].physics.worldZ = g_ProjectilePhysicsPool[i].physics.worldZ;
        g_ProjectilePhysicsPool[i + 3].physics.groundZ = g_ProjectilePhysicsPool[i].physics.groundZ;
        g_ProjectilePhysicsPool[i + 3].animFrameDelayClock = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_EXPLOSION_FX, i + 3, &g_ProjectilePhysicsPool[i + 3], &g_ProjectilePhysicsPool[i + 3].physics, worldX, worldY);
        Traffic_SetSpriteIdAndInfo(
            &g_ProjectilePhysicsPool[i + 3].physics,
            g_SpriteBaseIndex_WCar + g_ProjectilePhysicsPool[i + 3].animFrameIndex - 1);
    }
}

//----- (00404450) --------------------------------------------------------
void Vehicle_SpawnMultipleExplosions(int16_t vehicleId)
{
    int16_t corner;
    int32_t worldX;
    int32_t worldY;
    VehicleEntityMaster* pVehicle;
    CollisionFootprint3D* pFootprint;
    int32_t worldZ;

    pVehicle = Vehicle_GetFromId(vehicleId);
    worldX = pVehicle->physics_state.worldX;
    worldY = pVehicle->physics_state.worldY;
    worldZ = pVehicle->physics_state.worldZ;
    FX_SpawnClusterExplosion(worldX, worldY, worldZ, pVehicle->attacking_player_id);
    pFootprint = Collision_BuildBoundingMatrix(
        worldX,
        worldY,
        worldZ,
        pVehicle->chassis_half_width,
        pVehicle->chassis_half_length,
        pVehicle->physics_state.angle,
        pVehicle->collision_filter_flags,
        &g_GlobalCollisioonFootprint);
    for (corner = 0; corner < 4; corner++)
        FX_SpawnClusterExplosion(pFootprint->corner_x[corner], pFootprint->corner_y[corner], pFootprint->corner_z[corner] - 0x80000, pVehicle->attacking_player_id);
}

//----- (004044F0) --------------------------------------------------------
void FX_SpawnDirectionalExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t explosionAngle, int32_t attackerId)
{
    int16_t dirY;
    int16_t dirX;
    int16_t facing;
    int16_t fireId;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;
    int32_t debrisX;
    int32_t debrisY;
    int32_t dropY;

    dirX = 0;
    dirY = 0;
    facing = 0;
    switch (explosionAngle)
    {
    case 0:
        facing = 768;
        dirX = -1;
        break;
    case 1:
        facing = 256;
        dirX = 1;
        break;
    case 2:
        facing = 512;
        dirY = -1;
        break;
    case 3:
        facing = 0;
        dirY = 1;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_EXPLOSION_FACE, 442, explosionAngle);
    }
    worldX = (dirX + 2 * tileX + 1) << 21;
    worldY = (dirY + 2 * tileY + 1) << 21;
    worldZ = (tileZ << 22) - 0x10000;
    FX_SpawnClusterExplosion(worldX, worldY, worldZ, attackerId);
    GlobalObject_SpawnAmbientEntity(worldX + (dirX << 21), worldY + (dirY << 21), worldZ + 0x100000, 5, 512);
    GlobalObject_SpawnAmbientEntity(worldX + (dirX << 21), worldY + (dirY << 21), worldZ + 0x100000, 5, 512);
    debrisY = worldY + (dirY << 18);
    debrisX = worldX + (dirX << 18);
    GlobalObject_SpawnAmbientEntity(debrisX, debrisY, worldZ + 0x200000, 44, 0);
    GlobalObject_SpawnAmbientEntity(debrisX, debrisY, worldZ + 0x200000, 45, 0);
    fireId = GlobalObject_SpawnAmbientEntity(debrisX, debrisY, worldZ + 0x200000, 43, 0);
    Object_SpawnDynamicEventDrop(worldX + 0x40000, worldY + 0x40000, worldZ + 0x200000, 46, fireId, 0);
    Weapon_ApplyExplosionBlastRadius(worldX, worldY, (worldZ + 1) << 22, attackerId);
    if (fireId > -1)
        Object_SpawnDynamicEventDrop(
            worldX + (dirX << 20), worldY + (dirY << 19), (worldZ << 22) + 0x3F0000, 46, fireId, 0);
    worldZ--;
    dropY = worldY + 0xA0000 * dirY;
    GlobalObject_DestroyByTileLocation(debrisX >> 22, dropY >> 22, worldZ >> 22, -1);
    Object_SpawnDynamicEventDrop(debrisX, dropY, worldZ, 18, -1, facing);
    worldY += 0x60000 * dirY;
    worldX += dirX << 19;
    GlobalObject_DestroyByTileLocation(worldX >> 22, worldY >> 22, worldZ >> 22, -1);
    Object_SpawnDynamicEventDrop(worldX, worldY, worldZ, 18, -1, facing);
}

//----- (00404760) --------------------------------------------------------
void Script_SpawnDirectionalExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId)
{
    int16_t dirX;
    int16_t dirY;
    int16_t facing;
    int32_t tileZ2;
    int32_t dropX;
    int32_t dropY;

    facing = 0;
    dirX = 0;
    dirY = 0;
    switch (direction)
    {
    case 0:
        dirX = -1;
        facing = 768;
        break;
    case 1:
        dirX = 1;
        facing = 256;
        break;
    case 2:
        dirY = -1;
        facing = 512;
        break;
    case 3:
        dirY = 1;
        facing = 0;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_EXPLOSION_FACE, 443, direction);
    }
    tileX = (dirX + 2 * tileX + 1) << 21;
    tileY = (dirY + 2 * tileY + 1) << 21;
    tileZ = (tileZ << 22) - 0x10000;
    FX_SpawnClusterExplosion(tileX, tileY, tileZ, attackerId);
    tileZ--;
    tileZ2 = tileZ >> 22;
    dropY = tileY + 0xA0000 * dirY;
    dropX = tileX + (dirX << 18);
    GlobalObject_DestroyByTileLocation(dropX >> 22, dropY >> 22, tileZ2, -1);
    Object_SpawnDynamicEventDrop(dropX, dropY, tileZ, 18, -1, facing);
    dropY = tileY + 0x60000 * dirY;
    tileX += dirX << 19;
    GlobalObject_DestroyByTileLocation(tileX >> 22, dropY >> 22, tileZ2, -1);
    Object_SpawnDynamicEventDrop(tileX, dropY, tileZ, 18, -1, facing);
}

//----- (004048C0) --------------------------------------------------------
void Script_SpawnSingleExplosion(int32_t tileX, int32_t tileY, int32_t tileZ, uint32_t direction, int32_t attackerId)
{
    int16_t offsetX = 0;
    int16_t offsetY = 0;
    int32_t worldX;
    int32_t worldY;
    int32_t worldZ;

    switch (direction)
    {
    case 0:
        offsetX = -1;
        break;
    case 1:
        offsetX = 1;
        break;
    case 2:
        offsetY = -1;
        break;
    case 3:
        offsetY = 1;
        break;
    default:
        sys_FatalEngineError(ERR_INVALID_EXPLOSION_FACE, 444, direction);
        break;
    }

    worldX = (offsetX + 2 * tileX + 1) << 21;
    worldY = (offsetY + 2 * tileY + 1) << 21;
    worldZ = (tileZ << 22) - 0x10000;

    FX_SpawnClusterExplosion(worldX, worldY, worldZ, attackerId);
}

//----- (00404950) --------------------------------------------------------
bool Obj_TrySpawnPropOnTileEdge(int32_t worldX, int32_t worldY, int32_t worldZ, int32_t direction, int32_t attackerId)
{
    int16_t facing;
    int16_t dirX;
    int16_t dirY;
    bool canSpawn;
    int32_t dropX;
    int32_t dropY;

    facing = 0;
    dirX = 0;
    dirY = 0;
    if (worldX > 0 && worldX <= 255 && worldY >= 0 && worldY <= 255)
    {
        switch (direction)
        {
        case 0:
            dirX = -1;
            canSpawn = Tile_CheckLaneConnectivity(worldX, worldY, worldZ, 0);
            facing = 768;
            break;
        case 1:
            dirX = 1;
            canSpawn = Tile_CheckLaneConnectivity(worldX, worldY, worldZ, 1);
            facing = 256;
            break;
        case 2:
            dirY = -1;
            canSpawn = Tile_CheckLaneConnectivity(worldX, worldY, worldZ, 2);
            facing = 512;
            break;
        case 3:
            dirY = 1;
            canSpawn = Tile_CheckLaneConnectivity(worldX, worldY, worldZ, 3);
            facing = 0;
            break;
        default:
            facing = 0;
            canSpawn = 0;
            break;
        }
    }
    else
    {
        canSpawn = 1;
    }
    if (!canSpawn)
        return 0;
    worldX = (dirX + 2 * worldX + 1) << 21;
    worldY = (dirY + 2 * worldY + 1) << 21;
    worldZ = (worldZ << 22) - 0x10000;
    if (worldZ < 0)
        worldZ = 0;
    FX_SpawnClusterExplosion(worldX, worldY, worldZ, attackerId);
    dropX = Math_ClampWorldCoordinate(worldX + (dirX << 18));
    dropY = Math_ClampWorldCoordinate(worldY + 0xA0000 * dirY);
    if (!Map_IsInteractiveObjectPresent(dropX >> 22, dropY >> 22, worldZ >> 22) && worldZ > 0x400000)
        Object_SpawnDynamicEventDrop(dropX, dropY, worldZ - 1, 18, -1, facing);
    dropX = Math_ClampWorldCoordinate(worldX + (dirX << 19));
    dropY = Math_ClampWorldCoordinate(worldY + 0x60000 * dirY);
    if (!Map_IsInteractiveObjectPresent(dropX, dropY, worldZ) && worldZ > 0x400000)
        Object_SpawnDynamicEventDrop(dropX, dropY, worldZ - 1, 18, -1, facing);
    return 1;
}

//----- (00404B70) --------------------------------------------------------
void FX_CallSpawnClusterExplosion(int worldX, int worldY, int worldZ, int attackerId)
{
    FX_SpawnClusterExplosion(worldX, worldY, worldZ, attackerId);
}

//----- (00404B90) --------------------------------------------------------
void FX_TickPool()
{
    int16_t i; // si
    int16_t v1; // edi
    int16_t v2; // ax
    int16_t v3; // ax
    int16_t animFrameIndex; // ax
    int16_t j; // si
    int16_t lifeTimerTicks; // ax
    int16_t v7; // ax

    for (i = 0; i < 25; ++i)
    {
        v1 = i;
        if (g_ProjectilePhysicsPool[v1].animFrameIndex)
        {
            v2 = g_ProjectilePhysicsPool[i].animFrameDelayClock + 1;
            g_ProjectilePhysicsPool[i].animFrameDelayClock = v2;
            if (v2 == 2)
            {
                g_ProjectilePhysicsPool[i].animFrameDelayClock = 0;
                v3 = g_ProjectilePhysicsPool[i].animFrameIndex + 1;
                g_ProjectilePhysicsPool[i].animFrameIndex = v3;
                if (v3 == 10)
                    GlobalObject_SpawnAmbientEntity(
                        g_ProjectilePhysicsPool[i].physics.worldX + 0x200000,
                        g_ProjectilePhysicsPool[i].physics.worldY + 0x200000,
                        g_ProjectilePhysicsPool[i].physics.worldZ + 0x10000,
                        51,
                        0);
                animFrameIndex = g_ProjectilePhysicsPool[i].animFrameIndex;
                if (animFrameIndex == 12 || animFrameIndex == 24 || animFrameIndex == 36 || animFrameIndex == 48)
                {
                    Collision_UnregisterObjectFromGrid(
                        &g_ProjectilePhysicsPool[v1],
                        &g_ProjectilePhysicsPool[v1].physics);
                    g_ProjectilePhysicsPool[i].animFrameIndex = 0;
                }
                Traffic_SetSpriteIdAndInfo(
                    &g_ProjectilePhysicsPool[i].physics,
                    (int16_t)(g_SpriteBaseIndex_WCar + g_ProjectilePhysicsPool[i].animFrameIndex - 1));
            }
        }
    }
    for (j = 0; j < 25; ++j)
    {
        lifeTimerTicks = g_ProjectileControlPool[j].lifeTimerTicks;
        if (lifeTimerTicks)
        {
            v7 = lifeTimerTicks - 1;
            g_ProjectileControlPool[j].lifeTimerTicks = v7;
            if (!v7)
                FX_SpawnClusterExplosion(
                    g_ProjectileControlPool[j].vectorX,
                    g_ProjectileControlPool[j].vectorY,
                    g_ProjectileControlPool[j].vectorZ,
                    g_ProjectileControlPool[j].homingTargetId);
        }
    }
}

static __inline void FX_InitializeProjectileSlotInline(int16_t slot)
{
    g_ProjectilePhysicsPool[slot].animFrameIndex = 0;

    RenderState_Initialize(
        &g_ProjectilePhysicsPool[slot].physics,
        0,
        0,
        320,
        0,
        g_SpriteBaseIndex_WCar
    );

    g_ProjectilePhysicsPool[slot].ownerPlayerId = -1;
    g_ProjectileControlPool[slot].lifeTimerTicks = 0;
    g_ProjectileControlPool[slot].homingTargetId = -1;
}

//----- (00404CE0) --------------------------------------------------------
void FX_InitializePool(void)
{
    int16_t slot;

    for (slot = 0; slot < 25; ++slot)
        FX_InitializeProjectileSlotInline(slot);
}
