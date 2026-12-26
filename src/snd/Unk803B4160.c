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

// Works out how loud a voice plays now, from the game's volume, the sample's own volume, its envelope
// and its tremolo. A bank can give a curve that turns the result into the volume to use.
void iSNDcalcvol(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    channel->finalvol = channel->builtinvol * channel->programmedVol * (channel->envvol >> 16) * (1.0f / (127.0f * 127.0f));
    if (channel->pvollfo) {
        channel->finalvol = channel->finalvol * channel->pvollfo->xlate[channel->curvollfoentry] * (1.0f / 127.0f);
    }
    if (channel->pvoltable) {
        channel->finalvol = channel->pvoltable->xlate[SNDI_ftoiround(channel->finalvol * 127.0f)];
    }
    channel->finalvol *= Snd::gMasterVol;
}
