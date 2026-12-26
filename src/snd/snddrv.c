// The GameCube sound driver.
#include "snd/sndstream.h"
#include "snd/sndmixer.h"
#include "snd/cmn/sndarammem.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/satospkr.h"

#include <string.h>
#include <dolphin/ai.h>

enum {
    SND_SAMPLEREP_DSP_ADPCM = 0x12
};

enum {
    SNDDRV_HALF_BYTES = 0x600,      // One half of a packet stream's round buffer.
    SNDDRV_HALF_ADDRESS_BYTES = 0xC00,
    SNDDRV_CALLBACK_FRAMES = 160,
    SNDDRV_CALLBACK_BYTES = SNDDRV_CALLBACK_FRAMES * 4,
    SNDDRV_SILENCE_BYTES = 0x500,
    SNDDRV_STACK_BYTES = 0x8000
};

// Counts the sound frames.
int gSoundFrameCount = 0;

// The clock of the variable timer. It starts over at 30.
float gVariableTimerClock = 0.1f;

// Whether the sound memory is set up.
int gSoundMemoryReady = 0;

// Nothing reads the rest. The two tables of 6 by 6 look like maps from channels to speakers.
int gUnk80625C74 = 0;

// The effect bus input that the driver filled last, with the samples of a callback.
float *lbl_8069E1E0;

SNDDRVSTATE snddrv __attribute__((aligned(32)));

// Releases the hardware voices deferred from the prior audio frame.
void SNDDRV_freenextframe() {
    if (snddrv.pendingVoiceFrees) {
        for (int i = 0; i < 48; ++i) {
            if (snddrv.voices[i].freeNextFrame) {
                AXFreeVoice(snddrv.voices[i].axvoice);
                snddrv.voices[i].freeNextFrame = 0;
                --snddrv.pendingVoiceFrees;
                snddrv.voices[i].axvoice = 0;
                if (!snddrv.pendingVoiceFrees) {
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
    AXVPB *ax = (AXVPB *)voice;
    int voiceIndex = ax->userContext;
    CHANPUB *channel = &sndgs.chan[voiceIndex];
    int masterChannel = channel->masterchan;
    unsigned int master = masterChannel != -1 ? masterChannel : voiceIndex;
    channel = &sndgs.chan[master];
    for (int i = 0; i < channel->numchan; ++i) {
        int index = channel->voices[i];
        if (snddrv.voices[index].axvoice) {
            if (index == (int)ax->userContext) {
                SNDDRV_freeaxvoice(index, 1);
            } else {
                SNDDRV_freeaxvoice(index, 2);
            }
            snddrv.voices[channel->voices[i]].active = 0;
        }
    }
}

// Takes a hardware voice for each channel of the sample. If one is missing, the voices already taken
// are given back and the sample does not play.
int SNDDRV_allocateaxvoice(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    float volume = channel->finalvol * channel->drylevel;
    float fxLevel = channel->pFxVolume->fxLevel * 32767.0f;
    unsigned short auxGain = (int)(channel->finalvol * fxLevel);
    for (int i = 0; i < channel->numchan; ++i) {
        int priority;
        if (channel->priority == SNDDRV_PRIORITY_MAX) {
            priority = 31;
        } else {
            priority = channel->priority / 3;
        }
        if (priority <= 0) {
            priority = 1;
        } else if (priority > 31) {
            priority = 30;
        }
        AXVPB *ax = AXAcquireVoice(priority, SNDDRV_callbackdropvoice, channel->voices[i]);
        snddrv.voices[channel->voices[i]].axvoice = ax;
        if (ax) {
            int isLfe;
            snddrv.voices[channel->voices[i]].released = 0;
            if (i >= Snd::CHANNEL_LFE) {
                isLfe = 1;
                auxGain = 0;
            } else {
                isLfe = 0;
            }
            SNDI_aztospkrvol(channel->azimuth, snddrv.voices[channel->voices[i]].speakerGain);
            SNDDRV_DSPMixerInitChannel(snddrv.voices[channel->voices[i]].axvoice, 0, (int)(volume * 258.0f),
                                       auxGain, 0, snddrv.voices[channel->voices[i]].speakerGain,
                                       channel->azimuth, isLfe);
        } else {
            snddrv.voices[channel->voices[i]].released = 1;
            if (i > 0) {
                for (int j = i; j >= 0; --j) {
                    if (snddrv.voices[channel->voices[j]].axvoice) {
                        AXFreeVoice(snddrv.voices[channel->voices[j]].axvoice);
                        snddrv.voices[channel->voices[j]].released = 1;
                        snddrv.voices[channel->voices[j]].axvoice = 0;
                    }
                    if (sndgs.chan[channel->voices[j]].status) {
                        SNDVOICEI_free(channel->voices[j]);
                    }
                }
            }
            return 0;
        }
    }
    return 1;
}

// Releases SND's DSP voice ownership immediately, on reassignment, or on the next frame.
void SNDDRV_freeaxvoice(int voice, int freeMode) {
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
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
            ++snddrv.pendingVoiceFrees;
        }
    } else if (freeMode == 1) {
        if (dsp->freeNextFrame == 1) {
            dsp->freeNextFrame = 0;
            --snddrv.pendingVoiceFrees;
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
    while (slot < 64 && snddrv.transfers[slot].handle != -1) {
        ++slot;
    }
    snddrv.transfers[slot].handle = handle;
    OSRestoreInterrupts(interrupts);
    return slot;
}

// Releases the queue slot whose request finished.
void SNDDRV_dmcallback(unsigned long requestAddress) {
    ARQRequest *request = (ARQRequest *)requestAddress;
    snddrv.lastDmaHandle = request->owner;
    for (int slot = 0; slot < 64; ++slot) {
        if (snddrv.transfers[slot].handle == (int)request->owner) {
            snddrv.transfers[slot].handle = -1;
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
        transfer = SNDDRV_dmaslotenter(snddrv.nextDmaHandle);
        handle = snddrv.nextDmaHandle;
        snddrv.transfers[transfer].priority = priority;
        snddrv.transfers[transfer].source = source;
        snddrv.transfers[transfer].destination = destination;
        snddrv.transfers[transfer].size = (size + 31) & ~31UL;
        snddrv.transfers[transfer].tick = sndgs.audiotick;
    } else {
        transfer = slot;
        handle = snddrv.transfers[transfer].handle;
    }
    ARQPostRequest(&snddrv.transfers[transfer].request, handle, 0,
                   priority, (unsigned long)source, (unsigned long)destination,
                   (size + 31) & ~31UL, SNDDRV_dmcallback);
    OSRestoreInterrupts(interrupts);
    return snddrv.nextDmaHandle++;
}

// Reposts stale transfers using their saved parameters and queue slots.
void SNDDRV_restoredma(int handle) {
    int interrupts = OSDisableInterrupts();
    for (int slot = 0; slot < 64; ++slot) {
        if (snddrv.transfers[slot].handle == handle) {
            ARQRemoveRequest(&snddrv.transfers[slot].request);
            SNDDRV_dmapost(snddrv.transfers[slot].priority,
                           snddrv.transfers[slot].source,
                           snddrv.transfers[slot].destination,
                           snddrv.transfers[slot].size, slot);
        }
    }
    OSRestoreInterrupts(interrupts);
}

// Runs once for each block of sound the hardware mixes. It passes the hardware's left channel to the
// effects, adds the software mixer's last block to the output and wakes the driver's thread for the
// next one.
void SNDDRV_audiocallback(void *data, void *) {
    AX_AUX_DATA_DPL2 *output = (AX_AUX_DATA_DPL2 *)data;
    int interrupts = OSEnableInterrupts();
    if (snddrv.mixerActive) {
        for (int bus = 0; bus < gFxBusCount; ++bus) {
            if (sndmix.fx[bus]) {
                float *buffer = MIX_getwetbuffer(bus);
                long *left = output->l;
                lbl_8069E1E0 = buffer;
                for (int i = 0; i < SNDDRV_CALLBACK_FRAMES; ++i) {
                    buffer[i] = left[i];
                }
            }
        }
        if (sndgs.sso.set.outputchannels <= 3) {
            Snd::Util::MemCpy(output->r, snddrv.alignedOutputs[0], SNDDRV_CALLBACK_BYTES);
            Snd::Util::MemCpy(output->l, snddrv.alignedOutputs[1], SNDDRV_CALLBACK_BYTES);
        } else {
            Snd::Util::MemCpy(output->r, snddrv.alignedOutputs[0], SNDDRV_CALLBACK_BYTES);
            Snd::Util::MemCpy(output->ls, snddrv.alignedOutputs[2], SNDDRV_CALLBACK_BYTES);
            Snd::Util::MemCpy(output->l, snddrv.alignedOutputs[3], SNDDRV_CALLBACK_BYTES);
            Snd::Util::MemCpy(output->rs, snddrv.alignedOutputs[1], SNDDRV_CALLBACK_BYTES);
        }
    }
    OSWakeupThread(&snddrv.threadQueue);
    ++gSoundFrameCount;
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
    MIXinitfn(&options);

    SNDSYS_entercritical();
    for (int i = 0; i < options.channels; ++i) {
        snddrv.outputAllocations[i] = SNDMEMI_allocz(0x2A0);
        snddrv.alignedOutputs[i] =
            (void *)(((unsigned int)snddrv.outputAllocations[i] + 31) & ~31U);
    }
    SNDSYS_leavecritical();
    snddrv.mixerActive = 1;
}

// Releases the output buffers before tearing down the software mixer.
void SNDDRV_restoremixer() {
    snddrv.mixerActive = 0;
    SNDSYS_entercritical();
    for (int i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        SNDMEMI_free(snddrv.outputAllocations[i]);
    }
    SNDSYS_leavecritical();
    MIXrestorefn();
}

// Copies the next packets of a stream into the half buffer that has just finished playing and sends it
// to ARAM. When the stream has no packet ready, the rest of the half is filled with silence.
void SNDDRV_fillbufwithpackets(int slot, SNDDRVPKTCHAN *packet, CHANPUB *channel) {
    char *source[6];
    int i;
    int frames;
    int continuation;
    int remaining = SNDDRV_HALF_BYTES;
    do {
        if (!packet->samples[0]) {
            for (i = 0; i < channel->numchan; ++i) {
                packet->samples[i] = (char *)SNDPKTPLAYI_get(slot, i, &frames, &continuation);
            }
            packet->bytes = frames << 1;
            packet->offset = 0;
        }
        int bytes = remaining;
        int left;
        if (packet->samples[0]) {
            int available = packet->bytes - packet->offset;
            if (available <= 0) {
                packet->samples[0] = 0;
                continue;
            }
            if (remaining > available) {
                bytes = available;
            }
            left = remaining - bytes;
            packet->frames[packet->half] += bytes >> 1;
            for (i = 0; i < channel->numchan; ++i) {
                source[i] = packet->samples[i] + packet->offset;
            }
            packet->offset += bytes;
        } else {
            left = 0;
            for (i = 0; i < channel->numchan; ++i) {
                source[i] = (char *)snddrv.alignedSilence;
            }
        }
        for (i = 0; i < channel->numchan; ++i) {
            char *end = (char *)packet->alignedBuffers[i] + SNDDRV_HALF_BYTES;
            Snd::Util::MemCpy(end - remaining, source[i], bytes);
        }
        remaining = left;
    } while (remaining > 0);
    for (i = 0; i < channel->numchan; ++i) {
        DCFlushRange(packet->alignedBuffers[i], SNDDRV_HALF_BYTES);
        SNDDRV_dmapost(1, packet->alignedBuffers[i],
                       (void *)(packet->aramBuffers[i] + packet->half * SNDDRV_HALF_BYTES), SNDDRV_HALF_BYTES, -1);
    }
}

// The sound driver's thread. Each time the hardware asks for a block it mixes the software voices, and
// at every second block it also runs the sound system's timers.
void *SNDDRV_thread(void *) {
    for (;;) {
        Snd::gMutexLockFn();
        if (sndgs.profileenter) {
            sndgs.profileenter();
        }
        if (snddrv.mixerActive) {
            MIXaudioslicefn(snddrv.alignedOutputs, SNDDRV_CALLBACK_FRAMES);
            SNDPKTPLAYI_flushcallbackdata();
        }
        if (gSoundFrameCount & 1) {
            SNDSYSI_100hzserver();
            gVariableTimerClock += snddrv.ticksPerUpdate;
            lbl_8069CAD4 = SNDI_ftoiround(gVariableTimerClock);
            if (gVariableTimerClock > 30.0f) {
                gVariableTimerClock -= 30.0f;
            }
            SNDSYSI_variabletimerservice();
        }
        if (sndgs.profileleave) {
            sndgs.profileleave();
        }
        Snd::gMutexUnlockFn();
        OSSleepThread(&snddrv.threadQueue);
    }
}

// Publishes the software and DSP playback modes and the GameCube ARAM pool.
int SNDPLATFORM_outputcaps() {
    sndgs.sso.cap.voicesdspmax = 48;
    sndgs.sso.cap.voicesmaincpumax = 32;
    sndgs.sso.cap.outputratemax = 32000;
    sndgs.sso.cap.outputchannelsmin = 1;
    sndgs.sso.cap.outputratemin = 32000;
    sndgs.sso.cap.outputchannelsmax = 4;
    sndgs.sso.set.outputspdifmode = 1;
    sndgs.sso.cap.numrendermodes = 2;
    sndgs.sso.cap.rendermode[0] = 0x220;
    sndgs.sso.cap.rendermode[1] = 0x24;
    sndgs.sso.set.rendermode[0] = 0x220;
    sndgs.sso.set.numrendermodes = 2;
    sndgs.sso.set.voicesmaincpu = 8;
    sndgs.sso.set.rendermode[1] = 0x24;
    sndgs.sso.set.voicesdsp = 48;
    sndgs.sso.set.maxstreams = 8;
    sndgs.sso.set.outputrate = 32000;
    sndgs.sso.set.outputchannels = 2;
    sndgs.sso.set.initaram = 1;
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

// Starts the sound hardware and the driver's thread. A full start also sets up the sound memory and
// puts a block of silence in it for voices that have nothing to play.
int SNDPLATFORM_init(StartMode mode) {
    SNDDRV_DSPMixerInit(sndgs.sso.set.outputchannels);
    Snd::gVariableTimerPeriod = sndgs.sso.set.updateperiod;
    if (Snd::gVariableTimerPeriod == -1.0f) {
        Snd::gVariableTimerPeriod = 20.0f;
    }
    Snd::gVariableTimerPeriod = SNDI_clipf(Snd::gVariableTimerPeriod, 10.0f, 100.0f);
    snddrv.ticksPerUpdate = 10.0f / Snd::gVariableTimerPeriod;
    if (sndgs.sso.set.initaram && !gSoundMemoryReady) {
        ARInit(0, 0);
        ARQInit();
        gSoundMemoryReady = 1;
    }
    int i;
    for (i = 0; i < 64; ++i) {
        snddrv.transfers[i].handle = -1;
    }
    if (mode == STARTMODE_FULL) {
        if (!sndgs.sso.vec.aramalloc || !sndgs.sso.vec.aramfree) {
            int streams;
            if (sndgs.sso.set.maxstreams > sndgs.sso.set.voicesdsp) {
                streams = sndgs.sso.set.voicesdsp;
            } else {
                streams = sndgs.sso.set.maxstreams;
            }
            streams += 2;
            SNDARAM_init(sndgs.sso.set.maxbanks + streams);
            SNDARAM_setpool(sndgs.sso.set.arampooladdr, sndgs.sso.set.arampoolsize);
        }
        snddrv.silence = SNDPLATFORM_memalloc(0, SNDDRV_SILENCE_BYTES);
        snddrv.silence16 = snddrv.silence >> 1;
        snddrv.silenceNibble = snddrv.silence << 1;
        snddrv.alignedSilence = (void *)OSRoundUp32B(snddrv.silenceBuffer);
        SNDDRV_dmapost(1, snddrv.alignedSilence, (void *)snddrv.silence, SNDDRV_SILENCE_BYTES, -1);
        SNDDRV_dmapost(1, snddrv.alignedSilence, (void *)ARGetBaseAddress(), 256, -1);
    }
    AIInit(0);
    AXInit();
    AXSetCompressor(0);
    if (sndgs.sso.set.outputchannels > 2) {
        AXSetMode(2);
        sndgs.sso.set.outputchannels = 4;
    } else {
        AXSetMode(0);
    }
    for (i = 0; i < 48; ++i) {
        SNDDRVAXVOICE *dsp = &snddrv.voices[i];
        dsp->startAddress = ~0U;
        dsp->axvoice = 0;
        dsp->active = 0;
        dsp->freeNextFrame = 0;
        dsp->released = 1;
        dsp->packetSlot = -1;
    }
    for (i = 0; i < sndgs.sso.set.numrendermodes; ++i) {
        if (sndgs.sso.set.rendermode[i] & SND_PLAYLOC_MAINCPU && !snddrv.mixerActive) {
            SNDDRV_initmixer();
            break;
        }
    }
    snddrv.pendingVoiceFrees = 0;
    OSCreateThread(&snddrv.thread, SNDDRV_thread, 0, snddrv.threadStack + SNDDRV_STACK_BYTES,
                   SNDDRV_STACK_BYTES, 1, OS_THREAD_ATTR_DETACH);
    OSInitThreadQueue(&snddrv.threadQueue);
    OSResumeThread(&snddrv.thread);
    AXRegisterAuxACallback(SNDDRV_audiocallback, 0);
    sndgs.installed = 1;
    return 0;
}

// Stops the mixer, the driver's thread and the sound hardware. The thread may hold the sound lock, so
// every open level of it is released first.
int SNDPLATFORM_restore(StartMode) {
    AXRegisterAuxACallback(0, 0);
    if (snddrv.mixerActive) {
        SNDDRV_restoremixer();
    }
    SNDARAM_restore();
    while (sndgs.incritical) {
        SNDSYS_leavecritical();
    }
    OSCancelThread(&snddrv.thread);
    AXQuit();
    return 0;
}

// The driver's part of the 100 Hz service. It starts the streams that have waited long enough,
// refills their half buffers, releases the voices that have stopped and sends the new levels to the
// hardware.
void iSNDserve() {
    int i;
    int slot;
    CHANPUB *channel;
    SNDDRVAXVOICE *dsp;
    for (slot = 0; slot < sndgs.sso.set.maxstreams; ++slot) {
        SNDDRVPKTCHAN *packet = snddrv.packets[slot];
        if (packet && packet->voice >= 0) {
            channel = &sndgs.chan[packet->voice];
            dsp = &snddrv.voices[packet->voice];
            if (packet->startDelay >= 0) {
                if (--packet->startDelay < 0) {
                    AXPBADPCM adpcm;
                    AXPBADPCMLOOP loop;
                    AXPBADDR address;
                    address.format = 10;
                    adpcm.gain = 0x800;
                    address.loopFlag = 1;
                    memset(&loop, 0, sizeof(loop));
                    SNDPLATFORM_setpitch(packet->voice);
                    for (i = 0; i < channel->numchan; ++i) {
                        Snd::Hal::SetPan(channel->voices[i]);
                        Snd::Hal::SetVol(channel->voices[i]);
                        unsigned int start = packet->aramBuffers[i] >> 1;
                        unsigned int end = (packet->aramBuffers[i] + SNDDRV_HALF_ADDRESS_BYTES - 2) >> 1;
                        AXSetVoiceAdpcm(snddrv.voices[channel->voices[i]].axvoice, &adpcm);
                        AXSetVoiceAdpcmLoop(snddrv.voices[channel->voices[i]].axvoice, &loop);
                        address.currentAddressHi = start >> 16;
                        address.currentAddressLo = start;
                        address.endAddressHi = end >> 16;
                        address.endAddressLo = end;
                        address.loopAddressHi = start >> 16;
                        address.loopAddressLo = start;
                        AXSetVoiceAddr(snddrv.voices[channel->voices[i]].axvoice, &address);
                        AXSetVoiceState(snddrv.voices[channel->voices[i]].axvoice, 1);
                        snddrv.voices[channel->voices[i]].active = 1;
                    }
                }
            }
            if (dsp->axvoice) {
                int half = (dsp->axvoice->pb.addr.currentAddressHi << 16) + dsp->axvoice->pb.addr.currentAddressLo;
                half = half > packet->middle;
                if (half != packet->half) {
                    if (packet->frames[packet->half]) {
                        for (i = 0; i < channel->numchan; ++i) {
                            SNDPKTPLAYI_freeframes(slot, i, packet->frames[packet->half]);
                        }
                        packet->frames[packet->half] = 0;
                    }
                    SNDDRV_fillbufwithpackets(slot, packet, channel);
                    packet->half = half;
                }
            }
        }
    }
    SNDPKTPLAYI_flushcallbackdata();
    for (slot = 0; slot < sndgs.sso.set.voicesdsp; ++slot) {
        dsp = &snddrv.voices[slot];
        channel = &sndgs.chan[slot];
        // The second test of active is EA's: it is only ever 0 or 1.
        if (dsp->axvoice && dsp->active && !dsp->axvoice->pb.state && (int)dsp->startAddress >= 0 &&
            dsp->active == 1) {
            for (i = 0; i < sndgs.chan[slot].numchan; ++i) {
                if (snddrv.voices[channel->voices[i]].active) {
                    SNDDRV_freeaxvoice(channel->voices[i], 0);
                    snddrv.voices[channel->voices[i]].active = 0;
                }
            }
        }
    }
    SNDDRV_freenextframe();
    SNDDRV_DSPMixerUpdate();
}

// Supplies the voice range for the playback location requested by the allocator.
void SNDPLATFORM_getvoicerange(int playloc, int *minimum, int *maximum) {
    if (playloc & SND_PLAYLOC_DSP) {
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

// Starts a sample from a bank on the hardware voices or in the software mixer. The hardware counts
// ADPCM samples in half bytes, 16 of them for 14 frames, and the first two of each 16 are the header.
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER *header, void *data, int voice, int timemult, int lowpass,
                           int highpass) {
    int i;
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    unsigned int stride = 0;
    unsigned int base = 0;
    channel->samplerate = header->samplerate;
    channel->frames = header->totalframes;
    channel->numchan = header->numchan;
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        AXPBADDR address;
        AXPBADPCM adpcm;
        AXPBADPCMLOOP loop;
        unsigned int loopStart;
        unsigned int length;
        memset(&loop, 0, sizeof(loop));
        if (header->sustainend >= 0) {
            address.loopFlag = 1;
            length = header->sustainend;
            loopStart = header->sustainstart;
        } else {
            address.loopFlag = 0;
            if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
                loopStart = snddrv.silenceNibble;
            } else {
                loopStart = snddrv.silence16;
            }
            length = header->totalframes - 1;
        }
        // The conversion to half bytes is also applied to the address of the silence, which is one already.
        if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
            unsigned int samples = (unsigned int)(header->totalframes + 13) / 14 * 14;
            stride = samples * 8 / 7;
            address.format = 0;
            adpcm.gain = 0;
            adpcm.yn1 = 0;
            adpcm.yn2 = 0;
            base = *header->paudioramaddr << 1;
            loopStart = loopStart * 8 / 7;
            length = length * 8 / 7;
        } else if (channel->samplerep == SND_SR_SIGN16BIG_BLK) {
            address.format = 10;
            adpcm.gain = 0x800;
            stride = header->totalframes;
            base = (unsigned int)*header->paudioramaddr >> 1;
        }
        dsp->startAddress = base;
        if (!SNDDRV_allocateaxvoice(voice)) {
            return SNDERR_ALLOCATE;
        }
        for (i = 0; i < channel->numchan; ++i) {
            Snd::Hal::SetPan(channel->voices[i]);
            Snd::Hal::SetVol(channel->voices[i]);
        }
        SNDPLATFORM_setpitch(voice);
        SNDPLATFORM_setfxlevel(channel->voices[0], 0);
        for (i = 0; i < header->numchan; ++i) {
            if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
                Snd::Util::MemCpy(&adpcm, header->pcodebookdata[i], sizeof(adpcm.a));
                adpcm.pred_scale = ((unsigned char *)header->pcodebookdata[i])[sizeof(adpcm.a)];
                if (header->sustainend > 0) {
                    unsigned short *state = (unsigned short *)header->ploopstatedata[i];
                    loop.loop_pred_scale = ((unsigned char *)state)[4];
                    loop.loop_yn1 = state[0];
                    loop.loop_yn2 = state[1];
                }
            }
            unsigned int start = base + stride * i;
            unsigned int loopAddress;
            if (header->sustainend > 0) {
                loopAddress = start + loopStart;
            } else {
                loopAddress = loopStart;
            }
            unsigned int end = start + length;
            end -= 2;
            if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
                start += 2;
                if ((loopAddress & 15) == 0) {
                    loopAddress += 2;
                } else if ((loopAddress & 15) == 1) {
                    loopAddress += 1;
                }
                if ((end & 15) == 0) {
                    end += 2;
                } else if ((end & 15) == 1) {
                    end += 1;
                }
            }
            AXSetVoiceSrcType(snddrv.voices[channel->voices[i]].axvoice, AX_SRC_TYPE_LINEAR);
            AXSetVoiceAdpcm(snddrv.voices[channel->voices[i]].axvoice, &adpcm);
            AXSetVoiceAdpcmLoop(snddrv.voices[channel->voices[i]].axvoice, &loop);
            address.endAddressHi = end >> 16;
            address.endAddressLo = end;
            address.currentAddressHi = start >> 16;
            address.currentAddressLo = start;
            address.loopAddressHi = loopAddress >> 16;
            address.loopAddressLo = loopAddress;
            AXSetVoiceAddr(snddrv.voices[channel->voices[i]].axvoice, &address);
            AXSetVoiceState(snddrv.voices[channel->voices[i]].axvoice, 1);
            snddrv.voices[channel->voices[i]].active = 1;
        }
    } else {
        for (i = 0; i < channel->numchan; ++i) {
            MIX_playinit(channel->voices[i] - sndgs.sso.set.voicesdsp, header->samplerep, 1,
                         (char *)data + header->sampleoffset[i],
                         (char *)data + header->sampleoffset[0] + header->loopoffset[i],
                         header->ptimestretchdata[i], channel->numchan, channel->frames, header->sustainstart,
                         header->sustainend, 0, 0, header->platformver, i);
            Snd::Hal::SetPan(channel->voices[i]);
        }
        SNDPLATFORM_setpitch(channel->voices[0]);
        for (i = 0; i < gFxBusCount; ++i) {
            SNDPLATFORM_setfxlevel(channel->voices[0], i);
        }
        SNDPLATFORM_timemult(channel->voices[0], timemult);
        SNDPLATFORM_lowpass(channel->voices[0], lowpass);
        SNDPLATFORM_highpass(channel->voices[0], highpass);
        for (i = 0; i < channel->numchan; ++i) {
            MIX_play(channel->voices[i] - sndgs.sso.set.voicesdsp);
        }
    }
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
    snddrv.packets[slot] = packet;
    return 0;
}

// Starts a stream's voice. The software mixer takes the packets from the queue by itself. On the
// hardware the round buffers start silent, and the voices start at the third update.
int SNDPLATFORM_packetplay(int slot, int voice, int timemult, int lowpass, int highpass, SNDSAMPLEFORMAT *format,
                           SNDSAMPLEATTR *attributes) {
    int i;
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    channel->samplerate = format->samplerate;
    channel->frames = 0;
    dsp->packetSlot = slot;
    channel->numchan = format->channels;
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (i = 0; i < channel->numchan; ++i) {
            MIXplayinitfn(channel->voices[i] - sndgs.sso.set.voicesdsp, channel->samplerep, 0, 0, 0,
                         attributes->ptsdata[i], channel->numchan, 0, -1, -1, 0, 0, attributes->platformver, i);
        }
        SNDPLATFORM_setpitch(channel->voices[0]);
        for (i = 0; i < channel->numchan; ++i) {
            Snd::Hal::SetPan(channel->voices[i]);
            Snd::Hal::SetVol(channel->voices[i]);
        }
        SNDPLATFORM_timemult(channel->voices[0], timemult);
        SNDPLATFORM_lowpass(channel->voices[0], lowpass);
        SNDPLATFORM_highpass(channel->voices[0], highpass);
        for (i = 0; i < channel->numchan; ++i) {
            MIXplayfn(channel->voices[i] - sndgs.sso.set.voicesdsp);
        }
    } else {
        SNDDRVPKTCHAN *packet = snddrv.packets[slot];
        for (i = 0; i < 6; ++i) {
            packet->frames[i] = 0;
        }
        packet->samples[0] = 0;
        packet->startDelay = 2;
        packet->half = 1;
        packet->voice = voice;
        packet->numchan = format->channels;
        SNDDRV_allocateaxvoice(voice);
        for (i = 0; i < format->channels; ++i) {
            unsigned int start = packet->aramBuffers[i] >> 1;
            unsigned int end = (packet->aramBuffers[i] + SNDDRV_HALF_ADDRESS_BYTES - 2) >> 1;
            if (i == 0) {
                packet->middle = (start + end) >> 1;
            }
            memset(packet->alignedBuffers[i], 0, SNDDRV_HALF_BYTES);
            DCFlushRange(packet->alignedBuffers[i], SNDDRV_HALF_BYTES);
            SNDDRV_dmapost(1, packet->alignedBuffers[i], (void *)packet->aramBuffers[i], SNDDRV_HALF_BYTES, -1);
            AXSetVoiceSrcType(snddrv.voices[channel->voices[i]].axvoice, AX_SRC_TYPE_LINEAR);
            snddrv.voices[channel->voices[i]].active = 1;
        }
    }
    return 0;
}

// Releases the packet's shared ARAM allocation and clears its channel addresses.
int SNDPLATFORM_packetplaydestroy(int slot) {
    SNDDRVPKTCHAN *packet = snddrv.packets[slot];
    SNDPLATFORM_memfree(0, packet->aramBuffers[0]);
    for (int i = 0; i < 6; ++i) {
        packet->aramBuffers[i] = 0;
    }
    snddrv.packets[slot] = 0;
    return 0;
}

// Returns the platform latency correction consumed by the public SND latency query.
int SNDPLATFORM_outputlatency() {
    return -15;
}

// Sends a voice's direct volume to the hardware, or its gain for each speaker to the software mixer.
void Snd::Hal::SetVol(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    float volume;
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        volume = channel->finalvol * channel->drylevel;
        SNDDRV_DSPMixerSetVol(snddrv.voices[voice].axvoice, (int)(volume * 258.0f));
    } else {
        volume = channel->finalvol * channel->drylevel * (1.0f / 127.0f);
        int channels;
        if (sndgs.sso.set.outputchannels == 1) {
            channels = 2;
        } else {
            channels = sndgs.sso.set.outputchannels;
        }
        for (int i = 0; i < channels; ++i) {
            SNDMIX_setdrygain(voice - sndgs.sso.set.voicesdsp, i, volume * dsp->speakerGain[i]);
        }
    }
}

// Refreshes the direct mix when an active voice's dry level changes.
void Snd::Hal::SetDry(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP || channel->rendermode & SND_PLAYLOC_MAINCPU) {
        SetVol(voice);
    }
}

// Works out how loud each speaker plays the voice from its direction, and passes that on.
void Snd::Hal::SetPan(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    if (channel->isLfe) {
        for (int i = 0; i < lbl_8069CBBC; ++i) {
            dsp->speakerGain[i] = 0.0f;
        }
    } else if (Snd::gFoldDownTarget == Snd::FOLDDOWNTARGET_MONO) {
        dsp->speakerGain[0] = 0.7071068f;
        dsp->speakerGain[1] = 0.7071068f;
        dsp->speakerGain[2] = 0.0f;
        dsp->speakerGain[3] = 0.0f;
        dsp->speakerGain[4] = 0.0f;
        dsp->speakerGain[5] = 0.0f;
    } else {
        SNDI_aztospkrvol(channel->azimuth, dsp->speakerGain);
    }
    if (channel->rendermode & SND_PLAYLOC_MAINCPU && sndgs.sso.set.outputchannels > 2 && !channel->isLfe) {
        int angle = channel->azimuth >> 8;
        dsp->speakerGain[0] = (unsigned int)SNDDRV_dolbypl2balances[angle][1] * (1.0f / 32767.0f);
        dsp->speakerGain[1] = (unsigned int)SNDDRV_dolbypl2balances[angle][3] * (1.0f / 32767.0f);
        dsp->speakerGain[2] = (unsigned int)SNDDRV_dolbypl2balances[angle][2] * (1.0f / 32767.0f);
        dsp->speakerGain[3] = (unsigned int)SNDDRV_dolbypl2balances[angle][0] * (1.0f / 32767.0f);
        dsp->speakerGain[5] = 0.0f;
    }
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        SNDDRV_DSPMixerSetPan(dsp->axvoice, dsp->speakerGain, channel->azimuth, channel->isLfe);
    } else {
        SetVol(voice);
    }
}

// Sets how fast a voice reads its sample, as the sample rate over the output rate times the pitch.
int SNDPLATFORM_setpitch(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    unsigned int pitch;
    int i;
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        pitch = (channel->samplerate << 12) / sndgs.sso.set.outputrate;
        pitch = (pitch * channel->finalpitch) >> 12;
        float ratio = pitch * (1.0f / 4096.0f);
        for (i = 0; i < channel->numchan; ++i) {
            if (!snddrv.voices[channel->voices[i]].axvoice) {
                return SNDERR_INV_PARAM;
            }
            AXSetVoiceSrcRatio(snddrv.voices[channel->voices[i]].axvoice, ratio);
        }
    } else {
        pitch = (channel->samplerate << 15) / sndgs.sso.set.outputrate;
        pitch = (pitch * channel->finalpitch) >> 11;
        for (i = 0; i < channel->numchan; ++i) {
            MIXsetpitchfn(channel->voices[i] - sndgs.sso.set.voicesdsp, pitch);
        }
    }
    return 0;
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
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        AXVPB *ax = dsp->axvoice;
        if (!ax) {
            return SNDERR_INV_PARAM;
        }
        unsigned int address = ((unsigned int)ax->pb.addr.currentAddressHi << 16) + ax->pb.addr.currentAddressLo;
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
    SNDDRVAXVOICE *dsp = &snddrv.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        if (dsp->packetSlot >= 0) {
            snddrv.packets[dsp->packetSlot]->voice = -1;
            dsp->packetSlot = -1;
        }
        for (int i = 0; i < channel->numchan; ++i) {
            _AXVPB *ax = snddrv.voices[channel->voices[i]].axvoice;
            if (!ax) {
                return SNDERR_INV_PARAM;
            }
            AXSetVoiceState(ax, 0);
            if (snddrv.voices[channel->voices[i]].active) {
                SNDDRV_freeaxvoice(channel->voices[i], 0);
                snddrv.voices[channel->voices[i]].active = 0;
            }
        }
    } else {
        for (int i = 0; i < channel->numchan; ++i) {
            MIXstopfn(channel->voices[i] - sndgs.sso.set.voicesdsp);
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
        if (snddrv.transfers[i].handle != -1 && snddrv.transfers[i].handle == handle) {
            if (sndgs.audiotick - snddrv.transfers[i].tick > 200) {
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
    OSInitMutex(&snddrv.mutex);
}

// Leaves the driver-owned GameCube mutex storage in place during sound shutdown.
void SNDI_mutexfree() {}

// Acquires the shared sound-state lock.
void SNDI_mutexlock() {
    OSLockMutex(&snddrv.mutex);
}

// Releases the shared sound-state lock.
void SNDI_mutexunlock() {
    OSUnlockMutex(&snddrv.mutex);
}

// Sets the number of output channels for the supported GameCube sound modes.
Snd::Result SNDPLATFORM_ModeSetUp(SNDSYSOPTS *options, Snd::OutputMode mode) {
    switch (mode) {
    case Snd::OUTPUTMODE_MONO:
        options->set.outputchannels = 1;
        break;
    case Snd::OUTPUTMODE_STEREO:
        options->set.outputchannels = 2;
        break;
    case Snd::OUTPUTMODE_PROLOGIC2:
        options->set.outputchannels = 4;
        break;
    }
    return Snd::RESULT_OK;
}
