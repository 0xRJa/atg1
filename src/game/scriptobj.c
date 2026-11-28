#include "scriptobj.h"
#include "system.h"
#include "script.h"
#include "collision.h"
#include "carinfo.h"
#include "gmath.h"
#include "asmutil.h"
#include "ped.h"
#include "prop.h"
#include "road.h"
#include "player.h"
#include "alarms.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Script_UpdateAnimatedMoverPlatform */
#include "scriptai.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; makes ActiveScript_SpawnHelicopter byte-exact */
#include "tileattr.h"

TrackingTargetContext g_PlayerGlobalTrackingContextProxy;
ScriptGlobalObjectEntry g_ActiveScriptObject; // idb

//----- (00471F30) --------------------------------------------------------
TrackingTargetContext* ActiveScript_GetTrackingFromScript()
{
    TrackingTargetContext* destination = &g_PlayerGlobalTrackingContextProxy;
    destination->current_speed = g_ActiveScriptObject.currentSpeed;
    destination->world_pos_x = g_ActiveScriptObject.physics.worldX;
    destination->world_pos_y = g_ActiveScriptObject.physics.worldY;
    destination->world_pos_z_delta = g_ActiveScriptObject.physics.worldZ;
    return destination;
}

//----- (00471F70) --------------------------------------------------------
void Multiplayer_ResetMissionObjectProxy()
{
    g_ActiveScriptObject.poolIndex = -1;
    g_ActiveScriptObject.target1X = -1;
    g_ActiveScriptObject.animTickCount = 0;
    g_ActiveScriptObject.target1Y = -1;
    g_ActiveScriptObject.animFrameIndex = -1;
    g_ActiveScriptObject.target1Z = -1;
    g_ActiveScriptObject.animFrameReserved = 0;
    g_ActiveScriptObject.currentPhaseState = 0;
    g_ActiveScriptObject.unknown0x19 = 0;
    g_ActiveScriptObject.unknown0x18 = -1;
    g_ActiveScriptObject.currentSpeed = 0;
    g_ActiveScriptObject.stateDelayTimer = 0;
}

//----- (00471FD0) --------------------------------------------------------
void ActiveScript_SetTarget2(int targetX, int targetY)
{
    g_ActiveScriptObject.target2X = targetX;
    g_ActiveScriptObject.target2Y = targetY;
}

//----- (00471FF0) --------------------------------------------------------
void ActiveScript_SpawnHelicopter(
    int32_t tileX,
    int32_t tileY,
    uint32_t tileZ,
    int16_t heading,
    int parsedCoordX,
    int parsedCoordY,
    int parsedCoordZ)
{
    GlobalObjectEntry* blades;
    int32_t bladesX;
    int32_t bladesY;

    if (g_ActiveScriptObject.poolIndex != -1)
        sys_FatalEngineError(ERR_CHOPPER_ALREADY_CREATED, 341, 0);
    g_ActiveScriptObject.animFrameIndex = -1;
    g_ActiveScriptObject.unknown0x18 = -1;
    g_ActiveScriptObject.animFrameReserved = 0;
    g_ActiveScriptObject.unknown0x19 = 0;
    g_ActiveScriptObject.currentSpeed = 0;
    g_ActiveScriptObject.stateDelayTimer = 0;
    g_ActiveScriptObject.target1X = parsedCoordX;
    g_ActiveScriptObject.poolIndex = 0;
    g_ActiveScriptObject.target1Y = parsedCoordY;
    g_ActiveScriptObject.target1Z = parsedCoordZ;
    g_ActiveScriptObject.animTickCount = heading;
    g_ActiveScriptObject.currentPhaseState = 1;
    g_ActiveScriptObject.physics.groundZ = tileZ;
    bladesX = tileX + 17 * g_SineTable[heading];
    bladesY = tileY + 17 * g_SineTable[heading + 256];
    g_ActiveScriptObject.attachedObjectId = GlobalObject_SpawnAmbientEntity(bladesX, bladesY, tileZ, 92, heading);
    if (g_ActiveScriptObject.attachedObjectId < 0)
        sys_FatalEngineError(ERR_UNABLE_TO_CREATE_HELICOPTER_BLADES, 341, 0);
    blades = Game_GetGlobalObjectById(g_ActiveScriptObject.attachedObjectId);
    RenderState_Initialize(
        &g_ActiveScriptObject.physics,
        tileX,
        tileY,
        tileZ,
        heading,
        g_pCarInfoTableTrack[g_ModelToCarInfoLookup[88]]->spr_num);
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_SCRIPT_HELICOPTER,
        0,
        &g_ActiveScriptObject,
        &g_ActiveScriptObject.physics,
        tileX,
        tileY);
    blades->physics.worldZ = g_ActiveScriptObject.physics.worldZ - 0x10000;
    blades->unk_12 = 1;
}

//----- (00472150) --------------------------------------------------------
int16_t Script_TurnTowardsTarget(ScriptGlobalObjectEntry* pScript, int32_t targetX, int32_t targetY)
{
    int16_t targetAngle;
    int16_t angle;
    int16_t delta;

    targetAngle = Math_Atan2_FixedPoint(targetY - pScript->physics.worldY, targetX - pScript->physics.worldX);
    angle = pScript->physics.angle;
    delta = (1024 - angle + targetAngle) & 0x3FF;
    if (delta != 0)
    {
        angle &= 0x3FF;
        pScript->physics.angle = angle;
        if (delta > 4 && delta < 1020)
        {
            if (delta < 512)
                pScript->physics.angle = angle + 4;
            else
                pScript->physics.angle = angle - 4;
        }
        else if (delta > 0 && delta < 512)
        {
            pScript->physics.angle = angle + delta;
        }
        else if (delta < 1024)
        {
            pScript->physics.angle = delta + angle - 1024;
        }
        return delta == 0 ? 1 : -1;
    }
    return 1;
}

//----- (004721F0) --------------------------------------------------------
void Script_SyncAttachedObjectPhysics(ScriptGlobalObjectEntry* pScript)
{
    GlobalObjectEntry* obj;
    RenderState* p_physics;
    int16_t angle;
    int32_t x;
    int32_t y;

    obj = Game_GetGlobalObjectById(pScript->attachedObjectId);
    p_physics = &obj->physics;
    Collision_UnregisterObjectFromGrid(obj, p_physics);
    angle = pScript->physics.angle;
    y = pScript->physics.worldY + 17 * g_SineTable[angle + 256];
    x = pScript->physics.worldX;
    p_physics->worldX = x + 17 * g_SineTable[angle];
    obj->physics.worldY = y;
    obj->physics.worldZ = pScript->physics.worldZ - 0x10000;
    obj->physics.groundZ = 0;
    SpatialGrid_RegisterObject(SPATIAL_TYPE_OBJECT, obj->entityId, obj, p_physics, p_physics->worldX, obj->physics.worldY);
}

//----- (00472280) --------------------------------------------------------
void Script_UpdateAnimatedMoverPlatform()
{
    int32_t tileY;
    int32_t tileX;
    int32_t targetTileX;
    int32_t targetTileY;
    int32_t pedId;
    PedEntityStruct* ped;
    int32_t destTileX;
    int32_t destTileY;
    int32_t newX;
    int32_t newY;
    GlobalObjectEntry* attached;
    int32_t groundHeight;

    tileY = g_ActiveScriptObject.physics.worldY >> 22;
    tileX = g_ActiveScriptObject.physics.worldX >> 22;
    targetTileX = g_ActiveScriptObject.target1X >> 22;
    targetTileY = g_ActiveScriptObject.target1Y >> 22;
    if (g_ActiveScriptObject.poolIndex != -1)
    {
        attached = Game_GetGlobalObjectById(g_ActiveScriptObject.attachedObjectId);
        switch (g_ActiveScriptObject.currentPhaseState)
        {
        case 1:
            if (Script_TurnTowardsTarget(&g_ActiveScriptObject, g_ActiveScriptObject.target1X, g_ActiveScriptObject.target1Y) == 1)
            {
                g_ActiveScriptObject.currentPhaseState = 2;
                g_ActiveScriptObject.currentSpeed = 5;
            }
            break;
        case 2:
            if (targetTileX - 1 > tileX || targetTileX + 1 < tileX || targetTileY - 1 > tileY || targetTileY + 1 < tileY)
            {
                if (g_ActiveScriptObject.currentSpeed < 15)
                    g_ActiveScriptObject.currentSpeed++;
            }
            else
            {
                g_ActiveScriptObject.currentPhaseState = 3;
            }
            break;
        case 3:
            groundHeight = Map_GetTerrainHeightAt(
                g_ActiveScriptObject.physics.worldX,
                g_ActiveScriptObject.physics.worldY,
                g_ActiveScriptObject.physics.worldZ);
            if (targetTileX == tileX && targetTileY == tileY && g_ActiveScriptObject.currentSpeed > 0)
            {
                g_ActiveScriptObject.currentSpeed -= 2;
                if (g_ActiveScriptObject.currentSpeed < 0)
                    g_ActiveScriptObject.currentSpeed = 0;
            }
            else if (g_ActiveScriptObject.currentSpeed > 5)
            {
                g_ActiveScriptObject.currentSpeed--;
            }
            if (g_ActiveScriptObject.currentSpeed <= 0
                && Script_TurnTowardsTarget(&g_ActiveScriptObject, g_ActiveScriptObject.target1X, g_ActiveScriptObject.target1Y) == 1)
            {
                if (groundHeight - 0x420000 > g_ActiveScriptObject.physics.worldZ)
                {
                    g_ActiveScriptObject.physics.worldZ += 0x20000;
                    g_ActiveScriptObject.physics.groundZ = g_ActiveScriptObject.physics.worldZ;
                }
                else
                {
                    g_ActiveScriptObject.currentPhaseState = 4;
                    g_ActiveScriptObject.stateDelayTimer = 40;
                }
            }
            break;
        case 4:
            if (g_ActiveScriptObject.stateDelayTimer > 0)
            {
                g_ActiveScriptObject.stateDelayTimer--;
            }
            else
            {
                g_ActiveScriptObject.currentPhaseState = 5;
                pedId = Player_GetPedHandle(0);
                ped = Pedestrian_GetFromId(pedId);
                Collision_UnregisterObjectFromGrid(ped, &ped->physics);
                Player_SetTargetVehicleParams(0, VINTERACTION_STATE_TrackingFromScript, 0);
                Player_SnapToVehicle(0);
            }
            break;
        case 5:
            if (g_ActiveScriptObject.physics.worldZ > 0x20000)
            {
                g_ActiveScriptObject.physics.worldZ -= 0x20000;
                g_ActiveScriptObject.physics.groundZ = g_ActiveScriptObject.physics.worldZ;
                Script_TurnTowardsTarget(&g_ActiveScriptObject, g_ActiveScriptObject.target2X, g_ActiveScriptObject.target2Y);
            }
            else if (Script_TurnTowardsTarget(&g_ActiveScriptObject, g_ActiveScriptObject.target2X, g_ActiveScriptObject.target2Y) == 1)
            {
                g_ActiveScriptObject.physics.worldZ = 0x20000;
                g_ActiveScriptObject.physics.groundZ = 1;
                attached->physics.groundZ = 0;
                g_ActiveScriptObject.currentPhaseState = 6;
                g_ActiveScriptObject.currentSpeed = 5;
            }
            break;
        case 6:
            destTileX = g_ActiveScriptObject.target2X >> 22;
            destTileY = g_ActiveScriptObject.target2Y >> 22;
            if (destTileX - 1 > tileX || destTileX + 1 < tileX || destTileY - 1 > tileY || destTileY + 1 < tileY)
            {
                if (g_ActiveScriptObject.currentSpeed < 39)
                    g_ActiveScriptObject.currentSpeed++;
            }
            else
            {
                g_ActiveScriptObject.currentPhaseState = 7;
            }
            break;
        case 7:
            Player_SetWorldXYZ(
                g_ActiveScriptObject.physics.worldX,
                g_ActiveScriptObject.physics.worldY,
                g_ActiveScriptObject.physics.worldZ,
                0);
            Alarm_ScheduleEvent(30, 1);
            g_ActiveScriptObject.currentPhaseState = 8;
            break;
        }
        newX = g_ActiveScriptObject.physics.worldX
            + g_ActiveScriptObject.currentSpeed * g_SineTable[g_ActiveScriptObject.physics.angle];
        newY = g_ActiveScriptObject.physics.worldY
            + g_ActiveScriptObject.currentSpeed * g_SineTable[g_ActiveScriptObject.physics.angle + 256];
        Collision_UnregisterObjectFromGrid(&g_ActiveScriptObject, &g_ActiveScriptObject.physics);
        g_ActiveScriptObject.physics.worldX = newX;
        g_ActiveScriptObject.physics.worldY = newY;
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_SCRIPT_HELICOPTER,
            0,
            &g_ActiveScriptObject,
            &g_ActiveScriptObject.physics,
            newX,
            newY);
        Script_SyncAttachedObjectPhysics(&g_ActiveScriptObject);
    }
}

