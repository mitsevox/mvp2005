// Both SN maps place the interpolation kernels in smixer.o. The split end remains provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

MIXUNPACKREGISTRY lbl_806AA2D4;

// Fades the previous sample out across the first sixteen samples of the next mix block.
void MIXI_interpolateto0(float *previous, float *output) {
    output[0] += *previous * (16.0f / 17.0f);
    output[1] += *previous * (15.0f / 17.0f);
    output[2] += *previous * (14.0f / 17.0f);
    output[3] += *previous * (13.0f / 17.0f);
    output[4] += *previous * (12.0f / 17.0f);
    output[5] += *previous * (11.0f / 17.0f);
    output[6] += *previous * (10.0f / 17.0f);
    output[7] += *previous * (9.0f / 17.0f);
    output[8] += *previous * (8.0f / 17.0f);
    output[9] += *previous * (7.0f / 17.0f);
    output[10] += *previous * (6.0f / 17.0f);
    output[11] += *previous * (5.0f / 17.0f);
    output[12] += *previous * (4.0f / 17.0f);
    output[13] += *previous * (3.0f / 17.0f);
    output[14] += *previous * (2.0f / 17.0f);
    output[15] += *previous * (1.0f / 17.0f);
    *previous = 0.0f;
}

// Applies a sixteen-sample gain transition when mixing a voice into the output.
void MIXI_interpolatemix(float from, float to, float *input, float *output) {
    float gainPerSample = (to - from) / 17.0f;
    output[0] += input[0] * (from + gainPerSample * 1.0f);
    output[1] += input[1] * (from + gainPerSample * 2.0f);
    output[2] += input[2] * (from + gainPerSample * 3.0f);
    output[3] += input[3] * (from + gainPerSample * 4.0f);
    output[4] += input[4] * (from + gainPerSample * 5.0f);
    output[5] += input[5] * (from + gainPerSample * 6.0f);
    output[6] += input[6] * (from + gainPerSample * 7.0f);
    output[7] += input[7] * (from + gainPerSample * 8.0f);
    output[8] += input[8] * (from + gainPerSample * 9.0f);
    output[9] += input[9] * (from + gainPerSample * 10.0f);
    output[10] += input[10] * (from + gainPerSample * 11.0f);
    output[11] += input[11] * (from + gainPerSample * 12.0f);
    output[12] += input[12] * (from + gainPerSample * 13.0f);
    output[13] += input[13] * (from + gainPerSample * 14.0f);
    output[14] += input[14] * (from + gainPerSample * 15.0f);
    output[15] += input[15] * (from + gainPerSample * 16.0f);
}

// The GameCube main CPU mixer has no master low-pass adjustment.
extern "C" void SNDMIX_setmasterlowpass(float) {
}

// Supplies zeroed work memory to the mixer callbacks.
void *SNDI_New(unsigned int bytes) {
    return SNDMEMI_allocz(bytes);
}

// Releases work memory allocated through the mixer callback.
void SNDI_Delete(void *memory) {
    SNDMEMI_free(memory);
}

// Starts the voice with its current gains so the first block needs no transition.
extern "C" void MIX_play(int index) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    voice->gainChanged = 0;
    voice->lastSample = 0.0f;
    int i;
    for (i = 0; i < lbl_80625448; ++i) {
        voice->previousWetGain[i] = voice->wetGain[i];
    }
    for (i = 0; i < lbl_806AA2D4.channels; ++i) {
        voice->previousDryGain[i] = voice->dryGain[i];
    }
    voice->state = 2;
}

// Stops the software voice before notifying the driver that the voice can be reused.
void MIXI_stop(int voice) {
    MIX_stop(voice);
    lbl_806AA2D4.freeVoice(voice);
}
