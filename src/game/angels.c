#include "angels.h"
#include "system.h"
#include "vehicle.h"
#include "player.h"
#include "netplayer.h"
#include "hunt.h"
#include "triggers.h"
#include "ped.h"
/* TU-state: include shifts MSVC 4.2 tie-breaks; enables Pursuit_HellsAngels_TickManager */
#include "fx.h" /* TU-state: unused include; shifts MSVC 4.2 tie-breaks for byte-exact codegen */

int g_HellsAngelsPursuitSquadHandles[10];
int g_HellsAngelsPursuitTimers[10];
int16_t g_HellsAngelsPursuitSquadCount;
int g_HellsAngelsPursuitActiveFlag;

//----- (004203A0) --------------------------------------------------------
void Script_InitHellsAngels()
{
    int8_t i; // dl

    for (i = 0; i < 10; ++i)
    {
        g_HellsAngelsPursuitSquadHandles[i] = -1;
        g_HellsAngelsPursuitTimers[i] = -1;
    }

    g_HellsAngelsPursuitSquadCount = 0;
    g_HellsAngelsPursuitActiveFlag = 0;
}

//----- (004203D0) --------------------------------------------------------
void Pursuit_Initialize_HellsAngels(int32_t param_1)
{
    int32_t* slot;
    int8_t v1; // bl

    v1 = 0;
    while (1)
    {
        if (v1 < 0 || v1 >= 10)
            sys_FatalEngineError(ERR_INVALID_HELLS_ANGEL_ACCESS, 188, v1);

        if (g_HellsAngelsPursuitSquadHandles[v1] == -1)
            break;

        if (++v1 >= 10)
        {
            v1 = -1;
            break;
        }
    }
    if (v1 > -1)
    {
        if (v1 < 0 || v1 >= 10)
            sys_FatalEngineError(ERR_INVALID_HELLS_ANGEL_ACCESS, 188, v1);

        slot = &g_HellsAngelsPursuitSquadHandles[v1];
        *slot = param_1;
        ++g_HellsAngelsPursuitSquadCount;
    }
}

//----- (00420450) --------------------------------------------------------
void Pursuit_HellsAngels_TickManager()
{
    int8_t i; // al
    int16_t modelId;
    int32_t removedVehicleId;
    int32_t v1; // esi
    int32_t LastVehiclePoolIndex; // ax
    VehicleEntityMaster* v3; // edi
    VehicleEntityMaster* v4; // eax
    int8_t v5; // bl
    int8_t v6; // cl
    int8_t k; // al
    int32_t v8; // eax
    int32_t v9; // eax
    int8_t m; // bl
    int32_t v11; // ebp
    int16_t currentDriverEntityHandle; // ax
    int8_t j; // [esp+13h] [ebp-1h]

    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(v1))
    {
        v1 = i;
        if (Player_GetLastVehicleInteractionState(i) == VINTERACTION_STATE_DRIVING)
        {
            LastVehiclePoolIndex = Player_GetLastVehiclePoolIndex(v1);
            v3 = Vehicle_GetFromId(LastVehiclePoolIndex);

            modelId = v3->model_id;

            if (modelId == 3 && g_HellsAngelsPursuitActiveFlag == 1)
            {
                for (j = 0; j < g_HellsAngelsPursuitSquadCount; ++j)
                {
                    if (g_HellsAngelsPursuitSquadHandles[j] != -1)
                    {
                        v4 = Vehicle_GetFromId(g_HellsAngelsPursuitSquadHandles[j]);

                        if (v4->damagePercent > 100)
                        {
                            removedVehicleId = v4->vehicle_id;
                            v5 = 0;
                            while (1)
                            {
                                if (v5 < 0 || v5 >= 10)
                                    sys_FatalEngineError(ERR_INVALID_HELLS_ANGEL_ACCESS, 188, v5);

                                if (g_HellsAngelsPursuitSquadHandles[v5] == removedVehicleId)
                                    break;

                                if (++v5 >= 10)
                                {
                                    v5 = -1;
                                    break;
                                }
                            }
                            if (v5 > -1 && g_HellsAngelsPursuitActiveFlag == 1)
                            {
                                if (v5 < 0 || v5 >= 10)
                                    sys_FatalEngineError(ERR_INVALID_HELLS_ANGEL_ACCESS, 188, v5);

                                AI_ReleaseActorTracker(g_HellsAngelsPursuitSquadHandles[v5]);
                                g_HellsAngelsPursuitSquadHandles[v5] = -1;
                            }
                        }
                        else
                        {
                            Vehicle_UpdateAIPathing(v4);
                        }
                    }
                }
            }
            else if (modelId == 3)
            {
                v6 = 1;
                for (k = 0; k < g_HellsAngelsPursuitSquadCount; ++k)
                {
                    if (g_HellsAngelsPursuitSquadHandles[k] == v3->vehicle_id)
                        v6 = 0;
                }
                if (v6)
                    return;
                v8 = g_HellsAngelsPursuitTimers[v1];
                if (v8 == -1)
                {
                    g_HellsAngelsPursuitTimers[v1] = 30;
                }
                else
                {
                    v9 = v8 - 1;
                    g_HellsAngelsPursuitTimers[v1] = v9;
                    if (!v9)
                    {
                        g_HellsAngelsPursuitTimers[v1] = -1;
                        g_HellsAngelsPursuitActiveFlag = 1;
                        for (m = 0; m < g_HellsAngelsPursuitSquadCount; ++m)
                        {
                            v11 = g_HellsAngelsPursuitSquadHandles[m];
                            if (v11 > -1 && v3->vehicle_id != v11)
                            {
                                currentDriverEntityHandle = v3->currentDriverEntityHandle;

                                if (currentDriverEntityHandle <= -1)
                                    Vehicle_AssignAIProfile(v11, Player_GetPedHandle(v1), 6u);
                                else
                                    Vehicle_AssignAIProfile(v11, currentDriverEntityHandle, 6u);
                            }
                        }
                    }
                }
            }
        }
    }
}
