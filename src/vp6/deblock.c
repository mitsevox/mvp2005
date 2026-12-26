#include "deblock.h"
#include "loopfilter.h"
#include <string.h>

// The scales of the postprocessor's filters by quantizer level: luma, chroma, and the one of the
// early versions. Then the deblocking limits of the stream's version.
const int *DCQuantScaleV2;
const int *DCQuantScaleUV;
const int *DCQuantScaleV1;
const int *DeblockLimitValuesV2;

// The limits for streams up to version 4.
int DeblockLimitValuesVp4[64] = {
    30, 25, 20, 20, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
};

// The limits for version 5.
int DeblockLimitValuesVp5[64] = {
    15, 15, 15, 15, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 3,
    3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0,
};

// The limits for version 6 and later.
int DeblockLimitValuesVp6[64] = {
    15, 15, 15, 15, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 3,
    3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0,
};

// Average the flat pixels on both sides of an edge, each output leaning toward its own side.
#define SMOOTH_FLAT_EDGE(step, step2, step3, step4, step5)                                          \
    before = abs(from[-step4] - from[-step5]) < quantizer ? from[-step5] : from[-step4];            \
    after = abs(from[step3] - from[step4]) < quantizer ? from[step4] : from[step3];                 \
    sum = before + before + before + x[1] + x[2] + x[3] + x[4] + 4;                                 \
    to[-step4] = (((sum + x[1]) << 1) - (x[4] - x[5])) >> 4;                                        \
    sum += x[5] - before;                                                                           \
    to[-step3] = (((sum + x[2]) << 1) - (x[5] - x[6])) >> 4;                                        \
    sum += x[6] - before;                                                                           \
    to[-step2] = (((sum + x[3]) << 1) - (x[6] - x[7])) >> 4;                                        \
    sum += x[7] - before;                                                                           \
    to[-step] = (((sum + x[4]) << 1) + before - x[1] - (x[7] - x[8])) >> 4;                         \
    sum += x[8] - x[1];                                                                             \
    to[0] = (((sum + x[5]) << 1) + (x[1] - x[2]) - x[8] + after) >> 4;                              \
    sum += after - x[2];                                                                            \
    to[step] = (((sum + x[6]) << 1) + (x[2] - x[3])) >> 4;                                          \
    sum += after - x[3];                                                                            \
    to[step2] = (((sum + x[7]) << 1) + (x[3] - x[4])) >> 4;                                         \
    sum += after - x[4];                                                                            \
    to[step3] = (((sum + x[8]) << 1) + (x[4] - x[5])) >> 4

// Average the flat pixels on both sides of an edge over a sliding window of eight.
#define SMOOTH_FLAT_EDGE_NEW(step, step2, step3, step4)                                             \
    before = x[0];                                                                                  \
    after = x[9];                                                                                   \
    sum = before + before + before + x[1] + x[2] + x[3] + x[4] + 4;                                 \
    to[-step4] = (sum + x[1]) >> 3;                                                                 \
    sum += x[5] - before;                                                                           \
    to[-step3] = (sum + x[2]) >> 3;                                                                 \
    sum += x[6] - before;                                                                           \
    to[-step2] = (sum + x[3]) >> 3;                                                                 \
    sum += x[7] - before;                                                                           \
    to[-step] = (sum + x[4]) >> 3;                                                                  \
    sum += x[8] - x[1];                                                                             \
    to[0] = (sum + x[5]) >> 3;                                                                      \
    sum += after - x[2];                                                                            \
    to[step] = (sum + x[6]) >> 3;                                                                   \
    sum += after - x[3];                                                                            \
    to[step2] = (sum + x[7]) >> 3;                                                                  \
    sum += after - x[4];                                                                            \
    to[step3] = (sum + x[8]) >> 3

// Pull the two pixels beside a busy edge toward each other by a bounded amount.
#define SOFTEN_BUSY_EDGE(step)                                                                      \
    const unsigned char *clamp = LimitVal_VP31 + 256;                                               \
    int correction = x[3] - x[4] * 3 + x[5] * 3 - x[6];                                             \
                                                                                                    \
    correction = postProc->deblockBounds[(correction + 4) >> 3];                                    \
    to[-step] = clamp[x[4] + correction];                                                           \
    to[0] = clamp[x[5] - correction]

// Center the deblocker's signed correction table on a zero edge difference.
int *SetupDeblockValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit)
{
    int *table = postProc->deblockValues;
    int *bounds = table + 256;
    int i;

    memset(table, 0, 512 * sizeof(*table));
    for (i = 0; i < limit; ++i) {
        bounds[-(limit + i)] = -limit + i;
        bounds[-i] = -i;
        bounds[i] = i;
        bounds[limit + i] = limit - i;
    }
    return bounds;
}

// Select the correction table for the frame quantizer before filtering its edges.
void SetupDeblocker(POSTPROC_INSTANCE *postProc)
{
    if (postProc->version > 1)
        postProc->deblockBounds = SetupDeblockValueArray_Generic(postProc, DeblockLimitValuesV2[postProc->frameQIndex]);
    else
        postProc->deblockBounds = SetupDeblockValueArray(postProc, DeblockLimitValuesV2[postProc->frameQIndex]);
}

// Smooth the flat edges between the blocks of the last band of a picture the loop filter has been over.
void DeblockVerticalEdgesInLoopFilteredBand(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                                            unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                                            unsigned int firstFragment, const int *scale)
{
    int x[10];
    int i;
    int sum, before, after;
    int sumBefore, sumAfter;
    int varianceBefore, varianceAfter;
    int quantizer, flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross - 1; ++fragment) {
        from = source + 8 * (fragment - firstFragment + 1);
        to = dest + 8 * (fragment - firstFragment + 1);
        quantizer = scale[postProc->fragmentQIndex[fragment + 1]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-4];
            x[2] = from[-3];
            x[3] = from[-2];
            x[4] = from[-1];
            x[5] = from[0];
            x[6] = from[1];
            x[7] = from[2];
            x[8] = from[3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment] += varianceBefore;
            postProc->variances[fragment + 1] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(1, 2, 3, 4, 5);
            }
            from += pitch;
            to += pitch;
        }
    }
}

// Smooth the flat edges above and inside one band of a picture the loop filter has been over.
void DeblockLoopFilteredBand_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                               unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                               unsigned int firstFragment, const int *scale)
{
    unsigned int pitch2 = pitch * 2;
    unsigned int pitch3 = pitch * 3;
    unsigned int pitch4 = pitch * 4;
    unsigned int pitch5 = pitch * 5;
    int x[10];
    int i;
    int sum, before, after;
    int sumBefore, sumAfter;
    int varianceBefore, varianceAfter;
    int quantizer, flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross; ++fragment) {
        from = source + 8 * (fragment - firstFragment);
        to = dest + 8 * (fragment - firstFragment);
        quantizer = scale[postProc->fragmentQIndex[fragment + fragmentsAcross]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-pitch4];
            x[2] = from[-pitch3];
            x[3] = from[-pitch2];
            x[4] = from[-pitch];
            x[5] = from[0];
            x[6] = from[pitch];
            x[7] = from[pitch2];
            x[8] = from[pitch3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment] += varianceBefore;
            postProc->variances[fragment + fragmentsAcross] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(pitch, pitch2, pitch3, pitch4, pitch5);
            } else {
                to[-pitch4] = from[-pitch4];
                to[-pitch3] = from[-pitch3];
                to[-pitch2] = from[-pitch2];
                to[-pitch] = from[-pitch];
                to[0] = from[0];
                to[pitch] = from[pitch];
                to[pitch2] = from[pitch2];
                to[pitch3] = from[pitch3];
            }
            ++from;
            ++to;
        }
    }

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross - 1; ++fragment) {
        from = dest - 8 * pitch + 8 * (fragment - firstFragment + 1);
        to = dest - 8 * pitch + 8 * (fragment - firstFragment + 1);
        quantizer = scale[postProc->fragmentQIndex[fragment + 1]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-4];
            x[2] = from[-3];
            x[3] = from[-2];
            x[4] = from[-1];
            x[5] = from[0];
            x[6] = from[1];
            x[7] = from[2];
            x[8] = from[3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment] += varianceBefore;
            postProc->variances[fragment + 1] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(1, 2, 3, 4, 5);
            }
            from += pitch;
            to += pitch;
        }
    }
}

// Smooth or soften the edges between the blocks of the last band of an unfiltered picture.
void DeblockVerticalEdgesInNonFilteredBand(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                                           unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                                           unsigned int firstFragment, const int *scale)
{
    int x[10];
    int i;
    int sum, before, after;
    int sumBefore, sumAfter;
    int varianceBefore, varianceAfter;
    int quantizer, flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross - 1; ++fragment) {
        from = source + 8 * (fragment - firstFragment + 1);
        to = dest + 8 * (fragment - firstFragment + 1);
        quantizer = scale[postProc->fragmentQIndex[fragment + 1]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-4];
            x[2] = from[-3];
            x[3] = from[-2];
            x[4] = from[-1];
            x[5] = from[0];
            x[6] = from[1];
            x[7] = from[2];
            x[8] = from[3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment] += varianceBefore;
            postProc->variances[fragment + 1] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(1, 2, 3, 4, 5);
            } else {
                SOFTEN_BUSY_EDGE(1);
            }
            from += pitch;
            to += pitch;
        }
    }
}

// Smooth or soften the edges between the blocks of the last band, for the newer bitstreams.
void DeblockVerticalEdgesInNonFilteredBandNewFilter(POSTPROC_INSTANCE *postProc, const unsigned char *source,
    unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
    unsigned int firstFragment, const int *scale)
{
    int x[10];
    int i;
    int sum, before, after;
    int varianceBefore, varianceAfter;
    int flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;
    int quantizer = scale[postProc->frameQIndex];

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross - 1; ++fragment) {
        from = source + 8 * (fragment - firstFragment + 1);
        to = dest + 8 * (fragment - firstFragment + 1);
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[0] = from[-5];
            x[1] = from[-4];
            x[2] = from[-3];
            x[3] = from[-2];
            x[4] = from[-1];
            x[5] = from[0];
            x[6] = from[1];
            x[7] = from[2];
            x[8] = from[3];
            x[9] = from[4];

            varianceBefore = varianceAfter = 0;
            for (i = 1; i < 5; ++i)
                varianceBefore += abs(x[i] - x[i - 1]);
            for (i = 5; i < 9; ++i)
                varianceAfter += abs(x[i] - x[i + 1]);

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE_NEW(1, 2, 3, 4);
            } else {
                SOFTEN_BUSY_EDGE(1);
            }
            from += pitch;
            to += pitch;
        }
    }
}

// Smooth or soften the edges above and inside one band of an unfiltered picture.
void DeblockNonFilteredBand_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                              unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                              unsigned int firstFragment, const int *scale)
{
    unsigned int pitch2 = pitch * 2;
    unsigned int pitch3 = pitch * 3;
    unsigned int pitch4 = pitch * 4;
    unsigned int pitch5 = pitch * 5;
    int x[10];
    int i;
    int sum, before, after;
    int sumBefore, sumAfter;
    int varianceBefore, varianceAfter;
    int quantizer, flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;

    for (fragment = firstFragment; fragment < firstFragment + fragmentsAcross; ++fragment) {
        from = source + 8 * (fragment - firstFragment);
        to = dest + 8 * (fragment - firstFragment);
        quantizer = scale[postProc->fragmentQIndex[fragment + fragmentsAcross]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-pitch4];
            x[2] = from[-pitch3];
            x[3] = from[-pitch2];
            x[4] = from[-pitch];
            x[5] = from[0];
            x[6] = from[pitch];
            x[7] = from[pitch2];
            x[8] = from[pitch3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment] += varianceBefore;
            postProc->variances[fragment + fragmentsAcross] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(pitch, pitch2, pitch3, pitch4, pitch5);
            } else {
                SOFTEN_BUSY_EDGE(pitch);
                to[-pitch4] = from[-pitch4];
                to[-pitch3] = from[-pitch3];
                to[-pitch2] = from[-pitch2];
                to[pitch] = from[pitch];
                to[pitch2] = from[pitch2];
                to[pitch3] = from[pitch3];
            }
            ++from;
            ++to;
        }

        // The left edge of the picture needs no filter. This steps past the second block as well.
        if (fragment == firstFragment) {
            ++fragment;
            continue;
        }

        from = dest - 8 * pitch + 8 * (fragment - firstFragment);
        to = dest - 8 * pitch + 8 * (fragment - firstFragment);
        quantizer = scale[postProc->fragmentQIndex[fragment]];
        flatLimit = (quantizer * quantizer * 3) >> 5;

        for (line = 0; line < 8; ++line) {
            x[1] = from[-4];
            x[2] = from[-3];
            x[3] = from[-2];
            x[4] = from[-1];
            x[5] = from[0];
            x[6] = from[1];
            x[7] = from[2];
            x[8] = from[3];

            varianceBefore = varianceAfter = 0;
            sumBefore = sumAfter = 0;
            for (i = 1; i < 5; ++i) {
                sumBefore += x[i];
                varianceBefore += x[i] * x[i];
            }
            for (i = 5; i < 9; ++i) {
                sumAfter += x[i];
                varianceAfter += x[i] * x[i];
            }
            varianceBefore -= (sumBefore >> 1) * ((sumBefore + 1) >> 1);
            varianceAfter -= (sumAfter >> 1) * ((sumAfter + 1) >> 1);
            postProc->variances[fragment - 1] += varianceBefore;
            postProc->variances[fragment] += varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE(1, 2, 3, 4, 5);
            } else {
                SOFTEN_BUSY_EDGE(1);
            }
            from += pitch;
            to += pitch;
        }
    }
}

// Smooth or soften the edges above and inside one band, for the newer bitstreams.
void DeblockNonFilteredBandNewFilter_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                                       unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                                       unsigned int firstFragment, const int *scale)
{
    unsigned int pitch2 = pitch * 2;
    unsigned int pitch3 = pitch * 3;
    unsigned int pitch4 = pitch * 4;
    unsigned int pitch5 = pitch * 5;
    int x[10];
    int i;
    int sum, before, after;
    int varianceBefore, varianceAfter;
    int flatLimit;
    unsigned int fragment, line;
    const unsigned char *from;
    unsigned char *to;
    int quantizer = scale[postProc->frameQIndex];

    fragment = firstFragment;
    while (fragment < firstFragment + fragmentsAcross) {
        from = source + 8 * (fragment - firstFragment);
        to = dest + 8 * (fragment - firstFragment);
        flatLimit = (quantizer * 3) >> 2;

        for (line = 0; line < 8; ++line) {
            x[0] = from[-pitch5];
            x[1] = from[-pitch4];
            x[2] = from[-pitch3];
            x[3] = from[-pitch2];
            x[4] = from[-pitch];
            x[5] = from[0];
            x[6] = from[pitch];
            x[7] = from[pitch2];
            x[8] = from[pitch3];
            x[9] = from[pitch4];

            varianceBefore = varianceAfter = 0;
            for (i = 1; i < 5; ++i)
                varianceBefore += abs(x[i] - x[i - 1]);
            for (i = 5; i < 9; ++i)
                varianceAfter += abs(x[i] - x[i + 1]);
            postProc->variances[fragment] += varianceBefore > 255 ? 255 : varianceBefore;
            postProc->variances[fragment + fragmentsAcross] += varianceAfter > 255 ? 255 : varianceAfter;

            if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                x[4] - x[5] < quantizer) {
                SMOOTH_FLAT_EDGE_NEW(pitch, pitch2, pitch3, pitch4);
            } else {
                SOFTEN_BUSY_EDGE(pitch);
                to[-pitch4] = from[-pitch4];
                to[-pitch3] = from[-pitch3];
                to[-pitch2] = from[-pitch2];
                to[pitch] = from[pitch];
                to[pitch2] = from[pitch2];
                to[pitch3] = from[pitch3];
            }
            ++from;
            ++to;
        }

        // The left edge of the picture needs no filter.
        if (fragment == firstFragment) {
            ++fragment;
        } else {
            from = dest - 8 * pitch + 8 * (fragment - firstFragment);
            to = dest - 8 * pitch + 8 * (fragment - firstFragment);
            flatLimit = (quantizer * 3) >> 2;

            for (line = 0; line < 8; ++line) {
                x[0] = from[-5];
                x[1] = from[-4];
                x[2] = from[-3];
                x[3] = from[-2];
                x[4] = from[-1];
                x[5] = from[0];
                x[6] = from[1];
                x[7] = from[2];
                x[8] = from[3];
                x[9] = from[4];

                varianceBefore = varianceAfter = 0;
                for (i = 1; i < 5; ++i)
                    varianceBefore += abs(x[i] - x[i - 1]);
                for (i = 5; i < 9; ++i)
                    varianceAfter += abs(x[i] - x[i + 1]);
                postProc->variances[fragment - 1] += varianceBefore > 255 ? 255 : varianceBefore;
                postProc->variances[fragment] += varianceAfter > 255 ? 255 : varianceAfter;

                if (varianceBefore < flatLimit && varianceAfter < flatLimit && x[5] - x[4] < quantizer &&
                    x[4] - x[5] < quantizer) {
                    SMOOTH_FLAT_EDGE_NEW(1, 2, 3, 4);
                } else {
                    SOFTEN_BUSY_EDGE(1);
                }
                from += pitch;
                to += pitch;
            }
            ++fragment;
        }
    }
}

// Filter one plane of a picture coded by the older bitstreams, band by band.
void DeblockPlane(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest,
                  unsigned int plane)
{
    unsigned int pitch;
    unsigned int blocksAcross, blocksDown;
    unsigned int offset;
    DEBLOCK_BAND filterBand, filterBottom;
    unsigned int fragmentRow;
    unsigned int firstFragment;
    const int *scale = 0;
    unsigned int row, column;
    unsigned char *destRow;
    const unsigned char *sourceRow;

    if (postProc->version > 1) {
        filterBand = DeblockNonFilteredBand;
        filterBottom = DeblockVerticalEdgesInNonFilteredBand;
    } else {
        filterBand = DeblockLoopFilteredBand;
        filterBottom = DeblockVerticalEdgesInLoopFilteredBand;
    }

    switch (plane) {
    case 0:
        offset = postProc->yOffset;
        pitch = postProc->yPitch;
        blocksAcross = postProc->horizontalFragments;
        blocksDown = postProc->verticalFragments;
        firstFragment = 0;
        sourceRow = source + offset;
        destRow = dest + offset;
        break;
    case 1:
        offset = postProc->uOffset;
        pitch = postProc->uvPitch;
        blocksAcross = postProc->horizontalFragments / 2;
        blocksDown = postProc->verticalFragments / 2;
        firstFragment = postProc->yFragmentCount;
        sourceRow = source + offset;
        destRow = dest + offset;
        break;
    default:
        offset = postProc->vOffset;
        pitch = postProc->uvPitch;
        blocksAcross = postProc->horizontalFragments / 2;
        blocksDown = postProc->verticalFragments / 2;
        firstFragment = postProc->yFragmentCount + postProc->uvFragmentCount;
        sourceRow = source + offset;
        destRow = dest + offset;
        break;
    }

    if (postProc->version > 1) {
        switch (plane) {
        case 0:
            scale = DCQuantScaleV2;
            break;
        case 1:
        case 2:
            scale = DCQuantScaleUV;
            break;
        }
    } else {
        scale = DCQuantScaleV1;
    }

    // Nothing lies above the first four rows, so they are only copied.
    for (row = 0; row < 4; ++row) {
        for (column = 0; column < pitch; ++column)
            destRow[row * pitch + column] = sourceRow[row * pitch + column];
    }

    for (fragmentRow = 1; fragmentRow < blocksDown; ++fragmentRow) {
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
        filterBand(postProc, sourceRow, destRow, pitch, blocksAcross, firstFragment, scale);
        firstFragment += blocksAcross;
    }

    for (row = 0; row < 4; ++row) {
        for (column = 0; column < pitch; ++column)
            destRow[(row + 4) * pitch + column] = sourceRow[(row + 4) * pitch + column];
    }
    filterBottom(postProc, sourceRow, destRow, pitch, blocksAcross, firstFragment, scale);
}

// Preserve the outer rows and apply the final band's vertical-edge filter.
void DeblockPlaneNew(POSTPROC_INSTANCE *postProc, unsigned int pitch,
                     unsigned int firstFragment, unsigned int fragmentsAcross,
                     unsigned int fragmentsDown, const unsigned char *source,
                     unsigned char *dest, const int *scale)
{
    DEBLOCK_BAND filterBottom = DeblockVerticalEdgesInNonFilteredBandNewFilter;
    DEBLOCK_BAND filterBand = DeblockNonFilteredBandNewFilter;
    unsigned int row;
    unsigned int fragmentRow;

    for (row = 0; row < 4; ++row)
        memcpy(dest + row * pitch, source + row * pitch, pitch);

    for (fragmentRow = 1; fragmentRow < fragmentsDown; ++fragmentRow) {
        source += pitch * 8;
        dest += pitch * 8;
        filterBand(postProc, source, dest, pitch, fragmentsAcross, firstFragment, scale);
        firstFragment += fragmentsAcross;
    }

    for (row = 0; row < 4; ++row)
        memcpy(dest + (row + 4) * pitch, source + (row + 4) * pitch, pitch);

    filterBottom(postProc, source, dest, pitch, fragmentsAcross, firstFragment, scale);
}

// Reset per-frame variances and select the filter used by the stream version.
void DeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest)
{
    memset(postProc->variances, 0, postProc->fragmentCount * sizeof(*postProc->variances));
    if (postProc->version > 1)
        SetupDeblocker(postProc);

    if (postProc->version > 4) {
        DeblockPlaneNew(postProc, postProc->yPitch, 0, postProc->horizontalFragments,
            postProc->verticalFragments, source + postProc->yOffset, dest + postProc->yOffset,
            DCQuantScaleV2);
        DeblockPlaneNew(postProc, postProc->uvPitch, 0, postProc->horizontalFragments / 2,
            postProc->verticalFragments / 2, source + postProc->uOffset, dest + postProc->uOffset,
            DCQuantScaleUV);
        DeblockPlaneNew(postProc, postProc->uvPitch, 0, postProc->horizontalFragments / 2,
            postProc->verticalFragments / 2, source + postProc->vOffset, dest + postProc->vOffset,
            DCQuantScaleUV);
    } else {
        DeblockPlane(postProc, source, dest, 0);
        DeblockPlane(postProc, source, dest, 1);
        DeblockPlane(postProc, source, dest, 2);
    }
}

// Filter alternate luma rows as separate fields while retaining separate chroma planes.
void DeblockFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                            unsigned char *dest)
{
    int *variances;

    SetupDeblocker(postProc);
    variances = postProc->variances;
    memset(variances, 0, postProc->fragmentCount * sizeof(*variances));

    DeblockPlaneNew(postProc, postProc->yPitch * 2, 0, postProc->horizontalFragments,
        postProc->verticalFragments / 2, source + postProc->yOffset, dest + postProc->yOffset,
        DCQuantScaleV2);
    postProc->variances += postProc->horizontalFragments * postProc->verticalFragments / 2;
    DeblockPlaneNew(postProc, postProc->yPitch * 2, 0, postProc->horizontalFragments,
        postProc->verticalFragments / 2, source + (postProc->yOffset + postProc->yPitch),
        dest + (postProc->yOffset + postProc->yPitch), DCQuantScaleV2);

    postProc->variances = variances;
    DeblockPlaneNew(postProc, postProc->uvPitch, postProc->yFragmentCount,
        postProc->horizontalFragments / 2, postProc->verticalFragments / 2,
        source + postProc->uOffset, dest + postProc->uOffset, DCQuantScaleUV);
    DeblockPlaneNew(postProc, postProc->uvPitch, postProc->yFragmentCount + postProc->uvFragmentCount,
        postProc->horizontalFragments / 2, postProc->verticalFragments / 2,
        source + postProc->vOffset, dest + postProc->vOffset, DCQuantScaleUV);
}
