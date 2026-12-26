// Both SN maps place the seed and generator in srandom.o.
#include "snd/cmn/sndcmn.h"

// The offsets that a new seed is added to.
unsigned int SNDIrandseedorig[6] = {
    0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64,
};
unsigned int SNDIrandseed[6];

// Reseeds the six generator words from their original offsets.
void SNDI_randomseed(unsigned int seed) {
    for (int i = 0; i < 6; ++i) {
        SNDIrandseed[i] = SNDIrandseedorig[i] + seed;
    }
}

// Advances the six-word generator and returns its highest word for sound variation.
unsigned int iSNDrandom() {
    unsigned int sum = SNDIrandseed[5] + SNDIrandseed[4];
    unsigned int carry = sum < SNDIrandseed[5] || sum < SNDIrandseed[4];
    SNDIrandseed[4] = sum;
    unsigned int previous = SNDIrandseed[3];
    sum += previous + carry;
    SNDIrandseed[3] = sum;
    carry = sum < previous;
    previous = SNDIrandseed[2];
    sum += previous + carry;
    SNDIrandseed[2] = sum;
    carry = sum < previous;
    previous = SNDIrandseed[1];
    sum += previous + carry;
    SNDIrandseed[1] = sum;
    sum += SNDIrandseed[0] + (sum < previous);
    SNDIrandseed[0] = sum;

    if (++SNDIrandseed[5] == 0 && ++SNDIrandseed[4] == 0 && ++SNDIrandseed[3] == 0
        && ++SNDIrandseed[2] == 0 && ++SNDIrandseed[1] == 0) {
        sum = ++SNDIrandseed[0];
    }
    return sum;
}
