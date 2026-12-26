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
    unsigned int value = state->bits & gLowBitMasks[count];
    state->bits >>= count;
    state->bitCount -= count;
    if (state->bitCount < 8) {
        state->bits |= *state->nextByte++ << state->bitCount;
        state->bitCount += 8;
    }
    return value;
}

// Advances the compressed stream without keeping the skipped bits.
void discardbits(UTALKSTATE_CODA *state, int count) {
    state->bits >>= count;
    state->bitCount -= count;
    if (state->bitCount < 8) {
        state->bits |= *state->nextByte++ << state->bitCount;
        state->bitCount += 8;
    }
}

// Reads the excitation of a subframe, or every second sample of it when step is 2. The coded form
// has pulses of any height and runs of zeros, the other one only the values -2, 0 and 2.
void readsamples(UTALKSTATE_CODA *state, int pulses, float *out, int step) {
    int i, j;
    if (pulses) {
        int previous = 0;
        for (i = 0; i < kSubframeSamples;) {
            int code = gExcitationCodes[previous][state->bits & 0xFF];
            previous = gExcitationCommands[code].nextState;
            discardbits(state, gExcitationCommands[code].bits);
            if (code > 3) {
                out[i] = gExcitationCommands[code].pulse;
                i += step;
            } else if (code > 1) {
                int count = getbits(state, 6) + 7;
                if (i + step * count > kSubframeSamples) {
                    count = (kSubframeSamples - i) / step;
                }
                for (j = 0; j < count; ++j) {
                    out[i] = 0.0f;
                    i += step;
                }
            } else {
                j = 7;
                while (getbits(state, 1) == 1) {
                    ++j;
                }
                if (getbits(state, 1) == 1) {
                    out[i] = j;
                } else {
                    out[i] = -j;
                }
                i += step;
            }
        }
    } else {
        int length = kSubframeSamples;
        for (j = 0; j < length; j += step) {
            i = state->bits & 3;
            if (i == 1) {
                out[j] = -2.0f;
                discardbits(state, 2);
            } else if (i == 3) {
                out[j] = 2.0f;
                discardbits(state, 2);
            } else {
                out[j] = 0.0f;
                discardbits(state, 1);
            }
        }
    }
}

// Reconstructs the even samples from the three symmetric pairs of neighboring odd samples.
void interpolate(float *samples) {
    for (int i = 0; i < kSubframeSamples; i += 2) {
        samples[i] = (samples[i - 1] + samples[i + 1]) * 0.59738594f
                   + (samples[i - 3] + samples[i + 3]) * -0.11459156f
                   + (samples[i - 5] + samples[i + 5]) * 0.01803268f;
    }
}

// Converts reflection coefficients to the twelve coefficients used by the speech predictor.
void reftolpc(float *reflection, float *lpc) {
    float stage[kCoefficients];
    float impulse[kCoefficients];
    for (int i = kCoefficients - 2; i >= 0; --i) {
        stage[i + 1] = reflection[i];
    }
    stage[0] = 1.0f;

    for (int i = 0; i < kCoefficients; ++i) {
        float prediction = -reflection[kCoefficients - 1] * stage[kCoefficients - 1];
        for (int j = kCoefficients - 2; j >= 0; --j) {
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

// Runs the frame's excitation through the filter that gives it the shape of a voice, twelve samples
// at a time. The last twelve results are kept as a ring that starts anew with each block.
void filter(UTALKSTATE_CODA *state, int start, int blocks) {
    float lpc[kCoefficients];
    float *out = &state->samples[start];
    reftolpc(state->reflection, lpc);
    for (int i = 0; i < blocks; ++i) {
        out[0] = state->filterHistory[11] = out[0]
            + lpc[0] * state->filterHistory[0] + lpc[1] * state->filterHistory[1] + lpc[2] * state->filterHistory[2]
            + lpc[3] * state->filterHistory[3] + lpc[4] * state->filterHistory[4] + lpc[5] * state->filterHistory[5]
            + lpc[6] * state->filterHistory[6] + lpc[7] * state->filterHistory[7] + lpc[8] * state->filterHistory[8]
            + lpc[9] * state->filterHistory[9] + lpc[10] * state->filterHistory[10] + lpc[11] * state->filterHistory[11];
        out[1] = state->filterHistory[10] = out[1]
            + lpc[0] * state->filterHistory[11] + lpc[1] * state->filterHistory[0] + lpc[2] * state->filterHistory[1]
            + lpc[3] * state->filterHistory[2] + lpc[4] * state->filterHistory[3] + lpc[5] * state->filterHistory[4]
            + lpc[6] * state->filterHistory[5] + lpc[7] * state->filterHistory[6] + lpc[8] * state->filterHistory[7]
            + lpc[9] * state->filterHistory[8] + lpc[10] * state->filterHistory[9] + lpc[11] * state->filterHistory[10];
        out[2] = state->filterHistory[9] = out[2]
            + lpc[0] * state->filterHistory[10] + lpc[1] * state->filterHistory[11] + lpc[2] * state->filterHistory[0]
            + lpc[3] * state->filterHistory[1] + lpc[4] * state->filterHistory[2] + lpc[5] * state->filterHistory[3]
            + lpc[6] * state->filterHistory[4] + lpc[7] * state->filterHistory[5] + lpc[8] * state->filterHistory[6]
            + lpc[9] * state->filterHistory[7] + lpc[10] * state->filterHistory[8] + lpc[11] * state->filterHistory[9];
        out[3] = state->filterHistory[8] = out[3]
            + lpc[0] * state->filterHistory[9] + lpc[1] * state->filterHistory[10] + lpc[2] * state->filterHistory[11]
            + lpc[3] * state->filterHistory[0] + lpc[4] * state->filterHistory[1] + lpc[5] * state->filterHistory[2]
            + lpc[6] * state->filterHistory[3] + lpc[7] * state->filterHistory[4] + lpc[8] * state->filterHistory[5]
            + lpc[9] * state->filterHistory[6] + lpc[10] * state->filterHistory[7] + lpc[11] * state->filterHistory[8];
        out[4] = state->filterHistory[7] = out[4]
            + lpc[0] * state->filterHistory[8] + lpc[1] * state->filterHistory[9] + lpc[2] * state->filterHistory[10]
            + lpc[3] * state->filterHistory[11] + lpc[4] * state->filterHistory[0] + lpc[5] * state->filterHistory[1]
            + lpc[6] * state->filterHistory[2] + lpc[7] * state->filterHistory[3] + lpc[8] * state->filterHistory[4]
            + lpc[9] * state->filterHistory[5] + lpc[10] * state->filterHistory[6] + lpc[11] * state->filterHistory[7];
        out[5] = state->filterHistory[6] = out[5]
            + lpc[0] * state->filterHistory[7] + lpc[1] * state->filterHistory[8] + lpc[2] * state->filterHistory[9]
            + lpc[3] * state->filterHistory[10] + lpc[4] * state->filterHistory[11] + lpc[5] * state->filterHistory[0]
            + lpc[6] * state->filterHistory[1] + lpc[7] * state->filterHistory[2] + lpc[8] * state->filterHistory[3]
            + lpc[9] * state->filterHistory[4] + lpc[10] * state->filterHistory[5] + lpc[11] * state->filterHistory[6];
        out[6] = state->filterHistory[5] = out[6]
            + lpc[0] * state->filterHistory[6] + lpc[1] * state->filterHistory[7] + lpc[2] * state->filterHistory[8]
            + lpc[3] * state->filterHistory[9] + lpc[4] * state->filterHistory[10] + lpc[5] * state->filterHistory[11]
            + lpc[6] * state->filterHistory[0] + lpc[7] * state->filterHistory[1] + lpc[8] * state->filterHistory[2]
            + lpc[9] * state->filterHistory[3] + lpc[10] * state->filterHistory[4] + lpc[11] * state->filterHistory[5];
        out[7] = state->filterHistory[4] = out[7]
            + lpc[0] * state->filterHistory[5] + lpc[1] * state->filterHistory[6] + lpc[2] * state->filterHistory[7]
            + lpc[3] * state->filterHistory[8] + lpc[4] * state->filterHistory[9] + lpc[5] * state->filterHistory[10]
            + lpc[6] * state->filterHistory[11] + lpc[7] * state->filterHistory[0] + lpc[8] * state->filterHistory[1]
            + lpc[9] * state->filterHistory[2] + lpc[10] * state->filterHistory[3] + lpc[11] * state->filterHistory[4];
        out[8] = state->filterHistory[3] = out[8]
            + lpc[0] * state->filterHistory[4] + lpc[1] * state->filterHistory[5] + lpc[2] * state->filterHistory[6]
            + lpc[3] * state->filterHistory[7] + lpc[4] * state->filterHistory[8] + lpc[5] * state->filterHistory[9]
            + lpc[6] * state->filterHistory[10] + lpc[7] * state->filterHistory[11] + lpc[8] * state->filterHistory[0]
            + lpc[9] * state->filterHistory[1] + lpc[10] * state->filterHistory[2] + lpc[11] * state->filterHistory[3];
        out[9] = state->filterHistory[2] = out[9]
            + lpc[0] * state->filterHistory[3] + lpc[1] * state->filterHistory[4] + lpc[2] * state->filterHistory[5]
            + lpc[3] * state->filterHistory[6] + lpc[4] * state->filterHistory[7] + lpc[5] * state->filterHistory[8]
            + lpc[6] * state->filterHistory[9] + lpc[7] * state->filterHistory[10] + lpc[8] * state->filterHistory[11]
            + lpc[9] * state->filterHistory[0] + lpc[10] * state->filterHistory[1] + lpc[11] * state->filterHistory[2];
        out[10] = state->filterHistory[1] = out[10]
            + lpc[0] * state->filterHistory[2] + lpc[1] * state->filterHistory[3] + lpc[2] * state->filterHistory[4]
            + lpc[3] * state->filterHistory[5] + lpc[4] * state->filterHistory[6] + lpc[5] * state->filterHistory[7]
            + lpc[6] * state->filterHistory[8] + lpc[7] * state->filterHistory[9] + lpc[8] * state->filterHistory[10]
            + lpc[9] * state->filterHistory[11] + lpc[10] * state->filterHistory[0] + lpc[11] * state->filterHistory[1];
        out[11] = state->filterHistory[0] = out[11]
            + lpc[0] * state->filterHistory[1] + lpc[1] * state->filterHistory[2] + lpc[2] * state->filterHistory[3]
            + lpc[3] * state->filterHistory[4] + lpc[4] * state->filterHistory[5] + lpc[5] * state->filterHistory[6]
            + lpc[6] * state->filterHistory[7] + lpc[7] * state->filterHistory[8] + lpc[8] * state->filterHistory[9]
            + lpc[9] * state->filterHistory[10] + lpc[10] * state->filterHistory[11] + lpc[11] * state->filterHistory[0];
        out += kCoefficients;
    }
}

// Primes the bit reader, and rebuilds the predictor state when the packet has a fresh header.
void CMTBLKDecf::initmut(unsigned char *data, UTALKSTATE_CODA *state, int reset) {
    state->nextByte = ++data;
    state->bitCount = 8;
    state->bits = data[-1];
    if (reset) {
        int i;
        state->halfBandwidth = getbits(state, 1);
        state->pulseThreshold = 32 - getbits(state, 4);
        state->step[0] = (getbits(state, 4) + 1) * 8.0f;
        float stepRatio = getbits(state, 6) * 0.001f + 1.04f;
        for (i = 1; i < 64; ++i) {
            state->step[i] = state->step[i - 1] * stepRatio;
        }
        for (i = 0; i < kCoefficients; ++i) {
            state->reflection[i] = 0.0f;
            state->filterHistory[i] = 0.0f;
        }
        for (i = 0; i < 3 * kSubframeSamples; ++i) {
            state->excitationHistory[i] = 0.0f;
        }
    }
}

// Decodes one frame of 432 samples: the frame's twelve reflection coefficients, then the
// excitation of its four subframes, which is run through the filter.
void decodemut(UTALKSTATE_CODA *state) {
    float excitation[5 + kSubframeSamples + 5];
    float change[kCoefficients];
    int i;
    int first = getbits(state, 6);
    change[0] = (gReflectionCoefficients[first] - state->reflection[0]) * 0.25f;
    int pulses = first < state->pulseThreshold;
    for (i = 1; i < 4; ++i) {
        change[i] = (gReflectionCoefficients[getbits(state, 6)] - state->reflection[i]) * 0.25f;
    }
    for (i = 4; i < kCoefficients; ++i) {
        change[i] = (gReflectionCoefficients[getbits(state, 5) + 16] - state->reflection[i]) * 0.25f;
    }
    for (int block = 0; block < 4; ++block) {
        int pitch = (block + 2) * kSubframeSamples - getbits(state, 8);
        float pitchGain = getbits(state, 4) * (1.0f / 15.0f);
        float gain = state->step[getbits(state, 6)];
        if (!state->halfBandwidth) {
            readsamples(state, pulses, &excitation[5], 1);
        } else {
            int phase = getbits(state, 1);
            int zeros = getbits(state, 1);
            readsamples(state, pulses, &excitation[5 + phase], 2);
            if (zeros) {
                for (i = 0; i < kSubframeSamples; i += 2) {
                    excitation[5 + i - (phase - 1)] = 0.0f;
                }
            } else {
                for (i = 0; i < 5; ++i) {
                    excitation[i] = 0.0f;
                }
                for (i = 5 + kSubframeSamples; i < 5 + kSubframeSamples + 5; ++i) {
                    excitation[i] = 0.0f;
                }
                interpolate(&excitation[5] - (phase - 1));
                gain *= 0.5f;
            }
        }
        int start = block * kSubframeSamples;
        for (i = 0; i < kSubframeSamples; ++i) {
            state->samples[start + i] = pitchGain * state->excitationHistory[pitch + i] + gain * excitation[5 + i];
        }
    }
    gDecoderMemCpy(state->excitationHistory, &state->samples[kSubframeSamples], sizeof(state->excitationHistory));
    for (i = 0; i < kCoefficients; ++i) {
        state->reflection[i] += change[i];
    }
    filter(state, 0, 1);
    for (i = 0; i < kCoefficients; ++i) {
        state->reflection[i] += change[i];
    }
    filter(state, kCoefficients, 1);
    for (i = 0; i < kCoefficients; ++i) {
        state->reflection[i] += change[i];
    }
    filter(state, 2 * kCoefficients, 1);
    for (i = 0; i < kCoefficients; ++i) {
        state->reflection[i] += change[i];
    }
    filter(state, 3 * kCoefficients, 33);
}

// Starts with no pending packet and the standard MT packet format.
CMTBLKDecf::CMTBLKDecf() {
    codecVersion = 1;
    bufferedFrames = 0;
    frames = 0;
    bytes = 0;
    seedCount = 0;
    seedStart = 0;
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

// Copies a number of a packet byte by byte, because it may stand at an odd address.
static inline void readshort(short *value, const unsigned char *data) {
    unsigned char *bytes = (unsigned char *)value;
    bytes[0] = data[0];
    bytes[1] = data[1];
}

// Writes the next samples of the packet to the output, up to count, and returns how many. Frames
// are decoded as they are needed.
int CMTBLKDecf::Decode(float **out, int count) {
    int length = bufferedFrames;
    if (!frames) {
        return 0;
    }
    int total = frames;
    output = *out;
    if (total > count) {
        total = count;
    }
    int left = total;
    while (left > 0) {
        if (left < length) {
            length = left;
        }
        gDecoderMemCpy(output, &stream.samples[kFrameSamples - bufferedFrames], length * sizeof(float));
        left -= length;
        output += length;
        bufferedFrames -= length;
        if (left > 0) {
            decodemut(&stream);
            bufferedFrames = kFrameSamples;
            length = kFrameSamples;
            if (codecVersion == 1) {
                unsigned char *seed = packetData = stream.nextByte - 1;
                if (hasSeedSamples) {
                    readshort(&seedStart, seed);
                    seed += 2;
                    readshort(&seedCount, seed);
                    seed += 2;
                    packetData = packetData + seedCount * 2 + 4;
                    stream.nextByte = packetData + 1;
                    float *sample = &stream.samples[seedStart];
                    for (short i = 0; i < seedCount; ++i) {
                        short value;
                        readshort(&value, seed);
                        seed += 2;
                        *sample++ = value;
                    }
                    hasSeedSamples = 0;
                }
                if (*packetData == 0xEE) {
                    hasSeedSamples = 1;
                }
                stream.bitCount = 8;
                stream.bits = stream.nextByte[0];
                ++stream.nextByte;
            }
        }
    }
    frames -= total;
    return total;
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
