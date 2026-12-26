#include "snd/cmn/sndcmn.h"

// Saves the dry level for later playback and updates the current stream voice.
int SNDSTRM_drylevel(int sndstreamhandle, int level) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    stream->po.drylevel = level;
    SNDCTRL_drylevel(stream->shandle, level);
    return 0;
}
