#include "carinfo.h"
#include "system.h"
#include "renderstate.h"
#include "gmath.h"

int g_StyleCarCount;
car_info_struct** g_pCarInfoTableTrack;
car_info_struct* g_CarInfoTable[256];

static __inline int32_t Style_CountCarInfoRecords(const car_info_struct* buffer, int32_t bufferSize)
{
    int32_t count = 0;
    int32_t consumed = 0;
    const car_info_struct* car = buffer;
    while (consumed < bufferSize)
    {
        int32_t recordSize = sizeof(*car) + sizeof(door_info_struct) * car->doors;
        ++count;
        consumed += recordSize;
        car = (const car_info_struct*)((const uint8_t*)car + recordSize);
    }
    return count;
}

//----- (00421EC0) --------------------------------------------------------
void Style_ParseCarInfo(car_info_struct* pBuffer, int32_t bufferSize)
{
    int32_t carCount;
    int32_t tableCount;
    int32_t tableBytes;
    int32_t carIndex;
    car_info_struct* car;

    carCount = Style_CountCarInfoRecords(pBuffer, bufferSize);

    g_StyleCarCount = carCount;
    g_pCarInfoTableTrack = g_CarInfoTable;

    tableBytes = carCount * sizeof(g_CarInfoTable[0]);
    if (tableBytes > 1024)
        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 39, tableBytes - 1024);
    tableCount = g_StyleCarCount;
    car = pBuffer;
    for (carIndex = 0; carIndex < tableCount; car = (car_info_struct*)((uint8_t*)car + sizeof(*car) + sizeof(door_info_struct) * car->doors))
    {
        g_pCarInfoTableTrack[carIndex] = car;
        switch (car->vtype)
        {
        case C_BUS:
        case C_BACK_OF_JUGGERNAUT:
            car->spr_num += g_SpriteBaseIndex_Boxes;
            break;
        case C_FRONT_OF_JUGGERNAUT:
        case C_CAR:
            car->spr_num += g_SpriteBaseIndex_Buses;
            break;
        case C_MOTORCYCLE:
            car->spr_num += g_SpriteBaseIndex_Doors;
            break;
        case C_TRAIN:
            car->spr_num += g_SpriteBaseIndex_TrafficLights;
            break;
        case C_UNKNOWN_09:
            car->spr_num += g_SpriteBaseIndex_Bikes;
            break;
        case C_UNKNOWN_0D:
            car->spr_num += g_SpriteBaseIndex_Digits;
            break;
        case C_UNKNOWN_0E:
            car->spr_num += g_SpriteBaseIndex_Speedos;
            break;
        default:
            sys_FatalEngineError(ERR_CAR_UNKNOWN_VEHICLE_TYPE, 49, carIndex + (car->vtype << 8));
        }
        car->rbp_mass = Math_FixedToFloat(LODWORD(car->rbp_mass));
        car->g1_thrust = Math_FixedToFloat(LODWORD(car->g1_thrust));
        car->tyre_adhesion_x = Math_FixedToFloat(LODWORD(car->tyre_adhesion_x));
        car->tyre_adhesion_y = Math_FixedToFloat(LODWORD(car->tyre_adhesion_y));
        car->handbrake_friction = Math_FixedToFloat(LODWORD(car->handbrake_friction));
        car->footbrake_friction = Math_FixedToFloat(LODWORD(car->footbrake_friction));
        car->front_brake_bias = Math_FixedToFloat(LODWORD(car->front_brake_bias));
        car->back_end_slide_value = Math_FixedToFloat(LODWORD(car->back_end_slide_value));
        car->handbrake_slide_value = Math_FixedToFloat(LODWORD(car->handbrake_slide_value));
        if (car->model == 4)
            car->max_speed = 50;
        ++carIndex;
    }
}