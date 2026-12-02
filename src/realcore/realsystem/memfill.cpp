#include "realcore/realmem.h"

// Fills leading bytes up to a cache-line boundary, then fills complete lines and the remainder.
void MEM_fill(void* destination, unsigned int value, int size) {
    unsigned char* bytes = (unsigned char*)destination;
    if (size > 0 && ((unsigned int)bytes & 1)) {
        *bytes++ = value;
        --size;
    }
    if (size >= 2 && ((unsigned int)bytes & 2)) {
        *(unsigned short*)bytes = value;
        bytes += 2;
        size -= 2;
    }
    if (size >= 4 && ((unsigned int)bytes & 4)) {
        *(unsigned int*)bytes = value;
        bytes += 4;
        size -= 4;
    }
    if (size >= 8 && ((unsigned int)bytes & 8)) {
        unsigned int* words = (unsigned int*)bytes;
        words[0] = value;
        words[1] = value;
        bytes += 8;
        size -= 8;
    }
    if (size >= 16 && ((unsigned int)bytes & 16)) {
        unsigned int* words = (unsigned int*)bytes;
        words[0] = value;
        words[1] = value;
        words[2] = value;
        words[3] = value;
        bytes += 16;
        size -= 16;
    }
    while (size >= 32) {
        unsigned int* words = (unsigned int*)bytes;
        words[0] = value;
        words[1] = value;
        words[2] = value;
        words[3] = value;
        words[4] = value;
        words[5] = value;
        words[6] = value;
        words[7] = value;
        bytes += 32;
        size -= 32;
    }
    if (size >= 16) {
        unsigned int* words = (unsigned int*)bytes;
        words[0] = value;
        words[1] = value;
        words[2] = value;
        words[3] = value;
        bytes += 16;
        size -= 16;
    }
    if (size >= 8) {
        unsigned int* words = (unsigned int*)bytes;
        words[0] = value;
        words[1] = value;
        bytes += 8;
        size -= 8;
    }
    if (size >= 4) {
        *(unsigned int*)bytes = value;
        bytes += 4;
        size -= 4;
    }
    if (size >= 2) {
        *(unsigned short*)bytes = value;
        bytes += 2;
        size -= 2;
    }
    if (size > 0) {
        *bytes = value;
    }
}
