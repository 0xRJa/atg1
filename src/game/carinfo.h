#ifndef CARINFO_H
#define CARINFO_H

#include "compat_stdint.h"

#pragma pack(push, 1)

typedef enum CAR_VEH_TYPE //: uint8_t
{
    C_BUS = 0x0,
    C_FRONT_OF_JUGGERNAUT = 0x1,
    C_BACK_OF_JUGGERNAUT = 0x2,
    C_MOTORCYCLE = 0x3,
    C_CAR = 0x4,
    C_UNKNOWN_5 = 0x5,
    C_UNKNOWN_6 = 0x6,
    C_UNKNOWN_7 = 0x7,
    C_TRAIN = 0x8,
    C_UNKNOWN_09 = 0x9,
    C_UNKNOWN_0D = 0xD,
    C_UNKNOWN_0E = 0xE,
} CAR_VEH_TYPE;

typedef struct hls_info_struct
{
    uint16_t h;
    uint16_t l;
    uint16_t s;
} hls_info_struct;

typedef struct door_info_struct
{
    int16_t rpx;
    int16_t rpy;
    int16_t object;
    int16_t delta;
} door_info_struct;

typedef struct car_info_struct
{
    int16_t width;
    int16_t height;
    int16_t depth;
    int16_t spr_num;
    int16_t weight;
    int16_t max_speed;
    int16_t min_speed;
    int16_t acceleration;
    int16_t braking;
    int16_t grip;
    int16_t handling;
    struct hls_info_struct remap24[12];
    uint8_t remap8[12];
    uint8_t vtype;
    uint8_t model;
    uint8_t turning;
    uint8_t damagable;
    uint16_t value[4];
    int8_t cx;
    int8_t cy;
    int32_t moment;
    float rbp_mass;
    float g1_thrust;
    float tyre_adhesion_x;
    float tyre_adhesion_y;
    float handbrake_friction;
    float footbrake_friction;
    float front_brake_bias;
    int16_t turn_ratio;
    int16_t drive_wheel_offset;
    int16_t steering_wheel_offset;
    float back_end_slide_value;
    float handbrake_slide_value;
    uint8_t convertible;
    uint8_t engine;
    uint8_t radio;
    uint8_t horn;
    uint8_t sound_function;
    uint8_t fast_change_flag;
    int16_t doors;
    struct door_info_struct door[];
} car_info_struct;

#pragma pack(pop)

extern int32_t g_StyleCarCount;
extern car_info_struct** g_pCarInfoTableTrack;

void Style_ParseCarInfo(car_info_struct* pBuffer, int32_t bufferSize);

#endif