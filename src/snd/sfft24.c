// Both SN maps place these converter routines in sfft24.o.
#include "snd/cmn/sndfilter.h"

// Clips the floating samples to the symmetric 16-bit amplitude range and writes integer samples.
int SFILTER_ft24_32(void *, int count, void *input, void *output, int) {
    float *samples = static_cast<float *>(input);
    int *converted = static_cast<int *>(output);
    for (int i = 0; i < count; ++i) {
        int sample = (int)samples[i];
        int clipped = -0x7FFF;
        if (sample >= clipped) {
            clipped = sample;
            if (sample > 0x7FFF) {
                clipped = 0x7FFF;
            }
        }
        converted[i] = clipped;
    }
    return count;
}

// Installs the clipped converter in a fresh filter state.
void SFILTER_ft24_32init(FT24_32STATE *state) {
    state->unk04 = 0;
    state->filter = SFILTER_ft24_32;
}
