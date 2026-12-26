// Both SN maps place the MT block decoder in mtdecf.o.
#include "snd/cmn/mtdecf.h"
#include "snd/cmn/sndunpack.h"

// The lowest bits of a word, by how many.
unsigned int gLowBitMasks[9] = {0, 1, 3, 7, 15, 31, 63, 127, 255};

// The reflection coefficients that a header can name.
float gReflectionCoefficients[64] = {
    0.0f, -0.996776f, -0.990327f, -0.983879f, -0.977431f, -0.970982f, -0.964534f, -0.958085f,
    -0.951637f, -0.930754f, -0.90496f, -0.879167f, -0.853373f, -0.827579f, -0.801786f, -0.775992f,
    -0.750198f, -0.724405f, -0.698611f, -0.670635f, -0.619048f, -0.56746f, -0.515873f, -0.464286f,
    -0.412698f, -0.361111f, -0.309524f, -0.257937f, -0.206349f, -0.154762f, -0.103175f, -0.051587f,
    0.0f, 0.051587f, 0.103175f, 0.154762f, 0.206349f, 0.257937f, 0.309524f, 0.361111f,
    0.412698f, 0.464286f, 0.515873f, 0.56746f, 0.619048f, 0.670635f, 0.698611f, 0.724405f,
    0.750198f, 0.775992f, 0.801786f, 0.827579f, 0.853373f, 0.879167f, 0.90496f, 0.930754f,
    0.951637f, 0.958085f, 0.964534f, 0.970982f, 0.977431f, 0.983879f, 0.990327f, 0.996776f,
};

// The command that each value of the next eight bits stands for, in the two states of the decoder.
unsigned char gExcitationCodes[2][256] = {
    {
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 25,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 0,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 21,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 26,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 17,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 22,
        4, 6, 5, 9, 4, 6, 5, 13, 4, 6, 5, 10, 4, 6, 5, 18,
        4, 6, 5, 9, 4, 6, 5, 14, 4, 6, 5, 10, 4, 6, 5, 2,
    },
    {
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 27,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 1,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 23,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 28,
        4, 11, 7, 15, 4, 12, 8, 19, 4, 11, 7, 16, 4, 12, 8, 24,
        4, 11, 7, 15, 4, 12, 8, 20, 4, 11, 7, 16, 4, 12, 8, 3,
    },
};

// A command of the excitation: the state it leads to, its length in bits and the pulse it sets.
struct ExcitationCommand {
    int nextState;
    int bits;
    float pulse;
};
ExcitationCommand gExcitationCommands[29] = {
    {1, 8, 0.0f},
    {1, 7, 0.0f},
    {0, 8, 0.0f},
    {0, 7, 0.0f},
    {0, 2, 0.0f},
    {0, 2, -1.0f},
    {0, 2, 1.0f},
    {0, 3, -1.0f},
    {0, 3, 1.0f},
    {1, 4, -2.0f},
    {1, 4, 2.0f},
    {1, 3, -2.0f},
    {1, 3, 2.0f},
    {1, 5, -3.0f},
    {1, 5, 3.0f},
    {1, 4, -3.0f},
    {1, 4, 3.0f},
    {1, 6, -4.0f},
    {1, 6, 4.0f},
    {1, 5, -4.0f},
    {1, 5, 4.0f},
    {1, 7, -5.0f},
    {1, 7, 5.0f},
    {1, 6, -5.0f},
    {1, 6, 5.0f},
    {1, 8, -6.0f},
    {1, 8, 6.0f},
    {1, 7, -6.0f},
    {1, 7, 6.0f},
};

namespace Snd {

// Allocates MT decoder storage through the audio library's allocator.
void *CMTBLKDecf::operator new(unsigned int size) {
    return Snd::CODANew(size);
}

// Returns MT decoder storage through the audio library's allocator.
void CMTBLKDecf::operator delete(void *decoder) {
    Snd::CODADelete(decoder);
}

// Reads the next low-order bits and refills the bit window from the compressed packet.
unsigned int getbits(UTALKSTATE_CODA *state, int count) {
    unsigned int bits = state->bits;
    int remaining = state->bitCount - count;
    unsigned int shifted = bits >> count;
    unsigned int mask = gLowBitMasks[count];
    state->bits = shifted;
    bits &= mask;
    state->bitCount = remaining;
    if (remaining < 8) {
        unsigned int next = *state->nextByte++;
        state->bitCount = remaining + 8;
        state->bits = shifted | (next << remaining);
    }
    return bits;
}

// Advances the compressed stream without keeping the skipped bits.
void discardbits(UTALKSTATE_CODA *state, int count) {
    unsigned int bits = state->bits >> count;
    int remaining = state->bitCount - count;
    state->bits = bits;
    state->bitCount = remaining;
    if (remaining < 8) {
        unsigned int next = *state->nextByte++;
        state->bitCount = remaining + 8;
        state->bits = bits | (next << remaining);
    }
}

// Reconstructs the even samples from the three symmetric pairs of neighboring odd samples.
void interpolate(float *samples) {
    for (int i = 0; i < 108; i += 2) {
        float *sample = samples + i;
        *sample = (sample[-3] + sample[3]) * -0.11459156f
                + (sample[-1] + sample[1]) * 0.59738594f
                + (sample[-5] + sample[5]) * 0.01803268f;
    }
}

// Converts reflection coefficients to the twelve coefficients used by the speech predictor.
void reftolpc(float *reflection, float *lpc) {
    float stage[12];
    float impulse[12];
    for (int i = 10; i >= 0; --i) {
        stage[i + 1] = reflection[i];
    }
    stage[0] = 1.0f;

    for (int i = 0; i < 12; ++i) {
        float prediction = -reflection[11] * stage[11];
        for (int j = 10; j >= 0; --j) {
            prediction -= reflection[j] * stage[j];
            stage[j + 1] = stage[j] + reflection[j] * prediction;
        }
        stage[0] = prediction;
        impulse[i] = prediction;
        for (int j = 0; j < i; ++j) {
            prediction -= lpc[j] * impulse[i - j - 1];
        }
        lpc[i] = prediction;
    }
}

// Primes the bit reader, and rebuilds the predictor state when the packet has a fresh header.
void CMTBLKDecf::initmut(unsigned char *data, UTALKSTATE_CODA *state, int reset) {
    state->nextByte = ++data;
    state->bitCount = 8;
    state->bits = data[-1];
    if (reset) {
        int i;
        state->mode = getbits(state, 1);
        state->windowLength = 32 - getbits(state, 4);
        state->step[0] = (getbits(state, 4) + 1) * 8.0f;
        float stepRatio = getbits(state, 6) * 0.001f + 1.04f;
        for (i = 1; i < 64; ++i) {
            state->step[i] = state->step[i - 1] * stepRatio;
        }
        for (i = 0; i < 12; ++i) {
            state->synthesisHistory[i] = 0.0f;
            state->filterHistory[i] = 0.0f;
        }
        for (i = 0; i < 324; ++i) {
            state->excitationHistory[i] = 0.0f;
        }
    }
}

// Starts with no pending packet and the standard MT packet format.
CMTBLKDecf::CMTBLKDecf() {
    codecVersion = 1;
    bufferedFrames = 0;
    frames = 0;
    bytes = 0;
    predictorSamples[0] = 0;
    predictorSamples[1] = 0;
    resetHeader = 0;
    hasSeedSamples = 0;
}

// Queues compressed data only when the previous packet is exhausted.
int CMTBLKDecf::Feed(void *data, int size, int count) {
    if (!data || frames != 0) {
        return -1;
    }
    frames = count;
    bytes = size;
    bufferedFrames = 0;
    packetData = (unsigned char *)data;
    if (codecVersion == 1) {
        if (*(unsigned char *)data == 0xEE) {
            hasSeedSamples = 1;
        } else {
            hasSeedSamples = 0;
        }
        initmut((unsigned char *)data + 1, &stream, resetHeader);
    } else {
        initmut((unsigned char *)data, &stream, resetHeader);
    }
    return 0;
}

// Captures the bit buffer and decoder position used when starting a new packet segment.
MTFSTATE CMTBLKDecf::GetState() {
    MTFSTATE state;
    state.bits = stream.bits;
    state.resetHeader = resetHeader;
    state.bufferedFrames = bufferedFrames;
    return state;
}

// Restores the saved MT state before feeding another segment.
void CMTBLKDecf::SetState(MTFSTATE *state, int) {
    stream.bits = state->bits;
    resetHeader = state->resetHeader;
    bufferedFrames = state->bufferedFrames;
}

// Selects how the next MT packet is interpreted by Feed.
void CMTBLKDecf::SetCodecVersion(int version) {
    codecVersion = version;
}

}
