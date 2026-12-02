// The FIFA and UEFA SN maps place this body in memcopy.cpp. The preceding unit's end is provisional.
#include "realcore/realmem.h"

// Copies forward using the widest loads the source and destination can share.
void MEM_copy(void* destination, const void* source, int size) {
    unsigned int distance = (unsigned int)source - (unsigned int)destination;
    if (!size || !distance) {
        return;
    }

    if (distance & 1) {
        const unsigned char* from = (const unsigned char*)source;
        unsigned char* to = (unsigned char*)destination;
        while (size >= 4) {
            unsigned char first = from[0];
            unsigned char second = from[1];
            unsigned char third = from[2];
            unsigned char fourth = from[3];
            to[0] = first;
            to[1] = second;
            to[2] = third;
            to[3] = fourth;
            to += 4;
            from += 4;
            size -= 4;
        }
        while (size > 0) {
            *to++ = *from++;
            --size;
        }
    } else if (distance & 2) {
        const short* from;
        short* to;
        from = (const short*)source;
        to = (short*)destination;
        if (((unsigned int)source & 1) && size > 0) {
            to = (short*)((char*)destination + 1);
            from = (const short*)((const char*)source + 1);
            --size;
            *(char*)destination = *(const char*)source;
        }
        while (size >= 8) {
            short first = from[0];
            short second = from[1];
            short third = from[2];
            short fourth = from[3];
            to[0] = first;
            to[1] = second;
            to[2] = third;
            to[3] = fourth;
            to += 4;
            from += 4;
            size -= 8;
        }
        while (size >= 2) {
            *to++ = *from++;
            size -= 2;
        }
        if (size > 0) {
            *(char*)to = *(const char*)from;
        }
    } else {
        const char* from = (const char*)source;
        char* to = (char*)destination;
        if (((unsigned int)from & 1) && size > 0) {
            *to++ = *from++;
            --size;
        }
        if (((unsigned int)from & 2) && size >= 2) {
            *(short*)to = *(const short*)from;
            from += 2;
            to += 2;
            size -= 2;
        }
        while (size >= 16) {
            const int* input = (const int*)from;
            int* output = (int*)to;
            int first = input[0];
            int second = input[1];
            int third = input[2];
            int fourth = input[3];
            output[0] = first;
            output[1] = second;
            output[2] = third;
            output[3] = fourth;
            to += 16;
            from += 16;
            size -= 16;
        }
        while (size >= 4) {
            *(int*)to = *(const int*)from;
            from += 4;
            to += 4;
            size -= 4;
        }
        if (size >= 2) {
            *(short*)to = *(const short*)from;
            from += 2;
            to += 2;
            size -= 2;
        }
        if (size > 0) {
            *to = *from;
        }
    }
}
