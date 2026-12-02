#include "refpack.h"

// Reads the expanded size and optionally measures the compressed stream through its final literals.
extern "C" int sizerefpack(const void* packed, int* packedSize) {
    int decodedSize = 0;
    if (packed) {
        const unsigned char* input = (const unsigned char*)packed;
        unsigned int flags = *input;
        input += 2;
        if (flags & 1)
            input += 3;

        decodedSize = *input;
        decodedSize = (decodedSize << 8) + *++input;
        decodedSize = (decodedSize << 8) + *++input;
        ++input;

        if (packedSize) {
            unsigned int control;
            for (;;) {
                control = *input++;
                if (!(control & 0x80)) {
                    ++input;
                    input += control & 3;
                } else if (!(control & 0x40)) {
                    unsigned int literals = input[0] >> 6;
                    input += 2;
                    input += literals;
                } else if (!(control & 0x20)) {
                    input += 3;
                    input += control & 3;
                } else {
                    unsigned int literals = ((control & 0x1F) << 2) + 4;
                    if (literals > 0x70)
                        break;
                    input += literals;
                }
            }
            input += control & 3;
            *packedSize = input - (const unsigned char*)packed;
        }
    }
    return decodedSize;
}
