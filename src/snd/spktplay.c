#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/satospkr.h"

SNDPACKETSTATE sndpps;

// Returns the index of the source backed by the highest-numbered voice.
int SNDPKTPLAYI_gethighchannel(int voice, int channels) {
    int highestVoice = -1;
    int highestSource = -1;
    for (int source = 0; source < channels; ++source) {
        if (sndgs.chan[voice].voices[source] > highestVoice) {
            highestVoice = sndgs.chan[voice].voices[source];
            highestSource = source;
        }
    }
    return highestSource;
}

// Includes the fixed packet-channel state and the requested packet entries.
int SNDPKTPLAYI_overhead(int maxpackets) {
    return sizeof(SNDPACKETCHAN) + maxpackets * sizeof(SNDPACKETENTRY);
}

// Returns the storage required by both the packet queue and the sound driver.
int SNDPKTPLAY_overhead(int maxpackets) {
    return SNDPKTPLAYI_overhead(maxpackets) + SNDPLATFORM_packetoverhead();
}

// Gives the driver its part of the caller's memory before claiming a packet slot.
int SNDPKTPLAY_create(void (*release)(void *, void *), void (*frames)(int, int, void *), void *client, void *memory, int size) {
    SNDPACKETCHAN *channel;
    void *platformmem;
    int result;
    int handle = 0;

    SNDSYS_entercritical();
    for (; handle < sndgs.sso.set.maxstreams; ++handle) {
        if (!sndpps.ppc[handle]) {
            result = SNDPLATFORM_packetplaycreate(handle, memory);
            goto found;
        }
    }
    SNDSYS_leavecritical();
    return SNDERR_ALLOCATE;

found:
    if (result < 0) {
        SNDSYS_leavecritical();
        return SNDERR_MEM;
    }
    platformmem = memory;
    memory = (char *)memory + SNDPLATFORM_packetoverhead();
    channel = (SNDPACKETCHAN *)memory;
    size -= SNDPLATFORM_packetoverhead();
    channel->maxpackets = (size - sizeof(SNDPACKETCHAN)) / sizeof(SNDPACKETENTRY);
    channel->pplatformmem = platformmem;
    channel->preleasefunc = release;
    channel->pframesfunc = frames;
    channel->pclientdata = client;
    channel->shandle = -1;
    sndpps.ppc[handle] = channel;
    SNDSYS_leavecritical();
    return handle;
}

// Takes voices for a packet player's channels and starts the driver on them. Tries the next way of playing when
// the driver refuses one. Returns the sound's handle.
int SNDPKTPLAY_start(int packetinstancehandle, SNDSAMPLEFORMAT *format, SNDSAMPLEATTR *attributes, SNDPLAYOPTS *options) {
    SNDIPATCHHEADER header;
    int minVoice;
    int maxVoice;
    int handle;
    int renderIndex = 0;
    int done = 0;
    int renderMode;
    int i;

    SNDI_checkplayopts(options);
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    int channels = format->channels;
    header.numchan = format->channels;
    header.rendermode = attributes->rendermode;
    renderIndex = 0;
    channel->sampleformat = *format;
    channel->lastpackethandle = 0;
    channel->outstandingframes = 0;
    channel->outstandingplatformframes = 0;
    channel->masterCurrentPacket = 0;
    channel->masterReleasePacket = 0;
    channel->submitpacket = 0;
    channel->releasepacket = 0;
    for (i = 0; i < channel->sampleformat.channels; ++i) {
        channel->numPacketsProcessed[i] = 0;
        channel->outstandingpackets[i] = 0;
        channel->playpacket[i] = 0;
        channel->ptsdata[i] = attributes->ptsdata[i];
    }

    // Nothing ever sets done.
    while (!done && (renderMode = SNDI_validrendermode(&renderIndex, &header)) != 0) {
        SNDPLATFORM_getvoicerange(renderMode, &minVoice, &maxVoice);
        int voice = SNDVOICEI_alloc(channels, SNDDRV_PRIORITY_MAX, &handle, minVoice, maxVoice);
        if (voice < 0) {
            channel->shandle = SNDERR_ALLOCATE;
            continue;
        }
        channel->shandle = handle;
        channel->masterpacketchan = SNDPKTPLAYI_gethighchannel(voice, format->channels);

        CHANPUB *master = &sndgs.chan[voice];
        master->sustainend = -1;
        master->frames = 0;
        master->samplerate = format->samplerate;
        master->samplerep = format->samplerep;
        master->numchan = format->channels;
        if (format->channels == 1) {
            master->azimuth = options->azimuth;
        } else {
            Snd::Util::SetDefaultAzimuths(master);
        }
        master->bhandle = -1;
        master->builtinazimuth = 0;
        master->initialdetune = attributes->detune;
        master->progpitch = options->pitchmult;
        master->pitchbend = options->bend;
        master->progfxlevel = options->fxlevel0;
        master->pFxVolume->fxLevel = options->fxlevel0 * (1.0f / 127.0f);
        master->bendrange = attributes->bendrange * 100;
        master->patchkey = 0;
        master->ismaster = 0;
        master->pbendtable = 0;
        master->ppitchlfo = 0;
        master->programmedVol = options->vol * (1.0f / 127.0f);
        for (i = 0; i < format->channels; ++i) {
            master->azimuthOffsets[i] = attributes->azimuth[i] - sndgs.srcchancfg3d[format->channels - 1][i];
            CHANPUB *source = &sndgs.chan[master->voices[i]];
            source->rendermode = renderMode;
            source->drylevel = options->drylevel;
            source->builtinvol = attributes->vol;
            source->programmedVol = master->programmedVol;
            source->pvoltable = 0;
            source->numenvelopes = 1;
            source->releaseenvelope = 0;
            source->curenvelope = 0;
            source->fadePer100Hz = 0.0f;
            source->envvol = 127 << 16;
            source->envduration = 0x7FFFFFFF;
            source->envpertick = 0;
            source->paenvelope = 0;
            source->pvollfo = 0;
            Snd::Util::FastVol(source);
            if (i == Snd::CHANNEL_LFE) {
                source->isLfe = 1;
            } else {
                source->isLfe = 0;
            }
            source->elevation = 0;
        }
        if (format->channels == 1) {
            master->elevation = options->elevation;
        }
        for (i = 0; i < format->channels; ++i) {
            CHANPUB *source = &sndgs.chan[master->voices[i]];
            source->azimuth += master->azimuthOffsets[i];
        }
        master->detunepitch = 0;
        iSNDcalcpitch(voice);
        int result = SNDPLATFORM_packetplay(packetinstancehandle, voice, options->timemult, options->lowpasscutoff,
                                            options->highpasscutoff, format, attributes);
        if (result < 0) {
            for (i = 0; i < channels; ++i) {
                SNDVOICEI_free(sndgs.chan[voice].voices[i]);
            }
            channel->shandle = result;
        } else {
            break;
        }
    }
    return channel->shandle;
}

// Queues the submitted samples across all source channels and returns their packet handle.
int SNDPKTPLAY_submit(int packetinstancehandle, SNDPACKET *packet) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    int i;
    for (i = 0; i < channel->sampleformat.channels; ++i) {
        if (channel->outstandingpackets[i] >= channel->maxpackets - 1) {
            return SNDERR_TOO_MANY;
        }
    }
    SNDPACKETENTRY *entry = &channel->pe[channel->submitpacket];
    entry->numframes = packet->numframes;
    entry->continuation = packet->continuation;
    entry->handle = channel->lastpackethandle;
    for (i = 0; i < channel->sampleformat.channels; ++i) {
        entry->psamples[i] = packet->psamples[i];
        ++channel->outstandingpackets[i];
    }
    channel->outstandingframes += packet->numframes;
    int handle = channel->lastpackethandle;
    ++channel->lastpackethandle;
    if (++channel->submitpacket >= channel->maxpackets) {
        channel->submitpacket = 0;
    }
    return handle;
}

// The most occupied source channel limits the number of packets that can be submitted.
int SNDPKTPLAY_submitspace(int packetinstancehandle) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    int outstanding = 0;
    for (int source = 0; source < channel->sampleformat.channels; ++source) {
        if (channel->outstandingpackets[source] >= outstanding) {
            outstanding = channel->outstandingpackets[source];
        }
    }
    return channel->maxpackets - outstanding - 1;
}

// Counts frames in the software queue and frames already passed to the driver.
int SNDPKTPLAY_framesoutstanding(int packetinstancehandle) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    return channel->outstandingframes + channel->outstandingplatformframes;
}

// Purging selected packets is unsupported by this packet-player backend.
int SNDPKTPLAY_purge(int, int, int) {
    return SNDERR_UNSUPPORTED;
}

// Stops playback and releases the per-source packet state for the slot.
int SNDPKTPLAY_stop(int packetinstancehandle) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    SNDstop(channel->shandle);
    SNDPKTPLAYI_flushcallbackdata();
    SNDPKTPLAY_purge(packetinstancehandle, 0, 0x7fffffff);
    channel->shandle = -1;
    for (int source = 0; source < channel->sampleformat.channels; ++source) {
        if (channel->ptsdata[source]) {
            SNDMEMI_free(channel->ptsdata[source]);
        }
    }
    return 0;
}

// Frees the driver slot and makes the slot available to future packet players.
int SNDPKTPLAY_destroy(int packetinstancehandle) {
    SNDSYS_entercritical();
    SNDPLATFORM_packetplaydestroy(packetinstancehandle);
    sndpps.ppc[packetinstancehandle] = 0;
    SNDSYS_leavecritical();
    return 0;
}

// Hands the driver the next packet of one source channel. A packet that every channel has finished with is given
// back to its owner. Returns -1 for a packet without samples and 0 when the queue is empty.
void *SNDPKTPLAYI_get(int packetinstancehandle, int chan, int *pframes, int *pcontinuation) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    int release = 1;
    int current = 1;
    int i;
    for (i = 0; i < channel->sampleformat.channels; ++i) {
        if (channel->numPacketsProcessed[i] <= channel->masterReleasePacket) {
            release = 0;
        }
    }
    if (release) {
        SNDPACKETENTRY *finished = &channel->pe[channel->releasepacket];
        if (channel->preleasefunc) {
            SNDIPACKETCALLBACK *callback = &sndpps.spcb[sndpps.callbackindex];
            callback->type = 1;
            callback->chan = packetinstancehandle;
            callback->u.psamples = finished->psamples[0];
            ++sndpps.callbackindex;
        }
        ++channel->releasepacket;
        ++channel->masterReleasePacket;
        if (channel->releasepacket >= channel->maxpackets) {
            channel->releasepacket = 0;
        }
    }
    if (channel->outstandingpackets[chan] == 0) {
        return 0;
    }
    SNDPACKETENTRY *entry = &channel->pe[channel->playpacket[chan]];
    *pframes = entry->numframes;
    *pcontinuation = entry->continuation;
    ++channel->playpacket[chan];
    ++channel->numPacketsProcessed[chan];
    i = 0;
    do {
        if (channel->numPacketsProcessed[i] <= channel->masterCurrentPacket) {
            current = 0;
        }
        ++i;
    } while (current == 1 && i < channel->sampleformat.channels);
    if (current) {
        ++channel->masterCurrentPacket;
        channel->outstandingframes -= entry->numframes;
        channel->outstandingplatformframes += entry->numframes;
    }
    if (channel->playpacket[chan] >= channel->maxpackets) {
        channel->playpacket[chan] = 0;
    }
    --channel->outstandingpackets[chan];
    void *samples = (void *)-1;
    if (entry->psamples[chan]) {
        samples = entry->psamples[chan];
    }
    return samples;
}

// Only the master channel advances frame accounting and notifies the packet client.
void SNDPKTPLAYI_freeframes(int packetinstancehandle, int chan, int frames) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    if (chan == channel->masterpacketchan) {
        channel->outstandingplatformframes -= frames;
        if (channel->pframesfunc) {
            SNDIPACKETCALLBACK *callback = &sndpps.spcb[sndpps.callbackindex];
            callback->type = 0;
            callback->chan = packetinstancehandle;
            callback->u.frames = frames;
            ++sndpps.callbackindex;
        }
    }
}

// Delivers queued frame and release notifications, then clears the callback queue.
void SNDPKTPLAYI_flushcallbackdata() {
    for (int i = 0; i < sndpps.callbackindex; ++i) {
        SNDIPACKETCALLBACK *callback = &sndpps.spcb[i];
        int handle = callback->chan;
        SNDPACKETCHAN *channel = sndpps.ppc[handle];
        if (callback->type == 0) {
            channel->pframesfunc(handle, callback->u.frames, channel->pclientdata);
        } else {
            channel->preleasefunc(callback->u.psamples, channel->pclientdata);
        }
    }
    sndpps.callbackindex = 0;
}
