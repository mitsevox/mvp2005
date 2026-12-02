// Both SN maps place this status query in sststat.o. The following split remains provisional.
#include "snd/cmn/sndcmn.h"

extern "C" unsigned int STREAM_gettable(STREAMHANDLE streamhandle);

// Reports queued requests and buffered milliseconds for the current stream request.
int SNDSTRM_status(int sndstreamhandle, SNDSTREAMSTATUS *psss) {
    psss->timebuffered = 0;
    psss->currentrequest = 0;
    psss->outstandingrequests = 0;

    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    psss->outstandingrequests = stream->allocatedrequests.items;
    if (psss->outstandingrequests) {
        Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        psss->currentrequest = request->sndrequesthandle;
        if (stream->cursf.samplerate) {
            psss->timebuffered = 1000U * SNDPKTPLAY_framesoutstanding(stream->packetinstancehandle) / stream->cursf.samplerate;
            if (!psss->timebuffered) {
                request = SNDSTRMI_getrequestptr(psss->currentrequest);
                if (request->avgdatarate) {
                    unsigned int bytes = STREAM_gettable(stream->streamhandle);
                    if (bytes > 4000000) {
                        bytes = 4000000;
                    }
                    psss->timebuffered = 1000U * bytes / request->avgdatarate;
                }
            }
        }
    }
    return 0;
}
