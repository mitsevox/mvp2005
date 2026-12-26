// How much of a sound goes to an effect.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// Apply the selected effect send to every channel sharing the sound handle.
int SNDfxlevel(int shandle, int bus, int level)
{
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        int channel = -1;
        while (iSNDpatchkey(voice, &channel)) {
            sndgs.chan[channel].pFxVolume[bus].fxLevel = (float)level * (1.0f / 127.0f);
            SNDPLATFORM_setfxlevel(channel, bus);
        }
    }
    return voice;
}
