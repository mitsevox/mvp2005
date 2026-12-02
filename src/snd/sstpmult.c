// Both SN maps place the pitch setter in sstpmult.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"

// Updates the stream's pitch multiplier and applies it to its voice immediately.
int SNDSTRM_pitchmult(int sndstreamhandle, int pitchmult) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    if (pitchmult > 0x4000) {
        pitchmult = 0x4000;
    }
    int shandle = stream->shandle;
    stream->po.pitchmult = pitchmult;
    SNDpitchmult(shandle, pitchmult);
    return 0;
}
