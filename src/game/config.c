#include "config.h"
#include "system.h"
#include "platform/netlobby.h"
#include "scriptparse.h"
#include "pathing.h"
#include "files.h"

/* Defined later in this file. */
void Config_ApplyPhysicsProperty(char* keyString, int32_t rawIntValue, float scaledFloatValue, int32_t unusedFlag);

char aHandbrakeSlide[22] = "handbrake slide value"; // weak
char aBackEndSlideVa[21] = "back end slide value"; // weak
char aSteeringWheelO[22] = "steering wheel offset"; // weak
char aDriveWheelOffs[19] = "drive wheel offset"; // weak
char aTurnRatio[11] = "turn ratio"; // weak
char aFrontBrakeBias[17] = "front brake bias"; // weak
char aFootbrakeFrict[19] = "footbrake friction"; // weak
char aHandbrakeFrict[19] = "handbrake friction"; // weak
char aTyreAdhesionY[16] = "tyre adhesion y"; // weak
char aTyreAdhesionX[16] = "tyre adhesion x"; // weak
char aGear1[7] = "gear 1"; // weak
char aMass[5] = "mass"; // weak
char aMomentOfInerti[18] = "moment of inertia"; // weak
char aCentreOfMassY[17] = "centre of mass y"; // weak
char aCentreOfMassX[17] = "centre of mass x"; // weak
char s_StringCar[4] = "car";
char g_ConfigParseIniScratchpad[80];
char g_IniFileBuffer[4096];

//----- (004891B0) --------------------------------------------------------
void Config_ParseIniFile(const char* psConfigIniFileName)
{
    GameErrorCode error;
    char* p;
    int32_t done;
    char* name;
    char* nameEnd;
    int32_t value;
    int32_t sign;
    char* outPointer;
    int32_t scaledValue;

    outPointer = g_IniFileBuffer;
    sprintf(g_szStringScratchpad, "..\\gtadata\\%s", psConfigIniFileName);
    error = File_LoadToBuffer(g_szStringScratchpad, (void**)&outPointer, 4096);
    if (error == ERR_UNABLE_TO_OPEN_FILE)
        g_IniFileBuffer[0] = 0;
    else if (error)
        sys_FatalEngineError(error, 154, 0);

    p = g_IniFileBuffer;
    done = 0;
    while (1)
    {
        /* find the next '[' */
        if (*p != '[')
        {
            while (*p)
            {
                if (*++p == '[')
                    goto found;
            }
            done = 1;
        }
    found:
        if (done)
            break;

        /* skip whitespace after '[' */
        for (p++; *p; p++)
        {
            if (*p != ' ' && *p != '\n' && *p != '\r' && *p != '\t')
                break;
        }

        /* key runs to ']'; remember its last non-blank character */
        name = p;
        nameEnd = p - 1;
        for (; *p; p++)
        {
            if (*p == ']')
                break;
            if (*p != ' ' && *p != '\n' && *p != '\r' && *p != '\t')
                nameEnd = p;
        }
        if (nameEnd[1] == ']')
        {
            nameEnd[1] = 0;
            strcpy(g_ConfigParseIniScratchpad, name);
            nameEnd[1] = ']';
        }
        else
        {
            strcpy(g_ConfigParseIniScratchpad, name);
        }

        /* skip whitespace after ']' */
        p++;
        value = 0;
        for (; *p; p++)
        {
            if (*p != ' ' && *p != '\n' && *p != '\r' && *p != '\t')
                break;
        }
        if (*p == '-')
        {
            p++;
            sign = -1;
        }
        else
            sign = 1;
        while (*p && *p >= '0' && *p <= '9')
        {
            value = value * 10 + *p - '0';
            p++;
        }
        scaledValue = value * sign;
        Config_ApplyPhysicsProperty(g_ConfigParseIniScratchpad, scaledValue, (float)scaledValue * (1.0f / 65536.0f), 1);
    }
}

//----- (00489370) --------------------------------------------------------
void Config_ApplyPhysicsProperty(char* keyString, int32_t rawIntValue, float scaledFloatValue, int32_t unusedFlag)
{
    char* p;
    char* name;
    char* nameEnd;
    int32_t value;
    int32_t sign;
    int16_t carInfoIndex;
    car_info_struct* car;

    if (!strncmp(keyString, s_StringCar, 3))
    {
        /* "car<model> <field name>]" */
        p = keyString + 3;
        value = 0;
        while (*p && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t'))
            p++;
        if (*p == '-')
        {
            p++;
            sign = -1;
        }
        else
            sign = 1;
        while (*p && *p >= '0' && *p <= '9')
        {
            value = value * 10 + *p - '0';
            p++;
        }
        carInfoIndex = g_ModelToCarInfoLookup[(int16_t)(sign * value)];
        if (carInfoIndex != -1)
        {
            while (*p && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t'))
                p++;
            name = p;
            nameEnd = p - 1;
            while (*p && *p != ']')
            {
                if (*p != ' ' && *p != '\n' && *p != '\r' && *p != '\t')
                    nameEnd = p;
                p++;
            }
            if (nameEnd[1] == ']')
            {
                nameEnd[1] = 0;
                strcpy(g_ConfigParseIniScratchpad, name);
                nameEnd[1] = ']';
            }
            else
            {
                strcpy(g_ConfigParseIniScratchpad, name);
            }

            car = g_pCarInfoTableTrack[carInfoIndex];
            if (!strcmp(g_ConfigParseIniScratchpad, aCentreOfMassX))
            {
                car->cx = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aCentreOfMassY))
            {
                car->cy = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aMomentOfInerti))
            {
                car->moment = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aMass))
            {
                car->rbp_mass = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aGear1))
            {
                car->g1_thrust = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aTyreAdhesionX))
            {
                car->tyre_adhesion_x = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aTyreAdhesionY))
            {
                car->tyre_adhesion_y = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aHandbrakeFrict))
            {
                car->handbrake_friction = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aFootbrakeFrict))
            {
                car->footbrake_friction = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aFrontBrakeBias))
            {
                car->front_brake_bias = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aTurnRatio))
            {
                car->turn_ratio = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aDriveWheelOffs))
            {
                car->drive_wheel_offset = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aSteeringWheelO))
            {
                car->steering_wheel_offset = rawIntValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aBackEndSlideVa))
            {
                car->back_end_slide_value = scaledFloatValue;
            }
            else if (!strcmp(g_ConfigParseIniScratchpad, aHandbrakeSlide))
            {
                car->handbrake_slide_value = scaledFloatValue;
            }
            else
            {
                sys_FatalEngineError(ERR_INVALID_CONFIG_NAME, 157, g_ConfigParseIniScratchpad);
            }
        }
    }
    else
    {
        sys_FatalEngineError(ERR_INVALID_CONFIG_NAME, 157, keyString);
    }
}
