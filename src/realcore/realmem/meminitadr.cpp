// FIFA 2005 places this arena initializer in meminitadr.cpp. Both neighboring edges remain provisional.
#include "memalloc.h"

// Defines the default RAM heap over the caller's memory arena.
extern "C" int MEM_initadr(void* address, int size) {
    return MEMCLASS_create(0, "RAM", address, size, 32, 32, 0, 0, 0, 1);
}
