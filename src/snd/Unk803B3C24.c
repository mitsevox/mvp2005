// The pitch and filter helpers retain provisional object boundaries.
#include "snd/cmn/sndcmn.h"

// Caches the channel detune until a control changes it, then applies the requested pitch.
void iSNDcalcpitch(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->detunepitch == 0) {
        int detune = channel->initialdetune;
        if (channel->bendrange != 0) {
            signed char bend = channel->pbendtable
                ? channel->pbendtable->xlate[channel->pitchbend] : channel->pitchbend;
            detune += ((bend - 64) * channel->bendrange) >> 6;
        }
        if (channel->ppitchlfo) {
            detune += ((channel->ppitchlfo->xlate[channel->curpitchlfoentry] - 64) * channel->pitchlfodepth) >> 6;
        }
        channel->detunepitch = iSNDdetunetolinear(detune);
    }
    channel->finalpitch = (int)((unsigned int)channel->detunepitch * channel->progpitch) >> 12;
}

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
