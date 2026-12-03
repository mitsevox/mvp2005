// Both SN maps place the GameCube sound driver in snddrv.o.
// Its retail edges remain provisional beside 0x803AE124 and 0x803B1320.
#include "snd/cmn/sndarammem.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

#include <string.h>

struct OSMutex;

struct MIXCREATEOPTS {
    int rate;
    void (*freeVoice)(int);
    unsigned char voices;
    unsigned char channels;
    unsigned char reservedA;
};

extern "C" {
void DCFlushRange(void *address, unsigned long size);
void OSInitMutex(OSMutex *mutex);
void OSLockMutex(OSMutex *mutex);
void OSUnlockMutex(OSMutex *mutex);
unsigned long ARGetBaseAddress(void);
void ARQPostRequest(ARQRequest *request, unsigned long owner, unsigned long type,
                    unsigned long priority, unsigned long source, unsigned long destination,
                    unsigned long size, void (*callback)(unsigned long));
void ARQRemoveRequest(ARQRequest *request);
void AXFreeVoice(_AXVPB *voice);
void AXSetVoiceState(_AXVPB *voice, unsigned short state);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int enabled);
int MIX_getframe(int voice);
void SNDSYS_linkmaincpumixer();
}

extern OSMutex lbl_806AA030;
extern SNDDRVSTATE lbl_8069E200;
extern void (*lbl_806AA4C8)(MIXCREATEOPTS *);
extern void (*lbl_806AA4CC)();
extern void (*lbl_806AA4DC)(int);

void SNDDRV_freeaxvoice(int voice, int freeMode);

enum {
    SND_PLAYLOC_DSP = 0x200,
    SND_SAMPLEREP_DSP_ADPCM = 0x12
};

// Releases the hardware voices deferred from the prior audio frame.
void SNDDRV_freenextframe() {
    if (lbl_8069E200.pendingVoiceFrees) {
        for (int i = 0; i < 48; ++i) {
            if (lbl_8069E200.voices[i].freeNextFrame) {
                AXFreeVoice(lbl_8069E200.voices[i].axvoice);
                lbl_8069E200.voices[i].freeNextFrame = 0;
                --lbl_8069E200.pendingVoiceFrees;
                lbl_8069E200.voices[i].axvoice = 0;
                if (!lbl_8069E200.pendingVoiceFrees) {
                    break;
                }
            }
        }
    }
}

// Returns a finished mixer voice to its reserved range.
void SNDDRV_mixvoicefree(int voice) {
    SNDVOICEI_free(voice + sndgs.sso.set.voicesdsp);
}

// Detaches all channels of the sample after the DSP takes back one hardware voice.
void SNDDRV_callbackdropvoice(void *voice) {
    const SNDDRVAXCURSOR *ax = (const SNDDRVAXCURSOR *)voice;
    int voiceIndex = ax->userContext;
    CHANPUB *channel = &sndgs.chan[voiceIndex];
    int masterChannel = channel->masterchan;
    unsigned int master = masterChannel != -1 ? masterChannel : voiceIndex;
    channel = &sndgs.chan[master];
    for (int i = 0; i < channel->numchan; ++i) {
        int index = channel->voices[i];
        if (lbl_8069E200.voices[index].axvoice) {
            if (index == (int)ax->userContext) {
                SNDDRV_freeaxvoice(index, 1);
            } else {
                SNDDRV_freeaxvoice(index, 2);
            }
            lbl_8069E200.voices[channel->voices[i]].active = 0;
        }
    }
}

// Releases SND's DSP voice ownership immediately, on reassignment, or on the next frame.
void SNDDRV_freeaxvoice(int voice, int freeMode) {
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    _AXVPB *ax = dsp->axvoice;
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRV_DSPMixerReleaseChannel(ax);
    dsp->startAddress = ~0U;
    if (channel->status) {
        SNDVOICEI_free(voice);
    }
    if (freeMode == 0) {
        if (ax) {
            AXFreeVoice(ax);
            dsp->axvoice = 0;
        }
    } else if (freeMode == 2) {
        if (!dsp->released && ax) {
            dsp->freeNextFrame = 1;
            ++lbl_8069E200.pendingVoiceFrees;
        }
    } else if (freeMode == 1) {
        if (dsp->freeNextFrame == 1) {
            dsp->freeNextFrame = 0;
            --lbl_8069E200.pendingVoiceFrees;
        }
        dsp->axvoice = 0;
    }
    if (!dsp->released) {
        dsp->released = 1;
    }
}

// Reserves an ARAM transfer slot. The queue must have a free entry before posting.
int SNDDRV_dmaslotenter(int handle) {
    int slot = 0;
    int interrupts = OSDisableInterrupts();
    while (slot < 64 && lbl_8069E200.transfers[slot].handle != -1) {
        ++slot;
    }
    lbl_8069E200.transfers[slot].handle = handle;
    OSRestoreInterrupts(interrupts);
    return slot;
}

// Releases the queue slot whose request finished.
void SNDDRV_dmcallback(unsigned long requestAddress) {
    SNDDRVREQUEST *request = (SNDDRVREQUEST *)requestAddress;
    lbl_8069E200.lastDmaHandle = request->owner;
    for (int slot = 0; slot < 64; ++slot) {
        if (lbl_8069E200.transfers[slot].handle == (int)request->owner) {
            lbl_8069E200.transfers[slot].handle = -1;
            return;
        }
    }
}

// Records a new transfer for retry or submits the request again in its existing slot.
int SNDDRV_dmapost(unsigned long priority, void *source, void *destination, unsigned long size, int slot) {
    int interrupts = OSDisableInterrupts();
    int transfer;
    int handle;
    if (slot == -1) {
        transfer = SNDDRV_dmaslotenter(lbl_8069E200.nextDmaHandle);
        handle = lbl_8069E200.nextDmaHandle;
        lbl_8069E200.transfers[transfer].priority = priority;
        lbl_8069E200.transfers[transfer].source = source;
        lbl_8069E200.transfers[transfer].destination = destination;
        lbl_8069E200.transfers[transfer].size = (size + 31) & ~31UL;
        lbl_8069E200.transfers[transfer].tick = sndgs.audiotick;
    } else {
        transfer = slot;
        handle = lbl_8069E200.transfers[transfer].handle;
    }
    ARQPostRequest((ARQRequest *)&lbl_8069E200.transfers[transfer].request, handle, 0,
                   priority, (unsigned long)source, (unsigned long)destination,
                   (size + 31) & ~31UL, SNDDRV_dmcallback);
    OSRestoreInterrupts(interrupts);
    return lbl_8069E200.nextDmaHandle++;
}

// Reposts stale transfers using their saved parameters and queue slots.
void SNDDRV_restoredma(int handle) {
    int interrupts = OSDisableInterrupts();
    for (int slot = 0; slot < 64; ++slot) {
        if (lbl_8069E200.transfers[slot].handle == handle) {
            ARQRemoveRequest((ARQRequest *)&lbl_8069E200.transfers[slot].request);
            SNDDRV_dmapost(lbl_8069E200.transfers[slot].priority,
                           lbl_8069E200.transfers[slot].source,
                           lbl_8069E200.transfers[slot].destination,
                           lbl_8069E200.transfers[slot].size, slot);
        }
    }
    OSRestoreInterrupts(interrupts);
}

// Starts the software mixer and allocates aligned output buffers for its channels.
void SNDDRV_initmixer() {
    SNDSYS_linkmaincpumixer();
    MIXCREATEOPTS options;
    options.voices = sndgs.sso.set.voicesmaincpu;
    if (sndgs.sso.set.outputchannels != 1) {
        options.channels = sndgs.sso.set.outputchannels;
    } else {
        options.channels = 2;
    }
    options.rate = sndgs.sso.set.outputrate;
    options.freeVoice = SNDDRV_mixvoicefree;
    options.reservedA = 0;
    lbl_806AA4C8(&options);

    SNDSYS_entercritical();
    for (int i = 0; i < options.channels; ++i) {
        lbl_8069E200.outputAllocations[i] = SNDMEMI_allocz(0x2A0);
        lbl_8069E200.alignedOutputs[i] =
            (void *)(((unsigned int)lbl_8069E200.outputAllocations[i] + 31) & ~31U);
    }
    SNDSYS_leavecritical();
    lbl_8069E200.mixerActive = 1;
}

// Releases the output buffers before tearing down the software mixer.
void SNDDRV_restoremixer() {
    lbl_8069E200.mixerActive = 0;
    SNDSYS_entercritical();
    for (int i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        SNDMEMI_free(lbl_8069E200.outputAllocations[i]);
    }
    SNDSYS_leavecritical();
    lbl_806AA4CC();
}

// Publishes the software and DSP playback modes and the GameCube ARAM pool.
int SNDPLATFORM_outputcaps() {
    sndgs.sso.cap.voicesmaincpumax = 32;
    sndgs.sso.cap.outputratemin = 32000;
    sndgs.sso.set.rendermode[0] = 0x220;
    sndgs.sso.cap.outputchannelsmax = 4;
    sndgs.sso.set.rendermode[1] = 0x24;
    sndgs.sso.set.voicesdsp = 48;
    sndgs.sso.set.maxstreams = 8;
    sndgs.sso.set.outputrate = 32000;
    sndgs.sso.set.outputchannels = 2;
    sndgs.sso.set.initaram = 1;
    sndgs.sso.cap.voicesdspmax = 48;
    sndgs.sso.cap.outputratemax = 32000;
    sndgs.sso.cap.outputchannelsmin = 1;
    sndgs.sso.set.outputspdifmode = 1;
    sndgs.sso.cap.numrendermodes = 2;
    sndgs.sso.cap.rendermode[0] = 0x220;
    sndgs.sso.cap.rendermode[1] = 0x24;
    sndgs.sso.set.numrendermodes = 2;
    sndgs.sso.set.voicesmaincpu = 8;
    sndgs.sso.set.arampooladdr = ARGetBaseAddress() + 256;
    sndgs.sso.set.arampoolsize = 0x800000 - sndgs.sso.set.arampooladdr;
    return 0;
}

// Validates the requested GameCube playback settings before installing them.
int SNDPLATFORM_outputset() {
    SNDSYSSET requested = sndgs.sso.set;
    if (sndgs.installed) {
        sndgs.sso.set = sndgs.prevset;
    }
    requested.outputrate = 32000;
    if (requested.outputchannels < sndgs.sso.cap.outputchannelsmin) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmin;
    }
    if (requested.outputchannels > sndgs.sso.cap.outputchannelsmax) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmax;
    }
    if (requested.voicesmaincpu > sndgs.sso.cap.voicesmaincpumax) {
        requested.voicesmaincpu = sndgs.sso.cap.voicesmaincpumax;
    }
    if (requested.voicesdsp > sndgs.sso.cap.voicesdspmax) {
        requested.voicesdsp = sndgs.sso.cap.voicesdspmax;
    }
    if (requested.maxstreams > 32) {
        requested.maxstreams = 32;
    }
    if (sndgs.installed) {
        return 0;
    }
    sndgs.voicestotal = requested.voicesmaincpu + requested.voicesdsp;
    sndgs.sso.set = requested;
    return 0;
}

// Supplies the voice range for the playback location requested by the allocator.
void SNDPLATFORM_getvoicerange(int playloc, int *minimum, int *maximum) {
    if (playloc & 0x200) {
        *minimum = 0;
        *maximum = sndgs.sso.set.voicesdsp;
    } else if (playloc & SND_PLAYLOC_MAINCPU) {
        *minimum = sndgs.sso.set.voicesdsp;
        *maximum = sndgs.voicestotal;
    }
}

// Resolves a timbre's sample address relative to the first payload in its bank.
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *header, char *data, int *firstOffset) {
    if (!*firstOffset) {
        *firstOffset = header->sampleoffset[0];
    }
    *header->paudioramaddr = (int)(data + (header->sampleoffset[0] - *firstOffset));
    return 0;
}

// Looks up the controlling voice and uses the voice itself for a standalone sample.
int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *channel = &sndgs.chan[voice];
    short master = channel->masterchan;
    if (master == -1) {
        return voice;
    }
    return master;
}

// Returns the packet channel within a multichannel sample, with channel zero as the default.
int SNDDRV_getsamplechan(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *entry = &sndgs.chan[voice];
    short master = entry->masterchan;
    if (master == -1) {
        return 0;
    }
    entry = &sndgs.chan[master];
    for (int channel = 1; channel < 6; ++channel) {
        if (entry->voices[channel] == voice) {
            return channel;
        }
    }
    return 0;
}

// Reports how much memory the GameCube packet player needs for its private state.
int SNDPLATFORM_packetoverhead() {
    return 0x25E4;
}

// Gives each DSP sample channel its own aligned staging buffer and ARAM range.
int SNDPLATFORM_packetplaycreate(int slot, void *memory) {
    SNDDRVPKTCHAN *packet = (SNDDRVPKTCHAN *)memory;
    memset(packet, 0, sizeof(*packet));
    packet->aramBuffers[0] = SNDPLATFORM_memalloc(0, 0x4800);
    if (!packet->aramBuffers[0]) {
        return -9;
    }
    for (int i = 0; i < 6; ++i) {
        packet->aramBuffers[i] = packet->aramBuffers[0] + i * 0xC00;
        packet->alignedBuffers[i] = (void *)(((unsigned int)packet->buffers[i] + 31) & ~31U);
    }
    packet->voice = -1;
    lbl_8069E200.packets[slot] = packet;
    return 0;
}

// Releases the packet's shared ARAM allocation and clears its channel addresses.
int SNDPLATFORM_packetplaydestroy(int slot) {
    SNDDRVPKTCHAN *packet = lbl_8069E200.packets[slot];
    SNDPLATFORM_memfree(0, packet->aramBuffers[0]);
    for (int i = 0; i < 6; ++i) {
        packet->aramBuffers[i] = 0;
    }
    lbl_8069E200.packets[slot] = 0;
    return 0;
}

// Returns the platform latency correction consumed by the public SND latency query.
int SNDPLATFORM_outputlatency() {
    return -15;
}

// Refreshes the direct mix when an active voice's dry level changes.
void Snd::Hal::SetDry(int voice) {
    if (sndgs.chan[voice].rendermode & (SND_PLAYLOC_MAINCPU | SND_PLAYLOC_DSP)) {
        SetVol(voice);
    }
}

// Keeps all software-mixed channels of a voice on the same time scale.
int SNDPLATFORM_timemult(int voice, int multiplier) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_settimemult(channel->voices[i] - sndgs.sso.set.voicesdsp, multiplier);
        }
    }
    return 0;
}

// Scales the low-pass cutoff against the configured output rate.
void SNDPLATFORM_lowpass(int voice, int cutoff) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        float factor = (float)cutoff * (1.0f / ((unsigned int)sndgs.sso.set.outputrate * 0.5f));
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_setlowpass(channel->voices[i] - sndgs.sso.set.voicesdsp, factor);
        }
    }
}

// Applies the high-pass cutoff to each software-mixed sample channel.
void SNDPLATFORM_highpass(int voice, int cutoff) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_sethighpass(channel->voices[i] - sndgs.sso.set.voicesdsp, cutoff);
        }
    }
}

// Returns the number of frames played by either the DSP or the software mixer.
int SNDPLATFORM_getcurframe(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        const SNDDRVAXCURSOR *cursor = (const SNDDRVAXCURSOR *)dsp->axvoice;
        if (!cursor) {
            return SNDERR_INV_PARAM;
        }
        unsigned int address = ((unsigned int)cursor->currentAddressHi << 16) + cursor->currentAddressLo;
        if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
            return ((int)(address - dsp->startAddress) * 7) >> 3;
        }
        return address - dsp->startAddress;
    }
    return MIX_getframe(voice - sndgs.sso.set.voicesdsp);
}

// Stops every channel of a voice and clears any associated DSP packet instance.
int SNDPLATFORM_stop(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        if (dsp->packetSlot >= 0) {
            lbl_8069E200.packets[dsp->packetSlot]->voice = -1;
            dsp->packetSlot = -1;
        }
        for (int i = 0; i < channel->numchan; ++i) {
            _AXVPB *ax = lbl_8069E200.voices[channel->voices[i]].axvoice;
            if (!ax) {
                return SNDERR_INV_PARAM;
            }
            AXSetVoiceState(ax, 0);
            if (lbl_8069E200.voices[channel->voices[i]].active) {
                SNDDRV_freeaxvoice(channel->voices[i], 0);
                lbl_8069E200.voices[channel->voices[i]].active = 0;
            }
        }
    } else {
        for (int i = 0; i < channel->numchan; ++i) {
            lbl_806AA4DC(channel->voices[i] - sndgs.sso.set.voicesdsp);
            SNDVOICEI_free(channel->voices[i]);
        }
    }
    return 0;
}

// Provides a matching filter chain for each channel when the CPU mixes the sample.
int SNDPLATFORM_filteradd(int voice, SNDFILTERDEF *filter) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_filteradd(channel->voices[i] - sndgs.sso.set.voicesdsp, i, filter);
        }
        return 0;
    }
    return -7;
}

// Delegates ARAM allocation to the installed callback or falls back to the built-in pool.
unsigned int SNDPLATFORM_memalloc(int, int size) {
    size = (size + 31) & ~31;
    if (sndgs.sso.vec.aramalloc) {
        return sndgs.sso.vec.aramalloc(size);
    }
    return SNDARAM_alloc(size);
}

// Returns the sample range to the same allocation service used for downloads.
unsigned int SNDPLATFORM_memfree(int, unsigned int address) {
    if (!sndgs.sso.vec.aramfree) {
        SNDARAM_free(address);
    } else {
        sndgs.sso.vec.aramfree(address);
    }
    return 0;
}

// Flushes CPU writes before handing the sample data to the ARAM transfer queue.
int SNDPLATFORM_download(int, void *source, void *destination, int size) {
    DCFlushRange(source, size);
    return SNDDRV_dmapost(0, source, destination, size, -1);
}

// Polls a queued download and resubmits stale transfers after releasing the interrupt lock.
int SNDPLATFORM_downloadcomplete(int handle) {
    int interrupts = OSDisableInterrupts();
    for (int i = 0; i < 64; ++i) {
        if (lbl_8069E200.transfers[i].handle != -1 && lbl_8069E200.transfers[i].handle == handle) {
            if (sndgs.audiotick - lbl_8069E200.transfers[i].tick > 200) {
                OSRestoreInterrupts(interrupts);
                SNDDRV_restoredma(handle);
            } else {
                OSRestoreInterrupts(interrupts);
            }
            return 0;
        }
    }
    OSRestoreInterrupts(interrupts);
    return 1;
}

// Creates the GameCube mutex that serializes changes to the sound state.
void SNDI_mutexalloc() {
    OSInitMutex(&lbl_806AA030);
}

// Leaves the driver-owned GameCube mutex storage in place during sound shutdown.
void SNDI_mutexfree() {}

// Acquires the shared sound-state lock.
void SNDI_mutexlock() {
    OSLockMutex(&lbl_806AA030);
}

// Releases the shared sound-state lock.
void SNDI_mutexunlock() {
    OSUnlockMutex(&lbl_806AA030);
}
