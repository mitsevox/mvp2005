// Both SN maps place the RC low-pass filter in sflpf.o.
#include "snd/cmn/sndfilter.h"

// Smooths each input toward the previous output and carries the final sample forward.
int SFILTER_lpfRC(void *state, int count, void *input, void *output, int) {
    LPFRCSTATE *lpf = (LPFRCSTATE *)state;
    if (lpf->link.next != 0) {
        int samples = lpf->link.next->filter(lpf->link.next, count, output, input, lpf->link.channels);
        if (samples <= 0) {
            return samples;
        }
    }
    float *samples = (float *)input;
    float *filtered = (float *)output;
    LPFRCDATA *data = &lpf->data;
    for (int i = 0; i < count; ++i) {
        data->last = data->last * data->feedback + data->gain * samples[i];
        filtered[i] = data->last;
    }
    return count;
}

// Starts the RC filter at silence with no connected filters.
int SFILTER_createLPFRC(LPFRCSTATE *state) {
    state->data.last = 0.0f;
    state->link.restore = 0;
    state->link.filter = SFILTER_lpfRC;
    state->link.next = 0;
    state->link.unk0C = 0;
    state->link.prev = 0;
    state->link.unk14 = 0;
    state->link.unk1B = 0;
    return 0;
}

// Updates the RC filter from the cutoff, sample rate and fixed-point gain.
void SFILTER_modifyLPFRC(LPFRCSTATE *state, int *params) {
    float gain = 2.0f * params[0] / params[1];
    float feedback = 1.0f - gain;
    state->data.gain = gain;
    state->data.feedback = feedback;
    gain *= 1.0f / 256.0f;
    feedback *= 1.0f / 256.0f;
    state->data.gain = gain * params[2];
    state->data.feedback = feedback * params[2];
}
