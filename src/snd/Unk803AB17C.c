#include "snd/cmn/sndcmn.h"

// Updates one effects bus on the stream and on each channel of its active voice.
int SNDSTRM_fxlevel(int sndstreamhandle, int outputchannel, int fxlevel) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    stream->pFxVolume[outputchannel].fxLevel = fxlevel * (1.0f / 127.0f);
    int voice = SNDVOICEI_get(stream->shandle);
    if (voice >= 0) {
        for (int i = 0; i < stream->cursf.channels; ++i) {
            CHANPUB *channels = sndgs.chan;
            CHANPUB *channel = &channels[channels[voice].voices[i]];
            channel->pFxVolume[outputchannel].fxLevel = stream->pFxVolume[outputchannel].fxLevel;
        }
        SNDfxlevel(stream->shandle, outputchannel, fxlevel);
    }
    return 0;
}
