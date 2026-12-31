// Streams: sounds that are read from a file while they play.
#include "snd/satospkr.h"
#include "snd/sndstream.h"
#include "realcore/realfile/stream.h"
#include "sndstream.h"

#include <string.h>

// For one to six channels, the place of each speaker in a stream's faders. -128 is a speaker without one.
signed char gStreamSpeakers[6][6] = {
    {0, -128, -128, -128, -128, -128},
    {1, 2, -128, -128, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 2, 3, 4, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 0, 2, 3, 4, 5},
};

SNDSTREAMSTATE sndss;

namespace Snd {

// Detaches active faders before destroying the stream's source channels.
void StreamRemoveFaders(SNDSTREAMCHANNEL *stream) {
    for (int i = 0; i < 6; ++i) {
        StreamSourceChannelState *source = &stream->sourceChannelState[i];
        if (source->fader.incrementPerUpdate != 0.0f) {
            Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
        }
    }
}

} // namespace Snd

// Starts a stream's voices with the levels, volumes and angles its source channels were given before.
void SNDSTRMI_startstream(SNDSTREAMCHANNEL *stream) {
    unsigned int i;
    int fx;

    stream->shandle = SNDPKTPLAY_start(stream->packetinstancehandle, &stream->cursf, &stream->cursa, &stream->po);
    int master = SNDVOICEI_get(stream->shandle);
    for (i = 0; i < stream->cursf.channels; ++i) {
        int voice = sndgs.chan[master].voices[i];
        CHANPUB *channel = &sndgs.chan[voice];
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[gStreamSpeakers[stream->cursf.channels - 1][i]];
        for (fx = 0; fx < gFxBusCount; ++fx) {
            channel->pFxVolume[fx].fxLevel = stream->pFxVolume[fx].fxLevel;
            SNDfxlevel(stream->shandle, fx, (int)(channel->pFxVolume[fx].fxLevel * 127.0f));
        }
        channel->programmedVol = source->vol;
        Snd::Util::FastVol(channel);
        Snd::Hal::SetVol(voice);
    }
    if (!stream->useOldAzimuthBehaviour) {
        const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][stream->cursf.channels - 1];
        const unsigned char *offsets = lbl_806099A0[stream->cursf.channels - 1];
        for (i = 0; i < stream->cursf.channels; ++i) {
            int voice = sndgs.chan[master].voices[i];
            CHANPUB *channel = &sndgs.chan[voice];
            Snd::StreamSourceChannelState *source = &stream->sourceChannelState[gStreamSpeakers[stream->cursf.channels - 1][i]];
            if (source->azimuth == Snd::AZIMUTH_DEFAULT) {
                channel->azimuth = azimuths[i] << 8;
            } else {
                channel->azimuth = SNDI_ftoiround(source->azimuth * (65536.0f / 360.0f));
                if (!source->isDirect) {
                    channel->azimuth += offsets[i] << 8;
                }
            }
            Snd::Hal::SetPan(voice);
        }
    }
    for (i = 0; i < 1; ++i) {
        if (stream->filter[i].filter) {
            SNDCTRL_filteradd(stream->shandle, &stream->filter[i]);
        }
    }
    stream->state = SNDSTREAM_PLAYING;
}

// Returns the encoded byte rate used to estimate stream buffering.
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *format) {
    int bytesPerSample256 = 0;
    int sampleRate = format->samplerate;
    sampleRate *= format->channels;
    int sampleRep = format->samplerep;
    if (sampleRep == 10) {
        bytesPerSample256 = 0x88;
    } else if (sampleRep == 4) {
        bytesPerSample256 = 0x33;
    } else if (sampleRep == 22) {
        bytesPerSample256 = 0x66;
    } else if (sampleRep == 7) {
        bytesPerSample256 = 0x200;
    } else if (sampleRep == 16) {
        return format->channels * 8;
    } else if (sampleRep == 23) {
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
    return sndss.pssc[handle];
}

// Recycles a finished request and detaches it from the parser if it was active.
void SNDSTRMI_removerequest(int handle) {
    SNDSTREAMCHANNEL *stream = sndss.pssc[handle & 0xFF];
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
    STREAM_release(sndss.pssc[header->tag[3]]->streamhandle, header);
}

// Accounts for consumed frames and retires requests whose last frame has played.
void SNDSTRMI_framescallback(int, int frames, void *client) {
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)client;
    int remaining = 0;
    int requests = 0;
    for (;;) {
        ++requests;
        Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        if (requests > 200) {
            SNDSTRMI_removerequest(request->sndrequesthandle);
            return;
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
        if (remaining == 0) {
            return;
        }
        frames = remaining;
        remaining = 0;
    }
}

// Reads the format of the next sound. Playback starts at once, or when the sound before it, of another format, is over.
int SNDSTRMI_parseheader(int handle, STREAMCHUNKHDR *chunk) {
    SNDSTREAMCHANNEL *stream = sndss.pssc[handle];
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
    SNDSTREAMCHANNEL *stream = sndss.pssc[handle];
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

// Advances each allocated channel within its packet capacity while the sound state is locked.
void SNDSTRMI_service() {
    SNDSYS_entercritical();
    for (int handle = 0; handle < sndgs.sso.set.maxstreams; ++handle) {
        SNDSTREAMCHANNEL *stream = sndss.pssc[handle];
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

// Counts allocated stream slots within the sound system's configured capacity.
int SNDSTRMI_numcreated() {
    int streams = 0;
    for (int handle = 0; handle < sndgs.sso.set.maxstreams; ++handle) {
        if (sndss.pssc[handle]) {
            ++streams;
        }
    }
    return streams;
}

// Lays a sound stream out in the caller's memory: its state, effects levels, requests, packets, and, unless it takes
// its sound from another file stream, a file stream of its own in what is left.
int SNDSTRMI_create(SNDPLAYOPTS *pspo, int maxrequests, int maxchunks, void *pmem, int memsize, STREAMHANDLE streamhandle, int fromtap) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.sso.set.maxstreams; ++i) {
        if (!sndss.pssc[i]) {
            goto success;
        }
    }
    SNDSYS_leavecritical();
    return SNDERR_ALLOCATE;

success:
    int handle = i;
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)pmem;
    pmem = (char *)pmem + sizeof(*stream) + gFxBusCount * sizeof(Snd::SNDSTREAMFXVOLUME);
    memsize -= sizeof(*stream) + gFxBusCount * sizeof(Snd::SNDSTREAMFXVOLUME);
    memset(stream, 0, sizeof(*stream));
    Snd::SNDSTREAMFXVOLUME *fxVolumes = (Snd::SNDSTREAMFXVOLUME *)(stream + 1);

    Snd::SNDSTREAMREQUEST *requests = (Snd::SNDSTREAMREQUEST *)pmem;
    pmem = (char *)pmem + maxrequests * sizeof(Snd::SNDSTREAMREQUEST);
    memsize -= maxrequests * sizeof(Snd::SNDSTREAMREQUEST);

    void *packets = pmem;
    int packetsSize = SNDPKTPLAY_overhead(maxchunks);
    pmem = (char *)pmem + packetsSize;
    memsize -= packetsSize;

    SNDLINKI_init(&stream->allocatedrequests);
    SNDLINKI_init(&stream->freerequests);
    for (i = 0; i < maxrequests; ++i) {
        SNDLINKI_push(&stream->freerequests, &requests[i].node);
    }
    stream->packetinstancehandle =
        SNDPKTPLAY_create(SNDSTRMI_releasecallback, SNDSTRMI_framescallback, stream, packets, SNDPKTPLAY_overhead(maxchunks));
    if (stream->packetinstancehandle < 0) {
        SNDSYS_leavecritical();
        return stream->packetinstancehandle;
    }
    if (fromtap) {
        stream->streamhandle = streamhandle;
        stream->fromtap = 1;
    } else {
        int created = STREAM_create(maxrequests + 2, 1, 1, pmem, memsize);
        if (!created) {
            SNDPKTPLAY_destroy(stream->packetinstancehandle);
            SNDSYS_leavecritical();
            return SNDERR_ALLOCATE;
        }
        stream->streamhandle = created;
        stream->fromtap = 0;
    }
    stream->lastsndrequesthandle = 0;
    stream->shandle = -1;
    stream->po = *pspo;
    stream->pFxVolume = fxVolumes;
    for (i = 0; i < gFxBusCount; ++i) {
        stream->pFxVolume[i].fxLevel = stream->po.fxlevel0 * (1.0f / 127.0f);
    }
    float vol = pspo->vol * (1.0f / 127.0f);
    for (i = 0; i < Snd::CHANNEL_MAX; ++i) {
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[i];
        source->sourceChannel = i;
        source->vol = vol;
        source->isDirect = 0;
        source->azimuth = Snd::AZIMUTH_DEFAULT;
    }
    stream->useOldAzimuthBehaviour = 1;
    if (SNDSTRMI_numcreated() == 0) {
        iSNDserveraddclient(SNDSTRMI_service);
        sndgs.streamrestore = SNDSTRMI_destroyall;
    }
    sndss.pssc[handle] = stream;
    if (!fromtap) {
        SNDSTRM_setgreedylevel(handle, STREAM_buffersize(stream->streamhandle) / 3);
    }
    stream->newsa.ptsdata[0] = 0;
    SNDSTRM_purge(handle);
    SNDSYS_leavecritical();
    return handle;
}

// Queues an audio request and returns the handle used to track it during playback.
int SNDSTRMI_queue(int sndstreamhandle, int holdtime, char *filename, int request, int source) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    if (!stream->freerequests.items) {
        return SNDERR_TOO_MANY;
    }
    SNDSYS_entercritical();
    enum { END_TAG = 0x6C454353 };
    if (source == 0) {
        request = STREAM_queuefile(stream->streamhandle, filename, request, END_TAG);
    } else if (source == 1) {
        request = STREAM_queuemem(stream->streamhandle, filename, 0, END_TAG);
    }
    if (!request) {
        SNDSYS_leavecritical();
        return SNDERR_GENERAL;
    }
    Snd::SNDSTREAMREQUEST *slot = (Snd::SNDSTREAMREQUEST *)SNDLINKI_pop(&stream->freerequests);
    memset(slot, 0, sizeof(*slot));
    SNDLINKI_pushtail(&stream->allocatedrequests, &slot->node);
    slot->streamrequestid = request;
    stream->lastsndrequesthandle += 0x100;
    if (stream->lastsndrequesthandle < 0) {
        stream->lastsndrequesthandle = 0;
    }
    slot->sndrequesthandle = stream->lastsndrequesthandle | sndstreamhandle;
    slot->holdtime = holdtime;
    int handle = slot->sndrequesthandle;
    SNDSYS_leavecritical();
    return handle;
}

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
        sndgs.streamrestore = 0;
    }
    SNDPKTPLAY_destroy(stream->packetinstancehandle);
    STREAMHANDLE streamhandle = stream->streamhandle;
    int fromtap = stream->fromtap;
    sndss.pssc[sndstreamhandle] = 0;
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
    stream->state = SNDSTREAM_STOPPED;
    memset(&stream->cursf, 0, sizeof(stream->cursf));
    memset(&stream->newsf, 0, sizeof(stream->newsf));
    memset(&stream->cursa, 0, sizeof(stream->cursa));
    memset(&stream->newsa, 0, sizeof(stream->newsa));
    SNDSYS_leavecritical();
    return SND_OK;
}
