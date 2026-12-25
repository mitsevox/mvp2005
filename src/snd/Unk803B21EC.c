// The mixer and stretch helpers use the existing provisional split.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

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
    for (i = 0; i < lbl_806AA2D4.channels; ++i) {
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
    voice->state = 0;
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

// Installs a custom filter in the selected software voice's chain.
extern "C" void MIX_filteradd(int index, int channel, SNDFILTERDEF *filter) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    SNDFILTERLINK *link = (SNDFILTERLINK *)SNDMEMI_allocz(filter->statesize);
    filter->filterinit(link, filter->id, channel);
    link->priority = filter->priority;
    link->filter = filter->filter;
    link->restore = filter->filterrestore;
    link->channels = 0;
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
        voice->resample->link.channels = 0;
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

// Updates the voice's high-pass cutoff or removes the filter when the cutoff is disabled.
extern "C" void MIX_sethighpass(int index, int cutoff) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (cutoff > 0) {
        if (!voice->highpass) {
            voice->highpass = (HPFSTATE *)SNDMEMI_allocz(0x58);
            voice->highpass->link.restore = 0;
            voice->highpass->link.priority = 80;
            voice->highpass->link.channels = 0;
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
            voice->lowpass->link.channels = 0;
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

// Drains the pending output before the caller reads another input block.
int transferframes(TIMESTRETCHSTATE *state, int *count, float **output) {
    float *source = state->output + state->outputIndex;
    int frames = state->outputFrames;
    if (*count <= frames) {
        frames = *count;
    }
    Snd::Util::MemCpy(*output, source, frames * sizeof(float));
    state->outputIndex += frames;
    state->outputFrames -= frames;
    *count -= frames;
    *output += frames;
    return frames;
}

// Chooses the block adjustment that keeps the accumulated playback error closest to zero.
int determineaction(int count, float ratio, unsigned char **actions, float *timingError) {
    unsigned char *action = *actions;
    int offset = *action + count / 2;
    float ordinaryError;
    float alternateError;
    if (ratio < 1.0f) {
        ordinaryError = *timingError + count - ratio * count;
        alternateError = *timingError + (count + count - offset) - (ratio + ratio) * count;
        if (__builtin_fabsf(ordinaryError) >= __builtin_fabsf(alternateError)) {
            *actions = action + 2;
            *timingError = alternateError;
            return -offset;
        }
    } else {
        ordinaryError = *timingError + count - ratio * count;
        alternateError = *timingError + (count + offset) - ratio * count;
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
