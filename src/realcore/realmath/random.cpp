// Both related SN maps place the generator and its six-word initialized state in random.cpp.
// The tail is provisional because the related games also link seedrandom.
#include "realcore/realmath/random.h"

static unsigned int seed[6] = {
    0xF22D0E56, 0x883126E9, 0xC624DD2F, 0x0702C49C, 0x9E353F7D, 0x6FDF3B64
};

// Supplies an unsigned sample for range selection and advances the six-word state.
extern "C" unsigned int random() {
    unsigned int sum = seed[5] + seed[4];
    unsigned int carry = sum < seed[5] || sum < seed[4];

    seed[4] = sum;
    sum = sum + seed[3] + carry;
    carry = sum < seed[3];

    seed[3] = sum;
    sum = sum + seed[2] + carry;
    carry = sum < seed[2];

    seed[2] = sum;
    sum = sum + seed[1] + carry;
    carry = sum < seed[1];

    seed[1] = sum;
    sum = sum + seed[0] + carry;
    seed[0] = sum;

    if (++seed[5] == 0 && ++seed[4] == 0 && ++seed[3] == 0 && ++seed[2] == 0 && ++seed[1] == 0) {
        sum = ++seed[0];
    }
    return sum;
}
