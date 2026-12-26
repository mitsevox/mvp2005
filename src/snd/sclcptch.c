// Works out the pitch to play a sound at.
#include "snd/cmn/sndcmn.h"

// Both SN maps place this pitch conversion in sclcptch.o. The following split remains provisional.

// An octave in 256 steps: the frequency ratio of each, less one, in 256ths.
unsigned char gPitchScaleTable[256] = {
    0, 1, 2, 2, 3, 4, 4, 5, 6, 7, 7, 8, 9, 9, 10, 11,
    12, 12, 13, 14, 14, 15, 16, 17, 17, 18, 19, 20, 20, 21, 22, 23,
    23, 24, 25, 26, 26, 27, 28, 29, 30, 30, 31, 32, 33, 33, 34, 35,
    36, 37, 37, 38, 39, 40, 41, 41, 42, 43, 44, 45, 45, 46, 47, 48,
    49, 50, 50, 51, 52, 53, 54, 55, 55, 56, 57, 58, 59, 60, 61, 61,
    62, 63, 64, 65, 66, 67, 67, 68, 69, 70, 71, 72, 73, 74, 75, 75,
    76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 86, 87, 88, 89, 90,
    91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106,
    107, 108, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 119, 120, 121, 122,
    123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
    139, 140, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 154, 155, 156,
    157, 158, 159, 160, 161, 163, 164, 165, 166, 167, 168, 169, 171, 172, 173, 174,
    175, 176, 178, 179, 180, 181, 182, 183, 185, 186, 187, 188, 189, 191, 192, 193,
    194, 196, 197, 198, 199, 200, 202, 203, 204, 205, 207, 208, 209, 210, 212, 213,
    214, 216, 217, 218, 219, 221, 222, 223, 225, 226, 227, 229, 230, 231, 232, 234,
    235, 236, 238, 239, 240, 242, 243, 245, 246, 247, 249, 250, 251, 253, 254, 255,
};

// Converts tuning in cents to the mixer's pitch multiplier with twelve fractional bits.
int iSNDdetunetolinear(int detune) {
    int factor = 4096;
    while (detune >= 1200) {
        detune -= 1200;
        factor <<= 1;
    }
    while (detune <= -1200) {
        detune += 1200;
        factor >>= 1;
    }
    int step = (detune * 13981) >> 16;
    if (step < -255) {
        step = -255;
    }
    if (step < 0) {
        factor = (factor * (256 + gPitchScaleTable[256 + step])) >> 9;
    } else {
        factor = (factor * (256 + gPitchScaleTable[step])) >> 8;
    }
    return factor;
}

// Caches the channel detune until a control changes it, then applies the requested pitch.
void iSNDcalcpitch(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->detunepitch == 0) {
        int detune = channel->initialdetune;
        if (channel->bendrange != 0) {
            signed char bend = channel->pbendtable
                ? channel->pbendtable->xlate[channel->pitchbend] : channel->pitchbend;
            detune += ((bend - 64) * channel->bendrange) >> 6;
        }
        if (channel->ppitchlfo) {
            detune += ((channel->ppitchlfo->xlate[channel->curpitchlfoentry] - 64) * channel->pitchlfodepth) >> 6;
        }
        channel->detunepitch = iSNDdetunetolinear(detune);
    }
    channel->finalpitch = (int)((unsigned int)channel->detunepitch * channel->progpitch) >> 12;
}
