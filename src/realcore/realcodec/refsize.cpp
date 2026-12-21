#include "refpack.h"

// Reads the expanded size and optionally measures the compressed stream through its final literals.
extern "C" int sizerefpack(const void* packed, int* packedSize) {
    const unsigned char* s = (const unsigned char*)packed;
    unsigned char first;
    unsigned int run;
    int decodedSize = 0;

    if (s) {
        unsigned int type = *s++;
        type = (type << 8) + *s++;
        if (type & 0x100)
            s += 3;
        decodedSize = *s++;
        decodedSize = (decodedSize << 8) + *s++;
        decodedSize = (decodedSize << 8) + *s++;

        if (packedSize) {
            for (;;) {
                first = *s++;
                if (!(first & 0x80)) {
                    s++;
                    run = first & 3;
                    s += run;
                    continue;
                }
                if (!(first & 0x40)) {
                    run = *s >> 6;
                    s += 2;
                    s += run;
                    continue;
                }
                if (!(first & 0x20)) {
                    s += 3;
                    run = first & 3;
                    s += run;
                    continue;
                }
                run = ((first & 0x1F) << 2) + 4;
                if (run <= 112) {
                    s += run;
                    continue;
                }
                run = first & 3;
                s += run;
                break;
            }
            *packedSize = s - (const unsigned char*)packed;
        }
    }
    return decodedSize;
}
