#include "snd/sndstream.h"
#include "realcore/realfile/stream_chunk.h"

#include <string.h>

// Creates a sound stream with its own file stream.
int SNDSTRM_create(SNDPLAYOPTS *pspo, int maxrequests, int maxchunks, void *pmem, int memsize) {
    return SNDSTRMI_create(pspo, maxrequests, maxchunks, pmem, memsize, 0, 0);
}

// Retires a sound stream and closes its file stream when it owns the handle.
int SNDSTRM_destroy(int sndstreamhandle) {
    SNDSYS_entercritical();
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        SNDSYS_leavecritical();
        return SNDERR_INV_PARAM;
    }
    SNDSTRM_purge(sndstreamhandle);
    Snd::StreamRemoveFaders(stream);
    if (SNDSTRMI_numcreated() == 1) {
        iSNDserverremoveclient(SNDSTRMI_service);
        lbl_8069CA44 = 0;
    }
    SNDPKTPLAY_destroy(stream->packetinstancehandle);
    STREAMHANDLE streamhandle = stream->streamhandle;
    int fromtap = stream->fromtap;
    lbl_8069CADC.pssc[sndstreamhandle] = 0;
    SNDSYS_leavecritical();
    if (!fromtap) {
        STREAM_destroy(streamhandle);
    }
    return SND_OK;
}

// Queues a file path as the source for a stream request.
int SNDSTRM_queuefile(int sndstreamhandle, int holdtime, char *filename, int offset) {
    return SNDSTRMI_queue(sndstreamhandle, holdtime, filename, offset, 0);
}

// Drops queued and playing audio while keeping the stream slot available.
int SNDSTRM_purge(int sndstreamhandle) {
    SNDSYS_entercritical();
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        SNDSYS_leavecritical();
        return SNDERR_INV_PARAM;
    }
    if (stream->shandle >= 0) {
        SNDPKTPLAY_stop(stream->packetinstancehandle);
    }
    stream->shandle = -1;
    if (!stream->fromtap) {
        STREAM_kill(stream->streamhandle);
        STREAM_get(stream->streamhandle);
    }
    if (stream->newsa.ptsdata[0]) {
        for (int channel = 0; channel < stream->newsf.channels; ++channel) {
            SNDMEMI_free(stream->newsa.ptsdata[channel]);
        }
    }
    SNDLINKNODE *request;
    do {
        request = SNDLINKI_pop(&stream->allocatedrequests);
        if (request) {
            SNDLINKI_push(&stream->freerequests, request);
        }
    } while (request);
    stream->parsingrequest = 0;
    stream->state = 0;
    memset(&stream->cursf, 0, sizeof(stream->cursf));
    memset(&stream->newsf, 0, sizeof(stream->newsf));
    memset(&stream->cursa, 0, sizeof(stream->cursa));
    memset(&stream->newsa, 0, sizeof(stream->newsa));
    SNDSYS_leavecritical();
    return SND_OK;
}
