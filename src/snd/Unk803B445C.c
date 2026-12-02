// The original object name for this voice control remains unresolved.
#include "snd/cmn/sndcmn.h"

// Apply a low-pass cutoff to every channel sharing the sound handle.
int SNDCTRL_lowpass(int shandle, int lowpasscutoff)
{
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            SNDPLATFORM_lowpass(channel, lowpasscutoff);
        }
    }
    return voice;
}
