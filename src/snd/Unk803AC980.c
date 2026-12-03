// Sound-bank and voice control portions of the existing split.
#include "snd/cmn/sndcmn.h"

extern unsigned char lbl_80625454;

// Returns a nonzero patch key that is free on all active voices.
int SNDBANKI_findfreekey() {
    if (++lbl_80625454 == 0) {
        ++lbl_80625454;
    }
    for (int i = 0; i < sndgs.voicestotal; ++i) {
        CHANPUB *voice = &sndgs.chan[i];
        if (voice->status && voice->patchkey == lbl_80625454) {
            return SNDBANKI_findfreekey();
        }
    }
    return lbl_80625454;
}

// Applies the bounded time scale to every voice started by this handle.
int SNDCTRL_timemult(int shandle, int timemult) {
    if (timemult > 0x2000) {
        timemult = 0x2000;
    } else if (timemult < 0x800) {
        timemult = 0x800;
    }
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            sndgs.chan[channel].timemult = timemult;
            SNDPLATFORM_timemult(channel, timemult);
        }
    }
    return 0;
}
