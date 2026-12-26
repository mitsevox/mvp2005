#include "snd/cmn/sndcmn.h"

// Saves the low-pass cutoff and passes it on to the current stream voice.
int SNDSTRM_lowpass(int sndstreamhandle, int lowpasscutoff) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    stream->po.lowpasscutoff = lowpasscutoff;
    SNDCTRL_lowpass(stream->shandle, lowpasscutoff);
    return 0;
}
