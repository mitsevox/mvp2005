#ifndef SND_SNDMIXER_H
#define SND_SNDMIXER_H

#include "snd/cmn/sndunpack.h"
#include "snd/stretch.h"

struct MIXCREATEOPTS;

// In progress. The maps name the voice record and retail accesses fix its filter and callback offsets.
struct SNDMIXVOICE {
    unsigned char state;
    unsigned char gainChanged;
    char pad02[2]; // Voice state before the previous direct output gains.
    float previousDryGain[6];
    float dryGain[6];
    float *previousWetGain;
    float *wetGain;
    float lastSample;
    SNDFILTERLINK *filter;
    UNPACKGETFRAME getFrame;
    void *unpack;
    TIMESTRETCHSTATE *stretch;
    RSFSTATE *resample;
    LPFRCSTATE *lowpass;
    HPFSTATE *highpass;
};

// The mixer the driver calls, installed when the game links the main CPU mixer.
extern void (*lbl_806AA4C8)(MIXCREATEOPTS *options);
extern void (*lbl_806AA4CC)();
extern void (*lbl_806AA4D0)(void **outputs, int frames);
extern void (*lbl_806AA4D4)(int, int, int, int, int, void *, int, int, int, int, int, int, int, int);
extern void (*lbl_806AA4D8)(int voice);
extern void (*lbl_806AA4DC)(int voice);
extern void (*lbl_806AA4E0)(int voice, int pitch);

extern "C" void MIX_stop(int voice);

// In progress. Only the link used when releasing per-channel effects is represented.
struct MIXFXNODE {
    MIXFXNODE *next;
};

// In progress. The input buffer of each effect bus.
struct MIXFXBUFFERS {
    float **inputs;
    int unk04;      // Cleared whenever a voice plays into a bus.
    char pad08[8]; // State after the buffer pointers.
};

extern MIXFXNODE **lbl_806AA2C0;
extern MIXFXBUFFERS lbl_806AA2C4;
extern int gEffectsReady;

#endif
