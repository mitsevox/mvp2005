#include "refpack.h"

// Expands RefPack literals and overlapping back-references, and reports the consumed bytes when requested.
int REF_decode(void* destination, const void* source, int* packedSize) {
    const unsigned char* s = (const unsigned char*)source;
    unsigned char* d = (unsigned char*)destination;
    const unsigned char* match;
    unsigned char first;
    unsigned char second;
    unsigned char third;
    unsigned char fourth;
    unsigned int run;
    int decodedSize = 0;

    if (s) {
        // The two header bytes hold the size width (0x8000) and a leading packed size (0x100).
        unsigned int type = *s++;
        type = (type << 8) + *s++;
        if (type & 0x8000) {
            if (type & 0x100)
                s += 4;
            decodedSize = *s++;
            decodedSize = (decodedSize << 8) + *s++;
            decodedSize = (decodedSize << 8) + *s++;
            decodedSize = (decodedSize << 8) + *s++;
        } else {
            if (type & 0x100)
                s += 3;
            decodedSize = *s++;
            decodedSize = (decodedSize << 8) + *s++;
            decodedSize = (decodedSize << 8) + *s++;
        }

        for (;;) {
            first = *s++;

            // Short form: up to 3 literals, then 3 to 10 bytes from the last 1 KB.
            if (!(first & 0x80)) {
                second = *s++;
                run = first & 3;
                while (run--)
                    *d++ = *s++;
                match = d - 1 - (((first & 0x60) << 3) + second);
                run = ((first & 0x1C) >> 2) + 3 - 1;
                do {
                    *d++ = *match++;
                } while (run--);
                continue;
            }

            // Medium form: up to 3 literals, then 4 to 67 bytes from the last 16 KB.
            if (!(first & 0x40)) {
                second = *s++;
                third = *s++;
                run = second >> 6;
                while (run--)
                    *d++ = *s++;
                match = d - 1 - (((second & 0x3F) << 8) + third);
                run = (first & 0x3F) + 4 - 1;
                do {
                    *d++ = *match++;
                } while (run--);
                continue;
            }

            // Long form: up to 3 literals, then 5 to 1028 bytes from the last 128 KB.
            if (!(first & 0x20)) {
                second = *s++;
                third = *s++;
                fourth = *s++;
                run = first & 3;
                while (run--)
                    *d++ = *s++;
                match = d - 1 - (((first & 0x10) >> 4 << 16) + (second << 8) + third);
                run = ((first & 0x0C) >> 2 << 8) + fourth + 5 - 1;
                do {
                    *d++ = *match++;
                } while (run--);
                continue;
            }

            // Literal run of 4 to 112 bytes. A larger count ends the stream with up to 3 literals.
            run = ((first & 0x1F) << 2) + 4;
            if (run <= 112) {
                while (run--)
                    *d++ = *s++;
                continue;
            }
            run = first & 3;
            while (run--)
                *d++ = *s++;
            break;
        }
    }

    if (packedSize)
        *packedSize = s - (const unsigned char*)source;
    return decodedSize;
}
