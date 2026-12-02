#ifndef SNDUNPACK_H
#define SNDUNPACK_H

#include "snd/cmn/sndfilter.h"

namespace Snd {

// The SN maps identify these static methods. Decoder instance layouts remain unresolved.
class CEAXABLKDecf {
public:
    static void operator delete(void *);
};

class CMTBLKDecf {
public:
    static void operator delete(void *);
};

}

typedef unsigned int (*UNPACKGETFRAME)(void *);

// SN names the parameter record. Only the words read by the PCM initializers are typed.
struct UNPACKINITPARAMS {
    const void *samples;
    char pad04[8]; // Parameters unused by the PCM initializers.
    unsigned int frames;
    unsigned int loopStart;
    unsigned int loopEnd;
    int unpack;
    int voice;
    char pad20[8]; // Parameters unused by the PCM initializers.
    UNPACKGETFRAME getFrame;
};

// The distinct unpack states follow the target's frame loads and decoder calls.
struct PCMUNPACKFSTATE {
    SNDFILTERLINK link;
    const short *samples;
    unsigned int frame;
    unsigned int frames;
    int unpack;
};

struct PCMUNPACKLFSTATE {
    SNDFILTERLINK link;
    const short *samples;
    unsigned int frame;
    unsigned int loopStart;
    unsigned int loopEnd;
    int unpack;
};

// Packet PCM state, with the 0x34-byte size registered by MIXI_initunpack16.
struct PCMUNPACKPFSTATE {
    SNDFILTERLINK link;
    const short *samples;
    int frames;
    int frame;
    int packet;
    int framesUsed;
    unsigned char unpack;
    unsigned char channel;
};

struct MTUNPACKFSTATE {
    SNDFILTERLINK link;
    unsigned int frames;
    unsigned int frame;
    char pad24[4]; // Word unused by the frame getter and decoder cleanup.
    Snd::CMTBLKDecf *decoder;
};

// In progress. This prefix omits the unresolved tail of the 0x30-byte state.
struct MTUNPACKLFSTATE {
    SNDFILTERLINK link;
    Snd::CMTBLKDecf *decoder;
    unsigned int frame;
};

// In progress. This prefix omits the unresolved tail of the 0x3C-byte state.
struct MTUNPACKPFSTATE {
    SNDFILTERLINK link;
    char pad1C[24]; // Packet state unused by decoder cleanup.
    Snd::CMTBLKDecf *decoder;
};

struct XAUNPACKFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
    char pad20[4]; // Word unused by the frame getter and decoder cleanup.
    int frames;
    int frame;
};

// In progress. This prefix omits the unresolved tail of the 0x54-byte state.
struct XAUNPACKLFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
    unsigned int frame;
};

// In progress. This prefix omits the unresolved tail of the 0x3C-byte state.
struct XAUNPACKPFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
};

typedef void (*UNPACKINIT)(void *, UNPACKINITPARAMS *);

// The three MIXI_initunpack routines populate callback and state-size arrays.
// Only the registration arrays and the PCM conversion callback are modeled.
struct MIXUNPACKREGISTRY {
    UNPACKINIT unpackInit[18];
    int unpackStateSize[18];
    char pad90[0x154]; // Mixer fields unused by the PCM unpacker.
    void (*decode16)(int, const short *, float *);
};

extern MIXUNPACKREGISTRY lbl_806AA2D4;

void SFILTER_unpackfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpacklfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackpfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackmtfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackmtlfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackmtpfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackxafinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackxalfinit(void *state, UNPACKINITPARAMS *params);
void SFILTER_unpackxapfinit(void *state, UNPACKINITPARAMS *params);

int SFILTER_unpackf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpacklf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackpf(void *state, int count, void *input, void *output, int channels);

#endif
