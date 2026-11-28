#include "prop.h"
#include "system.h"
#include "collision.h"
#include "traffic.h"
#include "vehicle.h"
#include "gmath.h"
#include "pursuit.h"
#include "ped.h"
#include "fx.h"
#include "netplayer.h"
#include "road.h"
#include "vehiclehit.h"
#include "graphics.h"
#include "train.h"
#include "map.h"
#include "player.h"
#include "pickup.h"
#include "projectile.h"
#include <stdlib.h>
#include <string.h>

GlobalObjectEntry g_GlobalObjects[3500];

uint8_t g_Class4SpawnFlipFlop;

GlobalObjectEntry* g_ActiveObjectsListHead;

CollisionFootprint3D g_CollisionScratchpad; // idb

GlobalObjectEntry* g_NextFreeGlobalObjectSlot;
GlobalObjectEntry* g_ActivePedsListHead;
GlobalObjectEntry* g_ActiveGlobalObjectListHead;

uint32_t g_LiveAmbientVehicleCount;

//----- (0041A740) --------------------------------------------------------
GlobalObjectEntry* Game_GetGlobalObjectById(int16_t globalObjectIndex)
{
    return &g_GlobalObjects[globalObjectIndex];
}

//----- (0041A760) --------------------------------------------------------
int16_t GlobalObject_IsStrictlyOnScreen(GlobalObjectEntry* object)
{
    int16_t playerId;
    int16_t visible;
    int32_t tileX;
    MapRect* bounds;
    int32_t tileY;

    visible = 0;
    tileX = object->physics.worldX >> 16;
    tileY = object->physics.worldY >> 16;
    playerId = PlayerList_GetFirstId();
    while (playerId >= 0)
    {
        bounds = Player_GetViewBoundsPtr(playerId);
        if (bounds->min_x <= tileX
            && bounds->min_y <= tileY
            && bounds->max_x >= tileX
            && bounds->max_y >= tileY
            && tileX >= 0x10
            && tileY >= 0x10
            && tileX <= 0x3FF0
            && tileY <= 0x3FF0)
        {
            visible = 1;
            break;
        }
        playerId = PlayerList_GetNextId(playerId);
    }
    if (object->physics.worldX <= 0x100000
        || object->physics.worldY <= 0x100000
        || object->physics.worldX >= 0x3FF00000
        || object->physics.worldY >= 0x3FF00000)
    {
        visible = 0;
    }
    return visible;
}

//----- (0041A820) --------------------------------------------------------
/* Retail keeps every case as its own call block (cases with equal offsets are not merged).
   TU-state: exact together with the plain IsStrictlyOnScreen loop and SetSpriteOffsetAndUpdateFrame. */
void Object_UpdateSpriteFrame(GlobalObjectEntry* a1)
{
    object_info_struct* info;

    info = g_pObjectInfoTableTrack[a1->objectTypeId];
    if (info->status != INVISIBLE)
    {
        switch (a1->spriteOffsetIndex)
        {
        case 1:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num);
            break;
        case 2:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 1);
            break;
        case 3:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 2);
            break;
        case 4:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 3);
            break;
        case 5:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 4);
            break;
        case 6:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 5);
            break;
        case 7:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 6);
            break;
        case 8:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 7);
            break;
        case 9:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 1);
            break;
        case 10:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 2);
            break;
        case 11:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 3);
            break;
        case 12:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 4);
            break;
        case 13:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 5);
            break;
        case 14:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 6);
            break;
        case 15:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 1);
            break;
        case 16:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 2);
            break;
        case 17:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 3);
            break;
        case 18:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 4);
            break;
        case 19:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 5);
            break;
        case 20:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 6);
            break;
        case 21:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 1);
            break;
        case 22:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 2);
            break;
        case 23:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 3);
            break;
        case 24:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 4);
            break;
        case 25:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 5);
            break;
        case 26:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 6);
            break;
        case 27:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 8);
            break;
        case 28:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 9);
            break;
        case 29:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 10);
            break;
        case 30:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 11);
            break;
        case 31:
            Traffic_SetSpriteIdAndInfo(&a1->physics, info->spr_num + 12);
            break;
        }
    }
}

//----- (0041AB90) --------------------------------------------------------
void Object_SetSpriteOffsetAndUpdateFrame(int16_t objectId, int16_t spiteOffsetIndex)
{
    g_GlobalObjects[objectId].spriteOffsetIndex = spiteOffsetIndex;
    Object_UpdateSpriteFrame(&g_GlobalObjects[objectId]);
}

//----- (0041AE10) --------------------------------------------------------
void ObjectPool_SpawnInstance_MapInit(
    int16_t currentPoolIndex,
    uint16_t mapObjectType,
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t rotation)
{
    object_info_struct* info;
    int16_t onSolidGround;
    CollisionFootprint3D* footprint;
    int16_t i;

    g_GlobalObjects[currentPoolIndex].entityId = currentPoolIndex;
    g_GlobalObjects[currentPoolIndex].objectTypeId = mapObjectType;
    if (mapObjectType == 26 || mapObjectType == 27 || mapObjectType == 28)
        worldZ -= 0x80000;
    g_GlobalObjects[currentPoolIndex].currentSpeed = 0;
    g_GlobalObjects[currentPoolIndex].actionTimer = 0;
    g_GlobalObjects[currentPoolIndex].movementAngle = 0;
    g_GlobalObjects[currentPoolIndex].unk_12 = 0;
    g_GlobalObjects[currentPoolIndex].ownerHandle = -1;
    g_GlobalObjects[currentPoolIndex].animTickCount = 0;
    info = g_pObjectInfoTableTrack[g_GlobalObjects[currentPoolIndex].objectTypeId];
    g_GlobalObjects[currentPoolIndex].objectType = info->weight;
    if (info->status != INVISIBLE)
    {
        RenderState_Initialize(&g_GlobalObjects[currentPoolIndex].physics, worldX, worldY, worldZ, rotation, g_SpriteBaseIndex_Cars);
    }
    else
    {
        g_GlobalObjects[currentPoolIndex].physics.worldX = worldX;
        g_GlobalObjects[currentPoolIndex].physics.worldY = worldY;
        g_GlobalObjects[currentPoolIndex].physics.worldZ = worldZ;
        g_GlobalObjects[currentPoolIndex].physics.angle = rotation;
    }
    g_GlobalObjects[currentPoolIndex].spriteOffsetIndex = 1;
    if (info->status == IGNORABLE_CAN_DRIVE_OVER)
        g_GlobalObjects[currentPoolIndex].spriteOffsetIndex = 7;
    if (info->status != PARTICLE && info->status != POWERUP)
    {
        if (info->status == PEDESTRIAN)
        {
            g_GlobalObjects[currentPoolIndex].pNextActiveObject = g_ActivePedsListHead;
            g_ActivePedsListHead = &g_GlobalObjects[currentPoolIndex];
        }
        else
        {
            g_GlobalObjects[currentPoolIndex].pNextActiveObject = 0;
            g_GlobalObjects[currentPoolIndex].pPrevActivePed = 0;
        }
    }
    else
    {
        g_GlobalObjects[currentPoolIndex].pNextActiveObject = g_ActiveObjectsListHead;
        g_ActiveObjectsListHead = &g_GlobalObjects[currentPoolIndex];
        g_GlobalObjects[currentPoolIndex].isLinkedToActiveList = 1;
    }
    Object_UpdateSpriteFrame(&g_GlobalObjects[currentPoolIndex]);
    if (g_GlobalObjects[currentPoolIndex].objectTypeId != 16
        && g_GlobalObjects[currentPoolIndex].objectTypeId != 65
        && g_GlobalObjects[currentPoolIndex].objectTypeId != 66
        && g_GlobalObjects[currentPoolIndex].objectTypeId != 71
        && g_GlobalObjects[currentPoolIndex].objectTypeId != 72
        && g_GlobalObjects[currentPoolIndex].objectTypeId != 73)
    {
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_OBJECT,
            currentPoolIndex,
            &g_GlobalObjects[currentPoolIndex],
            &g_GlobalObjects[currentPoolIndex].physics,
            g_GlobalObjects[currentPoolIndex].physics.worldX,
            g_GlobalObjects[currentPoolIndex].physics.worldY);
    }
    footprint = Collision_BuildBoundingMatrix(
        g_GlobalObjects[currentPoolIndex].physics.worldX,
        g_GlobalObjects[currentPoolIndex].physics.worldY,
        g_GlobalObjects[currentPoolIndex].physics.worldZ,
        info->width >> 17,
        info->height >> 17,
        g_GlobalObjects[currentPoolIndex].physics.angle,
        info->depth >> 16,
        &g_CollisionScratchpad);
    onSolidGround = 1;
    for (i = 0; i < 4; ++i)
    {
        if (g_WorldGridTileMapArray[g_GlobalObjects[currentPoolIndex].physics.worldZ >> 22][footprint->corner_y[i] >> 22][footprint->corner_x[i] >> 22] & 0x80)
            onSolidGround = 0;
    }
    if (!onSolidGround)
    {
        g_GlobalObjects[currentPoolIndex].physics.groundZ = g_GlobalObjects[currentPoolIndex].physics.worldZ - 0x400000;
        if (g_GlobalObjects[currentPoolIndex].objectTypeId == 87)
            g_GlobalObjects[currentPoolIndex].physics.groundZ -= 0x50000;
    }
}

//----- (0041B070) --------------------------------------------------------
void GlobalObject_SwapHeadWithNext()
{
    GlobalObjectEntry* pNextActiveObject; // edx

    pNextActiveObject = g_ActiveGlobalObjectListHead->pNextActiveObject;
    g_ActiveGlobalObjectListHead->pNextActiveObject = pNextActiveObject->pNextActiveObject;
    pNextActiveObject->pNextActiveObject = g_ActiveGlobalObjectListHead;
    g_ActiveGlobalObjectListHead = pNextActiveObject;
}

//----- (0041B090) --------------------------------------------------------
int16_t GlobalObject_SpawnAttached(
    int16_t gameEntityId,
    int16_t ownerType,
    int16_t localOffsetX,
    int16_t localOffsetY,
    int16_t objectTypeId)
{
    PedEntityStruct* ped;
    GlobalObjectEntry* parent;
    int32_t worldX;
    object_info_struct* info;
    int32_t worldY;
    int16_t globalObjectId;
    int16_t angle;
    RenderState* trainPhysics;
    VehicleEntityMaster* vehicle;
    int32_t worldZ;
    int32_t offsetX;
    int32_t offsetY;

    trainPhysics = NULL;
    vehicle = NULL;
    parent = NULL;
    ped = NULL;
    if (ownerType == 1 || ownerType == 5)
        vehicle = Vehicle_GetFromId(gameEntityId);
    else if (ownerType == 2)
        trainPhysics = Train_GetPhysicsStateFromPackedByte(gameEntityId);
    else if (ownerType == 4)
        ped = Pedestrian_GetFromId(gameEntityId);
    else
        parent = &g_GlobalObjects[gameEntityId];

    for (globalObjectId = 3499; globalObjectId > 0; globalObjectId--)
    {
        if (g_GlobalObjects[globalObjectId].spriteOffsetIndex == 0)
            break;
    }

    if (globalObjectId > 0)
    {
        memset(&g_GlobalObjects[globalObjectId], 0, sizeof(GlobalObjectEntry));
        g_GlobalObjects[globalObjectId].jointOffsetX = localOffsetY;
        g_GlobalObjects[globalObjectId].jointOffsetY = localOffsetX;
        g_GlobalObjects[globalObjectId].ownerHandle = gameEntityId;
        g_GlobalObjects[globalObjectId].ownerType = ownerType;
        g_GlobalObjects[globalObjectId].entityId = globalObjectId;
        g_GlobalObjects[globalObjectId].objectTypeId = objectTypeId;
        offsetX = localOffsetX;
        offsetY = localOffsetY;
        if (ownerType == 1 || ownerType == 5)
        {
            worldZ = vehicle->physics_state.worldZ - 0x10000;
            angle = vehicle->physics_state.angle;
            worldX = offsetX * g_SineTable[(angle + 256) & 0x3FF]
                + offsetY * g_SineTable[angle] + vehicle->physics_state.worldX;
            worldY = offsetX * g_SineTable[((angle + 256) & 0x3FF) + 256]
                + offsetY * g_SineTable[angle + 256] + vehicle->physics_state.worldY;
            if (ownerType == 5)
                g_GlobalObjects[globalObjectId].physics.angle = angle;
        }
        else if (ownerType == 2)
        {
            worldZ = trainPhysics->worldZ - 0x10000;
            angle = trainPhysics->angle;
            worldX = offsetX * g_SineTable[(angle + 256) & 0x3FF]
                + offsetY * g_SineTable[angle] + trainPhysics->worldX;
            worldY = offsetX * g_SineTable[((angle + 256) & 0x3FF) + 256]
                + offsetY * g_SineTable[angle + 256] + trainPhysics->worldY;
        }
        else if (ownerType == 3)
        {
            worldZ = trainPhysics->worldZ - 1;
            angle = trainPhysics->angle;
            worldX = offsetX * g_SineTable[(angle + 256) & 0x3FF]
                + offsetY * g_SineTable[angle] + trainPhysics->worldX;
            worldY = offsetX * g_SineTable[((angle + 256) & 0x3FF) + 256]
                + offsetY * g_SineTable[angle + 256] + trainPhysics->worldY;
        }
        else if (ownerType == 4)
        {
            worldZ = ped->physics.worldZ + 1;
            angle = ped->physics.angle;
            worldX = offsetX * g_SineTable[(angle + 256) & 0x3FF]
                + offsetY * g_SineTable[angle] + ped->physics.worldX;
            worldY = offsetX * g_SineTable[((angle + 256) & 0x3FF) + 256]
                + offsetY * g_SineTable[angle + 256] + ped->physics.worldY;
        }
        else
        {
            worldZ = parent->physics.worldZ - 0x10000;
            angle = parent->physics.angle;
            worldX = offsetX * g_SineTable[(angle + 256) & 0x3FF]
                + offsetY * g_SineTable[angle] + parent->physics.worldX;
            worldY = offsetX * g_SineTable[((angle + 256) & 0x3FF) + 256]
                + offsetY * g_SineTable[angle + 256] + parent->physics.worldY;
        }
        g_GlobalObjects[globalObjectId].currentSpeed = 0;
        g_GlobalObjects[globalObjectId].actionTimer = 0;
        g_GlobalObjects[globalObjectId].movementAngle = 0;
        g_GlobalObjects[globalObjectId].unk_12 = 0;
        g_GlobalObjects[globalObjectId].animTickCount = 0;
        g_GlobalObjects[globalObjectId].spriteOffsetIndex = 1;
        info = g_pObjectInfoTableTrack[objectTypeId];
        g_GlobalObjects[globalObjectId].objectType = info->weight;
        g_GlobalObjects[globalObjectId].pNextActiveObject = NULL;
        g_GlobalObjects[globalObjectId].pPrevActivePed = NULL;
        RenderState_Initialize(&g_GlobalObjects[globalObjectId].physics, worldX, worldY, worldZ, angle, info->spr_num);
        if (ownerType == 10 || ownerType == 51 || ownerType == 67 || ownerType == 48 || ownerType == 49)
            RenderState_SetIsTranslucentTrue(&g_GlobalObjects[globalObjectId].physics);
        Object_UpdateSpriteFrame(&g_GlobalObjects[globalObjectId]);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_OBJECT,
            globalObjectId,
            &g_GlobalObjects[globalObjectId],
            &g_GlobalObjects[globalObjectId].physics,
            g_GlobalObjects[globalObjectId].physics.worldX,
            g_GlobalObjects[globalObjectId].physics.worldY);
        g_GlobalObjects[globalObjectId].pNextActiveObject = g_ActiveGlobalObjectListHead;
        g_ActiveGlobalObjectListHead = &g_GlobalObjects[globalObjectId];
    }
    else
    {
        globalObjectId = -1;
    }
    return globalObjectId;
}

//----- (0041B580) --------------------------------------------------------
int16_t GlobalObject_SpawnAmbientEntity(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t objectTypeId_1,
    int16_t angle)
{
    object_info_struct* info;
    int16_t objectTypeId;
    int16_t i;

    if ((int32_t)(worldX & 0xFFC00000) < 0x400000
        || (int32_t)(worldX & 0xFFC00000) > 0x3FC00000
        || (int32_t)(worldY & 0xFFC00000) < 0x400000
        || (int32_t)(worldY & 0xFFC00000) > 0x3FC00000
        || worldZ > 0x1400000)
    {
        return -1;
    }
    objectTypeId = -1;
    if (worldZ >= 0x3C0000)
        objectTypeId = objectTypeId_1;
    if ((objectTypeId == 11 || objectTypeId == 12 || objectTypeId == 17)
        && Game_GetVehicleCountAtCoordinates(worldX, worldY) > 16)
        objectTypeId = -1;
    if (objectTypeId == 10
        && (Game_GetSkidmarkCountAtCoordinates(worldX, worldY) > 2
            || (g_WorldGridTileMapArray[0][worldY >> 22][((int32_t)(worldZ & 0xFFC0003F) >> 6) + (worldX >> 22)] & 0x70) != 0x20))
        objectTypeId = -1;

    if (objectTypeId != -1)
    {
        for (i = 3499; i > 0; i--)
        {
            if (g_GlobalObjects[i].spriteOffsetIndex == 0)
                break;
        }
        if ((objectTypeId == 11 || objectTypeId == 12 || objectTypeId == 17) && i > 0)
        {
            if (++g_LiveAmbientVehicleCount > 200)
            {
                i = -1;
                g_LiveAmbientVehicleCount--;
            }
        }
    }
    if (objectTypeId != -1 && i > 0)
    {
        memset(&g_GlobalObjects[i], 0, sizeof(GlobalObjectEntry));
        g_GlobalObjects[i].entityId = i;
        g_GlobalObjects[i].objectTypeId = objectTypeId;
        g_GlobalObjects[i].currentSpeed = 0;
        g_GlobalObjects[i].actionTimer = 0;
        g_GlobalObjects[i].movementAngle = 0;
        g_GlobalObjects[i].unk_12 = 0;
        g_GlobalObjects[i].ownerHandle = -1;
        g_GlobalObjects[i].hasAirborneDecoupledFlag = 0;
        info = g_pObjectInfoTableTrack[g_GlobalObjects[i].objectTypeId];
        if (objectTypeId == 64 || objectTypeId == 77)
        {
            g_GlobalObjects[i].angle = angle;
            g_GlobalObjects[i].animTickCount = 0;
            g_GlobalObjects[i].unk_12 = 1;
            info->status = PARTICLE;
        }
        if (objectTypeId == 63)
            g_GlobalObjects[i].angle = angle;
        g_GlobalObjects[i].spriteOffsetIndex = 1;
        if (info->status == IGNORABLE_CAN_DRIVE_OVER)
            g_GlobalObjects[i].spriteOffsetIndex = 1;
        g_GlobalObjects[i].objectType = info->weight;
        if (info->status != INVISIBLE)
        {
            RenderState_Initialize(&g_GlobalObjects[i].physics, worldX, worldY, worldZ, angle, g_SpriteBaseIndex_Cars);
            if (objectTypeId == 10 || objectTypeId == 51 || objectTypeId == 67 || objectTypeId == 48 || objectTypeId == 49)
                RenderState_SetIsTranslucentTrue(&g_GlobalObjects[i].physics);
        }
        g_GlobalObjects[i].pNextActiveObject = NULL;
        g_GlobalObjects[i].pPrevActivePed = NULL;
        if (g_GlobalObjects[i].objectTypeId == 11 || g_GlobalObjects[i].objectTypeId == 12 || g_GlobalObjects[i].objectTypeId == 17)
            Game_IncrementVehicleCount(worldX, worldY);
        if (g_GlobalObjects[i].objectTypeId == 10)
            Game_IncrementSkidmarksCount(worldX, worldY);
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_OBJECT,
            i,
            &g_GlobalObjects[i],
            &g_GlobalObjects[i].physics,
            g_GlobalObjects[i].physics.worldX,
            g_GlobalObjects[i].physics.worldY);
        if (info->status == PARTICLE || info->status == POWERUP)
        {
            g_GlobalObjects[i].spriteOffsetIndex = 1;
            if (g_GlobalObjects[i].objectTypeId == 18 || g_GlobalObjects[i].objectTypeId == 19 || g_GlobalObjects[i].objectTypeId == 46)
            {
                g_GlobalObjects[i].spriteOffsetIndex = Math_GetRandomShort() % 7 + 1;
                g_GlobalObjects[i].ownerHandle = angle;
                g_GlobalObjects[i].ownerType = 1;
                g_GlobalObjects[i].physics.angle = 0;
                g_GlobalObjects[i].animFrameIndex = 0;
                g_GlobalObjects[i].animTickCount = 0;
                Pursuit_EvaluateCrimeNodeDispatch(i);
            }
            g_GlobalObjects[i].pNextActiveObject = g_ActiveObjectsListHead;
            g_ActiveObjectsListHead = &g_GlobalObjects[i];
            g_GlobalObjects[i].animFrameIndex = 0;
            g_GlobalObjects[i].isLinkedToActiveList = 1;
        }
        else if (info->status == PEDESTRIAN)
        {
            g_GlobalObjects[i].spriteOffsetIndex = 1;
            g_GlobalObjects[i].pNextActiveObject = g_ActivePedsListHead;
            g_ActivePedsListHead = &g_GlobalObjects[i];
            g_GlobalObjects[i].animFrameIndex = 0;
            g_GlobalObjects[i].animTickCount = 0;
        }
        Object_UpdateSpriteFrame(&g_GlobalObjects[i]);
    }
    else
    {
        i = -1;
    }

    if (i != -1)
    {
        if (g_WorldGridTileMapArray[0][worldY >> 22][((int32_t)(worldZ & 0xFFC0003F) >> 6) + (worldX >> 22)] > 0x80)
        {
            g_GlobalObjects[i].physics.groundZ = g_GlobalObjects[i].physics.worldZ - 0x400000;
            if (g_GlobalObjects[i].physics.groundZ <= 0)
                g_GlobalObjects[i].physics.groundZ = 1;
        }
        else
        {
            g_GlobalObjects[i].physics.groundZ = g_GlobalObjects[i].physics.worldZ;
        }
        if (g_GlobalObjects[i].objectTypeId == 87)
            g_GlobalObjects[i].physics.groundZ -= 0x50000;
    }
    if (i != -1 && g_GlobalObjects[i].physics.groundZ <= 0)
    {
        GlobalObject_DestroyInstance(i);
        i = -1;
    }
    return i;
}

//----- (0041BA30) --------------------------------------------------------
void GlobalObject_FreeAllByOwner(int16_t vehicleId)
{
    GlobalObjectEntry* prev;
    GlobalObjectEntry* head;
    int32_t i;

    /* 0041BA3E/0041BA92: ownerHandle scan, slots 3499 through 1. */
    for (i = 3499; i > 0; i--)
    {
        if (g_GlobalObjects[i].ownerHandle == vehicleId)
        {
            // Unlink object slot 'i' from the active/free linked list if present
            head = g_NextFreeGlobalObjectSlot;
            if (head)
            {
                prev = head;
                if (head->entityId == (int16_t)i)
                {
                    g_NextFreeGlobalObjectSlot = head->pNextActiveObject;
                }
                else
                {
                    GlobalObjectEntry* curr = prev->pNextActiveObject;

                    while (curr)
                    {
                        if (curr->entityId == (int16_t)i)
                        {
                            prev->pNextActiveObject = curr->pNextActiveObject;
                            break;
                        }
                        prev = curr;
                        curr = curr->pNextActiveObject;
                    }
                }
            }

            GlobalObject_DestroyInstance(i);
        }
    }
}

//----- (0041ABC0) --------------------------------------------------------
void Map_InitializeLevelEntities()
{
    int16_t vehicleId; // [esp+12h] [ebp-Ah]
    int16_t mapObjectType; // [esp+16h] [ebp-6h]
    int32_t v2; // esi
    VehicleEntityMaster* pSpawnedVehicle; // eax
    int32_t v3; // edi
    uint16_t heading; // [esp+12h] [ebp-Ah]
    object_pos_struct* pSpawnEntry; // ebx
    int16_t spawnIdx; // [esp+14h] [ebp-8h]
    int16_t objectPoolIdx; // bp
    int32_t mapObjectType_2; // [esp+18h] [ebp-4h]

    g_Class4SpawnFlipFlop = 0;
    g_ActiveObjectsListHead = 0;
    g_ActiveGlobalObjectListHead = 0;
    g_ActivePedsListHead = 0;
    g_LiveAmbientVehicleCount = 0;
    objectPoolIdx = 0;
    pSpawnEntry = g_pMapObjectPosArray;
    if (g_MapObjectPosCount)
    {
        for (spawnIdx = 0; spawnIdx < g_MapObjectPosCount; ++pSpawnEntry)
        {
            if (pSpawnEntry->remap >= 0x80u)
            {
                v2 = pSpawnEntry->y << 16;
                v3 = pSpawnEntry->x << 16;
                heading = pSpawnEntry->rotation;
                mapObjectType_2 = (pSpawnEntry->z - 1) << 16;
                mapObjectType = pSpawnEntry->type;
                if (!Map_CheckSpawnZoneOcclusion(v3, v2, mapObjectType))
                {
                    vehicleId = Vehicle_SpawnForcedOnGround(v3, v2, mapObjectType_2, mapObjectType, 0, heading, 0);
                    if (vehicleId < 0)
                        sys_FatalEngineError(ERR_UNABLE_TO_PLACE_CAR, 159, mapObjectType, mapObjectType_2 >> 22, v2 >> 22, v3 >> 22);
                    pSpawnedVehicle = Vehicle_GetFromId(vehicleId);
                    if (pSpawnedVehicle->car_vtype == V_CAR)
                    {
                        if (!g_Class4SpawnFlipFlop)
                            pSpawnedVehicle->childAttachmentObject1 = 99;
                        if (++g_Class4SpawnFlipFlop > 1u)
                            g_Class4SpawnFlipFlop = 0;
                    }
                }
            }
            else
            {
                if (pSpawnEntry->type == 2 && World_GetCurrentStyleIdForCity() != 1)
                {
                    ObjectPool_SpawnInstance_MapInit(
                        objectPoolIdx,
                        3u,
                        pSpawnEntry->x << 16,
                        pSpawnEntry->y << 16,
                        (pSpawnEntry->z << 16) + 1,
                        pSpawnEntry->rotation);
                        ++objectPoolIdx;
                    ObjectPool_SpawnInstance_MapInit(
                        objectPoolIdx,
                        2u,
                        pSpawnEntry->x << 16,
                        pSpawnEntry->y << 16,
                        pSpawnEntry->z << 16,
                        pSpawnEntry->rotation);
                        ++objectPoolIdx;
                }
                else
                {
                    ObjectPool_SpawnInstance_MapInit(
                        objectPoolIdx,
                        pSpawnEntry->type,
                        pSpawnEntry->x << 16,
                        pSpawnEntry->y << 16,
                        (pSpawnEntry->z << 16) + 1,
                        pSpawnEntry->rotation);
                        ++objectPoolIdx;
                }
            }
            ++spawnIdx;
        }
    }
    g_NextFreeGlobalObjectSlot = 0;
    while (objectPoolIdx < 3500)
    {
        g_GlobalObjects[objectPoolIdx].spriteOffsetIndex = 0;
        Object_UpdateSpriteFrame(&g_GlobalObjects[objectPoolIdx]);
        ++objectPoolIdx;
    }
    MapObject_InitializeTable();
}

//----- (0041BAA0) --------------------------------------------------------
int16_t Object_SpawnDynamicEventDrop(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t objectTypeId,
    int16_t angle,
    int16_t ownerType)
{
    int16_t i;

    if ((int32_t)(worldX & 0xFFC00000) < 0x400000
        || (int32_t)(worldX & 0xFFC00000) > 0x3FC00000
        || (int32_t)(worldY & 0xFFC00000) < 0x400000
        || (int32_t)(worldY & 0xFFC00000) > 0x3FC00000)
    {
        return -1;
    }
    for (i = 3499; i > 0; --i)
    {
        if (!g_GlobalObjects[i].spriteOffsetIndex)
            break;
    }
    if (i > 0)
    {
        memset(&g_GlobalObjects[i], 0, 130);
        g_GlobalObjects[i].entityId = i;
        g_GlobalObjects[i].objectTypeId = objectTypeId;
        g_GlobalObjects[i].currentSpeed = 0;
        g_GlobalObjects[i].actionTimer = 0;
        g_GlobalObjects[i].movementAngle = 0;
        g_GlobalObjects[i].unk_12 = 0;
        g_GlobalObjects[i].objectType = g_pObjectInfoTableTrack[g_GlobalObjects[i].objectTypeId]->weight;
        RenderState_Initialize(&g_GlobalObjects[i].physics, worldX, worldY, worldZ, angle, g_SpriteBaseIndex_Cars);
        g_GlobalObjects[i].pNextActiveObject = 0;
        g_GlobalObjects[i].pPrevActivePed = 0;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_OBJECT,
            i,
            &g_GlobalObjects[i],
            &g_GlobalObjects[i].physics,
            g_GlobalObjects[i].physics.worldX,
            g_GlobalObjects[i].physics.worldY);
        g_GlobalObjects[i].spriteOffsetIndex = Math_GetRandomShort() % 7 + 1;
        g_GlobalObjects[i].ownerHandle = angle;
        g_GlobalObjects[i].ownerType = ownerType;
        g_GlobalObjects[i].physics.angle = 0;
        g_GlobalObjects[i].animFrameIndex = 0;
        g_GlobalObjects[i].pNextActiveObject = g_ActiveObjectsListHead;
        g_ActiveObjectsListHead = &g_GlobalObjects[i];
        g_GlobalObjects[i].isLinkedToActiveList = 1;
        Object_UpdateSpriteFrame(&g_GlobalObjects[i]);
        Pursuit_EvaluateCrimeNodeDispatch(i);
        if (g_WorldGridTileMapArray[0][worldY >> 22][((int32_t)(worldZ & 0xFFC0003F) >> 6) + (worldX >> 22)] > 0x80u)
            g_GlobalObjects[i].physics.groundZ = g_GlobalObjects[i].physics.worldZ - 0x400000;
        else
            g_GlobalObjects[i].physics.groundZ = g_GlobalObjects[i].physics.worldZ;
    }
    else
    {
        i = -1;
    }
    if (i != -1 && g_GlobalObjects[i].physics.groundZ <= 0)
    {
        GlobalObject_DestroyInstance(i);
        i = -1;
    }
    return i;
}

//----- (0041BCD0) --------------------------------------------------------
void Object_ApplyExplosionImpulse(int32_t worldX, int32_t worldY, int16_t poolIndex, int16_t blastForce, int16_t blastAngle)
{
    int16_t objectTypeId;
    object_info_struct* info;
    uint8_t status;
    int16_t playerId;
    int16_t impulse;
    int16_t currentSpeed;

    objectTypeId = g_GlobalObjects[poolIndex].objectTypeId;
    info = g_pObjectInfoTableTrack[objectTypeId];
    status = info->status;
    if (status == NORMAL || status == UNKNOWN_8 || status == POWERUP)
    {
        if (objectTypeId == 22 && g_GlobalObjects[poolIndex].spriteOffsetIndex == 1)
        {
            GlobalObject_DestroyInstance(poolIndex);
            playerId = Player_FindWithPedHandle(g_GlobalObjects[poolIndex].parent_entity_id);
            FX_SpawnClusterExplosion(
                g_GlobalObjects[poolIndex].physics.worldX,
                g_GlobalObjects[poolIndex].physics.worldY,
                g_GlobalObjects[poolIndex].physics.worldZ - 0x10000,
                playerId);
        }
        else if (objectTypeId != 22 && objectTypeId != 33 && objectTypeId != 34)
        {
            if (!g_GlobalObjects[poolIndex].currentSpeed)
            {
                if (g_GlobalObjects[poolIndex].objectType == 3)
                    return;
                if (status != INVISIBLE)
                {
                    g_GlobalObjects[poolIndex].pNextActiveObject = g_NextFreeGlobalObjectSlot;
                    g_NextFreeGlobalObjectSlot = &g_GlobalObjects[poolIndex];
                }
            }
            if (g_GlobalObjects[poolIndex].objectType != 3)
            {
                if (blastAngle + 32 < blastAngle && blastForce > 4)
                    blastAngle -= 64;
                else if (blastAngle - 32 > blastAngle && blastForce > 4)
                    blastAngle += 64;
                g_GlobalObjects[poolIndex].movementAngle = blastAngle & 0x3FF;
                // TODO: int16_t computedImpulse = ((2 * blastForce) >> objectWeight) - 1;
                impulse = ((2 * blastForce) >> LOBYTE(g_GlobalObjects[poolIndex].objectType)) - 1;
                g_GlobalObjects[poolIndex].currentSpeed = impulse;
                if (info->depth < 6)
                    g_GlobalObjects[poolIndex].currentSpeed = impulse >> 2;
                if (!g_GlobalObjects[poolIndex].currentSpeed)
                    g_GlobalObjects[poolIndex].currentSpeed = 1;
                currentSpeed = g_GlobalObjects[poolIndex].currentSpeed;
                if (currentSpeed < 0)
                {
                    g_GlobalObjects[poolIndex].currentSpeed = -currentSpeed;
                    g_GlobalObjects[poolIndex].movementAngle = (g_GlobalObjects[poolIndex].movementAngle + 512) & 0x3FF;
                }
                if (g_GlobalObjects[poolIndex].currentSpeed > 4 && g_GlobalObjects[poolIndex].spriteOffsetIndex == 1)
                {
                    g_GlobalObjects[poolIndex].spriteOffsetIndex = 2;
                    Object_UpdateSpriteFrame(&g_GlobalObjects[poolIndex]);
                }
            }
        }
    }
}

//----- (0041BEA0) --------------------------------------------------------
void World_TickGameObjects()
{
    object_info_struct* info;
    GlobalObjectEntry* entry;
    GlobalObjectEntry* obj;
    VehicleEntityMaster* vehicle;
    PedEntityStruct* ped;
    CollisionFootprint3D* footprint;
    GlobalObjectEntry* parent;
    RenderState* trainPhysics;
    SpatialGridLinkNode* hit;
    int32_t halfLength;
    int32_t depth;
    int32_t halfWidth;
    int32_t speed;
    int32_t probeX;
    int32_t probeY;
    int16_t destroyId;
    int16_t angle;
    int32_t newX;
    int32_t newY;
    int32_t terrainZ;
    int32_t groundZ;
    int32_t tileMetadata;
    int16_t movementAngle;
    int16_t canMove;
    int16_t overSlope;
    int16_t slope;
    int16_t corner;
    int16_t i;
    int16_t spriteOffset;
    int16_t spawnedIndex;
    int32_t tile;

    if (g_NextFreeGlobalObjectSlot)
    {
        obj = g_NextFreeGlobalObjectSlot;
        do
        {
            info = g_pObjectInfoTableTrack[obj->objectTypeId];
            if (obj->objectTypeId == 41)
            {
                obj->movementAngle = 512;
                obj->currentSpeed = 16;
                Collision_UnregisterObjectFromGrid(obj, &obj->physics);
                if (obj->ownerType == 1)
                {
                    vehicle = Vehicle_GetFromId(obj->ownerHandle);
                    obj->physics.angle = vehicle->physics_state.angle;
                    obj->physics.worldZ = vehicle->physics_state.worldZ - 1;
                    obj->physics.groundZ = vehicle->physics_state.groundZ - 1;
                    obj->physics.worldX = vehicle->physics_state.worldX;
                    obj->physics.worldY = vehicle->physics_state.worldY;
                    obj->spriteOffsetIndex = 1;
                }
                Traffic_SetSpriteIdAndInfo(&obj->physics, obj->spriteOffsetIndex + info->spr_num - 1);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_OBJECT, obj->entityId, obj, &obj->physics, obj->physics.worldX, obj->physics.worldY);
            }
            if (obj->objectTypeId != 31)
            {
                info = g_pObjectInfoTableTrack[obj->objectTypeId];
                movementAngle = obj->movementAngle;
                halfWidth = info->width >> 17;
                halfLength = info->height >> 17;
                depth = info->depth >> 16;
                if (obj->currentSpeed > 48)
                    obj->currentSpeed = 48;
                probeX = obj->physics.worldX + obj->currentSpeed * g_SineTable[obj->movementAngle];
                probeY = obj->physics.worldY + obj->currentSpeed * g_SineTable[obj->movementAngle + 256];
                if (probeX < 0)
                    probeX = 0;
                if (probeY < 0)
                    probeY = 0;
                if (probeX > 0x3FC00000)
                    probeX = 0x3FFF0000;
                if (probeY > 0x3FC00000)
                    probeY = 0x3FFF0000;
                footprint = Collision_BuildBoundingMatrix(
                    probeX,
                    probeY,
                    obj->physics.worldZ,
                    halfWidth,
                    halfLength,
                    obj->movementAngle,
                    depth,
                    &g_CollisionScratchpad);
                Collision_UpdateActiveAABB(footprint);
                tileMetadata = (g_WorldGridTileMapArray[0][obj->physics.worldY >> 22]
                    [((int32_t)(obj->physics.worldZ & 0xFFC0003F) >> 6) + (obj->physics.worldX >> 22)] & 0x70) >> 4;
                canMove = 1;
                for (i = 0; i < 4; i++)
                {
                    tile = g_WorldGridTileMapArray[0][footprint->corner_y[i] >> 22]
                        [((int32_t)(footprint->corner_z[i] & 0xFFC0003F) >> 6) + (footprint->corner_x[i] >> 22)];
                    overSlope = tile & 0x80;
                    if ((tile & 0x70) == 0x50)
                    {
                        canMove = 0;
                        obj->spriteOffsetIndex = 7;
                        break;
                    }
                }
                hit = SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                if (hit)
                {
                    ped = hit->pEntityStruct.pMasterEntity;
                    if (obj->spriteOffsetIndex >= 8 && obj->spriteOffsetIndex < 26)
                        ped->activeState = PED_STATE_CORPSE_DISSOLVE_1;
                    if (ped->activeState > 0 && ped->activeState < 17 && obj->objectType == 0)
                        obj->currentSpeed = 0;
                }
                SetSpatialQueryMutexLockZero();
                SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_OBJECT, obj->entityId);
                SetSpatialQueryMutexLockZero();
                if (canMove == 1)
                {
                    speed = obj->currentSpeed;
                }
                else
                {
                    obj->currentSpeed = 0;
                    speed = 0;
                }
                newX = obj->physics.worldX + speed * g_SineTable[movementAngle];
                newY = obj->physics.worldY + speed * g_SineTable[movementAngle + 256];
                if (newX < 0)
                    newX = 0;
                if (newY < 0)
                    newY = 0;
                if (newX > 0x3FC00000)
                    newX = 0x3FFF0000;
                if (newY > 0x3FC00000)
                    newY = 0x3FFF0000;
                terrainZ = Map_GetTerrainHeightAt(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ - 0x200000);
                if (terrainZ <= 0x3F0000)
                    terrainZ = 0x3F0000;
                slope = Map_CalculateSlopeHeightOffset(tileMetadata, obj->physics.worldX, obj->physics.worldY, newX, newY);
                Collision_UnregisterObjectFromGrid(obj, &obj->physics);
                obj->physics.worldX = newX;
                obj->physics.worldY = newY;
                if (g_WorldGridTileMapArray[0][footprint->corner_y[0] >> 22]
                        [((int32_t)((footprint->corner_z[0] - 1) & 0xFFC0003F) >> 6) + (footprint->corner_x[0] >> 22)] & 0x80)
                    corner = 0;
                else if (g_WorldGridTileMapArray[0][footprint->corner_y[1] >> 22]
                        [((int32_t)((footprint->corner_z[1] - 1) & 0xFFC0003F) >> 6) + (footprint->corner_x[1] >> 22)] & 0x80)
                    corner = 1;
                else
                    corner = (g_WorldGridTileMapArray[0][footprint->corner_y[2] >> 22]
                        [((int32_t)((footprint->corner_z[2] - 1) & 0xFFC0003F) >> 6) + (footprint->corner_x[2] >> 22)] & 0x80) ? 2
                        : (g_WorldGridTileMapArray[0][footprint->corner_y[3] >> 22]
                        [((int32_t)((footprint->corner_z[3] - 1) & 0xFFC0003F) >> 6) + (footprint->corner_x[3] >> 22)] & 0x80) ? 3 : -1;
                if (corner != -1)
                {
                    obj->physics.groundZ = Collision_UpdateFootprintMinZ(footprint) - 0x400000;
                    if (obj->physics.groundZ < 0)
                        obj->physics.groundZ = 1;
                }
                else
                {
                    obj->physics.groundZ = obj->physics.worldZ;
                    if (obj->physics.groundZ < 0)
                        obj->physics.groundZ = 1;
                }
                if (obj->spriteOffsetIndex < 14 || obj->spriteOffsetIndex > 20)
                    obj->physics.worldZ = terrainZ;
                if (obj->spriteOffsetIndex)
                    SpatialGrid_RegisterObject(
                        SPATIAL_TYPE_OBJECT, obj->entityId, obj, &obj->physics, obj->physics.worldX, obj->physics.worldY);
                if (obj->spriteOffsetIndex < 26)
                    obj->physics.angle = (obj->physics.angle + 64) & 0x3FF;
                if (obj->spriteOffsetIndex >= 14 && obj->spriteOffsetIndex < 26)
                    obj->physics.angle = (obj->physics.angle - 64) & 0x3FF;
                if (obj->spriteOffsetIndex >= 20 && obj->spriteOffsetIndex < 26)
                    obj->physics.angle = (obj->physics.angle - 64) & 0x3FF;
                if (obj->spriteOffsetIndex < 27)
                    obj->spriteOffsetIndex++;
                switch (obj->spriteOffsetIndex)
                {
                case 1:
                    obj->spriteOffsetIndex = 0;
                    break;
                case 2:
                    obj->spriteOffsetIndex = 1;
                    break;
                case 7:
                    obj->spriteOffsetIndex = 2;
                    break;
                case 8:
                    obj->spriteOffsetIndex = 7;
                    break;
                case 14:
                    obj->spriteOffsetIndex = 8;
                    break;
                case 20:
                    obj->spriteOffsetIndex = 14;
                    break;
                case 26:
                    obj->spriteOffsetIndex = 20;
                    break;
                }
                if (obj->spriteOffsetIndex >= 26)
                    obj->currentSpeed = 2;
                if (obj->spriteOffsetIndex >= 26 && obj->actionTimer > 5)
                {
                    obj->spriteOffsetIndex++;
                    obj->actionTimer = 0;
                }
                Object_UpdateSpriteFrame(obj);
                if (obj->physics.worldZ + 0x80000 < terrainZ
                    && (obj->spriteOffsetIndex < 14 || obj->spriteOffsetIndex >= 20 && obj->spriteOffsetIndex < 26))
                {
                    obj->physics.worldZ += 0x50000;
                    if (info->status == UNKNOWN_4 && obj->currentSpeed <= 2)
                        obj->currentSpeed = (Math_GetRandomShort() & 1) + 3;
                    if (obj->spriteOffsetIndex < 8)
                        obj->spriteOffsetIndex = 8;
                    if (Math_GetRandomShort() < 8000 || info->status != UNKNOWN_4)
                        AI_AlertPedestriansToThreat(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ, -1);
                }
                if (obj->spriteOffsetIndex >= 14 && obj->spriteOffsetIndex < 20)
                {
                    obj->physics.worldZ -= 0x50000;
                    obj->actionTimer++;
                    obj->currentSpeed = 3;
                    if (16 - (Math_GetRandomShort() & 7) - obj->objectType <= obj->actionTimer)
                        obj->spriteOffsetIndex = 20;
                    Object_UpdateSpriteFrame(obj);
                }
                if (obj->spriteOffsetIndex >= 31)
                {
                    if (info->status == UNKNOWN_8)
                        obj->spriteOffsetIndex = 26;
                    if (obj->spriteOffsetIndex >= 31)
                    {
                        obj->spriteOffsetIndex = 0;
                        Collision_UnregisterObjectFromGrid(obj, &obj->physics);
                        obj->currentSpeed = 0;
                    }
                }
                spriteOffset = obj->spriteOffsetIndex;
                if ((spriteOffset >= 8 && spriteOffset < 14 || spriteOffset >= 20 && spriteOffset < 26)
                    && obj->physics.worldZ + 0xA0000 >= terrainZ)
                {
                    if (tileMetadata == 1)
                    {
                        if (spriteOffset < 26)
                        {
                            obj->spriteOffsetIndex = 26;
                            Object_UpdateSpriteFrame(obj);
                            obj->actionTimer = 0;
                            obj->physics.angle = 256;
                        }
                    }
                    else
                    {
                        hit = SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                        if (hit)
                            hit->pEntityStruct.pMasterEntity->activeState = PED_STATE_CORPSE_DISSOLVE_1;
                        SetSpatialQueryMutexLockZero();
                        if (obj->spriteOffsetIndex >= 8 && obj->spriteOffsetIndex < 14)
                        {
                            obj->spriteOffsetIndex = 7;
                            obj->currentSpeed = 3;
                            obj->actionTimer = 0;
                            if (info->status == UNKNOWN_4)
                                obj->movementAngle += ((Math_GetRandomShort() & 7) << 6) - 256;
                        }
                        else
                        {
                            switch ((int8_t)info->status)
                            {
                            case 0:
                                if (!info->num_into)
                                    obj->spriteOffsetIndex = 7;
                                else
                                    obj->spriteOffsetIndex = 2;
                                break;
                            case 2:
                                obj->spriteOffsetIndex = 7;
                                break;
                            case 4:
                                obj->spriteOffsetIndex = 2;
                                break;
                            }
                        }
                        Object_UpdateSpriteFrame(obj);
                        angle = (obj->movementAngle + 512) & 0x3FF;
                        newX = obj->physics.worldX + 5 * g_SineTable[angle];
                        newY = obj->physics.worldY + 5 * g_SineTable[angle + 256];
                        if (info->num_into)
                        {
                            for (i = 0; i < info->num_into; i++)
                            {
                                spawnedIndex = GlobalObject_SpawnAmbientEntity(newX, newY, obj->physics.worldZ, info->into[i], 0);
                                if (spawnedIndex != -1)
                                {
                                    if (g_GlobalObjects[spawnedIndex].spriteOffsetIndex == 2)
                                    {
                                        g_GlobalObjects[spawnedIndex].spriteOffsetIndex = 14;
                                        Object_UpdateSpriteFrame(&g_GlobalObjects[spawnedIndex]);
                                        g_GlobalObjects[spawnedIndex].actionTimer = 0;
                                    }
                                    Object_ApplyExplosionImpulse(
                                        obj->physics.worldX,
                                        obj->physics.worldY,
                                        spawnedIndex,
                                        3,
                                        (obj->movementAngle + (Math_GetRandomShort() >> 5)) & 0x3FF);
                                    Math_GetRandomShort();
                                }
                            }
                        }
                    }
                    obj->physics.worldZ = terrainZ;
                }
                if (overSlope && slope > 0)
                {
                    if (++obj->currentSpeed > 8)
                        obj->currentSpeed = 7;
                }
                else
                {
                    if (obj->currentSpeed > 1)
                        obj->currentSpeed--;
                    if (obj->currentSpeed > 0)
                        obj->currentSpeed--;
                }
                if (tileMetadata == 1 && obj->spriteOffsetIndex > 0 && obj->spriteOffsetIndex < 7)
                {
                    obj->spriteOffsetIndex = 26;
                    Object_UpdateSpriteFrame(obj);
                    obj->actionTimer = 0;
                    obj->physics.angle = 256;
                }
                if (obj->currentSpeed <= 0)
                {
                    obj->currentSpeed = 0;
                    groundZ = Map_GetTerrainHeightAt(obj->physics.worldX, obj->physics.worldY, obj->physics.worldZ - 0x200000);
                    if (groundZ <= 0x400000)
                        groundZ = 0x3EFFFF;
                    obj->physics.worldZ = groundZ;
                    if (abs(groundZ - obj->physics.groundZ) > 0x400000)
                    {
                        obj->physics.groundZ = groundZ - 0x400000;
                        if (obj->physics.groundZ <= 0)
                            obj->physics.groundZ = 1;
                    }
                    if (obj->pNextActiveObject)
                        obj->pNextActiveObject->pPrevActivePed = obj->pPrevActivePed;
                    if (obj->pPrevActivePed == NULL)
                        g_NextFreeGlobalObjectSlot = obj->pNextActiveObject;
                    else
                        ((GlobalObjectEntry*)obj->pPrevActivePed)->pNextActiveObject = obj->pNextActiveObject;
                    hit = SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, obj->entityId);
                    if (hit)
                    {
                        ped = hit->pEntityStruct.pMasterEntity;
                        if (obj->objectType <= 0)
                            Object_ApplyExplosionImpulse(ped->physics.worldX, ped->physics.worldY, obj->entityId, 3, ped->physics.angle);
                    }
                    SetSpatialQueryMutexLockZero();
                }
                obj->actionTimer++;
                if (obj->physics.groundZ <= 0)
                {
                    obj->spriteOffsetIndex = 0;
                    Collision_UnregisterObjectFromGrid(obj, &obj->physics);
                }
            }
            obj = obj->pNextActiveObject ? obj->pNextActiveObject : NULL;
        } while (obj);
    }

    if (g_ActivePedsListHead)
    {
        entry = g_ActivePedsListHead;
        do
        {
            info = g_pObjectInfoTableTrack[entry->objectTypeId];
            destroyId = -1;
            if (info->height >> 16 <= ++entry->animTickCount)
            {
                entry->animTickCount = 0;
                if (info->depth >> 16 == ++entry->animFrameIndex)
                {
                    destroyId = entry->entityId;
                    FX_SpawnClusterExplosion(
                        entry->physics.worldX,
                        entry->physics.worldY,
                        entry->physics.worldZ - 0x10000,
                        Player_FindWithPedHandle(entry->parent_entity_id));
                }
            }
            entry = entry->pNextActiveObject;
            if (destroyId != -1)
                GlobalObject_DestroyInstance(destroyId);
        } while (entry);
    }

    if (g_ActiveObjectsListHead)
    {
        entry = g_ActiveObjectsListHead;
        do
        {
            info = g_pObjectInfoTableTrack[entry->objectTypeId];
            destroyId = -1;
            entry->animTickCount++;
            if (entry->objectTypeId == 63 && entry->animTickCount == 1 && entry->spriteOffsetIndex == 5)
                GlobalObject_SpawnAmbientEntity(entry->physics.worldX, entry->physics.worldY, entry->physics.worldZ, 64, entry->angle);
            if (entry->objectTypeId == 18 || entry->objectTypeId == 19 || entry->objectTypeId == 46)
            {
                AI_AlertPedestriansToThreat(entry->physics.worldX, entry->physics.worldY, entry->physics.worldZ, -1);
                Collision_UnregisterObjectFromGrid(entry, &entry->physics);
                if (entry->spriteOffsetIndex == 1)
                    GlobalObject_SpawnAmbientEntity(
                        entry->physics.worldX, entry->physics.worldY, entry->physics.worldZ + 1, 10, entry->physics.angle);
                if (entry->ownerHandle != -1)
                {
                    if (entry->ownerType != 0)
                    {
                        if (entry->ownerType == 1)
                        {
                            vehicle = Vehicle_GetFromId(entry->ownerHandle);
                            if (vehicle->physics_state.worldX < 0x100000 && vehicle->physics_state.worldY < 0x100000)
                            {
                                destroyId = entry->entityId;
                            }
                            else
                            {
                                entry->physics.angle = vehicle->physics_state.angle;
                                entry->physics.worldZ = vehicle->physics_state.worldZ - 2;
                                entry->physics.groundZ = vehicle->physics_state.groundZ - 2;
                                entry->physics.worldX = vehicle->physics_state.worldX;
                                entry->physics.worldY = vehicle->physics_state.worldY;
                            }
                        }
                        else
                        {
                            ped = Pedestrian_GetFromId(entry->ownerHandle);
                            entry->physics.angle = ped->physics.angle;
                            entry->physics.worldZ = ped->physics.worldZ - 1;
                            entry->physics.groundZ = ped->physics.groundZ - 1;
                            entry->physics.worldX = ped->physics.worldX;
                            entry->physics.worldY = ped->physics.worldY;
                        }
                    }
                    else
                    {
                        parent = &g_GlobalObjects[entry->ownerHandle];
                        entry->physics.angle = parent->physics.angle;
                        entry->physics.worldZ = parent->physics.worldZ - 1;
                        if (entry->objectTypeId == 34)
                            entry->physics.groundZ = parent->physics.groundZ + 1;
                        else
                            entry->physics.groundZ = parent->physics.groundZ - 1;
                        entry->physics.worldX = parent->physics.worldX;
                        entry->physics.worldY = parent->physics.worldY;
                    }
                }
                else
                {
                    footprint = Collision_BuildBoundingMatrix(
                        entry->physics.worldX, entry->physics.worldY, entry->physics.worldZ, 4, 4, entry->physics.angle, 16, &g_CollisionScratchpad);
                    hit = SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_PED, SPATIAL_TYPE_OBJECT, entry->entityId);
                    SetSpatialQueryMutexLockZero();
                    if (hit)
                    {
                        ped = hit->pEntityStruct.pMasterEntity;
                        if (ped->globalObjectsPoolIndex == -1)
                        {
                            ped->globalObjectsPoolIndex = Object_SpawnDynamicEventDrop(
                                ped->physics.worldX, ped->physics.worldY, ped->physics.worldZ - 0x10000, 46, ped->entity_id, 2);
                            if (ped->isPlayerControlled != 1)
                            {
                                ped->ai_role = PED_AI_ROLE_FLEEING;
                                ped->sourceX = ped->physics.worldX;
                                ped->sourceY = ped->physics.worldY;
                                ped->ownerEntityHandle = -1;
                            }
                        }
                        ped->healthPercent -= 10;
                    }
                    hit = SpatialGrid_FindNearestEntity(footprint, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_OBJECT, entry->entityId);
                    if (hit)
                    {
                        vehicle = hit->pEntityStruct.pVehicle;
                        if ((vehicle->damagePercent += 5) > 100)
                            vehicle->damagePercent = 100;
                    }
                    SetSpatialQueryMutexLockZero();
                }
                if (entry->physics.groundZ <= 0)
                    entry->physics.groundZ = 1;
                if (entry->physics.worldZ <= 0)
                    entry->physics.worldZ = 1;
                Traffic_SetSpriteIdAndInfo(&entry->physics, entry->spriteOffsetIndex + info->spr_num - 1);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_OBJECT, entry->entityId, entry, &entry->physics, entry->physics.worldX, entry->physics.worldY);
            }
            if (entry->objectTypeId == 10 || entry->objectTypeId == 51)
            {
                Collision_UnregisterObjectFromGrid(entry, &entry->physics);
                entry->physics.worldZ -= 0x10000;
                entry->physics.groundZ -= 0x10000;
                if (entry->physics.groundZ <= 0)
                    entry->physics.groundZ = 1;
                if (entry->physics.worldZ <= 0)
                    entry->physics.worldZ = 1;
                if (entry->physics.worldX < 0x3F800000)
                    entry->physics.worldX += 0x10000;
                if (entry->physics.worldY > 0x40000)
                    entry->physics.worldY -= 0x10000;
                Traffic_SetSpriteIdAndInfo(&entry->physics, entry->spriteOffsetIndex + info->spr_num - 1);
                SpatialGrid_RegisterObject(
                    SPATIAL_TYPE_OBJECT, entry->entityId, entry, &entry->physics, entry->physics.worldX, entry->physics.worldY);
            }
            if (entry->objectTypeId == 67)
            {
                entry->physics.groundZ++;
                Traffic_SetSpriteIdAndInfo(&entry->physics, entry->spriteOffsetIndex + info->spr_num - 1);
            }
            if (entry->objectTypeId == 64 || entry->objectTypeId == 77)
            {
                ped = Pedestrian_GetFromId(entry->angle);
                if (ped->ai_role != PED_AI_ROLE_DEAD && ped->ai_role != PED_AI_ROLE_UNKNOWN_5
                    && ped->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                {
                    entry->actionTimer++;
                    if (ped->ai_role == PED_AI_ROLE_TERRAIN_HAZARD_18)
                        entry->actionTimer = 1000;
                    if (entry->actionTimer > 1000)
                        GlobalObject_DestroyInstance(entry->entityId);
                }
            }
            else if (info->status == POWERUP)
            {
                if (++entry->animTickCount > 2)
                {
                    if (info->aux < ++entry->spriteOffsetIndex)
                        entry->spriteOffsetIndex = 1;
                    Traffic_SetSpriteIdAndInfo(&entry->physics, entry->spriteOffsetIndex + info->spr_num - 1);
                    entry->animTickCount = 0;
                }
            }
            else if (info->height >> 16 <= entry->animTickCount)
            {
                entry->animTickCount = 0;
                if (info->width >> 16 < ++entry->spriteOffsetIndex)
                {
                    entry->spriteOffsetIndex = 1;
                    if (info->depth && !entry->unk_12)
                        entry->animFrameIndex++;
                }
                if (entry->spriteOffsetIndex == 1 && entry->animFrameIndex >= info->depth >> 16 && !entry->unk_12)
                {
                    destroyId = entry->entityId;
                    if (entry->objectTypeId == 18)
                    {
                        GlobalObject_SpawnAmbientEntity(
                            entry->physics.worldX, entry->physics.worldY, entry->physics.worldZ, 19, entry->ownerHandle);
                        if (entry->ownerType == 1)
                            Vehicle_GetFromId(entry->ownerHandle)->attachedChildCount++;
                    }
                }
                else
                {
                    Traffic_SetSpriteIdAndInfo(&entry->physics, entry->spriteOffsetIndex + info->spr_num - 1);
                }
            }
            entry = entry->pNextActiveObject;
            if (destroyId != -1)
            {
                if (info->aux == 1)
                    GlobalObject_UnlinkAndCleanupActiveActor(destroyId);
                else
                    GlobalObject_DestroyInstance(destroyId);
            }
        } while (entry);
    }

    if (g_ActiveGlobalObjectListHead)
    {
        entry = g_ActiveGlobalObjectListHead;
        do
        {
            Collision_UnregisterObjectFromGrid(entry, &entry->physics);
            if (entry->ownerType == 1 || entry->ownerType == 5)
            {
                vehicle = Vehicle_GetFromId(entry->ownerHandle);
                angle = vehicle->physics_state.angle;
                if (entry->ownerType == 5)
                    entry->physics.angle = angle;
                entry->physics.worldZ = vehicle->physics_state.worldZ - 2;
                entry->physics.groundZ = vehicle->physics_state.groundZ - 2;
                newY = vehicle->physics_state.worldY + entry->jointOffsetX * g_SineTable[angle + 256];
                entry->physics.worldX = vehicle->physics_state.worldX + entry->jointOffsetX * g_SineTable[angle]
                    + entry->jointOffsetY * g_SineTable[(angle + 256) & 0x3FF];
                entry->physics.worldY = newY + entry->jointOffsetY * g_SineTable[((angle + 256) & 0x3FF) + 256];
                if (entry->objectTypeId == 53 && ++entry->spriteOffsetIndex == 12)
                    entry->spriteOffsetIndex = 1;
            }
            else if (entry->ownerType == 2)
            {
                trainPhysics = Train_GetPhysicsStateFromPackedByte(entry->ownerHandle);
                angle = trainPhysics->angle;
                entry->physics.angle = angle;
                entry->physics.worldZ = trainPhysics->worldZ - 0x10000;
                entry->physics.groundZ = trainPhysics->groundZ - 1;
                if (entry->jointOffsetY < 0)
                    entry->physics.angle = (entry->physics.angle + 512) & 0x3FF;
                newY = trainPhysics->worldY + entry->jointOffsetX * g_SineTable[angle + 256];
                entry->physics.worldX = trainPhysics->worldX + entry->jointOffsetX * g_SineTable[angle]
                    + entry->jointOffsetY * g_SineTable[(angle + 256) & 0x3FF];
                entry->physics.worldY = newY + entry->jointOffsetY * g_SineTable[((angle + 256) & 0x3FF) + 256];
            }
            else if (entry->ownerType == 4)
            {
                ped = Pedestrian_GetFromId(entry->ownerHandle);
                angle = ped->physics.angle;
                entry->physics.angle = angle;
                entry->physics.worldZ = ped->physics.worldZ + 1;
                entry->physics.groundZ = ped->physics.groundZ + 1;
                newY = ped->physics.worldY + entry->jointOffsetX * g_SineTable[angle + 256];
                entry->physics.worldX = ped->physics.worldX + entry->jointOffsetX * g_SineTable[angle]
                    + entry->jointOffsetY * g_SineTable[(angle + 256) & 0x3FF];
                entry->physics.worldY = newY + entry->jointOffsetY * g_SineTable[((angle + 256) & 0x3FF) + 256];
            }
            else if (entry->ownerType == 0)
            {
                parent = &g_GlobalObjects[entry->ownerHandle];
                angle = parent->physics.angle;
                entry->physics.angle = angle;
                entry->physics.worldZ = parent->physics.worldZ - 1;
                if (entry->objectTypeId == 34)
                    entry->physics.groundZ = parent->physics.groundZ + 1;
                else
                    entry->physics.groundZ = parent->physics.groundZ - 1;
                newY = parent->physics.worldY + entry->jointOffsetX * g_SineTable[angle + 256];
                entry->physics.worldX = parent->physics.worldX + entry->jointOffsetX * g_SineTable[angle]
                    + entry->jointOffsetY * g_SineTable[(angle + 256) & 0x3FF];
                entry->physics.worldY = newY + entry->jointOffsetY * g_SineTable[((angle + 256) & 0x3FF) + 256];
                if ((entry->objectTypeId == 48 || entry->objectTypeId == 49) && ++entry->spriteOffsetIndex == 9)
                    entry->spriteOffsetIndex = 1;
            }
            Object_UpdateSpriteFrame(entry);
            SpatialGrid_RegisterObject(
                SPATIAL_TYPE_OBJECT, entry->entityId, entry, &entry->physics, entry->physics.worldX, entry->physics.worldY);
            entry = entry->pNextActiveObject;
        } while (entry);
    }
    Projectile_UpdateAll();
}

//----- (0041D200) --------------------------------------------------------
void GlobalObject_UnlinkAndCleanupActiveActor(int16_t poolIndex)
{
    GlobalObjectEntry* v1; // ecx
    GlobalObjectEntry* pNextActiveObject; // esi
    int16_t objectTypeId; // ax
    int16_t ownerType; // ax
    int16_t ownerHandle; // cx
    VehicleEntityMaster* v6; // eax

    if (g_ActiveObjectsListHead && g_GlobalObjects[poolIndex].isLinkedToActiveList)
    {
        v1 = g_ActiveObjectsListHead;
        if (v1->entityId == poolIndex)
        {
            g_ActiveObjectsListHead = v1->pNextActiveObject;
            pNextActiveObject = v1;
        }
        else
        {
            pNextActiveObject = v1->pNextActiveObject;
            while (pNextActiveObject->entityId != poolIndex)
            {
                v1 = pNextActiveObject;
                pNextActiveObject = pNextActiveObject->pNextActiveObject;
                if (!pNextActiveObject)
                    goto LABEL_10;
            }
            v1->pNextActiveObject = pNextActiveObject->pNextActiveObject;
        LABEL_10:
            if (!pNextActiveObject)
                sys_FatalEngineError(ERR_LIST_ERROR, 0, 42);
        }
        objectTypeId = pNextActiveObject->objectTypeId;
        if (objectTypeId == 18 || objectTypeId == 19 || objectTypeId == 46)
        {
            ownerHandle = pNextActiveObject->ownerHandle;
            if (ownerHandle != -1)
            {
                ownerType = pNextActiveObject->ownerType;
                if (ownerType)
                {
                    if (ownerType == 1)
                    {
                        v6 = Vehicle_GetFromId(ownerHandle);
                        --v6->attachedChildCount;
                    }
                    else
                    {
                        Pedestrian_GetFromId(ownerHandle)->globalObjectsPoolIndex = -1;
                    }
                }
                pNextActiveObject->ownerType = -1;
                pNextActiveObject->ownerHandle = -1;
            }
            pNextActiveObject->spriteOffsetIndex = 0;
            pNextActiveObject->animTickCount = 0;
            pNextActiveObject->animFrameIndex = 0;
            Traffic_SetSpriteIdAndInfo(
                &pNextActiveObject->physics,
                pNextActiveObject->spriteOffsetIndex
                + g_pObjectInfoTableTrack[g_GlobalObjects[poolIndex].objectTypeId]->spr_num
                - 1);
        }
        pNextActiveObject->isLinkedToActiveList = 0;
    }
}

//----- (0041D380) --------------------------------------------------------
void GlobalObject_DestroyInstance(int16_t poolIndex)
{
    struct RenderState* p_physics;
    int16_t objectTypeId;
    uint8_t status;
    GlobalObjectEntry* prev;
    GlobalObjectEntry* pNextActiveObject;
    GlobalObjectEntry* prevPed;
    GlobalObjectEntry* ped;

    p_physics = &g_GlobalObjects[poolIndex].physics;
    Collision_UnregisterObjectFromGrid(&g_GlobalObjects[poolIndex], p_physics);
    objectTypeId = g_GlobalObjects[poolIndex].objectTypeId;
    if (objectTypeId == 11 || objectTypeId == 12 || objectTypeId == 17)
    {
        Game_DecrementTileVehicleCount(p_physics->worldX, g_GlobalObjects[poolIndex].physics.worldY);
        --g_LiveAmbientVehicleCount;
    }
    if (g_GlobalObjects[poolIndex].objectTypeId == 10)
        Map_DecrementTileSkidmarkDensity(p_physics->worldX, g_GlobalObjects[poolIndex].physics.worldY);
    g_GlobalObjects[poolIndex].spriteOffsetIndex = 0;
    status = g_pObjectInfoTableTrack[g_GlobalObjects[poolIndex].objectTypeId]->status;
    if (status == CAROBJECT)
    {
        if (g_ActiveGlobalObjectListHead)
        {
            if (g_ActiveGlobalObjectListHead->entityId == poolIndex)
            {
                g_ActiveGlobalObjectListHead = g_ActiveGlobalObjectListHead->pNextActiveObject;
            }
            else
            {
                prev = g_ActiveGlobalObjectListHead;
                pNextActiveObject = g_ActiveGlobalObjectListHead->pNextActiveObject;
                if (pNextActiveObject)
                {
                    while (pNextActiveObject->entityId != poolIndex)
                    {
                        prev = pNextActiveObject;
                        pNextActiveObject = pNextActiveObject->pNextActiveObject;
                        if (!pNextActiveObject)
                            return;
                    }
                    prev->pNextActiveObject = pNextActiveObject->pNextActiveObject;
                }
            }
        }
    }
    else if (status == PARTICLE || status == POWERUP)
    {
        GlobalObject_UnlinkAndCleanupActiveActor(poolIndex);
    }
    else if (status == PEDESTRIAN && g_ActivePedsListHead)
    {
        prevPed = g_ActivePedsListHead;
        if (g_ActivePedsListHead->entityId == poolIndex)
        {
            g_ActivePedsListHead = g_ActivePedsListHead->pNextActiveObject;
        }
        else
        {
            ped = prevPed->pNextActiveObject;
            while (ped->entityId != poolIndex)
            {
                prevPed = ped;
                ped = ped->pNextActiveObject;
                if (!ped)
                    return;
            }
            prevPed->pNextActiveObject = ped->pNextActiveObject;
        }
    }
}

//----- (0041D310) --------------------------------------------------------
void Projectile_DestroyEntity(int16_t projectileId)
{
    if (g_NextFreeGlobalObjectSlot)
    {
        int16_t targetId = projectileId;
        GlobalObjectEntry* previous = g_NextFreeGlobalObjectSlot;
        GlobalObjectEntry* current;

        if (previous->entityId == targetId)
        {
            g_NextFreeGlobalObjectSlot = previous->pNextActiveObject;
            GlobalObject_DestroyInstance(targetId);
            return;
        }
        current = previous->pNextActiveObject;
        if (current)
        {
            do
            {
                if (current->entityId == targetId)
                {
                    previous->pNextActiveObject = current->pNextActiveObject;
                    GlobalObject_DestroyInstance(targetId);
                    return;
                }
                previous = current;
                current = current->pNextActiveObject;
            } while (current);
            GlobalObject_DestroyInstance(targetId);
            return;
        }
    }
    GlobalObject_DestroyInstance(projectileId);
}

//----- (0041D4C0) --------------------------------------------------------
void Vehicle_DestroySubComponents(int16_t vehicleId)
{
    VehicleEntityMaster* v1; // esi

    v1 = Vehicle_GetFromId(vehicleId);
    FX_CallSpawnClusterExplosion(
        v1->physics_state.worldX,
        v1->physics_state.worldY,
        v1->physics_state.worldZ - 0x20000,
        v1->attacking_player_id);
    g_GlobalObjects[v1->childAttachmentObject1].objectTypeId = 39;
    g_GlobalObjects[v1->childAttachmentObject2].objectTypeId = 38;
}

//----- (0041D530) --------------------------------------------------------
void GlobalObject_SetUnknown0x12To1(int16_t objectId)
{
    g_GlobalObjects[objectId].unk_12 = 1;
}

//----- (0041D550) --------------------------------------------------------
void GlobalObj_DestroyInstance(int16_t param_1)
{
    GlobalObject_DestroyInstance(param_1);
}

