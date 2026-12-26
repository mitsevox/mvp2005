#ifndef MTDECF_H
#define MTDECF_H

extern void *(*gDecoderMemCpy)(void *, const void *, unsigned int);

namespace Snd {

void CODASetNew(void *(*allocate)(unsigned int));
void CODASetDelete(void (*release)(void *));

namespace Coda {

// The related maps name the system entry for the decoder's memory-copy hook.
struct System {
    static int SetMemCpy(void *(*copy)(void *, const void *, unsigned int));
};

}

// In progress. The bit reader starts the MT codec state.
struct UTALKSTATE_CODA {
    unsigned char *nextByte;
    unsigned int bits;
    int bitCount;
    unsigned int mode;
    unsigned int windowLength;
    float step[64];
    float synthesisHistory[12];
    float filterHistory[12];
    float excitationHistory[324];
    char pad684[0x6C0]; // Remaining codec state is not covered by the header reader.
};

}

#endif
