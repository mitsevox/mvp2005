#include "dering.h"
#include "vputil.h"

// How strongly each quantizer level is cleaned of ringing, for streams of versions 2 to 4.
int DeringModifierV2[64] = {
    9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2,
};

// The same for version 5 and later.
int DeringModifierV3[64] = {
    9, 9, 9, 9, 8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 0, 0, 0, 0, 0,
};

// The weight a pixel's neighbors start from at each quantizer level. Below zero it sharpens the picture.
int SharpenModifier[64] = {
    -12, -11, -10, -10, -9, -9, -9, -9, -6, -6, -6, -6, -6, -6, -6, -6,
    -4, -4, -4, -4, -4, -4, -4, -4, -2, -2, -2, -2, -2, -2, -2, -2,
    -2, -2, -2, -2, -2, -2, -2, -2, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// A set of limits that no code reads.
int DeringLimitsUnread[64] = {
    30, 25, 20, 20, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// How strongly a block is filtered, by quantizer index, for the filter's first two versions.
int DeringModifierV1[64];

#define SATURATE_PIXEL(v) ((v) < 0 ? 0 : ((v) > 255 ? 255 : (v)))

// Weigh one pixel against its left, upper, lower and right neighbors. The five weights add up to 128.
#define FILTER_PIXEL(output, column)                                  \
    remaining = 128;                                                  \
    sum = 64;                                                         \
    center = source[offset + (column)];                               \
    left = source[offset + (column) - 1];                             \
    up = above[offset + (column)];                                    \
    down = below[offset + (column)];                                  \
    leftWeight = horizontal[row * 9 + (column)];                      \
    upWeight = vertical[row * 8 + (column)];                          \
    downWeight = vertical[(row + 1) * 8 + (column)];                  \
    rightWeight = horizontal[row * 9 + (column) + 1];                 \
    remaining -= leftWeight;                                          \
    sum += leftWeight * left;                                         \
    remaining -= upWeight;                                            \
    sum += upWeight * up;                                             \
    remaining -= downWeight;                                          \
    sum += downWeight * down;                                         \
    remaining -= rightWeight;                                         \
    sum += rightWeight * source[offset + (column) + 1];               \
    value = (remaining * center + sum) >> 7;                          \
    output = SATURATE_PIXEL(value)

// Blend each pixel of a badly ringing block with its four neighbors, trusting the flat ones most.
void DeringBlockStrong_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                         unsigned char *dest, unsigned int pitch, int qIndex, const int *scale)
{
    short vertical[72];
    short horizontal[72];
    int quantizer = scale[qIndex];
    int sharpen = SharpenModifier[qIndex];
    int high = 3 * quantizer;
    const unsigned char *above = source - pitch;
    const unsigned char *below = source + pitch;
    unsigned int offset = 0;
    const unsigned char *pixels = source;
    unsigned int row, column;

    if (high > 32)
        high = 32;

    for (row = 0; row < 9; ++row) {
        for (column = 0; column < 8; ++column) {
            int weight = 32 + quantizer - abs(pixels[column] - pixels[column - pitch]);

            if (weight < -64)
                weight = sharpen;
            else if (weight < 0)
                weight = 0;
            else if (weight > high)
                weight = high;
            vertical[row * 8 + column] = weight;
        }
        pixels += pitch;
    }

    pixels = source;
    for (row = 0; row < 8; ++row) {
        for (column = 0; column < 9; ++column) {
            int weight = 32 + quantizer - abs(pixels[column] - pixels[column - 1]);

            if (weight < -64)
                weight = sharpen;
            else if (weight < 0)
                weight = 0;
            else if (weight > high)
                weight = high;
            horizontal[row * 9 + column] = weight;
        }
        pixels += pitch;
    }

    for (row = 0; row < 8; ++row) {
        int filtered[8];
        int remaining, sum, value;
        int center, left, up, down;
        int leftWeight, upWeight, downWeight, rightWeight;

        FILTER_PIXEL(filtered[0], 0);
        FILTER_PIXEL(filtered[1], 1);
        FILTER_PIXEL(filtered[2], 2);
        FILTER_PIXEL(filtered[3], 3);
        FILTER_PIXEL(filtered[4], 4);
        FILTER_PIXEL(filtered[5], 5);
        FILTER_PIXEL(filtered[6], 6);
        FILTER_PIXEL(filtered[7], 7);

        // The source and destination can be the same picture, so a row is stored only once it is done.
        dest[offset + 0] = filtered[0];
        dest[offset + 1] = filtered[1];
        dest[offset + 2] = filtered[2];
        dest[offset + 3] = filtered[3];
        dest[offset + 4] = filtered[4];
        dest[offset + 5] = filtered[5];
        dest[offset + 6] = filtered[6];
        dest[offset + 7] = filtered[7];
        offset += pitch;
    }
}

// Blend each pixel of a mildly ringing block with its four neighbors, trusting the flat ones most.
void DeringBlockWeak_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                       unsigned char *dest, unsigned int pitch, int qIndex, const int *scale)
{
    short vertical[72];
    short horizontal[72];
    int quantizer = scale[qIndex];
    int sharpen = SharpenModifier[qIndex];
    int high = 3 * quantizer;
    const unsigned char *above = source - pitch;
    const unsigned char *below = source + pitch;
    unsigned int offset = 0;
    const unsigned char *pixels = source;
    unsigned int row, column;

    if (high > 24)
        high = 24;

    for (row = 0; row < 9; ++row) {
        for (column = 0; column < 8; ++column) {
            int weight = 32 + quantizer - 2 * abs(pixels[column] - pixels[column - pitch]);

            if (weight < -64)
                weight = sharpen;
            else if (weight < 0)
                weight = 0;
            else if (weight > high)
                weight = high;
            vertical[row * 8 + column] = weight;
        }
        pixels += pitch;
    }

    pixels = source;
    for (row = 0; row < 8; ++row) {
        for (column = 0; column < 9; ++column) {
            int weight = 32 + quantizer - 2 * abs(pixels[column] - pixels[column - 1]);

            if (weight < -64)
                weight = sharpen;
            else if (weight < 0)
                weight = 0;
            else if (weight > high)
                weight = high;
            horizontal[row * 9 + column] = weight;
        }
        pixels += pitch;
    }

    for (row = 0; row < 8; ++row) {
        int remaining, sum, value;
        int center, left, up, down;
        int leftWeight, upWeight, downWeight, rightWeight;

        for (column = 0; column < 8; ++column) {
            FILTER_PIXEL(dest[offset + column], column);
        }
        offset += pitch;
    }
}

// Clean the ringing out of a whole picture, working harder on the blocks that vary the most.
void DeringFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest)
{
    unsigned int row, column;
    const unsigned char *sourceRow;
    unsigned char *destRow;
    unsigned int block;
    unsigned int blocksAcross, blocksDown;
    unsigned int pitch;
    const int *scale;
    int weakLimit, strongLimit, repeatLimit, neighborLimit;
    int qIndex = postProc->frameQIndex;

    if (postProc->version > 4) {
        weakLimit = 384;
        strongLimit = 6 * 384;
        repeatLimit = 2880;
        neighborLimit = 5760;
    } else {
        weakLimit = 2048;
        strongLimit = 30720;
        repeatLimit = 92160;
        neighborLimit = 122880;
    }

    if (postProc->version > 4)
        scale = DeringModifierV3;
    else if (postProc->version > 1)
        scale = DeringModifierV2;
    else
        scale = DeringModifierV1;

    blocksAcross = postProc->horizontalFragments;
    blocksDown = postProc->verticalFragments;
    sourceRow = source + postProc->yOffset;
    destRow = dest + postProc->yOffset;
    pitch = postProc->yPitch;
    block = 0;

    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->level > 5 && variance > repeatLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                if ((column > 0 && postProc->variances[block - 1] > neighborLimit) ||
                    (column + 1 < blocksAcross && postProc->variances[block + 1] > neighborLimit) ||
                    (row + 1 < blocksDown && postProc->variances[block + blocksAcross] > neighborLimit) ||
                    (row > 0 && postProc->variances[block - blocksAcross] > neighborLimit)) {
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                }
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }

    blocksAcross /= 2;
    blocksDown /= 2;
    pitch /= 2;

    sourceRow = source + postProc->uOffset;
    destRow = dest + postProc->uOffset;
    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->version <= 4)
                qIndex = postProc->fragmentQIndex[block];

            if (postProc->level > 5 && variance > neighborLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }

    sourceRow = source + postProc->vOffset;
    destRow = dest + postProc->vOffset;
    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->version <= 4)
                qIndex = postProc->fragmentQIndex[block];

            if (postProc->level > 5 && variance > neighborLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }
}

// Clean the ringing out of the two fields of an interlaced picture, which hold alternate luma rows.
void DeringFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                           unsigned char *dest)
{
    unsigned int row, column;
    const unsigned char *sourceRow;
    unsigned char *destRow;
    unsigned int block;
    unsigned int blocksAcross, blocksDown;
    unsigned int pitch;
    const int *scale;
    int weakLimit, strongLimit, repeatLimit, neighborLimit;
    int qIndex = postProc->frameQIndex;

    if (postProc->version > 4) {
        weakLimit = 384;
        strongLimit = 6 * 384;
        repeatLimit = 2880;
        neighborLimit = 5760;
    } else {
        weakLimit = 2048;
        strongLimit = 30720;
        repeatLimit = 92160;
        neighborLimit = 122880;
    }

    if (postProc->version > 4)
        scale = DeringModifierV3;
    else if (postProc->version > 1)
        scale = DeringModifierV2;
    else
        scale = DeringModifierV1;

    blocksAcross = postProc->horizontalFragments;
    blocksDown = postProc->verticalFragments / 2;
    sourceRow = source + postProc->yOffset;
    destRow = dest + postProc->yOffset;
    pitch = 2 * postProc->yPitch;
    block = 0;

    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->level > 5 && variance > repeatLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                if ((column > 0 && postProc->variances[block - 1] > neighborLimit) ||
                    (column + 1 < blocksAcross && postProc->variances[block + 1] > neighborLimit) ||
                    (row + 1 < blocksDown && postProc->variances[block + blocksAcross] > neighborLimit) ||
                    (row > 0 && postProc->variances[block - blocksAcross] > neighborLimit)) {
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                }
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }

    sourceRow = source + postProc->yOffset + postProc->yPitch;
    destRow = dest + postProc->yOffset + postProc->yPitch;
    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->level > 5 && variance > repeatLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                if ((column > 0 && postProc->variances[block - 1] > neighborLimit) ||
                    (column + 1 < blocksAcross && postProc->variances[block + 1] > neighborLimit) ||
                    (row + 1 < blocksDown && postProc->variances[block + blocksAcross] > neighborLimit) ||
                    (row > 0 && postProc->variances[block - blocksAcross] > neighborLimit)) {
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                    DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                }
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }

    blocksAcross /= 2;
    pitch /= 4;

    sourceRow = source + postProc->uOffset;
    destRow = dest + postProc->uOffset;
    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->level > 5 && variance > neighborLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }

    sourceRow = source + postProc->vOffset;
    destRow = dest + postProc->vOffset;
    for (row = 0; row < blocksDown; ++row) {
        for (column = 0; column < blocksAcross; ++column) {
            int variance = postProc->variances[block];

            if (postProc->level > 5 && variance > neighborLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > strongLimit) {
                DeringBlockStrong(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else if (variance > weakLimit) {
                DeringBlockWeak(postProc, sourceRow + 8 * column, destRow + 8 * column, pitch, qIndex, scale);
            } else {
                CopyBlock(sourceRow + 8 * column, destRow + 8 * column, pitch);
            }
            ++block;
        }
        sourceRow += 8 * pitch;
        destRow += 8 * pitch;
    }
}
