// Both SN maps place the request search in sstgetrp.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"

// Finds the allocated request for a handle. Its low byte selects the stream.
Snd::SNDSTREAMREQUEST *SNDSTRMI_getrequestptr(int handle) {
    if (handle < 0) {
        return 0;
    }
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(handle & 0xFF);
    if (!stream) {
        return 0;
    }
    Snd::SNDSTREAMREQUEST *request = reinterpret_cast<Snd::SNDSTREAMREQUEST *>(stream->allocatedrequests.phead);
    while (request && request->sndrequesthandle != handle) {
        request = reinterpret_cast<Snd::SNDSTREAMREQUEST *>(request->node.pnext);
    }
    return request;
}
