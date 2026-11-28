#include "objinfo.h"
#include "system.h"

object_info_struct* g_ObjectInfoTable[256];
object_info_struct** g_pObjectInfoTableTrack;
object_pos_struct* g_pMapObjectPosArray;
int g_StyleObjectCount;
int g_MapObjectPosCount;

//----- (00404020) --------------------------------------------------------
void Style_ParseObjectInfo(object_info_struct* pBuffer, int32_t bufferSize)
{
    int32_t offset;
    object_info_struct* obj;
    int32_t count;
    int32_t i;

    count = 0;
    offset = 0;
    obj = pBuffer;
    while (offset < bufferSize)
    {
        int32_t size;
        count++;
        size = 2 * obj->num_into + 20;
        offset += size;
        obj = (object_info_struct*)((uint8_t*)obj + size);
    }
    g_pObjectInfoTableTrack = g_ObjectInfoTable;
    g_StyleObjectCount = count;
    count *= 4;
    if (count > 1024)
        sys_FatalEngineError(ERR_MEMORY_BUFFER_EXCEEDS_MAX_SIZE, 40, count - 1024);
    count = g_StyleObjectCount;
    for (i = 0; i < count; i++)
    {
        g_pObjectInfoTableTrack[i] = pBuffer;
        if (pBuffer->width < 0x10000)
            pBuffer->width <<= 16;
        if (pBuffer->depth < 0x10000)
            pBuffer->depth <<= 16;
        if (pBuffer->height < 0x10000)
            pBuffer->height <<= 16;
        pBuffer->spr_num += g_SpriteBaseIndex_Cars;
        pBuffer = (object_info_struct*)((uint8_t*)pBuffer + 2 * pBuffer->num_into + 20);
    }
}

//----- (004040E0) --------------------------------------------------------
void Map_ParseObjectPositions(object_pos_struct* param_1, int param_2)
{
    g_pMapObjectPosArray = param_1;
    g_MapObjectPosCount = param_2 / 14;
}
