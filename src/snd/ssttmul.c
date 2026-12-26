// The speed of a stream.
#include "snd/cmn/sndcmn.h"
#include "snd/sndstream.h"
#include "snd/ssys.h"

// Constrains the stream's playback time multiplier to one-half through twice normal speed.
int SNDSTRM_timemult(int sndstreamhandle, int timemult) {
    if (timemult > 0x2000) {
        timemult = 0x2000;
    } else if (timemult < 0x800) {
        timemult = 0x800;
    }
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    stream->po.timemult = timemult;
    SNDCTRL_timemult(stream->shandle, timemult);
    return 0;
}
