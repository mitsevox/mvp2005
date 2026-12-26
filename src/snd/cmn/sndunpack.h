#ifndef SNDUNPACK_H
#define SNDUNPACK_H

#include "snd/cmn/sndfilter.h"
#include "snd/cmn/mtdecf.h"

extern void *(*lbl_806AA884)(unsigned int);
extern void (*lbl_806AA888)(void *);

namespace Snd {

// The XA decoder saves its predictor history for a loop restart.
struct XAFSTATE {
    float history[2];
};

// The XA block worker uses the count, history and two moving buffer pointers.
struct MXAPACKETF {
    int frames;
    XAFSTATE state;
    unsigned char *samples;
    float *output;
};

// The MT decoder carries bit and decoded-frame state when feeding a new packet.
struct MTFSTATE {
    unsigned int bits;
    int bufferedFrames;
    int resetHeader;
};

// The unpackers allocate the decoder and pass it packets and saved predictor history.
class CEAXABLKDecf {
public:
    CEAXABLKDecf();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    int Feed(void *data, int bytes, int frames);
    int Decode(float **output, int frames);
    XAFSTATE GetState();
    void SetState(XAFSTATE *state);

private:
    char pad00[4]; // Word not used by the unpack-facing methods.
    int bufferedFrames;
    int frames;
    int bytes;
    float *bufferedSample;
    char pad14[8]; // Not accessed by the reconstructed decode path.
    float cache[30]; // Two predictor samples precede the 28 decoded samples.
    MXAPACKETF packet;
};

// The unpackers allocate the decoder and pass it packet data and saved state.
class CMTBLKDecf {
public:
    CMTBLKDecf();
    static void *operator new(unsigned int);
    static void operator delete(void *);
    int Feed(void *data, int bytes, int frames);
    int Decode(float **output, int frames);
    MTFSTATE GetState();
    void SetState(MTFSTATE *state, int);
    void SetCodecVersion(int version);

private:
    void initmut(unsigned char *data, UTALKSTATE_CODA *state, int reset);
    UTALKSTATE_CODA stream;
    int bufferedFrames;
    unsigned char *packetData;
    float *output;
    short seedCount;  // plain samples that a packet carries for the frame, and the first one's place
    short seedStart;
    int frames;
    int bytes;
    int resetHeader;
    int hasSeedSamples;
    int codecVersion;
};

}

typedef unsigned int (*UNPACKGETFRAME)(void *);

// The unpack initializers share the stream parameters and output a frame-query callback.
struct UNPACKINITPARAMS {
    void *samples;
    void *loopSamples;
    int channels;  // Not read by the unpack initializers.
    unsigned int frames;
    unsigned int loopStart;
    unsigned int loopEnd;
    int unpack;
    int voice;
    int cpuTypes;  // Not read by the unpack initializers.
    int format;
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
    int format;
    Snd::CMTBLKDecf *decoder;
};

struct MTUNPACKLFSTATE {
    SNDFILTERLINK link;
    Snd::CMTBLKDecf *decoder;
    unsigned int frame;
    unsigned int loopStart;
    unsigned int loopEnd;
    void *loopSamples;
};

struct MTUNPACKPFSTATE {
    SNDFILTERLINK link;
    unsigned char *samples;
    int frames;
    int packet;
    int framesUsed;
    unsigned short packetFrame;
    int format;
    Snd::CMTBLKDecf *decoder;
    unsigned char channel;
};

struct XAUNPACKFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
    void *samples;
    int frames;
    int frame;
};

struct XAUNPACKLFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
    int frame;
    int loopStart;
    int loopEnd;
    unsigned char *loopSamples;
    int format;
    unsigned char *samples;
    int frames;
    int savedLoopState;
    int started;
    int sampleLoopStart;
    int sampleLoopEnd;
    Snd::XAFSTATE loopState;
};

struct XAUNPACKPFSTATE {
    SNDFILTERLINK link;
    Snd::CEAXABLKDecf *decoder;
    unsigned char *samples;
    int frames;
    int frame;
    int format;
    int packet;
    int framesUsed;
    unsigned char channel;
};

typedef void (*UNPACKINIT)(void *, UNPACKINITPARAMS *);

struct SNDMIXVOICE;

// The sample formats that the software mixer can have an unpacker for.
enum {
    MIX_FORMAT_PCM16,
    MIX_FORMAT_EAXA,
    MIX_FORMAT_MT10,
    MIX_FORMAT_MT5,
    MIX_FORMAT_LAYER3,
    MIX_FORMAT_EALAYER3,
    MIX_FORMAT_COUNT
};

// The ways a sample can play: once, in a loop, or from a stream's packets.
enum {
    MIX_UNPACK_ONCE,
    MIX_UNPACK_LOOP,
    MIX_UNPACK_PACKETS,
    MIX_UNPACK_COUNT
};

// The driver's settings for a new software mixer.
struct MIXCREATEOPTS {
    int rate;
    void (*freeVoice)(int);
    unsigned char voices;
    unsigned char channels;
    unsigned char reservedA;
};

// The software mixer's state: the driver's settings, the unpackers for each sample format, the work
// buffers and the voices.
struct MIXUNPACKREGISTRY {
    MIXCREATEOPTS options;
    short maxFrames;
    unsigned char resampleQuality;
    void (*processFx)(int);
    void **fx; // For each effects bus, whether an effect listens to it.
    UNPACKINIT unpackInit[MIX_FORMAT_COUNT][MIX_UNPACK_COUNT];
    int unpackStateSize[MIX_FORMAT_COUNT][MIX_UNPACK_COUNT];
    void *workAllocations[2];
    float *work[2];
    void *mixAllocations[6];
    float *mix[6];
    float dryHistory[6];
    float *wetHistory;
    SNDFILTERLINK *outputFilter[6];
    SNDFILTERLINK *masterFilter[6];
    FT24_32STATE converter[6];
    SNDMIXVOICE *voices;
    void (*mixSamples)(int, const float *, float *, float);
    void (*decode16)(int, const short *, float *);
    char pad1E8[4]; // Mixer state after the PCM conversion callback.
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
int SFILTER_unpackmtf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackmtlf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackmtpf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackxaf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackxalf(void *state, int count, void *input, void *output, int channels);
int SFILTER_unpackxapf(void *state, int count, void *input, void *output, int channels);

#endif
