// The volume of a sound.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

// Sets the volume of every channel of a playing sound and stops any fade on it.
int SNDvol(int shandle, int vol) {
    int voice = SNDVOICEI_get(shandle);
    if (voice >= 0) {
        float volume = vol * (1.0f / 127.0f);
        int key = -1;
        while (iSNDpatchkey(voice, &key)) {
            CHANPUB *master = &sndgs.chan[key];
            int changed = 0;
            int i;
            for (i = 0; i < master->numchan; ++i) {
                int index = master->voices[i];
                CHANPUB *channel = &sndgs.chan[index];
                channel->fadePer100Hz = 0.0f;
                if (channel->programmedVol != volume) {
                    channel->programmedVol = volume;
                    iSNDcalcvol(index);
                    changed = 1;
                    Snd::Hal::SetVol(index);
                }
            }
            if (changed) {
                if (master->rendermode & SND_PLAYLOC_MAINCPU) {
                    for (i = 0; i < gFxBusCount; ++i) {
                        SNDPLATFORM_setfxlevel(voice, i);
                    }
                } else {
                    SNDPLATFORM_setfxlevel(voice, 0);
                }
            }
        }
    }
    return voice;
}
