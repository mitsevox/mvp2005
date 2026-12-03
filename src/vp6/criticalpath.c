#include "criticalpath.h"
#include "pb_globals.h"
#include "vputil.h"

// Decode a bit and renormalize the coding interval after a split.
int VP6_DecodeBool(BOOL_CODER *br, unsigned int probability)
{
    unsigned int range = br->range;
    unsigned int value = br->value;
    int count = br->count;
    int bit = 0;
    unsigned int split = 1 + (((range - 1) * probability) >> 8);
    unsigned int bigSplit = split << 24;
    range = split;
    if (value >= bigSplit) {
        range = br->range - split;
        value -= bigSplit;
        bit = 1;
    }
    if (range >= 128) {
        br->value = value;
        br->range = range;
        return bit;
    }
    do {
        range += range;
        value += value;
        if (--count == 0) {
            count = 8;
            value |= br->buffer[br->pos];
            ++br->pos;
        }
    } while (range < 128);
    br->count = count;
    br->value = value;
    br->range = range;
    return bit;
}

// An equal-probability bit consumes exactly one renormalization step.
int VP6_DecodeBool128(BOOL_CODER *br)
{
    unsigned int range = br->range;
    unsigned int value = br->value;
    int count = br->count;
    int bit;
    unsigned int split = (range + 1) >> 1;
    unsigned int bigSplit = split << 24;

    if (value >= bigSplit) {
        range = (range - split) << 1;
        value = (value - bigSplit) << 1;
        bit = 1;
    } else {
        range = split << 1;
        value <<= 1;
        bit = 0;
    }
    if (--count == 0) {
        count = 8;
        value |= br->buffer[br->pos];
        ++br->pos;
    }
    br->count = count;
    br->value = value;
    br->range = range;
    return bit;
}

// Decode a probability split and commit the byte counter on every path.
int nDecodeBool(BOOL_CODER *br, unsigned int probability)
{
    unsigned int range = br->range;
    unsigned int value = br->value;
    int count = br->count;
    int bit = 0;
    unsigned int split = 1 + (((range - 1) * probability) >> 8);
    unsigned int bigSplit = split << 24;
    if (value >= bigSplit) {
        range -= split;
        value -= bigSplit;
        bit = 1;
    } else {
        range = split;
    }
    while (range < 128) {
        range += range;
        value += value;
        if (--count == 0) {
            count = 8;
            value |= br->buffer[br->pos];
            ++br->pos;
        }
    }
    br->count = count;
    br->value = value;
    br->range = range;
    return bit;
}

// A block with only a DC coefficient has the same residual at every pixel.
void IDct1_GC(const short *coefficients, const short *quant, unsigned int *output)
{
    int row;
    int dc = (coefficients[0] * quant[0] + 15) >> 5;
    unsigned int pair = (unsigned int)dc;
    pair = (pair << 16) | (pair & 0xffff);
    for (row = 0; row < 8; ++row) {
        output[0] = pair;
        output[1] = pair;
        output[2] = pair;
        output[3] = pair;
        output += 4;
    }
}

// Read the four-way mode choice from the playback arithmetic decoder.
int VP6_DecodeBlockMode(PB_INSTANCE *pbi)
{
    int mode = VP6_DecodeBool128(&pbi->br) * 2;
    mode += VP6_DecodeBool128(&pbi->br);
    switch (mode) {
    case 0:
        return 0;
    case 1:
        return 2;
    case 2:
        return 3;
    case 3:
        return 4;
    default:
        return 0;
    }
}

// Keep the previous macroblock mode or decode a new one in the current context.
int VP6_DecodeMode(PB_INSTANCE *pbi, int lastMode, int context)
{
    BOOL_CODER *br = &pbi->br;

    if (VP6_DecodeBool(br, pbi->sameModeProbability[context][lastMode]) == 0) {
        const unsigned char *tree = pbi->modeTreeProbability[context][lastMode];
        if (VP6_DecodeBool(br, tree[0])) {
            if (VP6_DecodeBool(br, tree[2])) {
                if (VP6_DecodeBool(br, tree[6])) {
                    lastMode = VP6_DecodeBool(br, tree[8]) + 8;
                } else {
                    lastMode = VP6_DecodeBool(br, tree[7]) + 5;
                }
            } else {
                lastMode = VP6_DecodeBool(br, tree[5]) ? 7 : 1;
            }
        } else {
            if (VP6_DecodeBool(br, tree[1])) {
                lastMode = VP6_DecodeBool(br, tree[4]) + 3;
            } else {
                lastMode = VP6_DecodeBool(br, tree[3]) * 2;
            }
        }
    }
    return lastMode;
}

// Decode both vector deltas and add the nearby reference predictor when available.
void VP6_decodeMotionVector(PB_INSTANCE *pbi, MOTION_VECTOR *motion, int mode)
{
    BOOL_CODER *br;
    int baseX = 0;
    int baseY = 0;
    unsigned int component;

    if (mode == 2) {
        if (pbi->lastNearestIndex <= 1) {
            baseX = pbi->lastNearestMotion.x;
            baseY = pbi->lastNearestMotion.y;
        }
    } else {
        if (pbi->goldenNearestIndex <= 1) {
            baseX = pbi->goldenNearestMotion.x;
            baseY = pbi->goldenNearestMotion.y;
        }
    }

    component = 0;
    br = &pbi->br;
    for (; component < 2; ++component) {
        int delta;
        if (VP6_DecodeBool(br, pbi->mvShortProbability[component]) == 0) {
            if (VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][0])) {
                if (VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][4])) {
                    delta = VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][6]) + 6;
                } else {
                    delta = VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][5]) + 4;
                }
            } else {
                if (VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][1])) {
                    delta = VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][3]) + 2;
                } else {
                    delta = VP6_DecodeBool(br, pbi->mvShortTreeProbability[component][2]);
                }
            }
        } else {
            delta = VP6_DecodeBool(br, pbi->mvLongBitProbability[component][0]);
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][1]) << 1;
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][2]) << 2;
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][7]) << 7;
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][6]) << 6;
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][5]) << 5;
            delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][4]) << 4;
            if (delta & 0xf0) {
                delta += VP6_DecodeBool(br, pbi->mvLongBitProbability[component][3]) << 3;
            } else {
                delta += 8;
            }
        }

        if (delta != 0 && VP6_DecodeBool(br, pbi->mvSignProbability[component])) {
            delta = -delta;
        }
        if (component != 0) {
            motion->y = delta + baseY;
        } else {
            motion->x = delta + baseX;
        }
    }
}

extern const int lbl_80624494[10];

// Combine the residual with the selected reference predictor or reconstruct an intra block.
void VP6_ReconstructBlock(PB_INSTANCE *pbi, unsigned int block)
{
    int mode = pbi->blockMode;
    if (mode == 0) {
        lbl_806EF418(pbi->prediction, pbi->currentFrame + pbi->reconstructionOffset,
                     pbi->lastFrame + pbi->reconstructionOffset, pbi->residual, pbi->blockPitch);
    } else if (lbl_80624494[mode] != 0) {
        fn_803A2DEC(pbi, pbi->prediction, block);
        lbl_806EF428(pbi->prediction, pbi->residual,
                     pbi->currentFrame + pbi->reconstructionOffset, pbi->blockPitch);
    } else if (mode == 5) {
        lbl_806EF418(pbi->prediction, pbi->currentFrame + pbi->reconstructionOffset,
                     pbi->goldenFrame + pbi->reconstructionOffset, pbi->residual, pbi->blockPitch);
    } else {
        lbl_806EF414(pbi->prediction, pbi->currentFrame + pbi->reconstructionOffset,
                     pbi->residual, pbi->blockPitch);
    }
}

// One row of weights for each fractional eighth of a pixel.
extern const int lbl_80624F9C[8][4];
extern const int lbl_8062501C[8][2];

// Choose the interpolation direction and kernel for an 8-by-8 reference predictor.
void FilterBlock_GC(const unsigned char *first, const unsigned char *second, short *dest,
                    int pitch, unsigned int x, unsigned int y, int bicubic)
{
    int offset = second - first;
    if (offset < 0) {
        const unsigned char *swap = first;
        first = second;
        second = swap;
        offset = second - first;
    }
    if (!bicubic) {
        if (offset == 1) {
            FilterBlock1dBil_GC(first, dest, pitch, 1, lbl_8062501C[x]);
        } else if (offset == pitch) {
            FilterBlock1dBil_GC(first, dest, pitch, pitch, lbl_8062501C[y]);
        } else if (offset == pitch - 1) {
            FilterBlock2dBil_GC(first - 1, dest, pitch, lbl_8062501C[x], lbl_8062501C[y]);
        } else {
            FilterBlock2dBil_GC(first, dest, pitch, lbl_8062501C[x], lbl_8062501C[y]);
        }
    } else if (offset == 1) {
        FilterBlock1d(first, dest, pitch, 1, 8, 8, lbl_80624F9C[x]);
    } else if (offset == pitch) {
        FilterBlock1d(first, dest, pitch, pitch, 8, 8, lbl_80624F9C[y]);
    } else if (offset == pitch - 1) {
        FilterBlock2d(first - 1, dest, pitch, lbl_80624F9C[x], lbl_80624F9C[y]);
    } else {
        FilterBlock2d(first, dest, pitch, lbl_80624F9C[x], lbl_80624F9C[y]);
    }
}
