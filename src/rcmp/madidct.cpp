// GoldenEye names both transform passes here and the UEFA map anchors idctcompute.
// The next retail function at 0x803912F8 has unresolved ownership.
#include "madidct.h"
#include "realcore/realmath.h"

// Cosines of parts of half a circle, with 16 bits of fraction.
enum {
    COS_1_4 = 0xB505,
    COS_3_8 = 0x61F8,
    COS_1_8_LESS_3_8 = 0x8A8C,
    COS_1_8_PLUS_3_8 = 0x14E7B
};

int idctinput[64];
static int work[64];

// Transform one column, with a constant result when the AC coefficients are all zero.
// Here and in IdctRow a variable takes a later result once its first value is used up: odd1 becomes the
// product that two others share and then even0 - even2, and even2 becomes even4 - even6.
extern "C" void IdctColumn(const int* input, int* output)
{
    if (!(input[1] | input[2] | input[3] | input[4] | input[5] | input[6] | input[7])) {
        output[0] = input[0];
        output[8] = input[0];
        output[16] = input[0];
        output[24] = input[0];
        output[32] = input[0];
        output[40] = input[0];
        output[48] = input[0];
        output[56] = input[0];
        return;
    }

    int odd3 = input[5] - input[3];
    int odd5 = input[5] + input[3];
    int odd1 = input[1] + input[7];
    int odd7 = input[1] - input[7];

    int middle = odd1 - odd5;
    odd5 += odd1;
    odd1 = fixedmult(odd3 + odd7, COS_3_8);
    odd3 = fixedmult(odd3, COS_1_8_LESS_3_8) + odd1;
    middle = fixedmult(middle, COS_1_4);
    odd7 = fixedmult(odd7, COS_1_8_PLUS_3_8) - odd1;

    int even0 = input[0] + input[4];
    int even4 = input[0] - input[4];
    int even6 = fixedmult(input[2] - input[6], COS_1_4);
    odd5 += odd7;
    odd7 += middle;
    middle += odd3;

    int even2 = input[2] + input[6] + even6;
    odd1 = even0 - even2;
    even0 += even2;
    even2 = even4 - even6;
    even4 += even6;

    output[0] = even0 + odd5;
    output[8] = even4 + odd7;
    output[8 * 2] = even2 + middle;
    output[8 * 3] = odd1 + odd3;
    output[8 * 4] = odd1 - odd3;
    output[8 * 5] = even2 - middle;
    output[8 * 6] = even4 - odd7;
    output[8 * 7] = even0 - odd5;
}

// Transform one row of the intermediate block into fixed-point samples.
extern "C" void IdctRow(const int* input, int* output)
{
    int odd3 = input[5] - input[3];
    int odd5 = input[5] + input[3];
    int odd1 = input[1] + input[7];
    int odd7 = input[1] - input[7];

    int middle = odd1 - odd5;
    odd5 += odd1;
    odd1 = fixedmult(odd3 + odd7, COS_3_8);
    odd3 = fixedmult(odd3, COS_1_8_LESS_3_8) + odd1;
    middle = fixedmult(middle, COS_1_4);
    odd7 = fixedmult(odd7, COS_1_8_PLUS_3_8) - odd1;

    int even0 = input[0] + input[4];
    int even4 = input[0] - input[4];
    int even6 = fixedmult(input[2] - input[6], COS_1_4);
    odd5 += odd7;
    odd7 += middle;
    middle += odd3;

    int even2 = input[2] + input[6] + even6;
    odd1 = even0 - even2;
    even0 += even2;
    even2 = even4 - even6;
    even4 += even6;

    output[0] = even0 + odd5;
    output[1] = even4 + odd7;
    output[2] = even2 + middle;
    output[3] = odd1 + odd3;
    output[4] = odd1 - odd3;
    output[5] = even2 - middle;
    output[6] = even4 - odd7;
    output[7] = even0 - odd5;
}

// Transform an 8 by 8 block whose coefficients are stored by column.
extern "C" void idctcompute(int* samples, int stride)
{
    IdctColumn(idctinput, work);
    IdctColumn(idctinput + 8, work + 1);
    IdctColumn(idctinput + 16, work + 2);
    IdctColumn(idctinput + 24, work + 3);
    IdctColumn(idctinput + 32, work + 4);
    IdctColumn(idctinput + 40, work + 5);
    IdctColumn(idctinput + 48, work + 6);
    IdctColumn(idctinput + 56, work + 7);

    IdctRow(work, samples);
    IdctRow(work + 8, samples + stride);
    IdctRow(work + 16, samples + 2 * stride);
    IdctRow(work + 24, samples + 3 * stride);
    IdctRow(work + 32, samples + 4 * stride);
    IdctRow(work + 40, samples + 5 * stride);
    IdctRow(work + 48, samples + 6 * stride);
    IdctRow(work + 56, samples + 7 * stride);
}
