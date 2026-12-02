// Realcore's CRC-16 routine. The related maps anchor the entry point at 0x80400520.
// The split ends before 0x80400560, whose file ownership remains unresolved.
#include "realcore/realmem.h"

extern unsigned short gCrc16Table[256];

// Updates a running CRC-16 so consecutive chunks can be checksummed in order.
unsigned short MEM_crc16(const void* data, int size, unsigned int crc) {
    const unsigned char* cursor = (const unsigned char*)data;
    const unsigned char* end = cursor + size;
    while (cursor < end) {
        crc = gCrc16Table[(*cursor++ ^ crc) & 0xFF] ^ (crc >> 8);
    }
    return crc;
}
