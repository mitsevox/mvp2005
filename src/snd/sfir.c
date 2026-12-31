#include "snd/satospkr.h"
#include "snd/cmn/sndfilter.h"

// Turns a negative number positive.
#define MAKE_POSITIVE(x)    \
    do {                    \
        if ((x) < 0.0f) {   \
            (x) = -(x);     \
        }                   \
    } while (0)

// Works out the weights of the nine-tap filter: an ideal filter cut short, smoothed with a Hamming window and
// scaled to leave the volume as it is. The weights mirror around the middle one, so only five are kept.
void calcFIRCoeffs(SNDFIRSTATE *state, int mode) {
    float sum;
    int taps = 9;
    int middle = taps / 2;
    int i;
    float angle;

    if (mode == FIR_HIGHPASS || mode == FIR_BANDPASS) {
        if (state->cutoff > 0.8f) {
            state->cutoff = 0.8f;
        }
    }
    switch (mode) {
        case FIR_LOWPASS:
            state->coeffs[middle] = state->highCutoff;
            for (i = 1; i <= middle; ++i) {
                angle = i * 3.1415927f;
                state->coeffs[middle - i] = SNDI_sin(state->highCutoff * angle) / angle;
            }
            break;
        case FIR_HIGHPASS:
            state->coeffs[middle] = state->cutoff;
            for (i = 1; i <= middle; ++i) {
                angle = i * 3.1415927f;
                state->coeffs[middle - i] = SNDI_sin(state->cutoff * angle) / angle;
            }
            break;
        case FIR_BANDPASS:
            state->coeffs[middle] = state->highCutoff - state->cutoff;
            for (i = 1; i <= middle; ++i) {
                angle = i * 3.1415927f;
                float half = angle * 0.5f;
                state->coeffs[middle - i] = 2.0f * SNDI_sin((state->highCutoff - state->cutoff) * half)
                                          * SNDI_cos((state->highCutoff + state->cutoff) * half) / angle;
            }
            break;
    }

    angle = 3.1415927f / 4.0f;
    sum = 0.0f;
    for (i = 0; i <= middle; ++i) {
        if (mode == FIR_LOWPASS || mode == FIR_BANDPASS) {
            state->coeffs[i] *= 0.54f - 0.46f * SNDI_cos(angle * i);
            sum += state->coeffs[i];
        } else if (mode == FIR_HIGHPASS) {
            state->coeffs[i] *= 0.46f * SNDI_cos(angle * i) - 0.54f;
            if ((i & 1) == 0) {
                sum += state->coeffs[i];
            } else {
                sum -= state->coeffs[i];
            }
        }
    }
    if (mode == FIR_HIGHPASS) {
        state->coeffs[middle] += 1.0f;
        sum += 1.0f;
    }
    // Every weight but the middle one stands for two taps.
    if (middle * 2 < taps) {
        sum = 2.0f * sum - state->coeffs[middle];
    } else {
        sum *= 2.0f;
    }
    MAKE_POSITIVE(sum);
    for (i = 0; i <= middle; ++i) {
        state->coeffs[i] /= sum;
    }
}
