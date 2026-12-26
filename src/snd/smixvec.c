// The mixer the sound driver calls. slinkmix.c installs the main CPU mixer here.
#include "snd/sndmixer.h"

void (*lbl_806AA4C8)(MIXCREATEOPTS *options);
void (*lbl_806AA4CC)();
void (*lbl_806AA4D0)(void **outputs, int frames);
void (*lbl_806AA4D4)(int, int, int, void *, void *, void *, int, int, int, int, int, int, int, int);
void (*lbl_806AA4D8)(int voice);
void (*lbl_806AA4DC)(int voice);
void (*lbl_806AA4E0)(int voice, int pitch);
