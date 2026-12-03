// Both SN maps place this mixer registration in slinkmix.o. The preceding split remains provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/sndmixer.h"

extern "C" {
void MIX_create(MIXCREATEOPTS *options);
void MIX_destroy();
void MIX_audioslice(void **outputs, int frames);
void MIX_playinit(int, int, int, int, int, void *, int, int, int, int, int, int, int, int);
void MIX_play(int voice);
void MIX_setpitch(int voice, int pitch);
}

extern void (*lbl_806AA4C8)(MIXCREATEOPTS *);
extern void (*lbl_806AA4CC)();
extern void (*lbl_806AA4D0)(void **, int);
extern void (*lbl_806AA4D4)(int, int, int, int, int, void *, int, int, int, int, int, int, int, int);
extern void (*lbl_806AA4D8)(int);
extern void (*lbl_806AA4DC)(int);
extern void (*lbl_806AA4E0)(int, int);

// Connects the sound driver to the main CPU mixer.
extern "C" void SNDSYS_linkmaincpumixer() {
    lbl_806AA4C8 = MIX_create;
    lbl_806AA4CC = MIX_destroy;
    lbl_806AA4D0 = MIX_audioslice;
    lbl_806AA4D4 = MIX_playinit;
    lbl_806AA4D8 = MIX_play;
    lbl_806AA4DC = MIX_stop;
    lbl_806AA4E0 = MIX_setpitch;
}
