// Both SN maps place the packet-player API in spktplay.o.
#include "snd/cmn/sndcmn.h"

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
    int handle = 0;
    SNDSYS_entercritical();
    for (; handle < sndgs.sso.set.maxstreams; ++handle) {
        if (!sndpps.ppc[handle]) {
            break;
        }
    }
    if (handle == sndgs.sso.set.maxstreams) {
        SNDSYS_leavecritical();
        return SNDERR_ALLOCATE;
    }
    if (SNDPLATFORM_packetplaycreate(handle, memory) < 0) {
        SNDSYS_leavecritical();
        return SNDERR_MEM;
    }
    SNDPACKETCHAN *channel = (SNDPACKETCHAN *)((char *)memory + SNDPLATFORM_packetoverhead());
    size -= SNDPLATFORM_packetoverhead();
    channel->maxpackets = (size - sizeof(SNDPACKETCHAN)) / sizeof(SNDPACKETENTRY);
    channel->pplatformmem = memory;
    channel->preleasefunc = release;
    channel->pframesfunc = frames;
    channel->pclientdata = client;
    channel->shandle = -1;
    sndpps.ppc[handle] = channel;
    SNDSYS_leavecritical();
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

// Stops playback and releases the per-source decoder storage for the slot.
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

// Only the master channel advances frame accounting and notifies the packet client.
void SNDPKTPLAYI_freeframes(int packetinstancehandle, int chan, int frames) {
    SNDPACKETCHAN *channel = sndpps.ppc[packetinstancehandle];
    if (chan == channel->masterpacketchan) {
        channel->outstandingplatformframes -= frames;
        if (channel->pframesfunc) {
            SNDIPACKETCALLBACK *callback = &sndpps.spcb[sndpps.callbackindex];
            callback->type = 0;
            callback->u.frames = frames;
            callback->chan = packetinstancehandle;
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
