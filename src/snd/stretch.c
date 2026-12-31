// Plays a sound faster or slower without changing its pitch.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"
#include "snd/cmn/sndtag.h"
#include "snd/stretch.h"
#include "libc/string.h"

#include <string.h>

// Fades from one block into the next. A positive offset is the number of frames that play twice, and a
// negative one the number that are left out.
void crossfade(float *from, float *to, float *output, int count, int offset) {
    int start;
    float step;
    float weight;
    int i;
    if (offset > 0) {
        start = offset;
        weight = 1.0f;
        step = -1.0f / count;
    } else {
        start = -offset;
        weight = 0.0f;
        step = 1.0f / count;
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
    int result;
    if (ratio < 1.0f) {
        ordinaryError = count + *timingError - ratio * count;
        alternateError = (count + count - offset) + *timingError - (ratio + ratio) * count;
        if (__builtin_fabsf(ordinaryError) >= __builtin_fabsf(alternateError)) {
            *actions = action + 2;
            *timingError = alternateError;
            result = -offset;
        } else {
            *actions = action + 1;
            *timingError = ordinaryError;
            result = 0;
        }
    } else {
        ordinaryError = count + *timingError - ratio * count;
        alternateError = (count + offset) + *timingError - ratio * count;
        if (__builtin_fabsf(ordinaryError) >= __builtin_fabsf(alternateError)) {
            *actions = action + 1;
            *timingError = alternateError;
            result = offset;
        } else {
            *actions = action + 1;
            *timingError = ordinaryError;
            result = 0;
        }
    }
    return result;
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

// Predicts how many new source frames the requested output needs without advancing the stream.
int stretchframesneeded(void *filter, int count) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    if (count <= state->outputFrames) {
        return 0;
    }
    unsigned char *actions = state->actions;
    int needed = 0;
    float error = state->timingError;
    int action = 0;
    count -= state->outputFrames;
    int frames = state->inputFrames;
    while (count > 0) {
        if (frames < state->blockFrames) {
            break;
        }
        if (frames < state->blockFrames + state->blockFrames) {
            action = 0;
        } else {
            action = determineaction(state->blockFrames, state->ratio, &actions, &error);
        }
        int produced;
        int consumed;
        if (action >= 0) {
            consumed = state->blockFrames;
            produced = consumed + action;
        } else {
            consumed = state->blockFrames + state->blockFrames;
            produced = consumed + action;
        }
        needed += consumed;
        frames -= consumed;
        if (count <= produced) {
            count = 0;
        } else {
            count -= produced;
        }
    }

    if (action > 0) {
        needed += state->blockFrames;
    }
    if (count > 0) {
        if (count > frames) {
            needed += frames;
        } else {
            needed += count;
        }
    }
    if (needed <= state->heldFrames) {
        return 0;
    }
    return needed - state->heldFrames;
}

// Produces stretched audio from the buffered overlap and the newly available source frames.
int stretch(void *filter, int count, float *input, float *output) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    int produced = transferframes(state, &count, &output);
    if (count == 0) {
        return produced;
    }
    int action = 0;
    while (count > 0) {
        if (state->inputFrames < state->blockFrames) {
            break;
        }
        if (state->inputFrames < state->blockFrames + state->blockFrames) {
            action = 0;
        } else {
            action = determineaction(state->blockFrames, state->ratio, &state->actions, &state->timingError);
        }
        applyaction(state, &input, action);
        produced += transferframes(state, &count, &output);
    }
    if (action > 0) {
        Snd::Util::MemCpy(state->overlap, input, state->blockFrames * sizeof(float));
        state->heldFrames = state->blockFrames;
        input += state->blockFrames;
    }
    if (count > 0) {
        int frames;
        if (count > state->inputFrames) {
            frames = state->inputFrames;
        } else {
            frames = count;
        }
        produced += frames;
        Snd::Util::MemCpy(output, input, frames * sizeof(float));
        state->inputFrames -= frames;
    }
    return produced;
}

// Converts the mixer's fixed-point ratio with twelve fractional bits to float.
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *state, int ratio) {
    state->ratio = ratio * (1.0f / 4096.0f);
}

// Releases alternate input storage when the voice drops its stretch filter.
void SFILTER_timestretchrestore(void *filter) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    if (state->scratch) {
        SNDMEMI_free(state->scratch);
        state->scratch = 0;
        state->scratchFrames = 0;
    }
}

// Runs the upstream filter and delivers the requested stretched output.
int SFILTER_timestretch(void *filter, int count, void *input, void *output, int) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    float *source = (float *)input;
    if (!state->inputFrames) {
        return state->link.next->filter(state->link.next, 200, output, source, state->link.channel);
    }
    int needed = stretchframesneeded(state, count);
    if (state->packetHandle >= 0 && needed > SNDPKTPLAY_framesoutstanding(state->packetHandle)) {
        return 0;
    }
    if (needed > 0) {
        if (needed * (int)sizeof(float) > state->scratchThreshold) {
            int scratchFrames = needed & ~63;
            scratchFrames += 64;
            if (state->scratchFrames < scratchFrames) {
                Snd::Util::ReallocBuf(&state->scratch, &state->scratchFrames, scratchFrames, sizeof(float));
            }
            source = (float *)state->scratch + 2;
        }
        int produced = state->link.next->filter(state->link.next, needed, output, source, state->link.channel);
        if (produced <= 0) {
            return produced;
        }
    }
    int produced = stretch(state, count, source, (float *)output);
    if (produced < count) {
        memset((float *)output + produced, 0, (count - produced) * sizeof(float));
    }
    return count;
}

// Attaches the timing stream and prepares the filter for its first audio block.
int SFILTER_timestretchinit(TIMESTRETCHSTATE *state, unsigned char *data, int voice) {
    state->link.filter = SFILTER_timestretch;
    state->link.restore = SFILTER_timestretchrestore;
    if (voice >= 0) {
        state->packetHandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(voice));
    } else {
        state->packetHandle = -1;
    }
    state->actions = data + 6;
    state->ratio = 1.0f;
    state->timingError = 0.0f;
    state->blockFrames = data[1] * 2;
    state->inputFrames = SNDI_getb(data + 2, 4);
    state->heldFrames = 0;
    state->outputFrames = 0;
    state->outputIndex = 0;
    state->scratch = 0;
    state->scratchFrames = 0;
    state->scratchThreshold = 0xABC;
    return 0;
}
