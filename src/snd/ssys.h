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
extern DeferredOutputMode lbl_8069CB9C;

int SNDSYS_restore();
int SNDPLATFORM_outputcaps();
int SNDPLATFORM_outputset();

#endif
