// The mixer the sound driver calls. slinkmix.c installs the main CPU mixer here.
#include "snd/sndmixer.h"

void (*MIXinitfn)(MIXCREATEOPTS *options);
void (*MIXrestorefn)();
void (*MIXaudioslicefn)(void **outputs, int frames);
void (*MIXplayinitfn)(int, int, int, void *, void *, void *, int, int, int, int, int, int, int, int);
void (*MIXplayfn)(int voice);
void (*MIXstopfn)(int voice);
void (*MIXsetpitchfn)(int voice, int pitch);
