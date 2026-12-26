// Both SN maps place these converter routines in sfft24.o.
#include "snd/cmn/sndfilter.h"

// Clips the floating samples to the symmetric 16-bit amplitude range and writes integer samples.
int SFILTER_ft24_32(void *, int count, void *input, void *output, int) {
    float *samples = (float *)input;
    int *converted = (int *)output;
    for (int i = 0; i < count; ++i) {
        int sample = (int)samples[i];
        int clipped;
        if (sample < -0x7FFF) {
            clipped = -0x7FFF;
        } else if (sample > 0x7FFF) {
            clipped = 0x7FFF;
        } else {
            clipped = sample;
        }
        converted[i] = clipped;
    }
    return count;
}

// Installs the clipped converter in a fresh filter state.
void SFILTER_ft24_32init(FT24_32STATE *state) {
    state->link.restore = 0;
    state->link.filter = SFILTER_ft24_32;
}
