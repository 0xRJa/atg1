#ifndef MEMPOOL_H
#define MEMPOOL_H

#include "compat_stdint.h"

void* sys_malloc(size_t size);

uint8_t* Gfx_AllocateGraphicsMemoryBlock(int32_t allocationSize, void** outRawPointer);

#endif
