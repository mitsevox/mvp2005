// Both SN maps place the FIR high-pass filter in sfhpffir8.o.
#include "snd/cmn/sndfilter.h"

// Applies the high-pass filter after any filter ahead of it in the chain.
int SFILTER_hpfFIR8(void *state, int count, void *input, void *output, int) {
    HPFSTATE *hpf = (HPFSTATE *)state;
    int samples;
    if (hpf->link.next != 0) {
        samples = hpf->link.next->filter(hpf->link.next, count, output, input, hpf->link.channel);
        if (samples <= 0) {
            return samples;
        }
    } else {
        samples = count;
    }
    SNDI_fir8(&hpf->fir, samples, input, output);
    return samples;
}

// Starts the high-pass filter with no input history or connected filters.
int SFILTER_createHPFFIR8(HPFSTATE *state) {
    state->link.restore = 0;
    state->link.filter = SFILTER_hpfFIR8;
    state->link.next = 0;
    state->link.unk0C = 0;
    state->link.prev = 0;
    state->link.unk14 = 0;
    state->link.unk1B = 0;
    SNDI_fir8init(&state->fir);
    return 0;
}

// Recomputes the high-pass coefficients for the cutoff and input sample rate.
void SFILTER_modifyHPFFIR8(HPFSTATE *state, int *params) {
    state->fir.cutoff = (float)(params[0] >> 7) / (float)(params[1] >> 8);
    calcFIRCoeffs(&state->fir, FIR_HIGHPASS);
}
