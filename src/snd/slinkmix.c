#include "snd/cmn/sndcmn.h"
#include "snd/sndmixer.h"

// Connects the sound driver to the main CPU mixer.
extern "C" void SNDSYS_linkmaincpumixer() {
    MIXinitfn = MIX_create;
    MIXrestorefn = MIX_destroy;
    MIXaudioslicefn = MIX_audioslice;
    MIXplayinitfn = MIX_playinit;
    MIXplayfn = MIX_play;
    MIXstopfn = MIX_stop;
    MIXsetpitchfn = MIX_setpitch;
}
