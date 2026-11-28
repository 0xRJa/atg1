#include "campaign_script.h"
#include "campaign.h"
#include "script.h"
#include "hud.h"
#include "campaign_driveby.h"
#include <string.h>

/* gta_uk.exe keyword table 004FED68 appends these at indices 150/151.
   Retail's keyword array and opcode numbering remain unchanged. */
int16_t Campaign_FindScriptCommand(const char* keyword)
{
    if (Campaign_IsLondon())
    {
        if (strcmp(keyword, "RED_ARROWPED") == 0)
            return 150;
        if (strcmp(keyword, "RED_ARROWCAR") == 0)
            return 151;
        if (Campaign_IsLondon61())
        {
            if (strcmp(keyword, "DRIVE_BY") == 0) return 152;
            if (strcmp(keyword, "DRIVE_BY_OFF") == 0) return 153;
            if (strcmp(keyword, "PLAYER_DRIVE_BY") == 0) return 154;
            if (strcmp(keyword, "PLAYER_DRIVE_BY_OFF") == 0) return 155;
        }
    }
    return -1;
}

bool Campaign_ExecuteScriptCommand(uint16_t opcode)
{
    MissionInstruction* instruction;
    int32_t object;
    if (!Campaign_IsLondon() || opcode < 150 || opcode > (Campaign_IsLondon61() ? 155 : 151))
        return false;
    instruction = &g_MissionScriptTable[g_ScriptInstructionPtr];
    if (opcode >= 152)
    {
        /* Gta_61.exe handlers 0045C0E0/0045C120/0045C160/0045C1D0:
           set the flag and branch through param2; no score award. */
        if (opcode >= 154)
            Campaign_SetPlayerDriveBy(opcode == 154);
        else
        {
            object = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[instruction->scriptVarId]].objectType;
            Campaign_SetVehicleDriveBy((int16_t)object, opcode == 152);
        }
        g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(instruction, g_ScriptInstructionPtr);
        return true;
    }
    object = g_ScriptObjectsRegistry[g_ScriptVariableToRegistryMap[instruction->scriptVarId]].objectType;
    if (object > -1)
    {
        if (opcode == 151)
        {
            /* UK 0045BBC0 -> 004AC070: secondary arrow follows the vehicle. */
            g_IsSecondaryArrowActive = 1;
            g_SecondaryArrowContext.targetType = TARGET_TYPE_VEHICLE;
            g_SecondaryArrowContext.associatedPoolId = (int16_t)object;
            g_SecondaryArrowContext.arrowIconStyle = 1;
            g_SecondaryArrowAnimationState = 0;
        }
        else
        {
            /* UK 0045BB30 -> 004AC0B0 intentionally uses the PRIMARY context
               with red style 1 for pedestrians. Preserve that asymmetry. */
            g_IsObjectiveArrowActive = 1;
            g_GlobalTrackingContext.targetType = TARGET_TYPE_PEDESTRIAN;
            g_GlobalTrackingContext.associatedPoolId = (int16_t)object;
            g_GlobalTrackingContext.arrowIconStyle = 1;
            g_ObjectiveArrowAnimationState = 0;
        }
    }
    /* Both handlers still award score and take param2 for an absent target. */
    ScriptCmd_AwardScoreToRootPlayer(instruction);
    g_ScriptInstructionPtr = ScriptEngine_ProcessBranchInstructionParam2(instruction, g_ScriptInstructionPtr);
    return true;
}
