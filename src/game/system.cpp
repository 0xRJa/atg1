// Standard C/C++ Headers
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#if defined(_MSC_VER) && (_MSC_VER < 1600)
    // Legacy MSVC 4.2 includes
#include <iostream.h>
#include <strstrea.h>
#else
    // Modern C++ includes
#include <iostream>
#include <strstream> // or <sstream>

// MSVC 4.2 put stream types in the global namespace.
// Modern C++ puts them in namespace std, so we bring them into global scope.
using std::ostream;
using std::istream;
using std::strstream;
using std::ostrstream;
using std::endl;
using std::ends;
#endif

// Local Headers
#include "system.h"
#include "globals.h"

// ============================================================================
// Engine External Stubs & Forward Declarations
// MUST appear before any function definitions below use them!
// ============================================================================
#ifdef __cplusplus
extern "C" {
#endif
    void MGL_FatalError_Display(const char* msg);
    char* GetLanguageTextString(const char* token);
#ifdef __cplusplus
}
#endif

char G_CurrentLoadingFilePath[256];
char g_ErrorStringBuffer[256];
int32_t g_ErrorHandlingState;
char g_ErrorReasonBuffer[80];
char g_ErrorStringTemp[72] =
{
  '\0'
};

//----- (00401000) --------------------------------------------------------
void ZeroFileHandlingStates()
{
    g_ErrorHandlingState = 0;
    G_CurrentLoadingFilePath[0] = 0;
}

//----- (00401010) --------------------------------------------------------
void sys_strcpy_to_global_buffer(char* pStr)
{
    strcpy(G_CurrentLoadingFilePath, pStr);
}

//----- (00401050) --------------------------------------------------------
void ErrorHandling_SetStateDisabled()
{
    if (!g_ErrorHandlingState)
        g_ErrorHandlingState = 1;
}

//----- (00401310) --------------------------------------------------------
void Error_GetString(GameErrorCode errorCode, char* outputBuffer, int32_t* param_3, int32_t* param_4, char* Source, ...)
{
    char* LanguageTextString; // eax
    int32_t v6; // eax
    char* v7; // eax
    int32_t i; // eax
    char v9; // cl
    char* v10; // [esp-4h] [ebp-10h]
    int32_t v11; // [esp+24h] [ebp+18h]
    int32_t v12; // [esp+28h] [ebp+1Ch]
    int32_t param_8; // [esp+2Ch] [ebp+20h]
    va_list va; // [esp+30h] [ebp+24h] BYREF

    va_start(va, Source);
    v11 = va_arg(va, int32_t);
    v12 = va_arg(va, int32_t);
    param_8 = va_arg(va, int32_t);
    *param_3 = 0;
    *param_4 = 0;

    if (errorCode > -1000)
    {
        switch (errorCode)
        {
        case ERR_CUSTOM_STRING:
            strcpy(outputBuffer, Source);
            break;
        case ERR_FIRETRUCK_ATTENDING_NON_FIRE:
            sprintf(outputBuffer, "Firetruck attending a non-fire object");
            break;
        case ERR_POWERUP_TYPE_ALREADY_EXISTS:
            sprintf(outputBuffer, "New powerup type %d already exists", Source);
            break;
        case ERR_POWERUP_ON_SLOPE:
            sprintf(outputBuffer, "Powerup placed on slope in line %d", Source);
            break;
        case ERR_POWERUP_ALREADY_EXISTS_AT_COORDS:
            sprintf(outputBuffer, "Powerup already exists at coords in line %d", Source);
            break;
        case ERR_NETWORK_MESSAGE_CHECKSUM:
            strcpy(outputBuffer, "network message checksum error");
            break;
        case ERR_3DFX_LOCK_FAILED:
            strcpy(outputBuffer, "3DFX lock failed");
            break;
        case ERR_CAR_MODEL_INVALID_MAX_SPEED:
            sprintf(outputBuffer, "Car (model %d) has been initialised with invalid max speed. Check CAR.TXT", Source);
            break;
        case ERR_MULTIPLE_PLAYER_SYNC_ERROR:
            sprintf(outputBuffer, "Sync error type %d at cycle %d", Source, g_EngineTickCounter);
            break;
        case ERR_INVALID_CHARACTER_NUMBER:
            sprintf(outputBuffer, "Invalid character number: %d", Source);
            break;
        case ERR_DISPLAY_ERROR:
            sprintf(outputBuffer, "Display Error: %s", Source);
            break;
        case ERR_INVALID_FIRE_REFERENCE:
            sprintf(outputBuffer, "Working on a fire from an invalid car: %d", Source);
            break;
        case ERR_3DFX_CARD_NOT_RESPONDING:
            strcpy(outputBuffer, "3DFX card not responding");
            break;
        case ERR_NULL_POINTER:
            strcpy(outputBuffer, "Null pointer");
            break;
        case ERR_PED_OUT_OF_CAR_NO_DRIVER:
            sprintf(outputBuffer, "Invalid 'ped out of car' - no driver! Line num: %d", Source);
            break;
        case ERR_INVALID_LIST_ACCESS:
            sprintf(outputBuffer, "invalid list access : %d", Source);
            break;
        case ERR_INVALID_CRIME_TYPE:
            sprintf(outputBuffer, "invalid crime type : %d", Source);
            break;
        case ERR_CANNOT_FIND_DEFAULT_DISPLAY_MODE:
            strcpy(outputBuffer, "Cannot find the default display mode");
            break;
        case ERR_CAR_WARP_UNKNOWN_ROTATION:
            sprintf(outputBuffer, "Car has been warped...  unknown rotation", Source);
            break;
        case ERR_INVALID_MISSION_MULTIPLIER:
            sprintf(outputBuffer, "Invalid mission multiplier: %d", Source);
            break;
        case ERR_TOO_MANY_MISSION_COMMANDS:
            sprintf(outputBuffer, "Too many commands defined in mission.ini. Count: %d", Source);
            break;
        case ERR_INVALID_POWERUP_ID:
            sprintf(outputBuffer, "Invalid powerup id: %d", Source);
            break;
        case ERR_INVALID_SPRITE_ROTATION:
            sprintf(outputBuffer, "Invalid rotation in sprite %d", Source);
            break;
        case ERR_TEXT_WRAPPER_STRING_TOO_LONG:
            sprintf(outputBuffer, "String is too long for text wrapper");
            break;
        case ERR_TOO_MANY_MISSION_GOALS:
            sprintf(outputBuffer, "Too many goals defined in mission.ini. Count: %d", Source);
            break;
        case ERR_NO_END_MISSION_COMMAND:
            sprintf(outputBuffer, "No 'end_mission' for mission num: %d", Source);
            break;
        case ERR_NESTED_END_MISSION:
            sprintf(outputBuffer, "Nested 'end_mission' commands. Current miss number: %d", Source);
            break;
        case ERR_NESTED_START_MISSION:
            sprintf(outputBuffer, "Nested 'start_mission' commands. Current miss number: %d", Source);
            break;
        case ERR_INVALID_MISSION_COMMAND_LINE_ACCESS:
            sprintf(outputBuffer, "Accessing a mission command line that doesn't exist: %d", Source);
            break;
        case ERR_INVALID_EXPLOSION_FACE:
            sprintf(outputBuffer, "Invalid face for an explosion: %d", Source);
            break;
        case ERR_INVALID_TRAIN_TYPE:
            sprintf(outputBuffer, "Invalid train type: %d", Source);
            break;
        case ERR_INVALID_TOKEN:
            sprintf(outputBuffer, "Invalid token: %d", Source);
            break;
        case ERR_INVALID_PED_TYPE_IN_CREATE_PED:
            sprintf(outputBuffer, "Invalid ped type in a CREATE_PED: %d", Source);
            break;
        case ERR_UNIVBE_CHECK_INSTALL_FAILED:
            strcpy(outputBuffer, "UniVBE check install function failed");
            break;
        case ERR_UNIVBE_DRV_GENERATION_FAILED:
            strcpy(outputBuffer, "error generating univbe.drv");
            break;
        case ERR_UNIVBE_INSUFFICIENT_REAL_MEMORY:
            strcpy(outputBuffer, "insufficient real memory for UniVBE");
            break;
        case ERR_UNIVBE_INSUFFICIENT_MEMORY:
            strcpy(outputBuffer, "insufficient memory for UniVBE");
            break;
        case ERR_UNIVBE_DRIVER_OLD_VERSION:
            strcpy(outputBuffer, "UniVBE driver old version");
            break;
        case ERR_UNIVBE_DRV_NOT_VALID:
            strcpy(outputBuffer, "univbe.drv not valid");
            break;
        case ERR_UNIVBE_DRV_NOT_FOUND:
            strcpy(outputBuffer, "univbe.drv not found");
            break;
        case ERR_POSSIBLE_KILL_CAR_ON_PREVIOUS_CYCLE:
            sprintf(outputBuffer, "Possible 'kill car' on a previously killed car: %d", Source);
            break;
        case ERR_INVALID_CAR_NUM:
            sprintf(outputBuffer, "Invalid car num: %d", Source);
            break;
        case ERR_INVALID_CAR_NUM_FOR_GET:
            sprintf(outputBuffer, "Invalid car num when trying to get car coords: %d", Source);
            break;
        case ERR_INVALID_CAR_MODEL_NUM:
            sprintf(outputBuffer, "Invalid model num for a car: model %d", Source);
            break;
        case ERR_CANNOT_FIND_SUITABLE_DISPLAY_MODE:
            strcpy(outputBuffer, "Cannot find a suitable display mode");
            break;
        case ERR_INVALID_PED_FOR_POLICE_ANIM:
            sprintf(outputBuffer, "Invalid Ped for switching to policeped: linenum %d", Source);
            break;
        case ERR_TRYING_TO_RETRIEVE_INVALID_DATA:
            sprintf(outputBuffer, "Trying to retrieve data from a goal with wrong type: %d", Source);
            break;
        case ERR_INVALID_GOAL_IN_RETRIEVE_DATA:
            sprintf(
                outputBuffer,
                "Invalid goal in a 'retrieve_data' - goal: %d\nLikely to be a mission.ini problem",
                Source);
            break;
        case ERR_INVALID_GOAL_IN_STORE_DATA:
            sprintf(outputBuffer, "Invalid goal in a 'store_data' - goal: %d\nLikely to be a mission.ini problem", Source);
            break;
        case ERR_TRYING_TO_CREATE_EXISTING_CAR:
            sprintf(outputBuffer, "Trying to create a car that's already been created: %d", Source);
            break;
        case ERR_INVALID_LOCATION_IN_RETRIEVE_DATA:
            sprintf(outputBuffer, "Invalid location in a 'retrieve_data' loc:%d", Source);
            break;
        case ERR_INVALID_LOCATION_IN_STORE_DATA:
            sprintf(outputBuffer, "Invalid location in a 'store_data' loc:%d", Source);
            break;
        case ERR_INVALID_FONT_CHAR_WIDTH:
            sprintf(outputBuffer, "Invalid font char width : %d", Source);
            break;
        case ERR_CANNOT_CLOSE_REGISTRY_KEY:
            sprintf(outputBuffer, "Cannot close registry key");
            break;
        case ERR_PLEASE_RUN_SETTINGS_FIRST_102:
            sprintf(outputBuffer, "Please run 'Settings' first (error: query registry value)");
            break;
        case ERR_PLEASE_RUN_SETTINGS_FIRST_101:
            sprintf(outputBuffer, "Please run 'Settings' first (error: open registry key)");
            break;
        case ERR_INVALID_DOOR_ACCESS:
            sprintf(outputBuffer, "Invalid door access: %d", Source);
            break;
        case ERR_INVALID_SAMPLE_ACCESS:
            sprintf(outputBuffer, "Invalid sample access: %d", Source);
            break;
        case ERR_INVALID_CHASE_ACCESS:
            sprintf(outputBuffer, "Invalid chase access: %d", Source);
            break;
        case ERR_TRYING_TO_FREE_NON_MISSION_CAR:
            sprintf(outputBuffer, "Trying to free up a non-mission car");
            break;
        case ERR_TRYING_TO_GIVE_WEAPON_TO_NON_PED:
            sprintf(outputBuffer, "Trying to give a weapon to a non-ped - line num: %d", Source);
            break;
        case ERR_BAD_AREA:
            sprintf(outputBuffer, "Bad area: %d", Source);
            break;
        case ERR_HAMILTONS_NO_LONGER_EXIST:
            sprintf(outputBuffer, "Hamiltons no longer exist! Line at fault: %d", Source);
            break;
        case ERR_TOO_MANY_POLICE_CARS_ASSIGNED:
            sprintf(
                outputBuffer,
                "too many police cars assigned to chase. suggest: inc MAX_CARS_PER_CHASE perhaps?  : %d",
                Source);
            break;
        case ERR_CHOPPER_ALREADY_CREATED:
            sprintf(outputBuffer, "Chopper already created!");
            break;
        case ERR_UNABLE_TO_CREATE_HELICOPTER_BLADES:
            sprintf(outputBuffer, "Unable to create blades for helicopter");
            break;
        case ERR_ILLEGAL_BRIEFING_MESSAGE_VALUE:
            sprintf(outputBuffer, "Illegal value for a briefing message : %d", Source);
            break;
        case ERR_NO_ROUTINE_IN_DO_POLICE_ANIM:
            sprintf(outputBuffer, "no routine in do_police_anim : %d", Source);
            break;
        case ERR_COLLIDABLE_FLAT_NOT_DISABLED:
            sprintf(outputBuffer, "collidable flat not disabled : %d", Source);
            break;
        case ERR_INVALID_COLLIDABLE_FLAT_USAGE:
            sprintf(outputBuffer, "Invalid usage of collidable flat : %d", Source);
            break;
        case ERR_COLLIDABLE_FLATS_OVERFLOW:
            strcpy(outputBuffer, "Collidable flats overflow");
            break;
        case ERR_INVALID_CAR_NUMBER_F1:
            sprintf(outputBuffer, "Invalid car number: %d", Source);
            break;
        case ERR_INVALID_PROCESS_NUMBER_IN_SET_TRIGGER:
            sprintf(outputBuffer, "Invalid process number in 'set_trigger_started': %d", Source);
            break;
        case ERR_INVALID_TRIGGER_NUMBER_IN_SET_TRIGGER:
            sprintf(outputBuffer, "Invalid trigger number in 'set_trigger_started': %d", Source);
            break;
        case ERR_INVALID_TRIGGER_STEP_REQUEST:
            sprintf(outputBuffer, "Invalid request for a 'trigger started': %d", Source);
            break;
        case ERR_INVALID_TRIGGER_REQUEST:
            sprintf(outputBuffer, "Invalid trigger request: %d", Source);
            break;
        case ERR_LINEAR_VELOCITY_EXCEEDS_LIMIT:
            sprintf(outputBuffer, "Linear velocity exceeds car's top speed. front_speed/lin_vel mismatch");
            break;
        case ERR_INVALID_CAR_REMAP_NUMBER:
            sprintf(outputBuffer, "Invalid car remap number: %d", Source);
            break;
        case ERR_INVALID_SPRITE_NUMBER_IN_CAR:
            sprintf(outputBuffer, "Invalid sprite number in car: %d", Source);
            break;
        case ERR_INVALID_PLAYER_NUMBER:
            sprintf(outputBuffer, "Invalid player number: %d", Source);
            break;
        case ERR_TRYING_TO_CREATE_MISSION_TARGET_ERROR:
            sprintf(outputBuffer, "Trying to create a mission target too close to another. line: %d", Source);
            break;
        case ERR_TRYING_TO_REMAP_NON_EXISTENT_CAR:
            sprintf(outputBuffer, "Trying to remap a car that isn't defined as a car. line: %d", Source);
            break;
        case ERR_TRYING_TO_REMAP_NON_EXISTENT_PED:
            sprintf(outputBuffer, "Trying to remap a ped that isn't defined as a ped. line: %d", Source);
            break;
        case ERR_ARROWCAR_ON_INVALID_TARGET:
            sprintf(outputBuffer, "Trying to do an 'ARROWCAR' on something other than a car. line:%d", Source);
            break;
        case ERR_ARROWPED_ON_INVALID_TARGET:
            sprintf(outputBuffer, "Trying to do an 'ARROWPED' on something other than a ped. line:%d", Source);
            break;
        case ERR_CAR_ON_WRONG_DECL_TYPE:
            sprintf(outputBuffer, "CAR_ON: trying to create a car that isn't defined as a car. line:%d", Source);
            break;
        case ERR_PED_ON_WRONG_DECL_TYPE:
            sprintf(outputBuffer, "PED_ON: trying to create a ped that isn't defined as a futureped. line:%d", Source);
            break;
        case ERR_PED_CREATION_ENEMY_INVALID:
            sprintf(outputBuffer, "Ped Creation: 'enemy ped' is invalid. linenum of create: %d", Source);
            break;
        case ERR_SEND_PED_TO_CAR_WITHOUT_BACK_DOOR:
            strcpy(outputBuffer, "Attempting to send a ped to car with no back door.");
            break;
        case ERR_KICKSTART_NOT_INITIALIZED:
            sprintf(outputBuffer, "Accessing a KICKSTART that hasn't executed: nextkick linenum: %d", Source);
            break;
        case ERR_KICKSTART_INVALID:
            sprintf(outputBuffer, "Accessing a KICKSTART that isn't correct type.line num is %d", Source);
            break;
        case ERR_TOO_MANY_NEXT_KICKS:
            sprintf(outputBuffer, "Too many next_kicks off the one kickstart line. Next_kick is %d", Source);
            break;
        case ERR_TRYING_TO_KILL_INVALID_KICKSTART:
            sprintf(outputBuffer, "Attempt to 'kill' a kickstart that hasn't been executed - 'kill' line num: %d", Source);
            break;
        case ERR_ILLEGAL_MISSION_COMMAND_LINE_NUM:
            sprintf(
                outputBuffer,
                "Illegal line num for a mission command access by a trigger - line num accessed:%d",
                Source);
            break;
        case ERR_MISSION_INI_LINE_NUM_TOO_BIG:
            sprintf(outputBuffer, "Line num too big in mission.ini   number:%d", Source);
            break;
        case ERR_COMMAND_LINE_NUM_DUPLICATE:
            sprintf(outputBuffer, "Command line num %d is defined twice in mission.ini", Source);
            break;
        case ERR_OBJECT_LINE_NUM_DUPLICATE:
            sprintf(outputBuffer, "Object line num %d is defined twice in mission.ini", Source);
            break;
        case ERR_TRYING_TO_CREATE_DRIVER_PED_ERROR:
            sprintf(outputBuffer, "Trying to create a driver ped for a FUTURECAR:  objline: %d", Source);
            break;
        case ERR_TRYING_TO_CREATE_SPECIAL_PED_ERROR:
            sprintf(outputBuffer, "Trying to create a special ped when chase ped has not been created: objline: %d", Source);
            break;
        case ERR_INVALID_BANK_ALARM_ACCESS:
            sprintf(outputBuffer, "Invalid bank alarm access : %d", Source);
            break;
        case ERR_VESA_MODE_NOT_WORKING:
            sprintf(outputBuffer, "VESA mode %d not working", Source);
            break;
        case ERR_NO_SUITABLE_VESA_MODES:
            strcpy(outputBuffer, "no suitable VESA modes available");
            break;
        case ERR_VESA_MODE_ERROR:
            sprintf(outputBuffer, "VESA mode error : %d", Source);
            break;
        case ERR_SETUP_SCREEN_FAILED:
            strcpy(outputBuffer, "setup screen failed");
            break;
        case ERR_VOLUME_OUT_OF_RANGE:
            sprintf(outputBuffer, "volume out of range");
            break;
        case ERR_INVALID_NUM_CHARS_IN_FONT:
            sprintf(outputBuffer, "invalid number of characters in font file '%s'", Source);
            break;
        case ERR_CANNOT_CREATE_640X480_VIDEO_MODE:
            sprintf(outputBuffer, "cannot create a 640x480 video mode");
            break;
        case ERR_MAP_FILE_WRONG_VERSION:
            sprintf(outputBuffer, "map file '%s' is wrong version", Source);
            break;
        case ERR_CANNOT_WRITE_DATA:
            sprintf(outputBuffer, "cannot write data to '%s'", Source);
            break;
        case ERR_CANNOT_READ_DATA:
            sprintf(outputBuffer, "cannot read data from '%s'", Source);
            break;
        case ERR_CANNOT_OPEN_FILE:
            sprintf(outputBuffer, "cannot open '%s'", Source);
            break;
        case ERR_CANNOT_MALLOC:
            sprintf(outputBuffer, "cannot malloc %d bytes", Source);
            break;
        case ERR_INVALID_Z_IN_EXPLOSION:
            sprintf(outputBuffer, "Invalid z in explosion : %d", Source);
            break;
        case ERR_PUBLIC_TRANSPORT_ERROR:
            sprintf(outputBuffer, "Public transport error code %d", Source);
            break;
        case ERR_TRAFFIC_LIGHTS_ERROR:
            sprintf(outputBuffer, "Traffic lights error code %d", Source);
            break;
        case ERR_INVALID_SPRITE_HEIGHT:
            sprintf(outputBuffer, "Invalid height in sprite %d", Source);
            break;
        case ERR_INVALID_SPRITE_WIDTH:
            sprintf(outputBuffer, "Invalid width in sprite %d", Source);
            break;
        case ERR_ILLEGAL_MOTORBIKE_FRAME_NO:
            sprintf(outputBuffer, "Illegal motorbike frame no %d", Source);
            break;
        case ERR_POSSIBLE_LOOP_IN_LIST:
            sprintf(outputBuffer, "Possible Loop in the list (List elements found exceed LOTS_OF_ITEMS_IN_LIST");
            break;
        case ERR_INVALID_CONFIG_NUMBER:
            sprintf(outputBuffer, "invalid config number : %s", Source);
            break;
        case ERR_INVALID_SERIAL_PORT_SPEED:
            sprintf(outputBuffer, "invalid serial port speed : %d", Source);
            break;
        case ERR_MODEM_CONFIGURATION_ITEM_TOO_LONG:
            for (i = 0; i < 64; ++i)
            {
                v6 = Source[i];
                if (v6 == 13)
                    break;
                g_ErrorStringTemp[i] = v6;
            }
            g_ErrorStringTemp[i] = 0;
            sprintf(outputBuffer, "modem configuration item too long : %s", g_ErrorStringTemp);
            break;
        case ERR_MODEM_ERROR:
            sprintf(outputBuffer, "modem error - result code %d", Source);
            break;
        case ERR_INVALID_TAXI_HUNT_ACCESS:
            sprintf(outputBuffer, "Invalid Taxi Hunt access : %d", Source);
            break;
        case ERR_INVALID_MISSION_PROCESSING_STATE:
            sprintf(outputBuffer, "Mission code is trying to process a command with invalid type. Physical line %d", Source);
            break;
        case ERR_REQUEST_MISSION_LINE_FAIL:
            sprintf(outputBuffer, "Request for a mission line(fail) gives a line of -1.Request was %d", Source);
            break;
        case ERR_REQUEST_MISSION_LINE_SUCCESS:
            sprintf(outputBuffer, "Request for a mission line(succ) gives a line of -1.Request was %d", Source);
            break;
        case ERR_REQUEST_OBJECT_LINE_NUMBER:
            sprintf(outputBuffer, "Request for an object line number has produced a line_num of -1\nrequest was %d", Source);
            break;
        case ERR_INVALID_REQUEST_FOR_OBJECT_LINE:
            sprintf(outputBuffer, "Invalid request for object line number, request for line %d", Source);
            break;
        case ERR_MISSING_PARAMETER_FOR_MISSION_LINE:
            sprintf(
                outputBuffer,
                "Missing paramater for line in mission.ini, could be obj or command\n line num:%d",
                Source);
            break;
        case ERR_INVALID_MISSION_COMMAND_STRING:
            sprintf(outputBuffer, "Invalid 'mission command' string in mission.ini :%s", Source);
            break;
        case ERR_INVALID_OBJECT_STRING_IN_MISSION:
            sprintf(outputBuffer, "Invalid object string in mission.ini :%s", Source);
            break;
        case ERR_NO_AVAILABLE_HOSPITAL_RELEASE_LOCATION:
            sprintf(outputBuffer, "No available hospital release location : %d", Source);
            break;
        case ERR_NO_DIRECTION_ARROW_ABOVE_HOSPITAL:
            sprintf(outputBuffer, "No direction arrow above hospital: dir=%d", Source);
            break;
        case ERR_NO_PATH_TO_LOAD_ROUTE:
            sprintf(outputBuffer, "no path to load route into : %d", Source);
            break;
        case ERR_IMPROPER_OBJECT_TYPE_IN_MISSION:
            sprintf(outputBuffer, "Improper object type in mission.ini   line:%d", Source);
            break;
        case ERR_IMPROPER_MISSION_COMMAND:
            sprintf(outputBuffer, "Improper mission command in mission.ini   line:%d", Source);
            break;
        case ERR_INVALID_TRAFFIC_LIGHT_JUNCTION:
            sprintf(outputBuffer, "Invalid TL junction (%d,%d,%d)", param_8, param_8, param_8);
            break;
        case ERR_COLLISION_LIST_ALREADY_IN_USE:
            sprintf(outputBuffer, "Accessing collision list that is already in use : %d", Source);
            break;
        case ERR_VEHICLE_ROUTE_TOO_LONG:
            sprintf(outputBuffer, "Vehicle's route is too long to fit in path[%d] array", Source);
            break;
        case ERR_TOO_MANY_CARS_ASSOCIATED_WITH_ROADBLOCK:
            sprintf(outputBuffer, "too many cars associated with roadblock : %d", Source);
            break;
        case ERR_TOO_MANY_TRAFFIC_LIGHTS:
            strcpy(outputBuffer, "too many traffic lights");
            break;
        case ERR_TOO_MANY_TRAINS:
            strcpy(outputBuffer, "too many trains");
            break;
        case ERR_IMPROPER_NUMBER_IN_GTA_DEMAND:
            sprintf(outputBuffer, "Improper number in a GTA Demand, see Bri: num=%d", Source);
            break;
        case ERR_NO_SLOT_TO_STORE_BARRIER:
            sprintf(outputBuffer, "No slot to store barrier no in. See IanJ");
            break;
        case ERR_INVALID_PARAMETER_VALUE:
            sprintf(outputBuffer, "invalid parameter value : %d", Source);
            break;
        case ERR_PED_WITH_ILLEGAL_TYPE:
            sprintf(outputBuffer, "ped with illegal type: %d", Source);
            break;
        case ERR_CREATE_FAILED_IN_MISSION_INI:
            sprintf(outputBuffer, "Create failed in mission.cpp   ini line: %d", Source);
            break;
        case ERR_NO_DIRECTION_ARROW_ABOVE_POLICE_STATION:
            sprintf(outputBuffer, "No direction arrow above policestation: dir=%d", Source);
            break;
        case ERR_NO_AVAILABLE_ARREST_RELEASE_LOCATION:
            sprintf(outputBuffer, "No available arrest release location : %d", Source);
            break;
        case ERR_INVALID_ESCORT_VEHICLE:
            sprintf(outputBuffer, "Invalid escort vehicle : %d", Source);
            break;
        case ERR_INVALID_HUNT_TARGET:
            sprintf(outputBuffer, "Invalid hunt target : %d", Source);
            break;
        case ERR_INVALID_HELLS_ANGEL_ACCESS:
            sprintf(outputBuffer, "Invalid Hells Angel access : %d", Source);
            break;
        case ERR_INVALID_CONSOLE_INDEX:
            sprintf(outputBuffer, "Not valid console : %d", Source);
            break;
        case ERR_TOO_MANY_TRIGGERS:
            sprintf(outputBuffer, "Too many triggers defined: %d", Source);
            break;
        case ERR_UNABLE_TO_ALLOCATE_TIMER_HANDLE:
            strcpy(outputBuffer, "unable to allocate timer handle");
            break;
        case ERR_INVALID_STAGE_ACCESS:
            sprintf(outputBuffer, "Invalid stage access : %d", Source);
            break;
        case ERR_INVALID_MAP_ACCESS:
            sprintf(outputBuffer, "Invalid map access at (%d,%d,%d)", param_8, param_8, param_8);
            break;
        case ERR_INVALID_TV_VAN_ACCESS:
            sprintf(outputBuffer, "Invalid tv van access : %d", Source);
            break;
        case ERR_INVALID_FIRE_ACCESS:
            sprintf(outputBuffer, "Invalid fire access : %d", Source);
            break;
        case ERR_INVALID_HUNT_ACCESS:
            sprintf(outputBuffer, "Invalid hunt access : %d", Source);
            break;
        case ERR_ILLEGAL_SENTINEL_REQUEST:
            sprintf(outputBuffer, "Illegal request for a sentinel");
            break;
        case ERR_INVALID_GRID_HEIGHT:
            sprintf(outputBuffer, "invalid grid height : %d", Source);
            break;
        case ERR_INVALID_GRID_WIDTH:
            sprintf(outputBuffer, "invalid grid width : %d", Source);
            break;
        case ERR_INVALID_ALARM_WAIT:
            sprintf(outputBuffer, "Invalid alarm : wait = %d", Source);
            break;
        case ERR_MAP_ERRORS:
            sprintf(outputBuffer, "%d map errors\n", Source);
            break;
        case ERR_UNABLE_TO_PLACE_CAR:
            sprintf(outputBuffer, "Unable to place car type %d at (%d,%d,%d)", Source, param_8, param_8, param_8);
            break;
        case ERR_INVALID_TILE:
            sprintf(outputBuffer, "Invalid tile %d at (%d,%d,%d)", Source, param_8, param_8, param_8);
            break;
        case ERR_INVALID_CONFIG_NAME:
            sprintf(outputBuffer, "invalid config name : %s", Source);
            break;
        case ERR_INVALID_CRIME_ACCESS:
            sprintf(outputBuffer, "invalid crime access : %d", Source);
            break;
        case ERR_TEXT_TOO_LONG:
            strncpy(g_ErrorReasonBuffer, Source, 0x1Fu);
            sprintf(outputBuffer, "Text is too long : %s", g_ErrorReasonBuffer);
            break;
        case ERR_RAILWAY_TRACK_INVALID:
            strcpy(outputBuffer, "Railway track invalid");
            break;
        case ERR_ROUTEFINDER_INVALID_TARGET:
            sprintf(outputBuffer, "Routefinder given invalid target coordinates.");
            break;
        case ERR_ROUTEFINDER_INVALID_START:
            sprintf(outputBuffer, "Routefinder given invalid start coordinates.");
            break;
        case ERR_UNCONNECTED_ROAD:
            strcpy(outputBuffer, "Map contains unconnected road with direction");
            break;
        case ERR_MESSAGE_TOO_LONG:
            sprintf(outputBuffer, "Message too long at %d chars", Source);
            break;
        case ERR_GETTING_INVALID_OBJECT:
            sprintf(outputBuffer, "Getting invalid object.. : %d", Source);
            break;
        case ERR_GETTING_PED_UNDER_ZERO:
            sprintf(outputBuffer, "Getting ped < zero..: %d", Source);
            break;
        case ERR_GETTING_CAR_UNDER_ZERO:
            sprintf(outputBuffer, "Getting car < zero..: %d", Source);
            break;
        case ERR_ADDING_TWICE:
            sprintf(outputBuffer, "ADDING TWICE inform Ian %d", Source);
            break;
        case ERR_UART_NOT_RESPONDING_ON_COM:
            sprintf(outputBuffer, "UART not responding on COM%d", Source);
            break;
        case ERR_INVALID_SERIAL_PORT_NUMBER:
            sprintf(outputBuffer, "invalid serial port number : %d", Source);
            break;
        case ERR_NO_LIVE_NODES_FOUND:
            strcpy(outputBuffer, "no live nodes found");
            break;
        case ERR_IPX_RECEIVED_DATA_MAX_SIZE_EXCEEDED:
            sprintf(outputBuffer, "IPX received data max size exceeded, trying %d bytes", Source);
            break;
        case ERR_IPX_OUT_PACKET_MAX_SIZE_EXCEEDED:
            sprintf(outputBuffer, "IPX out packet max size exceeded, trying %d bytes", Source);
            break;
        case ERR_IPX_MAX_SEND_TIME_EXCEEDED:
            strcpy(outputBuffer, "IPX max send time exceeded");
            break;
        case ERR_IPX_LISTEN_FAILURE:
            sprintf(outputBuffer, "IPX listen failure, code : %d", Source);
            break;
        case ERR_IPX_WRONG_SOCKET:
            sprintf(outputBuffer, "IPX wrong socket opened : %d", Source);
            break;
        case ERR_IPX_SOCKET_ALREADY_OPEN:
            sprintf(outputBuffer, "IPX socket %d already open", Source);
            break;
        case ERR_LIST_ERROR:
            sprintf(outputBuffer, "List Error see Ian %d", Source);
            break;
        case ERR_INCORRECT_NUM_PLAYERS_FOR_NETWORK:
            sprintf(outputBuffer, "Incorrect number of players for network game.");
            break;
        case ERR_NO_STATION_FOUND_ON_TRACK:
            strcpy(outputBuffer, "No Station found on Track");
            break;
        case ERR_UNRECOGNIZED_SWITCH_OR_STATION:
            strcpy(outputBuffer, "Unrecognized Switch or Station");
            break;
        case ERR_SWITCH_AND_CROSSING_TOO_CLOSE:
            strcpy(outputBuffer, "Switch and Crossing too close");
            break;
        case ERR_NO_RAIL_JUNCTION_LIGHT:
            strcpy(outputBuffer, "No Rail Junction Rail light found");
            break;
        case ERR_NO_RAIL_FOUND:
            sprintf(outputBuffer, "No Rail Found around (%d,%d,%d)", (int16_t)param_8, (int16_t)param_8, (int16_t)param_8);
            break;
        case ERR_TOO_MANY_LIGHTS_IN_JUNCTION:
            strcpy(outputBuffer, "Too Many Lights in Junction");
            break;
        case ERR_UNRECOGNIZED_JUNCTION:
            strcpy(outputBuffer, "Unrecognized Junction");
            break;
        case ERR_TOO_MANY_TRAFFIC_LIGHTS_USED:
            strcpy(outputBuffer, "Too Many Traffic Lights used");
            break;
        case ERR_DATA_RANGE_ERROR:
            strcpy(outputBuffer, "Data Range Error");
            break;
        case ERR_TRAFFIC_LIGHTS_NOT_INITIALIZED:
            strcpy(outputBuffer, "Traffic Lights not initializd");
            break;
        case ERR_COORD_RANGE_ERROR:
            strcpy(outputBuffer, "Coord Range Error");
            break;
        case ERR_NON_EXISTENT_TRAFFIC_LIGHT_USED:
            strcpy(outputBuffer, "Non Existant Traffic Light used");
            break;
        case ERR_NON_EXISTENT_TOKEN_USED:
            strcpy(outputBuffer, "Non Existant Token used");
            break;
        case ERR_GENERAL_TRAFFIC_LIGHT_ERROR:
            strcpy(outputBuffer, "General Traffic Light Error");
            break;
        case ERR_NO_TRAFFIC_LIGHT_ERROR:
            strcpy(outputBuffer, "No Traffic Light Error");
            break;
        case ERR_IPX_SOCKET_TABLE_FULL:
            strcpy(outputBuffer, "IPX socket table full");
            break;
        case ERR_IPX_MAC_PACKET_SIZE_INVALID:
            sprintf(outputBuffer, "IPX mac packet size invalid : %d", Source);
            break;
        case ERR_IPX_NOT_INSTALLED:
            strcpy(outputBuffer, "IPX not installed");
            break;
        case ERR_NAVIGATION_DATA_INVALID_SIZE:
            sprintf(outputBuffer, "navigational data in %s is invalid size (%d bytes)", G_CurrentLoadingFilePath, Source);
            break;
        case ERR_MISSING_CHARACTER_IN_FILE:
            sprintf(outputBuffer, "missing '%c' in %s", (char)Source, G_CurrentLoadingFilePath);
            break;
        case ERR_UNGETC_FAILURE:
            sprintf(outputBuffer, "ungetc failure in file %s", G_CurrentLoadingFilePath);
            break;
        case ERR_STYLE_NUMBER_NOT_SPECIFIED:
            strcpy(outputBuffer, "style number not specified");
            break;
        case ERR_MAP_NAME_NOT_SPECIFIED:
            strcpy(outputBuffer, "map name not specified");
            break;
        case ERR_EOF_IN_TEXT_STRING:
            sprintf(outputBuffer, "end of file in text string in file %s", G_CurrentLoadingFilePath);
            break;
        case ERR_TEXT_STRING_TOO_LONG:
            sprintf(outputBuffer, "text string too long in file %s", G_CurrentLoadingFilePath);
            break;
        case ERR_INVALID_INTEGER_ENCOUNTERED:
            sprintf(outputBuffer, "invalid integer encountered in file %s", G_CurrentLoadingFilePath);
            break;
        case ERR_MISSION_NOT_AVAILABLE:
            sprintf(outputBuffer, "actual mission %d not available", Source);
            break;
        case ERR_CANNOT_FIND_KEY_IN_FILE:
            sprintf(outputBuffer, "cannot find %s in file %s", Source, G_CurrentLoadingFilePath);
            break;
        case ERR_INVALID_FORMAT_IN_TEXT_FILE:
            sprintf(outputBuffer, "invalid format in text file : %s", G_CurrentLoadingFilePath);
            break;
        case ERR_TEXT_IDENTIFIER_NOT_FOUND:
            sprintf(outputBuffer, "text identifier [%s] not found in language file", Source);
            break;
        case ERR_RUN_SETSOUND:
            sprintf(outputBuffer, "run the Miles Design SETSOUND utility");
            break;
        case ERR_NO_CARS_LEFT_TO_ALLOCATE:
            sprintf(outputBuffer, "no cars left to allocate after %d", Source);
            break;
        case ERR_INCORRECT_VESA_BIOS_VERSION:
            sprintf(outputBuffer, "incorrect Vesa Bios version ( %d.%d ) - v2.0 required", (int16_t)Source, SHIWORD(Source));
            break;
        case ERR_CREATE_PED_FAILED:
            strcpy(outputBuffer, "create ped failed");
            break;
        case ERR_ALARM_TYPE_NOT_FOUND:
            sprintf(outputBuffer, "alarm type %d not found", Source);
            break;
        case ERR_DOOR_OVERFLOW:
            strcpy(outputBuffer, "door overflow");
            break;
        case ERR_CREATE_CAR_FAILED:
            sprintf(outputBuffer, "create car failed on type %d", Source);
            break;
        case ERR_ALARM_LIST_OVERFLOW:
            strcpy(outputBuffer, "alarm list overflow");
            break;
        case ERR_TOO_MANY_FRAMES:
            sprintf(outputBuffer, "too many frames : %d", Source);
            break;
        case ERR_INVALID_ASYNC_CODE:
            sprintf(outputBuffer, "invalid async code : %d", Source);
            break;
        case ERR_INVALID_CASE:
            sprintf(outputBuffer, "invalid case : %d", Source);
            break;
        case ERR_INVALID_BLOCK_FOR_FACE_ACCESS:
            strcpy(outputBuffer, "invalid block for face access");
            break;
        case ERR_OUT_OF_SIDES:
            strcpy(outputBuffer, "out of sides");
            break;
        case ERR_OUT_OF_LIDS:
            strcpy(outputBuffer, "out of lids");
            break;
        case ERR_ASYNC_FACES_OVERFLOW:
            strcpy(outputBuffer, "Async faces overflow");
            break;
        case ERR_MISSION_TEMPLATE_NOT_AVAILABLE:
            sprintf(outputBuffer, "mission template %d not available", Source);
            break;
        case ERR_JOYSTICK_DISCONNECTED:
            sprintf(outputBuffer, "joystick %d disconnected", Source);
            break;
        case ERR_JOYSTICK_CALIBRATION_DATA_MISSING:
            sprintf(outputBuffer, "joystick %d calibration data missing", Source);
            break;
        case ERR_INVALID_DATA_IN_STARTUP_INI:
            strcpy(outputBuffer, "invalid data in startup.ini file");
            break;
        case ERR_NETWORK_MESSAGE_FROM_SAME_NODE:
            strcpy(outputBuffer, "network message received from same console");
            *param_4 = 1;
            break;
        case ERR_NETWORK_TIMED_OUT_RECEIVING:
            strcpy(outputBuffer, "network timed out receiving data");
            *param_4 = 1;
            break;
        case ERR_REPEAT_DATA_RECEIVED:
            sprintf(outputBuffer, "repeat data received from node %d", Source);
            *param_4 = 1;
            break;
        case ERR_TIMED_OUT_TRANSMITTING:
            sprintf(outputBuffer, "timed out transmitting to node %d", Source);
            *param_4 = 1;
            break;
        case ERR_INVALID_CYCLE_RECEIVED:
            sprintf(outputBuffer, "invalid cycle received : %d", Source);
            *param_4 = 1;
            break;
        case ERR_INVALID_XFER_TYPE_RECEIVED:
            sprintf(outputBuffer, "invalid xfer type received : %d", Source);
            *param_4 = 1;
            break;
        case ERR_NETWORK_VERSION_MISMATCH:
            strcpy(outputBuffer, "Network version mismatch");
            *param_4 = 1;
            break;
        case ERR_NETWORK_ACTIVE_NODES_FAILURE:
            strcpy(outputBuffer, "Network active nodes failure");
            *param_4 = 1;
            break;
        case ERR_NETWORK_STARTUP_ABANDONED:
            strcpy(outputBuffer, "Network startup abandoned");
            *param_4 = 1;
            break;
        case ERR_NETWORK_ERROR:
            sprintf(outputBuffer, "Network error : %d", Source);
            *param_4 = 1;
            break;
        case ERR_INVALID_NUMBER_OF_PLAYERS:
            strcpy(outputBuffer, "Invalid number of players");
            break;
        case ERR_MAX_ROADBLOCK_NODES_EXCEEDED:
            strcpy(outputBuffer, "Maximum roadblock nodes exceeded");
            break;
        case ERR_CAR_INVALID_SIZE:
            sprintf(
                outputBuffer,
                "car %d invalid size : %d",
                (((int32_t)Source >> 31) ^ (uint8_t)abs((int32_t)Source)) - (int32_t)Source >> 31),
                ((int32_t)Source / 256);
            break;
        case ERR_MSCDEX_NOT_INSTALLED:
            strcpy(outputBuffer, "MSCDEX not installed");
            break;
        case ERR_TRACK_NOT_PRESENT_ON_CD:
            sprintf(outputBuffer, "Track %d not present on CD", Source);
            break;
        case ERR_CD_DEVICE_IO_ERROR:
            sprintf(outputBuffer, "CD device I/O error %04.4X", Source);
            break;
        case ERR_DRIVE_IS_NOT_A_CD:
            sprintf(outputBuffer, "Drive %c: is not a CD", Source + 65);
            break;
        case ERR_SPRITE_DATA_EXCEEDS_MAX:
            sprintf(outputBuffer, "Sprite data in %s exceed maximum size by %d bytes", G_CurrentLoadingFilePath, Source);
            break;
        case ERR_GROUND_BLOCKS_EXCEEDS_MAX:
            sprintf(outputBuffer, "Ground blocks in %s exceed maximum size by %d bytes", G_CurrentLoadingFilePath, Source);
            break;
        case ERR_REPEATED_FILE_IN_PARAM_LIST:
            sprintf(outputBuffer, "repeated file in parameter list : %s", G_CurrentLoadingFilePath);
            break;
        case ERR_INVALID_STRING_IN_PARAM_LIST:
            strcpy(outputBuffer, "invalid string in parameter list");
            break;
        case ERR_WRITING_ZERO_BYTES_TO_FILE:
            sprintf(outputBuffer, "Writing zero bytes to file : %s", G_CurrentLoadingFilePath);
            break;
        case ERR_MODEM_CONFIGURATION_DATA_MISSING:
            strcpy(outputBuffer, "modem configuration data missing");
            break;
        case ERR_WRITE_FAILURE_ON_FILE:
            sprintf(outputBuffer, "Write failure on file : %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_REPLAY_FILE_INVALID_SIZE:
            sprintf(outputBuffer, "replay file %s has invalid size : %d bytes", G_CurrentLoadingFilePath, Source);
            break;
        case ERR_SPRITE_DELTA_ZERO_LENGTH:
            sprintf(outputBuffer, "sprite %d delta %d has zero length", SHIWORD(Source), (int16_t)Source);
            break;
        case ERR_INVALID_ROTATION_IN_OBJECT_POS:
            sprintf(outputBuffer, "invalid rotation in object pos %d", Source);
            break;
        case ERR_INVALID_COORDINATE_IN_OBJECT_POS:
            sprintf(outputBuffer, "invalid co-ordinate in object pos %d", Source);
            break;
        case ERR_INVALID_SIZE_IN_OBJECT_INFO:
            sprintf(outputBuffer, "invalid size in object info %d", Source);
            break;
        case ERR_INVALID_INFO_SIZE_IN_OBJECT_INFO:
            sprintf(outputBuffer, "invalid into size in object info %d", Source);
            break;
        case ERR_CAR_UNKNOWN_VEHICLE_TYPE:
            sprintf(
                outputBuffer,
                "car %d unknown vehicle type : %d",
                (((int32_t)Source >> 31) ^ (uint8_t)abs((int32_t)Source)) - ((int32_t)Source >> 31),
                (int32_t)Source / 256);
            break;
        case ERR_EMPTY_MAP:
            strcpy(outputBuffer, "empty map");
            break;
        case ERR_GROUND_BLOCK_DATA_INVALID_SIZE:
            sprintf(outputBuffer, "ground block data invalid size : %d", Source);
            break;
        case ERR_INVALID_BLOCK_NUMBER:
            sprintf(outputBuffer, "invalid block number : %d", Source);
            break;
        case ERR_INVALID_Z_COORD_IN_SPRITE:
            sprintf(outputBuffer, "invalid z co-ord in sprite : %d", Source);
            break;
        case ERR_LOOP_POINTER_IN_TREE:
            sprintf(outputBuffer, "loop pointer in tree : key = %d", Source);
            break;
        case ERR_SPRITE_NOT_FULLY_ENCLOSED:
            strcpy(outputBuffer, "sprite not fully enclosed");
            break;
        case ERR_ILLEGAL_ACCESS_OF_NON_SPARE_SPRITE:
            strcpy(outputBuffer, "illegal access of not-spare sprite");
            break;
        case ERR_SPARE_GRAPHIC_REQUEST_EXCEEDS_MAX:
            sprintf(outputBuffer, "spare graphic request exceeds max size by %d bytes", Source);
            break;
        case ERR_SPRITE_SPARE_BUFFER_OVERFLOW:
            strcpy(outputBuffer, "sprite spare buffer overflow");
            break;
        case ERR_SPRITE_TABLE_OVERFLOW:
            strcpy(outputBuffer, "sprite table overflow");
            break;
        case ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE:
            sprintf(outputBuffer, "Memory buffer exceeds max size by %d bytes", Source);
            break;
        case ERR_FILE_TOO_LARGE:
            sprintf(outputBuffer, "File too large: %s exceeds max size by %d bytes", G_CurrentLoadingFilePath, Source);
            break;
        case ERR_READ_FROM_UNOPENED_FILE:
            strcpy(outputBuffer, "attempt to read from not opened file");
            break;
        case ERR_MAP_CHANGE_OVERFLOW:
            sprintf(outputBuffer, "Map change overflow by %d bytes", Source);
            break;
        case ERR_INCORRECT_FILE_VERSION:
            sprintf(
                outputBuffer,
                "Incorrect file version %d in %s - expecting %d",
                (int16_t)Source,
                G_CurrentLoadingFilePath,
                SHIWORD(Source));
            break;
        case ERR_INVALID_SWITCH:
            sprintf(outputBuffer, "Invalid switch : %s", Source);
            break;
        case ERR_MOUSE_NOT_INSTALLED:
            strcpy(outputBuffer, "Mouse not installed");
            break;
        case ERR_INT31_FN_CALL_FAILED:
            sprintf(outputBuffer, "Int 31 fn %xh call failed", Source);
            break;
        case ERR_FSEEK_ERROR:
            sprintf(outputBuffer, "Fseek error in file: %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_FTELL_ERROR:
            sprintf(outputBuffer, "Ftell error in file: %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_ALLOCATE_ZERO_BYTES_E:
            strcpy(outputBuffer, "Attempting to allocate zero bytes of memory");
            break;
        case ERR_ALLOCATE_NON_16_ALIGNED:
            sprintf(outputBuffer, "Attempt to allocate non-16 %d bytes DOS memory", Source);
            break;
        case ERR_ALLOCATE_ZERO_BYTES_C:
            strcpy(outputBuffer, "Attempt to allocate zero bytes DOS memory");
            break;
        case ERR_VESA_SVGA_MODE_NOT_SUPPORTED:
            sprintf(outputBuffer, "VESA SVGA mode %xh not supported", Source);
            break;
        case ERR_REAL_MODE_INTERRUPT_FAILED:
            sprintf(outputBuffer, "Real mode Interrupt %xh call failed", Source);
            break;
        case ERR_VESA_FUNCTION_FAILED:
            sprintf(outputBuffer, "VESA function %xh failed", Source);
            break;
        case ERR_VESA_FUNCTION_NOT_SUPPORTED:
            sprintf(outputBuffer, "VESA function %xh not supported", Source);
            break;
        case ERR_OUT_OF_MEMORY:
            sprintf(outputBuffer, "Out of memory allocating %d bytes", Source);
            break;
        case ERR_DOS_MEMORY_FREEING_FAILURE:
            strcpy(outputBuffer, "DOS memory freeing failure");
            break;
        case ERR_OUT_OF_DOS_MEMORY:
            sprintf(outputBuffer, "Out of DOS memory allocating %d bytes", Source);
            break;
        case ERR_MOUSE_DRIVER_NOT_INSTALLED:
            strcpy(outputBuffer, "Mouse driver not installed");
            break;
        case ERR_UNABLE_TO_CLOSE_FILE:
            sprintf(outputBuffer, "Unable to close file: %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_READ_FAILURE:
            sprintf(outputBuffer, "Read failure in file : %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_UNABLE_TO_OPEN_FILE:
            sprintf(outputBuffer, "Unable to open file : %s", G_CurrentLoadingFilePath);
            *param_3 = 1;
            break;
        case ERR_NONE:
            strcpy(outputBuffer, "Not an error");
            break;
        default:
            goto LABEL_5;
        }
    }
    else if (errorCode >= (ERR_VESA_MODE_FAILURE_RANGE_MIN))
    {
      strcpy(outputBuffer, "VESA mode failure");
    }
    else if (errorCode == ERR_NETWORK_UART_NOT_RESPONDING)
    {
      LanguageTextString = GetLanguageTextString("uartnotresponding");
      sprintf(g_ErrorReasonBuffer, LanguageTextString, Source);
      v10 = GetLanguageTextString("networkoff");
      sprintf(outputBuffer, "%s -\n%s", g_ErrorReasonBuffer, v10);
    }
    else if (errorCode == ERR_NETWORK_IPX_NOT_INSTALLED)
    {
      v10 = GetLanguageTextString("networkoff");
      v7 = GetLanguageTextString("ipxnotinstalled");
      sprintf(outputBuffer, "%s -\n%s", v7, v10);
    }
    else
    {
      LABEL_5:
      strcpy(outputBuffer, "Unknown error");
    }

    va_end(va);
}

//----- (00401190) --------------------------------------------------------
void sys_FormatAndLogError(
    GameErrorCode errorCode,
    int32_t subErrorCode,
    void* Source,
    ...)
{
    int32_t param_3;        // [ebp-0x10]
    int32_t v12;            // [ebp-0x14]
    char errBuffer[80]; // [ebp-0xac]
    int32_t v2;
    char* src = (char*)Source; // Local alias forces cl.exe to load [ebp+0x10] into ECX at 0x64
    int32_t a6 = 0;

    switch (errorCode)
    {
    case ERR_INVALID_TRAFFIC_LIGHT_JUNCTION:
    case ERR_INVALID_MAP_ACCESS:
    case ERR_UNKNOWN_8C:
    case ERR_UNABLE_TO_PLACE_CAR:
    case ERR_INVALID_TILE:
        v2 = a6;
        goto LABEL_5;
    case ERR_NO_RAIL_FOUND:
        v2 = (int16_t)a6;
    LABEL_5:
        Error_GetString(errorCode, errBuffer, &param_3, &v12, src, v2, v2, v2);
        break;
    default:
        Error_GetString(errorCode, errBuffer, &param_3, &v12, src);
        break;
    }

    strstream ss;

    ss << "Error " << -errorCode << '.' << subErrorCode << '\n';
    ss << errBuffer << ends;

    MGL_FatalError_Display(ss.str());
}

//----- (00401070) --------------------------------------------------------
void sys_FatalEngineError(
    GameErrorCode errorCode,
    int32_t subErrorCode,
    ...)
{
    void* contextPointer;
    int32_t param_4;
    va_list va;

    if (!g_ErrorHandlingState || g_ErrorHandlingState == 1)
    {
        strcpy(g_ErrorStringBuffer, G_CurrentLoadingFilePath);
        g_ErrorHandlingState = 2;
        FreeAllResources();
        strcpy(G_CurrentLoadingFilePath, g_ErrorStringBuffer);
    }

    va_start(va, subErrorCode);

    switch (errorCode)
    {
    case ERR_INVALID_TRAFFIC_LIGHT_JUNCTION:
    case ERR_INVALID_MAP_ACCESS:
    case ERR_UNKNOWN_8C:
    case ERR_UNABLE_TO_PLACE_CAR:
    case ERR_INVALID_TILE:
    case ERR_NO_RAIL_FOUND:
        contextPointer = va_arg(va, void*);
        /* The original reads the third integer after contextPointer. */
        va_arg(va, int32_t);
        va_arg(va, int32_t);
        param_4 = va_arg(va, int32_t);
        sys_FormatAndLogError(errorCode, subErrorCode, contextPointer, param_4, param_4, param_4);
        break;
    default:
        contextPointer = va_arg(va, void*);
        sys_FormatAndLogError(errorCode, subErrorCode, contextPointer);
        break;
    }

    va_end(va);

    exit(-1);
}

