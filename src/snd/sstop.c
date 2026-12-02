// Both SN maps place this voice stop in sstop.o. Neighboring ownership remains provisional.
#include "snd/cmn/sndcmn.h"

// Stops every channel of a live voice. An invalid sound handle returns its lookup error.
int SNDstop(int shandle) {
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            SNDPLATFORM_stop(channel);
        }
    }
    return voice;
}
