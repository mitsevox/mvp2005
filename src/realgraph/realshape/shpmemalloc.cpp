// The functions that the shape library gets its memory from. They start as the memory library's.
#include "shape.h"
#include "realcore/realmem.h"

void* (*SHAPE_memalloc)(const char* name, int size, int memtype) = MEM_alloc;
void* (*SHAPE_memallocalign)(const char* name, int size, int alignment, int offset, int memtype) = MEM_allocalign;
int (*SHAPE_memfree)(void* pointer) = MEM_free;
