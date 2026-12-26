// The low-pass filter of a voice of the mixer.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Updates the voice's low-pass cutoff, bypassing the filter at full bandwidth.
extern "C" void MIX_setlowpass(int index, float factor) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (factor < 1.0f) {
        if (!voice->lowpass) {
            voice->lowpass = (LPFRCSTATE *)SNDMEMI_allocz(sizeof(LPFRCSTATE));
            voice->lowpass->link.restore = 0;
            voice->lowpass->link.priority = 40;
            voice->lowpass->link.channel = 0;
            SFILTER_createLPFRC(voice->lowpass);
            SFILTER_add(&voice->filter, &voice->lowpass->link);
        }
        int params[3];
        params[1] = sndgs.sso.set.outputrate << 8;
        params[0] = SNDI_ftoiround(factor * sndgs.sso.set.outputrate) << 7;
        params[2] = 256;
        SFILTER_modifyLPFRC(voice->lowpass, params);
    } else if (voice->lowpass) {
        SFILTER_remove(&voice->filter, &voice->lowpass->link);
        SNDMEMI_free(voice->lowpass);
        voice->lowpass = 0;
    }
}
