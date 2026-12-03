#include "snd/cmn/sndcmn.h"

// Saves the high-pass cutoff and applies it to the current stream voice.
int SNDSTRM_highpass(int sndstreamhandle, int cutoff) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    stream->po.highpasscutoff = cutoff;
    SNDCTRL_highpass(stream->shandle, cutoff);
    return SND_OK;
}
