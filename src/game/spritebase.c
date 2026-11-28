#include "spritebase.h"

uint16_t g_SpriteBaseIndex_Cars;
uint16_t g_SpriteBaseIndex_Buses;
uint16_t g_SpriteBaseIndex_TrafficLights;
uint16_t g_SpriteBaseIndex_Tanks;
uint16_t g_SpriteBaseIndex_Boats;
uint16_t g_SpriteBaseIndex_Boxes;
uint16_t g_SpriteBaseIndex_EX;
uint16_t g_SpriteBaseIndex_WCar;
uint16_t g_SpriteBaseIndex_Doors;
uint16_t g_SpriteBaseIndex_Objects;
uint16_t g_SpriteBaseIndex_Start;
uint16_t g_SpriteBaseIndex_Digits;
uint16_t g_SpriteBaseIndex_Speedos;
uint16_t g_SpriteBaseIndex_TumCar;
uint16_t g_SpriteBaseIndex_WBus;
uint16_t g_SpriteBaseIndex_Bikes;
uint16_t g_SpriteBaseIndex_Trams;
uint16_t g_SpriteBaseIndex_TumTruck;
uint16_t g_SpriteBaseIndex_Arrows;
uint16_t g_SpriteBaseIndex_Cars;
uint16_t g_SpriteBaseIndex_Trains;
uint16_t g_SpriteBaseIndex_Peds;

//----- (0042E980) --------------------------------------------------------
void Sprite_CalculateCategoryOffsets(sprite_numbers_struct* pSpriteNumbers)
{
    g_SpriteBaseIndex_Start = 0;
    g_SpriteBaseIndex_Arrows = pSpriteNumbers->SPR_ARROW;
    g_SpriteBaseIndex_Digits = g_SpriteBaseIndex_Arrows + pSpriteNumbers->SPR_DIGITS;
    g_SpriteBaseIndex_Boats = g_SpriteBaseIndex_Digits + pSpriteNumbers->SPR_BOAT;
    g_SpriteBaseIndex_Boxes = g_SpriteBaseIndex_Boats + pSpriteNumbers->SPR_BOX;
    g_SpriteBaseIndex_Buses = g_SpriteBaseIndex_Boxes + pSpriteNumbers->SPR_BUS;
    g_SpriteBaseIndex_Cars = g_SpriteBaseIndex_Buses + pSpriteNumbers->SPR_CAR;
    g_SpriteBaseIndex_Objects = g_SpriteBaseIndex_Cars + pSpriteNumbers->SPR_OBJECT;
    g_SpriteBaseIndex_Peds = g_SpriteBaseIndex_Objects + pSpriteNumbers->SPR_PED;
    g_SpriteBaseIndex_Speedos = g_SpriteBaseIndex_Peds + pSpriteNumbers->SPR_SPEEDO;
    g_SpriteBaseIndex_Tanks = g_SpriteBaseIndex_Speedos + pSpriteNumbers->SPR_TANK;
    g_SpriteBaseIndex_TrafficLights = g_SpriteBaseIndex_Tanks + pSpriteNumbers->SPR_TRAFFIC_LIGHTS;
    g_SpriteBaseIndex_Trains = g_SpriteBaseIndex_TrafficLights + pSpriteNumbers->SPR_TRAIN;
    g_SpriteBaseIndex_Doors = g_SpriteBaseIndex_Trains + pSpriteNumbers->SPR_TRDOORS;
    g_SpriteBaseIndex_Bikes = g_SpriteBaseIndex_Doors + pSpriteNumbers->SPR_BIKE;
    g_SpriteBaseIndex_Trams = g_SpriteBaseIndex_Bikes + pSpriteNumbers->SPR_TRAM;
    g_SpriteBaseIndex_WBus = g_SpriteBaseIndex_Trams + pSpriteNumbers->SPR_WBUS;
    g_SpriteBaseIndex_WCar = g_SpriteBaseIndex_WBus + pSpriteNumbers->SPR_WCAR;
    g_SpriteBaseIndex_EX = g_SpriteBaseIndex_WCar + pSpriteNumbers->SPR_EX;
    g_SpriteBaseIndex_TumCar = g_SpriteBaseIndex_EX + pSpriteNumbers->SPR_TUMCAR;
    g_SpriteBaseIndex_TumTruck = g_SpriteBaseIndex_TumCar + pSpriteNumbers->SPR_TUMTRUCK;
}
