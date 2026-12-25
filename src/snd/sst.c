// Both SN maps identify the stream service and slot helpers in sst.o.
#include "sndstream.h"
#include "realcore/realfile/stream_chunk.h"

#include <string.h>

SNDSTREAMSTATE lbl_8069CADC;

// Returns the encoded byte rate used to estimate stream buffering.
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *format) {
    int bytesPerSample256 = 0;
    int sampleRate = format->samplerate * format->channels;
    int sampleRep = format->samplerep;
    if (sampleRep == 10) {
        bytesPerSample256 = 0x88;
    } else if (sampleRep == 4) {
        bytesPerSample256 = 0x33;
    } else if (sampleRep == 22) {
        bytesPerSample256 = 0x66;
    } else if (sampleRep == 7) {
        bytesPerSample256 = 0x200;
    } else if (sampleRep == 16 || sampleRep == 23) {
        return format->channels * 8;
    }
    return (sampleRate * bytesPerSample256) >> 8;
}

// Destroys each configured stream slot during sound-system teardown.
int SNDSTRMI_destroyall() {
    for (int handle = 0; handle < sndgs.sso.set.maxstreams; ++handle) {
        SNDSTRM_destroy(handle);
    }
    return 0;
}

// Returns the channel for an in-range stream handle, or zero for an invalid slot.
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr(int handle) {
    if (handle >= sndgs.sso.set.maxstreams || handle < 0) {
        return 0;
    }
    return lbl_8069CADC.pssc[handle];
}

// Recycles a finished request and detaches it from the parser if it was active.
void SNDSTRMI_removerequest(int handle) {
    SNDSTREAMCHANNEL *stream = lbl_8069CADC.pssc[handle & 0xFF];
    Snd::SNDSTREAMREQUEST *request = SNDSTRMI_getrequestptr(handle);
    SNDLINKI_remove(&stream->allocatedrequests, &request->node);
    SNDLINKI_push(&stream->freerequests, &request->node);
    if (stream->parsingrequest == request) {
        stream->parsingrequest = 0;
    }
}

// Return an externally backed packet's chunk to its owning stream.
void SNDSTRMI_releasecallback(void *packet, void *) {
    STREAMCHUNKHDR *header = ((STREAMCHUNKHDR **)packet)[-1];
    STREAM_release(lbl_8069CADC.pssc[header->tag[3]]->streamhandle, header);
}

// Accounts for consumed frames and retires requests whose last frame has played.
void SNDSTRMI_framescallback(int, int frames, void *client) {
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)client;
    int requests = 0;
    int remaining = 0;
    do {
        ++requests;
        Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        if (requests > 200) {
            SNDSTRMI_removerequest(request->sndrequesthandle);
            break;
        }
        if ((unsigned int)frames > request->outstandingframes) {
            remaining = frames - request->outstandingframes;
            frames -= remaining;
        }
        request->currentframe += frames;
        request->outstandingframes -= frames;
        if (request->currentframe >= (unsigned int)request->totalframes) {
            SNDSTRMI_removerequest(request->sndrequesthandle);
        }
        frames = remaining;
        remaining = 0;
    } while (frames != 0);
}

int SNDSTRMI_parseheader(int handle, STREAMCHUNKHDR *chunk);
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL *stream, STREAMCHUNKHDR *chunk);

// Routes packet chunks to their decoder and releases tags the channel cannot use.
int SNDSTRMI_parsechunk(int handle, STREAMCHUNKHDR *chunk) {
    enum { DATA_TAG = 0x5343446C, HEADER_TAG = 0x5343486C };
    unsigned int tag;
    memcpy(&tag, chunk->tag, sizeof(tag));
    SNDSTREAMCHANNEL *stream = lbl_8069CADC.pssc[handle];
    if (tag == DATA_TAG) {
        SNDSTRMI_parsedata(stream, chunk);
    } else if (tag == HEADER_TAG) {
        SNDSTRMI_parseheader(handle, chunk);
        return 0;
    } else {
        STREAM_release(stream->streamhandle, chunk);
    }
    return 1;
}

// Counts allocated stream slots within the sound system's configured capacity.
int SNDSTRMI_numcreated() {
    int streams = 0;
    for (int handle = 0; handle < sndgs.sso.set.maxstreams; ++handle) {
        if (lbl_8069CADC.pssc[handle]) {
            ++streams;
        }
    }
    return streams;
}

// Advances each allocated channel within its packet capacity while the sound state is locked.
void SNDSTRMI_service() {
    SNDSYS_entercritical();
    for (int handle = 0; handle < sndgs.sso.set.maxstreams; ++handle) {
        SNDSTREAMCHANNEL *stream = lbl_8069CADC.pssc[handle];
        if (!stream || !stream->allocatedrequests.items) {
            continue;
        }
        if (stream->state == 2) {
            if (SNDPKTPLAY_framesoutstanding(stream->packetinstancehandle) > 0) {
                continue;
            }
            stream->cursf = stream->newsf;
            stream->cursa = stream->newsa;
            stream->newsa.ptsdata[0] = 0;
            SNDPKTPLAY_stop(stream->packetinstancehandle);
            SNDSTRMI_startstream(stream);
        }
        if (SNDSTRMI_isheld(stream)) {
            continue;
        }
        int packets;
        if (stream->state == 1) {
            packets = SNDPKTPLAY_submitspace(stream->packetinstancehandle);
            if (packets <= 0) {
                continue;
            }
        } else {
            packets = 8;
        }
        int advance = 0;
        do {
            --packets;
            STREAMCHUNKHDR *chunk = STREAM_get(stream->streamhandle);
            if (chunk) {
                advance = SNDSTRMI_parsechunk(handle, chunk);
            }
        } while (advance && packets > 0);
    }
    SNDSYS_leavecritical();
}
