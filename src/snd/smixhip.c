// The high-pass filter of a voice of the mixer.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Updates the voice's high-pass cutoff or removes the filter when the cutoff is disabled.
extern "C" void MIX_sethighpass(int index, int cutoff) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (cutoff > 0) {
        if (!voice->highpass) {
            voice->highpass = (HPFSTATE *)SNDMEMI_allocz(sizeof(HPFSTATE));
            voice->highpass->link.restore = 0;
            voice->highpass->link.priority = 80;
            voice->highpass->link.channel = 0;
            SFILTER_createHPFFIR8(voice->highpass);
            SFILTER_add(&voice->filter, &voice->highpass->link);
        }
        int params[2];
        params[0] = cutoff << 8;
        params[1] = sndgs.sso.set.outputrate << 8;
        SFILTER_modifyHPFFIR8(voice->highpass, params);
    } else if (voice->highpass) {
        SFILTER_remove(&voice->filter, &voice->highpass->link);
        SNDMEMI_free(voice->highpass);
        voice->highpass = 0;
    }
}
