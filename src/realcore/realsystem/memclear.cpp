// Realcore's memory-clear wrapper, between exit.cpp and memmove.cpp in the related maps.
#include "realcore/realmem.h"

// Zeroes a byte range through realcore's memory fill routine.
void MEM_clear(void* destination, int size) {
    MEM_fill(destination, 0, size);
}
