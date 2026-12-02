#ifndef REALMEMCARD_MEMCARD_MEMVECTORS_H
#define REALMEMCARD_MEMCARD_MEMVECTORS_H

#include "Allocator/iallocator.h"

namespace Realmc {

void SetMemAllocator(EA::Allocator::IAllocator* allocator);
void* AllocateMemSize(const char* name, int size, int alignment, int, int);
void FreeMemSize(void* memory, int size);

}

#endif
