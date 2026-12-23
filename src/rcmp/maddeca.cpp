#include "maddec.h"
#include "madidct.h"

// Convert the coded coefficient order into the IDCT's column order.
static const int zigzag[64] = {
     0,  8,  1,  2,  9, 16, 24, 17,
    10,  3,  4, 11, 18, 25, 32, 40,
    33, 26, 19, 12,  5,  6, 13, 20,
    27, 34, 41, 48, 56, 49, 42, 35,
    28, 21, 14,  7, 15, 22, 29, 36,
    43, 50, 57, 58, 51, 44, 37, 30,
    23, 31, 38, 45, 52, 59, 60, 53,
    46, 39, 47, 54, 61, 62, 55, 63,
};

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

// Read one block of coefficients, each multiplied by its step. The first is a plain byte. The others are
// codes for some zeros and the value after them. Returns how many places were used, so 1 is a block of one
// colour.
extern "C" int madvlcdecode()
{
    int* coefficients = idctinput;
    coefficients[0] = ((int)madshiftreg >> 24) * madquant[0];
    discardbits(8);
    for (int i = 1; i < 64; i += 7) {
        coefficients[i] = 0;
        coefficients[i + 1] = 0;
        coefficients[i + 2] = 0;
        coefficients[i + 3] = 0;
        coefficients[i + 4] = 0;
        coefficients[i + 5] = 0;
        coefficients[i + 6] = 0;
    }

    int coefficient = 1;
    for (;;) {
        int code = madvlctbl1[madshiftreg >> 23];
        int bits = code & 0xff;
        if (bits > 9) {
            // One of the marks in place of a length.
            if (!(code & 0x20)) {
                if (!(code & 0x10)) {
                    discardbits(9);
                    code = madvlctbl2[madshiftreg >> 24];
                    bits = code & 0xff;
                } else {
                    discardbits(6);
                    code = madvlctbl3[madshiftreg >> 24];
                    bits = code & 0xff;
                }
            } else if (code & 0x10) {
                discardbits(2);
                return coefficient;
            } else {
                discardbits(6);
                code = madshiftreg;
                bits = 16;
            }
        }

        discardbits(bits);
        coefficient += (code >> 16) & 0x3f;
        idctinput[zigzag[coefficient]] = (code >> 22) * madquant[zigzag[coefficient]];
        ++coefficient;
    }
}
