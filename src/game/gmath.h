#ifndef GMATH_H
#define GMATH_H

#include "compat_stdint.h"
#include "globals.h"

extern int32_t g_TanTable[256];
extern int32_t g_SineTable[1280];

extern float g_HeadingToRadianScale;
extern float g_RadToLUT1024;

void Math_InitTrigTables();
float Math_FixedToFloat(Fix32 fixedPoint);

#endif