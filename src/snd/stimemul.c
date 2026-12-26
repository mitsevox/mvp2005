// The speed of a sound.
#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndtag.h"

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
