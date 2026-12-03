#include "snd/sndstream.h"
#include "realcore/realfile/stream_chunk.h"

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
