#include "mempool.h"
#include "system.h"

//----- (004557C0) --------------------------------------------------------
void* sys_malloc(size_t size)
{
    void* result; // eax

    if (!size)
        sys_FatalEngineError(ERR_ALLOCATE_ZERO_BYTES_E, 5, 0);
    result = malloc(size);
    if (!result)
        sys_FatalEngineError(ERR_OUT_OF_MEMORY, 5, size);
    return result;
}

//----- (00455800) --------------------------------------------------------
uint8_t* Gfx_AllocateGraphicsMemoryBlock(int32_t allocationSize, void** outRawPointer)
{
    int32_t cached_allocationSize = allocationSize;

    void* v2; // eax

    if (!cached_allocationSize)
        sys_FatalEngineError(ERR_ALLOCATE_ZERO_BYTES_E, 185, 0);
    v2 = malloc(cached_allocationSize + 0x10000);
    *outRawPointer = v2;
    if (!v2)
        sys_FatalEngineError(ERR_OUT_OF_MEMORY, 185, cached_allocationSize + 0x10000);
    return (uint8_t*)(((uintptr_t)*outRawPointer + 0xFFFF) & ~(uintptr_t)0xFFFF);
}
