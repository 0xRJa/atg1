#include "collision.h"
#include "gmath.h"
#include "asmutil.h"
#include "prop.h"
#include "fx.h"
#include "ped.h"
#include "vehicle.h"
#include "system.h"
#include "renderstate.h"
#include "script.h"
#include "traffic.h"
#include "map.h"
#include "scriptobj.h"
#include "road.h"
#include "vehiclehit.h"
#include "player.h"
#include "scriptai.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Collision_TestLineBoxIntersection */
#include <stdlib.h>

entity_pool_slot g_Pool_Peds[620];
int16_t g_SpatialQueryMutexLock;
entity_pool_slot g_Pool_Projectile[48];
entity_pool_slot g_Pool_Static[88];
entity_pool_slot g_Pool_Cameras[5];
entity_pool_slot g_Pool_Unknown;
int16_t g_MacroCellOccupancyGrid[16384];
entity_pool_slot g_Pool_Vehicles[400];
entity_pool_slot g_Pool_Explosions[88];
entity_pool_slot g_Pool_GameObjects[3500];
entity_pool_slot g_Pool_Fires[24];
int16_t g_SectorSkidmarkMasks[16384];
CollisionFootprint3D g_CollisionTestCellEntitiesFootprint; // idb
entity_pool_slot g_Pool_Particles[88];
int16_t g_TileVehicleOccupancyGrid[16384];
entity_pool_slot g_Pool_Beams[25];

SpatialGridLinkNode* g_SpatialQueryResultNode;
entity_pool_slot* g_WorldGridMap[16384];
SpatialGridLinkNode g_CollisionHitBuffer[150];

int16_t g_SpatialQueryFlagsTileX;
int16_t g_SpatialQueryFlagsTileY;
int16_t g_SpatialQueryEntryCounter;

int16_t g_OBB_Corner1_MinAngle = 256;
int16_t g_OBB_Corner2_MinAngle = 768;
int16_t g_OBB_Corner1_MaxAngle = 512;
int16_t g_OBB_Corner2_MaxAngle = 1024;

float g_ScratchCollisionImpulseX;
float g_ScratchCollisionImpulseY;

float g_Collision_ContactX;
float g_Collision_ContactY;

int16_t g_LastRandomResult;

//----- (0040CD90) --------------------------------------------------------
int16_t Math_GetRandomShort()
{
	int16_t result; // ax

	result = Math_AdvanceRandomSeed();
	g_LastRandomResult = result;
	return result;
}

//----- (0040CDB0) --------------------------------------------------------
void Entity_InitializeAllPools()
{
    int16_t i;

    for (i = 0; i < 620; ++i)
    {
        g_Pool_Peds[i].object_type = -1;
        g_Pool_Peds[i].entity_pool_index = -1;
        g_Pool_Peds[i].is_allocated = 0;
        g_Pool_Peds[i].pGameObject.pRaw = 0;
        g_Pool_Peds[i].pPrevEntity = 0;
    }
    for (i = 0; i < 3500; ++i)
    {
        g_Pool_GameObjects[i].object_type = -1;
        g_Pool_GameObjects[i].entity_pool_index = -1;
        g_Pool_GameObjects[i].is_allocated = 0;
        g_Pool_GameObjects[i].pGameObject.pRaw = 0;
        g_Pool_GameObjects[i].pPrevEntity = 0;
    }
    for (i = 0; i < 400; ++i)
    {
        g_Pool_Vehicles[i].object_type = -1;
        g_Pool_Vehicles[i].entity_pool_index = -1;
        g_Pool_Vehicles[i].is_allocated = 0;
        g_Pool_Vehicles[i].pGameObject.pRaw = 0;
        g_Pool_Vehicles[i].pPrevEntity = 0;
    }
    for (i = 0; i < 88; ++i)
    {
        g_Pool_Static[i].object_type = -1;
        g_Pool_Static[i].entity_pool_index = -1;
        g_Pool_Static[i].is_allocated = 0;
        g_Pool_Static[i].pGameObject.pRaw = 0;
        g_Pool_Static[i].pPrevEntity = 0;
    }
    for (i = 0; i < 88; ++i)
    {
        g_Pool_Explosions[i].object_type = -1;
        g_Pool_Explosions[i].entity_pool_index = -1;
        g_Pool_Explosions[i].is_allocated = 0;
        g_Pool_Explosions[i].pGameObject.pRaw = 0;
        g_Pool_Explosions[i].pPrevEntity = 0;
    }
    for (i = 0; i < 88; ++i)
    {
        g_Pool_Particles[i].object_type = -1;
        g_Pool_Particles[i].entity_pool_index = -1;
        g_Pool_Particles[i].is_allocated = 0;
        g_Pool_Particles[i].pGameObject.pRaw = 0;
        g_Pool_Particles[i].pPrevEntity = 0;
    }
    for (i = 0; i < 48; ++i)
    {
        g_Pool_Projectile[i].object_type = -1;
        g_Pool_Projectile[i].entity_pool_index = -1;
        g_Pool_Projectile[i].is_allocated = 0;
        g_Pool_Projectile[i].pGameObject.pRaw = 0;
        g_Pool_Projectile[i].pPrevEntity = 0;
    }
    for (i = 0; i < 24; ++i)
    {
        g_Pool_Fires[i].object_type = -1;
        g_Pool_Fires[i].entity_pool_index = -1;
        g_Pool_Fires[i].is_allocated = 0;
        g_Pool_Fires[i].pGameObject.pRaw = 0;
        g_Pool_Fires[i].pPrevEntity = 0;
    }
    for (i = 0; i < 88; ++i)
    {
        g_Pool_Static[i].object_type = -1;
        g_Pool_Static[i].entity_pool_index = -1;
        g_Pool_Static[i].is_allocated = 0;
        g_Pool_Static[i].pGameObject.pRaw = 0;
        g_Pool_Static[i].pPrevEntity = 0;
    }
    for (i = 0; i < 25; ++i)
    {
        g_Pool_Beams[i].object_type = -1;
        g_Pool_Beams[i].entity_pool_index = -1;
        g_Pool_Beams[i].is_allocated = 0;
        g_Pool_Beams[i].pGameObject.pRaw = 0;
        g_Pool_Beams[i].pPrevEntity = 0;
    }
    for (i = 0; i < 5; ++i)
    {
        g_Pool_Cameras[i].object_type = -1;
        g_Pool_Cameras[i].entity_pool_index = -1;
        g_Pool_Cameras[i].is_allocated = 0;
        g_Pool_Cameras[i].pGameObject.pRaw = 0;
        g_Pool_Cameras[i].pPrevEntity = 0;
    }

    g_Pool_Unknown.entity_pool_index = -1;
    g_Pool_Unknown.object_type = SPATIAL_TYPE_UNASSIGNED;
    g_Pool_Unknown.is_allocated = 0;
    g_Pool_Unknown.pGameObject.pVehicle = 0;
}

//----- (0040D050) --------------------------------------------------------
//__declspec(naked) CollisionFootprint3D* Collision_BuildBoundingMatrix(
//    int centerX, int centerY, int centerZ,
//    int16_t halfWidth, int16_t halfLength, int16_t angle, int16_t filterFlags,
//    CollisionFootprint3D* pBox)
//{
//    __asm {
//        mov     al, byte ptr[esp + 0x18]
//        sub     esp, 8
//        test    al, al
//        nop
//        push    ebx
//        push    esi
//        push    edi
//        push    ebp
//        jz      short loc_40D101
//
//        movsx   edi, word ptr[esp + 0x30]
//        mov     ecx, dword ptr[g_SineTable + edi * 4]
//        mov     esi, dword ptr[g_SineTable + 0x400 + edi * 4]
//        movsx   eax, word ptr[esp + 0x2C]
//        imul    ecx, eax
//        mov     edx, [esp + 0x1C]
//        add     edi, 0x100
//        add     edx, ecx
//        and edi, 0x3FF
//        imul    esi, eax
//        mov     ebx, dword ptr[g_SineTable + 0x400 + edi * 4]
//        lea     eax, [edi * 4]
//        movsx   ebp, word ptr[esp + 0x28]
//        mov     edi, dword ptr[g_SineTable + eax]
//        mov[esp + 0x14], edx
//        mov     edx, [esp + 0x20]
//        mov     eax, [esp + 0x1C]
//        add     edx, esi
//        sub     eax, ecx
//        imul    ebx, ebp
//        imul    edi, ebp
//        mov     ecx, [esp + 0x20]
//        mov     ebp, [esp + 0x14]
//        sub     ecx, esi
//        add     ebp, edi
//        mov     esi, [esp + 0x38]
//        mov[esi], ebp
//        lea     ebp, [ebx + edx]
//        sub     edx, ebx
//        mov[esi + 0x14], ebp
//        mov     ebp, [esp + 0x14]
//        mov[esi + 0x18], edx
//        sub     ebp, edi
//        lea     edx, [ecx + ebx]
//        sub     ecx, ebx
//        mov[esi + 0x4], ebp
//        lea     ebp, [edi + eax]
//        mov[esi + 0x1C], edx
//        sub     eax, edi
//        mov[esi + 0x8], ebp
//        mov[esi + 0x20], ecx
//        mov[esi + 0x0C], eax
//        jmp     short loc_40D123
//
//        loc_40D101 :
//        movsx   eax, word ptr[esp + 0x30]
//            cmp     eax, 0x100
//            jg      short loc_40D1B0
//            jz      short loc_40D213
//            test    eax, eax
//            jz      short loc_40D1CB
//
//            loc_40D11F :
//        mov     esi, [esp + 0x38]
//
//            loc_40D123 :
//            mov     edi, [esp + 0x24]
//            mov     eax, [esi + 0x14]
//            mov     ecx, [esi]
//            lea     ebx, [edi - 0x200000]
//            push    ebx
//            push    eax
//            push    ecx
//            call    Map_GetTerrainHeightAt
//            add     esp, 0x0C
//            dec     eax
//            mov     ecx, [esi + 0x18]
//            mov     edx, [esi + 0x4]
//            push    ebx
//            mov[esi + 0x28], eax
//            push    ecx
//            push    edx
//            call    Map_GetTerrainHeightAt
//            add     esp, 0x0C
//            dec     eax
//            mov     ecx, [esi + 0x1C]
//            mov     edx, [esi + 0x8]
//            push    ebx
//            mov[esi + 0x2C], eax
//            push    ecx
//            push    edx
//            call    Map_GetTerrainHeightAt
//            add     esp, 0x0C
//            dec     eax
//            mov     ecx, [esi + 0x20]
//            mov     edx, [esi + 0x0C]
//            push    ebx
//            mov[esi + 0x30], eax
//            push    ecx
//            push    edx
//            call    Map_GetTerrainHeightAt
//            mov     cx, [esp + 0x3C]
//            dec     eax
//            mov     dx, [esp + 0x40]
//            add     esp, 0x0C
//            mov[esi + 0x3C], cx
//            mov[esi + 0x34], eax
//            mov[esi + 0x3E], dx
//            mov     eax, [esp + 0x1C]
//            mov     ecx, [esp + 0x20]
//            mov[esi + 0x40], edi
//            pop     ebp
//            mov[esi + 0x10], eax
//            mov     eax, esi
//            mov[esi + 0x24], ecx
//            mov[esi + 0x38], edi
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 8
//            ret
//
//            loc_40D1B0 :
//        cmp     eax, 0x200
//            jz      short loc_40D25B
//            cmp     eax, 0x300
//            jz      short loc_40D2A1
//            jmp     short loc_40D11F
//
//            loc_40D1CB :
//        mov     ebp, [esp + 0x1C]
//            mov     esi, [esp + 0x38]
//            movsx   ebx, word ptr[esp + 0x28]
//            movsx   edi, word ptr[esp + 0x2C]
//            shl     ebx, 0x10
//            mov     eax, [esp + 0x20]
//            shl     edi, 0x10
//            add     ebp, ebx
//            add     eax, edi
//            mov     ecx, [esp + 0x1C]
//            sub     ecx, ebx
//            mov[esi], ebp
//            mov[esi + 0x14], eax
//            mov[esi + 0x4], ecx
//            mov[esi + 0x18], eax
//            mov[esi + 0x8], ebp
//            mov     eax, [esp + 0x20]
//            mov[esi + 0x0C], ecx
//            sub     eax, edi
//            mov[esi + 0x1C], eax
//            mov[esi + 0x20], eax
//            jmp     short loc_40D123
//
//            loc_40D213 :
//        mov     eax, [esp + 0x1C]
//            mov     esi, [esp + 0x38]
//            movsx   edi, word ptr[esp + 0x2C]
//            movsx   ecx, word ptr[esp + 0x28]
//            shl     edi, 0x10
//            mov     ebx, [esp + 0x20]
//            shl     ecx, 0x10
//            add     eax, edi
//            sub     ebx, ecx
//            mov[esi], eax
//            mov[esi + 0x14], ebx
//            mov[esi + 0x4], eax
//            mov     eax, [esp + 0x20]
//            mov[esi + 0x1C], ebx
//            add     eax, ecx
//            mov     ecx, [esp + 0x1C]
//            sub     ecx, edi
//            mov[esi + 0x18], eax
//            mov[esi + 0x8], ecx
//            mov[esi + 0x0C], ecx
//            mov[esi + 0x20], eax
//            jmp     short loc_40D123
//
//            loc_40D25B :
//        mov     eax, [esp + 0x1C]
//            mov     esi, [esp + 0x38]
//            movsx   ecx, word ptr[esp + 0x28]
//            movsx   edi, word ptr[esp + 0x2C]
//            shl     ecx, 0x10
//            mov     ebx, [esp + 0x20]
//            shl     edi, 0x10
//            sub     eax, ecx
//            sub     ebx, edi
//            add     ecx, [esp + 0x1C]
//            mov[esi], eax
//            mov[esi + 0x14], ebx
//            mov[esi + 0x4], ecx
//            mov[esi + 0x18], ebx
//            mov[esi + 0x8], eax
//            mov[esi + 0x0C], ecx
//            mov     eax, [esp + 0x20]
//            add     eax, edi
//            mov[esi + 0x1C], eax
//            mov[esi + 0x20], eax
//            jmp     short loc_40D123
//
//            loc_40D2A1 :
//        mov     eax, [esp + 0x1C]
//            mov     esi, [esp + 0x38]
//            movsx   ecx, word ptr[esp + 0x2C]
//            movsx   ebx, word ptr[esp + 0x28]
//            shl     ecx, 0x10
//            mov     edi, [esp + 0x20]
//            shl     ebx, 0x10
//            sub     eax, ecx
//            add     edi, ebx
//            mov[esi], eax
//            add     ecx, [esp + 0x1C]
//            mov[esi + 0x14], edi
//            mov[esi + 0x4], eax
//            mov[esi + 0x8], ecx
//            mov     eax, [esp + 0x20]
//            mov[esi + 0x1C], edi
//            sub     eax, ebx
//            mov[esi + 0x0C], ecx
//            mov[esi + 0x18], eax
//            mov[esi + 0x20], eax
//            jmp     short loc_40D123
//    }
//}
//
// Inline helpers: the retail register/schedule choices in BuildBoundingMatrix and
// TestLineBoxIntersection only come out with these helper boundaries. Fixed_Sin/Cos
// sit ahead of BuildBoundingMatrix; Fixed_Midpoint follows it (MSVC 4.2 TU state).
static __inline int32_t Fixed_Sin(int32_t a)
{
    return g_SineTable[a];
}

static __inline int32_t Fixed_Cos(int32_t a)
{
    return g_SineTable[a + 256];
}

CollisionFootprint3D* Collision_BuildBoundingMatrix(
    int32_t centerX,
    int32_t centerY,
    int32_t centerZ,
    int16_t halfWidth,
    int16_t halfLength,
    int16_t angle,
    int16_t filterFlags,
    CollisionFootprint3D* pBox)
{
    int32_t sideY;
    int32_t frontY;
    int32_t a;
    int32_t backY;
    int32_t fwdX;
    int32_t sideX;
    int32_t fwdY;
    int32_t frontX;
    int32_t backX;

    if (angle & 0xFF)
    {
        a = angle;
        fwdX = halfLength * Fixed_Sin(a);
        fwdY = halfLength * Fixed_Cos(a);
        frontX = centerX + fwdX;
        frontY = centerY + fwdY;
        sideX = halfWidth * Fixed_Sin((a + 256) & 0x3FF);
        sideY = halfWidth * Fixed_Cos((a + 256) & 0x3FF);
        backX = centerX - fwdX;
        backY = centerY - fwdY;
        pBox->corner_x[0] = frontX + sideX;
        pBox->corner_y[0] = frontY + sideY;
        pBox->corner_x[1] = frontX - sideX;
        pBox->corner_y[1] = frontY - sideY;
        pBox->corner_x[2] = backX + sideX;
        pBox->corner_y[2] = backY + sideY;
        pBox->corner_y[3] = backY - sideY;
        pBox->corner_x[3] = backX - sideX;
    }
    else
    {
        switch (angle)
        {
        case 0:
            pBox->corner_x[0] = centerX + (halfWidth << 16);
            pBox->corner_y[0] = centerY + (halfLength << 16);
            pBox->corner_x[1] = centerX - (halfWidth << 16);
            pBox->corner_y[1] = pBox->corner_y[0];
            pBox->corner_x[2] = pBox->corner_x[0];
            pBox->corner_y[2] = centerY - (halfLength << 16);
            pBox->corner_x[3] = pBox->corner_x[1];
            pBox->corner_y[3] = pBox->corner_y[2];
            break;
        case 256:
            pBox->corner_x[0] = centerX + (halfLength << 16);
            pBox->corner_y[0] = centerY - (halfWidth << 16);
            pBox->corner_x[1] = pBox->corner_x[0];
            pBox->corner_y[1] = centerY + (halfWidth << 16);
            pBox->corner_x[2] = centerX - (halfLength << 16);
            pBox->corner_y[2] = pBox->corner_y[0];
            pBox->corner_x[3] = pBox->corner_x[2];
            pBox->corner_y[3] = pBox->corner_y[1];
            break;
        case 512:
            pBox->corner_x[0] = centerX - (halfWidth << 16);
            pBox->corner_y[0] = centerY - (halfLength << 16);
            pBox->corner_x[1] = centerX + (halfWidth << 16);
            pBox->corner_y[1] = pBox->corner_y[0];
            pBox->corner_x[2] = pBox->corner_x[0];
            pBox->corner_y[2] = centerY + (halfLength << 16);
            pBox->corner_x[3] = pBox->corner_x[1];
            pBox->corner_y[3] = pBox->corner_y[2];
            break;
        case 768:
            pBox->corner_x[0] = centerX - (halfLength << 16);
            pBox->corner_y[0] = centerY + (halfWidth << 16);
            pBox->corner_x[1] = pBox->corner_x[0];
            pBox->corner_y[1] = centerY - (halfWidth << 16);
            pBox->corner_x[2] = centerX + (halfLength << 16);
            pBox->corner_y[2] = pBox->corner_y[0];
            pBox->corner_x[3] = pBox->corner_x[2];
            pBox->corner_y[3] = pBox->corner_y[1];
            break;
        default:
            break;
        }
    }

    pBox->corner_z[0] = Map_GetTerrainHeightAt(pBox->corner_x[0], pBox->corner_y[0], centerZ - 0x200000) - 1;
    pBox->corner_z[1] = Map_GetTerrainHeightAt(pBox->corner_x[1], pBox->corner_y[1], centerZ - 0x200000) - 1;
    pBox->corner_z[2] = Map_GetTerrainHeightAt(pBox->corner_x[2], pBox->corner_y[2], centerZ - 0x200000) - 1;
    pBox->corner_z[3] = Map_GetTerrainHeightAt(pBox->corner_x[3], pBox->corner_y[3], centerZ - 0x200000) - 1;

    pBox->rotation_angle = angle;
    pBox->entity_type_flags = filterFlags;
    pBox->bounding_altitude = centerZ;

    pBox->corner_x[4] = centerX;
    pBox->corner_y[4] = centerY;
    pBox->corner_z[4] = centerZ;

    return pBox;
}

/* First used by SpatialGrid_QueryProximityArea; defining it after
   Collision_BuildBoundingMatrix brings that function much closer to retail (TU state). */
static __inline int32_t Fixed_Midpoint(int32_t a, int32_t b)
{
    return a + ((b - a) >> 1);
}

//----- (0040D2F0) --------------------------------------------------------
int16_t Vehicle_CheckSurfaceHazardCollision(int32_t tireWorldX, int32_t tireWorldY, int32_t tireWorldZ)
{
    /* Declaration order here and in the inner block picks MSVC 4.2's register tie-breaks. */
    int16_t found;
    SpatialGridLinkNode* pNode;
    int32_t gridIndex;
    int16_t tileX;
    int16_t tileY;

    found = 0;

    tileY = (int16_t)(tireWorldY >> 23);
    tileX = (int16_t)(tireWorldX >> 23);
    gridIndex = ((int32_t)tileY << 7) + tileX;

#ifdef ATG_FIXES
    /* Retail reads the 128x128 grid before the bounds test below, so off-map tire
       positions (negative or >= 0x40000000) index outside g_MacroCellOccupancyGrid. */
    if ((uint32_t)tileX < 128u && (uint32_t)tileY < 128u && g_MacroCellOccupancyGrid[gridIndex])
#else
    if (g_MacroCellOccupancyGrid[gridIndex])
#endif
    {
        if (tireWorldX >= 0 && tireWorldX < 0x40000000 && tireWorldY >= 0 && tireWorldY < 0x40000000)
        {
            g_SpatialQueryFlagsTileX = tileX;
            g_SpatialQueryFlagsTileY = tileY;

            pNode = g_WorldGridMap[gridIndex];
            if (pNode)
            {
                do
                {
                    if (pNode->entityType == SPATIAL_TYPE_OBJECT)
                    {
                        GlobalObjectEntry* pObj = pNode->pEntityStruct.pGlobalObj;
                        int16_t propId = pObj->objectTypeId;

                        if (propId == 15 || propId == 63 || propId == 64)
                        {
                            int16_t absZ;
                            int16_t absY;
                            int16_t absX;
                            int32_t dx;

                            dx = (pObj->physics.worldX - tireWorldX) >> 16;
                            absZ = abs((pObj->physics.worldZ - tireWorldZ) >> 16);
                            absX = abs(dx);
                            absY = abs((pObj->physics.worldY - tireWorldY) >> 16);
                            if (absX <= absY)
                                absX = absY;

                            if (absX < 8 && absZ < 8)
                                found = 1;
                        }
                    }
                    pNode = pNode->pNextNode;
                } while (pNode && !found);
            }
        }
    }

    return found;
}

//----- (0040D3F0) --------------------------------------------------------
int16_t Collision_IntersectFootprints(CollisionFootprint3D* pFootprintA, CollisionFootprint3D* pFootprintB)
{
    int16_t result;
    int32_t flagsSum;
    int16_t i;
    int16_t j;
    int16_t angle1;
    int16_t angle2;
    int16_t angle3;
    int16_t angle4;

    result = -1;
    /* Retail recomputes the flags sum before each pass; as one expression the shifts would fold away.
       Math_Atan2_FixedPoint's result is used as a short, and the angle wraps with a signed % 1024. */
    // Pass 1: Test if any corner of Footprint B lies inside Footprint A
    flagsSum = (pFootprintA->entity_type_flags + pFootprintB->entity_type_flags) << 16;
    if (pFootprintB->bounding_altitude + 0x200000 > pFootprintA->bounding_altitude &&
        pFootprintB->bounding_altitude + ((-32 - flagsSum) << 16) < pFootprintA->bounding_altitude)
    {
        for (i = 0; i < 5; i++)
        {
            angle1 = (int16_t)(((int16_t)Math_Atan2_FixedPoint(pFootprintB->corner_y[i] - pFootprintA->corner_y[1], pFootprintB->corner_x[i] - pFootprintA->corner_x[1]) - pFootprintA->rotation_angle) % 1024) & 0x3FF;
            angle2 = (int16_t)(((int16_t)Math_Atan2_FixedPoint(pFootprintB->corner_y[i] - pFootprintA->corner_y[2], pFootprintB->corner_x[i] - pFootprintA->corner_x[2]) - pFootprintA->rotation_angle) % 1024) & 0x3FF;
            if (angle1 >= g_OBB_Corner1_MinAngle &&
                g_OBB_Corner1_MaxAngle >= angle1 &&
                g_OBB_Corner2_MinAngle <= angle2 &&
                g_OBB_Corner2_MaxAngle >= angle2)
            {
                result = 1;
                g_Collision_ContactX = (float)(pFootprintB->corner_x[i] >> 16);
                g_Collision_ContactY = (float)(pFootprintB->corner_y[i] >> 16);
                break;
            }
        }
    }
    // Pass 2: Test if any corner of Footprint A lies inside Footprint B
    if (result == -1)
    {
        flagsSum = (pFootprintA->entity_type_flags + pFootprintB->entity_type_flags) << 16;
        if (pFootprintA->bounding_altitude + 0x200000 > pFootprintB->bounding_altitude &&
            pFootprintA->bounding_altitude + ((-32 - flagsSum) << 16) < pFootprintB->bounding_altitude)
        {
            for (j = 0; j < 5; j++)
            {
                angle3 = (int16_t)(((int16_t)Math_Atan2_FixedPoint(pFootprintA->corner_y[j] - pFootprintB->corner_y[1], pFootprintA->corner_x[j] - pFootprintB->corner_x[1]) - pFootprintB->rotation_angle) % 1024) & 0x3FF;
                angle4 = (int16_t)(((int16_t)Math_Atan2_FixedPoint(pFootprintA->corner_y[j] - pFootprintB->corner_y[2], pFootprintA->corner_x[j] - pFootprintB->corner_x[2]) - pFootprintB->rotation_angle) % 1024) & 0x3FF;
                if (angle3 >= g_OBB_Corner1_MinAngle &&
                    g_OBB_Corner1_MaxAngle >= angle3 &&
                    g_OBB_Corner2_MinAngle <= angle4 &&
                    g_OBB_Corner2_MaxAngle >= angle4)
                {
                    result = 1;
                    g_Collision_ContactX = (float)(pFootprintA->corner_x[j] >> 16);
                    g_Collision_ContactY = (float)(pFootprintA->corner_y[j] >> 16);
                    break;
                }
            }
        }
    }

    return result;
}

//----- (0040D660) --------------------------------------------------------
int16_t Collision_TestNarrowPhase(
    int8_t objectType,
    void* pEntity,
    CollisionFootprint3D* pBBox)
{
    int16_t angle_2;
    int16_t chassis_half_width;
    int32_t worldY;
    CollisionFootprint3D* pFootprintB;
    int32_t worldX;
    int16_t result;
    int32_t centerZ;
    int16_t angle;
    int16_t chassis_half_length;

    chassis_half_width = 0;
    chassis_half_length = 0;

    worldX = 0;
    worldY = 0;

    angle_2 = worldX;
    centerZ = worldX;
    angle = worldX;
    result = -1;

    pFootprintB = NULL;

    switch (objectType)
    {
    case SPATIAL_TYPE_PED:
        chassis_half_width = 2;
        chassis_half_length = chassis_half_width;
        worldX = ((PedEntityStruct*)pEntity)->physics.worldX;
        worldY = ((PedEntityStruct*)pEntity)->physics.worldY;
        centerZ = ((PedEntityStruct*)pEntity)->physics.worldZ;
        angle_2 = 0;
        angle = 16;
        break;

    case SPATIAL_TYPE_OBJECT:
    {
        object_info_struct* pObjectInfo;

        worldX = ((GlobalObjectEntry*)pEntity)->physics.worldX;
        worldY = ((GlobalObjectEntry*)pEntity)->physics.worldY;
        centerZ = ((GlobalObjectEntry*)pEntity)->physics.worldZ;
        pObjectInfo = g_pObjectInfoTableTrack[((GlobalObjectEntry*)pEntity)->objectTypeId];

        if (pObjectInfo->status == NORMAL || pObjectInfo->status == INVISIBLE || pObjectInfo->status == POWERUP)
        {
            chassis_half_width = pObjectInfo->width >> 17;
            chassis_half_length = pObjectInfo->height >> 17;
        }
        else
        {
            chassis_half_width = 6;
            chassis_half_length = chassis_half_width;
        }

        angle_2 = ((GlobalObjectEntry*)pEntity)->physics.angle;
        angle = pObjectInfo->depth >> 16;
        break;
    }

    case SPATIAL_TYPE_VEHICLE:
        chassis_half_width = ((VehicleEntityMaster*)pEntity)->chassis_half_width;
        worldX = ((VehicleEntityMaster*)pEntity)->cached_last_pos_x;
        angle_2 = ((VehicleEntityMaster*)pEntity)->visualHeadingAngle;
        worldY = ((VehicleEntityMaster*)pEntity)->cached_last_pos_y;
        chassis_half_length = ((VehicleEntityMaster*)pEntity)->chassis_half_length;
        centerZ = ((VehicleEntityMaster*)pEntity)->cached_last_pos_z;
        angle = 24;
        pFootprintB = &((VehicleEntityMaster*)pEntity)->collision_snapshot;
        break;

    case SPATIAL_TYPE_TRAIN_BOGIE:
        chassis_half_length = 23;
        chassis_half_width = chassis_half_length;
        worldX = ((PhysicalProjectile*)pEntity)->physics.worldX;
        worldY = ((PhysicalProjectile*)pEntity)->physics.worldY;
        centerZ = ((PhysicalProjectile*)pEntity)->physics.worldZ;
        angle_2 = ((PhysicalProjectile*)pEntity)->physics.angle;
        angle = 24;
        break;

    case SPATIAL_TYPE_TRAIN_CARRIAGE:
        chassis_half_width = 18;
        worldX = ((RenderableEntry*)pEntity)->visual_sprite.worldX;
        chassis_half_length = 59;
        worldY = ((RenderableEntry*)pEntity)->visual_sprite.worldY;
        angle_2 = ((RenderableEntry*)pEntity)->visual_sprite.angle;
        centerZ = ((RenderableEntry*)pEntity)->visual_sprite.worldZ;
        angle = 24;
        break;
    }

    if (abs((centerZ >> 16) - (pBBox->corner_z[4] >> 16)) < 64 &&
        Collision_CheckCircleVsFootprintBroadphase(worldX, worldY, chassis_half_length * 2, pBBox) == 1)
    {
        if (!pFootprintB || !pFootprintB->corner_x[0])
        {
            pFootprintB = Collision_BuildBoundingMatrix(
                worldX,
                worldY,
                centerZ,
                chassis_half_width,
                chassis_half_length,
                angle_2,
                angle,
                &g_CollisionTestCellEntitiesFootprint);
        }

        result = Collision_IntersectFootprints(pBBox, pFootprintB);
    }

    return result;
}

//----- (0040D880) --------------------------------------------------------
void SpatialGrid_ScanCellEntities(
    int32_t cellWorldX,
    int32_t cellWorldY,
    CollisionFootprint3D* pQueryFootprint,
    int8_t filterMask,
    char selfType,
    int16_t selfId,
    int16_t broadPhaseRadius,
    int32_t selfWorldX,
    int32_t selfWorldY)
{
    entity_pool_slot* i;
    int8_t type;
    PedEntityStruct* pPed;
    GlobalObjectEntry* pProp;
    uint8_t status;
    VehicleEntityMaster* pVehicle;
    PedEntityStruct* pDriver;
    SpatialGridLinkNode* pOldHead;
    int16_t keep;

    if ((g_SpatialQueryFlagsTileX != cellWorldX >> 23 || cellWorldY >> 23 != g_SpatialQueryFlagsTileY)
        && cellWorldX >= 0 && cellWorldX < 0x40000000
        && cellWorldY >= 0 && cellWorldY < 0x40000000)
    {
        g_SpatialQueryFlagsTileX = cellWorldX >> 23;
        g_SpatialQueryFlagsTileY = cellWorldY >> 23;
        for (i = g_WorldGridMap[128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX]; i; i = i->pPrevEntity)
        {
            type = i->object_type;
            if (filterMask != type && filterMask && filterMask != SPATIAL_QUERY_NON_PED_COLLIDABLE
                && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
                continue;

            if (type == SPATIAL_TYPE_PED && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
            {
                pPed = i->pGameObject.pMasterEntity;
                if (selfType == type && pPed->entity_id == selfId)
                    continue;
                if (filterMask == SPATIAL_QUERY_NON_PED_COLLIDABLE)
                    continue;
                if (Collision_TestNarrowPhase(type, pPed, pQueryFootprint) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_OBJECT)
            {
                pProp = i->pGameObject.pGlobalObj;
                status = g_pObjectInfoTableTrack[pProp->objectTypeId]->status;
                if (status == IGNORABLE_CAN_DRIVE_OVER || status == PARTICLE)
                    continue;
                if (pProp->ownerHandle != -1)
                    continue;
                if (selfType == type && pProp->entityId == selfId
                    && (filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES || pProp->objectTypeId != 14))
                    continue;
                if (Collision_TestNarrowPhase(type, pProp, pQueryFootprint) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_VEHICLE && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
            {
                keep = 1;
                pVehicle = i->pGameObject.pVehicle;
                if (pVehicle->driverAIClass == 2)
                {
                    pDriver = Pedestrian_GetFromId(selfId);
                    if (pDriver->targetVehicleHandle == pVehicle->vehicle_id && pDriver->persistenceTier == 2)
                        keep = 0;
                }
                if (!keep)
                    continue;
                // Retail re-reads the slot type after the driver lookup call.
                if (selfType == i->object_type && pVehicle->vehicle_id == selfId)
                    continue;
                if (pVehicle->model_id == 47)
                    continue;
                if (Collision_TestNarrowPhase(i->object_type, i->pGameObject.pRaw, pQueryFootprint) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
                pVehicle->relative_impact_angle = (Math_Atan2_FixedPoint(
                    pQueryFootprint->corner_y[0] - pVehicle->physics_state.worldY,
                    pQueryFootprint->corner_x[0] - pVehicle->physics_state.worldX)
                    - pVehicle->physics_state.angle) & 0x3FF;
            }
            else if (type == SPATIAL_TYPE_TRAIN_CARRIAGE && filterMask)
            {
                if (selfType == type && i->entity_pool_index == selfId)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pQueryFootprint) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_TRAIN_BOGIE && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
            {
                if (selfType == type && i->entity_pool_index == selfId)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pQueryFootprint) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
            }
        }
    }
}
//
//void SpatialGrid_ScanCellEntities(
//    uint32_t cellWorldX,
//    uint32_t cellWorldY,
//    CollisionFootprint3D* pQueryFootprint,
//    EntityPoolObjectType filterMask,
//    char selfType,
//    uint16_t selfId,
//    int16_t broadPhaseRadius,
//    int selfWorldX,
//    int selfWorldY)
//{
//    int i; // esi
//    enum EntityPoolObjectType v10; // al
//    int16_t* v11; // edx
//    struct SpatialGridLinkNode* v12; // edi
//    int v13; // edx
//    int16_t* v14; // edx
//    enum OBJECT_INFO_STATUS status; // cl
//    unsigned int v16; // edi
//    int v17; // ecx
//    int v18; // edi
//    PedEntityStruct* v19; // eax
//    unsigned int v20; // ecx
//    int v21; // edx
//    unsigned int v22; // edx
//    int v23; // ecx
//    int16_t v24; // [esp+12h] [ebp-2h]
//
//    if ((g_SpatialQueryFlagsTileX != (int)cellWorldX >> 23 || (int)cellWorldY >> 23 != g_SpatialQueryFlagsTileY)
//        && cellWorldX < 0x40000000
//        && cellWorldY < 0x40000000)
//    {
//        g_SpatialQueryFlagsTileX = (int)cellWorldX >> 23;
//        g_SpatialQueryFlagsTileY = (int)cellWorldY >> 23;
//        for (i = (int)*(&g_WorldGridMap[128 * ((int)cellWorldY >> 23)] + ((int)cellWorldX >> 23)); i; i = *(int*)(i + 8))
//        {
//            v10 = *(uint8_t*)i;
//            if (filterMask != *(uint8_t*)i
//                && filterMask
//                && filterMask != SPATIAL_QUERY_NON_PED_COLLIDABLE
//                && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
//            {
//                continue;
//            }
//            if (v10 != SPATIAL_TYPE_PED || filterMask == SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
//            {
//                if (v10 == SPATIAL_TYPE_OBJECT)
//                {
//                    v14 = *(int16_t**)(i + 4);
//                    status = g_pObjectInfoTableTrack[(int16_t)v14[5]]->status;
//                    if (status == IGNORABLE_CAN_DRIVE_OVER
//                        || status == PARTICLE
//                        || v14[10] != -1
//                        || selfType == 3 && *v14 == selfId && (filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES || v14[5] != 14)
//                        || Collision_TestNarrowPhase(SPATIAL_TYPE_OBJECT, *(GameEntityDataPointer*)&v14, pQueryFootprint) == -1
//                        || g_SpatialQueryEntryCounter >= 149)
//                    {
//                        continue;
//                    }
//                    v16 = 3 * g_SpatialQueryEntryCounter;
//                    g_CollisionHitBuffer[v16 / 3].pNextNode = g_SpatialQueryResultNode;
//                    v17 = 4 * v16;
//                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[v16 / 3];
//                    g_SpatialQueryResultNode->entityType = *(uint8_t*)i;
//                    *(int16_t*)((char*)&g_CollisionHitBuffer[0].entityId + v17) = *(short*)(i + 1);
//                    *(struct VehicleEntityMaster**)((char*)&g_CollisionHitBuffer[0].pEntityStruct.pVehicle + v17) = *(struct VehicleEntityMaster**)(i + 4);
//                }
//                else
//                {
//                    if (v10 == SPATIAL_TYPE_VEHICLE && filterMask != SPATIAL_QUERY_OBJECTS_AND_CARRIAGES)
//                    {
//                        v24 = 1;
//                        v18 = *(int*)(i + 4);
//                        if (*(short*)(v18 + 4) == 2)
//                        {
//                            v19 = Pedestrian_GetFromId(selfId);
//                            if (v19->targetVehicleHandle == *(short*)v18)
//                                v24 = v19->persistenceTier != 2;
//                        }
//                        if (v24
//                            && (selfType != *(uint8_t*)i || *(short*)v18 != selfId)
//                            && *(short*)(v18 + 34) != 47
//                            && Collision_TestNarrowPhase(
//                                (EntityPoolObjectType) * (uint8_t*)i,
//                                *(GameEntityDataPointer*)(i + 4),
//                                pQueryFootprint) != -1
//                            && g_SpatialQueryEntryCounter < 149)
//                        {
//                            v20 = 3 * g_SpatialQueryEntryCounter;
//                            g_CollisionHitBuffer[v20 / 3].pNextNode = g_SpatialQueryResultNode;
//                            v21 = 4 * v20;
//                            g_SpatialQueryResultNode = &g_CollisionHitBuffer[v20 / 3];
//                            g_SpatialQueryResultNode->entityType = *(uint8_t*)i;
//                            *(struct VehicleEntityMaster**)((char*)&g_CollisionHitBuffer[0].pEntityStruct.pVehicle + v21) = *(struct VehicleEntityMaster**)(i + 4);
//                            *(int16_t*)((char*)&g_CollisionHitBuffer[0].entityId + v21) = *(short*)(i + 1);
//                            ++g_SpatialQueryEntryCounter;
//                            *(short*)(v18 + 245) = (Math_Atan2_FixedPoint(
//                                pQueryFootprint->corner_y[0] - *(int*)(v18 + 576),
//                                pQueryFootprint->corner_x[0] - *(int*)(v18 + 572))
//                                - *(short*)(v18 + 594))
//                                & 0x3FF;
//                        }
//                        continue;
//                    }
//                    if (v10 == SPATIAL_TYPE_TRAIN_CARRIAGE && filterMask)
//                    {
//                        if (selfType == 10 && *(short*)(i + 1) == selfId
//                            || Collision_TestNarrowPhase(SPATIAL_TYPE_TRAIN_CARRIAGE, *(GameEntityDataPointer*)(i + 4), pQueryFootprint) == -1
//                            || g_SpatialQueryEntryCounter >= 149)
//                        {
//                            continue;
//                        }
//                    }
//                    else if (v10 != SPATIAL_TYPE_TRAIN_BOGIE
//                        || filterMask == SPATIAL_QUERY_OBJECTS_AND_CARRIAGES
//                        || selfType == 8 && *(short*)(i + 1) == selfId
//                        || Collision_TestNarrowPhase(
//                            SPATIAL_TYPE_TRAIN_BOGIE,
//                            *(GameEntityDataPointer*)(i + 4),
//                            pQueryFootprint) == -1
//                        || g_SpatialQueryEntryCounter >= 149)
//                    {
//                        continue;
//                    }
//                    v22 = 3 * g_SpatialQueryEntryCounter;
//                    g_CollisionHitBuffer[v22 / 3].pNextNode = g_SpatialQueryResultNode;
//                    v23 = 4 * v22;
//                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[v22 / 3];
//                    g_SpatialQueryResultNode->entityType = *(uint8_t*)i;
//                    *(struct VehicleEntityMaster**)((char*)&g_CollisionHitBuffer[0].pEntityStruct.pVehicle + v23) = *(struct VehicleEntityMaster**)(i + 4);
//                    *(int16_t*)((char*)&g_CollisionHitBuffer[0].entityId + v23) = *(short*)(i + 1);
//                }
//            }
//            else
//            {
//                v11 = *(short**)(i + 4);
//                if (selfType == 1 && *v11 == selfId
//                    || filterMask == SPATIAL_QUERY_NON_PED_COLLIDABLE
//                    || Collision_TestNarrowPhase(SPATIAL_TYPE_PED, *(GameEntityDataPointer*)&v11, pQueryFootprint) == -1
//                    || g_SpatialQueryEntryCounter >= 149)
//                {
//                    continue;
//                }
//                v12 = g_SpatialQueryResultNode;
//                v13 = g_SpatialQueryEntryCounter;
//                g_SpatialQueryResultNode = &g_CollisionHitBuffer[v13];
//                g_CollisionHitBuffer[v13].entityId = *(short*)(i + 1);
//                g_CollisionHitBuffer[v13].pNextNode = v12;
//                g_CollisionHitBuffer[v13].entityType = *(uint8_t*)i;
//                g_CollisionHitBuffer[v13].pEntityStruct.pVehicle = *(struct VehicleEntityMaster**)(i + 4);
//            }
//            ++g_SpatialQueryEntryCounter;
//        }
//    }
//}

//----- (0040DC90) --------------------------------------------------------
SpatialGridLinkNode* SpatialGrid_QueryProximityArea( //100%
    CollisionFootprint3D* pFootprint,
    int8_t searchFilterMask,
    int8_t ignoreObjectType,
    uint16_t ignoreEntityId)
{
    int32_t v4; // edi
    int32_t v5; // ebx
    int16_t v6; // bp

    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    v4 = Fixed_Midpoint(pFootprint->corner_x[3], pFootprint->corner_x[0]);
    v5 = Fixed_Midpoint(pFootprint->corner_y[3], pFootprint->corner_y[0]);
    v6 = abs((v4 - pFootprint->corner_x[0]) >> 16);

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryResultNode = 0;
    g_SpatialQueryMutexLock = 1;
    SpatialGrid_ScanCellEntities(
        v4 - 0x640000,
        v5 - 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4,
        v5 - 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4 + 0x640000,
        v5 - 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4 - 0x640000,
        v5,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(v4, v5, pFootprint, searchFilterMask, ignoreObjectType, ignoreEntityId, v6, v4, v5);
    SpatialGrid_ScanCellEntities(
        v4 + 0x640000,
        v5,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4 - 0x640000,
        v5 + 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4,
        v5 + 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    SpatialGrid_ScanCellEntities(
        v4 + 0x640000,
        v5 + 0x640000,
        pFootprint,
        searchFilterMask,
        ignoreObjectType,
        ignoreEntityId,
        v6,
        v4,
        v5);
    return g_SpatialQueryResultNode;
}

//----- (0040DE60) --------------------------------------------------------
SpatialGridLinkNode* Map_FindInteractiveObjectAtTile(int32_t worldX, int32_t worldY, int32_t unused)
{
    /* Original caller supplies a third cdecl word; this routine does not read it. */
    int32_t tileY;
    int32_t tileX;
    SpatialGridLinkNode* pOldHead;
    int16_t count;
    entity_pool_slot* i;
    int32_t cellX;
    int32_t cellY;

    tileX = worldX >> 23;
    tileY = worldY >> 23;
    cellX = worldX >> 22;
    cellY = worldY >> 22;
    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);
    g_SpatialQueryMutexLock = 1;
    count = 0;
    g_SpatialQueryResultNode = 0;
    if (tileX >= 0 && tileX < 0x40000000 && tileY >= 0 && tileY < 0x40000000)
    {
        g_SpatialQueryFlagsTileX = tileX;
        g_SpatialQueryFlagsTileY = tileY;
        i = g_WorldGridMap[128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX];
        while (i)
        {
            if (i->object_type == SPATIAL_TYPE_OBJECT)
            {
                if (i->pGameObject.pGlobalObj->objectTypeId == 18
                    && i->pGameObject.pGlobalObj->physics.worldX >> 22 == cellX
                    && i->pGameObject.pGlobalObj->physics.worldY >> 22 == cellY
                    && count < 149)
                {
                    pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[count];
                    g_CollisionHitBuffer[count].pNextNode = pOldHead;
                    g_CollisionHitBuffer[count].entityType = i->object_type;
                    g_CollisionHitBuffer[count].entityId = i->entity_pool_index;
                    g_CollisionHitBuffer[count].pEntityStruct = i->pGameObject;
                    ++count;
                }
            }
            i = i->pPrevEntity;
        }
    }
    return count <= 0 ? 0 : g_CollisionHitBuffer;
}

//----- (0040DF80) --------------------------------------------------------
void SpatialGrid_ScanCellEntities_ForVehicle(
    int32_t worldX,
    int32_t worldY,
    VehicleEntityMaster* pQueryFootprint,
    uint8_t classFilter,
    int16_t selfVehicleId,
    int32_t originalX,
    int32_t originalY)
{
    entity_pool_slot* i;
    int8_t type;
    GlobalObjectEntry* pProp;
    uint8_t status;
    VehicleEntityMaster* pVehicle;
    int16_t tileX;
    int16_t tileY;

    if (worldX >= 0 && worldX < 0x40000000 && worldY >= 0 && worldY < 0x40000000)
    {
        tileX = worldX >> 23;
        tileY = worldY >> 23;
        g_SpatialQueryFlagsTileX = tileX;
        i = g_WorldGridMap[128 * tileY + tileX];
        g_SpatialQueryFlagsTileY = tileY;

        for (; i; i = i->pPrevEntity)
        {
            type = i->object_type;
            if (classFilter != (uint8_t)type && classFilter && classFilter != 17 && classFilter != 18)
                continue;

            if (type == SPATIAL_TYPE_PED && classFilter != 18)
            {
                if (classFilter == 17)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, &pQueryFootprint->collision_snapshot) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                {
                    SpatialGridLinkNode* pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                    g_SpatialQueryResultNode->pNextNode = pOldHead;
                }
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_SpatialQueryResultNode->entityId = i->entity_pool_index;
                g_SpatialQueryResultNode->pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_OBJECT)
            {
                pProp = i->pGameObject.pGlobalObj;
                status = g_pObjectInfoTableTrack[pProp->objectTypeId]->status;
                if (status == IGNORABLE_CAN_DRIVE_OVER || status == PARTICLE || pProp->ownerHandle != -1)
                    continue;
                if (pProp->entityId == selfVehicleId && (classFilter != 18 || pProp->objectTypeId != 14))
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, &pQueryFootprint->collision_snapshot) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                {
                    SpatialGridLinkNode* pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                    g_SpatialQueryResultNode->pNextNode = pOldHead;
                }
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_SpatialQueryResultNode->entityId = i->entity_pool_index;
                g_SpatialQueryResultNode->pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_VEHICLE && classFilter != 18)
            {
                pVehicle = i->pGameObject.pVehicle;
                if (pVehicle->vehicle_id == selfVehicleId)
                    continue;
                if (pVehicle->model_id == 47)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, &pQueryFootprint->collision_snapshot) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                {
                    SpatialGridLinkNode* pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                    g_SpatialQueryResultNode->pNextNode = pOldHead;
                }
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_SpatialQueryResultNode->entityId = i->entity_pool_index;
                g_SpatialQueryResultNode->pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
                pVehicle->relative_impact_angle = (Math_Atan2_FixedPoint(
                    pQueryFootprint->physics_state.worldY - pVehicle->physics_state.worldY,
                    pQueryFootprint->physics_state.worldX - pVehicle->physics_state.worldX)
                    - pVehicle->physics_state.angle) & 0x3FF;
            }
            else if (type == SPATIAL_TYPE_TRAIN_CARRIAGE && classFilter)
            {
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, &pQueryFootprint->collision_snapshot) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                {
                    SpatialGridLinkNode* pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                    g_SpatialQueryResultNode->pNextNode = pOldHead;
                }
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_SpatialQueryResultNode->entityId = i->entity_pool_index;
                g_SpatialQueryResultNode->pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_TRAIN_BOGIE && classFilter != 18)
            {
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, &pQueryFootprint->collision_snapshot) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                {
                    SpatialGridLinkNode* pOldHead = g_SpatialQueryResultNode;
                    g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                    g_SpatialQueryResultNode->pNextNode = pOldHead;
                }
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_SpatialQueryResultNode->entityId = i->entity_pool_index;
                g_SpatialQueryResultNode->pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
        }
    }
}

#ifdef ATG_FIXES
static inline int16_t MacroCell_SafeGet(int32_t index, int32_t row, int32_t col)
{
    if ((uint32_t)row >= 128u || (uint32_t)col >= 128u)
        return 0;  // out-of-bounds neighbor cell: treat as unoccupied, nothing can exist off-map
    return g_MacroCellOccupancyGrid[index];
}
#define MACROCELL(idxExpr, row, col) MacroCell_SafeGet((idxExpr), (row), (col))
#else
#define MACROCELL(idxExpr, row, col) g_MacroCellOccupancyGrid[(idxExpr)]
#endif

//----- (0040E260) --------------------------------------------------------
SpatialGridLinkNode* SpatialGrid_QueryProximityArea_ForVehicle(
    VehicleEntityMaster* pVehicle,
    int32_t worldX,
    int32_t worldY,
    uint8_t classFilter,
    int16_t selfVehicleId)
{
    int32_t col;
    int32_t row;

    g_SpatialQueryResultNode = 0;

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    col = worldX >> 23;
    row = worldY >> 23;
    g_SpatialQueryMutexLock = 1;
    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    if (MACROCELL(((row - 1) << 7) + col - 1, row - 1, col - 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX - 0x640000, worldY - 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL(((row - 1) << 7) + col, row - 1, col))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX, worldY - 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL(((row - 1) << 7) + col + 1, row - 1, col + 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX + 0x640000, worldY - 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL((row << 7) + col - 1, row, col - 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX - 0x640000, worldY, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL((row << 7) + col, row, col))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX, worldY, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL((row << 7) + col + 1, row, col + 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX + 0x640000, worldY, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL(((row + 1) << 7) + col - 1, row + 1, col - 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX - 0x640000, worldY + 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL(((row + 1) << 7) + col, row + 1, col))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX, worldY + 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);
    if (MACROCELL(((row + 1) << 7) + col + 1, row + 1, col + 1))
        SpatialGrid_ScanCellEntities_ForVehicle(worldX + 0x640000, worldY + 0x640000, pVehicle, classFilter, selfVehicleId, worldX, worldY);

    return g_SpatialQueryResultNode;
}

//----- (0040E460) --------------------------------------------------------
//void __declspec(naked) SpatialGrid_ScanCellEntities_FromSelfId( //TODO:
//    int cellWorldX,
//    int cellWorldY,
//    CollisionFootprint3D* pBBox,
//    char filterMask,
//    int8_t selfType,
//    int16_t selfId,
//    int16_t broadPhaseRadius,
//    int selfWorldX,
//    int selfWorldY)
//{
//    __asm {
//        sub     esp, 4
//        push    ebx
//        push    esi
//        movsx   eax, word ptr[g_SpatialQueryFlagsTileX]
//        mov     edx, [esp + 14h] // cellWorldY (offset adjusted for sub esp,4 + 2 pushes)
//        push    edi
//        mov     edi, [esp + 14h] // cellWorldX
//        push    ebp
//        mov     esi, edi
//        sar     esi, 17h
//        cmp     eax, esi
//        jnz     loc_40E493
//        movsx   ecx, word ptr[g_SpatialQueryFlagsTileY]
//        mov     eax, edx
//        sar     eax, 17h
//        cmp     eax, ecx
//        jz      loc_40E8EF
//
//        loc_40E493 :
//        test    edi, edi
//            jl      loc_40E8EF
//            cmp     edi, 40000000h
//            jge     loc_40E8EF
//            test    edx, edx
//            jl      loc_40E8EF
//            cmp     edx, 40000000h
//            jge     loc_40E8EF
//            mov     word ptr[g_SpatialQueryFlagsTileX], si
//            sar     edx, 17h
//            movsx   ecx, si
//            movsx   eax, dx
//            shl     eax, 7
//            add     eax, ecx
//            mov     word ptr[g_SpatialQueryFlagsTileY], dx
//            mov     esi, [g_WorldGridMap + eax * 4]
//            test    esi, esi
//            jz      loc_40E8EF
//            mov     ebp, [esp + 20h] // pBBox
//            mov     bl, [esp + 24h]  // filterMask
//
//            loc_40E4EE:
//        mov     al, [esi]
//            cmp     bl, al
//            jz      loc_40E506
//            test    bl, bl
//            jz      loc_40E506
//            cmp     bl, 11h
//            jz      loc_40E506
//            cmp     bl, 12h
//            jnz     loc_40E893
//
//            loc_40E506 :
//        cmp     al, 1
//            jnz     loc_40E602
//            cmp     bl, 12h
//            jz      loc_40E602
//            mov     edx, [esi + 4]
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, al
//            jnz     loc_40E530
//            mov     cx, [esp + 2Ch]  // selfId
//            cmp[edx], cx
//            jz      loc_40E893
//
//            loc_40E530 :
//        cmp     bl, 11h
//            jz      loc_40E893
//            movsx   ecx, word ptr[esp + 30h] // broadPhaseRadius
//            add     ecx, 8
//            mov     edi, [edx + 83h]
//            shl     ecx, 10h
//            add     edi, ecx
//            cmp     edi, [esp + 34h] // selfWorldX
//            jle     loc_40E893
//            mov     edi, [edx + 83h]
//            sub     edi, ecx
//            cmp     edi, [esp + 34h]
//            jge     loc_40E893
//            mov     edi, [edx + 87h]
//            add     edi, ecx
//            cmp     edi, [esp + 38h] // selfWorldY
//            jle     loc_40E893
//            mov     edi, [edx + 87h]
//            sub     edi, ecx
//            mov     ecx, [esp + 38h]
//            cmp     edi, ecx
//            jge     loc_40E893
//            push    ebp
//            push    edx
//            push    eax
//            call    Collision_TestNarrowPhase
//            add     esp, 0Ch
//            cmp     ax, 0FFFFh
//            jz      loc_40E893
//            cmp     word ptr[g_SpatialQueryEntryCounter], 95h
//            jge     loc_40E893
//            movsx   eax, word ptr[g_SpatialQueryEntryCounter]
//            mov     edx, [g_SpatialQueryResultNode]
//            lea     ecx, [eax + eax * 2]
//            lea     eax, [g_CollisionHitBuffer + ecx * 4]
//            lea     edi, [ecx * 4]
//            mov[g_SpatialQueryResultNode], eax
//            mov     cx, [esi + 1]
//            mov     word ptr[g_CollisionHitBuffer + edi + 1], cx
//            pop     ebp
//            mov[g_CollisionHitBuffer + edi + 8], edx
//            mov     dl, [esi]
//            mov[eax], dl
//            mov     eax, [esi + 4]
//            inc     word ptr[g_SpatialQueryEntryCounter]
//            mov     dword ptr[g_CollisionHitBuffer + edi + 4], eax
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_40E602 :
//        cmp     al, 3
//            jnz     loc_40E6D5
//            mov     edx, [esi + 4]
//            mov     edi, [g_pObjectInfoTableTrack]
//            movsx   ecx, word ptr[edx + 0Ah]
//            mov     ecx, [edi + ecx * 4]
//            mov     cl, [ecx + 12h]
//            cmp     cl, 1
//            jz      loc_40E893
//            cmp     cl, 5
//            jz      loc_40E893
//            cmp     word ptr[edx + 14h], -1
//            jnz     loc_40E893
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, al
//            jnz     loc_40E660
//            mov     cx, [esp + 2Ch]  // selfId
//            cmp[edx], cx
//            jnz     loc_40E660
//            cmp     bl, 12h
//            jnz     loc_40E893
//            cmp     word ptr[edx + 0Ah], 0Eh
//            jnz     loc_40E893
//
//            loc_40E660 :
//        push    ebp
//            push    edx
//            push    eax
//            call    Collision_TestNarrowPhase
//            add     esp, 0Ch
//            cmp     ax, 0FFFFh
//            jz      loc_40E893
//            cmp     word ptr[g_SpatialQueryEntryCounter], 95h
//            jge     loc_40E893
//            movsx   eax, word ptr[g_SpatialQueryEntryCounter]
//            mov     ecx, [g_SpatialQueryResultNode]
//            lea     ebx, [eax + eax * 2]
//            lea     eax, [g_CollisionHitBuffer + ebx * 4]
//            mov[g_CollisionHitBuffer + ebx * 4 + 8], ecx
//            lea     edx, [ebx * 4]
//            mov[g_SpatialQueryResultNode], eax
//            mov     cl, [esi]
//            pop     ebp
//            pop     edi
//            mov[eax], cl
//            mov     bx, [esi + 1]
//            mov     word ptr[g_CollisionHitBuffer + edx + 1], bx
//            mov     eax, [esi + 4]
//            pop     esi
//            inc     word ptr[g_SpatialQueryEntryCounter]
//            pop     ebx
//            add     esp, 4
//            mov     dword ptr[g_CollisionHitBuffer + edx + 4], eax
//            retn
//
//            loc_40E6D5 :
//        cmp     al, 6
//            jnz     loc_40E7B9
//            cmp     bl, 12h
//            jz      loc_40E7B9
//            mov     edi, [esi + 4]
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, al
//            jnz     loc_40E6FF
//            mov     cx, [esp + 2Ch]  // selfId
//            cmp[edi], cx
//            jz      loc_40E893
//
//            loc_40E6FF :
//        cmp     word ptr[edi + 22h], 2Fh
//            jnz     loc_40E713
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, 3
//            jnz     loc_40E893
//
//            loc_40E713 :
//        push    ebp
//            push    edi
//            push    eax
//            call    Collision_TestNarrowPhase
//            add     esp, 0Ch
//            cmp     ax, 0FFFFh
//            jz      loc_40E893
//            cmp     word ptr[g_SpatialQueryEntryCounter], 95h
//            jge     loc_40E893
//            movsx   eax, word ptr[g_SpatialQueryEntryCounter]
//            mov     edx, [g_SpatialQueryResultNode]
//            lea     ebx, [eax + eax * 2]
//            mov[g_CollisionHitBuffer + ebx * 4 + 8], edx
//            lea     ecx, [ebx * 4]
//            lea     ebx, [g_CollisionHitBuffer + ebx * 4]
//            mov[g_SpatialQueryResultNode], ebx
//            mov     al, [esi]
//            mov[ebx], al
//            mov     edx, [esi + 4]
//            mov     dword ptr[g_CollisionHitBuffer + ecx + 4], edx
//            mov     bx, [esi + 1]
//            mov     word ptr[g_CollisionHitBuffer + ecx + 1], bx
//            inc     word ptr[g_SpatialQueryEntryCounter]
//            mov     eax, [ebp + 0]
//            mov     esi, [edi + 23Ch]
//            sub     eax, esi
//            push    eax
//            mov     eax, [ebp + 14h]
//            sub     eax, [edi + 240h]
//            push    eax
//            call    Math_Atan2_FixedPoint
//            sub     ax, [edi + 252h]
//            add     esp, 8
//            and ax, 3FFh
//            mov[edi + 0F5h], ax
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_40E7B9 :
//        cmp     al, 0Ah
//            jnz     loc_40E858
//            test    bl, bl
//            jz      loc_40E858
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, al
//            jnz     loc_40E7E0
//            mov     cx, [esp + 2Ch]  // selfId
//            cmp[esi + 1], cx
//            jz      loc_40E893
//
//            loc_40E7E0 :
//        push    ebp
//            mov     ecx, [esi + 4]
//            push    ecx
//            push    eax
//            call    Collision_TestNarrowPhase
//            add     esp, 0Ch
//            cmp     ax, 0FFFFh
//            jz      loc_40E893
//            cmp     word ptr[g_SpatialQueryEntryCounter], 95h
//            jge     loc_40E893
//            movsx   eax, word ptr[g_SpatialQueryEntryCounter]
//            mov     ecx, [g_SpatialQueryResultNode]
//            lea     ebx, [eax + eax * 2]
//            lea     eax, [g_CollisionHitBuffer + ebx * 4]
//            mov[g_CollisionHitBuffer + ebx * 4 + 8], ecx
//            lea     edx, [ebx * 4]
//            mov[g_SpatialQueryResultNode], eax
//            mov     cl, [esi]
//            pop     ebp
//            pop     edi
//            mov[eax], cl
//            mov     ebx, [esi + 4]
//            mov     dword ptr[g_CollisionHitBuffer + edx + 4], ebx
//            mov     ax, [esi + 1]
//            pop     esi
//            mov     word ptr[g_CollisionHitBuffer + edx + 1], ax
//            pop     ebx
//            inc     word ptr[g_SpatialQueryEntryCounter]
//            add     esp, 4
//            retn
//
//            loc_40E858 :
//        cmp     al, 8
//            jnz     loc_40E893
//            cmp     bl, 12h
//            jz      loc_40E893
//            mov     cl, [esp + 28h]  // selfType
//            cmp     cl, al
//            jnz     loc_40E874
//            mov     cx, [esp + 2Ch]  // selfId
//            cmp[esi + 1], cx
//            jz      loc_40E893
//
//            loc_40E874 :
//        push    ebp
//            mov     ecx, [esi + 4]
//            push    ecx
//            push    eax
//            call    Collision_TestNarrowPhase
//            add     esp, 0Ch
//            cmp     ax, 0FFFFh
//            jz      loc_40E893
//            cmp     word ptr[g_SpatialQueryEntryCounter], 95h
//            jl      loc_40E8A6
//
//            loc_40E893 :
//        mov     esi, [esi + 8]
//            test    esi, esi
//            jnz     loc_40E4EE
//            pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//
//            loc_40E8A6 :
//        movsx   eax, word ptr[g_SpatialQueryEntryCounter]
//            mov     ecx, [g_SpatialQueryResultNode]
//            lea     ebx, [eax + eax * 2]
//            lea     eax, [g_CollisionHitBuffer + ebx * 4]
//            mov[g_CollisionHitBuffer + ebx * 4 + 8], ecx
//            lea     edx, [ebx * 4]
//            mov[g_SpatialQueryResultNode], eax
//            mov     cl, [esi]
//            mov[eax], cl
//            mov     ebx, [esi + 4]
//            mov     dword ptr[g_CollisionHitBuffer + edx + 4], ebx
//            mov     ax, [esi + 1]
//            mov     word ptr[g_CollisionHitBuffer + edx + 1], ax
//            inc     word ptr[g_SpatialQueryEntryCounter]
//
//            loc_40E8EF:
//        pop     ebp
//            pop     edi
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//    }
//}
void SpatialGrid_ScanCellEntities_FromSelfId(
    int32_t cellWorldX,
    int32_t cellWorldY,
    CollisionFootprint3D* pBBox,
    char filterMask,
    int8_t selfType,
    int16_t selfId,
    int16_t broadPhaseRadius,
    int32_t selfWorldX,
    int32_t selfWorldY)
{
    SpatialGridLinkNode* pOldHead;
    int8_t type;
    uint8_t status;
    VehicleEntityMaster* pVehicle;
    GlobalObjectEntry* pProp;
    entity_pool_slot* i;
    PedEntityStruct* pPed;
    int32_t reach;

    if ((g_SpatialQueryFlagsTileX != cellWorldX >> 23 || cellWorldY >> 23 != g_SpatialQueryFlagsTileY)
        && cellWorldX >= 0 && cellWorldX < 0x40000000
        && cellWorldY >= 0 && cellWorldY < 0x40000000)
    {
        g_SpatialQueryFlagsTileX = cellWorldX >> 23;
        g_SpatialQueryFlagsTileY = cellWorldY >> 23;
        for (i = g_WorldGridMap[128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX]; i; i = i->pPrevEntity)
        {
            type = i->object_type;
            if (filterMask != type && filterMask && filterMask != 17 && filterMask != 18)
                continue;

            if (type == SPATIAL_TYPE_PED && filterMask != 18)
            {
                pPed = i->pGameObject.pMasterEntity;
                if (selfType == type && pPed->entity_id == selfId)
                    continue;
                if (filterMask == 17)
                    continue;
                reach = (broadPhaseRadius + 8) << 16;
                if (pPed->physics.worldX + reach <= selfWorldX)
                    continue;
                if (pPed->physics.worldX - reach >= selfWorldX)
                    continue;
                if (pPed->physics.worldY + reach <= selfWorldY)
                    continue;
                if (pPed->physics.worldY - reach >= selfWorldY)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pBBox) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
                return;
            }
            else if (type == SPATIAL_TYPE_OBJECT)
            {
                pProp = i->pGameObject.pGlobalObj;
                status = g_pObjectInfoTableTrack[pProp->objectTypeId]->status;
                if (status == IGNORABLE_CAN_DRIVE_OVER || status == PARTICLE)
                    continue;
                if (pProp->ownerHandle != -1)
                    continue;
                if (selfType == type && pProp->entityId == selfId && (filterMask != 18 || pProp->objectTypeId != 14))
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pBBox) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
                return;
            }
            else if (type == SPATIAL_TYPE_VEHICLE && filterMask != 18)
            {
                pVehicle = i->pGameObject.pVehicle;
                if (selfType == type && pVehicle->vehicle_id == selfId)
                    continue;
                if (pVehicle->model_id == 47 && selfType != SPATIAL_TYPE_OBJECT)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pBBox) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
                pVehicle->relative_impact_angle = (Math_Atan2_FixedPoint(
                    pBBox->corner_y[0] - pVehicle->physics_state.worldY,
                    pBBox->corner_x[0] - pVehicle->physics_state.worldX)
                    - pVehicle->physics_state.angle) & 0x3FF;
                return;
            }
            else if (type == SPATIAL_TYPE_TRAIN_CARRIAGE && filterMask)
            {
                if (selfType == type && i->entity_pool_index == selfId)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pBBox) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
                return;
            }
            else if (type == SPATIAL_TYPE_TRAIN_BOGIE && filterMask != 18)
            {
                if (selfType == type && i->entity_pool_index == selfId)
                    continue;
                if (Collision_TestNarrowPhase(type, i->pGameObject.pRaw, pBBox) == -1)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
                return;
            }
        }
    }
}

//----- (0040E900) --------------------------------------------------------
SpatialGridLinkNode* SpatialGrid_FindNearestEntity( //100%
    CollisionFootprint3D* pFootprint,
    int8_t objectType,
    int8_t selfType,
    int16_t selfId)
{
    int32_t centerX;          // edi
    int32_t centerY;          // ebx
    int16_t col;              // bp
    int16_t row;              // [esp+10h] [ebp-8h]
    int16_t broadPhaseRadius; // [esp+12h] [ebp-6h]
    int32_t rowShifted;       // [esp+14h] [ebp-4h]

    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    centerX = Fixed_Midpoint(pFootprint->corner_x[3], pFootprint->corner_x[0]);
    centerY = Fixed_Midpoint(pFootprint->corner_y[3], pFootprint->corner_y[0]);
    broadPhaseRadius = abs((centerX - pFootprint->corner_x[0]) >> 16);

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryResultNode = 0;
    g_SpatialQueryMutexLock = 1;

    col = centerX >> 23;
    row = centerY >> 23;

    if (MACROCELL((row << 7) + col, row, col))
        SpatialGrid_ScanCellEntities_FromSelfId(centerX, centerY, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

    if (!g_SpatialQueryResultNode)
    {
        --col;
        --row;
        rowShifted = row << 7;

        if (MACROCELL(rowShifted + col, row, col))
            SpatialGrid_ScanCellEntities_FromSelfId(centerX - 0x640000, centerY - 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

        if (!g_SpatialQueryResultNode)
        {
            ++col;

            if (MACROCELL(rowShifted + col, row, col))
                SpatialGrid_ScanCellEntities_FromSelfId(centerX, centerY - 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

            if (!g_SpatialQueryResultNode)
            {
                ++col;

                if (MACROCELL(rowShifted + col, row, col))
                    SpatialGrid_ScanCellEntities_FromSelfId(centerX + 0x640000, centerY - 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

                if (!g_SpatialQueryResultNode)
                {
                    col -= 2;
                    ++row;
                    rowShifted = row << 7;

                    if (MACROCELL(rowShifted + col, row, col))
                        SpatialGrid_ScanCellEntities_FromSelfId(centerX - 0x640000, centerY, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

                    if (!g_SpatialQueryResultNode)
                    {
                        col += 2;

                        if (MACROCELL(rowShifted + col, row, col))
                            SpatialGrid_ScanCellEntities_FromSelfId(centerX + 0x640000, centerY, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

                        if (!g_SpatialQueryResultNode)
                        {
                            col -= 2;
                            ++row;
                            rowShifted = row << 7;

                            if (MACROCELL(rowShifted + col, row, col))
                                SpatialGrid_ScanCellEntities_FromSelfId(centerX - 0x640000, centerY + 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

                            if (!g_SpatialQueryResultNode)
                            {
                                ++col;

                                if (MACROCELL(rowShifted + col, row, col))
                                    SpatialGrid_ScanCellEntities_FromSelfId(centerX, centerY + 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);

                                if (!g_SpatialQueryResultNode)
                                {
                                    ++col;

                                    if (MACROCELL(rowShifted + col, row, col))
                                        SpatialGrid_ScanCellEntities_FromSelfId(centerX + 0x640000, centerY + 0x640000, pFootprint, objectType, selfType, selfId, broadPhaseRadius, centerX, centerY);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return g_SpatialQueryResultNode;
}

//----- (0040EC70) --------------------------------------------------------
int16_t Collision_TestLineBoxIntersection(
    CollisionFootprint3D* pBoundingMatrix,
    int16_t tileX,
    int16_t tileY,
    uint32_t searchWorldZ)
{
    int16_t result;
    int16_t i;
    int32_t midX;
    int32_t midY;

    result = 0;
    if (((searchWorldZ ^ (pBoundingMatrix->corner_z[0] - 1)) & 0xFFC00000) == 0)
    {
        for (i = 0; i < 4; i++)
        {
            if (pBoundingMatrix->corner_x[i] >> 22 == tileX && pBoundingMatrix->corner_y[i] >> 22 == tileY)
            {
                result = 1;
                break;
            }
        }
        if (!result)
        {
            midY = Fixed_Midpoint(pBoundingMatrix->corner_y[0], pBoundingMatrix->corner_y[3]);
            midX = Fixed_Midpoint(pBoundingMatrix->corner_x[0], pBoundingMatrix->corner_x[3]);
            if (midX >> 22 == tileX && tileY == midY >> 22)
                result = 1;
        }
    }
    return result;
}

//----- (0040ED00) --------------------------------------------------------
void Collision_TestCellEntities(
    int32_t cellWorldX,
    int32_t cellWorldY,
    int32_t targetWorldX,
    int32_t targetWorldY,
    int32_t searchWorldZ,
    int8_t filterType,
    uint8_t queryFlags,
    int16_t selfIgnoreHandle)
{
    GlobalObjectEntry* pGlobalObj;
    int32_t queryX;
    int32_t queryY;
    entity_pool_slot* i;
    int8_t type;
    PedEntityStruct* pPed;
    VehicleEntityMaster* pVehicle;
    RenderState* pRender;
    object_info_struct* pInfo;
    CollisionFootprint3D* pFootprint;
    int32_t worldX;
    int32_t worldY;
    int32_t n;
    SpatialGridLinkNode* pNode;
    SpatialGridLinkNode* pOldHead;

    queryX = targetWorldX >> 22;
    queryY = targetWorldY >> 22;
    if (cellWorldX >= 0 && cellWorldX < 0x40000000 && cellWorldY >= 0 && cellWorldY < 0x40000000)
    {
        g_SpatialQueryFlagsTileX = cellWorldX >> 23;
        g_SpatialQueryFlagsTileY = cellWorldY >> 23;
        for (i = g_WorldGridMap[(128 * g_SpatialQueryFlagsTileY) + g_SpatialQueryFlagsTileX]; i != NULL; i = i->pPrevEntity)
        {
            type = i->object_type;

            if (filterType != type && filterType)
                continue;

            if (type == SPATIAL_TYPE_PED)
            {
                pPed = i->pGameObject.pMasterEntity;
                if (pPed->entity_id == selfIgnoreHandle)
                    continue;

                worldX = pPed->physics.worldX;
                if (targetWorldX + 0x400000 <= worldX)
                    continue;
                if (targetWorldX - 0x400000 >= worldX)
                    continue;

                worldY = pPed->physics.worldY;
                if (targetWorldY + 0x400000 <= worldY)
                    continue;
                if (targetWorldY - 0x400000 >= worldY)
                    continue;

                pFootprint = Collision_BuildBoundingMatrix(worldX, worldY, pPed->physics.worldZ, 4, 4,
                    pPed->physics.angle, 10, &g_CollisionTestCellEntitiesFootprint);
                if (!Collision_TestLineBoxIntersection(pFootprint, queryX, queryY, searchWorldZ) && queryFlags != 4)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                n = g_SpatialQueryEntryCounter;
                pNode = &g_CollisionHitBuffer[n];
                g_SpatialQueryResultNode = pNode;
                g_CollisionHitBuffer[n].pNextNode = pOldHead;
                pNode->entityType = i->object_type;
                g_CollisionHitBuffer[n].entityId = pPed->entity_id;
                g_CollisionHitBuffer[n].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_OBJECT)
            {
                pGlobalObj = i->pGameObject.pGlobalObj;
                pInfo = g_pObjectInfoTableTrack[pGlobalObj->objectTypeId];
                if (pInfo->status == IGNORABLE_CAN_DRIVE_OVER || pInfo->status == PARTICLE || pInfo->status == PEDESTRIAN)
                    continue;
                if (pGlobalObj->ownerHandle != -1)
                    continue;

                pFootprint = Collision_BuildBoundingMatrix(pGlobalObj->physics.worldX, pGlobalObj->physics.worldY,
                    pGlobalObj->physics.worldZ, pInfo->width >> 17, pInfo->height >> 17, pGlobalObj->physics.angle,
                    pInfo->depth, &g_CollisionTestCellEntitiesFootprint);
                if (!Collision_TestLineBoxIntersection(pFootprint, queryX, queryY, searchWorldZ) && queryFlags != 4)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                n = g_SpatialQueryEntryCounter;
                pNode = &g_CollisionHitBuffer[n];
                g_SpatialQueryResultNode = pNode;
                g_CollisionHitBuffer[n].pNextNode = pOldHead;
                pNode->entityType = i->object_type;
                g_CollisionHitBuffer[n].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[n].entityId = pGlobalObj->entityId;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_VEHICLE)
            {
                pVehicle = i->pGameObject.pVehicle;
                if (pVehicle->model_id == 47 || pVehicle->vehicle_id == selfIgnoreHandle)
                    continue;
                pFootprint = &pVehicle->collision_footprint;
                if (!Collision_TestLineBoxIntersection(pFootprint, queryX, queryY, searchWorldZ) && queryFlags != 4)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                pOldHead = g_SpatialQueryResultNode;
                n = g_SpatialQueryEntryCounter;
                pNode = &g_CollisionHitBuffer[n];
                g_SpatialQueryResultNode = pNode;
                g_CollisionHitBuffer[n].pNextNode = pOldHead;
                pNode->entityType = i->object_type;
                g_CollisionHitBuffer[n].entityId = pVehicle->vehicle_id;
                g_CollisionHitBuffer[n].pEntityStruct = i->pGameObject;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_TRAIN_CARRIAGE)
            {
                pRender = i->pGameObject.pRender;
                pFootprint = Collision_BuildBoundingMatrix(pRender->worldX, pRender->worldY, pRender->worldZ, 23, 66,
                    pRender->angle, 24, &g_CollisionTestCellEntitiesFootprint);
                if (!Collision_TestLineBoxIntersection(pFootprint, queryX, queryY, searchWorldZ) && queryFlags != 4)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                n = g_SpatialQueryEntryCounter;
                g_CollisionHitBuffer[n].pNextNode = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[n];
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_CollisionHitBuffer[n].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[n].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
            }
            else if (type == SPATIAL_TYPE_TRAIN_BOGIE)
            {
                pRender = i->pGameObject.pRender;
                pFootprint = Collision_BuildBoundingMatrix(pRender->worldX, pRender->worldY, pRender->worldZ, 23, 23,
                    pRender->angle, 20, &g_CollisionTestCellEntitiesFootprint);
                if (!Collision_TestLineBoxIntersection(pFootprint, queryX, queryY, searchWorldZ) && queryFlags != 4)
                    continue;
                if (g_SpatialQueryEntryCounter >= 149)
                    continue;

                n = g_SpatialQueryEntryCounter;
                g_CollisionHitBuffer[n].pNextNode = g_SpatialQueryResultNode;
                g_SpatialQueryResultNode = &g_CollisionHitBuffer[n];
                g_SpatialQueryResultNode->entityType = i->object_type;
                g_CollisionHitBuffer[n].pEntityStruct = i->pGameObject;
                g_CollisionHitBuffer[n].entityId = i->entity_pool_index;
                ++g_SpatialQueryEntryCounter;
            }
        }
    }
}

//----- (0040F110) --------------------------------------------------------
void SpatialGrid_GatherLinkedObjects(int32_t worldX, int32_t worldY, int16_t entityId)
{
    entity_pool_slot* i;
    VehicleEntityMaster* pVehicle;
    SpatialGridLinkNode* pOldHead;

    if (worldX >= 0 && worldX < 0x40000000 && worldY >= 0 && worldY < 0x40000000)
    {
        g_SpatialQueryFlagsTileX = worldX >> 23;
        g_SpatialQueryFlagsTileY = worldY >> 23;
        for (i = g_WorldGridMap[128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX]; i; i = i->pPrevEntity)
        {
            if (i->object_type != SPATIAL_TYPE_VEHICLE)
                continue;
            pVehicle = i->pGameObject.pVehicle;
            if (pVehicle->model_id == 47)
                continue;
            if (pVehicle->vehicle_id == entityId)
                continue;
            if (g_SpatialQueryEntryCounter >= 149)
                continue;

            pOldHead = g_SpatialQueryResultNode;
            g_SpatialQueryResultNode = &g_CollisionHitBuffer[g_SpatialQueryEntryCounter];
            g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pNextNode = pOldHead;
            g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityType = i->object_type;
            g_CollisionHitBuffer[g_SpatialQueryEntryCounter].entityId = pVehicle->vehicle_id;
            g_CollisionHitBuffer[g_SpatialQueryEntryCounter].pEntityStruct = i->pGameObject;
            ++g_SpatialQueryEntryCounter;
        }
    }
}

//----- (0040F200) --------------------------------------------------------
bool Map_CheckSpawnZoneOcclusion(int32_t worldX, int32_t worldY, int16_t mapObjectType)
{
    entity_pool_slot* i;
    VehicleEntityMaster* pVehicle;

    g_SpatialQueryFlagsTileX = worldX >> 23;
    g_SpatialQueryFlagsTileY = worldY >> 23;
    for (i = g_WorldGridMap[128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX]; i; i = i->pPrevEntity)
    {
        if (i->object_type == SPATIAL_TYPE_VEHICLE)
        {
            pVehicle = i->pGameObject.pVehicle;
            if (pVehicle->physics_state.worldX == worldX && pVehicle->physics_state.worldY == worldY &&
                pVehicle->model_id == mapObjectType)
                return 1;
        }
    }
    return 0;
}

static __inline void Collision_BeginNeighborQueryInline()
{
    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryResultNode = 0;
    g_SpatialQueryMutexLock = 1;
}

//----- (0040F280) --------------------------------------------------------
SpatialGridLinkNode* Collision_QuerySpatialGridNeighbors(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int8_t entityQueryType,
    int16_t selfIgnoreHandle)
{
    int16_t col;         // bx
    int16_t row;         // [esp+12h] [ebp-6h]
    int32_t rowShifted;  // [esp+14h] [ebp-4h]

    Collision_BeginNeighborQueryInline();

    col = worldX >> 23;
    row = worldY >> 23;
    if (MACROCELL((row << 7) + col, row, col))
        Collision_TestCellEntities(worldX, worldY, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    --col;
    --row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX - 0x800000, worldY - 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX, worldY - 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX + 0x800000, worldY - 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX - 0x800000, worldY, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    col += 2;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX + 0x800000, worldY, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX - 0x800000, worldY + 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX, worldY + 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(worldX + 0x800000, worldY + 0x800000, worldX, worldY, worldZ, entityQueryType, 0, selfIgnoreHandle);

    return g_SpatialQueryResultNode;
}

//----- (0040F520) --------------------------------------------------------
SpatialGridLinkNode* Collision_GatherEntitiesInArea(
    int32_t cellWorldX,
    int32_t cellWorldY,
    int32_t searchWorldZ,
    int8_t filterType)
{
    int16_t col;         // bx
    int16_t row;         // [esp+12h] [ebp-6h]
    int32_t rowShifted;  // [esp+14h] [ebp-4h]

    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    g_SpatialQueryMutexLock = 1;
    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryResultNode = 0;

    col = cellWorldX >> 23;
    row = cellWorldY >> 23;
    if (MACROCELL((row << 7) + col, row, col))
        Collision_TestCellEntities(cellWorldX, cellWorldY, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    --col;
    --row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX - 0x800000, cellWorldY - 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX, cellWorldY - 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX + 0x800000, cellWorldY - 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX - 0x800000, cellWorldY, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    col += 2;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX + 0x800000, cellWorldY, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX - 0x800000, cellWorldY + 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX, cellWorldY + 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        Collision_TestCellEntities(cellWorldX + 0x800000, cellWorldY + 0x800000, cellWorldX, cellWorldY, searchWorldZ, filterType, 4, -1);

    return g_SpatialQueryResultNode;
}

//----- (0040F7A0) --------------------------------------------------------
SpatialGridLinkNode* SpatialGrid_Query3x3Neighborhood(int32_t worldX, int32_t worldY, int16_t collisionFilter)
{
    int16_t col;         // bx
    int16_t row;         // [esp+12h] [ebp-2h]
    int32_t rowShifted;  // ebp

    g_SpatialQueryFlagsTileX = -1;
    g_SpatialQueryFlagsTileY = -1;

    if (g_SpatialQueryMutexLock == 1)
        sys_FatalEngineError(ERR_COLLISION_LIST_ALREADY_IN_USE, 94, 1);

    g_SpatialQueryMutexLock = 1;
    g_SpatialQueryEntryCounter = 0;
    g_SpatialQueryResultNode = 0;

    col = worldX >> 23;
    row = worldY >> 23;
    if (MACROCELL((row << 7) + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX, worldY, collisionFilter);

    --col;
    --row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX - 0x800000, worldY - 0x800000, collisionFilter);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX, worldY - 0x800000, collisionFilter);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX + 0x800000, worldY - 0x800000, collisionFilter);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX - 0x800000, worldY, collisionFilter);

    col += 2;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX + 0x800000, worldY, collisionFilter);

    col -= 2;
    ++row;
    rowShifted = row << 7;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX - 0x800000, worldY + 0x800000, collisionFilter);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX, worldY + 0x800000, collisionFilter);

    ++col;
    if (MACROCELL(rowShifted + col, row, col))
        SpatialGrid_GatherLinkedObjects(worldX + 0x800000, worldY + 0x800000, collisionFilter);

    return g_SpatialQueryResultNode;
}

//----- (0040F9B0) --------------------------------------------------------
void Grid_ClearRuntimeSectors()
{
    int16_t v0; // ax
    int v1; // ecx

    v0 = 0;
    do
    {
        v1 = v0++;
        g_TileVehicleOccupancyGrid[v1] = 0;
        g_WorldGridMap[v1] = 0;
        g_SectorSkidmarkMasks[v1] = 0;
        g_MacroCellOccupancyGrid[v1] = 0;
    } while (v0 < 16384);
    Entity_InitializeAllPools();
    g_SpatialQueryMutexLock = 0;
}

//----- (0040F9F0) --------------------------------------------------------
void SetSpatialQueryMutexLockZero()
{
    g_SpatialQueryMutexLock = 0;
}

//----- (0040FA00) --------------------------------------------------------
int16_t Game_GetVehicleCountAtCoordinates(int worldX, int worldY)
{
    return *(int16_t*)((char*)&g_TileVehicleOccupancyGrid[(int)(worldY & 0xFF80FFFF) >> 16]
        + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FA30) --------------------------------------------------------
void Game_IncrementVehicleCount(int worldX, int worldY)
{
    ++*(int16_t*)((char*)&g_TileVehicleOccupancyGrid[(int)(worldY & 0xFF80FFFF) >> 16]
        + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FA60) --------------------------------------------------------
void Game_DecrementTileVehicleCount(int worldX, int worldY)
{
    --*(int16_t*)((char*)&g_TileVehicleOccupancyGrid[(int)(worldY & 0xFF80FFFF) >> 16]
        + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FA90) --------------------------------------------------------
int16_t Game_GetSkidmarkCountAtCoordinates(int worldX, int worldY)
{
    return *(int16_t*)((char*)&g_SectorSkidmarkMasks[(int)(worldY & 0xFF80FFFF) >> 16]
        + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FAC0) --------------------------------------------------------
void Game_IncrementSkidmarksCount(int worldX, int worldY)
{
    ++*(int16_t*)((char*)&g_SectorSkidmarkMasks[(int)(worldY & 0xFF80FFFF) >> 16] + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FAF0) --------------------------------------------------------
void Map_DecrementTileSkidmarkDensity(int worldX, int worldY)
{
    --*(int16_t*)((char*)&g_SectorSkidmarkMasks[(int)(worldY & 0xFF80FFFF) >> 16] + ((int)(worldX & 0xFFBFFFFF) >> 22));
}

//----- (0040FB20) --------------------------------------------------------
void SpatialGrid_RegisterObject(
    int8_t objectType,
    int16_t objectInstanceID,
    void* pGlobalObject,
    RenderState* pState,
    int32_t worldX,
    int32_t worldY)
{
    /* Declaration order picks MSVC 4.2's register tie-breaks. */
    SpatialGridLinkNode* pHead;
    SpatialGridLinkNode** ppHead;
    int16_t tileY;
    int32_t gridIndex;
    int16_t tileX;
    SpatialGridLinkNode* pNode;

    pNode = NULL;

    tileX = (int16_t)(worldX >> 23);
    tileY = (int16_t)(worldY >> 23);

    gridIndex = (int32_t)tileX + ((int32_t)tileY << 7);

    g_SpatialQueryFlagsTileX = tileX;
    g_SpatialQueryFlagsTileY = tileY;

    ppHead = &g_WorldGridMap[gridIndex];
    pHead = *ppHead;

    switch (objectType)
    {
    case SPATIAL_TYPE_PED:
        pNode = &g_Pool_Peds[objectInstanceID];
        ++g_MacroCellOccupancyGrid[gridIndex];
        break;

    case SPATIAL_TYPE_OBJECT:
        pNode = &g_Pool_GameObjects[objectInstanceID];
        ++g_MacroCellOccupancyGrid[gridIndex];
        break;

    case SPATIAL_TYPE_VEHICLE:
        pNode = &g_Pool_Vehicles[objectInstanceID];
        ++g_MacroCellOccupancyGrid[gridIndex];
        break;

    case SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE:
        pNode = &g_Pool_Static[objectInstanceID];
        break;

    case SPATIAL_TYPE_TRAIN_BOGIE:
        pNode = &g_Pool_Projectile[objectInstanceID];
        ++g_MacroCellOccupancyGrid[gridIndex];
        break;

    case SPATIAL_TYPE_TRAIN_CARRIAGE:
        pNode = &g_Pool_Fires[objectInstanceID];
        ++g_MacroCellOccupancyGrid[gridIndex];
        break;

    case SPATIAL_TYPE_EXPLOSION_FX:
        pNode = &g_Pool_Beams[objectInstanceID];
        break;

    case SPATIAL_TYPE_UNKNOWN_0D:
        pNode = &g_Pool_Cameras[objectInstanceID];
        break;

    case SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT:
        pNode = &g_Pool_Explosions[objectInstanceID];
        break;

    case SPATIAL_TYPE_UNKNOWN_13:
        pNode = &g_Pool_Particles[objectInstanceID];
        break;

    case SPATIAL_TYPE_SCRIPT_HELICOPTER:
        pNode = &g_Pool_Unknown;
        break;

    default:
        sys_FatalEngineError(ERR_ADDING_TWICE, 94, 0);
        break;
    }

    pNode->entityType = objectType;
    pNode->entityId = objectInstanceID;
    pNode->pEntityStruct.pRaw = pGlobalObject;
    pNode->unknown0x1 = 1;

    pState->grid_snapshot_x = worldX;
    pState->grid_snapshot_y = worldY;

    if (pHead == pNode)
    {
        sys_FatalEngineError(ERR_ADDING_TWICE, 94, 99);
    }
    else
    {
        pNode->pNextNode = pHead;
    }

    if (tileX <= 127 && tileY <= 127)
    {
        *ppHead = pNode;
    }
    else
    {
        sys_FatalEngineError(ERR_LIST_ERROR, 94, 98);
    }
}
//----- (0040FD40) --------------------------------------------------------
void Collision_UnregisterObjectFromGrid(void* pObject, RenderState* pPhysics)
{
    /* Declaration order (with the dX local in Vehicle_CheckSurfaceHazardCollision) keeps MSVC 4.2 TU state:
       enables SpatialGrid_QueryProximityArea_ForVehicle without losing this function. */
    entity_pool_slot* v8; // ecx
    int16_t v5; // ax
    int32_t gridIndex;
    int16_t v6; // cx
    entity_pool_slot* pNext;
    int32_t grid_snapshot_x; // eax
    entity_pool_slot* v4; // edi
    int32_t grid_snapshot_y; // ecx

    grid_snapshot_x = pPhysics->grid_snapshot_x;
    if (grid_snapshot_x != -1)
    {
        grid_snapshot_y = pPhysics->grid_snapshot_y;
        if (grid_snapshot_y != -1)
        {
            g_SpatialQueryFlagsTileX = grid_snapshot_x >> 23;
            g_SpatialQueryFlagsTileY = grid_snapshot_y >> 23;
            v4 = *(&g_WorldGridMap[128 * g_SpatialQueryFlagsTileY] + g_SpatialQueryFlagsTileX);
            g_SpatialQueryFlagsTileX = pPhysics->grid_snapshot_x >> 23;
            g_SpatialQueryFlagsTileY = pPhysics->grid_snapshot_y >> 23;
            if (v4)
            {
                if (v4->is_allocated == 1)
                {
                    if (v4->pGameObject.pVehicle == pObject)
                    {
                        v4->is_allocated = 0;
                        pNext = v4->pPrevEntity;
                        v5 = pPhysics->grid_snapshot_x >> 23;
                        v6 = pPhysics->grid_snapshot_y >> 23;

                        if (v5 <= 127 && v6 <= 127)
                            g_WorldGridMap[128 * v6 + v5] = pNext;
                        else
                            sys_FatalEngineError(ERR_LIST_ERROR, 94, 98);

                        pPhysics->grid_snapshot_x = -1;
                        pPhysics->grid_snapshot_y = -1;
                        switch (v4->object_type)
                        {
                        case SPATIAL_TYPE_PED:
                            gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                            --g_MacroCellOccupancyGrid[gridIndex];
                            break;
                        case SPATIAL_TYPE_OBJECT:
                            gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                            --g_MacroCellOccupancyGrid[gridIndex];
                            break;
                        case SPATIAL_TYPE_VEHICLE:
                            gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                            --g_MacroCellOccupancyGrid[gridIndex];
                            break;
                        case SPATIAL_TYPE_TRAIN_BOGIE:
                            gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                            --g_MacroCellOccupancyGrid[gridIndex];
                            break;
                        case SPATIAL_TYPE_TRAIN_CARRIAGE:
                            gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                            --g_MacroCellOccupancyGrid[gridIndex];
                            break;
                        default:
                            return;
                        }
                    }
                    else
                    {
                        while (1)
                        {
                            v8 = v4;
                            v4 = v4->pPrevEntity;
                            if (!v4)
                                break;
                            if (v4->pGameObject.pVehicle == pObject)
                            {
                                if (v4)
                                {
                                    v8->pPrevEntity = v4->pPrevEntity;
                                    v4->is_allocated = 0;
                                    pPhysics->grid_snapshot_x = -1;
                                    pPhysics->grid_snapshot_y = -1;
                                    switch (v4->object_type)
                                    {
                                    case SPATIAL_TYPE_PED:
                                        gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                                        --g_MacroCellOccupancyGrid[gridIndex];
                                        break;
                                    case SPATIAL_TYPE_OBJECT:
                                        gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                                        --g_MacroCellOccupancyGrid[gridIndex];
                                        break;
                                    case SPATIAL_TYPE_VEHICLE:
                                        gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                                        --g_MacroCellOccupancyGrid[gridIndex];
                                        break;
                                    case SPATIAL_TYPE_TRAIN_BOGIE:
                                        gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                                        --g_MacroCellOccupancyGrid[gridIndex];
                                        break;
                                    case SPATIAL_TYPE_TRAIN_CARRIAGE:
                                        gridIndex = 128 * g_SpatialQueryFlagsTileY + g_SpatialQueryFlagsTileX;
                                        --g_MacroCellOccupancyGrid[gridIndex];
                                        break;
                                    default:
                                        return;
                                    }
                                }
                                return;
                            }
                        }
                    }
                }
            }
        }
    }
}

//----- (0040FFF0) --------------------------------------------------------
void World_QuerySpatialSector()
{
    MapRect* bounds;
    int32_t minX;
    int32_t maxX;
    int32_t minY;
    int32_t maxY;
    entity_pool_slot** cell;
    entity_pool_slot** column;
    int32_t columns;
    int32_t rows;
    entity_pool_slot* slot;
    RenderState* sprite;
    GlobalObjectEntry* object;

    bounds = Player_GetViewBoundsPtr(g_LocalPlayerId);
    minX = (bounds->min_x >> 7) - 1;
    if (minX < 0)
        minX = 0;
    else if (minX >= 128)
        minX = 127;
    maxX = (bounds->max_x >> 7) + 1;
    if (maxX >= 128)
        maxX = 127;
    else if (maxX < 0)
        maxX = 0;
    minY = (bounds->min_y >> 7) - 1;
    if (minY < 0)
        minY = 0;
    else if (minY >= 128)
        minY = 127;
    maxY = (bounds->max_y >> 7) + 1;
    if (maxY >= 128)
        maxY = 127;
    else if (maxY < 0)
        maxY = 0;
    if (minX <= maxX)
    {
        column = &g_WorldGridMap[128 * minY] + minX;
        columns = maxX - minX + 1;
        do
        {
            if (minY <= maxY)
            {
                cell = column;
                rows = maxY - minY + 1;
                do
                {
                    for (slot = *cell; slot; slot = slot->pPrevEntity)
                    {
                        switch (slot->object_type)
                        {
                        case SPATIAL_TYPE_PED:
                            sprite = &slot->pGameObject.pMasterEntity->physics;
                            break;
                        case SPATIAL_TYPE_OBJECT:
                            object = slot->pGameObject.pGlobalObj;
                            if (g_pObjectInfoTableTrack[object->objectTypeId]->status != INVISIBLE)
                                Sprite_QueueEntityForRendering(&object->physics);
                            continue;
                        case SPATIAL_TYPE_VEHICLE:
                            sprite = &slot->pGameObject.pVehicle->physics_state;
                            break;
                        case SPATIAL_TYPE_TRAFFIC_SIGNAL_POLE:
                            if (!g_RenderDynamicEntitiesFx)
                                continue;
                            sprite = &slot->pGameObject.pRenderable->visual_sprite;
                            break;
                        case SPATIAL_TYPE_TRAIN_BOGIE:
                            if (!g_RenderDynamicEntitiesFx)
                                continue;
                            sprite = &slot->pGameObject.pProjectile->physics;
                            break;
                        case SPATIAL_TYPE_TRAIN_CARRIAGE:
                            if (!g_RenderDynamicEntitiesFx)
                                continue;
                            sprite = &slot->pGameObject.pProjectile->physics;
                            break;
                        case SPATIAL_TYPE_EXPLOSION_FX:
                            sprite = &slot->pGameObject.pRenderable->visual_sprite;
                            break;
                        case SPATIAL_TYPE_UNKNOWN_0D:
                            sprite = &slot->pGameObject.pRenderable->visual_sprite;
                            break;
                        case SPATIAL_TYPE_TRAFFIC_SIGNAL_LIGHT:
                            if (!g_RenderDynamicEntitiesFx)
                                continue;
                            sprite = &slot->pGameObject.pRenderable->visual_sprite;
                            break;
                        case SPATIAL_TYPE_UNKNOWN_13:
                            if (!g_RenderDynamicEntitiesFx)
                                continue;
                            sprite = &slot->pGameObject.pRenderable->visual_sprite;
                            break;
                        case SPATIAL_TYPE_SCRIPT_HELICOPTER:
                            sprite = &slot->pGameObject.pScriptObj->physics;
                            break;
                        default:
                            continue;
                        }
                        Sprite_QueueEntityForRendering(sprite);
                    }
                    cell += 128;
                } while (--rows);
            }
            ++column;
        } while (--columns);
    }
}
