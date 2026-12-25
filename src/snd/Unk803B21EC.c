// The mixer and stretch helpers use the existing provisional split.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// In progress. Gets each slice of mixed sound when the library has a log callback.
struct MIXSLICELOG {
    void (*callback)(void **outputs, int frames);
    char pad04[4]; // State after the callback.
};

MIXSLICELOG lbl_806AA4C0;

// Carries the last audible sample into the output tails before releasing a voice.
extern "C" void MIX_stop(int index) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    int i;
    for (i = 0; i < lbl_80625448; ++i) {
        lbl_806AA2D4.wetHistory[i] += voice->previousWetGain[i] * voice->lastSample;
    }
    for (i = 0; i < lbl_806AA2D4.options.channels; ++i) {
        lbl_806AA2D4.dryHistory[i] += voice->previousDryGain[i] * voice->lastSample;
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
    lbl_806AA2D4.voices[voice].dryGain[channel] = gain;
    lbl_806AA2D4.voices[voice].gainChanged = 1;
}

// Queues a new send gain for one effects channel.
extern "C" void SNDMIX_setwetgain(int voice, int channel, float gain) {
    lbl_806AA2D4.voices[voice].wetGain[channel] = gain;
    lbl_806AA2D4.voices[voice].gainChanged = 1;
}

// Mixes one block of sound for every speaker. Each voice runs its chain of filters into the work buffer
// and is then added to the speakers and to the effects buses at its gains.
extern "C" void MIX_audioslice(void **outputs, int frames) {
    int i;
    int ramp;
    int produced;
    // What the voices stopped since the last block left behind fades out first.
    for (i = 0; i < lbl_80625448; ++i) {
        if (lbl_806AA2D4.fx[i] && lbl_806AA2D4.wetHistory[i] != 0.0f) {
            MIXI_interpolateto0(&lbl_806AA2D4.wetHistory[i], lbl_806AA2C4.inputs[i]);
        }
    }
    for (i = 0; i < lbl_806AA2D4.options.channels; ++i) {
        memset(lbl_806AA2D4.mix[i], 0, frames * sizeof(float));
        if (lbl_806AA2D4.dryHistory[i] != 0.0f) {
            MIXI_interpolateto0(&lbl_806AA2D4.dryHistory[i], lbl_806AA2D4.mix[i]);
        }
    }
    for (int index = 0; index < lbl_806AA2D4.options.voices; ++index) {
        SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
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
                produced = voice->filter->filter(voice->filter, remaining, lbl_806AA2D4.work[0], lbl_806AA2D4.work[1], 0);
                if (produced < 0) {
                    MIXI_stop(index);
                } else if (produced) {
                    voice->lastSample = lbl_806AA2D4.work[1][produced - 1];
                    for (i = 0; i < lbl_806AA2D4.options.channels; ++i) {
                        if (voice->dryGain[i] != 0.0f) {
                            lbl_806AA2D4.mixSamples(produced, lbl_806AA2D4.work[1], lbl_806AA2D4.mix[i] + ramp,
                                                    voice->dryGain[i]);
                        }
                    }
                    for (i = 0; i < lbl_80625448; ++i) {
                        if (lbl_806AA2D4.fx[i] && voice->wetGain[i] != 0.0f) {
                            lbl_806AA2D4.mixSamples(produced, lbl_806AA2D4.work[1], lbl_806AA2C4.inputs[i] + ramp,
                                                    voice->wetGain[i]);
                            lbl_806AA2C4.unk04 = 0;
                        }
                    }
                }
            }
        }
    }
    if (lbl_806AA2D4.processFx) {
        lbl_806AA2D4.processFx(frames);
    }
    for (i = 0; i < lbl_806AA2D4.options.channels; ++i) {
        if (lbl_806AA2D4.masterFilter[i]) {
            lbl_806AA2D4.masterFilter[i]->filter(lbl_806AA2D4.masterFilter[i], frames, lbl_806AA2D4.mix[i],
                                                 lbl_806AA2D4.work[0], 0);
            lbl_806AA2D4.outputFilter[i]->filter(lbl_806AA2D4.outputFilter[i], frames, lbl_806AA2D4.work[0],
                                                 outputs[i], 0);
        } else {
            lbl_806AA2D4.outputFilter[i]->filter(lbl_806AA2D4.outputFilter[i], frames, lbl_806AA2D4.mix[i],
                                                 outputs[i], 0);
        }
    }
    if (sndgs.logcallbackfn) {
        lbl_806AA4C0.callback(outputs, frames);
    }
}

// Installs a custom filter in the selected software voice's chain.
extern "C" void MIX_filteradd(int index, int channel, SNDFILTERDEF *filter) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    SNDFILTERLINK *link = (SNDFILTERLINK *)SNDMEMI_allocz(filter->statesize);
    filter->filterinit(link, filter->id, channel);
    link->priority = filter->priority;
    link->filter = filter->filter;
    link->restore = filter->filterrestore;
    link->channel = 0;
    SFILTER_add(&voice->filter, link);
}

// Returns the unpacker's current frame or -1 when the voice does not publish a cursor.
extern "C" int MIX_getframe(int index) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (voice->getFrame) {
        return voice->getFrame(voice->unpack);
    }
    return -1;
}

// Updates the voice's high-pass cutoff or removes the filter when the cutoff is disabled.
extern "C" void MIX_sethighpass(int index, int cutoff) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (cutoff > 0) {
        if (!voice->highpass) {
            voice->highpass = (HPFSTATE *)SNDMEMI_allocz(sizeof(HPFSTATE));
            voice->highpass->link.restore = 0;
            voice->highpass->link.priority = 80;
            voice->highpass->link.channel = 0;
            SFILTER_createHPFFIR8(voice->highpass);
            SFILTER_add(&voice->filter, &voice->highpass->link);
        }
        int params[2];
        params[0] = cutoff << 8;
        params[1] = sndgs.sso.set.outputrate << 8;
        SFILTER_modifyHPFFIR8(voice->highpass, params);
    } else if (voice->highpass) {
        SFILTER_remove(&voice->filter, &voice->highpass->link);
        SNDMEMI_free(voice->highpass);
        voice->highpass = 0;
    }
}

// Updates the voice's low-pass cutoff, bypassing the filter at full bandwidth.
extern "C" void MIX_setlowpass(int index, float factor) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (factor < 1.0f) {
        if (!voice->lowpass) {
            voice->lowpass = (LPFRCSTATE *)SNDMEMI_allocz(sizeof(LPFRCSTATE));
            voice->lowpass->link.restore = 0;
            voice->lowpass->link.priority = 40;
            voice->lowpass->link.channel = 0;
            SFILTER_createLPFRC(voice->lowpass);
            SFILTER_add(&voice->filter, &voice->lowpass->link);
        }
        int params[3];
        params[1] = sndgs.sso.set.outputrate << 8;
        params[0] = SNDI_ftoiround(factor * sndgs.sso.set.outputrate) << 7;
        params[2] = 256;
        SFILTER_modifyLPFRC(voice->lowpass, params);
    } else if (voice->lowpass) {
        SFILTER_remove(&voice->filter, &voice->lowpass->link);
        SNDMEMI_free(voice->lowpass);
        voice->lowpass = 0;
    }
}

// Updates the fixed-point source step, adding a resampler when needed.
extern "C" void MIX_setpitch(int index, int pitch) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    int quality = 0;
    if (pitch > 0x40000) {
        pitch = 0x40000;
    }
    RSFSTATE *resample = voice->resample;
    if (!resample) {
        voice->resample = (RSFSTATE *)SNDMEMI_allocz(sizeof(RSFSTATE));
        if (lbl_806AA2D4.resampleQuality > 49) {
            quality = 1;
        }
        voice->resample->link.restore = 0;
        voice->resample->link.priority = 160;
        voice->resample->link.channel = 0;
        SFILTER_rsfinit(voice->resample, sndgs.cputypes, quality);
        SFILTER_add(&voice->filter, &voice->resample->link);
    }
    SFILTER_rsfsetpitch(voice->resample, pitch);
}

// Changes the playback time ratio when the voice has a stretch filter.
extern "C" void MIX_settimemult(int index, int multiplier) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (voice->stretch) {
        SFILTER_timestretchsetratio(voice->stretch, multiplier);
    }
}

// Fades from one block into the next. A positive offset is the number of frames that play twice, and a
// negative one the number that are left out.
void crossfade(float *from, float *to, float *output, int count, int offset) {
    int start;
    float step;
    float weight;
    int i;
    if (offset > 0) {
        start = offset;
        step = -1.0f / count;
        weight = 1.0f;
    } else {
        start = -offset;
        step = 1.0f / count;
        weight = 0.0f;
    }
    for (i = start; i < count; ++i) {
        output[i - start] = weight * from[i] + (1.0f - weight) * from[i - start];
        weight += step;
    }
    for (i = 0; i < start; ++i) {
        output[count - start + i] = weight * to[i] + (1.0f - weight) * from[count - start + i];
        weight += step;
    }
}

// Chooses the block adjustment that keeps the accumulated playback error closest to zero.
int determineaction(int count, float ratio, unsigned char **actions, float *timingError) {
    unsigned char *action = *actions;
    int offset = *action + count / 2;
    float ordinaryError;
    float alternateError;
    if (ratio < 1.0f) {
        ordinaryError = count + *timingError - ratio * count;
        alternateError = (count + count - offset) + *timingError - (ratio + ratio) * count;
        if (__builtin_fabsf(ordinaryError) >= __builtin_fabsf(alternateError)) {
            *actions = action + 2;
            *timingError = alternateError;
            return -offset;
        }
    } else {
        ordinaryError = count + *timingError - ratio * count;
        alternateError = (count + offset) + *timingError - ratio * count;
        if (__builtin_fabsf(ordinaryError) >= __builtin_fabsf(alternateError)) {
            *actions = action + 1;
            *timingError = alternateError;
            return offset;
        }
    }
    *actions = action + 1;
    *timingError = ordinaryError;
    return 0;
}

// Makes the next stretched block: a plain copy, a longer one that repeats some of its sound, or a
// shorter one that blends two blocks.
void applyaction(TIMESTRETCHSTATE *state, float **input, int action) {
    float *block;
    float *next;
    if (state->heldFrames > 0) {
        block = state->overlap;
        next = *input;
    } else {
        block = *input;
        next = block + state->blockFrames;
    }
    if (action == 0) {
        Snd::Util::MemCpy(state->output, block, state->blockFrames * sizeof(float));
        state->inputFrames -= state->blockFrames;
        state->outputFrames = state->blockFrames;
        *input = next;
    } else if (action > 0) {
        Snd::Util::MemCpy(state->output, block, action * sizeof(float));
        crossfade(block, next, state->output + action, state->blockFrames, action);
        state->inputFrames -= state->blockFrames;
        state->outputFrames = state->blockFrames + action;
        *input = next;
    } else {
        crossfade(block, next, state->output, state->blockFrames, action);
        Snd::Util::MemCpy(state->output + state->blockFrames, next - action,
                          (state->blockFrames + action) * sizeof(float));
        state->inputFrames -= state->blockFrames * 2;
        state->outputFrames = state->blockFrames * 2 + action;
        *input = next + state->blockFrames;
    }
    state->heldFrames = 0;
    state->outputIndex = 0;
}

// Drains the pending output before the caller reads another input block.
int transferframes(TIMESTRETCHSTATE *state, int *count, float **output) {
    float *source = state->output + state->outputIndex;
    float *destination = *output;
    int frames;
    if (*count <= state->outputFrames) {
        frames = *count;
    } else {
        frames = state->outputFrames;
    }
    Snd::Util::MemCpy(destination, source, frames * sizeof(float));
    state->outputIndex += frames;
    state->outputFrames -= frames;
    *count -= frames;
    *output += frames;
    return frames;
}
