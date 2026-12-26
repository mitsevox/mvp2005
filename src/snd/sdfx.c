// How much of a sound goes to each effect.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

// Sends a voice's level on one effects bus to the hardware or the software mixer. The channel for low
// sounds has no effects.
int SNDPLATFORM_setfxlevel(int voice, int bus) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        float gain = channel->finalvol * channel->pFxVolume[bus].fxLevel;
        for (int i = 0; i < channel->numchan; ++i) {
            if (i == Snd::CHANNEL_LFE) {
                gain = 0.0f;
            }
            SNDDRV_DSPMixerSetAuxBus(lbl_8069E200.voices[channel->voices[i]].axvoice, (int)(gain * 32767.0f), 1);
        }
    } else if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        float gain = channel->finalvol * channel->pFxVolume[bus].fxLevel;
        for (int i = 0; i < channel->numchan; ++i) {
            if (i == Snd::CHANNEL_LFE) {
                gain = 0.0f;
            }
            SNDMIX_setwetgain(channel->voices[i] - sndgs.sso.set.voicesdsp, bus, gain);
        }
    } else {
        return SNDERR_UNSUPPORTED;
    }
    return 0;
}
