#include "garbage.h"
#include "traffic.h"

/* Defined in traffic.c. */
extern int16_t g_GarbageQueueCount;
extern int16_t g_GarbageIndexQueueBuffer[1020];

int16_t g_LastActiveRetiredVehicleId;

//----- (00427590) --------------------------------------------------------
void Garbage_QueueCleanupEvent(int16_t vehicleEntityId, VehicleEntityMaster* param_2)
{
    LevelTrigger* v2; // ecx
    int v3; // ecx

    g_LastActiveRetiredVehicleId = vehicleEntityId;
    v2 = &g_LevelTriggerPool[(int16_t)(vehicleEntityId + 620)];
    v2->linkedSegmentId = -1;
    v2->is_active = 2;
    v2->coord.tile.x = param_2->physics_state.worldX >> 22;
    v2->coord.tile.y = param_2->physics_state.worldY >> 22;
    v2->coord.tile.z = param_2->physics_state.worldZ >> 22;
    v3 = g_GarbageQueueCount++;
    g_GarbageIndexQueueBuffer[v3] = vehicleEntityId + 620;
}

//----- (00427600) --------------------------------------------------------
int16_t Vehicle_TryGarbageCollect(LevelTrigger* param_1)
{
    VehicleEntityMaster* v1; // esi

    v1 = Vehicle_GetFromId(param_1->coord.id - 620);
    if (Vehicle_HasNoAttachedChildren(v1) == 1)
        return -1;
    if (!Vehicle_IsWithinAnyPlayerView(v1))
    {
        Vehicle_Teardown(param_1->coord.id - 620);
        Event_ClearEntityPathHook(param_1->coord.id);
        return -2;
    }
    return -1;
}
