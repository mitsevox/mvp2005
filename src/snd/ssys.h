#ifndef SND_SSYS_H
#define SND_SSYS_H

#include <snd/sndo.h>

// The running sound system consumes a pending mode separately from the startup default.
struct DeferredOutputMode {
    Snd::OutputMode mode;
    int pending;
};

extern void *gSoundHeap;
extern Snd::OutputMode gOutputMode;

// A voice count set for a device while the sound system runs.
struct DeferredVoiceCount {
    unsigned char voices;
    int pending;
};

extern DeferredVoiceCount lbl_8069CB5C[4];
extern DeferredVoiceCount lbl_8069CB7C[4];
extern DeferredOutputMode lbl_8069CB9C;
extern int lbl_8069CBA4; // Size of the sound heap.

int SNDSYS_restore();
int SNDPLATFORM_outputcaps();
int SNDPLATFORM_outputset();

#endif
