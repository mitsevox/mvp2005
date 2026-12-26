#ifndef VP6_ALLOCATOR_H
#define VP6_ALLOCATOR_H

#include <Allocator/iallocator.h>

namespace Vp6 {

void SetAllocator(EA::Allocator::IAllocator *allocator);
void *Alloc(int size);
void Free(void *buffer);

}

#endif
