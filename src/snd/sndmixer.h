#ifndef SND_SNDMIXER_H
#define SND_SNDMIXER_H

#include "snd/cmn/sndunpack.h"
#include "snd/stretch.h"

// What a software voice is doing.
enum {
    MIX_VOICE_FREE,
    MIX_VOICE_READY, // It has a sample and waits for MIX_play.
    MIX_VOICE_PLAYING
};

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
    SNDFILTERLINK *unpack;
    TIMESTRETCHSTATE *stretch;
    RSFSTATE *resample;
    LPFRCSTATE *lowpass;
    HPFSTATE *highpass;
};

extern "C" {
void MIXI_initunpack16();
void MIXI_initunpackmt();
void MIXI_initunpackxa();
void decode16x87(int count, const short *input, float *output);
void mixc(int count, const float *input, float *output, float gain);
void MIX_audioslice(void **outputs, int frames);
void MIX_create(MIXCREATEOPTS *options);
void MIX_createFxglobals();
void MIX_destroy();
void MIX_destroyFxglobals();
float *MIX_getFxbuffer(int bus);
int MIX_getframe(int voice);
void MIX_play(int voice);
void MIX_playinit(int index, int samplerep, int source, void *samples, void *loopSamples, void *stretchData,
                  int channels, int frames, int loopStart, int loopEnd, int, int, int version, int channel);
void MIX_setpitch(int voice, int pitch);
void MIX_stop(int voice);
void SNDMIX_setdrygain(int voice, int channel, float gain);
void SNDMIX_setmasterlowpass(float);
void SNDMIX_setwetgain(int voice, int channel, float gain);
void SNDSYS_linkmaincpumixer();
}

int SNDMIXI_volramp(SNDMIXVOICE *voice);
void MIXI_initroutines();
void MIXI_interpolateto0(float *previous, float *output);
void MIXI_interpolatemix(float from, float to, float *input, float *output);
void MIXI_stop(int voice);

// In progress. Only the link used when releasing per-channel effects is represented.
struct MIXFXNODE {
    MIXFXNODE *next;
};

// In progress. The input buffer of each effect bus.
struct MIXFXBUFFERS {
    float **inputs;
    int unk04; // The mixer clears this word when it adds a voice to a bus. Nothing here reads it.
    char pad08[8]; // State after the buffer pointers.
};

extern MIXFXNODE **lbl_806AA2C0;
extern MIXFXBUFFERS lbl_806AA2C4;
extern int gEffectsReady;

// The driver calls the software mixer through these, so a game without it does not link it.
extern void (*lbl_806AA4C8)(MIXCREATEOPTS *);
extern void (*lbl_806AA4CC)();
extern void (*lbl_806AA4D0)(void **, int);
extern void (*lbl_806AA4D4)(int, int, int, void *, void *, void *, int, int, int, int, int, int, int, int);
extern void (*lbl_806AA4D8)(int);
extern void (*lbl_806AA4DC)(int);
extern void (*lbl_806AA4E0)(int, int);

#endif
