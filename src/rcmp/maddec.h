#ifndef RCMP_MADDEC_H
#define RCMP_MADDEC_H

extern const unsigned char* maddataptr;
extern unsigned int madshiftreg;
extern int madbitcount;

// Consume bits from the top of the register, keeping the next 16 bits available.
static void discardbits(int bits)
{
    madshiftreg <<= bits;
    madbitcount -= bits;
    if (madbitcount < 16) {
        unsigned int nextWord = (maddataptr[1] << 8) | maddataptr[0];
        madshiftreg |= nextWord << (16 - madbitcount);
        madbitcount += 16;
        maddataptr += 2;
    }
}

#endif
