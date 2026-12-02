#include "maddec.h"

const unsigned char* maddataptr;
unsigned int madshiftreg;
int madbitcount;

// The DC lookup packs a signed delta in the high bits and its code length in the low byte.
static int deltatable[64];

// Decode a signed DC delta and consume the codeword that produced it.
static int getdelta()
{
    int code = deltatable[madshiftreg >> 26];
    discardbits(code & 0xff);
    return code >> 22;
}
