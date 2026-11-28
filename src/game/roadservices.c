#include "roadservices.h"
#include "triggers.h"
#include "pathing.h"
#include "gmath.h"
#include "vehiclehit.h"
#include <stdlib.h>

/* Defined later in this file. */
int16_t RoadNetwork_SpawnRoadblockVehicle(int16_t roadSegmentId, LevelTrigger* param_2);

int16_t g_AmbientGarbagePool[12];

//----- (0043C050) --------------------------------------------------------
void RoadNetwork_InjectHazardTrigger(LevelTrigger* param_1)
{
    int16_t v1; // bp
    RoadSegment* v2; // edi
    int8_t activeConnectionCount; // al
    LevelTrigger* v4; // ebx
    int16_t v6; // cx
    int16_t* p_hasCollision; // eax
    int16_t FreeDynamicSlot; // ax
    RoadSegment* pRoad; // eax

    v1 = 0;
    if (g_AmbientHazardCount <= 0)
    {
    LABEL_13:
        if (param_1->linkedSegmentId == -1 && g_AmbientHazardCount < 10)
        {
            FreeDynamicSlot = RoadSegments_FindFreeDynamicSlot();
            if (FreeDynamicSlot != -1)
            {
                pRoad = Game_GetRoadSegment(FreeDynamicSlot);
                v2 = pRoad;
                if (pRoad)
                {
                    if (RoadNetwork_SpawnRoadblockVehicle(pRoad->segment_id, param_1) != -1)
                    {
                        Pedestrian_GetFromId(param_1->coord.id)->ai_role = PED_AI_ROLE_SERVICE_ASSIGNED_0C;
                        v2->node_connections[v2->baseConnectionIndex] = param_1->coord.id;
                        ++v2->activeConnectionCount;
                        param_1->triggerMode = 1;
                        RoadNetwork_DispatchVehiclePathfinder(v2);
                    }
                }
            }
        }
    }
    else
    {
        while (1)
        {
            v2 = Game_GetRoadSegment(g_AmbientGarbagePool[v1]);
            if (v2)
            {
                if (v2->masterEntityId != param_1->coord.id && v2->associatedHazardTriggerId != param_1->coord.id)
                {
                    activeConnectionCount = v2->activeConnectionCount;
                    if (activeConnectionCount > 0 && activeConnectionCount < 10 && param_1->linkedSegmentId < 0)
                    {
                        v4 = &g_LevelTriggerPool[*((int16_t*)&v2->baseConnectionIndex + activeConnectionCount)];
                        v6 = abs(param_1->coord.tile.x - v4->coord.tile.x);
                        if ((int16_t)(abs(param_1->coord.tile.y - v4->coord.tile.y) + v6) < 10)
                            break;
                    }
                }
            }
            if (g_AmbientHazardCount <= ++v1)
                goto LABEL_13;
        }
        param_1->linkedSegmentId = v2->segment_id;
        v2->node_connections[v2->activeConnectionCount] = param_1->coord.id;
        Pedestrian_GetFromId(param_1->coord.id)->ai_role = PED_AI_ROLE_SERVICE_ASSIGNED_0C;
        ++v2->activeConnectionCount;
        p_hasCollision = &v2->pOccupyingVehicle->hasCollision;
        if (!*p_hasCollision)
            *p_hasCollision = 1;
    }
}

static __inline void RoadNetwork_ApplyRoadblockCopProfileInline(PedEntityStruct* ped)
{
    Actor_ApplyCopProfile(&ped->likelyFactionId, &ped->paletteId);
    PhysicsState_SetPaletteId(&ped->physics, ped->paletteId);
}

//----- (0043C1B0) --------------------------------------------------------
int16_t RoadNetwork_SpawnRoadblockVehicle(int16_t roadSegmentId, LevelTrigger* trigger)
{
    int16_t vehicleId;
    VehicleEntityMaster* vehicle;
    RoadSegment* road;
    int16_t currentDriverEntityHandle;
    PedEntityStruct* driver;

    vehicleId = -1;
    road = Game_GetRoadSegment(roadSegmentId);
    if (road)
    {
        road->controllerSlotState = 1;
        RoadNetwork_FindNearestDispatchBase(road, trigger);
        vehicleId = Entity_AllocatePoolSlot(
            (road->tile.x << 22) + 0x200000,
            (road->tile.y << 22) + 0x200000,
            (road->tile.z << 22) + 0x3E0000,
            5,
            1);

        if (vehicleId != -1)
        {
            vehicle = Vehicle_GetFromId(vehicleId);
            vehicle->hasCollision = 1;
            vehicle->driverAIClass = VEHICLE_CONTROL_SERVICE_ROUTE;
            vehicle->current_path_index = 1;
            vehicle->road_segment_id = roadSegmentId;
            vehicle->max_speed = 15;
            vehicle->braking_deceleration_limit = 6;
            vehicle->entity_type = 0;
            currentDriverEntityHandle = vehicle->currentDriverEntityHandle;
            if (currentDriverEntityHandle != -1)
            {
                driver = Pedestrian_GetFromId(currentDriverEntityHandle);
                RoadNetwork_ApplyRoadblockCopProfileInline(driver);
            }
            road->baseConnectionIndex = 0;
            road->activeConnectionCount = 0;
            road->scriptAiMode = AI_MODE_CRUISE;
            road->pathfind_origin_segment_id = road->segment_id;
            road->masterVehicleId = vehicleId;
            road->async_search_ticks = 0;
            road->pOccupyingVehicle = vehicle;
            g_AmbientGarbagePool[g_AmbientHazardCount++] = road->segment_id;
        }
    }
    return vehicleId;
}

//----- (0043C2E0) --------------------------------------------------------
void Traffic_UnregisterAmbientSegment(RoadSegment* param_1)
{
    int16_t i; // dx
    int16_t masterEntityId; // ax
    PedEntityStruct* v3; // eax

    for (i = 0; g_AmbientGarbagePool[i] != param_1->segment_id; ++i)
        ;
    g_AmbientGarbagePool[i] = g_AmbientGarbagePool[g_AmbientHazardCount - 1];
    --g_AmbientHazardCount;
    masterEntityId = param_1->masterEntityId;
    if (masterEntityId != -1)
    {
        v3 = Pedestrian_GetFromId(masterEntityId);
        Ped_DeactivatePoolEntry(v3->entity_id);
    }

    if (param_1->segment_id == g_ActiveProcessingSlotId)
        g_ActiveProcessingSlotId = -1;

    Vehicle_Teardown(param_1->masterVehicleId);
    RoadSegment_Clear(param_1);
}

//----- (0043C370) --------------------------------------------------------
int16_t Traffic_UpdateScheduledServiceRouteAI(RoadSegment* param_1)
{
    PedEntityStruct* v1; // ebp
    struct VehicleEntityMaster* pOccupyingVehicle; // edi
    int16_t masterEntityId; // ax
    int16_t v17; // ebx
    PedEntityStruct* v4; // ebx
    PedEntityStruct* v5; // eax
    uint8_t scriptAiMode; // al
    PedEntityStruct* v7; // eax
    int16_t v8; // ax
    int16_t IsWithinSimulationRange; // ax
    int8_t baseConnectionIndex; // cl
    int8_t v12; // cl
    int8_t activeConnectionCount; // dl
    LevelTrigger* v15; // ecx
    int32_t v18;
    int32_t v19; // eax
    uint8_t v20; // al
    int16_t i; // dx
    int16_t v22; // ax
    PedEntityStruct* v23; // eax
    int16_t v24; // ax
    PedEntityStruct* v25; // eax
    int16_t v26; // cx
    PedEntityStruct* v27; // eax
    PedEntityStruct* v28; // eax
    int16_t v29; // di
    struct VehicleEntityMaster* v30; // ebx
    int16_t v31; // ax
    PedEntityStruct* v32; // eax
    PedEntityStruct* v33; // edi
    PedEntityStruct* v34; // edi
    PedEntityStruct* v35; // edi
    int16_t v36; // ax
    int16_t v37; // ax
    PedEntityStruct* v38; // eax
    int16_t v39; // cx
    PedEntityStruct* v40; // eax
    PedEntityStruct* v41; // eax
    PedEntityStruct* v42; // eax
    PedEntityStruct* v43; // eax
    int16_t v44; // ax
    PedEntityStruct* v45; // eax
    int16_t v46; // cx
    PedEntityStruct* v47; // eax
    PedEntityStruct* v48; // eax
    PedEntityStruct* v49; // eax
    PedEntityStruct* v50; // ebx
    PedEntityStruct* v51; // eax
    AiRole ai_role; // ecx
    int16_t v53; // ax
    int16_t v54; // ax
    int16_t v55; // cx
    PedEntityStruct* v56; // eax
    int16_t v57; // ax
    int16_t j; // dx
    int16_t v60; // ax
    PedEntityStruct* v61; // eax
    uint8_t v62; // al
    int16_t v64; // [esp+12h] [ebp-2h]

    v1 = 0;
    v64 = 0;
    pOccupyingVehicle = param_1->pOccupyingVehicle;
    if (pOccupyingVehicle->driverAIClass != VEHICLE_CONTROL_SERVICE_ROUTE)
    {
        masterEntityId = param_1->masterEntityId;
        if (masterEntityId >= 0 && param_1->associatedHazardTriggerId >= 0)
        {
            v4 = Pedestrian_GetFromId(masterEntityId);
            v5 = Pedestrian_GetFromId(param_1->associatedHazardTriggerId);
            v4->targetTileX = 0;
            v4->hasArrivedAtWaypoint = 1;
            v5->targetTileX = 0;
            v5->hasArrivedAtWaypoint = 1;
            param_1->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        }
    }
    scriptAiMode = param_1->scriptAiMode;
    if (scriptAiMode > 0x50 && scriptAiMode < 0x66)
    {
        v7 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
        if (param_1->scriptAiMode < (ROAD_MODE_67)
            && (v7->healthPercent || v7->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C || v7->offscreenFrameCounter > 950))
        {
            v8 = param_1->masterEntityId;
            if (v8 > -1)
            {
                v7 = Pedestrian_GetFromId(v8);
                IsWithinSimulationRange = Pedestrian_IsWithinSimulationRange(v7);
                param_1->scriptAiMode = ROAD_MODE_6C;
                if (IsWithinSimulationRange)
                    param_1->scriptAiMode = ROAD_MODE_66;
            }
        }
    }
    switch (param_1->scriptAiMode)
    {
    case 1u:
        if (param_1->target_tile_x && (g_DistanceToTargetTile >= 5 || pOccupyingVehicle->currentVelocitySigned)
            || param_1->isCurrentlyReversing)
        {
            v64 = 1;
        }
        else
        {
            if (param_1->junctionTrackingState)
            {
                param_1->junctionTrackingState = 4;
                UpdateVehicleTrafficLightAI(param_1, pOccupyingVehicle);
            }
            pOccupyingVehicle->currentVelocitySigned = 0;
            pOccupyingVehicle->is_handbrake_active = 0;
            pOccupyingVehicle->current_applied_force = 0;
            pOccupyingVehicle->is_emergency_braking = 0;
            pOccupyingVehicle->hasCollision = 0;
            param_1->scriptAiMode = ROAD_MODE_50;
        }
        break;
    case SERVICE_ROUTE_ADVANCE_STOP:
        baseConnectionIndex = param_1->baseConnectionIndex;
        v12 = baseConnectionIndex + 1;
        param_1->scriptActionGroupIdx = 0;
        activeConnectionCount = param_1->activeConnectionCount;
        param_1->baseConnectionIndex = v12;
        param_1->recoveryPhaseIndex = 0;
        param_1->isCurrentlyReversing = 0;
        if (activeConnectionCount > v12)
        {
            param_1->lookaheadCeiling = 0;
            param_1->clearanceFlagsA = 0;
            param_1->pathPhaseIndex = 0;
            v15 = &g_LevelTriggerPool[param_1->node_connections[v12]];
            v18 = abs((uint8_t)(pOccupyingVehicle->physics_state.worldY >> 22) - v15->coord.tile.y);
            v19 = abs((uint8_t)(pOccupyingVehicle->physics_state.worldX >> 22) - v15->coord.tile.x);
            v17 = v18 > v19 ? v18 : v19;
            param_1->tile.x = v15->coord.tile.x;
            param_1->tile.y = v15->coord.tile.y;
            param_1->tile.z = v15->coord.tile.z;
            if (v17 > 5)
                param_1->scriptAiMode = AI_MODE_ASYNC_PATHFIND_START;
            else
                param_1->scriptAiMode = ROAD_MODE_50;
        }
        else
        {
            pOccupyingVehicle->hasCollision = 1;
            pOccupyingVehicle->is_handbrake_active = 0;
            param_1->lookaheadCeiling = 0;
            param_1->pathPhaseIndex = 0;
            param_1->tile.x = g_FirstHospitalTileX;
            param_1->tile.y = g_FirstHospitalTileY;
            v20 = g_FirstHospitalTileZ;
            param_1->previousScriptAiMode = 3;
            param_1->scriptAiMode = SERVICE_ROUTE_START_RETURN;
            param_1->activeConnectionCount = 10;
            param_1->baseConnectionIndex = 10;
            param_1->tile.z = v20;
        }
        break;
    case SERVICE_ROUTE_START_RETURN:
        if (g_ActiveProcessingSlotId < 0)
        {
            param_1->lookaheadCeiling = 0;
            param_1->clearanceFlagsA = 0;
            param_1->pathPhaseIndex = 0;
            pOccupyingVehicle->current_path_index = 0;
            param_1->scriptAiMode = AI_MODE_DEPOT_INITIALIZE;
            param_1->activeConnectionCount = 10;
            param_1->baseConnectionIndex = 10;
            Vehicle_RouteToHospital(param_1);
        }
        break;
    case 4u:
        UpdateVehicleTrafficLightAI(param_1, pOccupyingVehicle);
        if (!param_1->target_tile_x)
        {
            for (i = 0; g_AmbientGarbagePool[i] != param_1->segment_id; ++i)
                ;
            g_AmbientGarbagePool[i] = g_AmbientGarbagePool[g_AmbientHazardCount - 1];
            g_AmbientHazardCount--;
            v22 = param_1->masterEntityId;
            if (v22 != -1)
            {
                v23 = Pedestrian_GetFromId(v22);
                Ped_DeactivatePoolEntry(v23->entity_id);
            }
            if (param_1->segment_id == g_ActiveProcessingSlotId)
                g_ActiveProcessingSlotId = -1;
            Vehicle_Teardown(param_1->masterVehicleId);
            RoadSegment_Clear(param_1);
        }
        else
        {
            v64 = 1;
        }
        break;
    case 0x50u:
        v24 = param_1->masterEntityId;
        if (v24 < 0
            || param_1->associatedHazardTriggerId < 0
            || param_1->node_connections[param_1->baseConnectionIndex] < 0)
        {
            v26 = -1;
        }
        else
        {
            v25 = Pedestrian_GetFromId(v24);
            if (Pedestrian_IsWithinSimulationRange(v25) == 1)
            {
                v26 = 1;
            }
            else
            {
                v27 = Pedestrian_GetFromId(param_1->associatedHazardTriggerId);
                if (Pedestrian_IsWithinSimulationRange(v27) == 1)
                {
                    v26 = 1;
                }
                else
                {
                    v28 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
                    v26 = Pedestrian_IsWithinSimulationRange(v28) == 1;
                }
            }
        }
        if (!v26)
        {
            param_1->scriptAiMode = ROAD_MODE_6C;
        }
        else
        {
            pOccupyingVehicle->hasCollision = 0;
            pOccupyingVehicle->currentVelocitySigned = 0;
            pOccupyingVehicle->is_emergency_braking = 1;
            pOccupyingVehicle->is_handbrake_active = 1;
            pOccupyingVehicle->current_applied_force = 0;
            if (Vehicle_IntensifyFireStage(param_1->masterVehicleId) == 1)
                param_1->scriptAiMode = 90;
        }
        break;
    case 0x5Au:
        v29 = 1;
        v30 = param_1->pOccupyingVehicle;
        v31 = PedPool_SpawnReservedLawEnforcement(
            v30->rear_axle_pos_x,
            v30->rear_axle_pos_y,
            v30->physics_state.worldZ + 0x10000,
            1,
            (v30->physics_state.angle + 512) & 0x3FF,
            0,
            0,
            0,
            0);
        if (v31 < 0)
        {
            v29 = -1;
        }
        else
        {
            param_1->masterEntityId = v31;
            Pedestrian_GetFromId(v31)->targetVehicleHandle = v30->vehicle_id;
        }
        if (v29 == 1)
        {
            param_1->scriptAiMode = ROAD_MODE_5B;
            param_1->is_occupant_transitioning = 1;
        }
        break;
    case 0x5Bu:
        v32 = Pedestrian_GetFromId(param_1->masterEntityId);
        v32->targetVehicleHandle = pOccupyingVehicle->vehicle_id;
        Ped_SetNewTargetTile(
            v32,
            pOccupyingVehicle->physics_state.worldX
            + pOccupyingVehicle->wheelbase_total_length * g_SineTable[pOccupyingVehicle->physics_state.angle],
            pOccupyingVehicle->physics_state.worldY
            + pOccupyingVehicle->wheelbase_total_length * g_SineTable[pOccupyingVehicle->physics_state.angle + 256],
            (pOccupyingVehicle->physics_state.angle + 512) & 0x3FF);
        param_1->scriptAiMode = 92;
        break;
    case 0x5Cu:
        v33 = Pedestrian_GetFromId(param_1->masterEntityId);
        if (!v33->targetTileX)
        {
            v1 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
            Ped_SetNewTargetTile(v33, v1->physics.worldX, v1->physics.worldY, v1->physics.angle);
            param_1->scriptAiMode = ROAD_MODE_64;
            v33->targetVehicleHandle = -1;
        }
        break;
    case 0x64u:
        v34 = Pedestrian_GetFromId(param_1->masterEntityId);
        v1 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
        if (!v34->targetTileX)
        {
            param_1->scriptAiMode = ROAD_MODE_65;
            v34->dwell_frame_timer = 0;
        }
        else
        {
            v34->targetTileX = v1->physics.worldX;
            v34->targetTileY = v1->physics.worldY;
            v34->sourceX = v1->physics.worldX;
            v34->sourceY = v1->physics.worldY;
            if (Pedestrian_IsSpaceObstructed(v1) == 1)
                param_1->scriptAiMode = ROAD_MODE_66;
        }
        break;
    case 0x65u:
        v35 = Pedestrian_GetFromId(param_1->masterEntityId);
        v1 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
        v36 = v35->dwell_frame_timer + 1;
        v35->dwell_frame_timer = v36;
        if (v36 == 75)
        {
            v1->healthPercent = 100;
            v1->activeState = PED_STATE_WALK_1;
            v1->ai_role = PED_AI_ROLE_WANDERER;
            v1->driverActionMode = ACTION_MODE_NORMAL;
            v1->combatState = COMBAT_STATE_NONE;
            v1->spriteRemap = 25;
            param_1->scriptAiMode = ROAD_MODE_66;
        }
        else
        {
            v35->movementSpeed = 0;
        }
        v37 = param_1->masterEntityId;
        if (v37 < 0
            || param_1->associatedHazardTriggerId < 0
            || param_1->node_connections[param_1->baseConnectionIndex] < 0)
        {
            v39 = -1;
        }
        else
        {
            v38 = Pedestrian_GetFromId(v37);
            if (Pedestrian_IsWithinSimulationRange(v38) == 1)
            {
                v39 = 1;
            }
            else
            {
                v40 = Pedestrian_GetFromId(param_1->associatedHazardTriggerId);
                if (Pedestrian_IsWithinSimulationRange(v40) == 1)
                {
                    v39 = 1;
                }
                else
                {
                    v41 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
                    v39 = Pedestrian_IsWithinSimulationRange(v41) == 1;
                }
            }
        }
        if (!v39)
            param_1->scriptAiMode = ROAD_MODE_6C;
        break;
    case 0x66u:
        v42 = Pedestrian_GetFromId(param_1->masterEntityId);
        Ped_SetNewTargetTile(
            v42,
            pOccupyingVehicle->physics_state.worldX
            + pOccupyingVehicle->chassis_half_length * g_SineTable[pOccupyingVehicle->physics_state.angle],
            pOccupyingVehicle->physics_state.worldY
            + pOccupyingVehicle->chassis_half_length * g_SineTable[pOccupyingVehicle->physics_state.angle + 256],
            pOccupyingVehicle->physics_state.angle);
        param_1->scriptAiMode = ROAD_MODE_67;
        break;
    case 0x67u:
        v43 = Pedestrian_GetFromId(param_1->masterEntityId);
        if (!v43->targetTileX)
        {
            param_1->scriptAiMode = 106;
        }
        else
        {
            v43->targetTileX = pOccupyingVehicle->physics_state.worldX
                + pOccupyingVehicle->wheelbase_total_length
                * g_SineTable[pOccupyingVehicle->physics_state.angle];
            v43->targetTileY = pOccupyingVehicle->physics_state.worldY
                + pOccupyingVehicle->wheelbase_total_length
                * g_SineTable[pOccupyingVehicle->physics_state.angle + 256];
            v43->sourceX = v43->targetTileX;
            v43->sourceY = v43->targetTileY;
        }
        v44 = param_1->masterEntityId;
        if (v44 < 0
            || param_1->associatedHazardTriggerId < 0
            || param_1->node_connections[param_1->baseConnectionIndex] < 0)
        {
            v46 = -1;
        }
        else
        {
            v45 = Pedestrian_GetFromId(v44);
            if (Pedestrian_IsWithinSimulationRange(v45) == 1)
            {
                v46 = 1;
            }
            else
            {
                v47 = Pedestrian_GetFromId(param_1->associatedHazardTriggerId);
                if (Pedestrian_IsWithinSimulationRange(v47) == 1)
                {
                    v46 = 1;
                }
                else
                {
                    v48 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
                    v46 = Pedestrian_IsWithinSimulationRange(v48) == 1;
                }
            }
        }
        if (!v46)
            param_1->scriptAiMode = ROAD_MODE_6C;
        break;
    case 0x6Au:
        v49 = Pedestrian_GetFromId(param_1->masterEntityId);
        v49->targetVehicleHandle = pOccupyingVehicle->vehicle_id;
        Ped_SetNewTargetTile(
            v49,
            pOccupyingVehicle->physics_state.worldX,
            pOccupyingVehicle->physics_state.worldY,
            pOccupyingVehicle->physics_state.angle);
        param_1->scriptAiMode = ROAD_MODE_6B;
        break;
    case 0x6Bu:
        v50 = Pedestrian_GetFromId(param_1->masterEntityId);
        if (v50->targetTileX && Entity_CheckCameraVisibility(v50))
        {
            v50->targetTileX = pOccupyingVehicle->physics_state.worldX;
            v50->targetTileY = pOccupyingVehicle->physics_state.worldY;
            v50->sourceX = pOccupyingVehicle->physics_state.worldX;
            v50->sourceY = pOccupyingVehicle->physics_state.worldY;
        }
        else
        {
            param_1->scriptAiMode = ROAD_MODE_6C;
        }
        break;
    case 0x6Cu:
        v51 = Pedestrian_GetFromId(param_1->node_connections[param_1->baseConnectionIndex]);
        ai_role = v51->ai_role;
        if (ai_role == (PED_AI_ROLE_DEAD) || ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C)
            v51->activeState = PED_STATE_INACTIVE;
        if (v51->ai_role == PED_AI_ROLE_SERVICE_ASSIGNED_0C)
        {
            v51->ai_role = PED_AI_ROLE_DEAD;
            Collision_UnregisterObjectFromGrid(v51, &v51->physics);
        }
        v53 = param_1->masterEntityId;
        if (v53 > -1)
        {
            Ped_DeactivatePoolEntry(v53);
            param_1->masterEntityId = -1;
        }
        param_1->is_occupant_transitioning = 0;
        param_1->previousScriptAiMode = 2;
        param_1->scriptAiMode = 109;
        break;
    case 0x6Du:
        if (Vehicle_SuppressFireStage(param_1->masterVehicleId) == 1)
            param_1->scriptAiMode = param_1->previousScriptAiMode;
        break;
    case 0xC8u:
        if (g_ActiveProcessingSlotId < 0)
        {
            param_1->scriptAiMode = AI_MODE_CRUISE;
            param_1->previousScriptAiMode = 1;
            RoadNetwork_DispatchVehiclePathfinder(param_1);
        }
        break;
    case 0xFEu:
        v54 = param_1->masterEntityId;
        v55 = -1;
        if (v54 >= 0)
        {
            v56 = Pedestrian_GetFromId(v54);
            v55 = Pedestrian_IsWithinSimulationRange(v56) == 1;
        }
        if (!v55)
        {
            v57 = param_1->masterEntityId;
            if (v57 > -1)
            {
                Ped_DeactivatePoolEntry(v57);
                param_1->masterEntityId = -1;
            }
            for (j = 0; g_AmbientGarbagePool[j] != param_1->segment_id; ++j)
                ;
            g_AmbientGarbagePool[j] = g_AmbientGarbagePool[g_AmbientHazardCount - 1];
            --g_AmbientHazardCount;
            if (param_1->segment_id == g_ActiveProcessingSlotId)
                g_ActiveProcessingSlotId = -1;
            RoadSegment_Clear(param_1);
        }
        else
        {
            if (param_1->pOccupyingVehicle->currentDriverEntityHandle == -1)
                param_1->scriptAiMode = ROAD_MODE_66;
        }
        break;
    case 0xFFu:
        v64 = 0;
        break;
    default:
        break;
    }
    v60 = param_1->masterEntityId;
    if (v60 >= 0)
    {
        v61 = Pedestrian_GetFromId(v60);
        if (!v61->healthPercent)
        {
            param_1->masterEntityId = -1;
            v61->persistenceTier = 1;
            v62 = param_1->scriptAiMode;
            if (v62 == 100 || v62 == 101)
                v1->persistenceTier = 1;
            param_1->scriptAiMode = SERVICE_ROUTE_START_RETURN;
            param_1->activeConnectionCount = 10;
            param_1->baseConnectionIndex = 10;
        }
    }
    return v64;
}
