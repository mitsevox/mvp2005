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
