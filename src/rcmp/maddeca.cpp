#include "maddec.h"
#include "madidct.h"

#include <string.h>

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

// Decode the VLC run and level pairs into one block of scaled coefficients.
extern "C" int madvlcdecode()
{
    idctinput[0] = ((int)madshiftreg >> 24) * madquant[0];
    discardbits(8);
    memset(idctinput + 1, 0, 63 * sizeof(int));

    int coefficient = 1;
    for (;;) {
        int code = madvlctbl1[madshiftreg >> 23];
        int bits = code & 0xff;
        if (bits > 9) {
            if (!(code & 0x20)) {
                if (!(code & 0x10)) {
                    discardbits(9);
                    code = madvlctbl2[madshiftreg >> 24];
                } else {
                    discardbits(6);
                    code = madvlctbl3[madshiftreg >> 24];
                }
                bits = code & 0xff;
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
        int index = zigzag[coefficient++];
        idctinput[index] = (code >> 22) * madquant[index];
    }
}
