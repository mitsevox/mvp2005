// Puts a filter on a sound.
#include "snd/cmn/sndcmn.h"

// Adds a mixer filter to every channel sharing the sound handle.
extern "C" int SNDCTRL_filteradd(int handle, SNDFILTERDEF *filter) {
    int voice = SNDVOICEI_get(handle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            SNDPLATFORM_filteradd(channel, filter);
        }
    }
    return voice;
}
