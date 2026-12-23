#ifndef RCMP_MADDEC_H
#define RCMP_MADDEC_H

// One code of the MAD format: how many bits it has, and the coefficient that it stands for. The code itself
// is at the top of a 16-bit number.
struct MAD_CODE {
    int mLength;
    int mRunLevel; // How many zeros come first, in the top 6 bits, and the value, in the low 10.
    // The unused word in both coefficient tables has no known role.
    int mUnk08;
    int mCode;
};

extern const unsigned char* maddataptr;
extern unsigned int madshiftreg;
extern int madbitcount;

// The tables are looked up with the next bits of the picture. An entry has the value in its top 10 bits,
// the number of zeros before it in the next 6, and the length of the code in the low byte. The first table
// also has these marks where a length would be. Bits 4 and 5 tell them apart.
enum {
    MAD_CODE_TABLE2 = 0x0F, // The code begins with 9 zeros or more: 8 bits in the second table end it.
    MAD_CODE_TABLE3 = 0x1F, // The code begins with 6 zeros: 8 bits in the third table end it.
    MAD_CODE_ESCAPE = 0x2F, // After 6 bits come 16 with the zeros and the value as they are.
    MAD_CODE_END = 0x3F     // The end of the block, a code of 2 bits.
};

extern int madvlctbl1[512];
extern int madvlctbl2[256];
extern int madvlctbl3[256];
extern volatile int deltatable[64];
extern int madquant[64];

extern "C" int madvlcdecode();

void MAD_decodemacroblock(const unsigned char* oldY, const unsigned char* oldU, const unsigned char* oldV,
                          unsigned char* newY, unsigned char* newU, unsigned char* newV, int stride);
void MAD_initdecode(const unsigned short* data, int frame, int quant);

#endif
