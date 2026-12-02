// Both SN maps place the stream greediness setter in sstsetgl.o. Its preceding unit remains provisional.
#include "snd/cmn/sndcmn.h"

extern "C" void STREAM_setgreedylevel(int stream, int level);

// Configures the file stream's buffering level for an active sound stream.
extern "C" int SNDSTRM_setgreedylevel(int sndstreamhandle, int level) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    STREAM_setgreedylevel(stream->streamhandle, level);
    return 0;
}
