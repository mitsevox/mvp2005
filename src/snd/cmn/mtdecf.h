#ifndef MTDECF_H
#define MTDECF_H

namespace Snd {

// In progress. The bit reader starts the MT codec state.
struct UTALKSTATE_CODA {
    unsigned char *nextByte;
    unsigned int bits;
    int bitCount;
    char pad0C[0xD38]; // Codec history and filter tables not yet reconstructed.
};

}

#endif
