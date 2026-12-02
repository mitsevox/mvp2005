#include "criticalpath.h"
#include "pb_globals.h"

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
