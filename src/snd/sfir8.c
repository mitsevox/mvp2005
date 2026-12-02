// Both SN maps place the FIR routines in sfir8.o.
#include "snd/cmn/sndfilter.h"

// Clears the FIR history before the first sample enters the delay line.
void SNDI_fir8init(SNDFIRSTATE *state) {
    state->history[0] = 0.0f;
    state->history[1] = 0.0f;
    state->history[2] = 0.0f;
    state->history[3] = 0.0f;
    state->history[4] = 0.0f;
    state->history[5] = 0.0f;
    state->history[6] = 0.0f;
    state->history[7] = 0.0f;
}

// Filters a block with mirrored taps, keeping the last eight inputs for the next block.
void SNDI_fir8(SNDFIRSTATE *state, int count, void *input, void *output) {
    float *samples = (float *)input;
    float *filtered = (float *)output;
    for (int i = 0; i < count; ++i) {
        filtered[i] = state->coeffs[0] * (samples[i] + state->history[7])
                    + state->coeffs[1] * (state->history[0] + state->history[6])
                    + state->coeffs[2] * (state->history[1] + state->history[5])
                    + state->coeffs[3] * (state->history[2] + state->history[4])
                    + state->coeffs[4] * state->history[3];
        state->history[7] = state->history[6];
        state->history[6] = state->history[5];
        state->history[5] = state->history[4];
        state->history[4] = state->history[3];
        state->history[3] = state->history[2];
        state->history[2] = state->history[1];
        state->history[1] = state->history[0];
        state->history[0] = samples[i];
    }
}
