#include "vputil.h"

// The generic routines leave no processor state to restore.
void ClearSysState_C(void)
{
}

// Form a tightly packed 8x8 predictor from two reference blocks.
void AverageBlock_C(const unsigned char *first, const unsigned char *second, short *average, int pitch)
{
    int row;
    for (row = 0; row < 8; ++row) {
        average[0] = (first[0] + second[0]) >> 1;
        average[1] = (first[1] + second[1]) >> 1;
        average[2] = (first[2] + second[2]) >> 1;
        average[3] = (first[3] + second[3]) >> 1;
        average[4] = (first[4] + second[4]) >> 1;
        average[5] = (first[5] + second[5]) >> 1;
        average[6] = (first[6] + second[6]) >> 1;
        average[7] = (first[7] + second[7]) >> 1;
        first += pitch;
        second += pitch;
        average += 8;
    }
}

// Replace the prediction block with signed residuals.
void SubtractBlock_C(const unsigned char *source, short *difference, int pitch)
{
    int row;
    for (row = 0; row < 8; ++row) {
        difference[0] = source[0] - difference[0];
        difference[1] = source[1] - difference[1];
        difference[2] = source[2] - difference[2];
        difference[3] = source[3] - difference[3];
        difference[4] = source[4] - difference[4];
        difference[5] = source[5] - difference[5];
        difference[6] = source[6] - difference[6];
        difference[7] = source[7] - difference[7];
        source += pitch;
        difference += 8;
    }
}

// Copy an 8x8 block with word-aligned rows and a shared picture stride.
void CopyBlock_C(const unsigned char *source, unsigned char *dest, int pitch)
{
    int row;
    for (row = 0; row < 8; ++row) {
        ((unsigned int *)dest)[0] = ((const unsigned int *)source)[0];
        ((unsigned int *)dest)[1] = ((const unsigned int *)source)[1];
        source += pitch;
        dest += pitch;
    }
}

// Copy the surrounding samples into a block filter's working area.
void Copy12x12_C(const unsigned char *source, unsigned char *dest, int srcPitch, int dstPitch)
{
    int row;
    for (row = 0; row < 12; ++row) {
        dest[0] = source[0];
        dest[1] = source[1];
        dest[2] = source[2];
        dest[3] = source[3];
        dest[4] = source[4];
        dest[5] = source[5];
        dest[6] = source[6];
        dest[7] = source[7];
        dest[8] = source[8];
        dest[9] = source[9];
        dest[10] = source[10];
        dest[11] = source[11];
        source += srcPitch;
        dest += dstPitch;
    }
}

// Set up inverse-transform constants and install the platform's block routines.
void InitVPUtil(void)
{
    fillidctconstants();
    UtilMachineSpecificConfig();
}

// Keep the first bilinear pass in word samples for the second pass.
void FilterBlock2dBil_FirstPass(const unsigned char *source, int *dest, int pitch, int step,
                                unsigned int height, unsigned int width, const int *filter)
{
    unsigned int y, x;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            dest[x] = (source[0] * filter[0] + source[step] * filter[1] + 64) >> 7;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}

// Filter a fractional-pixel position along one axis into byte samples.
void FilterBlock1dBil_8(const unsigned char *source, unsigned char *dest, int pitch, int step,
                       unsigned int height, unsigned int width, const int *filter)
{
    unsigned int y, x;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            dest[x] = (source[0] * filter[0] + source[step] * filter[1] + 64) >> 7;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}

// Finish the perpendicular bilinear pass and write the final byte predictor.
void FilterBlock2dBil_SecondPass_8(const int *source, unsigned char *dest, int pitch, int step,
                                   unsigned int height, unsigned int width, const int *filter)
{
    unsigned int y, x;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            dest[x] = (source[0] * filter[0] + source[step] * filter[1] + 64) >> 7;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}
