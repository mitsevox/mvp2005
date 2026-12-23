#ifndef RCMP_MADDEC_H
#define RCMP_MADDEC_H

// An entry maps a prefix to a code length and packed coefficient.
struct MAD_CODE {
    int mLength;
    unsigned int mRunLevel;
    // The unused word in both coefficient tables has no known role.
    int mUnk08;
    int mCode;
};

extern const unsigned char* maddataptr;
extern unsigned int madshiftreg;
extern int madbitcount;
extern int madvlctbl1[512];
extern int madvlctbl2[256];
extern int madvlctbl3[256];
extern int madquant[64];

extern "C" int madvlcdecode();

void MAD_initdecode(const unsigned short* data, int frame, int quant);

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
