#include "vputil.h"

// The routines that build and move blocks, set by UtilMachineSpecificConfig for the processor.
void (*ReconIntra)(short *, unsigned char *, const short *, int);
void (*ReconInter)(short *, unsigned char *, const unsigned char *, const short *, int);
void (*ReconInterHalfPixel2)(short *, unsigned char *, const unsigned char *, const unsigned char *,
                             const short *, int);
void (*gUnusedRoutine)(void); // nothing sets or calls it
void (*ClearSysState)(void);
void (*ReconBlock)(const short *, const short *, unsigned char *, int);
void (*SubtractBlock)(const unsigned char *, short *, int);
void (*UnpackBlock)(const unsigned char *, short *, int);
void (*AverageBlock)(const unsigned char *, const unsigned char *, short *, int);
void (*CopyBlock)(const unsigned char *, unsigned char *, int);
void (*Copy12x12)(const unsigned char *, unsigned char *, int, int);
void (*FilterBlockBil_8)(const unsigned char *, const unsigned char *, unsigned char *, int,
                         unsigned int, unsigned int);
void (*FilterBlock)(const unsigned char *, const unsigned char *, short *, int, unsigned int,
                    unsigned int, int);

// Four weights for each fractional eighth of a pixel.
int BicubicFilters[8][4] = {
    {0, 128, 0, 0},
    {-4, 118, 16, -2},
    {-7, 106, 34, -5},
    {-8, 90, 53, -7},
    {-8, 72, 72, -8},
    {-7, 53, 90, -8},
    {-5, 34, 106, -7},
    {-2, 16, 118, -4},
};

// Two weights for each fractional eighth of a pixel.
int BilinearFilters[8][2] = {
    {128, 0},
    {112, 16},
    {96, 32},
    {80, 48},
    {64, 64},
    {48, 80},
    {32, 96},
    {16, 112},
};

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

// Predict a block at a fractional location along one axis.
void FilterBlock1d(const unsigned char *source, short *dest, int pitch, int step,
                   unsigned int height, unsigned int width, const int *filter)
{
    unsigned int x, y;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            int sample = (source[-step] * filter[0] + source[0] * filter[1]
                          + source[step] * filter[2] + source[2 * step] * filter[3] + 64) >> 7;
            if (sample < 0)
                sample = 0;
            else if (sample > 255)
                sample = 255;
            dest[x] = sample;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}

// Keep the first four-tap pass in word samples for the perpendicular pass.
void FilterBlock2dFirstPass(const unsigned char *source, int *dest, int pitch, int step,
                            unsigned int height, unsigned int width, const int *filter)
{
    unsigned int x, y;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            int sample = (source[-step] * filter[0] + source[0] * filter[1]
                          + source[step] * filter[2] + source[2 * step] * filter[3] + 64) >> 7;
            if (sample < 0)
                sample = 0;
            else if (sample > 255)
                sample = 255;
            dest[x] = sample;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}

// Finish the four-tap predictor with saturated halfword samples.
void FilterBlock2dSecondPass(const int *source, short *dest, int pitch, int step,
                             unsigned int height, unsigned int width, const int *filter)
{
    unsigned int x, y;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            int sample = (source[-step] * filter[0] + source[0] * filter[1]
                          + source[step] * filter[2] + source[2 * step] * filter[3] + 64) >> 7;
            if (sample < 0)
                sample = 0;
            else if (sample > 255)
                sample = 255;
            dest[x] = sample;
            ++source;
        }
        source += pitch - (int)width;
        dest += width;
    }
}

// Shared storage for up to eleven rows of eight intermediate word samples.
int lbl_8069C340[11 * 8];
// The inverse transform for each number of coefficients a block can have, in two sets.
VP6_IDCT idct[65];
VP6_IDCT idctc[65];

// The first four-tap pass includes the three extra scanlines needed by the next pass.
void FilterBlock2d(const unsigned char *source, short *dest, int pitch,
                   const int *horizontal, const int *vertical)
{
    FilterBlock2dFirstPass(source - pitch, lbl_8069C340, pitch, 1, 11, 8, horizontal);
    FilterBlock2dSecondPass(lbl_8069C340 + 8, dest, 8, 8, 8, 8, vertical);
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

// The first bilinear pass saves one extra scanline for the next pass.
void FilterBlock2dBil_8(const unsigned char *source, unsigned char *dest, int pitch,
                       const int *horizontal, const int *vertical)
{
    FilterBlock2dBil_FirstPass(source, lbl_8069C340, pitch, 1, 9, 8, horizontal);
    FilterBlock2dBil_SecondPass_8(lbl_8069C340, dest, 8, 8, 8, 8, vertical);
}

// Choose the bilinear direction from the spacing of the two reference pointers.
void FilterBlockBil_8_C(const unsigned char *first, const unsigned char *second,
                        unsigned char *dest, int pitch, unsigned int x, unsigned int y)
{
    int offset = second - first;
    if (offset < 0) {
        const unsigned char *swap = first;
        first = second;
        second = swap;
        offset = second - first;
    }
    if (offset == 1)
        FilterBlock1dBil_8(first, dest, pitch, 1, 8, 8, BilinearFilters[x]);
    else if (offset == pitch)
        FilterBlock1dBil_8(first, dest, pitch, pitch, 8, 8, BilinearFilters[y]);
    else if (offset == pitch - 1)
        FilterBlock2dBil_8(first - 1, dest, pitch, BilinearFilters[x], BilinearFilters[y]);
    else if (offset == pitch + 1)
        FilterBlock2dBil_8(first, dest, pitch, BilinearFilters[x], BilinearFilters[y]);
}
