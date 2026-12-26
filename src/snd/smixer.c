// The mixer: adds up the voices that the main processor plays, one slice of sound at a time.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// How many frames the mixer works on: the start of a block, in which a voice's gains move to new values, and a whole
// block.
enum {
    MIX_RAMP_FRAMES = 16,
    MIX_BLOCK_FRAMES = 160,
    MIX_MAX_FRAMES = 320 // Only stored in the mixer's state; nothing reads it.
};

// In progress. Gets each slice of mixed sound when the library has a log callback.
struct MIXSLICELOG {
    void (*callback)(void **outputs, int frames);
    char pad04[4]; // State after the callback.
};

// The memory for the voices, each with an old and a new gain for every effects bus.
static inline int MIXI_voicebytes(int voices, int buses) {
    return voices * sizeof(SNDMIXVOICE) + buses * sizeof(float) * voices + buses * sizeof(float) * voices;
}

MIXUNPACKREGISTRY sndmix;

MIXSLICELOG lbl_806AA4C0;

// Fades the previous sample out across the first sixteen samples of the next mix block.
void MIXI_interpolateto0(float *previous, float *output) {
    output[0] += *previous * (16.0f / 17.0f);
    output[1] += *previous * (15.0f / 17.0f);
    output[2] += *previous * (14.0f / 17.0f);
    output[3] += *previous * (13.0f / 17.0f);
    output[4] += *previous * (12.0f / 17.0f);
    output[5] += *previous * (11.0f / 17.0f);
    output[6] += *previous * (10.0f / 17.0f);
    output[7] += *previous * (9.0f / 17.0f);
    output[8] += *previous * (8.0f / 17.0f);
    output[9] += *previous * (7.0f / 17.0f);
    output[10] += *previous * (6.0f / 17.0f);
    output[11] += *previous * (5.0f / 17.0f);
    output[12] += *previous * (4.0f / 17.0f);
    output[13] += *previous * (3.0f / 17.0f);
    output[14] += *previous * (2.0f / 17.0f);
    output[15] += *previous * (1.0f / 17.0f);
    *previous = 0.0f;
}

// Applies a sixteen-sample gain transition when mixing a voice into the output.
void MIXI_interpolatemix(float from, float to, float *input, float *output) {
    float gainPerSample = (to - from) / 17.0f;
    output[0] += input[0] * (from + gainPerSample * 1.0f);
    output[1] += input[1] * (from + gainPerSample * 2.0f);
    output[2] += input[2] * (from + gainPerSample * 3.0f);
    output[3] += input[3] * (from + gainPerSample * 4.0f);
    output[4] += input[4] * (from + gainPerSample * 5.0f);
    output[5] += input[5] * (from + gainPerSample * 6.0f);
    output[6] += input[6] * (from + gainPerSample * 7.0f);
    output[7] += input[7] * (from + gainPerSample * 8.0f);
    output[8] += input[8] * (from + gainPerSample * 9.0f);
    output[9] += input[9] * (from + gainPerSample * 10.0f);
    output[10] += input[10] * (from + gainPerSample * 11.0f);
    output[11] += input[11] * (from + gainPerSample * 12.0f);
    output[12] += input[12] * (from + gainPerSample * 13.0f);
    output[13] += input[13] * (from + gainPerSample * 14.0f);
    output[14] += input[14] * (from + gainPerSample * 15.0f);
    output[15] += input[15] * (from + gainPerSample * 16.0f);
}

// The GameCube main CPU mixer has no master low-pass adjustment.
extern "C" void SNDMIX_setmasterlowpass(float) {
}

// Mixes a voice's first sixteen frames while its gains move to their new values. Returns the frames mixed,
// or zero when the voice had no sound left.
int SNDMIXI_volramp(SNDMIXVOICE *voice) {
    int i;
    if (voice->filter->filter(voice->filter, MIX_RAMP_FRAMES, sndmix.work[0], sndmix.work[1], 0) <= 0) {
        for (i = 0; i < gFxBusCount; ++i) {
            voice->previousWetGain[i] = voice->wetGain[i];
        }
        for (i = 0; i < sndmix.options.channels; ++i) {
            voice->previousDryGain[i] = voice->dryGain[i];
        }
        return 0;
    }
    voice->lastSample = sndmix.work[1][MIX_RAMP_FRAMES - 1];
    for (i = 0; i < gFxBusCount; ++i) {
        if (sndmix.fx[i]) {
            if (voice->previousWetGain[i] != voice->wetGain[i]) {
                MIXI_interpolatemix(voice->previousWetGain[i], voice->wetGain[i], sndmix.work[1],
                                    lbl_806AA2C4.inputs[i]);
                voice->previousWetGain[i] = voice->wetGain[i];
            } else if (voice->wetGain[i] != 0.0f) {
                sndmix.mixSamples(MIX_RAMP_FRAMES, sndmix.work[1], lbl_806AA2C4.inputs[i],
                                        voice->wetGain[i]);
            }
        }
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        if (voice->previousDryGain[i] != voice->dryGain[i]) {
            MIXI_interpolatemix(voice->previousDryGain[i], voice->dryGain[i], sndmix.work[1],
                                sndmix.mix[i]);
            voice->previousDryGain[i] = voice->dryGain[i];
        } else if (voice->dryGain[i] != 0.0f) {
            sndmix.mixSamples(MIX_RAMP_FRAMES, sndmix.work[1], sndmix.mix[i],
                                    voice->dryGain[i]);
        }
    }
    return MIX_RAMP_FRAMES;
}

// Supplies zeroed work memory to the mixer callbacks.
void *SNDI_New(unsigned int bytes) {
    return SNDMEMI_allocz(bytes);
}

// Releases work memory allocated through the mixer callback.
void SNDI_Delete(void *memory) {
    SNDMEMI_free(memory);
}

// Sets up the software mixer: its work buffers, one mix buffer for each speaker, the voices and the
// converters that turn each speaker's mix into the hardware's samples.
extern "C" void MIX_create(MIXCREATEOPTS *options) {
    int i;
    Snd::CODASetNew(SNDI_New);
    Snd::CODASetDelete(SNDI_Delete);
    Snd::Coda::System::SetMemCpy(Snd::Util::MemCpy);
    sndmix.options = *options;
    SNDSYS_entercritical();
    MIX_createFxglobals();
    for (i = 0; i < gFxBusCount; ++i) {
        sndmix.fx[i] = 0;
    }
    // Each buffer starts on the first address from here that is a multiple of 64.
    for (i = 0; i < 2; ++i) {
        sndmix.workAllocations[i] = SNDMEMI_allocz(0xABC);
        sndmix.work[i] = (float *)sndmix.workAllocations[i] + 2;
        while ((unsigned int)sndmix.work[i] & 63) {
            ++sndmix.work[i];
        }
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        sndmix.mixAllocations[i] = SNDMEMI_allocz(MIX_BLOCK_FRAMES * sizeof(float) + 64);
        sndmix.mix[i] = (float *)sndmix.mixAllocations[i];
        while ((unsigned int)sndmix.mix[i] & 63) {
            ++sndmix.mix[i];
        }
    }
    if (sndmix.options.voices) {
        // The voices' gains for the effects buses follow the voices themselves.
        sndmix.voices =
            (SNDMIXVOICE *)SNDMEMI_allocz(MIXI_voicebytes(sndmix.options.voices, gFxBusCount));
        memset(sndmix.voices, 0, MIXI_voicebytes(sndmix.options.voices, gFxBusCount));
        float *gains = (float *)(sndmix.voices + sndmix.options.voices);
        for (i = 0; i < sndmix.options.voices; ++i) {
            sndmix.voices[i].previousWetGain = gains;
            gains += gFxBusCount;
            sndmix.voices[i].wetGain = gains;
            gains += gFxBusCount;
        }
    }
    SNDSYS_leavecritical();
    MIXI_initunpack16();
    MIXI_initunpackxa();
    MIXI_initunpackmt();
    MIXI_initroutines();
    for (i = 0; i < sndmix.options.channels; ++i) {
        sndmix.outputFilter[i] = 0;
        SFILTER_ft24_32init(&sndmix.converter[i]);
        sndmix.converter[i].link.priority = 0;
        sndmix.converter[i].link.channel = 0;
        SFILTER_add(&sndmix.outputFilter[i], &sndmix.converter[i].link);
        memset(sndmix.mix[i], 0, MIX_BLOCK_FRAMES * sizeof(float));
    }
}

// Releases everything the software mixer allocated.
extern "C" void MIX_destroy() {
    int i;
    SNDSYS_entercritical();
    MIX_destroyFxglobals();
    if (sndmix.voices) {
        SNDMEMI_free(sndmix.voices);
        sndmix.voices = 0;
    }
    for (i = 0; i < 2; ++i) {
        if (sndmix.workAllocations[i]) {
            SNDMEMI_free(sndmix.workAllocations[i]);
            sndmix.workAllocations[i] = 0;
        }
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        if (sndmix.mixAllocations[i]) {
            SNDMEMI_free(sndmix.mixAllocations[i]);
            sndmix.mixAllocations[i] = 0;
        }
    }
    SNDMIX_setmasterlowpass(2.0f);
    SNDSYS_leavecritical();
}

// Picks the routines that the mixer uses to add up samples and to read 16 bit ones.
void MIXI_initroutines() {
    sndmix.mixSamples = mixc;
    sndmix.decode16 = decode16x87;
    sndmix.maxFrames = MIX_MAX_FRAMES;
}

// Prepares a voice for a new sample: picks the unpacker for its format and for the way it plays (once,
// in a loop or from a stream's packets), and adds a time stretch when the sample has the data for it.
extern "C" void MIX_playinit(int index, int samplerep, int source, void *samples, void *loopSamples,
                             void *stretchData, int channels, int frames, int loopStart, int loopEnd, int, int,
                             int version, int channel) {
    SNDMIXVOICE *voice = &sndmix.voices[index];
    UNPACKINITPARAMS params;
    int format = -1;
    int play = MIX_UNPACK_ONCE;
    voice->filter = 0;
    voice->unpack = 0;
    voice->resample = 0;
    voice->lowpass = 0;
    voice->highpass = 0;
    voice->stretch = 0;
    params.unpack = 1;
    params.getFrame = 0;
    if (samplerep == SND_SR_SIGN16BIG_BLK) {
        format = MIX_FORMAT_PCM16;
    } else if (samplerep == SND_SR_EAXA_BLK) {
        format = MIX_FORMAT_EAXA;
    } else if (samplerep == SND_SR_MT10_BLK) {
        format = MIX_FORMAT_MT10;
    } else if (samplerep == SND_SR_MT5_BLK) {
        format = MIX_FORMAT_MT5;
    } else if (samplerep == SND_SR_LAYER3) {
        format = MIX_FORMAT_LAYER3;
    } else if (samplerep == SND_SR_EALAYER3) {
        format = MIX_FORMAT_EALAYER3;
    }
    if (source == 1) {
        if (loopEnd > 0) {
            play = MIX_UNPACK_LOOP;
        }
    } else if (source == 0) {
        play = MIX_UNPACK_PACKETS;
    }
    if (sndmix.unpackInit[format][play]) {
        voice->unpack = (SNDFILTERLINK *)SNDMEMI_allocz(sndmix.unpackStateSize[format][play]);
        params.samples = samples;
        params.loopSamples = loopSamples;
        params.channels = channels;
        params.format = version;
        params.frames = frames;
        params.loopStart = loopStart;
        params.loopEnd = loopEnd;
        params.cpuTypes = sndgs.cputypes;
        params.voice = index;
        voice->unpack->restore = 0;
        voice->unpack->priority = 240;
        voice->unpack->channel = channel;
        sndmix.unpackInit[format][play](voice->unpack, &params);
        voice->getFrame = params.getFrame;
        SFILTER_add(&voice->filter, voice->unpack);
    }
    if (stretchData) {
        if (source != 0) {
            index = -1;
        }
        voice->stretch = (TIMESTRETCHSTATE *)SNDMEMI_allocz(sizeof(TIMESTRETCHSTATE));
        voice->stretch->link.restore = 0;
        voice->stretch->link.priority = 200;
        voice->stretch->link.channel = channel;
        SFILTER_timestretchinit(voice->stretch, (unsigned char *)stretchData, index);
        SFILTER_add(&voice->filter, &voice->stretch->link);
    }
    voice->state = MIX_VOICE_READY;
}

// Starts the voice with its current gains so the first block needs no transition.
extern "C" void MIX_play(int index) {
    SNDMIXVOICE *voice = &sndmix.voices[index];
    voice->gainChanged = 0;
    voice->lastSample = 0.0f;
    int i;
    for (i = 0; i < gFxBusCount; ++i) {
        voice->previousWetGain[i] = voice->wetGain[i];
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        voice->previousDryGain[i] = voice->dryGain[i];
    }
    voice->state = MIX_VOICE_PLAYING;
}

// Stops the software voice before notifying the driver that the voice can be reused.
void MIXI_stop(int voice) {
    MIX_stop(voice);
    sndmix.options.freeVoice(voice);
}

// Carries the last audible sample into the output tails before releasing a voice.
extern "C" void MIX_stop(int index) {
    SNDMIXVOICE *voice = &sndmix.voices[index];
    int i;
    for (i = 0; i < gFxBusCount; ++i) {
        sndmix.wetHistory[i] += voice->previousWetGain[i] * voice->lastSample;
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        sndmix.dryHistory[i] += voice->previousDryGain[i] * voice->lastSample;
    }
    do {
        SNDFILTERLINK *link = voice->filter;
        if (link->restore) {
            link->restore(link);
        }
        SNDFILTERLINK *next = voice->filter->next;
        SNDMEMI_free(voice->filter);
        voice->filter = next;
    } while (voice->filter);
    voice->state = MIX_VOICE_FREE;
}

// Queues a new gain for one direct output channel.
extern "C" void SNDMIX_setdrygain(int voice, int channel, float gain) {
    sndmix.voices[voice].dryGain[channel] = gain;
    sndmix.voices[voice].gainChanged = 1;
}

// Queues a new send gain for one effects channel.
extern "C" void SNDMIX_setwetgain(int voice, int channel, float gain) {
    sndmix.voices[voice].wetGain[channel] = gain;
    sndmix.voices[voice].gainChanged = 1;
}

// Mixes one block of sound for every speaker. Each voice runs its chain of filters into the work buffer
// and is then added to the speakers and to the effects buses at its gains.
extern "C" void MIX_audioslice(void **outputs, int frames) {
    int i;
    int ramp;
    int produced;
    // What the voices stopped since the last block left behind fades out first.
    for (i = 0; i < gFxBusCount; ++i) {
        if (sndmix.fx[i] && sndmix.wetHistory[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix.wetHistory[i], lbl_806AA2C4.inputs[i]);
        }
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        memset(sndmix.mix[i], 0, frames * sizeof(float));
        if (sndmix.dryHistory[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix.dryHistory[i], sndmix.mix[i]);
        }
    }
    for (int index = 0; index < sndmix.options.voices; ++index) {
        SNDMIXVOICE *voice = &sndmix.voices[index];
        if (voice->state == MIX_VOICE_PLAYING) {
            int remaining;
            if (voice->gainChanged) {
                ramp = SNDMIXI_volramp(voice);
                voice->gainChanged = 0;
                remaining = frames - ramp;
            } else {
                ramp = 0;
                remaining = frames;
            }
            if (remaining) {
                produced = voice->filter->filter(voice->filter, remaining, sndmix.work[0], sndmix.work[1], 0);
                if (produced < 0) {
                    MIXI_stop(index);
                } else if (produced) {
                    voice->lastSample = sndmix.work[1][produced - 1];
                    for (i = 0; i < sndmix.options.channels; ++i) {
                        if (voice->dryGain[i] != 0.0f) {
                            sndmix.mixSamples(produced, sndmix.work[1], sndmix.mix[i] + ramp,
                                                    voice->dryGain[i]);
                        }
                    }
                    for (i = 0; i < gFxBusCount; ++i) {
                        if (sndmix.fx[i] && voice->wetGain[i] != 0.0f) {
                            sndmix.mixSamples(produced, sndmix.work[1], lbl_806AA2C4.inputs[i] + ramp,
                                                    voice->wetGain[i]);
                            lbl_806AA2C4.unk04 = 0;
                        }
                    }
                }
            }
        }
    }
    if (sndmix.processFx) {
        sndmix.processFx(frames);
    }
    for (i = 0; i < sndmix.options.channels; ++i) {
        if (sndmix.masterFilter[i]) {
            sndmix.masterFilter[i]->filter(sndmix.masterFilter[i], frames, sndmix.mix[i],
                                                 sndmix.work[0], 0);
            sndmix.outputFilter[i]->filter(sndmix.outputFilter[i], frames, sndmix.work[0],
                                                 outputs[i], 0);
        } else {
            sndmix.outputFilter[i]->filter(sndmix.outputFilter[i], frames, sndmix.mix[i],
                                                 outputs[i], 0);
        }
    }
    if (sndgs.logcallbackfn) {
        lbl_806AA4C0.callback(outputs, frames);
    }
}
