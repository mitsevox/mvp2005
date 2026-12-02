// Both SN maps place the integer reader in sgetdata.o. Its preceding unit remains provisional.
#include "snd/cmn/sndtag.h"

// Reads a signed big-endian value from up to four bytes of a tag payload.
int SNDI_getb(void *data, int size) {
    unsigned char *cursor = static_cast<unsigned char *>(data);
    int value = 0;
    int left = size;
    while (left--) {
        value = ((unsigned int)value << 8) + *cursor++;
    }
    if (size == 1 && value > 0x7F) {
        value -= 0x100;
    } else if (size == 2 && value > 0x7FFF) {
        value -= 0x10000;
    } else if (size == 3 && value > 0x7FFFFF) {
        value -= 0x1000000;
    }
    return value;
}
