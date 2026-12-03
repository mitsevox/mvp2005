#ifndef SND_SSYS_H
#define SND_SSYS_H

#include <snd/sndo.h>

// The running sound system consumes a pending mode separately from the startup default.
struct DeferredOutputMode {
    Snd::OutputMode mode;
    int pending;
};

extern void *lbl_8062543C;
extern Snd::OutputMode lbl_80625440;
extern DeferredOutputMode lbl_8069CB9C;

int SNDSYS_restore();
int SNDPLATFORM_outputcaps();
int SNDPLATFORM_outputset();

#endif
