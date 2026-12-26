// Both SN maps identify the stream service and slot helpers in sst.o.
#include "sndstream.h"
#include "realcore/realfile/stream.h"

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

// Reads the format of the next sound. Playback starts at once, or when the sound before it, of another format, is over.
int SNDSTRMI_parseheader(int handle, STREAMCHUNKHDR *chunk) {
    SNDSTREAMCHANNEL *stream = lbl_8069CADC.pssc[handle];
    SNDSAMPLEDESC description;
    int entry = 0;

    if (!stream->parsingrequest) {
        stream->parsingrequest = (Snd::SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
    } else {
        stream->parsingrequest = (Snd::SNDSTREAMREQUEST *)stream->parsingrequest->node.pnext;
    }
    Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->parsingrequest;
    SNDI_patchtohdr(0, (TAGGEDPATCH *)(chunk + 1), &stream->newsf, &stream->newsa, &description, (unsigned char *)&request->isgeneric);
    request->totalframes = description.totalframes;
    request->continuation = 0;
    while (stream->newsa.puserdata[entry]) {
        SNDUSERDATACBINFO info;
        info.type = 3;
        info.pdata = stream->newsa.puserdata[entry];
        info.size = stream->newsa.userdatasize[entry];
        info.sndstrmrequest = request->sndrequesthandle;
        stream->newsa.puserdata[entry] = 0;
        stream->newsa.userdatasize[entry] = 0;
        ++entry;
        for (int client = 0; client < sndgs.numuserdataclients; ++client) {
            sndgs.userdataclient[client](&info);
        }
    }
    STREAM_release(stream->streamhandle, chunk);
    request->avgdatarate = SNDSTRMI_calcdatarate(&stream->newsf);
    if (memcmp(&stream->cursf, &stream->newsf, sizeof(stream->cursf)) != 0
        || memcmp(&stream->cursa, &stream->newsa, sizeof(stream->cursa)) != 0 || stream->newsa.ptsdata[0]) {
        if (stream->cursf.samplerate) {
            stream->state = SNDSTREAM_CHANGING;
            return 0;
        }
        stream->cursf = stream->newsf;
        stream->cursa = stream->newsa;
        stream->newsa.ptsdata[0] = 0;
    }
    if (stream->state != SNDSTREAM_PLAYING) {
        SNDSTRMI_startstream(stream);
        stream->state = SNDSTREAM_PLAYING;
    }
    return 0;
}

// Submits the samples of a data chunk for playback. The packet returns the chunk when it was heard.
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL *stream, STREAMCHUNKHDR *chunk) {
    Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->parsingrequest;
    SNDSTREAMDATACHUNK *data = (SNDSTREAMDATACHUNK *)chunk;
    SNDPACKET packet;
    int value;
    int *words;

    // The numbers of a file made for every platform are big-endian, as this one's own are, so both kinds read alike.
    if (request->isgeneric) {
        value = data->frames;
        packet.numframes = value;
    } else {
        packet.numframes = data->frames;
    }
    words = data->sampleOffsets;
    char *samples = (char *)(words + stream->cursf.channels);
    for (int i = 0; i < stream->cursf.channels; ++i) {
        if (request->isgeneric) {
            value = words[i];
            packet.psamples[i] = samples + value;
        } else {
            packet.psamples[i] = samples + words[i];
        }
    }
    if (!packet.numframes) {
        STREAM_release(stream->streamhandle, chunk);
        return;
    }
    // SNDSTRMI_releasecallback finds the chunk in front of the samples, and the stream in the chunk.
    words = (int *)packet.psamples[0];
    words[-1] = (int)chunk;
    *(int *)chunk->tag = request->sndrequesthandle;
    request->outstandingframes += packet.numframes;
    packet.continuation = request->continuation;
    SNDPKTPLAY_submit(stream->packetinstancehandle, &packet);
    request->continuation = 1;
}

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

// Reports whether a request still waits: for good, or until enough of it is read to play for its hold time.
bool SNDSTRMI_isheld(SNDSTREAMCHANNEL *stream) {
    Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->parsingrequest;
    if (request && request->avgdatarate) {
        if (request->holdtime < 0) {
            return true;
        }
        if (request->holdtime != 0) {
            unsigned int bytes = STREAM_gettable(stream->streamhandle);
            if (bytes > 4000000) {
                bytes = 4000000;
            }
            if (bytes * 1000 / request->avgdatarate >= (unsigned int)request->holdtime || STREAM_state(stream->streamhandle) == STREAM_FULL) {
                request->holdtime = 0;
                return false;
            }
            if (stream->freerequests.items <= 0 && STREAM_state(stream->streamhandle) == STREAM_IDLE) {
                request->holdtime = 0;
            } else {
                return true;
            }
        }
    }
    return false;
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
        if (stream->state == SNDSTREAM_CHANGING) {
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
        if (stream->state == SNDSTREAM_PLAYING) {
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
