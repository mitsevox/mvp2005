#include "snd/cmn/sndcmn.h"

// The last key that was given to a patch.
unsigned char gLastPatchKey = 0;
// The envelope of a sound that brings none: full volume for the longest time there is.
int gDefaultEnvelope[2] = {0x7FFFFFFF, 127};

// Returns a nonzero patch key that is free on all active voices.
int SNDBANKI_findfreekey() {
    if (++gLastPatchKey == 0) {
        ++gLastPatchKey;
    }
    for (int i = 0; i < sndgs.voicestotal; ++i) {
        CHANPUB *voice = &sndgs.chan[i];
        if (voice->status && voice->patchkey == gLastPatchKey) {
            return SNDBANKI_findfreekey();
        }
    }
    return gLastPatchKey;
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
