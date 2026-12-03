#ifndef SND_SNDMIXER_H
#define SND_SNDMIXER_H

#include "snd/cmn/sndunpack.h"
#include "snd/stretch.h"

// In progress. The maps name the voice record and retail accesses fix its filter and callback offsets.
struct SNDMIXVOICE {
    char pad00[0x40]; // Voice startup and gain fields are not represented here.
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
extern int lbl_806262B0;

#endif
