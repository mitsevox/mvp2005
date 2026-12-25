#include "snd/sndstream.h"
#include "realcore/realfile/stream.h"
#include "snd/satospkr.h"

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

// Lays a sound stream out in the caller's memory: its state, effects levels, requests, packets, and, unless it takes
// its sound from another file stream, a file stream of its own in what is left.
int SNDSTRMI_create(SNDPLAYOPTS *pspo, int maxrequests, int maxchunks, void *pmem, int memsize, STREAMHANDLE streamhandle, int fromtap) {
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.sso.set.maxstreams; ++i) {
        if (!lbl_8069CADC.pssc[i]) {
            goto success;
        }
    }
    SNDSYS_leavecritical();
    return SNDERR_ALLOCATE;

success:
    int handle = i;
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)pmem;
    pmem = (char *)pmem + sizeof(*stream) + lbl_80625448 * sizeof(Snd::SNDSTREAMFXVOLUME);
    memsize -= sizeof(*stream) + lbl_80625448 * sizeof(Snd::SNDSTREAMFXVOLUME);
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
    for (i = 0; i < lbl_80625448; ++i) {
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
    lbl_8069CADC.pssc[handle] = stream;
    if (!fromtap) {
        SNDSTRM_setgreedylevel(handle, STREAM_buffersize(stream->streamhandle) / 3);
    }
    stream->newsa.ptsdata[0] = 0;
    SNDSTRM_purge(handle);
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
    stream->state = SNDSTREAM_STOPPED;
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

// Turns a source channel of a stream to an angle in degrees, or turns the whole sound by that angle.
int SNDSTRM_setazimuth(int sndStrmHandle, Snd::Channel sourceChannel, float azimuth) {
    int i;

    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndStrmHandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    unsigned short angle = Snd::Util::Az360To65536(azimuth);
    stream->useOldAzimuthBehaviour = 0;
    if (sourceChannel == Snd::CHANNEL_ALL) {
        float sourceAzimuth;
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            sourceAzimuth = Snd::AZIMUTH_DEFAULT;
        } else {
            sourceAzimuth = azimuth;
        }
        for (int channel = 0; channel < Snd::CHANNEL_MAX; ++channel) {
            Snd::StreamSourceChannelState *source = &stream->sourceChannelState[channel];
            source->isDirect = 0;
            source->azimuth = sourceAzimuth;
        }
    } else {
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[sourceChannel];
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            source->azimuth = Snd::AZIMUTH_DEFAULT;
            source->isDirect = 0;
        } else {
            source->azimuth = azimuth;
            source->isDirect = 1;
        }
    }
    int master = SNDVOICEI_get(stream->shandle);
    if (master < 0) {
        return SND_OK;
    }
    CHANPUB *masterVoice = &sndgs.chan[master];
    if (sourceChannel == Snd::CHANNEL_ALL) {
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][masterVoice->numchan - 1];
            for (i = 0; i < masterVoice->numchan; ++i) {
                int voice = masterVoice->voices[i];
                sndgs.chan[voice].azimuth = azimuths[i] << 8;
                Snd::Hal::SetPan(voice);
            }
        } else {
            const unsigned char *offsets = lbl_806099A0[stream->cursf.channels - 1];
            for (i = 0; i < masterVoice->numchan; ++i) {
                int voice = masterVoice->voices[i];
                sndgs.chan[voice].azimuth = angle + (offsets[i] << 8);
                Snd::Hal::SetPan(voice);
            }
        }
    } else {
        int index = Snd::gChannelToVoiceIndexLut[masterVoice->numchan - 1][sourceChannel];
        int voice = masterVoice->voices[index];
        CHANPUB *channel = &sndgs.chan[voice];
        if (index != Snd::NO_VOICE) {
            if (azimuth == Snd::AZIMUTH_DEFAULT) {
                const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][masterVoice->numchan - 1];
                channel->azimuth = azimuths[index] << 8;
            } else {
                channel->azimuth = angle;
            }
            Snd::Hal::SetPan(voice);
        }
    }
    return SND_OK;
}

// Moves a fading source channel one step nearer to its target volume, and stops when it is there.
void Snd::StreamFader(void *pClientData) {
    StreamSourceChannelState *source = (StreamSourceChannelState *)pClientData;

    source->vol += source->fader.incrementPerUpdate;
    if (source->fader.incrementPerUpdate < 0.0f) {
        if (source->vol <= source->fader.targetVol) {
            source->vol = source->fader.targetVol;
            source->fader.incrementPerUpdate = 0.0f;
        }
    } else if (source->vol >= source->fader.targetVol) {
        source->vol = source->fader.targetVol;
        source->fader.incrementPerUpdate = 0.0f;
    }
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)((char *)source - (offsetof(SNDSTREAMCHANNEL, sourceChannelState) + source->sourceChannel * sizeof(StreamSourceChannelState)));
    int master = SNDVOICEI_get(stream->shandle);
    if (master >= 0) {
        CHANPUB *masterVoice = &sndgs.chan[master];
        int index = gChannelToVoiceIndexLut[masterVoice->numchan - 1][source->sourceChannel];
        if (index != NO_VOICE) {
            int voice = masterVoice->voices[index];
            CHANPUB *channel = &sndgs.chan[voice];
            channel->programmedVol = source->vol;
            Util::FastVol(channel);
            Hal::SetVol(voice);
            for (int fx = 0; fx < lbl_80625448; ++fx) {
                SNDPLATFORM_setfxlevel(master, fx);
            }
        }
    }
    if (source->fader.incrementPerUpdate == 0.0f) {
        Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
    }
}
