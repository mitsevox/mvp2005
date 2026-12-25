#include "snd/sndstream.h"
#include "realcore/realfile/stream_chunk.h"

#include <string.h>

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

// Fades source channels to the requested level, or applies it immediately for a nonpositive duration.
int SNDSTRM_autovol(int sndStrmHandle, int time, int targetVol) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndStrmHandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    float volume = targetVol * (1.0f / 127.0f);
    if (time <= 0) {
        return SNDSTRM_setvol(sndStrmHandle, Snd::CHANNEL_ALL, volume);
    }
    for (int channel = 0; channel < Snd::CHANNEL_MAX; ++channel) {
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[channel];
        if (source->fader.incrementPerUpdate != 0.0f) {
            Snd::Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
        }
        source->fader.targetVol = volume;
        source->fader.incrementPerUpdate = (volume - source->vol) * Snd::gVariableTimerPeriod / time;
        if (source->fader.incrementPerUpdate != 0.0f) {
            source->fader.variableTimerClient.pClientFunc = Snd::StreamFader;
            source->fader.variableTimerClient.pClientData = source;
            Snd::Util::AddVariableTimerClient(&source->fader.variableTimerClient);
        }
    }
    return SND_OK;
}
