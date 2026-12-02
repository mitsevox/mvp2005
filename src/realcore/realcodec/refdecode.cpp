#include "refpack.h"

// Expand RefPack literals and overlapping back-references, and report consumed bytes when requested.
int REF_decode(void* destination, const void* source, int* packedSize)
{
    const unsigned char* start = (const unsigned char*)source;
    const unsigned char* input = start;
    unsigned char* output = (unsigned char*)destination;
    unsigned int decodedSize = 0;

    if (input) {
        unsigned int flags = *input++ << 8;
        flags += *input++;
        if (flags & 0x8000) {
            if (flags & 0x100)
                input += 4;
            decodedSize = *input;
            decodedSize = (decodedSize << 8) + *++input;
            decodedSize = (decodedSize << 8) + *++input;
            decodedSize = (decodedSize << 8) + *++input;
        } else {
            if (flags & 0x100)
                input += 3;
            decodedSize = *input;
            decodedSize = (decodedSize << 8) + *++input;
            decodedSize = (decodedSize << 8) + *++input;
        }
        ++input;

        for (;;) {
            unsigned int control = *input++;
            if (!(control & 0x80)) {
                unsigned int offset = *input++;
                unsigned int literals = control & 3;
                while (literals--)
                    *output++ = *input++;
                const unsigned char* match = output - (((control & 0x60) << 3) | offset) - 1;
                unsigned int length = ((control >> 2) & 7) + 3;
                while (length--)
                    *output++ = *match++;
            } else if (!(control & 0x40)) {
                unsigned int high = *input++;
                unsigned int low = *input++;
                unsigned int literals = high >> 6;
                while (literals--)
                    *output++ = *input++;
                const unsigned char* match = output - (((high & 0x3f) << 8) | low) - 1;
                unsigned int length = (control & 0x3f) + 4;
                while (length--)
                    *output++ = *match++;
            } else if (!(control & 0x20)) {
                unsigned int high = *input++;
                unsigned int low = *input++;
                unsigned int count = *input++;
                unsigned int literals = control & 3;
                while (literals--)
                    *output++ = *input++;
                const unsigned char* match = output - ((((control & 0x10) << 12) + (high << 8)) | low) - 1;
                unsigned int length = ((control & 0xc) << 6) + count + 5;
                while (length--)
                    *output++ = *match++;
            } else {
                unsigned int literals = ((control & 0x1f) << 2) + 4;
                if (literals > 0x70) {
                    literals = control & 3;
                    while (literals--)
                        *output++ = *input++;
                    break;
                }
                while (literals--)
                    *output++ = *input++;
            }
        }
    }

    if (packedSize)
        *packedSize = start ? input - start : 0;
    return decodedSize;
}
