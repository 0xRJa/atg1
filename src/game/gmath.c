#include "gmath.h"
#include <math.h>

float g_HeadingToRadianScale = 0.0061359233;
float g_RadToLUT1024 = 162.97466;

int32_t g_TanTable[256];
int32_t g_SineTable[1280];

int* p_g_TanTable = g_TanTable; // idb

//----- (0041A6A0) --------------------------------------------------------
void Math_InitTrigTables()
{
    int16_t i;
    int v1;
    int16_t j;
    int v3;
    double rad; // Intermediate variable prevents constant-folding

    for (i = 0; i < 1280; ++i)
    {
        v1 = i;
        rad = v1 * 6.283185308;
        g_SineTable[v1] = (int32_t)(sin(rad * 0.0009765625) * 65536.0);
    }
    for (j = 0; j < 256; ++j)
    {
        v3 = j;
        rad = v3 * 6.283185308;
        g_TanTable[v3] = (int32_t)(tan(rad * 0.0009765625) * 65536.0);
    }
}

//----- (0041A720) --------------------------------------------------------
float Math_FixedToFloat(Fix32 fixedPoint)
{
    return (float)fixedPoint * 0.000015258789f;
}
