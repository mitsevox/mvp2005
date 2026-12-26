// The speed of a voice of the mixer.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Changes the playback time ratio when the voice has a stretch filter.
extern "C" void MIX_settimemult(int index, int multiplier) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (voice->stretch) {
        SFILTER_timestretchsetratio(voice->stretch, multiplier);
    }
}
