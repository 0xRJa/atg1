#include "vehicle.h"
#ifdef ATG_ENHANCEMENTS
#include "campaign_driveby.h"
#endif
#include "system.h"
#include "ped.h"
#include "gmath.h"
#include "asmutil.h"
#include "vehiclehit.h"
#include "map.h"
#include "tileattr.h"
#include "graphics.h"
#include "sound.h"
#include "radio.h"
#include "projectile.h"
#include "alarms.h"
#include "triggers.h"
#include "hunt.h"
#include "train.h"
#include "prop.h"
#include "pursuit.h"
#include "road.h"
#include "hud.h"
#include "transform.h"
#include "player.h"
#include "netplayer.h"
#include "fx.h"
#include "vehicleai.h"
#include "traffic.h"
#include "pathing.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "script.h"
#include "texcache.h"
#include "image.h" /* TU-state: include shifts MSVC 4.2 tie-breaks; enables Vehicle_AI_ReactToPlayerHorn, Collision_RaycastObstacleCheck */

char s_Text_Click[6] = "click";

TrackingTargetContext g_PlayerVehicleContextProxy;

int16_t g_VehicleThrottleInputs[400];

CollisionFootprint3D g_LocalBogieQueryMatrix;
int g_nVisibleVehicleCount;
int16_t g_bSpecialModelFireEventActive;
VehicleEntityMaster g_VehicleEntryPool[400];
int16_t g_arrPlayerNearbyVehicleCount[4];
char g_nScriptDamageThreshold;
int g_NextAvailableTrafficId;
uint8_t g_CarWreckVariantToggle;
char g_AmbientColorCycleCounter;


//----- (00492540) --------------------------------------------------------
void Entity_SyncPhysicsToWorld(int param_1)
{
    PedEntityStruct* v1; // esi
    int16_t targetVehicleHandle; // ax
    int16_t vehicle_id; // bx
    VehicleEntityMaster* v4; // edi

    if (param_1 != -1)
    {
        v1 = Pedestrian_GetFromId(param_1);
        targetVehicleHandle = v1->targetVehicleHandle;
        if (targetVehicleHandle != -1)
        {
            vehicle_id = g_VehicleEntryPool[targetVehicleHandle].vehicle_id;
            v4 = &g_VehicleEntryPool[targetVehicleHandle];
            if (vehicle_id < 0)
                sys_FatalEngineError(ERR_INVALID_CAR_NUMBER_F1, 332, vehicle_id);
            if ((g_VehicleEntryPool[vehicle_id].pCarStaticData->convertible & 1) == 0 && v4->car_vtype != V_MOTORCYCLE)
                RenderState_CopyLocation(&v1->physics, &v4->physics_state);
        }
    }
}

//----- (004925E0) --------------------------------------------------------
bool Vehicle_IsBoundToScriptObject(VehicleEntityMaster* veh)
{
    return veh->scriptObjectType > -1;
}

//----- (004925F0) --------------------------------------------------------
uint8_t Vehicle_IsSlowOrHeavyVehicle(int16_t vehicleId)
{
    int16_t model_id; // ax

    model_id = g_VehicleEntryPool[vehicleId].model_id;
    return model_id == 7 || model_id == 33;
}

//----- (00492620) --------------------------------------------------------
void Vehicle_UpdateAIStateHandshake(VehicleEntityMaster* param_1)
{
    if (param_1->childAttachmentObject1 == 99)
    {
        param_1->childAttachmentObject2 = 1;
        param_1->childAttachmentObject1 = 0;
    }
}

//----- (00492650) --------------------------------------------------------
bool Vehicle_IsPaletteEntryValid(VehicleEntityMaster* pVehicle, int16_t remapIdx)
{
    int16_t* v3; // ecx

    if (!remapIdx)
        return 1;
    // struct hls_info_struct *hls = &pVehicle->pCarStaticData->remap24[remapIdx - 1];

    //     // Valid if any Hue, Luminance, or Saturation value is non-zero
    //     return (hls->h != 0 || hls->l != 0 || hls->s != 0);
    v3 = &pVehicle->pCarStaticData->width + 3 * remapIdx;
    return v3[8] || v3[9] || v3[10];
}

//----- (00492690) --------------------------------------------------------
void Vehicle_SetPaletteId(VehicleEntityMaster* param_1, uint8_t paletteId)
{
    PhysicsState_SetPaletteId(&param_1->physics_state, paletteId);
    param_1->palette_index = paletteId;
}

//----- (004926C0) --------------------------------------------------------
void Vehicle_AssignNextAmbientColor(int16_t vehicleId)
{
    VehicleEntityMaster* vehicle;
    int16_t palette;
    vehicle = &g_VehicleEntryPool[vehicleId];
    if (!g_AmbientColorCycleCounter)
    {
        PhysicsState_SetPaletteId(&vehicle->physics_state, 0);
        vehicle->palette_index = 0;
    }
    else
    {
        palette = (int8_t)g_AmbientColorCycleCounter + 6;
        PhysicsState_SetPaletteId(&vehicle->physics_state, palette);
        vehicle->palette_index = palette;
    }
    if (++g_AmbientColorCycleCounter >= 7)
        g_AmbientColorCycleCounter = 0;
}

//----- (00492740) --------------------------------------------------------
void Vehicle_UpdateCollisionSnapshot(VehicleEntityMaster* pVeh)
{
    int32_t v1; // edx
    int32_t v2; // ebx
    int32_t v3; // eax
    int32_t v4; // edx
    int32_t v5; // ebx
    int32_t v6; // eax
    int32_t v7; // edx
    int32_t v8; // ebx
    int32_t v9; // eax
    int32_t v10; // edx
    int32_t v11; // ebx
    int32_t v12; // eax
    int32_t v13; // edx
    int32_t v14; // ebx
    int16_t rotation_angle;
    int16_t entity_type_flags;
    int32_t bounding_altitude; // ebx

    v1 = pVeh->collision_snapshot.corner_x[1];
    v2 = pVeh->collision_snapshot.corner_x[2];
    pVeh->collision_footprint.corner_x[0] = pVeh->collision_snapshot.corner_x[0];
    v3 = pVeh->collision_snapshot.corner_x[3];
    pVeh->collision_footprint.corner_x[1] = v1;
    v4 = pVeh->collision_snapshot.corner_x[4];
    pVeh->collision_footprint.corner_x[2] = v2;
    v5 = pVeh->collision_snapshot.corner_y[0];
    pVeh->collision_footprint.corner_x[3] = v3;
    v6 = pVeh->collision_snapshot.corner_y[1];
    pVeh->collision_footprint.corner_x[4] = v4;
    v7 = pVeh->collision_snapshot.corner_y[2];
    pVeh->collision_footprint.corner_y[0] = v5;
    v8 = pVeh->collision_snapshot.corner_y[3];
    pVeh->collision_footprint.corner_y[1] = v6;
    v9 = pVeh->collision_snapshot.corner_y[4];
    pVeh->collision_footprint.corner_y[2] = v7;
    v10 = pVeh->collision_snapshot.corner_z[0];
    pVeh->collision_footprint.corner_y[3] = v8;
    v11 = pVeh->collision_snapshot.corner_z[1];
    pVeh->collision_footprint.corner_y[4] = v9;
    v12 = pVeh->collision_snapshot.corner_z[2];
    pVeh->collision_footprint.corner_z[0] = v10;
    v13 = pVeh->collision_snapshot.corner_z[3];
    pVeh->collision_footprint.corner_z[1] = v11;
    v14 = pVeh->collision_snapshot.corner_z[4];
    pVeh->collision_footprint.corner_z[2] = v12;
    rotation_angle = pVeh->collision_snapshot.rotation_angle;
    pVeh->collision_footprint.corner_z[3] = v13;
    entity_type_flags = pVeh->collision_snapshot.entity_type_flags;
    pVeh->collision_footprint.corner_z[4] = v14;
    pVeh->collision_footprint.rotation_angle = rotation_angle;
    bounding_altitude = pVeh->collision_snapshot.bounding_altitude;
    pVeh->collision_footprint.entity_type_flags = entity_type_flags;
    pVeh->collision_footprint.bounding_altitude = bounding_altitude;
}

//----- (004927F0) --------------------------------------------------------
void Vehicle_SyncPhysicsToRenderSnapshot(VehicleEntityMaster* pVeh)
{
    int v1; // edx
    int v2; // ebx
    int v3; // eax
    int v4; // edx
    int v5; // ebx
    int v6; // eax
    int v7; // edx
    int v8; // ebx
    int v9; // eax
    int v10; // edx
    int v11; // ebx
    int v12; // eax
    int v13; // edx
    int v14; // ebx

    v1 = pVeh->collision_footprint.corner_x[1];
    v2 = pVeh->collision_footprint.corner_x[2];
    pVeh->collision_snapshot.corner_x[0] = pVeh->collision_footprint.corner_x[0];
    v3 = pVeh->collision_footprint.corner_x[3];
    pVeh->collision_snapshot.corner_x[1] = v1;
    v4 = pVeh->collision_footprint.corner_x[4];
    pVeh->collision_snapshot.corner_x[2] = v2;
    v5 = pVeh->collision_footprint.corner_y[0];
    pVeh->collision_snapshot.corner_x[3] = v3;
    v6 = pVeh->collision_footprint.corner_y[1];
    pVeh->collision_snapshot.corner_x[4] = v4;
    v7 = pVeh->collision_footprint.corner_y[2];
    pVeh->collision_snapshot.corner_y[0] = v5;
    v8 = pVeh->collision_footprint.corner_y[3];
    pVeh->collision_snapshot.corner_y[1] = v6;
    v9 = pVeh->collision_footprint.corner_y[4];
    pVeh->collision_snapshot.corner_y[2] = v7;
    v10 = pVeh->collision_footprint.corner_z[0];
    pVeh->collision_snapshot.corner_y[3] = v8;
    v11 = pVeh->collision_footprint.corner_z[1];
    pVeh->collision_snapshot.corner_y[4] = v9;
    v12 = pVeh->collision_footprint.corner_z[2];
    pVeh->collision_snapshot.corner_z[0] = v10;
    v13 = pVeh->collision_footprint.corner_z[3];
    pVeh->collision_snapshot.corner_z[1] = v11;
    v14 = pVeh->collision_footprint.corner_z[4];
    pVeh->collision_snapshot.corner_z[2] = v12;
    pVeh->collision_snapshot.corner_z[3] = v13;
    pVeh->collision_snapshot.corner_z[4] = v14;
    pVeh->collision_snapshot.rotation_angle = pVeh->collision_footprint.rotation_angle;
    pVeh->collision_snapshot.entity_type_flags = pVeh->collision_footprint.entity_type_flags;
    pVeh->collision_snapshot.bounding_altitude = pVeh->collision_footprint.bounding_altitude;
}

//----- (004928A0) --------------------------------------------------------
void Vehicle_SyncCollisionMatrixX(VehicleEntityMaster* param_1)
{
    int16_t angle; // si
    int worldX; // ecx
    int16_t chassis_half_length; // bp
    int16_t chassis_half_width; // ax
    int cached_last_pos_z; // ebx
    int16_t collision_filter_flags; // [esp-8h] [ebp-14h]

    angle = param_1->physics_state.angle;
    worldX = param_1->physics_state.worldX;
    chassis_half_length = param_1->chassis_half_length;
    chassis_half_width = param_1->chassis_half_width;
    collision_filter_flags = param_1->collision_filter_flags;
    param_1->visualHeadingAngle = angle;
    cached_last_pos_z = param_1->cached_last_pos_z;
    param_1->cached_last_pos_x = worldX;
    Collision_BuildBoundingMatrix(
        worldX,
        param_1->cached_last_pos_y,
        cached_last_pos_z,
        chassis_half_width,
        chassis_half_length,
        angle,
        collision_filter_flags,
        &param_1->collision_snapshot);
}

//----- (00492900) --------------------------------------------------------
void Vehicle_SyncCollisionMatrixY(VehicleEntityMaster* param_1)
{
    int16_t angle; // si
    int worldY; // edx
    int16_t chassis_half_length; // bp
    int16_t chassis_half_width; // ax
    int cached_last_pos_z; // ebx
    int16_t collision_filter_flags; // [esp-8h] [ebp-14h]

    angle = param_1->physics_state.angle;
    worldY = param_1->physics_state.worldY;
    chassis_half_length = param_1->chassis_half_length;
    chassis_half_width = param_1->chassis_half_width;
    collision_filter_flags = param_1->collision_filter_flags;
    param_1->visualHeadingAngle = angle;
    cached_last_pos_z = param_1->cached_last_pos_z;
    param_1->cached_last_pos_y = worldY;
    Collision_BuildBoundingMatrix(
        param_1->cached_last_pos_x,
        worldY,
        cached_last_pos_z,
        chassis_half_width,
        chassis_half_length,
        angle,
        collision_filter_flags,
        &param_1->collision_snapshot);
}

//----- (00492960) --------------------------------------------------------

//extern float flt_4B9A48 = 0.000015258789f;
//extern float flt_4B9A4C = 0.5f;
//
//__declspec(naked) void Vehicle_SyncTransformAndMatrix(void* pVehicle)
//{
//    __asm {
//        sub     esp, 4
//        push    ebx
//        push    esi
//        mov     esi, [esp + 10h]; pVehicle
//        push    edi
//        cmp     word ptr[esi + 109h], 0
//        push    ebp
//        lea     ebx, [esi + 23Ch]
//        jnz     loc_492A15
//
//        mov     ecx, [esi + 240h]
//        mov     edx, [ebx]
//        lea     edi, [esi + 240h]
//        mov     eax, [esi + 244h]
//        lea     ebp, [esi + 252h]
//        mov[esi + 212h], edx
//        fild    dword ptr[esi + 212h]
//        mov[esi + 216h], ecx
//        mov[esi + 21Ah], eax
//        fild    dword ptr[esi + 216h]
//        fxch    st(1)
//        fmul    flt_4B9A48
//        fxch    st(1)
//        fmul    flt_4B9A48
//        mov     ax, [ebp + 0]
//        lea     ecx, [esi + 184h]
//        mov[esi + 21Eh], ax
//        push    ecx; param_1
//        fstp    dword ptr[esi + 1A0h]
//        fstp    dword ptr[esi + 19Ch]
//        call    Tansform_RotateAndTranslate2D
//        movsx   ecx, word ptr[ebp + 0]
//        mov[esp + 14h], ecx; var_4
//        add     esp, 4
//        fild    dword ptr[esp + 10h]; var_4
//        push    esi; param_1
//        fmul    g_HeadingToRadianScale
//        fchs
//        fstp    dword ptr[esi + 18Ch]
//        call    Vehicle_SyncPhysicsToRenderSnapshot
//        add     esp, 4
//        jmp     loc_492A96
//
//        loc_492A15 :
//        mov     dx, [esi + 252h]
//            mov     eax, [esi + 240h]
//            mov[esi + 21Eh], dx
//            mov     ecx, [ebx]
//            lea     edi, [esi + 240h]
//            lea     ebp, [esi + 252h]
//            mov[esi + 212h], ecx
//            mov[esi + 216h], eax
//            fild    dword ptr[esi + 212h]
//            fild    dword ptr[esi + 216h]
//            fxch    st(1)
//            fmul    flt_4B9A48
//            fxch    st(1)
//            fmul    flt_4B9A48
//            lea     eax, [esi + 184h]
//            fxch    st(1)
//            fstp    dword ptr[esi + 19Ch]
//            fstp    dword ptr[esi + 1A0h]
//            push    eax; param_1
//            call    Tansform_RotateAndTranslate2D
//            movsx   ecx, word ptr[ebp + 0]
//            mov[esp + 14h], ecx; var_4
//            add     esp, 4
//            fild    dword ptr[esp + 10h]; var_4
//            fmul    g_HeadingToRadianScale
//            fchs
//            fstp    dword ptr[esi + 18Ch]
//
//            loc_492A96:
//        movsx   eax, word ptr[ebp + 0]
//            mov     ecx, [ebx]
//            nop
//            mov     ebp, g_SineTable[eax * 4]
//            lea     ebx, [eax * 4]
//            mov     ax, [esi + 36h]
//            mov     edi, [edi]
//            sar     ax, 1
//            movsx   edx, ax
//            imul    ebp, edx
//            mov     eax, ecx
//            sub     eax, ebp
//            mov[esi + 14h], eax
//            mov     eax, edi
//            mov     ebp, g_SineTable[ebx + 400h]
//            imul    ebp, edx
//            sub     eax, ebp
//            mov[esi + 18h], eax
//            mov     eax, g_SineTable[ebx]
//            imul    eax, edx
//            fld     dword ptr[esi + 190h]
//            fmul    flt_4B9A4C
//            add     eax, ecx
//            fld     dword ptr[esi + 194h]
//            fmul    flt_4B9A4C
//            mov[esi + 0A7h], eax
//            mov     eax, g_SineTable[ebx + 400h]
//            fxch    st(1)
//            fstp    dword ptr[esi + 190h]
//            fstp    dword ptr[esi + 194h]
//            imul    eax, edx
//            add     eax, edi
//            pop     ebp
//            pop     edi
//            mov[esi + 0ABh], eax
//            pop     esi
//            pop     ebx
//            add     esp, 4
//            retn
//    }
//}
void Vehicle_SyncTransformAndMatrix(VehicleEntityMaster* pVehicle)
{
    int32_t x;
    int32_t y;
    RenderState* phys;

    phys = &pVehicle->physics_state;
    if (!pVehicle->airborne_frame_counter)
    {
        pVehicle->cached_last_pos_x = phys->worldX;
        pVehicle->cached_last_pos_y = pVehicle->physics_state.worldY;
        pVehicle->cached_last_pos_z = pVehicle->physics_state.worldZ;
        pVehicle->visualHeadingAngle = pVehicle->physics_state.angle;
        pVehicle->transform_node.origin.x = pVehicle->cached_last_pos_x * 0.000015258789f;
        pVehicle->transform_node.origin.y = pVehicle->cached_last_pos_y * 0.000015258789f;
        Tansform_RotateAndTranslate2D(&pVehicle->transform_node);
        pVehicle->transform_node.rotationAngle = -(pVehicle->physics_state.angle * g_HeadingToRadianScale);
        Vehicle_SyncPhysicsToRenderSnapshot(pVehicle);
    }
    else
    {
        pVehicle->visualHeadingAngle = pVehicle->physics_state.angle;
        pVehicle->cached_last_pos_x = phys->worldX;
        pVehicle->cached_last_pos_y = pVehicle->physics_state.worldY;
        pVehicle->transform_node.origin.x = pVehicle->cached_last_pos_x * 0.000015258789f;
        pVehicle->transform_node.origin.y = pVehicle->cached_last_pos_y * 0.000015258789f;
        Tansform_RotateAndTranslate2D(&pVehicle->transform_node);
        pVehicle->transform_node.rotationAngle = -(pVehicle->physics_state.angle * g_HeadingToRadianScale);
    }
    x = phys->worldX;
    y = pVehicle->physics_state.worldY;
    pVehicle->front_axle_pos_x = x - g_SineTable[pVehicle->physics_state.angle] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
    pVehicle->front_axle_pos_y = y - g_SineTable[pVehicle->physics_state.angle + 256] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
    pVehicle->rear_axle_pos_x = x + g_SineTable[pVehicle->physics_state.angle] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
    pVehicle->rear_axle_pos_y = y + g_SineTable[pVehicle->physics_state.angle + 256] * (int16_t)(pVehicle->wheelbase_total_length >> 1);
    pVehicle->transform_node.chassisVelocityOffset.x *= 0.5f;
    pVehicle->transform_node.chassisVelocityOffset.y *= 0.5f;
}

//----- (00492B30) --------------------------------------------------------
void Vehicle_CommitCachedPosition(VehicleEntityMaster* param_1) //100%
{
    int cached_last_pos_y; // eax
    int cached_last_pos_z; // edx
    float worldX; // st7
    float v4; // st6
    float v5; // st7
    int16_t visualHeadingAngle; // cx
    int16_t collision_filter_flags; // dx

    cached_last_pos_y = param_1->cached_last_pos_y;
    cached_last_pos_z = param_1->cached_last_pos_z;
    param_1->physics_state.worldX = param_1->cached_last_pos_x;
    worldX = (double)param_1->physics_state.worldX;
    param_1->physics_state.worldY = cached_last_pos_y;
    param_1->physics_state.worldZ = cached_last_pos_z;
    v4 = worldX * 0.000015258789f;
    v5 = param_1->physics_state.worldY * 0.000015258789f;
    param_1->transform_node.origin.x = v4;
    param_1->transform_node.origin.y = v5;
    Tansform_RotateAndTranslate2D(&param_1->transform_node);
    visualHeadingAngle = param_1->visualHeadingAngle;
    if (param_1->physics_state.angle != visualHeadingAngle && g_BypassHeadingInterpolation != -1)
        param_1->transform_node.rotationAngle = -(visualHeadingAngle * g_HeadingToRadianScale);
    collision_filter_flags = param_1->collision_filter_flags;
    param_1->physics_state.angle = visualHeadingAngle;
    Collision_BuildBoundingMatrix(
        param_1->physics_state.worldX,
        param_1->physics_state.worldY,
        param_1->physics_state.worldZ,
        param_1->chassis_half_width,
        param_1->chassis_half_length,
        visualHeadingAngle,
        collision_filter_flags,
        &param_1->collision_snapshot);
    Vehicle_UpdateCollisionSnapshot(param_1);
}

//----- (00492C20) --------------------------------------------------------

//extern float flt_4B9A48 = 0.000015258789f;
//__declspec(naked) void Vehicle_BacktrackCollisionContact(VehicleEntityMaster* pVehicle)
//{
//    __asm {
//        sub     esp, 60h
//        push    ebx
//        push    esi
//        xor bx, bx
//        push    edi
//        xor cx, cx
//        push    ebp
//        xor bp, bp
//        xor edi, edi
//        mov     word ptr[esp + 22h], di; var_4E
//        mov     esi, [esp + 74h]; pVehicle
//        mov     word ptr[esp + 1Ah], di; var_56
//        mov     eax, [esi + 23Ch]
//        sar     eax, 10h
//        mov[esp + 1Eh], ax; var_52
//        mov     eax, [esi + 240h]
//        sar     eax, 10h
//        mov     dx, [esi + 252h]
//        mov[esp + 20h], ax; var_50
//        mov     eax, [esi + 244h]
//        sar     eax, 10h
//        mov[esp + 14h], ax; var_5C
//        mov     eax, [esi + 212h]
//        sar     eax, 10h
//        mov[esp + 1Ch], dx; angle
//        mov     dx, [esi + 21Eh]
//        mov[esp + 16h], ax; var_5A
//        mov     eax, [esi + 216h]
//        sar     eax, 10h
//        mov[esp + 18h], ax; var_58
//        mov[esp + 12h], dx; var_5E
//        movsx   eax, word ptr[esp + 16h]; var_5A
//        movsx   edx, word ptr[esp + 1Eh]; var_52
//        sub     eax, edx
//        cdq
//        xor eax, edx
//        sub     eax, edx
//        cmp     eax, 1
//        jg      loc_492CE3
//        movsx   eax, word ptr[esp + 18h]; var_58
//        movsx   edx, word ptr[esp + 20h]; var_50
//        sub     eax, edx
//        cdq
//        xor eax, edx
//        sub     eax, edx
//        cmp     eax, 1
//        jg      loc_492CE3
//        mov     di, [esp + 1Eh]; var_52
//        mov     ax, [esp + 20h]; var_50
//        mov     bx, [esp + 1Ch]; angle
//        mov[esp + 22h], ax; var_4E
//        jmp     loc_492F74
//
//        loc_492CE3 :
//        movsx   eax, cx
//            test    eax, eax
//            jz      loc_492D06
//            cmp     eax, 1
//            jz      loc_492D0C
//            cmp     eax, 2
//            jz      loc_492D22
//            push    eax; contextPointer
//            push    1CBh; subErrorCode
//            push    0FFFFFFB6h; errorCode
//            call    sys_FatalEngineError
//            add     esp, 0Ch
//            jmp     loc_492D36
//
//            loc_492D06 :
//        mov     bp, 0FFFFh
//            jmp     loc_492D36
//
//            loc_492D0C :
//        mov     ax, [esp + 22h]; var_4E
//            mov[esp + 16h], di; var_5A
//            mov[esp + 18h], ax; var_58
//            mov[esp + 12h], bx; var_5E
//            jmp     loc_492D36
//
//            loc_492D22 :
//        mov     ax, [esp + 22h]; var_4E
//            mov[esp + 1Eh], di; var_52
//            mov[esp + 20h], ax; var_50
//            mov[esp + 1Ch], bx; angle
//
//            loc_492D36 :
//        movsx   ecx, word ptr[esp + 16h]; var_5A
//            movsx   edi, word ptr[esp + 1Eh]; var_52
//            mov     eax, ecx
//            sub     eax, edi
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            mov[esp + 24h], eax; var_4C
//            cmp     eax, 1
//            jg      loc_492D59
//            mov     di, [esp + 1Eh]; var_52
//            jmp     loc_492D5D
//
//            loc_492D59 :
//        add     edi, ecx
//            sar     edi, 1
//
//            loc_492D5D :
//            movsx   ebx, word ptr[esp + 18h]; var_58
//            movsx   ecx, word ptr[esp + 20h]; var_50
//            mov     eax, ebx
//            sub     eax, ecx
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            mov[esp + 28h], eax; var_48
//            cmp     eax, 1
//            jg      loc_492D80
//            mov     ax, [esp + 20h]; var_50
//            jmp     loc_492D85
//
//            loc_492D80 :
//        lea     eax, [ecx + ebx]
//            sar     eax, 1
//
//            loc_492D85 :
//            movsx   ebx, word ptr[esp + 12h]; var_5E
//            movsx   ecx, word ptr[esp + 1Ch]; angle
//            mov[esp + 22h], ax; var_4E
//            mov     eax, ebx
//            sub     eax, ecx
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            cmp     eax, 1
//            jg      loc_492DA9
//            mov     bx, [esp + 1Ch]; angle
//            jmp     loc_492DDE
//
//            loc_492DA9 :
//        lea     eax, [ecx + 200h]
//            cmp     eax, ebx
//            jl      loc_492DC3
//            lea     eax, [ecx - 200h]
//            cmp     eax, ebx
//            jg      loc_492DC3
//            add     ebx, ecx
//            sar     ebx, 1
//            jmp     loc_492DDE
//
//            loc_492DC3 :
//        lea     eax, [ecx + ebx]
//            add     eax, 400h
//            sar     eax, 1
//            cdq
//            xor eax, edx
//            sub     eax, edx
//            and eax, 3FFh
//            xor eax, edx
//            sub     eax, edx
//            mov     bx, ax
//
//            loc_492DDE :
//        cmp     bp, 0FFFFh
//            jnz     loc_492DFA
//            mov     eax, [esp + 24h]; var_4C
//            cmp     eax, 1
//            jg      loc_492DFA
//            mov     eax, [esp + 28h]; var_48
//            cmp     eax, 1
//            jle     loc_492F59
//
//            loc_492DFA :
//        mov     cx, [esi + 30h]
//            lea     eax, [esp + 2Ch]; pBox
//            mov     dx, [esi + 8Ch]
//            push    eax; pBox
//            mov     ax, [esi + 8Ah]
//            push    ecx; filterFlags
//            push    ebx; angle
//            push    edx; halfLength
//            push    eax; halfWidth
//            movsx   eax, word ptr[esp + 28h]; var_5C(+20h for 5 pushes)
//            shl     eax, 10h
//            push    eax; centerZ
//            movsx   eax, word ptr[esp + 3Ah]; var_4E(+24h for 6 pushes)
//            shl     eax, 10h
//            push    eax; centerY
//            movsx   eax, di
//            shl     eax, 10h
//            push    eax; centerX
//            call    Collision_BuildBoundingMatrix
//            movsx   eax, g_BypassHeadingInterpolation
//            add     esp, 20h
//            sub     eax, 2
//            cmp     eax, 0Ah
//            ja      def_492E49
//
//            ; Inline Jump Dispatcher(Replaces MASM dd offset table)
//            cmp     eax, 0
//            jz      loc_492E50
//            cmp     eax, 1
//            jz      loc_492E62
//            cmp     eax, 2
//            jz      loc_492F25
//            cmp     eax, 4
//            jz      loc_492E73
//            cmp     eax, 6
//            jz      loc_492E88
//            cmp     eax, 7
//            jz      loc_492E9D
//            cmp     eax, 8
//            jz      loc_492EB9
//            cmp     eax, 9
//            jz      loc_492EDD
//            cmp     eax, 10
//            jz      loc_492EF7
//            jmp     def_492E49
//
//            loc_492E50 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    eax; a1
//            call    Collision_CheckBuildingBlockIntersection
//            add     esp, 4
//            jmp     loc_492F34
//
//            loc_492E62 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    0; checkPartialWalls
//            push    eax; param_1
//            call    Collision_CheckMapObjectIntersection
//            jmp     loc_492F31
//
//            loc_492E73 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    esi; pVehicle
//            push    6; collisionPhase
//            push    eax; pBBox
//            call    Collision_CheckDynamicEntityIntersections
//            add     esp, 0Ch
//            jmp     loc_492F34
//
//            loc_492E88 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    esi; pVehicle
//            push    6; collisionPhase
//            push    eax; pBBox
//            call    Collision_CheckDynamicEntityIntersections
//            add     esp, 0Ch
//            jmp     loc_492F34
//
//            loc_492E9D :
//        lea     eax, [esp + 2Ch]; pBox
//            push    eax; a1
//            call    Collision_CheckBuildingBlockIntersection
//            mov     bp, ax
//            add     esp, 4
//            cmp     bp, 0FFFFh
//            jnz     def_492E49
//            jmp     loc_492F25
//
//            loc_492EB9 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    eax; a1
//            call    Collision_CheckBuildingBlockIntersection
//            mov     bp, ax
//            add     esp, 4
//            cmp     bp, 0FFFFh
//            jnz     def_492E49
//            lea     eax, [esp + 2Ch]; pBox
//            push    0; checkPartialWalls
//            push    eax; param_1
//            call    Collision_CheckMapObjectIntersection
//            jmp     loc_492F31
//
//            loc_492EDD :
//        lea     eax, [esp + 2Ch]; pBox
//            push    0; checkPartialWalls
//            push    eax; param_1
//            call    Collision_CheckMapObjectIntersection
//            mov     bp, ax
//            add     esp, 8
//            cmp     bp, 0FFFFh
//            jnz     def_492E49
//            jmp     loc_492F25
//
//            loc_492EF7 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    eax; a1
//            call    Collision_CheckBuildingBlockIntersection
//            mov     bp, ax
//            add     esp, 4
//            cmp     bp, 0FFFFh
//            jnz     def_492E49
//            lea     eax, [esp + 2Ch]; pBox
//            push    0; checkPartialWalls
//            push    eax; param_1
//            call    Collision_CheckMapObjectIntersection
//            mov     bp, ax
//            add     esp, 8
//            cmp     bp, 0FFFFh
//            jnz     def_492E49
//
//            loc_492F25 :
//        lea     eax, [esp + 2Ch]; pBox
//            push    1; checkSpecialFeatures
//            push    eax; pEntityFootprint
//            call    Collision_TestFootprintAgainstWalls
//
//            loc_492F31 :
//        add     esp, 8
//
//            loc_492F34 :
//            mov     bp, ax
//
//            def_492E49 :
//        lea     eax, [ebp + 1]
//            mov     ecx, 2
//            cmp     ax, 1
//            adc     ecx, 0FFFFFFFFh
//            inc     word ptr[esp + 1Ah]; var_56
//            cmp     word ptr[esp + 1Ah], 8; var_56
//            jl      loc_492CE3
//            jmp     loc_492F74
//
//            loc_492F59 :
//        mov     word ptr[esp + 1Ah], 9; var_56
//            mov     di, [esp + 1Eh]; var_52
//            mov     ax, [esp + 20h]; var_50
//            mov     bx, [esp + 1Ch]; angle
//            mov[esp + 22h], ax; var_4E
//
//            loc_492F74 :
//        cmp     word ptr[esp + 1Ah], 8; var_56
//            jz      loc_492FDA
//            movsx   edx, di
//            mov     eax, [esi + 23Ch]
//            sar     eax, 10h
//            cmp     eax, edx
//            jnz     loc_492FA7
//            movsx   ecx, word ptr[esp + 22h]; var_4E
//            mov     eax, [esi + 240h]
//            sar     eax, 10h
//            cmp     eax, ecx
//            jnz     loc_492FA7
//            cmp[esi + 252h], bx
//            jz      loc_492FDA
//
//            loc_492FA7 :
//        shl     edx, 10h
//            lea     edi, [esi + 21Ah]
//            movsx   eax, word ptr[esp + 22h]; var_4E
//            mov[esi + 21Eh], bx
//            mov[esi + 212h], edx
//            shl     eax, 10h
//            mov[esi + 216h], eax
//            movsx   eax, word ptr[esp + 14h]; var_5C
//            shl     eax, 10h
//            mov[edi], eax
//            jmp     loc_493064
//
//            loc_492FDA :
//        mov     ecx, [esi + 23Ch]
//            mov     edx, [esi + 240h]
//            mov     bx, [esi + 252h]
//            lea     edi, [esi + 21Ah]
//            mov[esi + 21Eh], bx
//            mov     eax, [esi + 244h]
//            mov[esi + 212h], ecx
//            mov[esi + 216h], edx
//            fild    dword ptr[esi + 212h]
//            fild    dword ptr[esi + 216h]
//            fxch    st(1)
//            fmul    flt_4B9A48
//            fxch    st(1)
//            fmul    flt_4B9A48
//            lea     ecx, [esi + 184h]
//            mov[edi], eax
//            fxch    st(1)
//            fstp    dword ptr[esi + 19Ch]
//            fstp    dword ptr[esi + 1A0h]
//            push    ecx; param_1
//            call    Tansform_RotateAndTranslate2D
//            movsx   eax, word ptr[esi + 252h]
//            mov[esp + 28h], eax; var_4C(+4 for 1 push)
//            add     esp, 4
//            fild    dword ptr[esp + 24h]; var_4C
//            fmul    g_HeadingToRadianScale
//            fchs
//            fstp    dword ptr[esi + 18Ch]
//
//            loc_493064:
//        mov     cx, [esi + 30h]
//            lea     eax, [esi + 1CEh]
//            mov     dx, [esi + 21Eh]
//            push    eax; pBox
//            mov     ax, [esi + 8Ch]
//            push    ecx; filterFlags
//            mov     cx, [esi + 8Ah]
//            push    edx; angle
//            push    eax; halfLength
//            mov     edx, [edi]
//            push    ecx; halfWidth
//            mov     eax, [esi + 216h]
//            push    edx; centerZ
//            mov     ecx, [esi + 212h]
//            push    eax; centerY
//            push    ecx; centerX
//            call    Collision_BuildBoundingMatrix
//            movsx   ecx, word ptr[esi + 21Eh]
//            mov[esp + 4Ch], ecx; pBox.corner_x(+20h for 8 pushes)
//            add     esp, 20h
//            fild    dword ptr[esp + 2Ch]; pBox.corner_x
//            pop     ebp
//            pop     edi
//            fmul    g_HeadingToRadianScale
//            fchs
//            fstp    dword ptr[esi + 18Ch]
//            pop     esi
//            pop     ebx
//            add     esp, 60h
//            retn
//    }
//}
//
void Vehicle_BacktrackCollisionContact(VehicleEntityMaster* pVehicle)
{
    int16_t hitAngle;
    int16_t hitX;
    int16_t hitY;
    int16_t hitZ;
    int16_t safeX;
    int16_t safeY;
    int16_t safeAngle;
    int16_t midX;
    int16_t midY;
    int16_t blocker;
    int16_t step;
    int16_t midAngle;
    int16_t iterations;
    int32_t deltaX;
    int32_t deltaY;
    CollisionFootprint3D box;

    midAngle = 0;
    step = 0;
    blocker = 0;
    midX = 0;
    midY = 0;
    iterations = 0;
    hitX = pVehicle->physics_state.worldX >> 16;
    hitY = pVehicle->physics_state.worldY >> 16;
    hitZ = pVehicle->physics_state.worldZ >> 16;
    hitAngle = pVehicle->physics_state.angle;
    safeX = pVehicle->cached_last_pos_x >> 16;
    safeY = pVehicle->cached_last_pos_y >> 16;
    safeAngle = pVehicle->visualHeadingAngle;
    if (abs(safeX - hitX) > 1 || abs(safeY - hitY) > 1)
    {
        for (;;)
        {
            switch (step)
            {
            case 0:
                blocker = -1;
                break;
            case 1:
                safeX = midX;
                safeY = midY;
                safeAngle = midAngle;
                break;
            case 2:
                hitX = midX;
                hitY = midY;
                hitAngle = midAngle;
                break;
            default:
                sys_FatalEngineError(ERR_INVALID_CASE, 459, step);
                break;
            }
            deltaX = abs(safeX - hitX);
            if (deltaX <= 1)
                midX = hitX;
            else
                midX = (safeX + hitX) >> 1;
            deltaY = abs(safeY - hitY);
            if (deltaY <= 1)
                midY = hitY;
            else
                midY = (hitY + safeY) >> 1;
            if (abs(safeAngle - hitAngle) <= 1)
            {
                midAngle = hitAngle;
            }
            else if (hitAngle + 512 < safeAngle || hitAngle - 512 > safeAngle)
            {
                midAngle = ((hitAngle + safeAngle + 1024) >> 1) % 1024;
            }
            else
            {
                midAngle = (hitAngle + safeAngle) >> 1;
            }
            if (blocker == -1 && deltaX <= 1 && deltaY <= 1)
            {
                iterations = 9;
                midX = hitX;
                midAngle = hitAngle;
                midY = hitY;
                break;
            }
            Collision_BuildBoundingMatrix(
                midX << 16,
                midY << 16,
                hitZ << 16,
                pVehicle->chassis_half_width,
                pVehicle->chassis_half_length,
                midAngle,
                pVehicle->collision_filter_flags,
                &box);
            switch (g_BypassHeadingInterpolation)
            {
            case 2:
                blocker = Collision_CheckBuildingBlockIntersection(&box);
                break;
            case 3:
                blocker = Collision_CheckMapObjectIntersection(&box, 0);
                break;
            case 4:
                blocker = Collision_TestFootprintAgainstWalls(&box, 1);
                break;
            case 6:
                blocker = Collision_CheckDynamicEntityIntersections(&box, 6, pVehicle);
                break;
            case 8:
                blocker = Collision_CheckDynamicEntityIntersections(&box, 6, pVehicle);
                break;
            case 9:
                blocker = Collision_CheckBuildingBlockIntersection(&box);
                if (blocker == -1)
                    blocker = Collision_TestFootprintAgainstWalls(&box, 1);
                break;
            case 10:
                blocker = Collision_CheckBuildingBlockIntersection(&box);
                if (blocker == -1)
                    blocker = Collision_CheckMapObjectIntersection(&box, 0);
                break;
            case 11:
                blocker = Collision_CheckMapObjectIntersection(&box, 0);
                if (blocker == -1)
                    blocker = Collision_TestFootprintAgainstWalls(&box, 1);
                break;
            case 12:
                blocker = Collision_CheckBuildingBlockIntersection(&box);
                if (blocker == -1)
                {
                    blocker = Collision_CheckMapObjectIntersection(&box, 0);
                    if (blocker == -1)
                        blocker = Collision_TestFootprintAgainstWalls(&box, 1);
                }
                break;
            }
            step = (blocker == -1) ? 2 : 1;
            if (++iterations >= 8)
                break;
        }
    }
    else
    {
        midX = hitX;
        midY = hitY;
        midAngle = hitAngle;
    }
    if (iterations != 8
        && (pVehicle->physics_state.worldX >> 16 != midX
            || pVehicle->physics_state.worldY >> 16 != midY
            || pVehicle->physics_state.angle != midAngle))
    {
        pVehicle->visualHeadingAngle = midAngle;
        pVehicle->cached_last_pos_x = midX << 16;
        pVehicle->cached_last_pos_y = midY << 16;
        pVehicle->cached_last_pos_z = hitZ << 16;
    }
    else
    {
        pVehicle->visualHeadingAngle = pVehicle->physics_state.angle;
        pVehicle->cached_last_pos_x = pVehicle->physics_state.worldX;
        pVehicle->cached_last_pos_y = pVehicle->physics_state.worldY;
        pVehicle->cached_last_pos_z = pVehicle->physics_state.worldZ;
        pVehicle->transform_node.origin.x = pVehicle->cached_last_pos_x * 0.000015258789f;
        pVehicle->transform_node.origin.y = pVehicle->cached_last_pos_y * 0.000015258789f;
        Tansform_RotateAndTranslate2D(&pVehicle->transform_node);
        pVehicle->transform_node.rotationAngle = -(pVehicle->physics_state.angle * g_HeadingToRadianScale);
    }
    Collision_BuildBoundingMatrix(
        pVehicle->cached_last_pos_x,
        pVehicle->cached_last_pos_y,
        pVehicle->cached_last_pos_z,
        pVehicle->chassis_half_width,
        pVehicle->chassis_half_length,
        pVehicle->visualHeadingAngle,
        pVehicle->collision_filter_flags,
        &pVehicle->collision_snapshot);
    pVehicle->transform_node.rotationAngle = -(pVehicle->visualHeadingAngle * g_HeadingToRadianScale);
}

//----- (00493100) --------------------------------------------------------
void Vehicle_PlaySmashSfx(VehicleEntityMaster* a1)
{
    int16_t speed;

    speed = a1->currentVelocitySigned;
    if (speed > 16)
        Audio_PlaySpatialWorldSFX_IfInitialized(a1->physics_state.worldX, a1->physics_state.worldY, a1->physics_state.worldZ, 8);
    else if (speed > 6)
        Audio_PlaySpatialWorldSFX_IfInitialized(a1->physics_state.worldX, a1->physics_state.worldY, a1->physics_state.worldZ, 7);
    else
        Audio_PlaySpatialWorldSFX_IfInitialized(a1->physics_state.worldX, a1->physics_state.worldY, a1->physics_state.worldZ, 6);
}

//----- (00493180) --------------------------------------------------------
void Vehicle_InitializeRuntimeState(int16_t vehicleId)
{
    struct car_info_struct* pCarStaticData; // edx
    VehicleEntityMaster* v2; // esi
    int16_t* p_max_speed; // ecx
    int16_t model_id;
    int32_t worldZ; // ecx
    int32_t v7; // ecx

#ifdef ATG_ENHANCEMENTS
    /* Gta_61.exe 0040BEAA: clears its leading drive-by DWORD. */
    Campaign_ResetVehicleDriveBy(vehicleId);
#endif
    v2 = &g_VehicleEntryPool[vehicleId];
    pCarStaticData = v2->pCarStaticData;

    v2->baseAccelerationRate = pCarStaticData->acceleration;
    v2->braking = pCarStaticData->braking;

    p_max_speed = &v2->max_speed;

    if (v2->model_id == 4)
        *p_max_speed = 60;
    else
        *p_max_speed = pCarStaticData->max_speed;

    v2->min_speed = pCarStaticData->min_speed;
    v2->sprite_number = pCarStaticData->spr_num;
    v2->door_rpx = pCarStaticData->door[0].rpx;
    v2->door_rpy = pCarStaticData->door[0].rpy;
    v2->car_vtype = pCarStaticData->vtype;
    v2->wheelbase_total_length = -pCarStaticData->height;
    v2->width = pCarStaticData->width;
    v2->collision_filter_flags = pCarStaticData->depth;
    v2->chassis_half_length = pCarStaticData->height >> 1;
    v2->chassis_half_width = v2->width >> 1;
    v2->ground_elevation_baseline = 0x20000;
    v2->status = VEHICLE_STATUS_INITIALIZED;
    v2->field31_0x86 = 0;
    v2->doorAnimFrame = 0;
    v2->craneLiftHeight = 0;
    v2->wreckExplosionDelayTimer = 0;
    v2->airborne_frame_counter = 0;
    v2->spawnAIPhase = 0;
    v2->bombDetonationTimer = 0;
    v2->physics_state.groundZ = v2->physics_state.worldZ;
    v2->is_engine_burning = 0;
    v2->front_wheel_angle = v2->physics_state.angle;
    v2->is_horn_audio_active = 0;
    v2->field61_0xc7 = 0;
    v2->childAttachmentObject1 = 0;
    v2->rear_wheel_angle = v2->physics_state.angle;
    v2->childAttachmentObject2 = 0;
    v2->aiLookaheadStep = 1;
    v2->field119_0x121 = 1;
    v2->steering_correction_rate = 0;
    v2->ai_lane_steering_state = 0;
    v2->attachedChildCount = 0;
    v2->sim_table_index = v2->vehicle_id;
    v2->skid_friction_coefficient = 0;
    v2->is_auto_aligning = 0;
    v2->motorcycle_drift_offset = 0;
    v2->bIsMissionCritical = 0;
    v2->scriptControlState = 0;
    v2->waterImmersionState = 0;
    v2->fireProgressionStage = 0;
    v2->bForceSimActive = 0;
    v2->locked_lane_axis = 0;
    v2->trafficPacifierSpeedLimit = (*p_max_speed & 7) - 4;
    v2->braking_deceleration_limit = 6;
    v2->speedModifier = 0;
    v2->driverAIClass = VEHICLE_CONTROL_DIRECT;
    v2->skidmark_distance_counter = 100;
    v2->hasCollision = 1;
    v2->aiActionOverrideState = 0;
    v2->damagePercent = 0;
    v2->is_handbrake_active = 0;
    v2->target_lane_pixel_offset = 31;
    v2->traffic_light_state = -1;

    if (v2->model_id == 47)
        v2->ground_elevation_baseline = 0x10000;

    model_id = v2->model_id;
    // Written as if / else if to preserve evaluation order and avoid switch lowering
    if (model_id == 37)
    {
        v2->childAttachmentObject2 = GlobalObject_SpawnAttached(v2->vehicle_id, 1, 0, 0, 0x21u);
        v2->childAttachmentObject1 = GlobalObject_SpawnAttached(v2->childAttachmentObject2, 0, 0, 30, 0x22u);
        GlobalObject_SwapHeadWithNext();
        v2->attachmentClass = 0;
        v2->ground_elevation_baseline = 0x40000;
        v2->scriptControlState = 1;
    }
    else if (model_id == 19)
    {
        v2->attachmentClass = 1;
    }
    else if (model_id == 1)
    {
        v2->attachmentClass = 2;
    }
    else
    {
        v2->attachmentClass = 3;
        if (model_id != 43)
            v2->attachmentClass = 0;
    }

    worldZ = v2->physics_state.worldZ;

    if (g_WorldGridTileMapArray[0][v2->physics_state.worldY >> 22]
        [(v2->physics_state.worldX >> 22) + ((int32_t)(worldZ & 0xFFC0003F) >> 6)] > 0x7F)
    {
        v7 = worldZ - 0x400000;
        v2->physics_state.groundZ = v7;
        if (v7 < 0)
            v2->physics_state.groundZ = 1;
    }
    else
    {
        v2->physics_state.groundZ = worldZ - v2->ground_elevation_baseline;
    }

    v2->last_cardinal_axis = v2->binned_heading_axis;
    v2->baseSteeringLimit = 0;
    v2->wheel_rotation_odometer = 0;
    v2->rootVehicleId = v2->vehicle_id;
    v2->weaponCooldownTimer = 0;
    v2->attachmentAnimTimer = 0;
    v2->tireSlipCounter = 0;
    v2->gearShiftTimer = 0;
    v2->road_segment_id = -1;
    v2->hornAudioVariationId = -1;
    v2->is_horn_emitting = 0;
    v2->field149_0x14c = 0;
    v2->field150_0x150 = 0;
    v2->field151_0x154 = 0;
    v2->field152_0x158 = 0;
    v2->field153_0x15c = 0;
    v2->field154_0x160 = 0;
    v2->field155_0x164 = 0;
    v2->field156_0x168 = 0;
    v2->lateralDirection.x = 0.0;
    v2->lateralDirection.y = 0.0;
    v2->field159_0x174 = 0;
    v2->field160_0x178 = 0;
    v2->residual_impulse_magnitude = 0.0;
    v2->rotation_radians_orthogonal = 1.5707964;
    v2->is_sleeping_flag = 0;
    v2->isFootbrakePressed = 0;
    v2->isHandbrakePressed = 0;
    v2->throttleGearState = 1;
    v2->clamped_speed_snapshot = 0;
    v2->matrix_sync_flag = 0;
    v2->matrix_sync_flag_second = 0;
    v2->impulse_magnitude_x = 0.0;
    v2->impulse_magnitude_y = 0.0;
    v2->impulse_offset_x = 0.0;
    v2->impulse_offset_y = 0.0;
    v2->external_impulse_state = 0;
    v2->is_law_enforcement_lockable = 0;
}

//----- (004935A0) --------------------------------------------------------
void Vehicle_InitializeSimulatedState(
    int32_t initialX,
    int32_t initialY,
    int32_t initialZ,
    int16_t heading,
    int16_t carModelId,
    int16_t vehiclePoolIndex)
{
    VehicleEntityMaster* v6; // esi
    car_info_struct* v7; // ecx
    int16_t v9; // ax
    int16_t front_wheel_angle; // cx
    int16_t* p_binned_heading_axis; // edi
    int32_t TerrainHeightAt; // ecx
    int16_t v14; // bx
    VehicleEntityMaster* v15; // edi

    v6 = &g_VehicleEntryPool[vehiclePoolIndex];
#ifdef ATG_ENHANCEMENTS
    /* Host lifetime rule, not a 1961 match: clear the campaign's per-vehicle
       drive-by sidecar so a reused slot does not inherit the old flag. */
    Campaign_ResetVehicleDriveBy(vehiclePoolIndex);
#endif
    v7 = g_pCarInfoTableTrack[g_ModelToCarInfoLookup[carModelId]];

    v6->pCarStaticData = v7;
    v6->baseAccelerationRate = v7->acceleration;
    v6->braking = v7->braking;
    if (carModelId == 4)
        v6->max_speed = 60;
    else
        v6->max_speed = v7->max_speed;
    v6->hornAudioVariationId = -1;
    v6->is_horn_emitting = 0;
    v6->min_speed = v7->min_speed;
    v6->maxHealth = 100;
    v6->sprite_number = v7->spr_num;
    v6->door_rpx = v7->door[0].rpx;
    v6->despawn_countdown_timer = 0;
    v6->door_rpy = v7->door[0].rpy;
    v6->car_vtype = v7->vtype;
    v6->wheelbase_total_length = -v7->height;
    v6->width = v7->width;
    v6->scriptSpawned = 0;
    v6->collision_filter_flags = v7->depth;
    v6->chassis_half_length = v7->height >> 1;
    v6->field30_0x84 = 0;
    v6->chassis_half_width = v6->width >> 1;
    v6->brakeSquealTracker = 0;
    RenderState_Initialize(&v6->physics_state, initialX, initialY, initialZ, heading, v7->spr_num);
    PhysicsState_SetSpriteVramClut(&v6->physics_state, g_HardwareBaseClutPages + 12 * g_ModelToCarInfoLookup[carModelId]);

    v6->model_id = carModelId;
    if (carModelId != 47)
    {

        v6->ground_elevation_baseline = 0x30000;
        if (v6->model_id == 37)
            v6->ground_elevation_baseline = 0x40000;
    }
    else
    {
        v6->ground_elevation_baseline = 0x20000;
    }

    v6->status = VEHICLE_STATUS_INITIALIZED;
    v6->field31_0x86 = 0;
    v6->doorAnimFrame = 0;
    v6->craneLiftHeight = 0;
    v6->wreckExplosionDelayTimer = 0;
    v6->airborne_frame_counter = 0;
    v6->spawnAIPhase = 0;
    v6->bombDetonationTimer = 0;
    v6->physics_state.groundZ = v6->physics_state.worldZ;
    v6->vehicle_id = vehiclePoolIndex;
    v6->is_engine_burning = 0;
    v6->field53_0xb7 = 0;
    v6->accelAccumulator = 0;
    v6->currentVelocitySigned = 0;
    v6->front_wheel_angle = heading;
    v6->is_horn_audio_active = 0;
    v6->is_emergency_braking = 0;
    v6->field61_0xc7 = 0;
    v6->childAttachmentObject1 = 0;
    v6->rear_wheel_angle = heading;
    v6->current_applied_force = 0;
    v6->childAttachmentObject2 = 0;
    v6->aiLookaheadStep = 1;
    v6->field119_0x121 = 1;
    v6->steering_correction_rate = 0;
    v6->ai_lane_steering_state = 0;
    v6->attachedChildCount = 0;
    v6->sim_table_index = v6->vehicle_id;
    v6->currentDriverEntityHandle = -1;
    v6->skid_friction_coefficient = 0;
    v6->is_auto_aligning = 0;
    v6->motorcycle_drift_offset = 0;
    v6->bIsMissionCritical = 0;
    v6->scriptControlState = 0;
    if (carModelId == 37)
        v6->scriptControlState = 1;
    v6->waterImmersionState = 0;
    v6->fireProgressionStage = 0;
    v6->bForceSimActive = 0;
    v6->locked_lane_axis = 0;
    v6->trafficPacifierSpeedLimit = (v6->max_speed & 7) - 4;
    v6->braking_deceleration_limit = 6;
    v6->speedModifier = 0;
    v6->driverAIClass = VEHICLE_CONTROL_DIRECT;
    v6->skidmark_distance_counter = 100;
    v6->hasCollision = 1;
    v6->aiActionOverrideState = 0;
    v6->damagePercent = 0;
    v6->is_handbrake_active = 0;
    v6->target_lane_pixel_offset = 31;
    v6->traffic_light_state = -1;
    v6->front_axle_pos_x = initialX - g_SineTable[heading] * (v6->wheelbase_total_length >> 1);
    v6->front_axle_pos_y = initialY - g_SineTable[heading + 256] * (v6->wheelbase_total_length >> 1);
    v6->rear_axle_pos_x = initialX + g_SineTable[heading] * (v6->wheelbase_total_length >> 1);
    v6->rear_axle_pos_y = initialY + g_SineTable[heading + 256] * (v6->wheelbase_total_length >> 1);
    v6->spawnWorldX = initialX;
    v6->spawnWorldY = initialY;
    v6->spawnWorldZ = initialZ;
    v6->spawnHeading = heading;
    v6->scriptObjectType = -1;
    v6->is_input_locked = 0;
    v6->attacking_player_id = -1;
    v6->stateResetTimer = 0;
    if (carModelId == 37)
    {
        v9 = GlobalObject_SpawnAttached(v6->vehicle_id, 1, 0, 0, 0x21u);
        v6->childAttachmentObject2 = v9;
        v6->childAttachmentObject1 = GlobalObject_SpawnAttached(v9, 0, 0, 30, 0x22u);
        GlobalObject_SwapHeadWithNext();
        v6->attachmentClass = 0;
    }
    else if (carModelId == 19)
    {
        v6->attachmentClass = 1;
    }
    else if (carModelId == 1)
    {
        v6->attachmentClass = 2;
    }
    else
    {
        v6->attachmentClass = 3;
        if (carModelId != 43)
            v6->attachmentClass = 0;
    }
    front_wheel_angle = v6->front_wheel_angle;
    if (front_wheel_angle >= 896 || front_wheel_angle < 128)
    {
        p_binned_heading_axis = (int16_t*)&v6->binned_heading_axis;
        v6->binned_heading_axis = HEADING_SOUTH;
    }
    else if (front_wheel_angle < 640 || front_wheel_angle >= 896)
    {
        if (front_wheel_angle < 384 || front_wheel_angle >= 640)
        {
            p_binned_heading_axis = (int16_t*)&v6->binned_heading_axis;
            v6->binned_heading_axis = HEADING_EAST;
        }
        else
        {
            p_binned_heading_axis = (int16_t*)&v6->binned_heading_axis;
            v6->binned_heading_axis = HEADING_NORTH;
        }
    }
    else
    {
        p_binned_heading_axis = (int16_t*)&v6->binned_heading_axis;
        v6->binned_heading_axis = HEADING_WEST;
    }
    TerrainHeightAt = Map_GetTerrainHeightAt(v6->physics_state.worldX, v6->physics_state.worldY, v6->physics_state.worldZ);
    v6->physics_state.worldZ = TerrainHeightAt;
    if (g_WorldGridTileMapArray[TerrainHeightAt >> 22][v6->physics_state.worldY >> 22][v6->physics_state.worldX >> 22] > 0x7F)
    {
        v6->physics_state.groundZ = TerrainHeightAt - 0x400000;
        if (v6->physics_state.groundZ < 0)
            v6->physics_state.groundZ = 1;
    }
    else
    {
        v6->physics_state.groundZ = TerrainHeightAt - v6->ground_elevation_baseline;
    }
    v14 = 0;
    v6->last_cardinal_axis = *p_binned_heading_axis;
    v6->baseSteeringLimit = 0;
    v6->wheel_rotation_odometer = 0;
    v6->rootVehicleId = v6->vehicle_id;
    v6->weaponCooldownTimer = 0;
    v6->attachmentAnimTimer = 0;
    v6->tireSlipCounter = 0;
    v6->gearShiftTimer = 0;
    v6->road_segment_id = -1;
    v15 = &g_VehicleEntryPool[v6->vehicle_id];
    if (g_AmbientColorCycleCounter)
        v14 = (int8_t)g_AmbientColorCycleCounter + 6;
    PhysicsState_SetPaletteId(&v15->physics_state, v14);
    v15->palette_index = v14;
    if (++g_AmbientColorCycleCounter >= 7)
        g_AmbientColorCycleCounter = 0;
    SpatialGrid_RegisterObject(
        SPATIAL_TYPE_VEHICLE,
        vehiclePoolIndex,
        v6,
        &v6->physics_state,
        initialX,
        initialY);
    Collision_BuildBoundingMatrix(
        initialX,
        initialY,
        initialZ,
        v6->chassis_half_width,
        v6->chassis_half_length,
        v6->physics_state.angle,
        v6->collision_filter_flags,
        &v6->collision_snapshot);
    v6->cached_last_pos_x = initialX;
    v6->cached_last_pos_y = initialY;
    v6->cached_last_pos_z = initialZ;
    v6->visualHeadingAngle = heading;
    v6->field149_0x14c = 0;
    v6->field150_0x150 = 0;
    v6->field151_0x154 = 0;
    v6->field152_0x158 = 0;
    v6->field153_0x15c = 0;
    v6->field154_0x160 = 0;
    v6->field155_0x164 = 0;
    v6->field156_0x168 = 0;
    v6->lateralDirection.x = 0.0;
    v6->lateralDirection.y = 0.0;
    v6->field159_0x174 = 0;
    v6->field160_0x178 = 0;
    v6->residual_impulse_magnitude = 0.0;
    v6->rotation_radians_orthogonal = 1.5707964;
    v6->is_sleeping_flag = 0;
    v6->isFootbrakePressed = 0;
    v6->isHandbrakePressed = 0;
    v6->throttleGearState = 1;
    v6->clamped_speed_snapshot = 0;
    v6->matrix_sync_flag = 0;
    v6->matrix_sync_flag_second = 0;
    v6->impulse_magnitude_x = 0.0;
    v6->impulse_magnitude_y = 0.0;
    v6->impulse_offset_x = 0.0;
    v6->impulse_offset_y = 0.0;
    v6->external_impulse_state = 0;
    v6->is_law_enforcement_lockable = 0;
    v6->doors_locked = 0;
    v6->wheel_particle_timer_L = 0;
    v6->wheel_particle_timer_R = 0;
    Vehicle_UpdateRotationTransforms(v6->vehicle_id);
    Vehicle_UpdateGroundAlignment(v6);
    Vehicle_UpdateCollisionSnapshot(v6);
    v6->is_sleeping_flag = 0;
    v6->is_visible_to_player = 0;
    v6->previous_world_x = v6->physics_state.worldX;
    v6->previous_world_y = v6->physics_state.worldY;
    v6->tire_skid_intensity = 0.0;
}

//----- (00493CD0) --------------------------------------------------------
void Vehicle_ProcessHornBlastRadius(VehicleEntityMaster* param_1, int isPathBlocked)
{
    int16_t distance;
    SpatialGridLinkNode* node;
    int32_t x;
    int32_t y;

    switch (param_1->model_id)
    {
    case 4:
    case 5:
    case 42:
        switch (param_1->childAttachmentObject2)
        {
        case 0:
            if (param_1->model_id != 37)
            {
                if (!param_1->childAttachmentObject1)
                {
                    param_1->childAttachmentObject1 = 1;
                    param_1->attachmentAnimTimer = 0;
                }
                if (!param_1->childAttachmentObject2)
                    param_1->childAttachmentObject2 = 1;
            }
            break;
        case 1:
            if (isPathBlocked)
                param_1->childAttachmentObject2 = 2;
            break;
        case 2:
            if (!isPathBlocked)
                param_1->childAttachmentObject2 = 1;
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 460, param_1->childAttachmentObject2);
            break;
        }
        break;
    default:
        if (!isPathBlocked)
            param_1->is_horn_emitting = 0;
        else
            param_1->is_horn_emitting = 1;
        break;
    }
    for (distance = 1; distance < 6; distance++)
    {
        x = param_1->physics_state.worldX + ((distance * g_SineTable[param_1->front_wheel_angle]) << 6);
        y = param_1->physics_state.worldY + ((distance * g_SineTable[param_1->front_wheel_angle + 256]) << 6);
        node = SpatialGrid_QueryProximityArea_ForVehicle(param_1, x, y, 6u, param_1->vehicle_id);
        if (node)
            break;
        SetSpatialQueryMutexLockZero();
    }
    if (node)
        Vehicle_AI_ReactToPlayerHorn(node->pEntityStruct.pVehicle);
    SetSpatialQueryMutexLockZero();
}

//----- (00493E10) --------------------------------------------------------
void Vehicle_SetHornState(int16_t vehicleId, int32_t isKeyPressed)
{
    VehicleEntityMaster* vehicle;

    vehicle = &g_VehicleEntryPool[vehicleId];
    vehicle->is_horn_audio_active = isKeyPressed;
    if (vehicle->model_id != 37)
        Vehicle_ProcessHornBlastRadius(vehicle, isKeyPressed);
}

//----- (00493E50) --------------------------------------------------------
void Vehicle_ProcessSirenOrAlarmTrigger(int a1)
{
    VehicleEntityMaster* pVehicle;
    int32_t spawnAIPhase;

    pVehicle = &g_VehicleEntryPool[(int16_t)a1];
    pVehicle->attacking_player_id = Player_FindWithPedHandle(pVehicle->currentDriverEntityHandle);
    spawnAIPhase = pVehicle->spawnAIPhase;
    switch (spawnAIPhase)
    {
    case 1:
        pVehicle->spawnAIPhase = 2;
        break;
    case 3:
        Alarm_Register(1, 0, -a1);
        break;
    }
}

//----- (00493EC0) --------------------------------------------------------
void Vehicle_SetIsSlotActive(int16_t vehicleId, int16_t isActive)
{
    g_VehicleEntryPool[vehicleId].status = isActive;
}

//----- (00493EE0) --------------------------------------------------------
void Game_TrafficAndEntityInitializer()
{
    int16_t i;
    int16_t vehicleIndex;
#ifdef ATG_ENHANCEMENTS
    Campaign_ResetDriveBy(); /* Host campaign reset; no retail layout change. */
#endif

    for (i = 0; i < 100; ++i)
        g_ModelToCarInfoLookup[i] = -1;
    for (i = 0; i < 100; ++i)
    {
        if (g_StyleCarCount > i)
            g_ModelToCarInfoLookup[g_pCarInfoTableTrack[i]->model] = i;
    }
    g_ModelToCarInfoLookup[99] = 0;
    g_bSpecialModelFireEventActive = 0;
    g_NextAvailableTrafficId = 0;
    g_ModelToCarInfoLookup[98] = 8;
    for (vehicleIndex = 0; vehicleIndex < 400; ++vehicleIndex)
    {
        g_VehicleEntryPool[vehicleIndex].status = VEHICLE_STATUS_UNASSIGNED;
        g_VehicleEntryPool[vehicleIndex].entity_type = 0;
    }
    g_nScriptDamageThreshold = 10;
    g_AmbientColorCycleCounter = 0;
    g_CarWreckVariantToggle = 0;
    g_nVisibleVehicleCount = 0;
    Traffic_InitializePool();
}

//----- (00493FA0) --------------------------------------------------------
int Vehicle_GetNextAvailableId()
{
    return g_NextAvailableTrafficId;
}

//----- (00493FB0) --------------------------------------------------------
int16_t Collision_RaycastObstacleCheck(int worldX, int worldY, int worldZ, int16_t* selfIgnoreHandle)
{
    int16_t isClear;
    SpatialGridLinkNode* pNode;
    struct VehicleEntityMaster* pVehicle;

    isClear = 1;
    for (pNode = Collision_QuerySpatialGridNeighbors(worldX, worldY, worldZ, SPATIAL_TYPE_VEHICLE, *selfIgnoreHandle);
         pNode;
         pNode = pNode->pNextNode)
    {
        pVehicle = pNode->pEntityStruct.pVehicle;
        if (pVehicle->vehicle_id != *selfIgnoreHandle && pVehicle->currentVelocitySigned)
        {
            isClear = 0;
            break;
        }
    }
    SetSpatialQueryMutexLockZero();
    return isClear;
}

//----- (00494010) --------------------------------------------------------
int16_t Vehicle_IsPositionClearOfVehicles(int32_t worldX, int32_t worldY, int32_t worldZ, VehicleEntityMaster* pVehicle)
{
    int16_t v4; // si
    SpatialGridLinkNode* SpatialGridNeighbors; // ebx
    VehicleEntityMaster* v6; // eax

    v4 = 1;
    if (pVehicle->model_id != 47)
    {
        SpatialGridNeighbors = Collision_QuerySpatialGridNeighbors(
            worldX,
            worldY,
            worldZ,
            SPATIAL_TYPE_VEHICLE,
            pVehicle->vehicle_id);
        SetSpatialQueryMutexLockZero();
        for (; SpatialGridNeighbors; SpatialGridNeighbors = SpatialGridNeighbors->pNextNode)
        {
            v6 = SpatialGridNeighbors->pEntityStruct.pVehicle;
            if (v6->vehicle_id != pVehicle->vehicle_id)
            {
                v4 = 0;
                if (!v6->is_visible_to_player)
                    Traffic_ManagerTryDespawnVehicle(v6->vehicle_id);
                break;
            }
        }
    }
    return v4;
}

/* 004940C4 captures the signed driver handle before the entity pointer. */
static __inline int16_t Vehicle_GridDriverHandleInline(VehicleEntityMaster* vehicle)
{
    return vehicle->currentDriverEntityHandle;
}

//----- (00494080) --------------------------------------------------------
int16_t SpatialGrid_IsAreaClearOfVehicles(int32_t worldX, int32_t worldY, int32_t worldZ, VehicleEntityMaster* param_4)
{
    int16_t v4; // di
    SpatialGridLinkNode* SpatialGridNeighbors; // eax

    v4 = 1;
    SpatialGridNeighbors = Collision_QuerySpatialGridNeighbors(
        worldX,
        worldY,
        worldZ,
        SPATIAL_QUERY_ANY,
        param_4->vehicle_id);
    while (SpatialGridNeighbors)
    {
        if (SpatialGridNeighbors->entityType == SPATIAL_TYPE_VEHICLE)
        {
            if (SpatialGridNeighbors->pEntityStruct.pVehicle->vehicle_id != param_4->vehicle_id)
                v4 = 0;
        }
        else if (SpatialGridNeighbors->entityType == SPATIAL_TYPE_PED)
        {
            if (SpatialGridNeighbors->pEntityStruct.pVehicle->vehicle_id != Vehicle_GridDriverHandleInline(param_4))
                v4 = 0;
        }
        else
            v4 = 0;
        SpatialGridNeighbors = SpatialGridNeighbors->pNextNode;
    }
    SetSpatialQueryMutexLockZero();
    return v4;
}

static __inline int16_t Traffic_ResolveSpatialOverlapInline(int32_t targetX, int32_t targetY, VehicleEntityMaster* originVehicle)
{
    int16_t result;
    SpatialGridLinkNode* node;
    VehicleEntityMaster* nearbyVehicle;

    result = 1;
    if (originVehicle->model_id != 47)
    {
        node = SpatialGrid_QueryProximityArea_ForVehicle(originVehicle, targetX, targetY, 6u, originVehicle->vehicle_id);
        /* Retail tests the next link before advancing (jz exit; jmp top at 0x49412E). */
        while (node)
        {
            nearbyVehicle = node->pEntityStruct.pVehicle;
            if (nearbyVehicle->vehicle_id != originVehicle->vehicle_id)
            {
                result = 0;
                if (!nearbyVehicle->is_visible_to_player)
                    Traffic_ManagerTryDespawnVehicle(nearbyVehicle->vehicle_id);
                break;
            }
            if (!node->pNextNode)
                break;
            node = node->pNextNode;
        }
        SetSpatialQueryMutexLockZero();
    }
    return result;
}

//----- (004940F0) --------------------------------------------------------
int16_t Traffic_ResolveSpatialOverlap(int32_t targetX, int32_t targetY, VehicleEntityMaster* originVehicle)
{
    return Traffic_ResolveSpatialOverlapInline(targetX, targetY, originVehicle);
}

/* Inlined by both Entity_AllocatePoolSlot (0x494160) and Vehicle_SpawnSafeAtAbsoluteZ (0x494760). */
static __inline int32_t Vehicle_FindFreePoolSlotInline(void)
{
    int32_t index;
    int16_t* p_status;
    PedEntityStruct* driver;

    index = 0;
    p_status = &g_VehicleEntryPool[0].status;
    do
    {
        if (*p_status == VEHICLE_STATUS_UNASSIGNED && !*((uint8_t*)p_status + 296))
        {
            driver = Pedestrian_GetFromId(index + 200);
            if ((driver->persistenceTier == -1
                || (!driver->healthPercent && driver->activeState == PED_STATE_INACTIVE && driver->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C))
                && !Player_IsVehicleOccupied(index)
                && !Player_IsEnteringVehicle(index))
            {
                break;
            }
        }
        p_status = (int16_t*)((uint8_t*)p_status + sizeof(VehicleEntityMaster));
        ++index;
    } while (p_status < (int16_t*)((uint8_t*)&g_VehicleEntryPool[0].status + sizeof(g_VehicleEntryPool)));
    return index;
}

//----- (00494160) --------------------------------------------------------
int16_t Entity_AllocatePoolSlot(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t carModelId,
    int16_t aiEvasionState)
{
    int16_t slotIndex;
    int32_t v8; // edx
    uint8_t v9; // al
    uint16_t v10; // bx
    int16_t v11; // bp
    int32_t TerrainHeightAt; // eax
    int16_t v17; // [esp+10h] [ebp-4h]
    int16_t v18; // [esp+12h] [ebp-2h]

    slotIndex = Vehicle_FindFreePoolSlotInline();
    if (g_ModelToCarInfoLookup[carModelId] == -1)
        slotIndex = 400;

    v18 = -1;
    if (slotIndex < 400)
    {
        v8 = (worldY >> 22 << 8) + ((int32_t)(worldZ & 0xFFC0003F) >> 6);
        v9 = g_WorldGridTileMapArray[0][0][v8 + (worldX >> 22)] & 0x70;
        if (v9 == 32 || v9 == 96 || v9 == 112)
        {
            v10 = g_WorldGridTileMapArray[0][0][v8 + (worldX >> 22)] & 0xF;
            switch (v10)
            {
            case 1:
                v11 = 512;
                break;
            case 2:
                v11 = 0;
                break;
            case 4:
                v11 = 768;
                break;
            case 8:
                v11 = 256;
                break;
            default:
                v11 = -1;
                break;
            }
            if (v11 != -1)
            {
                TerrainHeightAt = Map_GetTerrainHeightAt(worldX, worldY, worldZ - 3932160);
                Vehicle_InitializeSimulatedState(worldX, worldY, TerrainHeightAt, v11, carModelId, slotIndex);
                /* Retail inlines Traffic_ResolveSpatialOverlap (0x4940F0) here. */
                v17 = Traffic_ResolveSpatialOverlapInline(worldX, worldY, &g_VehicleEntryPool[slotIndex]);
                if (v17)
                {
                    g_VehicleEntryPool[slotIndex].binned_heading_axis = v10;
                    g_VehicleEntryPool[slotIndex].entity_type = 1;
                    g_VehicleEntryPool[slotIndex].is_input_locked = 0;
                    g_VehicleEntryPool[slotIndex].attacking_player_id = -1;
                    g_VehicleEntryPool[slotIndex].childAttachmentObject1 = 0;
                    if (aiEvasionState == 1)
                    {
                        g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = slotIndex + 200;
                        Pedestrian_GetFromId(slotIndex + 200)->targetVehicleHandle = slotIndex;
                        g_VehicleEntryPool[slotIndex].scriptSpawned = 1;
                    }
                    else
                    {
                        g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = -1;
                    }
                    g_VehicleEntryPool[slotIndex].hasCollision = aiEvasionState;
                    Vehicle_SyncTransformAndMatrix(&g_VehicleEntryPool[slotIndex]);
                    if (g_NextAvailableTrafficId == slotIndex)
                        ++g_NextAvailableTrafficId;
                    v18 = slotIndex;
                }
                else
                {
                    Vehicle_Teardown(slotIndex);
                }
            }
        }
    }
    return v18;
}

//----- (00494400) --------------------------------------------------------
/* The fifth cdecl DWORD is present at the retail caller and is unused here. */
int16_t Entity_AllocatePoolMemory(int32_t initialX, int32_t initialY, int32_t initialZ, int16_t carModelId, int32_t unused)
{
    int32_t scanIndex; // esi
    int16_t slot;
    PedEntityStruct* driver; // eax
    int16_t result; // ax
    int32_t poolIndex; // ebp

    for (scanIndex = 0; scanIndex < MAX_VEHICLES; ++scanIndex)
    {
        if (g_VehicleEntryPool[scanIndex].status == VEHICLE_STATUS_UNASSIGNED && !g_VehicleEntryPool[scanIndex].entity_type)
        {
            driver = Pedestrian_GetFromId(scanIndex + 200);
            if ((driver->persistenceTier == -1
                || !driver->healthPercent && driver->activeState == PED_STATE_INACTIVE && driver->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C)
                && !Player_IsVehicleOccupied(scanIndex)
                && !Player_IsEnteringVehicle(scanIndex))
            {
                break;
            }
        }
    }
    slot = scanIndex;
    if (g_ModelToCarInfoLookup[carModelId] == -1)
        slot = 400;
    result = -1;
    if (slot < 400)
    {
        Vehicle_InitializeSimulatedState(initialX, initialY, initialZ, 0, carModelId, slot);
        g_VehicleEntryPool[slot].binned_heading_axis = HEADING_NORTH;
        poolIndex = slot;
        g_VehicleEntryPool[poolIndex].entity_type = 1;
        g_VehicleEntryPool[poolIndex].is_input_locked = 0;
        g_VehicleEntryPool[poolIndex].attacking_player_id = -1;
        g_VehicleEntryPool[poolIndex].childAttachmentObject1 = 0;
        g_VehicleEntryPool[poolIndex].currentDriverEntityHandle = slot + 200;
        Pedestrian_GetFromId(slot + 200)->targetVehicleHandle = slot;
        g_VehicleEntryPool[poolIndex].scriptSpawned = 1;
        g_VehicleEntryPool[poolIndex].hasCollision = 1;
        Vehicle_SyncTransformAndMatrix(&g_VehicleEntryPool[poolIndex]);
        if (g_NextAvailableTrafficId == poolIndex)
            ++g_NextAvailableTrafficId;
        result = slot;
    }
    return result;
}

//todo: needs objdiff
//----- (00494550) --------------------------------------------------------
int16_t Traffic_ScriptSpawnAmbientVehicleOnRoad(int32_t worldX, int32_t worldY, int32_t worldZ)
{
    int16_t* p_status;
    PedEntityStruct* driver;
    int16_t result;
    uint8_t tile;
    uint8_t tileType;
    uint16_t direction;
    int32_t x;
    int32_t poolIndex;
    int32_t y;
    int32_t index;
    int32_t terrainHeight;
    int16_t heading;

    index = 0;
    p_status = &g_VehicleEntryPool[0].status;
    do
    {
        if (*p_status == VEHICLE_STATUS_UNASSIGNED && !*((uint8_t*)p_status + 296))
        {
            driver = Pedestrian_GetFromId(index + PED_DRIVER_ID_OFFSET);
            if ((driver->persistenceTier == -1
                || (!driver->healthPercent && driver->activeState == PED_STATE_INACTIVE
                    && driver->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C))
                && !Player_IsVehicleOccupied(index)
                && !Player_IsEnteringVehicle(index))
                break;
        }
        p_status = (int16_t*)((uint8_t*)p_status + sizeof(VehicleEntityMaster));
        ++index;
    } while (p_status < (int16_t*)((uint8_t*)&g_VehicleEntryPool[0].status + sizeof(g_VehicleEntryPool)));

    result = -1;
    if ((int16_t)index < MAX_VEHICLES)
    {
        tile = g_WorldGridTileMapArray[worldZ - 1][worldY][worldX];
        tileType = tile & 0x70;
        if (tileType == 0x20 || tileType == 0x60 || tileType == 0x70)
        {
            direction = tile & 0xF;
            switch (direction)
            {
            case HEADING_NORTH:
                heading = 512;
                break;
            case HEADING_SOUTH:
                heading = 0;
                break;
            case HEADING_WEST:
                heading = 768;
                break;
            case HEADING_EAST:
                heading = 256;
                break;
            default:
                heading = -1;
                break;
            }
            if (heading != -1)
            {
                y = (worldY << 22) + 0x200000;
                x = (worldX << 22) + 0x200000;
                terrainHeight = Map_GetTerrainHeightAt(x, y, (worldZ << 22) - 0x3D0000);
                Vehicle_InitializeSimulatedState(x, y, terrainHeight, heading, 47, (int16_t)index);
                poolIndex = (int16_t)index;
                g_VehicleEntryPool[poolIndex].binned_heading_axis = direction;
                g_VehicleEntryPool[poolIndex].currentDriverEntityHandle = (int16_t)index + PED_DRIVER_ID_OFFSET;
                driver = Pedestrian_GetFromId((int16_t)index + PED_DRIVER_ID_OFFSET);
                driver->targetVehicleHandle = (int16_t)index;
                driver->healthPercent = 100;
                g_VehicleEntryPool[poolIndex].hasCollision = 1;
                g_VehicleEntryPool[poolIndex].driverAIClass = VEHICLE_CONTROL_PATH_TRACKING;
                g_VehicleEntryPool[poolIndex].braking_deceleration_limit = g_VehicleEntryPool[poolIndex].max_speed - 1;
                g_VehicleEntryPool[poolIndex].childAttachmentObject1 = 0;
                Vehicle_SyncTransformAndMatrix(&g_VehicleEntryPool[poolIndex]);
                if (g_NextAvailableTrafficId == poolIndex)
                    ++g_NextAvailableTrafficId;
                g_VehicleEntryPool[poolIndex].scriptSpawned = 1;
                result = (int16_t)index;
            }
        }
    }
    return result;
}


//----- (00494760) --------------------------------------------------------
uint16_t Vehicle_SpawnSafeAtAbsoluteZ(
    int32_t param_1,
    int32_t param_2,
    int32_t param_3,
    int16_t param_4,
    int16_t param_5,
    uint16_t param_6,
    uint8_t param_7)
{
    int16_t slotIndex;
    int32_t spawnX;
    int16_t isClear;
    int16_t hasDriver;
    VehicleEntityMaster* nextTrafficVehicle;
    PedEntityStruct* driver;
    uint16_t result;

    slotIndex = Vehicle_FindFreePoolSlotInline();
    if (g_ModelToCarInfoLookup[param_4] == -1)
        slotIndex = 400;

    result = -1;
    if (slotIndex < 400)
    {
        spawnX = param_1;
        nextTrafficVehicle = &g_VehicleEntryPool[g_NextAvailableTrafficId];
        isClear = Traffic_ResolveSpatialOverlapInline(spawnX, param_2, nextTrafficVehicle);
        if (isClear)
        {
            if (param_4 != 99)
                Vehicle_InitializeSimulatedState(spawnX, param_2, param_3, param_6, param_4, slotIndex);
            else
                Vehicle_InitializeSimulatedState(spawnX, param_2, param_3, param_6, 7, slotIndex);
            hasDriver = param_5;
            if (hasDriver == 1)
            {
                g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = slotIndex + 200;
                driver = Pedestrian_GetFromId(slotIndex + 200);
                driver->targetVehicleHandle = slotIndex;
                driver->healthPercent = 100;
            }
            else
            {
                g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = -1;
            }
            g_VehicleEntryPool[slotIndex].hasCollision = hasDriver;
            g_VehicleEntryPool[slotIndex].childAttachmentObject1 = 0;
            if (g_NextAvailableTrafficId == slotIndex)
                ++g_NextAvailableTrafficId;
            PhysicsState_SetPaletteId(&g_VehicleEntryPool[slotIndex].physics_state, param_7);
            result = slotIndex;
            g_VehicleEntryPool[slotIndex].palette_index = param_7;
        }
    }
    return result;
}


// TODO: diff me
//----- (00494950) --------------------------------------------------------
int16_t Vehicle_SpawnForcedOnGround(
    int32_t worldX,
    int32_t worldY,
    int32_t worldZ,
    int16_t modelId,
    int16_t linkTarget,
    uint16_t heading,
    uint8_t paletteId)
{
    int32_t index;
    int16_t slotIndex;
    int16_t* p_status;
    PedEntityStruct* driver;
    int16_t result;
    int32_t terrainHeight;
    int32_t poolIndex;
    int16_t model;

    index = 0;
    p_status = &g_VehicleEntryPool[0].status;
    do
    {
        if (*p_status == VEHICLE_STATUS_UNASSIGNED && !*((uint8_t*)p_status + 296))
        {
            driver = Pedestrian_GetFromId(index + PED_DRIVER_ID_OFFSET);
            if ((driver->persistenceTier == -1
                || (!driver->healthPercent && driver->activeState == PED_STATE_INACTIVE
                    && driver->ai_role != PED_AI_ROLE_SERVICE_ASSIGNED_0C))
                && !Player_IsVehicleOccupied(index)
                && !Player_IsEnteringVehicle(index))
                break;
        }
        p_status = (int16_t*)((uint8_t*)p_status + sizeof(VehicleEntityMaster));
        ++index;
    } while (p_status < (int16_t*)((uint8_t*)&g_VehicleEntryPool[0].status + sizeof(g_VehicleEntryPool)));

    slotIndex = index;
    if (g_ModelToCarInfoLookup[modelId] == -1)
        slotIndex = MAX_VEHICLES;
    result = -1;
    if (slotIndex < MAX_VEHICLES)
    {
        terrainHeight = Map_GetTerrainHeightAt(worldX, worldY, worldZ);
        if (modelId != 99)
            Vehicle_InitializeSimulatedState(worldX, worldY, terrainHeight, heading, modelId, slotIndex);
        else
            Vehicle_InitializeSimulatedState(worldX, worldY, terrainHeight, heading, 7, slotIndex);
        poolIndex = slotIndex;
        if (linkTarget == 1)
        {
            g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = slotIndex + PED_DRIVER_ID_OFFSET;
            driver = Pedestrian_GetFromId(slotIndex + PED_DRIVER_ID_OFFSET);
            driver->targetVehicleHandle = slotIndex;
            driver->healthPercent = 100;
        }
        else
        {
            g_VehicleEntryPool[slotIndex].currentDriverEntityHandle = -1;
        }
        g_VehicleEntryPool[slotIndex].hasCollision = linkTarget;
        model = g_VehicleEntryPool[slotIndex].model_id;
        if (model != 37 && model != 42)
            g_VehicleEntryPool[slotIndex].childAttachmentObject1 = 0;
        Vehicle_SyncTransformAndMatrix(&g_VehicleEntryPool[poolIndex]);
        if (g_NextAvailableTrafficId == slotIndex)
            ++g_NextAvailableTrafficId;
        PhysicsState_SetPaletteId(&g_VehicleEntryPool[poolIndex].physics_state, paletteId);
        g_VehicleEntryPool[slotIndex].palette_index = paletteId;
        result = slotIndex;
    }
    return result;
}

/* Retail 00494AEE-00494B56 and 00494BD4-00494C3C inline this allocator. */
static __inline int16_t Vehicle_InitializeWreckSlotInline(int32_t worldX, int32_t worldY, int32_t worldZ, int16_t angle, int16_t modelId)
{
    int16_t slot = 0;
    if (g_NextAvailableTrafficId)
    {
        do
        {
            if (g_VehicleEntryPool[slot].status == VEHICLE_STATUS_UNASSIGNED)
                break;
            ++slot;
        } while (slot < MAX_VEHICLES);
    }
    Vehicle_InitializeSimulatedState(worldX, worldY, worldZ, angle, modelId, slot);
    if (g_NextAvailableTrafficId == slot)
        ++g_NextAvailableTrafficId;
    return slot;
}

//----- (00494AD0) --------------------------------------------------------
void Train_SpawnBurningWreckageEntities(StackWreckNode* pWreckList)
{
    StackWreckNode* wreck; // esi
    int16_t vehicleId; // di
    int16_t secondVehicleId; // di

    for (wreck = pWreckList; wreck; wreck = wreck->pNext)
    {
        if (wreck->train_type_class == 1)
        {
            vehicleId = Vehicle_InitializeWreckSlotInline(wreck->worldX, wreck->worldY, wreck->worldZ, wreck->angle, 11);
            g_VehicleEntryPool[vehicleId].currentVelocitySigned = wreck->speed;
            if (g_VehicleEntryPool[vehicleId].hasCollision != 99)
            {
                g_VehicleEntryPool[vehicleId].damagePercent = 100;
                if (g_VehicleEntryPool[vehicleId].driverAIClass == VEHICLE_CONTROL_PARKED)
                    g_VehicleEntryPool[vehicleId].thrust = g_VehicleEntryPool[vehicleId].pCarStaticData->g1_thrust * 0.25f;
            }
            g_VehicleEntryPool[vehicleId].front_wheel_angle = g_VehicleEntryPool[vehicleId].physics_state.angle & 0x3FF;
            Audio_PlaySpatialWorldSFX_IfInitialized(wreck->worldX, wreck->worldY, wreck->worldZ, 10);
        }
        if (wreck->train_type_class == 2)
        {
            secondVehicleId = Vehicle_InitializeWreckSlotInline(wreck->worldX, wreck->worldY, wreck->worldZ, wreck->angle, 12);
            g_VehicleEntryPool[secondVehicleId].currentVelocitySigned = wreck->speed;
            if (g_VehicleEntryPool[secondVehicleId].hasCollision != 99)
            {
                g_VehicleEntryPool[secondVehicleId].damagePercent = 100;
                if (g_VehicleEntryPool[secondVehicleId].driverAIClass == VEHICLE_CONTROL_PARKED)
                    g_VehicleEntryPool[secondVehicleId].thrust = g_VehicleEntryPool[secondVehicleId].pCarStaticData->g1_thrust * 0.25f;
            }
            g_VehicleEntryPool[secondVehicleId].front_wheel_angle = g_VehicleEntryPool[secondVehicleId].physics_state.angle & 0x3FF;
            Audio_PlaySpatialWorldSFX_IfInitialized(wreck->worldX, wreck->worldY, wreck->worldZ, 10);
        }
    }
    SetSpatialQueryMutexLockZero();
}

//----- (00494CD0) --------------------------------------------------------
void Vehicle_ApplyRoadTileHeadingRules(VehicleEntityMaster* param_1)
{
    int16_t heading;
    int16_t valid;
    int16_t tileAxis;

    heading = 0;
    tileAxis = g_WorldGridTileMapArray[param_1->physics_state.worldZ >> 22][param_1->physics_state.worldY >> 22]
        [param_1->physics_state.worldX >> 22] & 0xF;
    valid = 1;
    if (param_1->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03 || param_1->binned_heading_axis == tileAxis)
    {
        switch (tileAxis)
        {
        case 1:
            heading = 512;
            param_1->binned_heading_axis = heading;
            break;
        case 2:
            heading = 0;
            param_1->binned_heading_axis = heading;
            break;
        case 4:
            heading = 768;
            param_1->binned_heading_axis = heading;
            break;
        case 8:
            heading = 256;
            param_1->binned_heading_axis = heading;
            break;
        default:
            valid = 0;
            break;
        }
        if (valid == 1)
            param_1->visualHeadingAngle = heading;
    }
}

//----- (00494D90) --------------------------------------------------------
void Vehicle_ApplyTrainImpactForce(int32_t centerX, int32_t centerY, VehicleEntityMaster* pVehicle)
{
    int16_t speed;
    int16_t spriteNumber;
    int16_t damagePercent;
    int16_t newDamage;
    int16_t currentDamage;
    float scale;
    struct car_info_struct* carInfo;
    int32_t deltaX;
    int32_t deltaY;

    speed = pVehicle->currentVelocitySigned;
    if (speed > 16)
        Audio_PlaySpatialWorldSFX_IfInitialized(
            pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 8);
    else if (speed > 6)
        Audio_PlaySpatialWorldSFX_IfInitialized(
            pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 7);
    else
        Audio_PlaySpatialWorldSFX_IfInitialized(
            pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 6);
    if (pVehicle->car_vtype == V_MOTORCYCLE && pVehicle->status != VEHICLE_STATUS_WRECKED_SLIDING)
    {
        Vehicle_ExitDriver(pVehicle);
        spriteNumber = pVehicle->sprite_number;
        pVehicle->status = VEHICLE_STATUS_WRECKED_SLIDING;
        Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, spriteNumber + 7);
        pVehicle->motorcycle_drift_offset = 0;
        if (pVehicle->hasCollision != 99)
        {
            pVehicle->damagePercent = 90;
            if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
            {
                carInfo = pVehicle->pCarStaticData;
                pVehicle->thrust = carInfo->g1_thrust * 0.35f;
            }
        }
    }
    pVehicle->is_sleeping_flag = 1;
    pVehicle->external_impulse_state = 2;
    pVehicle->impulse_offset_x = (float)(pVehicle->physics_state.worldX >> 16);
    pVehicle->impulse_offset_y = (float)(pVehicle->physics_state.worldY >> 16);
    deltaX = pVehicle->physics_state.worldX - centerX;
    deltaY = pVehicle->physics_state.worldY - centerY;
    pVehicle->impulse_magnitude_x = (float)(deltaX >> 17);
    pVehicle->impulse_magnitude_y = (float)(deltaY >> 17);
    pVehicle->currentVelocitySigned = 0;
    damagePercent = pVehicle->damagePercent;
    if (damagePercent < 100 && pVehicle->hasCollision != 99)
    {
        newDamage = damagePercent + 20;
        pVehicle->damagePercent = newDamage;
        if (newDamage > 100)
            pVehicle->damagePercent = 100;
        if (pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED)
        {
            currentDamage = pVehicle->damagePercent;
            if (currentDamage > 25)
            {
                scale = (125 - currentDamage) * 0.01f;
                carInfo = pVehicle->pCarStaticData;
                pVehicle->thrust = carInfo->g1_thrust * scale;
            }
        }
    }
}

//----- (00494F40) --------------------------------------------------------
uint32_t Train_ProbeTrackObstructions(
    int32_t centerX,
    int32_t centerY,
    int32_t centerZ,
    int16_t speed,
    int16_t angle,
    int16_t selfBogieId)
{
    int16_t car_vtype; // bx
    CollisionFootprint3D* v7; // edi
    SpatialGridLinkNode* nearestProjectile; // eax
    SpatialGridLinkNode* nearestVehicle; // eax
    VehicleEntityMaster* v10; // ebx
    int16_t v11; // bp
    SpatialGridLinkNode* nearestProp; // eax
    GlobalObjectEntry* pGlobalObj; // ebx
    SpatialGridLinkNode* nearestPed; // eax
    PedEntityStruct* v15; // esi
    uint32_t v17; // [esp+10h] [ebp-4h]

    HIWORD(v17) = 0;
    car_vtype = -1;
    if (Train_DispatchEntityMessage(5u, selfBogieId / 8))
    {
        v7 = Collision_BuildBoundingMatrix(centerX, centerY, centerZ, 23, 23, angle, 24, &g_LocalBogieQueryMatrix);
        nearestProjectile = SpatialGrid_FindNearestEntity(v7, SPATIAL_TYPE_TRAIN_BOGIE, SPATIAL_TYPE_TRAIN_BOGIE, selfBogieId);
        if (nearestProjectile)
        {
            car_vtype = 7;
            HIWORD(v17) = nearestProjectile->entityId;
        }
        SetSpatialQueryMutexLockZero();
        if (car_vtype == -1)
        {
            nearestVehicle = SpatialGrid_FindNearestEntity(v7, SPATIAL_TYPE_VEHICLE, SPATIAL_TYPE_TRAIN_BOGIE, selfBogieId);
            if (nearestVehicle)
            {
                v10 = nearestVehicle->pEntityStruct.pVehicle;
                SetSpatialQueryMutexLockZero();
                v11 = speed;
                if (speed > 0)
                    Vehicle_ApplyTrainImpactForce(centerX, centerY, v10);
                car_vtype = v10->car_vtype;
            }
            else
            {
                v11 = speed;
            }
            SetSpatialQueryMutexLockZero();
            if (car_vtype == -1)
            {
                nearestProp = SpatialGrid_FindNearestEntity(v7, SPATIAL_TYPE_OBJECT, SPATIAL_TYPE_TRAIN_BOGIE, selfBogieId);
                if (nearestProp)
                {
                    pGlobalObj = nearestProp->pEntityStruct.pGlobalObj;
                    SetSpatialQueryMutexLockZero();
                    if (pGlobalObj->spriteOffsetIndex != 6 && v11 > 1)
                        Object_ApplyExplosionImpulse(v7->corner_x[0], v7->corner_y[0], pGlobalObj->entityId, v11 + 4, angle);
                    car_vtype = 6;
                }
                SetSpatialQueryMutexLockZero();
                if (car_vtype == -1)
                {
                    nearestPed = SpatialGrid_FindNearestEntity(v7, SPATIAL_TYPE_PED, SPATIAL_TYPE_TRAIN_BOGIE, selfBogieId);
                    if (nearestPed)
                    {
                        car_vtype = 5;
                        v15 = nearestPed->pEntityStruct.pMasterEntity;
                        SetSpatialQueryMutexLockZero();
                        v15->killerPedHandle = -1;
                    }
                    SetSpatialQueryMutexLockZero();
                }
            }
        }
    }
    LOWORD(v17) = car_vtype;
    return v17;
}

//----- (004950B0) --------------------------------------------------------
VehicleEntityMaster* Vehicle_GetFromId(int16_t vehicleId)
{
    return &g_VehicleEntryPool[vehicleId];
}

//----- (004950D0) --------------------------------------------------------
TrackingTargetContext* Vehicle_GetTrackingFromVehicle(int16_t vehicleEntityId)
{
    g_PlayerVehicleContextProxy.world_pos_x = g_VehicleEntryPool[vehicleEntityId].physics_state.worldX;
    g_PlayerVehicleContextProxy.world_pos_y = g_VehicleEntryPool[vehicleEntityId].physics_state.worldY;
    g_PlayerVehicleContextProxy.world_pos_z_delta = g_VehicleEntryPool[vehicleEntityId].physics_state.worldZ - g_VehicleEntryPool[vehicleEntityId].ground_elevation_baseline;
    g_PlayerVehicleContextProxy.rotation_heading = g_VehicleEntryPool[vehicleEntityId].physics_state.angle;
    g_PlayerVehicleContextProxy.current_speed = 3 * g_VehicleEntryPool[vehicleEntityId].currentVelocitySigned;
    g_PlayerVehicleContextProxy.turn_radius_limiter = g_VehicleEntryPool[vehicleEntityId].width;
    g_PlayerVehicleContextProxy.skid_threshold = -g_VehicleEntryPool[vehicleEntityId].wheelbase_total_length;

    return &g_PlayerVehicleContextProxy;
}

//----- (00495160) --------------------------------------------------------
void Vehicle_SetThrottleInput(int16_t vehicleId, int16_t throttleInput)
{
    g_VehicleThrottleInputs[vehicleId] = throttleInput;
}

//----- (00495180) --------------------------------------------------------
void Vehicle_ConfigureParkedTraffic(int16_t vehicleIdx)
{
    int16_t v1; // eax

    v1 = vehicleIdx;
    g_VehicleEntryPool[v1].driverAIClass = VEHICLE_CONTROL_PARKED;
    g_VehicleEntryPool[v1].is_handbrake_active = 1;
}

//----- (004951B0) --------------------------------------------------------
void Vehicle_SetEntityClassZero(int16_t vehicleId)
{
    g_VehicleEntryPool[vehicleId].driverAIClass = VEHICLE_CONTROL_DIRECT;
}

//----- (004951D0) --------------------------------------------------------
void Vehicle_AI_ReactToPlayerHorn(VehicleEntityMaster* pVeh)
{
    uint8_t v2; // cl
    int16_t binned_heading_axis; // ax
    uint8_t v4; // cl

    if (pVeh->hasCollision == 1)
    {
        v2 = g_WorldGridTileMapArray[pVeh->physics_state.worldZ >> 22]
            [(pVeh->physics_state.worldY + (g_SineTable[((pVeh->front_wheel_angle - 256) & 0x3FF) + 256] << 6)) >> 22]
            [(pVeh->physics_state.worldX + (g_SineTable[(pVeh->front_wheel_angle - 256) & 0x3FF] << 6)) >> 22];
        binned_heading_axis = pVeh->binned_heading_axis;
        if (binned_heading_axis == HEADING_EAST)
            pVeh->target_lane_pixel_offset = 55;
        if (binned_heading_axis == HEADING_WEST)
            pVeh->target_lane_pixel_offset = 7;
        if (binned_heading_axis == HEADING_SOUTH)
            pVeh->target_lane_pixel_offset = 7;
        if (binned_heading_axis == HEADING_NORTH)
            pVeh->target_lane_pixel_offset = 55;
        v4 = v2 & 0x70;
        if ((v4 == 32 || v4 == 96 || v4 == 112) && pVeh->target_lane_pixel_offset == 55)
        {
            pVeh->target_lane_pixel_offset = 7;
        }
        else if ((v4 == 32 || v4 == 96 || v4 == 112) && pVeh->target_lane_pixel_offset == 7)
        {
            pVeh->target_lane_pixel_offset = 55;
        }
        pVeh->hasCollision = 2;
        pVeh->ai_lane_steering_state = 0;
        pVeh->alignment_tolerance = 4;
    }
}

static __inline uint8_t Vehicle_GetTileBeside(VehicleEntityMaster* pVehicle, int16_t angle)
{
    int32_t x;
    int32_t y;
    int32_t z;

    angle &= 0x3FF;
    x = pVehicle->physics_state.worldX + (g_SineTable[angle] << 6);
    y = pVehicle->physics_state.worldY + (g_SineTable[angle + 256] << 6);
    z = Map_GetTerrainHeightAt(x, y, pVehicle->physics_state.worldZ - 0x200000);
    if (z < 0)
        z = 0x10000;
    return g_WorldGridTileMapArray[z >> 22][y >> 22][x >> 22];
}

//----- (004952F0) --------------------------------------------------------
void Vehicle_Physics_UpdateTerrainAndEdgeTracking(VehicleEntityMaster* pVehicle)
{
    int32_t probeY;
    uint8_t tile;
    uint8_t aheadTile;
    int16_t sideX;
    int16_t distance;
    uint8_t leftTile;
    int32_t predY;
    int16_t heading;
    int32_t tileY;
    int32_t probeX;
    int16_t forwardY;
    int16_t sideAngle;
    int32_t tileType;
    int32_t height;
    int16_t direction;
    int32_t predZ;
    int32_t tileMetadata;
    int16_t oppositeDir;
    int16_t forwardX;
    int16_t rightDir;
    uint8_t rightTile;
    int32_t tileX;
    int32_t predX;
    int16_t onRoad;
    int16_t sideY;
    int16_t angle;

    onRoad = 1;
    angle = pVehicle->front_wheel_angle;
    sideAngle = angle - 256;
    probeX = pVehicle->physics_state.worldX + ((g_SineTable[sideAngle & 0x3FF] - g_SineTable[angle]) << 6);
    probeY = pVehicle->physics_state.worldY + ((g_SineTable[(sideAngle & 0x3FF) + 256] - g_SineTable[angle + 256]) << 6);
    Map_GetTerrainHeightAt(probeX, probeY, pVehicle->physics_state.worldZ - 0x200000);

    /* look ahead of the front axle */
    distance = pVehicle->chassis_half_length >> 1;
    if (pVehicle->car_vtype == V_BUS)
        distance += 8;
    distance += pVehicle->currentVelocitySigned;
    predX = distance * g_SineTable[pVehicle->front_wheel_angle & 0x3FF] + pVehicle->physics_state.worldX;
    predY = distance * g_SineTable[(pVehicle->front_wheel_angle & 0x3FF) + 256] + pVehicle->physics_state.worldY;
    tileMetadata = Map_GetTileMetaData(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ);
    predZ = Map_CalculateSlopeHeightOffset(tileMetadata, pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, predX, predY)
        + pVehicle->physics_state.worldZ;
    height = Map_GetTerrainHeightAt(predX, predY, predZ - 0x200000);
    if (height + 0x140000 > predZ && height - 0x140000 < predZ)
        predZ = height;
    if (height < predZ)
        onRoad = 0;
    if (height < 0)
        height = 0x10000;
    tile = g_WorldGridTileMapArray[height >> 22][predY >> 22][predX >> 22];
    if ((tile & 0x70) == 0x50)
    {
        onRoad = 0;
        pVehicle->currentVelocitySigned--;
    }
    if ((tile & 0x70) == 0 && pVehicle->currentVelocitySigned < 20 && pVehicle->driverAIClass == VEHICLE_CONTROL_UNKNOWN_08)
    {
        pVehicle->currentVelocitySigned--;
        onRoad = 0;
        pVehicle->is_emergency_braking = 0;
    }

    /* kerb on either side of the car */
    tileType = tileMetadata & 0x70;
    if (tileType != 0x20)
    {
        if ((Vehicle_GetTileBeside(pVehicle, pVehicle->front_wheel_angle - 256) & 0x70) == 0x20)
        {
            pVehicle->ai_lane_steering_state = 3;
            pVehicle->alignment_tolerance = 8;
        }
        else if ((Vehicle_GetTileBeside(pVehicle, pVehicle->front_wheel_angle + 256) & 0x70) == 0x20)
        {
            pVehicle->ai_lane_steering_state = 4;
            pVehicle->alignment_tolerance = 8;
        }
    }

    heading = pVehicle->binned_heading_axis;
    sideY = 1;
    switch (heading)
    {
    case HEADING_NORTH:
        oppositeDir = HEADING_SOUTH;
        sideY = 0;
        rightDir = HEADING_EAST;
        sideX = 1;
        forwardX = 0;
        forwardY = -1;
        break;
    case HEADING_SOUTH:
        sideY = 0;
        forwardY = 1;
        oppositeDir = HEADING_NORTH;
        forwardX = 0;
        rightDir = HEADING_WEST;
        sideX = -1;
        break;
    case HEADING_WEST:
        oppositeDir = HEADING_EAST;
        forwardY = 0;
        sideX = 0;
        forwardX = -1;
        rightDir = HEADING_NORTH;
        sideY = -1;
        break;
    default:
        oppositeDir = HEADING_WEST;
        forwardY = 0;
        rightDir = HEADING_SOUTH;
        forwardX = 1;
        sideX = 0;
        break;
    }

    if (onRoad == 1)
    {
        direction = tile & 0xF;
        if (!pVehicle->steering_correction_rate)
        {
            if (tileMetadata & oppositeDir)
                pVehicle->ai_lane_steering_state = 3;
            if (tileType != 0x20 && tileType != 0x60 && tileType != 0x70)
                pVehicle->ai_lane_steering_state = 4;

            onRoad = 0;
            if (direction & heading)
            {
                onRoad = 1;
                if ((pVehicle->vehicle_id & heading) && (rightDir & direction))
                {
                    tileY = pVehicle->physics_state.worldY >> 22;
                    tileX = pVehicle->physics_state.worldX >> 22;
                    aheadTile = g_WorldGridTileMapArray[pVehicle->physics_state.worldZ >> 22][tileY + forwardY + sideY][tileX + forwardX + sideX];
                    if (!(g_WorldGridTileMapArray[pVehicle->physics_state.worldZ >> 22][tileY + sideY][tileX + sideX] & 0xF)
                        && (aheadTile & 0x70) == 0x20)
                    {
                        onRoad = 0;
                        direction = rightDir;
                    }
                }
            }

            if (!onRoad)
            {
                if (heading == HEADING_EAST && direction == HEADING_SOUTH)
                    pVehicle->steering_correction_rate = -32;
                else if (heading == HEADING_EAST && direction == HEADING_NORTH)
                    pVehicle->steering_correction_rate = 32;
                else if (heading == HEADING_WEST && direction == HEADING_NORTH)
                    pVehicle->steering_correction_rate = -32;
                else if (heading == HEADING_WEST && direction == HEADING_SOUTH)
                    pVehicle->steering_correction_rate = 32;
                else if (heading == HEADING_SOUTH && direction == HEADING_EAST)
                    pVehicle->steering_correction_rate = 32;
                else if (heading == HEADING_SOUTH && direction == HEADING_WEST)
                    pVehicle->steering_correction_rate = -32;
                else if (heading == HEADING_NORTH && direction == HEADING_WEST)
                    pVehicle->steering_correction_rate = 32;
                else if (heading == HEADING_NORTH && direction == HEADING_EAST)
                    pVehicle->steering_correction_rate = -32;
                else
                    pVehicle->steering_correction_rate = 0;

                if (pVehicle->steering_correction_rate)
                {
                    leftTile = Vehicle_GetTileBeside(pVehicle, pVehicle->front_wheel_angle - 256);
                    rightTile = Vehicle_GetTileBeside(pVehicle, pVehicle->front_wheel_angle + 256);
                    if (pVehicle->steering_correction_rate < 0 && (leftTile & heading))
                        pVehicle->steering_correction_rate = 0;
                    if (pVehicle->steering_correction_rate > 0 && (rightTile & heading))
                        pVehicle->steering_correction_rate = 0;
                    if (pVehicle->braking_deceleration_limit < pVehicle->currentVelocitySigned)
                        pVehicle->currentVelocitySigned--;
                    pVehicle->current_applied_force = 0;
                    pVehicle->wheel_rotation_odometer = 0;
                    pVehicle->baseSteeringLimit = pVehicle->steering_correction_rate;
                    pVehicle->last_cardinal_axis = pVehicle->binned_heading_axis;
                }
            }
            else
            {
                pVehicle->wheel_rotation_odometer = 0;
            }
        }
    }

    if (pVehicle->hasCollision == 2)
    {
        pVehicle->current_applied_force = 0;
        if (pVehicle->braking_deceleration_limit < pVehicle->currentVelocitySigned)
            pVehicle->currentVelocitySigned--;
    }
    else if (pVehicle->hasCollision == 3)
    {
        pVehicle->current_applied_force = 0;
        pVehicle->currentVelocitySigned--;
        if (pVehicle->currentVelocitySigned <= 0)
        {
            pVehicle->currentVelocitySigned = 0;
            pVehicle->current_applied_force = 0;
            pVehicle->hasCollision = 0;
        }
    }
}

//----- (004959F0) --------------------------------------------------------
void Vehicle_HandleDestruction(VehicleEntityMaster* pVehicle)
{
    PedEntityStruct* driver;
    int32_t driverId;
    int16_t vehicleId;
    int32_t x;
    int32_t y;

    if (pVehicle->damagePercent == 100 && !pVehicle->wreckExplosionDelayTimer && !pVehicle->waterImmersionState)
    {
        Garbage_FlagCruiserForRetirement(pVehicle->vehicle_id);
        if (pVehicle->model_id != 37)
            RenderState_ZeroTextureMask(&pVehicle->physics_state);
        pVehicle->motorcycle_drift_offset = 0;
        FX_SpawnClusterExplosion(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY,
            pVehicle->physics_state.worldZ, pVehicle->attacking_player_id);

        /* credit the attacker with the driver */
        if (pVehicle->currentDriverEntityHandle > -1 && pVehicle->model_id != 47)
        {
            driver = Pedestrian_GetFromId(pVehicle->currentDriverEntityHandle);
            if (pVehicle->attacking_player_id >= 0)
            {
                driver->killerPedHandle = Player_GetPedHandle(pVehicle->attacking_player_id);
                ScoreSystem_OnEntityDestroyed(driver, 2);
            }
        }

        driverId = pVehicle->currentDriverEntityHandle;
        if (pVehicle->attachmentClass && !pVehicle->bForceSimActive)
        {
            pVehicle->steering_correction_rate = 0;
            pVehicle->current_applied_force = 0;
            RenderState_SavePreDestructionVisuals(&pVehicle->physics_state);
        }
        if (pVehicle->currentDriverEntityHandle != -1)
        {
            vehicleId = pVehicle->vehicle_id;
            if (vehicleId < 0)
                sys_FatalEngineError(ERR_INVALID_CAR_NUMBER_F1, 332, vehicleId);
            if (g_VehicleEntryPool[vehicleId].pCarStaticData->convertible & 1)
            {
                Vehicle_ExitDriver(pVehicle);
                Pedestrian_SetHealthPercentage(driverId, 0);
            }
        }
        if (pVehicle->currentDriverEntityHandle > -1 && pVehicle->model_id != 47)
        {
            Pedestrian_SetHealthPercentage(pVehicle->currentDriverEntityHandle, 0);
            driver = Pedestrian_GetFromId(pVehicle->currentDriverEntityHandle);
            driver->activeState = PED_STATE_CORPSE_DISSOLVE_2;
            driver->parentVehicleId = 0;
            driver->attachmentType = 0;
            driver->physics.worldZ = pVehicle->physics_state.worldZ - 1;
        }

        pVehicle->damagePercent = 101;
        pVehicle->current_applied_force = 0;
        pVehicle->is_input_locked = 0;
        pVehicle->accelAccumulator = 0;
        pVehicle->steering_correction_rate = 0;
        if (pVehicle->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
        {
            pVehicle->driverAIClass = VEHICLE_CONTROL_DIRECT;
            pVehicle->hasCollision = 0;
        }
        g_VehicleThrottleInputs[pVehicle->vehicle_id] = 0;
        if (pVehicle->driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
            pVehicle->currentDriverEntityHandle = -1;
        pVehicle->currentVelocitySigned >>= 2;

        if (pVehicle->car_vtype != V_UNKNOWN_0E && !pVehicle->attachedChildCount)
        {
            Object_SpawnDynamicEventDrop(pVehicle->physics_state.worldX, pVehicle->physics_state.worldY,
                pVehicle->physics_state.worldZ, 18, pVehicle->vehicle_id, 1);
            pVehicle->attachedChildCount++;
            if (pVehicle->attacking_player_id > -1 && pVehicle->model_id != 47)
            {
                switch (pVehicle->model_id)
                {
                case 4:
                case 32:
                    Player_AwardScoreEvent(pVehicle->attacking_player_id, SCORE_VEHICLE_DESTROY_MODELS_04_20, pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 1, 0);
                    break;
                case 5:
                    Player_AwardScoreEvent(pVehicle->attacking_player_id, SCORE_VEHICLE_DESTROY_MODEL_05, pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 1, 0);
                    break;
                case 42:
                    Player_AwardScoreEvent(pVehicle->attacking_player_id, SCORE_VEHICLE_DESTROY_MODEL_2A, pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 1, 0);
                    break;
                default:
                    Player_AwardScoreEvent(pVehicle->attacking_player_id, SCORE_VEHICLE_DESTROY_DEFAULT, pVehicle->physics_state.worldX,
                        pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ, 1, 0);
                    break;
                }
                if (pVehicle->currentDriverEntityHandle > -1)
                    Radio_DispatchScannerEvent(1, Player_GetPedHandle(pVehicle->attacking_player_id), 8,
                        pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ);
                else
                    Radio_DispatchScannerEvent(1, Player_GetPedHandle(pVehicle->attacking_player_id), 7,
                        pVehicle->physics_state.worldX, pVehicle->physics_state.worldY, pVehicle->physics_state.worldZ);
            }
        }

        /* long vehicles blow up at both axles */
        if (pVehicle->car_vtype != V_MOTORCYCLE && pVehicle->car_vtype != V_CAR)
        {
            FX_SpawnClusterExplosion(pVehicle->front_axle_pos_x, pVehicle->front_axle_pos_y,
                pVehicle->physics_state.worldZ, pVehicle->attacking_player_id);
            FX_SpawnClusterExplosion(pVehicle->rear_axle_pos_x, pVehicle->rear_axle_pos_y,
                pVehicle->physics_state.worldZ, pVehicle->attacking_player_id);
        }
        if (pVehicle->model_id == 44 || pVehicle->spawnAIPhase == 4)
        {
            x = pVehicle->physics_state.worldX - (pVehicle->wheelbase_total_length >> 2) * g_SineTable[pVehicle->physics_state.angle];
            y = pVehicle->physics_state.worldY - (pVehicle->wheelbase_total_length >> 2) * g_SineTable[pVehicle->physics_state.angle + 256];
            FX_SpawnClusterExplosion(x, y, pVehicle->physics_state.worldZ, pVehicle->attacking_player_id);
            x = pVehicle->physics_state.worldX + (pVehicle->wheelbase_total_length >> 2) * g_SineTable[pVehicle->physics_state.angle];
            y = pVehicle->physics_state.worldY + (pVehicle->wheelbase_total_length >> 2) * g_SineTable[pVehicle->physics_state.angle + 256];
            FX_SpawnClusterExplosion(x, y, pVehicle->physics_state.worldZ, pVehicle->attacking_player_id);
        }

        pVehicle->current_applied_force = -pVehicle->pCarStaticData->braking;
        pVehicle->steering_correction_rate = 0;
        switch (pVehicle->car_vtype)
        {
        case V_BUS:
        case V_TRAIN:
        case V_UNKNOWN_09:
            Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + 3);
            PhysicsState_SetPaletteId(&pVehicle->physics_state, 0);
            break;
        case V_FRONT_OF_JUGGERNAUT:
        case V_CAR:
            if (pVehicle->model_id == 47)
            {
                Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + 2);
            }
            else
            {
                Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + g_CarWreckVariantToggle);
                if (++g_CarWreckVariantToggle > 1)
                    g_CarWreckVariantToggle = 0;
            }
            PhysicsState_SetPaletteId(&pVehicle->physics_state, 0);
            break;
        case V_MOTORCYCLE:
            if (pVehicle->status != VEHICLE_STATUS_WRECKED_SLIDING)
            {
                Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + 5);
                pVehicle->status = VEHICLE_STATUS_WRECKED_SLIDING;
                Vehicle_ExitDriver(pVehicle);
            }
            PhysicsState_SetPaletteId(&pVehicle->physics_state, 0);
            break;
        case V_UNKNOWN_13:
            Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + 6);
            PhysicsState_SetPaletteId(&pVehicle->physics_state, 0);
            break;
        case V_UNKNOWN_0E:
            Traffic_SetSpriteIdAndInfo(&pVehicle->physics_state, g_SpriteBaseIndex_WBus + 4);
            PhysicsState_SetPaletteId(&pVehicle->physics_state, 0);
            Vehicle_DestroySubComponents(pVehicle->vehicle_id);
            break;
        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 375, pVehicle->car_vtype);
            break;
        }
    }
    else if (pVehicle->damagePercent == 100)
    {
        pVehicle->wreckExplosionDelayTimer--;
    }
}

//----- (00495FE0) --------------------------------------------------------
int16_t Vehicle_ApplySteeringGeometry(VehicleEntityMaster* pVeh, int16_t steeringRate, int16_t unknownFlag)
{
    int16_t speed;
    int16_t vtype;

    speed = pVeh->currentVelocitySigned;
    if (speed > 0)
    {
        vtype = pVeh->car_vtype;
        if (vtype == V_BUS || vtype == V_FRONT_OF_JUGGERNAUT || vtype == V_TRAIN || vtype == V_UNKNOWN_09)
        {
            int16_t angle;
            int16_t frontAngle;
            int16_t unwrappedAngle;
            int16_t wasAligning;

            angle = pVeh->physics_state.angle;
            /* Retail computes this unwrapped angle and never reads it (00496027-0049603F). */
            unwrappedAngle = angle;
            frontAngle = pVeh->front_wheel_angle;
            if (angle <= 0x80 && frontAngle > 0x380)
                unwrappedAngle += 0x400;
            wasAligning = pVeh->is_auto_aligning;
            if (!wasAligning || (uint8_t)frontAngle || pVeh->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
                pVeh->front_wheel_angle = (angle + 4 * steeringRate) & 0x3FF;
            if (!wasAligning)
                pVeh->locked_lane_axis = pVeh->binned_heading_axis;
            pVeh->is_auto_aligning = angle & 0xFF;
            pVeh->rear_wheel_angle = (angle - 3 * steeringRate) & 0x3FF;
        }
        else
        {
            int16_t angle;
            int16_t frontAngle;
            int16_t unwrappedAngle;
            int16_t wasAligning;

            angle = pVeh->physics_state.angle;
            /* Retail computes this unwrapped angle and never reads it (00496027-0049603F). */
            unwrappedAngle = angle;
            frontAngle = pVeh->front_wheel_angle;
            if (angle <= 0x80 && frontAngle > 0x380)
                unwrappedAngle += 0x400;
            wasAligning = pVeh->is_auto_aligning;
            if (!wasAligning || (uint8_t)frontAngle)
                pVeh->front_wheel_angle = (angle + 3 * steeringRate) & 0x3FF;
            else if ((uint8_t)angle)
                pVeh->front_wheel_angle = (frontAngle + steeringRate) & 0x3FF;
            if (!wasAligning)
                pVeh->locked_lane_axis = pVeh->binned_heading_axis;
            pVeh->is_auto_aligning = angle & 0xFF;
            pVeh->rear_wheel_angle = (angle - 2 * steeringRate) & 0x3FF;
            if (pVeh->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03 && pVeh->is_emergency_braking == 1 && speed > 5)
                pVeh->rear_wheel_angle = (angle - 3 * steeringRate) & 0x3FF;
        }
    }
    else
    {
        pVeh->rear_wheel_angle &= 0x3FF;
        pVeh->front_wheel_angle &= 0x3FF;
        pVeh->is_auto_aligning = pVeh->physics_state.angle & 0x7F;
    }
    return unknownFlag;
}

/* Placed here for MSVC 4.2 TU state (helper placement; used by 0x497E50). */
static __inline int16_t Vehicle_IsWithinSimulationBoundsInline(const RenderState* physics)
{
    int32_t worldX = physics->worldX >> 16;
    int32_t worldY = physics->worldY >> 16;
    int16_t playerId;
    MapRect* bounds;
    int32_t scale;

    for (playerId = PlayerList_GetFirstId(); playerId >= 0; playerId = PlayerList_GetNextId(playerId))
    {
        bounds = Player_GetViewBoundsPtr(playerId);
        scale = bounds->view_scale;
        if (bounds->min_x - scale <= worldX && bounds->min_y - scale <= worldY
            && bounds->max_x + scale >= worldX && bounds->max_y + scale >= worldY)
            return 1;
    }
    return 0;
}

//----- (004961C0) --------------------------------------------------------
void Vehicle_UpdateTireTracksAndParticles(VehicleEntityMaster* pVeh)
{
    int16_t heading;
    int32_t deltaX;
    int32_t deltaY;
    int32_t tireX;
    int32_t tireY;
    int32_t tireZ;
    int32_t cornerZ;
    int32_t trackType;
    uint8_t tile;
    block_info* block;

    if (pVeh->tire_skid_intensity <= 20.0f || pVeh->airborne_frame_counter || pVeh->model_id == 37)
    {
        pVeh->wheel_particle_timer_R = 0;
        pVeh->wheel_particle_timer_L = 0;
        return;
    }

    /* direction from the car centre to the rear axle midpoint */
    deltaX = pVeh->rear_axle_pos_x - (pVeh->wheelbase_total_length >> 1) * g_SineTable[pVeh->physics_state.angle] - pVeh->physics_state.worldX;
    deltaY = pVeh->rear_axle_pos_y - (pVeh->wheelbase_total_length >> 1) * g_SineTable[pVeh->physics_state.angle + 256] - pVeh->physics_state.worldY;
    heading = Math_Atan2_FixedPoint(deltaY, deltaX);

    if (pVeh->car_vtype == V_CAR)
    {
        /* left rear tyre */
        tireX = pVeh->rear_axle_pos_x + (pVeh->width >> 2) * g_SineTable[(pVeh->physics_state.angle + 256) & 0x3FF];
        tireY = pVeh->rear_axle_pos_y + (pVeh->width >> 2) * g_SineTable[((pVeh->physics_state.angle + 256) & 0x3FF) + 256];
        tireZ = pVeh->cached_last_pos_z + 1;
        if (tireZ > 0x1400000)
            tireZ = 0x1400000;
        GlobalObject_SpawnAmbientEntity(tireX, tireY, pVeh->cached_last_pos_z, 10, heading);
        cornerZ = pVeh->collision_snapshot.corner_z[2];
        tile = g_WorldGridTileMapArray[(cornerZ - 1) >> 22][tireY >> 22][tireX >> 22];
        if (pVeh->wheel_particle_timer_L)
        {
            trackType = 12;
            pVeh->wheel_particle_timer_L--;
        }
        else
        {
            block = Map_GetBlockAtCoords(tireX >> 22, tireY >> 22, (tireZ >> 22) + 1);
            if (block && Map_IsLidOffroadSurface((uint8_t)block->lid) == 1)
                trackType = 17;
            else
                trackType = 11;
        }
        if (Vehicle_CheckSurfaceHazardCollision(tireX, tireY, tireZ) == 1)
            pVeh->wheel_particle_timer_L = rand() % 10 + 12;
        if (!((cornerZ ^ tireZ) & 0xFFC00000) && !(tile & 0x80))
        {
                int32_t surface;

                surface = tile & 0x70;
            if (surface == 0x20 || surface == 0x30 || surface == 0x40)
                GlobalObject_SpawnAmbientEntity(tireX, tireY, tireZ, trackType, heading);
        }

        /* right rear tyre (the first track uses the body angle) */
        tireX = pVeh->rear_axle_pos_x + (pVeh->width >> 2) * g_SineTable[(pVeh->physics_state.angle - 256) & 0x3FF];
        tireY = pVeh->rear_axle_pos_y + (pVeh->width >> 2) * g_SineTable[((pVeh->physics_state.angle - 256) & 0x3FF) + 256];
        tireZ = pVeh->cached_last_pos_z + 1;
        if (tireZ > 0x1400000)
            tireZ = 0x1400000;
        GlobalObject_SpawnAmbientEntity(tireX, tireY, pVeh->cached_last_pos_z, 10, pVeh->physics_state.angle);
        cornerZ = pVeh->collision_snapshot.corner_z[3];
        tile = g_WorldGridTileMapArray[(cornerZ - 1) >> 22][tireY >> 22][tireX >> 22];
        if (tile)
        {
            if (pVeh->wheel_particle_timer_R)
            {
                trackType = 12;
                pVeh->wheel_particle_timer_R--;
            }
            else
            {
                block = Map_GetBlockAtCoords(tireX >> 22, tireY >> 22, (tireZ >> 22) + 1);
                if (block && Map_IsLidOffroadSurface((uint8_t)block->lid) == 1)
                    trackType = 17;
                else
                    trackType = 11;
            }
            if (Vehicle_CheckSurfaceHazardCollision(tireX, tireY, tireZ) == 1)
                pVeh->wheel_particle_timer_R = rand() % 10 + 12;
            if (!((cornerZ ^ tireZ) & 0xFFC00000) && !(tile & 0x80))
            {
                int32_t surface;

                surface = tile & 0x70;
                if (surface == 0x20 || surface == 0x30 || surface == 0x40)
                    GlobalObject_SpawnAmbientEntity(tireX, tireY, tireZ, trackType, heading);
            }
        }
    }
    else if (pVeh->car_vtype == V_MOTORCYCLE)
    {
        tireX = (pVeh->collision_snapshot.corner_x[3] + pVeh->collision_snapshot.corner_x[2]) >> 1;
        tireY = (pVeh->collision_snapshot.corner_y[3] + pVeh->collision_snapshot.corner_y[2]) >> 1;
        tireZ = pVeh->cached_last_pos_z + 1;
        if (tireZ > 0x1400000)
            tireZ = 0x1400000;
        GlobalObject_SpawnAmbientEntity(tireX, tireY, pVeh->cached_last_pos_z, 10, heading);
        cornerZ = pVeh->collision_snapshot.corner_z[2];
        tile = g_WorldGridTileMapArray[(cornerZ - 1) >> 22][tireY >> 22][tireX >> 22];
        if (tile)
        {
            if (pVeh->wheel_particle_timer_R)
            {
                trackType = 12;
                pVeh->wheel_particle_timer_R--;
            }
            else
            {
                block = Map_GetBlockAtCoords(tireX >> 22, tireY >> 22, (tireZ >> 22) + 1);
                if (block && Map_IsLidOffroadSurface((uint8_t)block->lid) == 1)
                    trackType = 17;
                else
                    trackType = 11;
            }
            if (Vehicle_CheckSurfaceHazardCollision(tireX, tireY, tireZ) == 1)
                pVeh->wheel_particle_timer_R = rand() % 10 + 12;
            if (!((cornerZ ^ tireZ) & 0xFFC00000) && !(tile & 0x80))
            {
                int32_t surface;

                surface = tile & 0x70;
                if (surface == 0x20 || surface == 0x30 || surface == 0x40)
                    GlobalObject_SpawnAmbientEntity(tireX, tireY, tireZ, trackType, heading);
            }
        }
    }
}

/* Placed here for MSVC 4.2 TU state (helper placement; used by 0x497E50). */
static __inline int16_t Vehicle_AdvanceSpecialFireStageInline(int16_t vehicleId)
{
    int16_t completed;
    int16_t fireProgressionStage;
    int16_t nextStage;
    completed = 0;
    fireProgressionStage = g_VehicleEntryPool[vehicleId].fireProgressionStage;
    if (fireProgressionStage)
        RenderState_ClearFlag(&g_VehicleEntryPool[vehicleId].physics_state, fireProgressionStage + 10);
    nextStage = g_VehicleEntryPool[vehicleId].fireProgressionStage + 1;
    g_VehicleEntryPool[vehicleId].fireProgressionStage = nextStage;
    if (nextStage == 5)
    {
        g_VehicleEntryPool[vehicleId].fireProgressionStage = 4;
        completed = 1;
    }
    RenderState_SetTextureFlagValidated(
        &g_VehicleEntryPool[vehicleId].physics_state,
        g_VehicleEntryPool[vehicleId].fireProgressionStage + 10);

    return completed;
}

//----- (004966C0) --------------------------------------------------------
void Vehicle_UpdateSteeringAndAlignment(VehicleEntityMaster* param_1)
{
    int16_t front_wheel_angle;
    int16_t* p_binned_heading_axis;
    int16_t binned_axis;
    int16_t driverAIClass;
    int16_t v4;
    int16_t v6;
    int16_t snapTolerance;
    int16_t v8;

    front_wheel_angle = param_1->front_wheel_angle;

    if (front_wheel_angle >= 896 || front_wheel_angle < 128)
    {
        p_binned_heading_axis = &param_1->binned_heading_axis;
        param_1->binned_heading_axis = HEADING_SOUTH;
    }
    else if (front_wheel_angle < 640 || front_wheel_angle >= 896)
    {
        if (front_wheel_angle < 384 || front_wheel_angle >= 640)
        {
            p_binned_heading_axis = &param_1->binned_heading_axis;
            param_1->binned_heading_axis = HEADING_EAST;
        }
        else
        {
            p_binned_heading_axis = &param_1->binned_heading_axis;
            param_1->binned_heading_axis = HEADING_NORTH;
        }
    }
    else
    {
        p_binned_heading_axis = &param_1->binned_heading_axis;
        param_1->binned_heading_axis = HEADING_WEST;
    }

    driverAIClass = param_1->driverAIClass;

    if (driverAIClass == VEHICLE_CONTROL_PARKED
        && param_1->steering_correction_rate == 0)
    {
        v4 = front_wheel_angle & 0xFF;

        if (v4 < 0x30)
        {
            //front_wheel_angle &= 0xFF00;
            param_1->front_wheel_angle = front_wheel_angle & ~0x00FF;//0xFF00;
        }
        else if (v4 > 0xD0)
        {
            front_wheel_angle += 0x30;
            param_1->front_wheel_angle = front_wheel_angle;
            //front_wheel_angle &= 0xFF00;
            param_1->front_wheel_angle = front_wheel_angle & ~0x00FF;//0xFF00;
        }

        v4 = param_1->front_wheel_angle & 0x3FF;
        param_1->front_wheel_angle = v4;
        param_1->visualHeadingAngle = v4;
    }

    if (param_1->steering_correction_rate == 0)
        return;

    /* Retail keeps this heading in SI through the snap and completion checks. */
    binned_axis = *p_binned_heading_axis;
    if (binned_axis != param_1->last_cardinal_axis)
    {
        if (driverAIClass != VEHICLE_CONTROL_PARKED && driverAIClass != VEHICLE_CONTROL_PATH_TRACKING)
        {
            int32_t signedHeading;

            /* Retail doubles the 32-bit absolute value before narrowing to DI. */
            snapTolerance = 2 * abs(param_1->steering_correction_rate);
            v6 = param_1->front_wheel_angle;

            /* 004967D3 extends the heading before the signed tolerance. */
            signedHeading = v6;
            if (512 - snapTolerance > signedHeading || snapTolerance + 512 < signedHeading)
            {
                if (256 - snapTolerance > signedHeading || snapTolerance + 256 < signedHeading)
                {
                    if (768 - snapTolerance > signedHeading || snapTolerance + 768 < signedHeading)
                    {
                        /* 0049683D branches to the zero-angle snap for the
                           upper wraparound interval as well as the lower one. */
                        if (1024 - snapTolerance <= v6 || v6 <= snapTolerance)
                        {
                            param_1->front_wheel_angle = 0;
                        }
                    }
                    else
                    {
                        param_1->front_wheel_angle = 768;
                    }
                }
                else
                {
                    param_1->front_wheel_angle = 256;
                }
            }
            else
            {
                param_1->front_wheel_angle = 512;
            }
        }

        if (binned_axis != param_1->last_cardinal_axis)
            goto LABEL_36;
    }

    if (param_1->locked_lane_axis != binned_axis)
    {
LABEL_36:
        v8 = 0;
        v4 = abs(param_1->steering_correction_rate);

        switch (param_1->front_wheel_angle)
        {
        case 0:
            if ((param_1->physics_state.angle >= 0 && param_1->physics_state.angle < v4)
                || (1024 - v4 < param_1->physics_state.angle && param_1->physics_state.angle <= 1024))
            {
                v8 = 1;
            }
            break;

        case 256:
            if (256 - v4 < param_1->physics_state.angle && param_1->physics_state.angle < 256 + v4)
                v8 = 1;
            break;

        case 512:
            if (512 - v4 < param_1->physics_state.angle && param_1->physics_state.angle < 512 + v4)
                v8 = 1;
            break;

        case 768:
        {
            int32_t heading;
            heading = param_1->physics_state.angle;
            if (768 - v4 < heading && heading < 768 + v4)
                v8 = 1;
            break;
        }
        }

        if (v8 == 1)
        {
            param_1->steering_correction_rate = 0;
            param_1->is_auto_aligning = 0;
            param_1->locked_lane_axis = binned_axis;
        }
    }
}

//----- (00496960) --------------------------------------------------------
int16_t Vehicle_GetZoneRelativeToViewports(VehicleEntityMaster* param_1)
{
    int16_t zone;
    int32_t x;
    int32_t y;
    int16_t id;
    MapRect* bounds;

    zone = 0;
    x = param_1->physics_state.worldX >> 16;
    y = param_1->physics_state.worldY >> 16;
    for (id = PlayerList_GetFirstId(); id >= 0; id = PlayerList_GetNextId(id))
    {
        bounds = Player_GetViewBoundsPtr(id);
        if (bounds->min_x - 640 <= x && bounds->min_y - 640 <= y
            && bounds->max_x + 640 >= x && bounds->max_y + 640 >= y)
        {
            if (bounds->min_x - 128 <= x && bounds->min_y - 128 <= y
                && bounds->max_x + 128 >= x && bounds->max_y + 128 >= y)
            {
                zone = 0;
                break;
            }
            zone = 1;
        }
    }
    return zone;
}

//----- (00496A30) --------------------------------------------------------
void Vehicle_CalculateAxleTracking(VehicleEntityMaster* pVeh)
{
    int16_t steering_correction_rate;
    int16_t currentVel;
    int16_t angle;
    int16_t frontAngle;
    int16_t rearAngle;
    int16_t vel;

    int32_t frontX;
    int32_t frontY;
    int32_t worldX;
    int32_t worldY;
    int32_t halfLength;
    int32_t rearX;
    int32_t rearY;
    int32_t cachedX;
    int32_t cachedY;
    int32_t deltaX;
    int32_t deltaY;

    steering_correction_rate = pVeh->steering_correction_rate;

    /* Clear steering correction if heavily damaged or airborne */
    if (pVeh->damagePercent >= 99 || pVeh->airborne_frame_counter)
        pVeh->steering_correction_rate = 0;

    /* Moving Vehicle Branch */
    if (pVeh->currentVelocitySigned != 0)
    {
        angle = pVeh->physics_state.angle;

        if ((angle & 0x7F) == 0)
        {
            switch (angle)
            {
            case 0:
            case 1024:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY + (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY - (pVeh->chassis_half_length << 16);
                break;

            case 256:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX + (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX - (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY;
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY;
                break;

            case 512:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY - (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY + (pVeh->chassis_half_length << 16);
                break;

            case 768:
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX + (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX - (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY;
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY;
                break;
            }
        }
        else
        {
            worldX = pVeh->physics_state.worldX;
            worldY = pVeh->physics_state.worldY;
            halfLength = pVeh->chassis_half_length;

            frontX = worldX + halfLength * g_SineTable[angle];
            pVeh->front_axle_pos_x = frontX;

            frontY = worldY + halfLength * g_SineTable[angle + 256];
            pVeh->front_axle_pos_y = frontY;

            pVeh->rear_axle_pos_x = 2 * worldX - frontX;
            pVeh->rear_axle_pos_y = 2 * worldY - frontY;
        }

        if (!pVeh->steering_correction_rate)
            Vehicle_ProcessSteeringLookahead(pVeh);

        currentVel = pVeh->currentVelocitySigned;

        if (steering_correction_rate)
            Vehicle_ApplySteeringGeometry(pVeh, steering_correction_rate, 1);

        if (!pVeh->is_handbrake_active && pVeh->is_emergency_braking == 1)
        {
            vel = pVeh->currentVelocitySigned;
            if (vel < 0 && pVeh->car_vtype != V_UNKNOWN_13)
                pVeh->currentVelocitySigned = vel + 1;
        }

        if (pVeh->is_emergency_braking == 1)
        {
            pVeh->ai_lane_steering_state = 0;
            if (!pVeh->steering_correction_rate)
            {
                vel = pVeh->currentVelocitySigned;
                if (vel > 0)
                {
                    vel--;
                    pVeh->currentVelocitySigned = vel;
                    if (vel > 20)
                        pVeh->currentVelocitySigned = vel - 1;

                    if (!pVeh->currentVelocitySigned)
                        pVeh->is_emergency_braking = 0;
                }
            }

            if (pVeh->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
            {
                if (!pVeh->steering_correction_rate
                    || pVeh->braking_deceleration_limit >= pVeh->currentVelocitySigned
                    || pVeh->locked_lane_axis == pVeh->binned_heading_axis)
                {
                    pVeh->tire_skid_intensity = 0.0f;
                    vel = pVeh->currentVelocitySigned;
                    if (vel > 0)
                        pVeh->currentVelocitySigned = vel - 1;
                }
                else
                {
                    pVeh->tire_skid_intensity = 21.0f;
                }
            }
        }
        else
        {
            pVeh->tire_skid_intensity = 0.0f;
        }

        frontAngle = pVeh->front_wheel_angle & 0x3FF;
        rearAngle = pVeh->rear_wheel_angle & 0x3FF;
        pVeh->front_wheel_angle = frontAngle;
        pVeh->rear_wheel_angle = rearAngle;

        frontX = pVeh->front_axle_pos_x + currentVel * g_SineTable[frontAngle];
        frontY = pVeh->front_axle_pos_y + currentVel * g_SineTable[frontAngle + 256];
        rearX = pVeh->rear_axle_pos_x + currentVel * g_SineTable[rearAngle];
        rearY = pVeh->rear_axle_pos_y + currentVel * g_SineTable[rearAngle + 256];

        if ((Map_GetTileMetaData(pVeh->physics_state.worldX, pVeh->physics_state.worldY, pVeh->physics_state.worldZ) & 0x70) == 0x30
            && pVeh->currentVelocitySigned > 0)
        {
            AI_AlertPedestriansToThreat(frontX, frontY, pVeh->physics_state.worldZ, pVeh->currentDriverEntityHandle);
            AI_AlertPedestriansToThreat(pVeh->physics_state.worldX, pVeh->physics_state.worldY, pVeh->physics_state.worldZ, pVeh->currentDriverEntityHandle);
            AI_AlertPedestriansToThreat(rearX, rearY, pVeh->physics_state.worldZ, pVeh->currentDriverEntityHandle);
        }

        if (pVeh->car_vtype == V_MOTORCYCLE && pVeh->status == VEHICLE_STATUS_WRECKED_SLIDING)
        {
            pVeh->current_applied_force = 0;
            Traffic_SetSpriteIdAndInfo(&pVeh->physics_state, pVeh->sprite_number + 7);
            vel = pVeh->currentVelocitySigned;
            if (vel > 0)
                pVeh->currentVelocitySigned = vel - 1;
            else if (vel < 0)
                pVeh->currentVelocitySigned = vel + 1;
        }

        deltaX = frontX - rearX;
        deltaY = frontY - rearY;
        cachedX = frontX - (deltaX >> 1);
        cachedY = frontY - (deltaY >> 1);

        if (pVeh->physics_state.worldZ < 0)
            pVeh->physics_state.worldZ = pVeh->ground_elevation_baseline;
        else if (pVeh->physics_state.worldZ > 0x13F0000)
            pVeh->physics_state.worldZ = 0x13F0000;

        pVeh->cached_last_pos_x = cachedX;
        pVeh->cached_last_pos_y = cachedY;
        pVeh->cached_last_pos_z = pVeh->physics_state.worldZ;

        pVeh->visualHeadingAngle = Math_Atan2_FixedPoint(deltaY, deltaX) & 0x3FF;

        Collision_BuildBoundingMatrix(
            pVeh->cached_last_pos_x, pVeh->cached_last_pos_y, pVeh->cached_last_pos_z,
            pVeh->chassis_half_width, pVeh->chassis_half_length,
            pVeh->visualHeadingAngle, pVeh->collision_filter_flags,
            &pVeh->collision_snapshot);

        if (pVeh->physics_state.worldX != pVeh->cached_last_pos_x
            || pVeh->cached_last_pos_y != pVeh->physics_state.worldY
            || pVeh->cached_last_pos_z != pVeh->physics_state.worldZ
            || pVeh->visualHeadingAngle != pVeh->physics_state.angle
            || pVeh->airborne_frame_counter
            || !pVeh->steering_correction_rate)
        {
            pVeh->front_axle_pos_x = frontX;
            pVeh->front_axle_pos_y = frontY;
            pVeh->rear_axle_pos_x = rearX;
            pVeh->rear_axle_pos_y = rearY;
            pVeh->rear_wheel_angle = pVeh->visualHeadingAngle;
            Vehicle_UpdateTireTracksAndParticles(pVeh);
        }

        vel = pVeh->currentVelocitySigned;
        pVeh->wheel_rotation_odometer += vel;

        if (pVeh->skidmark_distance_counter < 64)
            pVeh->skidmark_distance_counter += vel;

        pVeh->front_wheel_angle &= 0x3FF;
        Vehicle_UpdateSteeringAndAlignment(pVeh);

        if (!pVeh->is_emergency_braking)
            pVeh->rear_wheel_angle = pVeh->visualHeadingAngle;

        pVeh->transform_node.chassisVelocityOffset.x = (double)(pVeh->cached_last_pos_x >> 16) - (double)(pVeh->physics_state.worldX >> 16);
        pVeh->transform_node.chassisVelocityOffset.y = (double)(pVeh->cached_last_pos_y >> 16) - (double)(pVeh->physics_state.worldY >> 16);
    }
    else
    {
        /* Stationary Vehicle Branch */
        pVeh->visualHeadingAngle = pVeh->physics_state.angle;
        pVeh->cached_last_pos_x = pVeh->physics_state.worldX;
        pVeh->cached_last_pos_y = pVeh->physics_state.worldY;
        pVeh->cached_last_pos_z = pVeh->physics_state.worldZ;

        pVeh->transform_node.origin.x = pVeh->cached_last_pos_x * 0.000015258789f;
        pVeh->transform_node.origin.y = pVeh->cached_last_pos_y * 0.000015258789f;

        Tansform_RotateAndTranslate2D(&pVeh->transform_node);
        pVeh->transform_node.rotationAngle = -((double)pVeh->physics_state.angle * g_HeadingToRadianScale);
        Vehicle_SyncPhysicsToRenderSnapshot(pVeh);

        pVeh->transform_node.chassisVelocityOffset.x = 0.0;
        pVeh->transform_node.chassisVelocityOffset.y = 0.0;

        angle = pVeh->physics_state.angle;

        if ((angle & 0x7F) == 0)
        {
            switch (angle)
            {
            case 0:
            case 1024:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY + (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY - (pVeh->chassis_half_length << 16);
                break;

            case 256:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX + (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX - (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY;
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY;
                break;

            case 512:
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX;
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY - (pVeh->chassis_half_length << 16);
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY + (pVeh->chassis_half_length << 16);
                break;

            case 768:
                pVeh->rear_axle_pos_x = pVeh->physics_state.worldX + (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_x = pVeh->physics_state.worldX - (pVeh->chassis_half_length << 16);
                pVeh->front_axle_pos_y = pVeh->physics_state.worldY;
                pVeh->rear_axle_pos_y = pVeh->physics_state.worldY;
                break;
            }
        }
        else
        {
            worldX = pVeh->physics_state.worldX;
            worldY = pVeh->physics_state.worldY;
            halfLength = pVeh->chassis_half_length;

            frontX = worldX + halfLength * g_SineTable[angle];
            pVeh->front_axle_pos_x = frontX;

            frontY = worldY + halfLength * g_SineTable[angle + 256];
            pVeh->front_axle_pos_y = frontY;

            pVeh->rear_axle_pos_x = 2 * worldX - frontX;
            pVeh->rear_axle_pos_y = 2 * worldY - frontY;
        }
    }

    /* Common Tail Section */
    if (Vehicle_GetZoneRelativeToViewports(pVeh) == 1
        && !pVeh->steering_correction_rate
        && !pVeh->ai_lane_steering_state
        && pVeh->damagePercent < 100)
    {
        if ((uint8_t)pVeh->physics_state.angle != 0)
        {
            if (pVeh->currentDriverEntityHandle != -1)
                Vehicle_ApplyRoadTileHeadingRules(pVeh);
        }
    }
}
//void Vehicle_CalculateAxleTracking(VehicleEntityMaster* pVeh)
//{
//    int16_t steering_correction_rate; // di
//    int v2; // eax
//    int v3; // edx
//    int v4; // ecx
//    int v5; // eax
//    int v6; // edx
//    int v7; // ecx
//    int v8; // eax
//    int v9; // ecx
//    int v10; // eax
//    int v11; // ebx
//    int v12; // edx
//    int v13; // edx
//    int v14; // eax
//    int v15; // ecx
//    int v16; // edx
//    int v17; // ebp
//    int v18; // ebx
//    int v19; // eax
//    int v20; // ecx
//    int v21; // edx
//    int16_t currentVelocitySigned; // bx
//    int16_t v23; // ax
//    int16_t v24; // cx
//    int16_t v25; // ax
//    int16_t v26; // ax
//    int16_t v27; // ax
//    int16_t v28; // ax
//    int v29; // ecx
//    int16_t v30; // dx
//    int front_axle_pos_x; // ebx
//    int v32; // edi
//    int front_axle_pos_y; // ebp
//    int v34; // eax
//    int v35; // edi
//    int16_t sprite_number; // ax
//    int16_t v37; // ax
//    int16_t v38; // ax
//    int v39; // eax
//    int v40; // eax
//    int16_t v41; // ax
//    int16_t collision_filter_flags; // dx
//    int16_t v43; // cx
//    int16_t skidmark_distance_counter; // ax
//    int v45; // eax
//    double v46; // st7
//    int v47; // ecx
//    int v48; // edx
//    int worldZ; // eax
//    double cached_last_pos_x; // st7
//    double v51; // st6
//    double v52; // st7
//    int16_t angle; // ax
//    int v54; // ecx
//    int v55; // edx
//    int v56; // eax
//    int v57; // ecx
//    int v58; // edx
//    int v59; // eax
//    int v60; // ecx
//    int v61; // eax
//    int v62; // edi
//    int v63; // edx
//    int v64; // edx
//    int v65; // eax
//    int v66; // edi
//    int v67; // ebx
//    int chassis_half_length; // edx
//    int v69; // ecx
//    int v70; // edx
//    int v71; // [esp+10h] [ebp-Ch]
//    int worldX; // [esp+14h] [ebp-8h]
//    int worldY; // [esp+18h] [ebp-4h]
//
//    steering_correction_rate = pVeh->steering_correction_rate;
//
//    if (pVeh->damagePercent >= 99 || pVeh->airborne_frame_counter)
//        pVeh->steering_correction_rate = 0;
//
//    if (!pVeh->currentVelocitySigned)
//    {
//        v47 = pVeh->physics_state.worldX;
//        pVeh->visualHeadingAngle = pVeh->physics_state.angle;
//        v48 = pVeh->physics_state.worldY;
//        worldZ = pVeh->physics_state.worldZ;
//        pVeh->cached_last_pos_x = v47;
//        cached_last_pos_x = (double)pVeh->cached_last_pos_x;
//        pVeh->cached_last_pos_y = v48;
//        pVeh->cached_last_pos_z = worldZ;
//        v51 = cached_last_pos_x * 0.000015258789;
//        v52 = (double)pVeh->cached_last_pos_y * 0.000015258789;
//        pVeh->transform_node.origin.x = v51;
//        pVeh->transform_node.origin.y = v52;
//        Tansform_RotateAndTranslate2D(&pVeh->transform_node);
//        pVeh->transform_node.rotationAngle = -((double)pVeh->physics_state.angle * g_HeadingToRadianScale);
//        Vehicle_SyncPhysicsToRenderSnapshot(pVeh);
//        angle = pVeh->physics_state.angle;
//        pVeh->transform_node.chassisVelocityOffset.x = 0.0;
//        pVeh->transform_node.chassisVelocityOffset.y = 0.0;
//        if ((angle & 0x7F) != 0)
//        {
//            v66 = pVeh->physics_state.worldX;
//            v67 = pVeh->physics_state.worldY;
//            chassis_half_length = pVeh->chassis_half_length;
//            v69 = chassis_half_length * g_SineTable[angle] + v66;
//            pVeh->front_axle_pos_x = v69;
//            v70 = chassis_half_length * g_SineTable[angle + 256] + v67;
//            pVeh->front_axle_pos_y = v70;
//            pVeh->rear_axle_pos_x = 2 * v66 - v69;
//            v59 = 2 * v67 - v70;
//        }
//        else if (angle > 256)
//        {
//            switch (angle)
//            {
//            case 512:
//                v60 = pVeh->physics_state.worldX;
//                v61 = pVeh->physics_state.worldY;
//                v62 = v61;
//                pVeh->front_axle_pos_x = v60;
//                v63 = pVeh->chassis_half_length << 16;
//                pVeh->rear_axle_pos_x = v60;
//                v59 = v63 + v61;
//                pVeh->front_axle_pos_y = v62 - v63;
//                break;
//            case 768:
//                v64 = pVeh->chassis_half_length << 16;
//                v65 = pVeh->physics_state.worldX;
//                pVeh->rear_axle_pos_x = v64 + v65;
//                pVeh->front_axle_pos_x = v65 - v64;
//                v59 = pVeh->physics_state.worldY;
//                pVeh->front_axle_pos_y = v59;
//                break;
//            case 1024:
//                goto LABEL_77;
//            default:
//                goto LABEL_83;
//            }
//        }
//        else
//        {
//            if (angle != 256)
//            {
//                if (angle)
//                    goto LABEL_83;
//            LABEL_77:
//                v54 = pVeh->physics_state.worldX;
//                v55 = pVeh->physics_state.worldY;
//                v56 = pVeh->chassis_half_length << 16;
//                pVeh->front_axle_pos_x = v54;
//                pVeh->rear_axle_pos_x = v54;
//                pVeh->front_axle_pos_y = v55 + v56;
//                pVeh->rear_axle_pos_y = v55 - v56;
//                goto LABEL_83;
//            }
//            v57 = pVeh->chassis_half_length << 16;
//            v58 = pVeh->physics_state.worldX;
//            pVeh->front_axle_pos_x = v58 + v57;
//            pVeh->rear_axle_pos_x = v58 - v57;
//            v59 = pVeh->physics_state.worldY;
//            pVeh->front_axle_pos_y = v59;
//        }
//        pVeh->rear_axle_pos_y = v59;
//        goto LABEL_83;
//    }
//    v2 = pVeh->physics_state.angle;
//    if ((v2 & 0x7F) != 0)
//    {
//        v15 = g_SineTable[(int16_t)v2];
//        v16 = (int16_t)v2;
//        v17 = pVeh->physics_state.worldX;
//        v18 = pVeh->physics_state.worldY;
//        v19 = pVeh->chassis_half_length;
//        v20 = v17 + v19 * v15;
//        pVeh->front_axle_pos_x = v20;
//        v21 = v18 + v19 * g_SineTable[v16 + 256];
//        pVeh->front_axle_pos_y = v21;
//        pVeh->rear_axle_pos_x = 2 * v17 - v20;
//        v8 = 2 * v18 - v21;
//        goto LABEL_18;
//    }
//    if ((int16_t)v2 > 256)
//    {
//        switch ((int16_t)v2)
//        {
//        case 512:
//            v9 = pVeh->physics_state.worldX;
//            v10 = pVeh->physics_state.worldY;
//            v11 = v10;
//            pVeh->front_axle_pos_x = v9;
//            v12 = pVeh->chassis_half_length << 16;
//            pVeh->rear_axle_pos_x = v9;
//            v8 = v12 + v10;
//            pVeh->front_axle_pos_y = v11 - v12;
//            break;
//        case 768:
//            v13 = pVeh->chassis_half_length << 16;
//            v14 = pVeh->physics_state.worldX;
//            pVeh->rear_axle_pos_x = v13 + v14;
//            pVeh->front_axle_pos_x = v14 - v13;
//            v8 = pVeh->physics_state.worldY;
//            pVeh->front_axle_pos_y = v8;
//            break;
//        case 1024:
//            goto LABEL_13;
//        default:
//            goto LABEL_19;
//        }
//    LABEL_18:
//        pVeh->rear_axle_pos_y = v8;
//        goto LABEL_19;
//    }
//    if (v2 == 256)
//    {
//        v6 = pVeh->chassis_half_length << 16;
//        v7 = pVeh->physics_state.worldX;
//        pVeh->front_axle_pos_x = v7 + v6;
//        pVeh->rear_axle_pos_x = v7 - v6;
//        v8 = pVeh->physics_state.worldY;
//        pVeh->front_axle_pos_y = v8;
//        goto LABEL_18;
//    }
//    if (!(uint16_t)v2)
//    {
//    LABEL_13:
//        v3 = pVeh->physics_state.worldX;
//        v4 = pVeh->physics_state.worldY;
//        v5 = pVeh->chassis_half_length << 16;
//        pVeh->front_axle_pos_x = v3;
//        pVeh->rear_axle_pos_x = v3;
//        pVeh->front_axle_pos_y = v4 + v5;
//        pVeh->rear_axle_pos_y = v4 - v5;
//    }
//LABEL_19:
//    if (!pVeh->steering_correction_rate)
//        Vehicle_ProcessSteeringLookahead(pVeh);
//    currentVelocitySigned = pVeh->currentVelocitySigned;
//    if (steering_correction_rate)
//        Vehicle_ApplySteeringGeometry(pVeh, steering_correction_rate, 1);
//    if (!pVeh->is_handbrake_active)
//    {
//        if (pVeh->is_emergency_braking != 1)
//        {
//        LABEL_42:
//            pVeh->tire_skid_intensity = 0.0;
//            goto LABEL_43;
//        }
//        v23 = pVeh->currentVelocitySigned;
//        if (v23 < 0 && pVeh->car_vtype != (V_UNKNOWN_13))
//            pVeh->currentVelocitySigned = v23 + 1;
//    }
//    if (pVeh->is_emergency_braking != 1)
//        goto LABEL_42;
//    pVeh->ai_lane_steering_state = 0;
//    v24 = pVeh->steering_correction_rate;
//    if (!v24)
//    {
//        v25 = pVeh->currentVelocitySigned;
//        if (v25 > 0)
//        {
//            v26 = v25 - 1;
//            pVeh->currentVelocitySigned = v26;
//            if (v26 > 20)
//                pVeh->currentVelocitySigned = v26 - 1;
//            if (!pVeh->currentVelocitySigned)
//                pVeh->is_emergency_braking = 0;
//        }
//    }
//    if (pVeh->driverAIClass == VEHICLE_CONTROL_ROAD_AI_03)
//    {
//        if (!v24
//            || pVeh->braking_deceleration_limit >= pVeh->currentVelocitySigned
//            || pVeh->locked_lane_axis == pVeh->binned_heading_axis)
//        {
//            pVeh->tire_skid_intensity = 0.0;
//            v27 = pVeh->currentVelocitySigned;
//            if (v27 > 0)
//                pVeh->currentVelocitySigned = v27 - 1;
//        }
//        else
//        {
//            pVeh->tire_skid_intensity = 21.0;
//        }
//    }
//LABEL_43:
//    v28 = pVeh->front_wheel_angle & 0x3FF;
//    v29 = currentVelocitySigned;
//    v30 = pVeh->rear_wheel_angle & 0x3FF;
//    front_axle_pos_x = pVeh->front_axle_pos_x;
//    pVeh->front_wheel_angle = v28;
//    v32 = v28;
//    front_axle_pos_y = pVeh->front_axle_pos_y;
//    pVeh->rear_wheel_angle = v30;
//    worldX = front_axle_pos_x + v29 * g_SineTable[v32];
//    worldY = front_axle_pos_y + v29 * g_SineTable[v32 + 256];
//    v34 = v30;
//    v35 = pVeh->rear_axle_pos_y + v29 * g_SineTable[v34 + 256];
//    v71 = pVeh->rear_axle_pos_x + v29 * g_SineTable[v34];
//    if ((Map_GetTileMetaData(pVeh->physics_state.worldX, pVeh->physics_state.worldY, pVeh->physics_state.worldZ) & 0x70) == 0x30
//        && pVeh->currentVelocitySigned > 0)
//    {
//        AI_AlertPedestriansToThreat(worldX, worldY, pVeh->physics_state.worldZ, pVeh->currentDriverEntityHandle);
//        AI_AlertPedestriansToThreat(
//            pVeh->physics_state.worldX,
//            pVeh->physics_state.worldY,
//            pVeh->physics_state.worldZ,
//            pVeh->currentDriverEntityHandle);
//        AI_AlertPedestriansToThreat(v71, v35, pVeh->physics_state.worldZ, pVeh->currentDriverEntityHandle);
//    }
//    if (pVeh->car_vtype != V_MOTORCYCLE || pVeh->status != VEHICLE_STATUS_WRECKED_SLIDING)
//        goto LABEL_53;
//    sprite_number = pVeh->sprite_number;
//    pVeh->current_applied_force = 0;
//    Traffic_SetSpriteIdAndInfo(&pVeh->physics_state, sprite_number + 7);
//    v37 = pVeh->currentVelocitySigned;
//    if (v37 > 0)
//    {
//        v38 = v37 - 1;
//    LABEL_52:
//        pVeh->currentVelocitySigned = v38;
//        goto LABEL_53;
//    }
//    if (v37 < 0)
//    {
//        v38 = v37 + 1;
//        goto LABEL_52;
//    }
//LABEL_53:
//    v39 = pVeh->physics_state.worldZ;
//    if (v39 >= 0)
//    {
//        if (v39 > 20905984)
//            pVeh->physics_state.worldZ = 20905984;
//    }
//    else
//    {
//        pVeh->physics_state.worldZ = pVeh->ground_elevation_baseline;
//    }
//    v40 = pVeh->physics_state.worldZ;
//    pVeh->cached_last_pos_x = worldX - ((worldX - v71) >> 1);
//    pVeh->cached_last_pos_y = worldY - ((worldY - v35) >> 1);
//    pVeh->cached_last_pos_z = v40;
//    v41 = Math_Atan2_FixedPoint(worldY - v35, worldX - v71) & 0x3FF;
//    collision_filter_flags = pVeh->collision_filter_flags;
//    pVeh->visualHeadingAngle = v41;
//    Collision_BuildBoundingMatrix(
//        pVeh->cached_last_pos_x,
//        pVeh->cached_last_pos_y,
//        pVeh->cached_last_pos_z,
//        pVeh->chassis_half_width,
//        pVeh->chassis_half_length,
//        v41,
//        collision_filter_flags,
//        &pVeh->collision_snapshot);
//    if (pVeh->physics_state.worldX != pVeh->cached_last_pos_x
//        || pVeh->cached_last_pos_y != pVeh->physics_state.worldY
//        || pVeh->cached_last_pos_z != pVeh->physics_state.worldZ
//        || pVeh->visualHeadingAngle != pVeh->physics_state.angle
//        || pVeh->airborne_frame_counter
//        || !pVeh->steering_correction_rate)
//    {
//        pVeh->front_axle_pos_x = worldX;
//        pVeh->rear_wheel_angle = pVeh->visualHeadingAngle;
//        pVeh->front_axle_pos_y = worldY;
//        pVeh->rear_axle_pos_x = v71;
//        pVeh->rear_axle_pos_y = v35;
//        Vehicle_UpdateTireTracksAndParticles(pVeh);
//    }
//    v43 = pVeh->currentVelocitySigned;
//    skidmark_distance_counter = pVeh->skidmark_distance_counter;
//    pVeh->wheel_rotation_odometer += v43;
//    if (skidmark_distance_counter < 64)
//        pVeh->skidmark_distance_counter = v43 + skidmark_distance_counter;
//    pVeh->front_wheel_angle &= 0x3FFu;
//    Vehicle_UpdateSteeringAndAlignment(pVeh);
//    if (!pVeh->is_emergency_braking)
//        pVeh->rear_wheel_angle = pVeh->visualHeadingAngle;
//    v45 = pVeh->physics_state.worldY >> 16;
//    v46 = (double)(pVeh->cached_last_pos_y >> 16);
//    pVeh->transform_node.chassisVelocityOffset.x = (double)(pVeh->cached_last_pos_x >> 16)
//        - (double)(pVeh->physics_state.worldX >> 16);
//    pVeh->transform_node.chassisVelocityOffset.y = v46 - (double)v45;
//LABEL_83:
//    if (Vehicle_GetZoneRelativeToViewports(pVeh) == 1
//        && !pVeh->steering_correction_rate
//        && !pVeh->ai_lane_steering_state
//        && pVeh->damagePercent < 100)
//    {
//        if (LOBYTE(pVeh->physics_state.angle))
//        {
//            if (pVeh->currentDriverEntityHandle != -1)
//                Vehicle_ApplyRoadTileHeadingRules(pVeh);
//        }
//    }
//}

//----- (00497220) --------------------------------------------------------
char Vehicle_GetDamagePercent(int16_t vehicleId)
{
    return g_VehicleEntryPool[vehicleId].damagePercent;
}

//----- (00497240) --------------------------------------------------------
void Vehicle_AccumulateDamage(VehicleEntityMaster* param_1, int16_t damageAmount)
{
    float scale;
    int16_t damagePercent; // ax

    damagePercent = param_1->damagePercent;
    if (damagePercent < 100 && param_1->hasCollision != 99)
    {
        damagePercent += damageAmount;
        param_1->damagePercent = damagePercent;
        if (damagePercent > 100)
            param_1->damagePercent = 100;
        if (param_1->driverAIClass == VEHICLE_CONTROL_PARKED)
        {
            damagePercent = param_1->damagePercent;
            if (damagePercent > 25)
            {
                scale = (125 - damagePercent) * 0.01f;
                param_1->thrust = scale * param_1->pCarStaticData->g1_thrust;
            }
        }
    }
}

//----- (004972C0) --------------------------------------------------------
void Vehicle_SetDamage(VehicleEntityMaster* pVehicle, int16_t newDamageValue)
{
    float scale;
    bool v2; // zf

    if (pVehicle->hasCollision != 99)
    {
        v2 = pVehicle->driverAIClass == VEHICLE_CONTROL_PARKED;
        pVehicle->damagePercent = newDamageValue;
        if (v2 && newDamageValue > 25)
        {
            scale = (125 - newDamageValue) * 0.01f;
            pVehicle->thrust = scale * pVehicle->pCarStaticData->g1_thrust;
        }
    }
}

static __inline int16_t Vehicle_MotorcycleRiderHeadingInline(VehicleEntityMaster* vehicle)
{
    return (vehicle->physics_state.angle + vehicle->motorcycle_drift_offset) & 0x3FF;
}

//----- (00497320) --------------------------------------------------------
void Vehicle_ProcessDriverInputs(VehicleEntityMaster* pVehicle) // 100%
{
    GlobalObjectEntry* pGlobalObj;
    PedEntityStruct* pDriverPed;

    /* Check if vehicle is active and not locked by script (+0x88 and +0x233) */
    if (pVehicle->scriptSpawned != 1 || pVehicle->is_law_enforcement_lockable == 1)
        return;

    /* Read player input states */
    pVehicle->isFootbrakePressed = Player_GetIsFootbrakePressedByPedHandle(pVehicle->currentDriverEntityHandle);
    pVehicle->isHandbrakePressed = Player_GetIsHandbrakePressedByPedHandle(pVehicle->currentDriverEntityHandle);
    pVehicle->throttleGearState = Player_GetThrottleDirectionByPedHandle(pVehicle->currentDriverEntityHandle);

    /* Reset residual impulse (Offset +0x17C) */
    pVehicle->residual_impulse_magnitude = 0.0f;

    /* Initialize transform node outputs if X is zero */
    if (IS_FLOAT_ZERO(pVehicle->transform_node.output.x))
    {
        pVehicle->transform_node.output.x = (float)(pVehicle->physics_state.worldX >> 16);
        pVehicle->transform_node.output.y = (float)(pVehicle->physics_state.worldY >> 16);
        pVehicle->transform_node.rotationAngle = -((double)pVehicle->visualHeadingAngle * g_HeadingToRadianScale);
    }

    /* Apply throttle impulse */
    if (Player_GetIsThrottleActiveByPedHandle(pVehicle->currentDriverEntityHandle))
    {
        switch ((int8_t)pVehicle->throttleGearState)
        {
        case -1: /* Reverse */
            if (!pVehicle->airborne_frame_counter)
            {
                switch (pVehicle->car_vtype)
                {
                case V_MOTORCYCLE:
                    pVehicle->residual_impulse_magnitude = pVehicle->thrust * -0.15;
                    break;

                default:
                    pVehicle->residual_impulse_magnitude = pVehicle->thrust * -0.5;
                    break;
                }
            }
            break;

        case 0: /* Neutral */
            pVehicle->residual_impulse_magnitude = 0;
            break;

        case 1: /* Forward */
            if (!pVehicle->airborne_frame_counter)
                pVehicle->residual_impulse_magnitude = pVehicle->thrust;
            break;

        default:
            sys_FatalEngineError(ERR_INVALID_CASE, 461, pVehicle->throttleGearState);
            break;
        }
    }

    /* Handle Motorcycle specific logic (Model ID 37) */
    if (pVehicle->model_id == 37)
    {
        pGlobalObj = Game_GetGlobalObjectById(pVehicle->childAttachmentObject2);
        pDriverPed = Pedestrian_GetFromId(pVehicle->currentDriverEntityHandle);

        if (Player_GetIsHornTauntPressedByPedHandle(pVehicle->currentDriverEntityHandle) && !pVehicle->airborne_frame_counter)
        {
            // Direct calls in the condition force MSVC 4.2 to evaluate the function twice
            if (Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle) < 0)
            {
                pVehicle->motorcycle_drift_offset = (pVehicle->motorcycle_drift_offset + 32) & 0x3FF;
            }
            else if (Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle) > 0)
            {
                pVehicle->motorcycle_drift_offset = (pVehicle->motorcycle_drift_offset - 32) & 0x3FF;
            }
        }

        pGlobalObj->physics.angle = Vehicle_MotorcycleRiderHeadingInline(pVehicle);

        if (pDriverPed->isActivelyFiring)
        {
            Vehicle_TryFireWeapon(pVehicle);
            pDriverPed->isActivelyFiring = 0;
        }

        /* Speed limit cap check on residual impulse */
        if (pVehicle->residual_impulse_magnitude > 0)
        {
            if (abs(pVehicle->currentVelocitySigned) > pVehicle->max_speed)
            {
                pVehicle->residual_impulse_magnitude = 0;
            }
        }
    }

    /* Steering logic: Executed if NOT a motorcycle OR if horn/taunt is NOT pressed */
    if (pVehicle->model_id != 37 || !Player_GetIsHornTauntPressedByPedHandle(pVehicle->currentDriverEntityHandle))
    {
        if (!pVehicle->airborne_frame_counter)
        {
            if (Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle) < 0)
            {
                pVehicle->rotation_radians_orthogonal += pVehicle->pCarStaticData->turn_ratio * -0.017453292519944444;
            }
            else if (Player_GetSteeringAxisDirectionByPedHandle(pVehicle->currentDriverEntityHandle) > 0)
            {
                pVehicle->rotation_radians_orthogonal += pVehicle->pCarStaticData->turn_ratio * 0.017453292519944444;
            }
        }
    }
}

//----- (00497600) --------------------------------------------------------
void Vehicle_InitializeAxlePositions(VehicleEntityMaster* pVeh)
{
    int32_t worldX;
    int32_t worldY;
    int16_t angle;

    Vehicle_UpdateRotationTransforms(pVeh->vehicle_id);
    worldX = pVeh->physics_state.worldX;
    worldY = pVeh->physics_state.worldY;
    pVeh->is_sleeping_flag = 0;
    angle = pVeh->physics_state.angle;
    pVeh->front_axle_pos_x = worldX - g_SineTable[angle] * (pVeh->wheelbase_total_length >> 1);
    pVeh->front_axle_pos_y = worldY - g_SineTable[angle + 256] * (pVeh->wheelbase_total_length >> 1);
    pVeh->rear_axle_pos_x = worldX + g_SineTable[angle] * (pVeh->wheelbase_total_length >> 1);
    pVeh->rear_axle_pos_y = worldY + g_SineTable[angle + 256] * (pVeh->wheelbase_total_length >> 1);
    pVeh->currentVelocitySigned = 0;
}

static __inline bool Vehicle_HasCachedPoseInline(const VehicleEntityMaster* entity)
{
    return entity->cached_last_pos_x == entity->physics_state.worldX
    && entity->cached_last_pos_y == entity->physics_state.worldY
    && entity->cached_last_pos_z == entity->physics_state.worldZ
    && entity->visualHeadingAngle == entity->physics_state.angle
    && !entity->airborne_frame_counter;
}

//----- (00497690) --------------------------------------------------------
void Vehicle_TickMovementFrame(VehicleEntityMaster* entity)
{
    int32_t angle; // edx
    int16_t chassis_half_width; // dx
    struct RenderState* p_physics_state; // edi
    uint8_t external_impulse_state; // al
    int32_t worldY; // eax
    int16_t front_wheel_angle; // ax
    int16_t collision_filter_flags; // [esp-8h] [ebp-1Ch]
    int16_t visualHeadingAngle; // cx
    int16_t currentDriverEntityHandle; // ax

    if (entity->is_sleeping_flag)
    {
        entity->residual_impulse_magnitude = 0.0;
        if (entity->driverAIClass == VEHICLE_CONTROL_PARKED
            && entity->currentDriverEntityHandle > -1
            && !entity->is_input_locked)
        {
            Vehicle_ProcessDriverInputs(entity);
        }

        if (IS_FLOAT_ZERO(entity->transform_node.output.x))
        {
            worldY = entity->physics_state.worldY;
            angle = entity->physics_state.angle;
            entity->transform_node.output.x = (float)(entity->physics_state.worldX >> 16);
            entity->transform_node.output.y = (float)(worldY >> 16);
            entity->transform_node.rotationAngle = -((double)angle * g_HeadingToRadianScale);
        }

        external_impulse_state = entity->external_impulse_state;
        if (external_impulse_state)
        {
            if (external_impulse_state == 2)
            {
                Vector2D* pMag = (Vector2D*)&entity->impulse_magnitude_x;

                if (IS_FLOAT_NONZERO(entity->impulse_magnitude_x) ||
                    IS_FLOAT_NONZERO(entity->impulse_magnitude_y))
                {
                    Transform_ApplyAngularForceVector(
                        &entity->transform_node,
                        0,
                        *(Vector2D*)&entity->impulse_offset_x,
                        *pMag);
                }

                entity->external_impulse_state = 0;
            }
            else if (external_impulse_state == 1)
            {
                entity->external_impulse_state = 2;
            }
        }

        Vehicle_UpdatePhysics(entity);

        if (entity->driverAIClass != VEHICLE_CONTROL_PARKED)
        {
            if (!entity->currentVelocitySigned
                && fabs(entity->transform_node.chassisVelocityOffset.x) < 0.1
                && fabs(entity->transform_node.chassisVelocityOffset.y) < 0.1
                && fabs(entity->transform_node.physics.x) < 0.1
                && fabs(entity->transform_node.physics.y) < 0.1
                && fabs(entity->transform_node.physicsVelocity.x) < 0.1
                && fabs(entity->transform_node.physicsVelocity.y) < 0.1
                && fabs(entity->transform_node.physicsRotationAngle) < 0.1
                && !entity->external_impulse_state)
            {
                Vehicle_InitializeAxlePositions(entity);
            }
        }
        else
        {
            entity->currentVelocitySigned = 0;
        }

        if (!entity->external_impulse_state)
        {
            entity->impulse_magnitude_x = 0.0;
            entity->impulse_magnitude_y = 0.0;
        }
    }
    else if (Vehicle_HasCachedPoseInline(entity))
    {
        Vehicle_CalculateAxleTracking(entity);
    }
    if (entity->is_law_enforcement_lockable == 1)
    {
        currentDriverEntityHandle = entity->currentDriverEntityHandle;
        if (currentDriverEntityHandle != -1 && Pedestrian_GetFromId(currentDriverEntityHandle)->occupant_anim_state == 1)
        {
            entity->transform_node.chassisVelocityOffset.x = 0.0f;
            entity->transform_node.chassisVelocityOffset.y = 0.0f;
            entity->transform_node.chassisAngularVelocityZ = 0.0f;
            entity->transform_node.physics.x = 0.0f;
            entity->transform_node.physics.y = 0.0f;
            entity->transform_node.physicsRotationAngle = 0.0f;
            entity->transform_node.physicsVelocity.x = 0.0f;
            entity->transform_node.physicsVelocity.y = 0.0f;
            entity->transform_node.physicsAngularVelocityZ = 0.0f;
            entity->currentVelocitySigned = 0;
            entity->current_applied_force = 0;
            entity->residual_impulse_magnitude = 0.0f;
        }
    }
    Vehicle_HandleDestruction(entity);
    p_physics_state = &entity->physics_state;
    if (Vehicle_HasCachedPoseInline(entity))
    {
        entity->clamped_speed_snapshot = 0;
        entity->currentVelocitySigned = 0;
    }
    else
    {
        Collision_UnregisterObjectFromGrid(entity, &entity->physics_state);

        if (entity->is_sleeping_flag == 1)
        {
            int32_t dx = abs(p_physics_state->worldX - entity->cached_last_pos_x) >> 16;
            int32_t dy = abs(entity->physics_state.worldY - entity->cached_last_pos_y) >> 16;

            int16_t speed = (int16_t)sqrt(dx * dx + dy * dy);

            entity->clamped_speed_snapshot = speed;
            entity->currentVelocitySigned = speed;
        }

        Collision_UpdateActiveAABB(&entity->collision_snapshot);
        Vehicle_ResolveCollisionImpulse(6u, entity);
        Vehicle_HandleCollisionImpact(6u, entity);
        Vehicle_UpdateGroundAlignment(entity);
        {
            int32_t cachedX;
            int32_t cachedY;
            int32_t cachedZ;
            double v12;
            double v13;

            cachedX = entity->cached_last_pos_x;
            cachedY = entity->cached_last_pos_y;
            cachedZ = entity->cached_last_pos_z;
            entity->physics_state.worldX = cachedX;
            entity->physics_state.worldY = cachedY;
            v12 = entity->physics_state.worldX * 0.000015258789f;
            v13 = entity->physics_state.worldY * 0.000015258789f;
            entity->physics_state.worldZ = cachedZ;
            entity->transform_node.origin.x = v12;
            entity->transform_node.origin.y = v13;
        }

        Tansform_RotateAndTranslate2D(&entity->transform_node);
        visualHeadingAngle = entity->visualHeadingAngle;

        if (entity->physics_state.angle != visualHeadingAngle && g_BypassHeadingInterpolation != -1)
        {
            entity->transform_node.rotationAngle = -((double)visualHeadingAngle * g_HeadingToRadianScale);
        }

        chassis_half_width = entity->chassis_half_width;
        collision_filter_flags = entity->collision_filter_flags;
        entity->physics_state.angle = visualHeadingAngle;

        Collision_BuildBoundingMatrix(
            p_physics_state->worldX,
            entity->physics_state.worldY,
            entity->physics_state.worldZ,
            chassis_half_width,
            entity->chassis_half_length,
            visualHeadingAngle,
            collision_filter_flags,
            &entity->collision_snapshot);

        Vehicle_UpdateCollisionSnapshot(entity);

        {
            int32_t currentX;
            int32_t currentY;
            int32_t currentZ;

            currentY = entity->physics_state.worldY;
            currentZ = entity->physics_state.worldZ;
            currentX = p_physics_state->worldX;
            if ((g_WorldGridTileMapArray[currentZ >> 22][currentY >> 22][currentX >> 22]
                & 0x70) == 0x30
                && (entity->currentVelocitySigned > 2 || entity->is_horn_emitting > 0 || entity->childAttachmentObject2 == 2))
            {
                AI_AlertPedestriansToThreat(
                    currentX,
                    currentY,
                    currentZ,
                    entity->currentDriverEntityHandle);
                AI_AlertPedestriansToThreat(
                    entity->front_axle_pos_x,
                    entity->front_axle_pos_y,
                    entity->physics_state.worldZ,
                    entity->currentDriverEntityHandle);
                AI_AlertPedestriansToThreat(
                    entity->front_axle_pos_x,
                    entity->front_axle_pos_y,
                    entity->physics_state.worldZ,
                    entity->currentDriverEntityHandle);
            }
        }
        SpatialGrid_RegisterObject(
            SPATIAL_TYPE_VEHICLE,
            entity->vehicle_id,
            entity,
            &entity->physics_state,
            p_physics_state->worldX,
            entity->physics_state.worldY);
        entity->residual_impulse_magnitude = 0.0;
    }
    front_wheel_angle = entity->front_wheel_angle;
    if (front_wheel_angle < 896 && front_wheel_angle >= 128)
    {
        if (front_wheel_angle >= 640 && front_wheel_angle < 896)
            entity->binned_heading_axis = HEADING_WEST;
        else if (front_wheel_angle >= 384 && front_wheel_angle < 640)
            entity->binned_heading_axis = HEADING_NORTH;
        else
            entity->binned_heading_axis = HEADING_EAST;
    }
    else
    {
        entity->binned_heading_axis = HEADING_SOUTH;
    }
    if ((entity->pCarStaticData->convertible & 2) != 0)
    {
        if (entity->currentVelocitySigned)
            RenderState_ToggleLayerBitmask(&entity->physics_state, 0xBu);
    }
}

//----- (00497C40) --------------------------------------------------------
void Vehicle_ResetState(VehicleEntityMaster* param_1)
{
    RenderState* physics;
    uint16_t palette_index; // bl
    int16_t vehicle_id; // ax

    physics = &param_1->physics_state;
    Traffic_SetSpriteIdAndInfo(physics, param_1->pCarStaticData->spr_num);
    if (param_1->hasCollision != 99)
        param_1->damagePercent = 0;
    palette_index = param_1->palette_index;
    PhysicsState_SetPaletteId(physics, palette_index);
    vehicle_id = param_1->vehicle_id;
    param_1->palette_index = palette_index;
    Vehicle_UpdateRotationTransforms(vehicle_id);
}

//----- (00497CB0) --------------------------------------------------------
void Vehicle_ResetAttachedObjects(VehicleEntityMaster* param_1)
{
    int16_t childAttachmentObject1; // ax

    if (param_1->model_id != 37)
    {
        childAttachmentObject1 = param_1->childAttachmentObject1;
        if (childAttachmentObject1 == 1 || childAttachmentObject1 == 2)
        {
            RenderState_ClearFlag(&param_1->physics_state, 0xFu);
            RenderState_ClearFlag(&param_1->physics_state, 0x10u);
            param_1->childAttachmentObject1 = 0;
        }
        if (param_1->childAttachmentObject2)
            param_1->childAttachmentObject2 = 0;
    }
}

//----- (00497D10) --------------------------------------------------------
void Vehicle_IfModel37_SetChildAttachment1(VehicleEntityMaster* a1)
{
    if (a1->model_id != 37)
    {
        if (!a1->childAttachmentObject1)
        {
            a1->childAttachmentObject1 = 1;
            a1->attachmentAnimTimer = 0;
        }
        if (!a1->childAttachmentObject2)
            a1->childAttachmentObject2 = 1;
    }
}

//----- (00497D50) --------------------------------------------------------
int16_t Vehicle_IsWithinAnyPlayerView(VehicleEntityMaster* param_1)
{
    int32_t worldY; // ebx
    int32_t v2; // edi
    int16_t FirstId; // ax
    int32_t v4; // ebx
    int32_t v5; // esi
    MapRect* ViewBoundsPtr; // eax
    int32_t view_scale; // edx

    v2 = param_1->physics_state.worldX >> 16;
    worldY = param_1->physics_state.worldY;
    FirstId = PlayerList_GetFirstId();
    v4 = worldY >> 16;
    if (FirstId >= 0)
    {
        do
        {
            v5 = FirstId;
            ViewBoundsPtr = Player_GetViewBoundsPtr(FirstId);
            view_scale = ViewBoundsPtr->view_scale;
            if (ViewBoundsPtr->min_x - view_scale <= v2
                && ViewBoundsPtr->min_y - view_scale <= v4
                && view_scale + ViewBoundsPtr->max_x >= v2
                && view_scale + ViewBoundsPtr->max_y >= v4)
            {
                return 1;
            }
            FirstId = PlayerList_GetNextId(v5);
        } while (FirstId >= 0);
    }
    return 0;
}

//----- (00497DD0) --------------------------------------------------------
int16_t Player_IsCoordinateNearViewport(int32_t worldX, int32_t worldY) // 100%
{
    int16_t x = (int16_t)(worldX >> 16);
    int16_t y = (int16_t)(worldY >> 16);
    int16_t id;
    MapRect* view;

    for (id = PlayerList_GetFirstId(); id >= 0; id = PlayerList_GetNextId(id))
    {
        view = Player_GetViewBoundsPtr(id);
        if (view->min_x - 640 <= x
            && view->min_y - 640 <= y
            && view->max_x + 640 >= x
            && view->max_y + 640 >= y)
        {
            return 1;
        }
    }

    return 0;
}

//----- (00497E50) --------------------------------------------------------
void Traffic_ManagerTick()
{
    int32_t v19; // edi
    VehicleEntityMaster* v0; // esi
    int16_t v6; // dx
    int16_t driverAIClass; // ax
    int16_t v8; // bx
    int16_t is_horn_emitting; // ax
    int16_t despawn_countdown_timer; // ax
    int16_t v11; // ax
    int16_t hasCollision; // ax
    int16_t currentVelocitySigned; // ax
    int16_t bombDetonationTimer; // cx
    int16_t status; // ax
    int32_t v20; // ebx
    int16_t i; // ax
    int32_t v22; // ebp
    MapRect* v23; // eax
    int16_t childAttachmentObject1; // ax
    int16_t v25; // ax
    int16_t v26; // ax
    int16_t damagePercent; // ax
    int16_t v28; // ax
    int16_t v29; // ax
    int16_t j; // ax
    int32_t v31; // edi
    PedEntityStruct* v32; // eax
    int16_t v33; // di
    int32_t worldZ; // eax
    int16_t currentDriverEntityHandle; // ax
    int16_t k; // ax
    int32_t v37; // esi
    int16_t vehicleId; // [esp+12h] [ebp-Ah]
    int32_t vehicleId_2; // [esp+14h] [ebp-8h]

    g_arrPlayerNearbyVehicleCount[0] = 0;
    g_arrPlayerNearbyVehicleCount[1] = 0;
    g_arrPlayerNearbyVehicleCount[2] = 0;
    g_arrPlayerNearbyVehicleCount[3] = 0;
    g_nVisibleVehicleCount = 0;

    for (vehicleId = 0; vehicleId < g_NextAvailableTrafficId; ++vehicleId)
    {
        v0 = &g_VehicleEntryPool[vehicleId];
        if (v0->status != VEHICLE_STATUS_UNASSIGNED)
        {
            v0->is_visible_to_player = 0;
            v6 = Vehicle_IsWithinSimulationBoundsInline(&v0->physics_state);

            driverAIClass = v0->driverAIClass;
            v8 = driverAIClass != VEHICLE_CONTROL_DIRECT;
            if (driverAIClass == VEHICLE_CONTROL_ROAD_AI_03
                && g_RoadSegments[v0->road_segment_id].scriptAiMode == AI_MODE_CRUISE)
            {
                v8 = 0;
            }

            if (v6 == 1 || v0->is_engine_burning || v0->bIsMissionCritical || v8 == 1 || v0->bForceSimActive)
                v0->is_visible_to_player = 1;


            if (!v0->currentVelocitySigned)
                v0->sim_table_index = vehicleId;

            if (v0->driverAIClass != VEHICLE_CONTROL_PARKED
                && v0->is_horn_emitting > 0
                && v0->pCarStaticData->horn < 0x3Cu)
            {
                if (v0->hornAudioVariationId == -1)
                    v0->hornAudioVariationId = Math_GetRandomShort() % 10;

                is_horn_emitting = v0->is_horn_emitting;

                if (is_horn_emitting > 49)
                    v0->is_horn_emitting = 49;
                else
                    v0->is_horn_emitting = is_horn_emitting - 1;
            }

            despawn_countdown_timer = v0->despawn_countdown_timer;
            if (despawn_countdown_timer > 0)
            {
                v11 = despawn_countdown_timer - 1;
                v0->despawn_countdown_timer = v11;
                if (!v11)
                    v0->scriptSpawned = 1;
            }
            if (v0->is_visible_to_player == 1)
            {
                ++g_nVisibleVehicleCount;
                hasCollision = v0->hasCollision;
                if (hasCollision == 2)
                {
                    ++v0->currentVelocitySigned;
                }
                else if (hasCollision == 3)
                {
                    v0->hasCollision = 1;
                    v0->ai_lane_steering_state = 0;
                    v0->target_lane_pixel_offset = 32;
                }
                if (v0->hasCollision != 1)
                {
                    currentVelocitySigned = v0->currentVelocitySigned;
                    if (currentVelocitySigned > 0)
                    {
                        v0->currentVelocitySigned = currentVelocitySigned - 1;
                        v0->current_applied_force = 0;
                    }
                }
                switch (v0->spawnAIPhase)
                {
                case 2:
                    if (v0->bombDetonationTimer-- == 0)
                        goto LABEL_50;
                    if (v0->bombDetonationTimer == 124)
                        HUD_ShowBombSetNotification(125);
                    break;
                case 4:
                    if (g_nScriptDamageThreshold < v0->damagePercent)
                        goto LABEL_50;
                    break;
                case 5:
                    if ((3 * v0->max_speed) >> 2 < v0->currentVelocitySigned)
                    {
                        HUD_PrintTextMessage(s_Text_Click, 1u);
                        v0->spawnAIPhase = 6;
                    }
                    break;
                case 6:
                    if (v0->max_speed >> 1 > v0->currentVelocitySigned)
                    {
                    LABEL_50:
                        Vehicle_SpawnMultipleExplosions(vehicleId);
                        v0->spawnAIPhase = 0;
                    }
                    break;
                default:
                    break;
                }
                if (g_bSpecialModelFireEventActive)
                {
                    if (v0->model_id == 9)
                    {
                        if (v0->is_engine_burning)
                        {
                            if (Vehicle_AdvanceSpecialFireStageInline(vehicleId) == 1)
                                g_bSpecialModelFireEventActive = 0;
                        }
                    }
                }
                status = v0->status;
                if (status == VEHICLE_STATUS_BIKE_RIDER_TRANSITION && v0->car_vtype == V_MOTORCYCLE)
                {
                    Traffic_SetSpriteIdAndInfo(&v0->physics_state, v0->sprite_number + 9);
                    v0->motorcycle_drift_offset = 0;
                }
                else if (status == VEHICLE_STATUS_NORMAL
                    && v0->car_vtype == V_MOTORCYCLE
                    && !v0->motorcycle_drift_offset)
                {
                    Traffic_SetSpriteIdAndInfo(&v0->physics_state, v0->sprite_number);
                }
                switch (v0->driverAIClass)
                {
                case VEHICLE_CONTROL_DISABLED:
                case VEHICLE_CONTROL_PARKED:
                    break;
                case VEHICLE_CONTROL_DIRECT:
                    Vehicle_Physics_UpdateTerrainAndEdgeTracking(v0);
                    v19 = v0->physics_state.worldX >> 16;
                    v20 = v0->physics_state.worldY >> 16;
                    for (i = PlayerList_GetFirstId(); i >= 0; i = PlayerList_GetNextId(v22))
                    {
                        v22 = i;
                        v23 = Player_GetViewBoundsPtr(i);
                        if (v23->min_x - 320 <= v19
                            && v23->min_y - 320 <= v20
                            && v23->max_x + 320 >= v19
                            && v23->max_y + 320 >= v20)
                        {
                            ++g_arrPlayerNearbyVehicleCount[v22];
                        }
                    }
                    break;
                case VEHICLE_CONTROL_SERVICE_ROUTE:
                    Traffic_UpdateVehicleNavigation_AI2(v0);
                    break;
                case VEHICLE_CONTROL_ROAD_AI_03:
                    if (v0->hasCollision)
                        Traffic_UpdateVehicleNavigation_AI3(v0);
                    break;
                case VEHICLE_CONTROL_PURSUIT_AI_09:
                    Traffic_UpdateVehicleNavigation_AI9(v0);
                    break;
                case VEHICLE_CONTROL_SCRIPT_AI_0A:
                    Traffic_UpdateVehicleNavigation(v0);
                    break;
                case VEHICLE_CONTROL_PATH_TRACKING:
                    Vehicle_UpdateAIPathing(v0);
                    break;
                default:
                    sys_FatalEngineError(ERR_INVALID_CASE, 382, v0->driverAIClass);
                }
                childAttachmentObject1 = v0->childAttachmentObject1;
                if (childAttachmentObject1 == 1 || childAttachmentObject1 == 2)
                {
                    v25 = v0->attachmentAnimTimer + 1;
                    v0->attachmentAnimTimer = v25;
                    if (v25 == 8)
                    {
                        v0->attachmentAnimTimer = 0;
                        RenderState_ClearFlag(&v0->physics_state, v0->childAttachmentObject1 + 14);
                        v26 = v0->childAttachmentObject1 + 1;
                        v0->childAttachmentObject1 = v26;
                        if (v26 == 3)
                            v0->childAttachmentObject1 = 1;
                        RenderState_SetTextureFlagValidated(&v0->physics_state, v0->childAttachmentObject1 + 14);
                    }
                }
                if (v0->is_visible_to_player || v0->driverAIClass == VEHICLE_CONTROL_PARKED)
                {
                    ++v0->weaponCooldownTimer;
                    if (v0->is_visible_to_player == 1)
                    {
                        Traffic_ManageJunctionFlow(v0);
                        Vehicle_TickMovementFrame(v0);
                    }
                    if (World_GetCurrentStyleIdForCity() != 2)
                    {
                        if (Map_QueryTileAttributes(
                            1,
                            v0->physics_state.worldX >> 22,
                            v0->physics_state.worldY >> 22,
                            v0->physics_state.worldZ >> 22))
                        {
                            damagePercent = v0->damagePercent;
                            if (damagePercent < 100 && v0->hasCollision != 99)
                            {
                                v28 = damagePercent + 5;
                                v0->damagePercent = v28;
                                if (v28 > 100)
                                    v0->damagePercent = 100;
                                if (v0->driverAIClass == VEHICLE_CONTROL_PARKED)
                                {
                                    v29 = v0->damagePercent;
                                    if (v29 > 25)
                                        v0->thrust = v0->pCarStaticData->g1_thrust * ((125 - v29) * 0.0099999998f);
                                }
                            }
                        }
                    }
                    if (v0->waterImmersionState > 0)
                    {
                        if (v0->model_id != 47)
                        {
                            for (j = PlayerList_GetFirstId(); j >= 0; j = PlayerList_GetNextId(v31))
                            {
                                v31 = j;
                                if (Player_GetPedHandle(j) == v0->currentDriverEntityHandle)
                                {
                                    v32 = Pedestrian_GetFromId(v0->currentDriverEntityHandle);
                                    RenderState_CopyLocation(&v32->physics, &v0->physics_state);
                                    Player_SetLastVehicleParams(v31, VINTERACTION_STATE_ON_FOOT, v0->currentDriverEntityHandle);
                                    Player_SetTargetVehicleParams(v31, VINTERACTION_STATE_ON_FOOT, v0->currentDriverEntityHandle);
                                    Audio_SetDefaultAmbientVolumes(6);
                                }
                            }
                        }

                        if (v0->waterImmersionState != 9)
                        {
                            GlobalObject_SpawnAmbientEntity(
                                v0->physics_state.worldX,
                                v0->physics_state.worldY,
                                v0->physics_state.worldZ + 1,
                                54,
                                v0->physics_state.angle);

                            for (v33 = 0; v33 < 4; ++v33) 
                            {
                                if ((g_WorldGridTileMapArray[((int32_t)(v0->physics_state.worldZ & 0xFFC0003F) >> 22)]
                                    [v0->collision_footprint.corner_y[v33] >> 22]
                                    [(v0->collision_footprint.corner_x[v33] >> 22)]
                                    & 0x70) == 0x10)
                                {
                                    GlobalObject_SpawnAmbientEntity(
                                        v0->collision_footprint.corner_x[v33],
                                        v0->collision_footprint.corner_y[v33],
                                        v0->physics_state.worldZ + 1,
                                        54,
                                        v0->physics_state.angle);
                                }
                            }

                            if (v0->waterImmersionState != 9)
                                v0->waterImmersionState = 8;
                        }

                        v0->driverAIClass = VEHICLE_CONTROL_DIRECT;
                        Event_ClearEntityPathHook(vehicleId + 620);
                        if (v0->hasCollision != 99)
                        {
                            v0->damagePercent = 101;
                            if (v0->driverAIClass == VEHICLE_CONTROL_PARKED)
                                v0->thrust = v0->pCarStaticData->g1_thrust * 0.23999999f;
                        }
                        if (v0->model_id == 47)
                        {
                            currentDriverEntityHandle = v0->currentDriverEntityHandle;
                            if (currentDriverEntityHandle > -1)
                                Pedestrian_SetHealthPercentage(currentDriverEntityHandle, 100);
                        }
                        if (v0->attachedChildCount)
                        {
                            GlobalObject_FreeAllByOwner(v0->vehicle_id);
                            v0->attachedChildCount = 0;
                        }
                        Vehicle_Teardown(vehicleId);
                    }
                }
            }
            if (v0->hasCollision == 4)
                v0->hasCollision = 1;
        }
    }
    if (g_bShowVehicleDebugOverlay)
    {
        HUD_DismissNotificationByType(0x63u);
        sprintf(g_szStringScratchpad, "cars : %d", g_nVisibleVehicleCount);
        HUD_PrintTextMessage(g_szStringScratchpad, 0x63u);
    }
    for (k = PlayerList_GetFirstId(); k >= 0; k = PlayerList_GetNextId(v37))
    {
        v37 = k;
        Traffic_Director_ProcessSpawning(k, g_arrPlayerNearbyVehicleCount[k]);
    }
}

//----- (00498740) --------------------------------------------------------
void Vehicle_Teardown(int16_t vehicleId)
{
    int32_t vehicleIndex = vehicleId; // esi
    int16_t v2; // ax
    RoadSegment* v3; // ebx
    int16_t currentDriverEntityHandle; // ax
    PedEntityStruct* v5; // eax
    PedEntityStruct* v6; // ebp
    int16_t waterImmersionState; // ax
    int16_t road_segment_id; // eax
    RoadSegment* RoadSegment; // eax
    PedEntityStruct* v11; // ebx
    int16_t childAttachmentObject2; // ax
    int16_t childAttachmentObject1; // ax
    int16_t v14; // ax

    if (g_VehicleEntryPool[vehicleIndex].model_id == 4
        && (v2 = g_VehicleEntryPool[vehicleIndex].road_segment_id, v2 > -1)
        && (v3 = Game_GetRoadSegment(v2), v3->isDepotSpawnedVehicle == 1))
    {
        g_VehicleEntryPool[vehicleIndex].damagePercent = 0;
        if (g_VehicleEntryPool[vehicleIndex].driverAIClass != VEHICLE_CONTROL_ROAD_AI_03)
        {
            Collision_UnregisterObjectFromGrid(
                &g_VehicleEntryPool[vehicleIndex],
                &g_VehicleEntryPool[vehicleIndex].physics_state);

            currentDriverEntityHandle = g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle;

            if (currentDriverEntityHandle != -1 && g_VehicleEntryPool[vehicleIndex].waterImmersionState != 9)
            {
                v5 = Pedestrian_GetFromId(currentDriverEntityHandle);
                v5->attachmentType = 0;
                v5->combatState = COMBAT_STATE_NONE;
                v5->ai_role = PED_AI_ROLE_WANDERER;
                v6 = v5;
                Pedestrian_SetHealthPercentage(g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle, 0);
                if (g_VehicleEntryPool[vehicleIndex].waterImmersionState == 8)
                {
                    v6->ai_role = PED_AI_ROLE_TERRAIN_HAZARD_18;
                    g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle = -1;
                }
            }
        }
        waterImmersionState = g_VehicleEntryPool[vehicleIndex].waterImmersionState;
        if (waterImmersionState != 9)
        {
            if (waterImmersionState == 8)
                g_VehicleEntryPool[vehicleIndex].waterImmersionState = 9;
            v3->scriptAiMode = AI_MODE_ABORT_DESPAWN;
        }
        g_VehicleEntryPool[vehicleIndex].driverAIClass = VEHICLE_CONTROL_ROAD_AI_03;
    }
    else
    {
        Script_RemoveFromActiveVehicleCount(vehicleIndex);
        Collision_UnregisterObjectFromGrid(
            &g_VehicleEntryPool[vehicleIndex],
            &g_VehicleEntryPool[vehicleIndex].physics_state);
        g_VehicleEntryPool[vehicleIndex].hasCollision = 0;
        g_VehicleEntryPool[vehicleIndex].status = VEHICLE_STATUS_UNASSIGNED;
        g_VehicleEntryPool[vehicleIndex].waterImmersionState = 0;
        g_VehicleEntryPool[vehicleIndex].is_engine_burning = 0;
        g_VehicleEntryPool[vehicleIndex].is_visible_to_player = 0;

        road_segment_id = g_VehicleEntryPool[vehicleIndex].road_segment_id;

        if (road_segment_id > -1)
        {
            if (g_ActiveProcessingSlotId == road_segment_id)
                g_ActiveProcessingSlotId = -1;

            RoadSegment = Game_GetRoadSegment(road_segment_id);

            if (RoadSegment)
                RoadSegment->controllerSlotState = 0;
        }

        currentDriverEntityHandle = g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle;

        if (currentDriverEntityHandle != -1)
        {
            v11 = Pedestrian_GetFromId(currentDriverEntityHandle);
            v11->attachmentType = 0;
            v11->combatState = COMBAT_STATE_NONE;
            v11->ai_role = PED_AI_ROLE_WANDERER;
            if (g_VehicleEntryPool[vehicleIndex].model_id != 47)
            {
                Pedestrian_SetHealthPercentage(g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle, 0);

                if (g_VehicleEntryPool[vehicleIndex].waterImmersionState == 8)
                    v11->ai_role = PED_AI_ROLE_TERRAIN_HAZARD_18;

                g_VehicleEntryPool[vehicleIndex].currentDriverEntityHandle = -1;
            }
        }
        if (g_VehicleEntryPool[vehicleIndex].model_id == 37)
        {
            childAttachmentObject2 = g_VehicleEntryPool[vehicleIndex].childAttachmentObject2;
            if (childAttachmentObject2)
                Projectile_DestroyEntity(childAttachmentObject2);
            childAttachmentObject1 = g_VehicleEntryPool[vehicleIndex].childAttachmentObject1;
            if (childAttachmentObject1)
                Projectile_DestroyEntity(childAttachmentObject1);
        }
        if (g_VehicleEntryPool[vehicleIndex].model_id == 42)
        {
            v14 = g_VehicleEntryPool[vehicleIndex].childAttachmentObject1;
            if (v14)
            {
                Projectile_DestroyEntity(v14);
                PursuitGroups_RemoveVehicleId(vehicleIndex);
            }
        }

        g_VehicleEntryPool[vehicleIndex].childAttachmentObject1 = 0;
        g_VehicleEntryPool[vehicleIndex].doors_locked = 0;
    }
}

//----- (00498990) --------------------------------------------------------
int16_t Vehicle_GetDoorFrame(int16_t a1)
{
    return g_VehicleEntryPool[a1].doorAnimFrame;
}

//----- (004989B0) --------------------------------------------------------
int16_t Vehicle_StepOpenDoor(int16_t vehicleId)
{
    int16_t v1; // si
    int16_t doorAnimFrame; // ax
    int16_t v3; // ax

    v1 = 0;
    doorAnimFrame = g_VehicleEntryPool[vehicleId].doorAnimFrame;
    if (doorAnimFrame)
        RenderState_ClearFlag(&g_VehicleEntryPool[vehicleId].physics_state, doorAnimFrame + 5);
    v3 = g_VehicleEntryPool[vehicleId].doorAnimFrame + 1;
    g_VehicleEntryPool[vehicleId].doorAnimFrame = v3;
    if (v3 == 5)
    {
        g_VehicleEntryPool[vehicleId].doorAnimFrame = 4;
        v1 = 1;
    }
    RenderState_SetTextureFlagValidated(
        &g_VehicleEntryPool[vehicleId].physics_state,
        g_VehicleEntryPool[vehicleId].doorAnimFrame + 5);
    return v1;
}

static __inline int16_t Vehicle_DecrementTextureStageInline(RenderState* state, int16_t* stage, int32_t flagBase)
{
    if (*stage)
    {
        RenderState_ClearFlag(state, *stage + flagBase);
        --*stage;
    }
    return *stage;
}

//----- (00498A30) --------------------------------------------------------
int16_t Vehicle_StepCloseDoor(int16_t vehicleId)
{
    int16_t result = 0;
    int16_t currentStage;
    currentStage = Vehicle_DecrementTextureStageInline(&g_VehicleEntryPool[vehicleId].physics_state,
        &g_VehicleEntryPool[vehicleId].doorAnimFrame, 5);
    if (!currentStage)
        result = 1;
    if (currentStage)
        RenderState_SetTextureFlagValidated(&g_VehicleEntryPool[vehicleId].physics_state, currentStage + 5);
    return result;
}

//----- (00498AA0) --------------------------------------------------------
int16_t Vehicle_StepCranePickupCar(int16_t vehicleId)
{
    int16_t v1; // si
    int16_t craneLiftHeight; // ax
    int16_t v3; // ax

    v1 = 0;
    craneLiftHeight = g_VehicleEntryPool[vehicleId].craneLiftHeight;
    if (craneLiftHeight)
        RenderState_ClearFlag(&g_VehicleEntryPool[vehicleId].physics_state, craneLiftHeight + 10);
    v3 = g_VehicleEntryPool[vehicleId].craneLiftHeight + 1;
    g_VehicleEntryPool[vehicleId].craneLiftHeight = v3;
    if (v3 == 5)
    {
        g_VehicleEntryPool[vehicleId].craneLiftHeight = 4;
        v1 = 1;
    }
    RenderState_SetTextureFlagValidated(
        &g_VehicleEntryPool[vehicleId].physics_state,
        g_VehicleEntryPool[vehicleId].craneLiftHeight + 10);
    return v1;
}

//----- (00498B20) --------------------------------------------------------
int16_t Vehicle_StepCraneLowerCar(int16_t vehicleId)
{
    int16_t result = 0;
    int16_t currentStage;
    currentStage = Vehicle_DecrementTextureStageInline(&g_VehicleEntryPool[vehicleId].physics_state,
        &g_VehicleEntryPool[vehicleId].craneLiftHeight, 10);
    if (!currentStage)
        result = 1;
    if (currentStage)
        RenderState_SetTextureFlagValidated(&g_VehicleEntryPool[vehicleId].physics_state, currentStage + 10);
    return result;
}

//----- (00498B90) --------------------------------------------------------
int16_t Vehicle_IntensifyFireStage(int16_t vehicleId)
{
    int16_t v1; // si
    int16_t fireProgressionStage; // ax
    int16_t v3; // ax

    v1 = 0;
    fireProgressionStage = g_VehicleEntryPool[vehicleId].fireProgressionStage;
    if (fireProgressionStage)
        RenderState_ClearFlag(&g_VehicleEntryPool[vehicleId].physics_state, fireProgressionStage + 10);
    v3 = g_VehicleEntryPool[vehicleId].fireProgressionStage;
    if (v3 == 4)
        v1 = 1;
    else
        g_VehicleEntryPool[vehicleId].fireProgressionStage = v3 + 1;
    RenderState_SetTextureFlagValidated(
        &g_VehicleEntryPool[vehicleId].physics_state,
        g_VehicleEntryPool[vehicleId].fireProgressionStage + 10);
    return v1;
}

//----- (00498C10) --------------------------------------------------------
int16_t Vehicle_SuppressFireStage(int16_t vehicleId)
{
    int16_t result = 0;
    int16_t currentStage;
    currentStage = Vehicle_DecrementTextureStageInline(&g_VehicleEntryPool[vehicleId].physics_state,
        &g_VehicleEntryPool[vehicleId].fireProgressionStage, 10);
    if (!currentStage)
        result = 1;
    if (currentStage)
        RenderState_SetTextureFlagValidated(&g_VehicleEntryPool[vehicleId].physics_state, currentStage + 10);
    return result;
}

//----- (00498C80) --------------------------------------------------------
void Vehicle_SetAIState(int16_t vehicleId, int16_t aiState)
{
    int16_t v2; // ecx

    v2 = vehicleId;
    g_VehicleEntryPool[v2].hasCollision = aiState;
    g_VehicleEntryPool[v2].aiActionOverrideState = 0;
    g_VehicleEntryPool[v2].current_applied_force = 0;
}

//----- (00498CC0) --------------------------------------------------------
int16_t Vehicle_GetCurrentVelocityById(int16_t vehicleId)
{
    return g_VehicleEntryPool[vehicleId].currentVelocitySigned;
}

//----- (00498CE0) --------------------------------------------------------
void Vehicle_SetDriver(int16_t vehicleId, int16_t pedId)
{
    int16_t v2; // ecx

    v2 = vehicleId;
    g_VehicleEntryPool[v2].currentDriverEntityHandle = pedId;
    if (!g_VehicleEntryPool[v2].despawn_countdown_timer && !g_VehicleEntryPool[vehicleId].scriptSpawned && pedId != -1)
        g_VehicleEntryPool[vehicleId].despawn_countdown_timer = 4;
}

//----- (00498D30) --------------------------------------------------------
int16_t Vehicle_AI_UpdateSteeringServo(VehicleEntityMaster* param_1, int16_t targetSteerAngle)
{
    struct car_info_struct* pCarStaticData;
    int16_t delta;
    int16_t result;

    pCarStaticData = param_1->pCarStaticData;
    delta = (targetSteerAngle - param_1->front_wheel_angle) & 0x3FF;
    if (delta > 0x200)
        delta = -delta;

    result = 1;
    if (param_1->front_wheel_angle == targetSteerAngle)
    {
        result = 0;
        param_1->currentVelocitySigned = 0;
        param_1->current_applied_force = 0;
    }

    if (param_1->braking_deceleration_limit < param_1->currentVelocitySigned)
        param_1->currentVelocitySigned -= 2;

    if (param_1->max_speed - pCarStaticData->handling > param_1->currentVelocitySigned)
    {
        /* too slow to steer hard: just start a gentle correction */
        if (!param_1->steering_correction_rate)
        {
            if (delta > 0)
            {
                param_1->steering_correction_rate = 32;
                param_1->is_auto_aligning = 0;
            }
            else if (delta < 0)
            {
                param_1->steering_correction_rate = -32;
                param_1->is_auto_aligning = 0;
            }
        }
        return 0;
    }

    if (targetSteerAngle - param_1->steering_correction_rate > param_1->front_wheel_angle
        || targetSteerAngle + param_1->steering_correction_rate < param_1->front_wheel_angle)
    {
        if (delta > 0)
        {
            param_1->steering_correction_rate = 32;
            param_1->is_auto_aligning = 0;
            param_1->is_emergency_braking = 1;
            param_1->current_applied_force = pCarStaticData->acceleration;
            param_1->baseSteeringLimit = 32;
        }
        else if (delta < 0)
        {
            param_1->steering_correction_rate = -32;
            param_1->is_auto_aligning = 0;
            param_1->is_emergency_braking = 1;
            param_1->current_applied_force = pCarStaticData->acceleration;
            param_1->baseSteeringLimit = -32;
        }
    }
    else
    {
        /* within one correction step: snap to the target angle */
        result = 0;
        param_1->is_emergency_braking = 0;
        param_1->steering_correction_rate = 0;
        param_1->front_wheel_angle = targetSteerAngle;
        param_1->current_applied_force = 0;
    }
    return result;
}

//----- (00498EB0) --------------------------------------------------------
int16_t Vehicle_GetIsConvertible(int16_t vehicleId)
{
    int32_t flags;
    if (vehicleId < 0)
        sys_FatalEngineError(ERR_INVALID_CAR_NUMBER_F1, 332, vehicleId);
    flags = g_VehicleEntryPool[vehicleId].pCarStaticData->convertible;
    return (flags & 1) != 0;
}

//----- (00498F00) --------------------------------------------------------
int16_t Vehicle_IsSteeringCorrectionRateNonZero(VehicleEntityMaster* param_1)
{
    return param_1->steering_correction_rate != 0;
}

//----- (00498F10) --------------------------------------------------------
void Vehicle_SetAiLaneStreetingStateFour(VehicleEntityMaster* param_1)
{
    param_1->ai_lane_steering_state = 4;
}

//----- (00498F20) --------------------------------------------------------
void Vehicle_SetLaneStreetStateThree(VehicleEntityMaster* param_1)
{
    param_1->ai_lane_steering_state = 3;
}

//----- (00498F30) --------------------------------------------------------
uint16_t Vehicle_HasNoAttachedChildren(VehicleEntityMaster* param_1)
{
    return param_1->attachedChildCount > 0;
}

//----- (00498F50) --------------------------------------------------------
int16_t Vehicle_GetIsStopped(VehicleEntityMaster* param_1)
{
    return param_1->currentVelocitySigned > 0;
}

//----- (00498F60) --------------------------------------------------------
int16_t Vehicle_GetBinnedHeadingAxis(VehicleEntityMaster* param_1)
{
    return param_1->binned_heading_axis;
}

//----- (00498F70) --------------------------------------------------------
int16_t Vehicle_GetLockedLaneAxis(VehicleEntityMaster* param_1)
{
    return param_1->locked_lane_axis;
}

//----- (00498F80) --------------------------------------------------------
void Vehicle_ForceVehicleBrake(VehicleEntityMaster* param_1)
{
    param_1->is_emergency_braking = 1;
    param_1->residual_impulse_magnitude = 0.0;
}

//----- (00498FA0) --------------------------------------------------------
void Vehicle_SetEmergencyBrakingZero(VehicleEntityMaster* pVehicle)
{
    pVehicle->is_emergency_braking = 0;
}

//----- (00498FB0) --------------------------------------------------------
uint8_t Vehicle_GetTileX(VehicleEntityMaster* a1)
{
    return a1->physics_state.worldX >> 22;
}

//----- (00498FC0) --------------------------------------------------------
uint8_t Vehicle_GetTileY(VehicleEntityMaster* a1)
{
    return a1->physics_state.worldY >> 22;
}

//----- (00498FD0) --------------------------------------------------------
int Vehicle_GetTileZ(VehicleEntityMaster* param_1)
{
    return param_1->physics_state.worldZ >> 22;
}

//----- (00498FE0) --------------------------------------------------------
int Vehicle_GetWorldX(VehicleEntityMaster* param_1)
{
    return param_1->physics_state.worldX;
}

//----- (00498FF0) --------------------------------------------------------
int Vehicle_GetWorldY(VehicleEntityMaster* param_1)
{
    return param_1->physics_state.worldY;
}

//----- (00499000) --------------------------------------------------------
int Vehicle_GetWorldZ(VehicleEntityMaster* param_1)
{
    return param_1->physics_state.worldZ;
}

//----- (00499010) --------------------------------------------------------
int16_t Vehicle_GetVehicleCurrentPathIndex(VehicleEntityMaster* param_1)
{
    return param_1->current_path_index;
}

//----- (00499020) --------------------------------------------------------
void Vehicle_AddOneToCurrentPathIndex(VehicleEntityMaster* param_1)
{
    ++param_1->current_path_index;
}

//----- (00499030) --------------------------------------------------------
void Vehicle_SetCurrentPathIndexZero(VehicleEntityMaster* a1)
{
    a1->current_path_index = 0;
}

//----- (00499040) --------------------------------------------------------
int16_t Vehicle_GetCurrentVelocity(VehicleEntityMaster* a1)
{
    return a1->currentVelocitySigned;
}

//----- (00499050) --------------------------------------------------------
int16_t Vehicle_GetMaxSpeed(VehicleEntityMaster* param_1)
{
    return param_1->max_speed;
}

//----- (00499060) --------------------------------------------------------
void Vehicle_SetCurrentVelocitySigned(VehicleEntityMaster* pVehicle, int16_t currentVelocitySigned)
{
    pVehicle->currentVelocitySigned = currentVelocitySigned;
}

//----- (00499070) --------------------------------------------------------
void Vehicle_ForceBrakingVelocityCap(VehicleEntityMaster* param_1)
{
    param_1->currentVelocitySigned = param_1->braking_deceleration_limit;
}

//----- (00499080) --------------------------------------------------------
void Vehicle_AddOneToCurrentVelocity(VehicleEntityMaster* param_1)
{
    ++param_1->currentVelocitySigned;
}

//----- (00499090) --------------------------------------------------------
void Vehicle_SubtractOneToCurrentVelocity(VehicleEntityMaster* a1)
{
    --a1->currentVelocitySigned;
}

//----- (004990A0) --------------------------------------------------------
void Vehicle_CheckLaneAlignmentBreakout(VehicleEntityMaster* param_1)
{
    if (!param_1->steering_correction_rate
        || abs(param_1->is_auto_aligning) >= 0x100 && param_1->last_cardinal_axis != param_1->binned_heading_axis)
    {
        param_1->is_auto_aligning = 0;
        param_1->steering_correction_rate = 0;
        param_1->last_cardinal_axis = param_1->binned_heading_axis;
    }
}

//----- (00499100) --------------------------------------------------------
void Vehicle_CancelLaneAlignment(VehicleEntityMaster* param_1)
{
    BinnedHeadingAxis binned_heading_axis; // dx

    binned_heading_axis = param_1->binned_heading_axis;
    param_1->is_auto_aligning = 0;
    param_1->steering_correction_rate = 0;
    param_1->last_cardinal_axis = binned_heading_axis;
}

//----- (00499130) --------------------------------------------------------
int16_t Vehicle_GetAngle(VehicleEntityMaster* a1)
{
    return a1->physics_state.angle;
}

//----- (00499140) --------------------------------------------------------
int16_t Vehicle_GetAiLaneSteeringState(VehicleEntityMaster* param_1)
{
    return param_1->ai_lane_steering_state;
}

//----- (00499150) --------------------------------------------------------
void Vehicle_SetAiLaneSteeringState(VehicleEntityMaster* pVehicle, int16_t aiLaneSteeringState)
{
    pVehicle->ai_lane_steering_state = aiLaneSteeringState;
}

//----- (00499170) --------------------------------------------------------
void Vehicle_SetCurrentAppliedForceZero(VehicleEntityMaster* param_1)
{
    param_1->current_applied_force = 0;
}

//----- (00499180) --------------------------------------------------------
void Vehicle_SetCurrentAppliedForceFromBaseAccelerationRate(VehicleEntityMaster* a1)
{
    a1->current_applied_force = a1->baseAccelerationRate;
}

//----- (00499190) --------------------------------------------------------
void Vehicle_SetPreviousWorldPositionFromCurrent(VehicleEntityMaster* a1)
{
    int worldY; // edx

    worldY = a1->physics_state.worldY;
    a1->previous_world_x = a1->physics_state.worldX;
    a1->previous_world_y = worldY;
}

//----- (004991B0) --------------------------------------------------------
void Vehicle_PickupSpeedBoost(VehicleEntityMaster* a1)
{
    double thrust; // [esp+0h] [ebp-8h]

    thrust = a1->thrust;
    if (a1->pCarStaticData->g1_thrust * 1.4 > thrust)
        a1->thrust = thrust * 1.1;
}





