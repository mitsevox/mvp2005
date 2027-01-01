// Packs data in the RefPack format.
#include "../realcodec/refpack.h"
#include "../realmem.h"

#include <string.h>

extern "C" void* MEM_allocsize(int size);

static int sWindowSize = 0x4000; // How far back a match may lie.
static int sHashSize = 7331;
static int sQuick = 0;
// The tables of the match search. Zero allocates them for each call.
static int* sHeads = 0;
static int* sPrevious = 0;
static int sUnusedRefWord = 0; // Nothing reads it.

// Bounds a potential back-reference by the available input length.
extern "C" unsigned int RefPackMatchLength(const unsigned char* left, const unsigned char* right,
                                          unsigned int maxLength) {
    unsigned int length = 0;
    while (length < maxLength && *left++ == *right++) {
        ++length;
    }
    return length;
}

// Mixes the three bytes at a position into a hash.
#define HASH(bytes)                                                                      \
    (((((unsigned int)(bytes)[0] << 16) | (unsigned char)~(bytes)[2]) ^                   \
      ((unsigned int)((bytes)[1] ^ 0xAA) << 8)) % (unsigned int)sHashSize)

// Packs the data after its header and returns the packed size. A null destination only counts.
// Earlier positions with the same hash are chained through a window of recent positions.
extern "C" int RefPackEncodeData(const unsigned char* input, int length, char* packed,
                                 int windowSize, int quick) {
    unsigned int runLength;
    const unsigned char* literalStart = input;
    unsigned char* output = (unsigned char*)packed;
    int write = 1;
    unsigned int literals = 0;
    const unsigned char* current = literalStart;
    int position;
    int hash;
    int* heads;
    int* previous;

    if (!output) {
        write = 0;
    }
    if (sHeads) {
        heads = sHeads;
    } else {
        heads = (int*)MEM_allocsize(sHashSize * sizeof(int));
    }
    if (!heads) {
        return 0;
    }
    if (sPrevious) {
        previous = sPrevious;
    } else {
        previous = (int*)MEM_allocsize(sWindowSize * sizeof(int));
    }
    if (!previous) {
        return 0;
    }
    memset(heads, -1, sHashSize * sizeof(int));

    length -= 4;
    while (length >= 0) {
        unsigned int bestOffset = 0;
        unsigned int bestLength = 2;
        unsigned int bestCost = 2;
        unsigned int maxLength = length < 1028 ? length : 1028;
        hash = HASH(current);
        position = heads[hash];
        int oldest = current - input - (sWindowSize - 1);
        if (oldest < 0) {
            oldest = 0;
        }
        while (position >= oldest) {
            const unsigned char* candidate = input + position;
            if (current[bestLength] == candidate[bestLength]) {
                runLength = RefPackMatchLength(current, candidate, maxLength);
                if (runLength > bestLength) {
                    unsigned int offset = current - 1 - candidate;
                    unsigned int cost;
                    if (offset < 1024 && runLength <= 10) {
                        cost = 2;
                    } else if (offset < 16384 && runLength <= 67) {
                        cost = 3;
                    } else {
                        cost = 4;
                    }
                    if (runLength - cost + 4 > bestLength - bestCost + 4) {
                        bestLength = runLength;
                        bestCost = cost;
                        bestOffset = offset;
                        if (bestLength >= 1028) {
                            break;
                        }
                    }
                }
            }
            position = previous[position & (sWindowSize - 1)];
        }
        if (bestCost >= bestLength || length < 4) {
            position = current - input;
            previous[position & (sWindowSize - 1)] = heads[hash];
            heads[hash] = position;
            literals++;
            current++;
            length--;
        } else {
            while (literals > 3) {
                runLength = literals & ~3;
                if (runLength > 112) {
                    runLength = 112;
                }
                literals -= runLength;
                if (write) {
                    *output++ = 0xE0 + (runLength >> 2) - 1;
                    memcpy(output, literalStart, runLength);
                } else {
                    output++;
                }
                literalStart += runLength;
                output += runLength;
            }
            if (bestCost == 2) {
                if (write) {
                    *output++ = ((bestOffset >> 8) << 5) + ((bestLength - 3) << 2) + literals;
                    *output++ = bestOffset;
                } else {
                    output += 2;
                }
            } else if (bestCost == 3) {
                if (write) {
                    *output++ = 0x80 + (bestLength - 4);
                    *output++ = (literals << 6) + (bestOffset >> 8);
                    *output++ = bestOffset;
                } else {
                    output += 3;
                }
            } else {
                if (write) {
                    *output++ = 0xC0 + ((bestOffset >> 16) << 4) + (((bestLength - 5) >> 8) << 2) + literals;
                    *output++ = bestOffset >> 8;
                    *output++ = bestOffset;
                    *output++ = bestLength - 5;
                } else {
                    output += 4;
                }
            }
            if (literals) {
                if (write) {
                    memcpy(output, literalStart, literals);
                }
                output += literals;
                literals = 0;
            }
            if (quick) {
                position = current - input;
                previous[position & (sWindowSize - 1)] = heads[hash];
                heads[hash] = position;
                current += bestLength;
            } else {
                for (int i = 0; i < (int)bestLength; i++) {
                    hash = HASH(current);
                    position = current - input;
                    previous[position & (sWindowSize - 1)] = heads[hash];
                    heads[hash] = position;
                    current++;
                }
            }
            literalStart = current;
            length -= bestLength;
        }
    }
    length += 4;
    literals += length;
    while (literals > 3) {
        runLength = literals & ~3;
        if (runLength > 112) {
            runLength = 112;
        }
        literals -= runLength;
        if (write) {
            *output++ = 0xE0 + (runLength >> 2) - 1;
            memcpy(output, literalStart, runLength);
        } else {
            output++;
        }
        literalStart += runLength;
        output += runLength;
    }
    if (write) {
        *output = 0xFC + literals;
    }
    output++;
    if (literals) {
        if (write) {
            memcpy(output, literalStart, literals);
        }
        output += literals;
    }
    if (!sHeads) {
        MEM_free(heads);
    }
    if (!sPrevious) {
        MEM_free(previous);
    }
    return (char*)output - packed;
}

// Adds the short or extended size header. A null destination counts bytes without writing.
extern "C" int RefPackEncode(const unsigned char* input, int length, char* packed) {
    int windowSize = sWindowSize;
    int quick = sQuick;
    int headerSize;
    unsigned int lengthBits = length;
    if (length > 0xFFFFFF) {
        if (packed) {
            packed[0] = 0x90;
            packed[1] = 0xFB;
            char* sizeField = packed + 2;
            sizeField[0] = lengthBits >> 24;
            sizeField[1] = lengthBits >> 16;
            sizeField[2] = lengthBits >> 8;
            sizeField[3] = lengthBits;
        }
        headerSize = 6;
    } else {
        if (packed) {
            packed[0] = 0x10;
            packed[1] = 0xFB;
            char* sizeField = packed + 2;
            sizeField[0] = lengthBits >> 16;
            sizeField[1] = lengthBits >> 8;
            sizeField[2] = lengthBits;
        }
        headerSize = 5;
    }
    return headerSize + RefPackEncodeData(input, length, packed ? packed + headerSize : 0,
                                          windowSize, quick);
}

// Lets the caller measure the encoded data before providing a destination.
extern "C" int RefPackEncodeOrMeasure(const unsigned char* input, int length, char* packed,
                                      int writeOutput) {
    return RefPackEncode(input, length, writeOutput ? packed : 0);
}
