// Both SN maps place this mixer registration in slinkmix.o. The preceding split remains provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/sndmixer.h"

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
