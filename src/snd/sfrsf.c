// Both SN maps place the floating resampler in sfrsf.o.
#include "snd/cmn/sndfilter.h"

// Sets the fixed-point source step for the next output block.
void SFILTER_rsfsetpitch(RSFSTATE *state, int pitch) {
    state->pitch = pitch;
}

// Clears phase and history and selects linear interpolation when requested.
void SFILTER_rsfinit(RSFSTATE *state, int, int quality) {
    state->link.filter = SFILTER_rsf;
    state->link.restore = 0;
    state->phase = 0;
    state->historyCount = state->primed = 0;
    if (quality == 0) {
        state->resample = rsflc;
    }
    for (int i = 0; i < 4; ++i) {
        state->history[i] = 0.0f;
    }
}

// Plays samples at another speed. The four samples before the position are kept between blocks, because the
// resampler reads around it. At the original speed the samples only pass through.
int SFILTER_rsf(void *data, int count, void *input, void *output, int) {
    RSFSTATE *state = (RSFSTATE *)data;
    float *source = (float *)input;
    float *out = (float *)output;
    float *last;
    int samples = count;
    int needed;
    int i;

    if (state->pitch == 0x10000) {
        needed = count;
        if (!state->primed) {
            needed += 4 - state->historyCount;
        } else {
            for (i = 0; i < 4 - state->historyCount; ++i) {
                *out++ = state->history[i + state->historyCount];
            }
        }
        if (state->link.next) {
            samples = state->link.next->filter(state->link.next, needed, source, out, state->link.channel);
        }
        if (samples <= 0) {
            if (!state->primed) {
                state->primed = 1;
            }
            state->history[0] = 0.0f;
            state->history[1] = 0.0f;
            state->history[2] = 0.0f;
            state->history[3] = 0.0f;
            return samples;
        }
        if (!state->primed) {
            state->primed = 1;
            last = out + (count - state->historyCount);
        } else {
            last = out + (count - 4);
        }
        state->history[0] = last[0];
        state->history[1] = last[1];
        state->history[2] = last[2];
        state->history[3] = last[3];
        return count;
    }

    needed = (unsigned int)(state->pitch * count + state->phase) >> 16;
    if (!state->primed) {
        needed += 4 - state->historyCount;
        for (i = 0; i < state->historyCount; ++i) {
            *source++ = 0.0f;
        }
    } else {
        source[0] = state->history[0];
        source[1] = state->history[1];
        source[2] = state->history[2];
        source[3] = state->history[3];
        source += 4;
    }
    if (needed > 0 && state->link.next) {
        samples = state->link.next->filter(state->link.next, needed, output, source, state->link.channel);
        if (samples <= 0) {
            if (!state->primed) {
                state->primed = 1;
            }
            state->history[0] = 0.0f;
            state->history[1] = 0.0f;
            state->history[2] = 0.0f;
            state->history[3] = 0.0f;
            return samples;
        }
    }
    if (state->primed) {
        source -= 4 - state->historyCount;
    } else {
        state->primed = 1;
    }
    {
        int position = 0;
        unsigned int phase = state->phase << 16;
        state->resample(count, source, (float *)output, &position, &phase, (unsigned int)state->pitch >> 16, state->pitch << 16);
        state->phase = position << 16 | phase >> 16;
    }
    last = source + ((state->phase >> 16) - state->historyCount);
    state->history[0] = last[0];
    state->history[1] = last[1];
    state->history[2] = last[2];
    state->history[3] = last[3];
    state->phase &= 0xFFFF;
    return count;
}
