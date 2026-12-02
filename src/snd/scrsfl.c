// Both SN maps place the linear interpolator in scrsfl.o. The next unit's start is provisional.
#include "snd/cmn/sndfilter.h"

// Forms each mixer sample between its two source neighbors and carries fractional phase forward.
extern "C" void rsflc(int count, float *input, float *output, int *position,
                      unsigned int *phase, unsigned int stepHigh, unsigned int stepLow) {
    *phase >>= 16;
    unsigned int step = (stepHigh << 16) | (stepLow >> 16);
    for (int i = 0; i < count; ++i) {
        float fraction = *phase * 0.000015258f;
        int pos = *position;
        output[i] = input[pos] + fraction * (input[pos + 1] - input[pos]);
        *phase += step;
        *position += *phase >> 16;
        *phase &= 0xFFFF;
    }
    *phase <<= 16;
}
