// The high-pass filter of a sound.
#include "snd/cmn/sndcmn.h"

// Applies a high-pass cutoff to every channel sharing the sound handle.
extern "C" int SNDCTRL_highpass(int shandle, int highpasscutoff) {
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            SNDPLATFORM_highpass(channel, highpasscutoff);
        }
    }
    return voice;
}
