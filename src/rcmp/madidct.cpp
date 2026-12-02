// GoldenEye names both transform passes here and the UEFA map anchors idctcompute.
// The next retail function at 0x803912F8 has unresolved ownership.
#include "madidct.h"
#include "realcore/realmath.h"

int idctinput[64];
static int work[64];

// Transform one column, with a constant result when the AC coefficients are all zero.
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

    int oddDifference1 = input[5] - input[3];
    int oddSum1 = input[5] + input[3];
    int oddDifference0 = input[1] - input[7];
    int oddSum0 = input[1] + input[7];

    int difference = oddSum0 - oddSum1;
    int common = fixedmult(oddDifference0 + oddDifference1, 0x61f8);
    int sum = oddSum1 + oddSum0;
    oddDifference1 = fixedmult(oddDifference1, 0x8a8c) + common;
    difference = fixedmult(difference, 0xb505);
    oddDifference0 = fixedmult(oddDifference0, 0x14e7b) - common;

    int evenDifference = input[0] - input[4];
    int evenSum = input[0] + input[4];
    int rotation = fixedmult(input[2] - input[6], 0xb505);
    sum += oddDifference0;
    oddDifference0 += difference;
    difference += oddDifference1;

    int evenPair = input[2] + input[6] + rotation;
    int even0 = evenSum + evenPair;
    int even3 = evenSum - evenPair;
    int even1 = evenDifference + rotation;
    int even2 = evenDifference - rotation;

    output[8 * 7] = even0 - sum;
    output[0] = even0 + sum;
    output[8 * 1] = even1 + oddDifference0;
    output[8 * 2] = even2 + difference;
    output[8 * 3] = even3 + oddDifference1;
    output[8 * 4] = even3 - oddDifference1;
    output[8 * 5] = even2 - difference;
    output[8 * 6] = even1 - oddDifference0;
}

// Transform one row of the intermediate block into fixed-point samples.
extern "C" void IdctRow(const int* input, int* output)
{
    int oddDifference1 = input[5] - input[3];
    int oddSum1 = input[5] + input[3];
    int oddDifference0 = input[1] - input[7];
    int oddSum0 = input[1] + input[7];

    int difference = oddSum0 - oddSum1;
    int common = fixedmult(oddDifference0 + oddDifference1, 0x61f8);
    int sum = oddSum1 + oddSum0;
    oddDifference1 = fixedmult(oddDifference1, 0x8a8c) + common;
    difference = fixedmult(difference, 0xb505);
    oddDifference0 = fixedmult(oddDifference0, 0x14e7b) - common;

    int evenDifference = input[0] - input[4];
    int evenSum = input[0] + input[4];
    int rotation = fixedmult(input[2] - input[6], 0xb505);
    sum += oddDifference0;
    oddDifference0 += difference;
    difference += oddDifference1;

    int evenPair = input[2] + input[6] + rotation;
    int even0 = evenSum + evenPair;
    int even3 = evenSum - evenPair;
    int even1 = evenDifference + rotation;
    int even2 = evenDifference - rotation;

    output[7] = even0 - sum;
    output[0] = even0 + sum;
    output[1] = even1 + oddDifference0;
    output[2] = even2 + difference;
    output[3] = even3 + oddDifference1;
    output[4] = even3 - oddDifference1;
    output[5] = even2 - difference;
    output[6] = even1 - oddDifference0;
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
