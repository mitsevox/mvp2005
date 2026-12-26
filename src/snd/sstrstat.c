#include "snd/cmn/sndcmn.h"

// Reports the request's playback state and the three frame counts in milliseconds.
int SNDSTRM_requeststatus(int sndrequesthandle, SNDREQUESTSTATUS *psrs) {
    psrs->state = 0;
    psrs->currenttime = 0;
    psrs->timetoend = 0;
    psrs->timebuffered = 0;

    if (sndrequesthandle < 0) {
        return -8;
    }
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndrequesthandle & 0xFF);
    if (!stream) {
        return -8;
    }
    Snd::SNDSTREAMREQUEST *request = SNDSTRMI_getrequestptr(sndrequesthandle);
    if (request) {
        if (request->continuation) {
            int samplerate;
            if (stream->allocatedrequests.phead == &request->node) {
                psrs->state = 2;
                samplerate = stream->cursf.samplerate;
            } else {
                psrs->state = 1;
                samplerate = stream->newsf.samplerate;
            }
            float milliseconds = 1000.0f / samplerate;
            psrs->currenttime = SNDI_ftoiround(request->currentframe * milliseconds);
            psrs->timetoend = SNDI_ftoiround((request->totalframes - request->currentframe) * milliseconds);
            psrs->timebuffered = SNDI_ftoiround(request->outstandingframes * milliseconds);
        } else {
            psrs->state = 0;
        }
    } else {
        psrs->state = 3;
    }
    return 0;
}
