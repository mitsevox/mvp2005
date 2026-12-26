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

enum {
    kCoefficients = 12,     // the reflection coefficients of a frame
    kSubframeSamples = 108, // the samples of one of the four subframes
    kFrameSamples = 432,
};

// What the decoder keeps of a stream: the bits that are waiting, the settings from the stream's
// header and the sound that the next frame is built on.
struct UTALKSTATE_CODA {
    unsigned char *nextByte;
    unsigned int bits;
    int bitCount;
    int halfBandwidth;    // the stream holds only every second excitation sample
    int pulseThreshold;   // a frame whose first coefficient lies below it is coded in pulses
    float step[64];       // the volumes that a subframe can choose from
    float reflection[kCoefficients]; // the reflection coefficients that the last frame ended with
    float filterHistory[kCoefficients];
    float excitationHistory[3 * kSubframeSamples]; // the last three subframes
    float samples[kFrameSamples]; // the frame that was decoded last
};

}

#endif
