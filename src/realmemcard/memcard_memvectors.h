#ifndef REALMEMCARD_MEMCARD_MEMVECTORS_H
#define REALMEMCARD_MEMCARD_MEMVECTORS_H

#include "Allocator/iallocator.h"

namespace Realmc {

void SetMemAllocator(EA::Allocator::IAllocator* allocator);
void FreeMemSize(void* memory, int size);

}

#endif
