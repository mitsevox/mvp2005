#ifndef SND_SNDMIXER_H
#define SND_SNDMIXER_H

#include "snd/cmn/sndunpack.h"
#include "snd/stretch.h"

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

extern SNDMIXVOICE *lbl_806AA4B0;
extern void (*lbl_806AA2D8)(int voice);

extern "C" void MIX_stop(int voice);

// In progress. Only the link used when releasing per-channel effects is represented.
struct MIXFXNODE {
    MIXFXNODE *next;
};

extern float *lbl_806AA2C4;
extern MIXFXNODE **lbl_806AA2C0;
extern int gEffectsReady;

#endif
