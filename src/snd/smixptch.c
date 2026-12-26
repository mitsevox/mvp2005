// The pitch of a voice of the mixer.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Updates the fixed-point source step, adding a resampler when needed.
extern "C" void MIX_setpitch(int index, int pitch) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    int quality = 0;
    if (pitch > 0x40000) {
        pitch = 0x40000;
    }
    RSFSTATE *resample = voice->resample;
    if (!resample) {
        voice->resample = (RSFSTATE *)SNDMEMI_allocz(sizeof(RSFSTATE));
        if (lbl_806AA2D4.resampleQuality > 49) {
            quality = 1;
        }
        voice->resample->link.restore = 0;
        voice->resample->link.priority = 160;
        voice->resample->link.channel = 0;
        SFILTER_rsfinit(voice->resample, sndgs.cputypes, quality);
        SFILTER_add(&voice->filter, &voice->resample->link);
    }
    SFILTER_rsfsetpitch(voice->resample, pitch);
}
