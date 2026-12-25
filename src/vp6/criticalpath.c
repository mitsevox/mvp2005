#include "criticalpath.h"
#include "pb_globals.h"
#include "vputil.h"

// The weights of the inverse transform: the last rounding bias, then cos(n * pi / 16) for n from 1 to 7.
float IdctCosinesGC[8] = {8.0f, 0.98078525f, 0.9238795f, 0.8314696f, 0.70710677f, 0.55557024f, 0.38268343f, 0.19509032f};

// Four weights for each fractional eighth of a pixel.
int BicubicFiltersGC[8][4] = {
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
int BilinearFiltersGC[8][2] = {
    {128, 0},
    {112, 16},
    {96, 32},
    {80, 48},
    {64, 64},
    {48, 80},
    {32, 96},
    {16, 112},
};

// Pixels are coded around the middle of their range, 128.
extern float lbl_806EE9D0;
// Half of what a pair of blend weights adds up to, 64, to round to the nearest pixel.
extern float lbl_806EE9D4;
// The sideways blend of a block and of the row below it, waiting to be blended downward.
short lbl_8069C7A8[9][8];
// Which dequantization table each block of a macroblock uses: luma or chroma.
extern const unsigned char lbl_806EFC40[6];

// The smallest value of each coefficient token.
const int lbl_80609204[12] = {
     0,  1,  2,  3,  4,  5,  7, 11, 19, 35, 67,  0
};

// Scan band of each coefficient position.
const int lbl_80609234[65] = {
    -1,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
     3
};

const unsigned char lbl_80609338[64] = {
     0,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  3,  3,  4,  4,  4,
     5,  5,  5,  5,  6,  6,  7,  7,  7,  7,  7,  8,  8,  9,  9,  9,
     9,  9,  9, 10, 10, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12,
    12, 13, 13, 13, 13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15
};

const unsigned char lbl_80609378[64] = {
     0,  1,  0,  1,  1,  2,  5,  3,  2,  2,  2,  2,  4,  7,  8, 10,
     9,  7,  5,  4,  2,  3,  5,  6,  8,  9, 11, 12, 13, 12, 11, 10,
     9,  7,  5,  4,  6,  7,  9, 11, 12, 12, 13, 13, 14, 12, 11,  9,
     7,  9, 11, 12, 14, 14, 14, 15, 13, 11, 13, 15, 15, 15, 15, 15
};

// The frame each of the ten coding modes predicts from: 0 for none, 1 for the last frame, 2 for the
// golden frame.
const int lbl_806093B8[16] = {
    1, 0, 1, 1, 1, 2, 2, 1, 2, 2
};

// Masks that keep the low bits of a word.
const unsigned int lbl_806093F8[33] = {
    0x00000000, 0x00000001, 0x00000003, 0x00000007, 0x0000000F, 0x0000001F, 0x0000003F, 0x0000007F,
    0x000000FF, 0x000001FF, 0x000003FF, 0x000007FF, 0x00000FFF, 0x00001FFF, 0x00003FFF, 0x00007FFF,
    0x0000FFFF, 0x0001FFFF, 0x0003FFFF, 0x0007FFFF, 0x000FFFFF, 0x001FFFFF, 0x003FFFFF, 0x007FFFFF,
    0x00FFFFFF, 0x01FFFFFF, 0x03FFFFFF, 0x07FFFFFF, 0x0FFFFFFF, 0x1FFFFFFF, 0x3FFFFFFF, 0x7FFFFFFF,
    0xFFFFFFFF
};

// The next word of the stream, which need not be aligned.
#define NEXT_WORD(p) (((unsigned int)(p)[0] << 24) + ((unsigned int)(p)[1] << 16) + \
    ((unsigned int)(p)[2] << 8) + (p)[3])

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

// Take one bit from the Huffman partition.
static inline int ReadBit(BIT_READER *br)
{
    if (br->bitsRemaining != 0) {
        --br->bitsRemaining;
        return (br->bits >> br->bitsRemaining) & 1;
    } else {
        br->bits = NEXT_WORD(br->position);
        br->position += 4;
        br->bitsRemaining = 31;
        return br->bits >> 31;
    }
}

// Take a field of several bits, which may continue in the next word.
static inline int ReadBits(BIT_READER *br, int count)
{
    int value = 0;

    br->bits &= lbl_806093F8[br->bitsRemaining];
    count -= br->bitsRemaining;
    if (count > 0) {
        value = br->bits << count;
        count -= 32;
        br->bits = NEXT_WORD(br->position);
        br->position += 4;
    }
    br->bitsRemaining = -count;
    return value | (br->bits >> br->bitsRemaining);
}

// Look at the next bits without taking them. Bits past the end of the word come from the byte after it.
static inline unsigned int PeekBits(BIT_READER *br, unsigned int count)
{
    unsigned int available = br->bitsRemaining;
    unsigned int value = (1 << available) - 1;

    value &= br->bits;
    if (available >= count)
        return value >> (available - count);

    value <<= 8;
    value |= br->position[0];
    return value >> (available + 8 - count);
}

// Take one Huffman symbol: the next six bits find it in the table, or find where to go on in the tree.
static inline int ReadHuffSymbol(BIT_READER *br, const HUFF_NODE *tree, const unsigned short *lookup)
{
    const HUFF_LOOKUP_ENTRY *entries = (const HUFF_LOOKUP_ENTRY *)lookup;
    unsigned int bits = PeekBits(br, 6);
    HUFF_CHILD node;

    br->bitsRemaining -= entries[bits].length;
    if (br->bitsRemaining < 0) {
        br->bits = NEXT_WORD(br->position);
        br->position += 4;
        br->bitsRemaining += 32;
    }

    if (entries[bits].isLeaf)
        return entries[bits].index;

    node.branch.index = entries[bits].index;
    do {
        if (ReadBit(br))
            node = tree[node.branch.index].one;
        else
            node = tree[node.branch.index].zero;
    } while (!node.branch.isLeaf);
    return node.branch.index;
}

// Read how many blocks in a row have no more coefficients of a kind.
static inline int ReadBlockRun(BIT_READER *br)
{
    int run = 1 + ReadBits(br, 2);

    if (run == 3) {
        run += ReadBits(br, 2);
    } else if (run == 4) {
        if (ReadBit(br))
            run = 11 + ReadBits(br, 6);
        else
            run = 7 + ReadBits(br, 2);
    }
    return run;
}

// Decode one block's coefficients from the Huffman partition. Returns how much of the block the inverse
// transform has to look at.
static inline int ReadHuffTokensPredictA(PB_INSTANCE *pbi, short *coefficients, unsigned int plane)
{
    BIT_READER *br = &pbi->coefficientBits;
    int position = 1;
    int previous;
    int token, value, sign;

    if (pbi->dcRunLength[plane] > 0) {
        --pbi->dcRunLength[plane];
        previous = 0;
    } else {
        token = ReadHuffSymbol(br, pbi->dcHuffTree[plane], pbi->dcHuffLookup[plane]);
        value = lbl_80609204[token];
        if (token == 11)
            goto done;

        if (token == 0) {
            pbi->dcRunLength[plane] = ReadBlockRun(br) - 1;
            previous = 0;
        } else {
            if (token <= 4) {
                sign = ReadBit(br);
            } else if (token <= 9) {
                value += ReadBits(br, token - 4);
                sign = ReadBit(br);
            } else {
                value += ReadBits(br, 11);
                sign = ReadBit(br);
            }
            coefficients[0] = (value ^ -sign) + sign;
            previous = 1;
            if (value > 1)
                previous = 2;
        }
    }

    if (pbi->acRunLength[plane] > 0) {
        --pbi->acRunLength[plane];
    } else {
        do {
            int band = lbl_80609234[position];

            token = ReadHuffSymbol(br, pbi->acHuffTree[previous][plane][band],
                                   pbi->acHuffLookup[previous][plane][band]);
            value = lbl_80609204[token];
            if (token == 0) {
                unsigned int run;
                int table = position > 5;

                run = ReadHuffSymbol(br, pbi->zeroRunHuffTree[table], pbi->zeroRunHuffLookup[table]);
                if (run < 8)
                    position += run;
                else
                    position += 8 + ReadBits(br, 6);
                previous = 0;
                ++position;
            } else if (token == 11) {
                // The block ends here. In a block with no other AC coefficient, so may the blocks after it.
                if (position == 1)
                    pbi->acRunLength[plane] = ReadBlockRun(br) - 1;
                break;
            } else {
                if (token <= 4) {
                    sign = ReadBit(br);
                } else if (token <= 9) {
                    value += ReadBits(br, token - 4);
                    sign = ReadBit(br);
                } else {
                    value += ReadBits(br, 11);
                    sign = ReadBit(br);
                }
                coefficients[pbi->mergedScanOrder[position]] = (value ^ -sign) + sign;
                previous = 1;
                if (value > 1)
                    previous = 2;
                ++position;
            }
        } while (position < 64);
    }

done:
    return pbi->coefficientScanLimit[position - 1];
}

// Predict the block's average level from its neighbors that use the same reference frame, or from the
// last block that did, and leave this block's for the next.
static inline void PredictDC(PB_INSTANCE *pbi, unsigned int block, short *lastDC, BLOCK_CONTEXT *above,
                             BLOCK_CONTEXT *left)
{
    unsigned char frame = lbl_806093B8[pbi->blockMode];
    unsigned char neighbors = 0;
    int dc = 0;

    if (frame == left->referenceFrame) {
        dc += left->dc;
        ++neighbors;
    }
    if (frame == above->referenceFrame) {
        dc += above->dc;
        ++neighbors;
    }
    if (neighbors == 0)
        dc = lastDC[frame];
    if (neighbors == 2) {
        dc += (dc >> 15) & 1;
        dc >>= 1;
    }

    pbi->fragmentScratch[block * 64] += dc;
    lastDC[frame] = pbi->fragmentScratch[block * 64];
}

// Decode one block: read its coefficients, turn them into pixel differences, and add the prediction.
void VP6_DecodeBlock(PB_INSTANCE *pbi, unsigned int row, unsigned int column, unsigned int block)
{
    int limit;

    if (pbi->useHuffman)
        limit = ReadHuffTokensPredictA(pbi, &pbi->fragmentScratch[block * 64], pbi->blockPlane != 0);
    else
        limit = VP6_ReadTokensPredictA(pbi, &pbi->fragmentScratch[block * 64], pbi->blockPlane != 0, pbi->blockAbove,
                                       pbi->blockLeft);

    PredictDC(pbi, block, pbi->blockLastDC, pbi->blockAbove, pbi->blockLeft);
    pbi->blockAbove->codingMode = pbi->blockLeft->codingMode = pbi->blockModes[block];
    pbi->blockAbove->dc = pbi->blockLeft->dc = pbi->fragmentScratch[block * 64];
    pbi->blockAbove->referenceFrame = pbi->blockLeft->referenceFrame = lbl_806093B8[pbi->blockMode];

    if (limit <= 1) {
        lbl_8069C4A0[1](&pbi->fragmentScratch[block * 64], pbi->quantizer->dequant[lbl_806EFC40[block]],
                        pbi->residual);
        pbi->fragmentScratch[block * 64] = 0;
    } else if (limit <= 10) {
        lbl_8069C4A0[9](&pbi->fragmentScratch[block * 64], pbi->quantizer->dequant[lbl_806EFC40[block]],
                        pbi->residual);
        memset(&pbi->fragmentScratch[block * 64], 0, 8 * sizeof(short));
        memset(&pbi->fragmentScratch[block * 64 + 8], 0, 4 * sizeof(short));
        memset(&pbi->fragmentScratch[block * 64 + 16], 0, 4 * sizeof(short));
        memset(&pbi->fragmentScratch[block * 64 + 24], 0, 4 * sizeof(short));
        pbi->fragmentScratch[block * 64 + 32] = 0;
    } else {
        lbl_8069C4A0[63](&pbi->fragmentScratch[block * 64], pbi->quantizer->dequant[lbl_806EFC40[block]],
                         pbi->residual);
        memset(&pbi->fragmentScratch[block * 64], 0, 64 * sizeof(short));
    }

    VP6_ReconstructBlock(pbi, block);
}

// Decode a macroblock: how it is predicted, then its four luma blocks and its two chroma blocks. In an
// interlaced picture a macroblock may code its two fields as separate blocks, on every other line.
void VP6_DecodeMacroBlock(PB_INSTANCE *pbi, unsigned int row, unsigned int column)
{
    int nextRow;
    unsigned int offset;

    if (pbi->config.interlaced) {
        unsigned char probability = pbi->interlacedProbability;

        // Neighbors tend to agree, so lean toward what the macroblock to the left did.
        if (column > 3) {
            if (pbi->macroblockInterlaced)
                probability = probability - (probability >> 1);
            else
                probability = probability + ((256 - probability) >> 1);
        }
        pbi->macroblockInterlaced = nDecodeBool(&pbi->br, probability);
    } else {
        pbi->macroblockInterlaced = 0;
    }

    if (pbi->frameType == 0)
        pbi->blockMode = 1;
    else
        VP6_decodeModeAndMotionVector(pbi, row, column);

    if (pbi->macroblockInterlaced == 0) {
        pbi->blockPitch = pbi->config.yPitch;
        nextRow = 8;
    } else {
        pbi->blockPitch = pbi->config.yPitch * 2;
        nextRow = 1;
    }

    // Luma: vectors are in quarter pixels.
    pbi->blockRow = row * 16;
    pbi->blockColumn = column * 16;
    offset = pbi->yBorderedOffset + pbi->blockRow * pbi->config.yPitch + pbi->blockColumn;
    pbi->reconstructionOffset = offset;
    pbi->referencePitch = pbi->config.yPitch;
    pbi->motionShift = 2;
    pbi->blockLastDC = pbi->lastDCY;
    pbi->motionMask = 3;
    pbi->blockPlane = 0;
    pbi->blockAbove = &pbi->aboveContextY[column * 2];
    pbi->blockLeft = &pbi->leftContext[0];
    VP6_DecodeBlock(pbi, row, column, 0);

    pbi->reconstructionOffset += 8;
    pbi->blockAbove = &pbi->aboveContextY[column * 2 + 1];
    pbi->blockColumn += 8;
    pbi->blockLeft = &pbi->leftContext[0];
    VP6_DecodeBlock(pbi, row, column, 1);

    offset += nextRow * pbi->config.yPitch;
    pbi->reconstructionOffset = offset;
    pbi->blockColumn -= 8;
    pbi->blockAbove = &pbi->aboveContextY[column * 2];
    pbi->blockRow += nextRow;
    pbi->blockLeft = &pbi->leftContext[1];
    VP6_DecodeBlock(pbi, row, column, 2);

    pbi->reconstructionOffset += 8;
    pbi->blockAbove = &pbi->aboveContextY[column * 2 + 1];
    pbi->blockColumn += 8;
    pbi->blockLeft = &pbi->leftContext[1];
    VP6_DecodeBlock(pbi, row, column, 3);

    // Chroma is half the size, so the same vectors are in eighths of a pixel.
    pbi->referencePitch = pbi->config.uvPitch;
    pbi->blockPitch = pbi->config.uvPitch;
    pbi->blockRow = row * 8;
    pbi->blockColumn = column * 8;
    pbi->reconstructionOffset = pbi->uBorderedOffset + pbi->blockRow * pbi->blockPitch + pbi->blockColumn;
    pbi->motionShift = 3;
    pbi->motionMask = 7;
    pbi->blockAbove = &pbi->aboveContextU[column];
    pbi->blockLeft = &pbi->leftContext[2];
    pbi->blockLastDC = pbi->lastDCU;
    pbi->blockPlane = 1;
    VP6_DecodeBlock(pbi, row, column, 4);

    pbi->blockPlane = 2;
    pbi->blockAbove = &pbi->aboveContextV[column];
    pbi->reconstructionOffset = pbi->vBorderedOffset + pbi->blockRow * pbi->blockPitch + pbi->blockColumn;
    pbi->blockLeft = &pbi->leftContext[3];
    pbi->blockLastDC = pbi->lastDCV;
    VP6_DecodeBlock(pbi, row, column, 5);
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

// Read how a macroblock is predicted, and the motion vector of each of its six blocks.
void VP6_decodeModeAndMotionVector(PB_INSTANCE *pbi, unsigned int row, unsigned int column)
{
    unsigned int mode;
    unsigned int i;
    int x, y;
    MOTION_VECTOR motion;
    int type;

    VP6_FindNearestandNextNearest(pbi, row, column, 1, &type);
    mode = VP6_DecodeMode(pbi, pbi->lastMode, type);
    pbi->lastMode = mode;
    pbi->macroblockModes[row * pbi->macroblockColumns + column] = mode;
    pbi->blockMode = mode;

    if (mode == 7) {
        // Each luma block has its own vector, and the two chroma blocks use the average.
        x = 0;
        y = 0;
        pbi->blockModes[0] = VP6_DecodeBlockMode(pbi);
        pbi->blockModes[1] = VP6_DecodeBlockMode(pbi);
        pbi->blockModes[2] = VP6_DecodeBlockMode(pbi);
        pbi->blockModes[3] = VP6_DecodeBlockMode(pbi);
        pbi->blockModes[4] = 7;
        pbi->blockModes[5] = 7;

        for (i = 0; i < 4; ++i) {
            if (pbi->blockModes[i] == 0) {
                pbi->blockMotion[i].x = 0;
                pbi->blockMotion[i].y = 0;
            } else if (pbi->blockModes[i] == 3) {
                pbi->blockMotion[i].x = pbi->lastNearestMotion.x;
                pbi->blockMotion[i].y = pbi->lastNearestMotion.y;
                x += pbi->lastNearestMotion.x;
                y += pbi->lastNearestMotion.y;
            } else if (pbi->blockModes[i] == 4) {
                pbi->blockMotion[i].x = pbi->lastNextNearestMotion.x;
                pbi->blockMotion[i].y = pbi->lastNextNearestMotion.y;
                x += pbi->lastNextNearestMotion.x;
                y += pbi->lastNextNearestMotion.y;
            } else if (pbi->blockModes[i] == 2) {
                VP6_decodeMotionVector(pbi, &motion, 2);
                pbi->blockMotion[i].x = motion.x;
                pbi->blockMotion[i].y = motion.y;
                x += motion.x;
                y += motion.y;
            }
        }

        x = (x + 1 + (x >= 0 ? 1 : 0)) >> 2;
        y = (y + 1 + (y >= 0 ? 1 : 0)) >> 2;

        pbi->macroblockMotion[row * pbi->macroblockColumns + column].x = pbi->blockMotion[3].x;
        pbi->macroblockMotion[row * pbi->macroblockColumns + column].y = pbi->blockMotion[3].y;
        pbi->blockMotion[5].x = pbi->blockMotion[4].x = x;
        pbi->blockMotion[5].y = pbi->blockMotion[4].y = y;
    } else {
        switch (mode) {
        case 3:
            x = pbi->lastNearestMotion.x;
            y = pbi->lastNearestMotion.y;
            break;
        case 4:
            x = pbi->lastNextNearestMotion.x;
            y = pbi->lastNextNearestMotion.y;
            break;
        case 8:
            VP6_FindNearestandNextNearest(pbi, row, column, 2, &type);
            x = pbi->goldenNearestMotion.x;
            y = pbi->goldenNearestMotion.y;
            break;
        case 9:
            VP6_FindNearestandNextNearest(pbi, row, column, 2, &type);
            x = pbi->goldenNextNearestMotion.x;
            y = pbi->goldenNextNearestMotion.y;
            break;
        case 2:
            VP6_decodeMotionVector(pbi, &motion, 2);
            x = motion.x;
            y = motion.y;
            break;
        case 6:
            VP6_FindNearestandNextNearest(pbi, row, column, 2, &type);
            VP6_decodeMotionVector(pbi, &motion, 6);
            x = motion.x;
            y = motion.y;
            break;
        default:
            x = 0;
            y = 0;
            break;
        }

        pbi->macroblockMotion[row * pbi->macroblockColumns + column].x = x;
        pbi->macroblockMotion[row * pbi->macroblockColumns + column].y = y;
        for (i = 0; i < 6; ++i) {
            pbi->blockMotion[i].x = x;
            pbi->blockMotion[i].y = y;
            pbi->blockModes[i] = mode;
        }
    }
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

// Look through the twelve neighboring macroblocks, closest first, for the first two different vectors that
// point into the same reference frame. For the last frame, also report how many were found, because that
// picks the probabilities the macroblock's mode is coded with: 0 for two, 2 for one, 1 for none.
void VP6_FindNearestandNextNearest(PB_INSTANCE *pbi, unsigned int row, unsigned int column, int frame, int *type)
{
    unsigned int base = row * pbi->macroblockColumns + column;
    MOTION_VECTOR nearest;
    MOTION_VECTOR nextNearest;
    unsigned int motion, neighbor;
    int i;
    int index;
    int found;

    *(unsigned int *)&nearest = 0;
    *(unsigned int *)&nextNearest = 0;
    found = 1;

    for (i = 0; i < 12; ++i) {
        neighbor = pbi->motionNeighborOffsets[i] + base;
        if (lbl_806093B8[pbi->macroblockModes[neighbor]] == frame) {
            motion = *(unsigned int *)&pbi->macroblockMotion[neighbor];
            if (motion) {
                *(unsigned int *)&nearest = motion;
                found = 2;
                break;
            }
        }
    }
    index = i;

    for (i = index + 1; i < 12; ++i) {
        neighbor = pbi->motionNeighborOffsets[i] + base;
        if (lbl_806093B8[pbi->macroblockModes[neighbor]] == frame) {
            motion = *(unsigned int *)&pbi->macroblockMotion[neighbor];
            if (motion != *(unsigned int *)&nearest && motion != 0) {
                *(unsigned int *)&nextNearest = motion;
                found = 0;
                break;
            }
        }
    }

    if (frame == 1) {
        *type = found;
        pbi->lastNearestIndex = index;
        pbi->lastNearestMotion = nearest;
        pbi->lastNextNearestMotion = nextNearest;
    } else {
        pbi->goldenNearestIndex = index;
        pbi->goldenNearestMotion = nearest;
        pbi->goldenNextNearestMotion = nextNearest;
    }
}

// Build a block's prediction from the reference frame its mode names, blending neighboring pixels when the
// motion vector falls between them. The stream picks a sharper or a softer blend per frame, or leaves it
// to the length of the vector and the detail in the block.
void VP6_PredictFilteredBlock(PB_INSTANCE *pbi, short *dest, unsigned int block)
{
    int shift = pbi->motionShift;
    int mask = pbi->motionMask;
    const unsigned char *reference = pbi->lastFrame;
    const unsigned char *source;
    int x, y;
    int pitch;
    int offset;
    unsigned int limit;
    int first, second;
    int row, column;

    if (lbl_806093B8[pbi->blockMode] == 2)
        reference = pbi->goldenFrame;

    if (pbi->profile == 0 || pbi->filterType == 0) {
        column = pbi->blockMotion[block].x;
        row = pbi->blockMotion[block].y;
        x = column & mask;
        y = row & mask;

        // Whole pixels, rounded toward zero.
        column += mask & (column >> 31);
        column >>= shift;
        row += mask & (row >> 31);
        row >>= shift;

        pitch = pbi->blockPitch;
        first = second = 0;
        offset = pbi->referencePitch * row + column;
        source = reference + pbi->reconstructionOffset + offset;
    } else {
        // The block edges inside the reference are smoothed first, in a copy that has a margin of two.
        VP6_PredictFiltered(pbi, reference + pbi->reconstructionOffset, pbi->blockMotion[block].x,
                            pbi->blockMotion[block].y);
        pitch = 16;
        source = pbi->predictionArea;
        first = second = 2 * 16 + 2;
        x = pbi->blockMotion[block].x & pbi->motionMask;
        y = pbi->blockMotion[block].y & pbi->motionMask;
    }

    // The second pixel to blend with lies in the direction of the vector.
    if (x)
        second += pbi->blockMotion[block].x > 0 ? 1 : -1;
    if (y)
        second += pbi->blockMotion[block].y > 0 ? pitch : -pitch;

    if (first != second) {
        if (block <= 3) {
            x <<= 1;
            y <<= 1;
            if (pbi->profile == 0) {
                lbl_806EF444(source + first, source + second, dest, pitch, x, y, 0);
            } else if (pbi->filterMode == 2) {
                limit = pbi->filterMotionLimit ? 4 << (pbi->filterMotionLimit - 1) : 128;
                if (pbi->filterMotionLimit > 0
                    && (abs(pbi->blockMotion[block].x) > limit || abs(pbi->blockMotion[block].y) > limit)) {
                    lbl_806EF444(source + first, source + second, dest, pitch, x, y, 0);
                } else if (pbi->filterVarianceLimit) {
                    unsigned int variance = Var16Point(source + first, pitch);
                    lbl_806EF444(source + first, source + second, dest, pitch, x, y,
                                 variance >= pbi->filterVarianceLimit);
                } else {
                    lbl_806EF444(source + first, source + second, dest, pitch, x, y, 1);
                }
            } else {
                lbl_806EF444(source + first, source + second, dest, pitch, x, y, pbi->filterMode == 1);
            }
        } else {
            lbl_806EF444(source + first, source + second, dest, pitch, x, y, 0);
        }
    } else {
        lbl_806EF430(source + first, dest, pitch);
    }
}

// Combine the residual with the selected reference predictor or reconstruct an intra block.
void VP6_ReconstructBlock(PB_INSTANCE *pbi, unsigned int block)
{
    int mode = pbi->blockMode;
    if (mode == 0) {
        lbl_806EF418(pbi->prediction, pbi->currentFrame + pbi->reconstructionOffset,
                     pbi->lastFrame + pbi->reconstructionOffset, pbi->residual, pbi->blockPitch);
    } else if (ModeUsesMC[mode] != 0) {
        VP6_PredictFilteredBlock(pbi, pbi->prediction, block);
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

// Turn a block coded on its own into pixels: residual plus middle gray, kept within a byte.
void ScalarReconIntra_GC(short *block, unsigned char *dest, const short *residual, int pitch)
{
    // 0 to 3: a row of eight pixels, 4: middle gray.
    asm("psq_l       4, 0(%0), 1, 0\n"
        "mtctr       %1\n"
        "ps_merge00  4, 4, 4\n"
        "1:\n"
        "psq_l       0, 0(%2), 0, 5\n"
        "psq_l       1, 4(%2), 0, 5\n"
        "psq_l       2, 8(%2), 0, 5\n"
        "psq_l       3, 12(%2), 0, 5\n"
        "addi        %2, %2, 16\n"
        "ps_add      0, 0, 4\n"
        "ps_add      1, 1, 4\n"
        "ps_add      2, 2, 4\n"
        "ps_add      3, 3, 4\n"
        "psq_st      0, 0(%3), 0, 2\n"
        "psq_st      1, 2(%3), 0, 2\n"
        "psq_st      2, 4(%3), 0, 2\n"
        "psq_st      3, 6(%3), 0, 2\n"
        "add         %3, %3, %4\n"
        "bdnz        1b"
        : : "b"(&lbl_806EE9D0), "r"(8), "b"(residual), "b"(dest), "r"(pitch));
}

// Add the residual to a block copied straight from the reference frame.
void ScalarReconInter_GC(short *block, unsigned char *dest, const unsigned char *reference, const short *residual,
                         int pitch)
{
    // 0 to 3: a row of the reference, 4 to 7: its residual.
    asm("mtctr       %0\n"
        "1:\n"
        "psq_l       0, 0(%1), 0, 2\n"
        "psq_l       1, 2(%1), 0, 2\n"
        "psq_l       2, 4(%1), 0, 2\n"
        "psq_l       3, 6(%1), 0, 2\n"
        "add         %1, %1, %4\n"
        "psq_l       4, 0(%2), 0, 5\n"
        "psq_l       5, 4(%2), 0, 5\n"
        "psq_l       6, 8(%2), 0, 5\n"
        "psq_l       7, 12(%2), 0, 5\n"
        "addi        %2, %2, 16\n"
        "ps_add      0, 0, 4\n"
        "ps_add      1, 1, 5\n"
        "ps_add      2, 2, 6\n"
        "ps_add      3, 3, 7\n"
        "psq_st      0, 0(%3), 0, 2\n"
        "psq_st      1, 2(%3), 0, 2\n"
        "psq_st      2, 4(%3), 0, 2\n"
        "psq_st      3, 6(%3), 0, 2\n"
        "add         %3, %3, %4\n"
        "bdnz        1b"
        : : "r"(8), "b"(reference), "b"(residual), "b"(dest), "r"(pitch));
}

// Add the residual to a block that was predicted into a buffer of its own.
void ReconBlock_GC(const short *prediction, const short *residual, unsigned char *dest, int pitch)
{
    // 0 to 3: a row of the prediction, 4 to 7: its residual.
    asm("mtctr       %0\n"
        "1:\n"
        "psq_l       0, 0(%1), 0, 5\n"
        "psq_l       1, 4(%1), 0, 5\n"
        "psq_l       2, 8(%1), 0, 5\n"
        "psq_l       3, 12(%1), 0, 5\n"
        "addi        %1, %1, 16\n"
        "psq_l       4, 0(%2), 0, 5\n"
        "psq_l       5, 4(%2), 0, 5\n"
        "psq_l       6, 8(%2), 0, 5\n"
        "psq_l       7, 12(%2), 0, 5\n"
        "addi        %2, %2, 16\n"
        "ps_add      0, 0, 4\n"
        "ps_add      1, 1, 5\n"
        "ps_add      2, 2, 6\n"
        "ps_add      3, 3, 7\n"
        "psq_st      0, 0(%3), 0, 2\n"
        "psq_st      1, 2(%3), 0, 2\n"
        "psq_st      2, 4(%3), 0, 2\n"
        "psq_st      3, 6(%3), 0, 2\n"
        "add         %3, %3, %4\n"
        "bdnz        1b"
        : : "r"(8), "b"(prediction), "b"(residual), "b"(dest), "r"(pitch));
}

// The inverse transforms keep the cosine table in 0 to 7 and work on two rows, or two columns, at a time: the
// eight inputs of a one-dimensional transform go in 8 to 15, one row in each half, and come out in the same place.

#define SAVE_REGISTERS \
    "stwu        1, -0x98(1)\n" \
    "stfd        14, 0x08(1)\n" \
    "stfd        15, 0x10(1)\n" \
    "stfd        16, 0x18(1)\n" \
    "stfd        17, 0x20(1)\n" \
    "stfd        18, 0x28(1)\n" \
    "stfd        19, 0x30(1)\n" \
    "stfd        20, 0x38(1)\n" \
    "stfd        21, 0x40(1)\n" \
    "stfd        22, 0x48(1)\n" \
    "stfd        23, 0x50(1)\n" \
    "stfd        24, 0x58(1)\n" \
    "stfd        25, 0x60(1)\n" \
    "stfd        26, 0x68(1)\n" \
    "stfd        27, 0x70(1)\n" \
    "stfd        28, 0x78(1)\n" \
    "stfd        29, 0x80(1)\n" \
    "stfd        30, 0x88(1)\n" \
    "stfd        31, 0x90(1)\n"

#define RESTORE_REGISTERS \
    "lfd         14, 0x08(1)\n" \
    "lfd         15, 0x10(1)\n" \
    "lfd         16, 0x18(1)\n" \
    "lfd         17, 0x20(1)\n" \
    "lfd         18, 0x28(1)\n" \
    "lfd         19, 0x30(1)\n" \
    "lfd         20, 0x38(1)\n" \
    "lfd         21, 0x40(1)\n" \
    "lfd         22, 0x48(1)\n" \
    "lfd         23, 0x50(1)\n" \
    "lfd         24, 0x58(1)\n" \
    "lfd         25, 0x60(1)\n" \
    "lfd         26, 0x68(1)\n" \
    "lfd         27, 0x70(1)\n" \
    "lfd         28, 0x78(1)\n" \
    "lfd         29, 0x80(1)\n" \
    "lfd         30, 0x88(1)\n" \
    "lfd         31, 0x90(1)\n" \
    "addi        1, 1, 0x98\n"

#define LOAD_COSINES \
    "lis         11, IdctCosinesGC@ha\n" \
    "addi        11, 11, IdctCosinesGC@l\n" \
    "mflr        6\n" \
    "psq_l       0, 0x00(11), 1, 0\n" \
    "psq_l       1, 0x04(11), 1, 0\n" \
    "psq_l       2, 0x08(11), 1, 0\n" \
    "psq_l       3, 0x0c(11), 1, 0\n" \
    "psq_l       4, 0x10(11), 1, 0\n" \
    "psq_l       5, 0x14(11), 1, 0\n" \
    "psq_l       6, 0x18(11), 1, 0\n" \
    "psq_l       7, 0x1c(11), 1, 0\n" \
    "ps_merge00  0, 0, 0\n" \
    "ps_merge00  1, 1, 1\n" \
    "ps_merge00  2, 2, 2\n" \
    "ps_merge00  3, 3, 3\n" \
    "ps_merge00  4, 4, 4\n" \
    "ps_merge00  5, 5, 5\n" \
    "ps_merge00  6, 6, 6\n" \
    "ps_merge00  7, 7, 7\n"

// Scale two inputs of two rows by their quantizers. The coefficients are in the order of the stream, so
// each is named by its place there: input i of both rows, then input j of both rows.
#define LOAD_INPUTS(i, i0, i1, j, j0, j1) \
    "psq_l       16, 2*" #i0 "(3), 1, 5\n" \
    "psq_l       17, 2*" #j0 "(3), 1, 5\n" \
    "psq_l       18, 2*" #i1 "(3), 1, 5\n" \
    "psq_l       19, 2*" #j1 "(3), 1, 5\n" \
    "psq_l       20, 2*" #i0 "(4), 1, 5\n" \
    "psq_l       21, 2*" #j0 "(4), 1, 5\n" \
    "psq_l       22, 2*" #i1 "(4), 1, 5\n" \
    "psq_l       23, 2*" #j1 "(4), 1, 5\n" \
    "ps_merge00  16, 16, 18\n" \
    "ps_merge00  17, 17, 19\n" \
    "ps_merge00  20, 20, 22\n" \
    "ps_merge00  21, 21, 23\n" \
    "ps_mul      8+" #i ", 16, 20\n" \
    "ps_mul      8+" #j ", 17, 21\n"

// Write out two finished rows.
#define STORE_ROWS(row) \
    "ps_merge00  16, 8, 9\n" \
    "ps_merge00  17, 10, 11\n" \
    "ps_merge00  18, 12, 13\n" \
    "ps_merge00  19, 14, 15\n" \
    "ps_merge11  20, 8, 9\n" \
    "ps_merge11  21, 10, 11\n" \
    "ps_merge11  22, 12, 13\n" \
    "ps_merge11  23, 14, 15\n" \
    "psq_st      16, 16*" #row "+0(5), 0, 5\n" \
    "psq_st      17, 16*" #row "+4(5), 0, 5\n" \
    "psq_st      18, 16*" #row "+8(5), 0, 5\n" \
    "psq_st      19, 16*" #row "+12(5), 0, 5\n" \
    "psq_st      20, 16*" #row "+16(5), 0, 5\n" \
    "psq_st      21, 16*" #row "+20(5), 0, 5\n" \
    "psq_st      22, 16*" #row "+24(5), 0, 5\n" \
    "psq_st      23, 16*" #row "+28(5), 0, 5\n"

// Write out two finished columns, with a half added for the final shift to round with.
#define STORE_COLUMNS \
    "ps_add      8, 8, 0\n" \
    "ps_add      9, 9, 0\n" \
    "ps_add      10, 10, 0\n" \
    "ps_add      11, 11, 0\n" \
    "ps_add      12, 12, 0\n" \
    "ps_add      13, 13, 0\n" \
    "ps_add      14, 14, 0\n" \
    "ps_add      15, 15, 0\n" \
    "psq_st      8, 0x00(5), 0, 5\n" \
    "psq_st      9, 0x10(5), 0, 5\n" \
    "psq_st      10, 0x20(5), 0, 5\n" \
    "psq_st      11, 0x30(5), 0, 5\n" \
    "psq_st      12, 0x40(5), 0, 5\n" \
    "psq_st      13, 0x50(5), 0, 5\n" \
    "psq_st      14, 0x60(5), 0, 5\n" \
    "psq_st      15, 0x70(5), 0, 5\n" \
    "addi        5, 5, 4\n"

// Divide the whole block by 16, four values at a time.
#define SCALE_BLOCK \
    "li          0, 16\n" \
    "subi        5, 5, 16\n" \
    "mtctr       0\n" \
    "4:\n" \
    "lha         7, 0(5)\n" \
    "lha         8, 2(5)\n" \
    "lha         9, 4(5)\n" \
    "lha         10, 6(5)\n" \
    "srawi       7, 7, 4\n" \
    "srawi       8, 8, 4\n" \
    "srawi       9, 9, 4\n" \
    "srawi       10, 10, 4\n" \
    "sth         7, 0(5)\n" \
    "sth         8, 2(5)\n" \
    "sth         9, 4(5)\n" \
    "sth         10, 6(5)\n" \
    "addi        5, 5, 8\n" \
    "bdnz        4b\n"

// Turn a block's coefficients into pixel differences, for a block that may use all 64 of them.
void IDctSlow_GC(const short *coefficients, const short *quant, short *residual)
{
    asm(SAVE_REGISTERS
        LOAD_COSINES

        // Rows 0 and 1.
        LOAD_INPUTS(0, 0, 2, 1, 1, 4)
        LOAD_INPUTS(2, 5, 7, 3, 6, 13)
        LOAD_INPUTS(4, 14, 16, 5, 15, 26)
        LOAD_INPUTS(6, 27, 29, 7, 28, 42)
        "bl          1f\n"
        "b           2f\n"

        // The one-dimensional transform.
        "1:\n"
        "ps_mul      16, 1, 9\n"
        "ps_mul      17, 3, 11\n"
        "ps_mul      18, 7, 9\n"
        "ps_mul      19, 3, 13\n"
        "ps_madd     16, 7, 15, 16\n"
        "ps_madd     17, 5, 13, 17\n"
        "ps_nmsub    18, 1, 15, 18\n"
        "ps_nmsub    19, 5, 11, 19\n"
        "ps_sub      20, 16, 17\n"
        "ps_add      17, 16, 17\n"
        "ps_sub      21, 18, 19\n"
        "ps_add      19, 19, 19\n"
        "ps_mul      16, 4, 20\n"
        "ps_mul      18, 4, 21\n"
        "ps_add      20, 8, 12\n"
        "ps_mul      21, 2, 10\n"
        "ps_sub      22, 8, 12\n"
        "ps_mul      23, 6, 10\n"
        "ps_mul      20, 4, 20\n"
        "ps_madd     21, 6, 14, 21\n"
        "ps_mul      22, 4, 22\n"
        "ps_nmsub    23, 2, 14, 23\n"
        "ps_sub      24, 20, 21\n"
        "ps_add      21, 20, 21\n"
        "ps_add      25, 22, 16\n"
        "ps_sub      26, 18, 23\n"
        "ps_sub      22, 22, 16\n"
        "ps_add      23, 18, 23\n"
        "ps_add      8, 21, 17\n"
        "ps_sub      15, 21, 17\n"
        "ps_add      9, 25, 23\n"
        "ps_sub      10, 25, 23\n"
        "ps_add      11, 24, 19\n"
        "ps_sub      12, 24, 19\n"
        "ps_add      13, 22, 26\n"
        "ps_sub      14, 22, 26\n"
        "blr\n"

        "2:\n"
        STORE_ROWS(0)

        // Rows 2 and 3.
        LOAD_INPUTS(0, 3, 9, 1, 8, 11)
        LOAD_INPUTS(2, 12, 18, 3, 17, 24)
        LOAD_INPUTS(4, 25, 31, 5, 30, 40)
        LOAD_INPUTS(6, 41, 44, 7, 43, 53)
        "bl          1b\n"
        STORE_ROWS(2)

        // Rows 4 and 5.
        LOAD_INPUTS(0, 10, 20, 1, 19, 22)
        LOAD_INPUTS(2, 23, 33, 3, 32, 38)
        LOAD_INPUTS(4, 39, 46, 5, 45, 51)
        LOAD_INPUTS(6, 52, 55, 7, 54, 60)
        "bl          1b\n"
        STORE_ROWS(4)

        // Rows 6 and 7.
        LOAD_INPUTS(0, 21, 35, 1, 34, 36)
        LOAD_INPUTS(2, 37, 48, 3, 47, 49)
        LOAD_INPUTS(4, 50, 57, 5, 56, 58)
        LOAD_INPUTS(6, 59, 62, 7, 61, 63)
        "bl          1b\n"
        STORE_ROWS(6)

        // The columns, two at a time.
        "li          0, 4\n"
        "mtctr       0\n"
        "3:\n"
        "psq_l       8, 0x00(5), 0, 5\n"
        "psq_l       9, 0x10(5), 0, 5\n"
        "psq_l       10, 0x20(5), 0, 5\n"
        "psq_l       11, 0x30(5), 0, 5\n"
        "psq_l       12, 0x40(5), 0, 5\n"
        "psq_l       13, 0x50(5), 0, 5\n"
        "psq_l       14, 0x60(5), 0, 5\n"
        "psq_l       15, 0x70(5), 0, 5\n"
        "bl          1b\n"
        STORE_COLUMNS
        "bdnz        3b\n"

        SCALE_BLOCK
        "mtlr        6\n"
        RESTORE_REGISTERS);
}

// The same for a block that uses only the first ten coefficients, which all lie in its top left corner: the
// last four rows are zero, and so are inputs 4 to 7 of every row and column.
void IDct10_GC(const short *coefficients, const short *quant, short *residual)
{
    asm(SAVE_REGISTERS
        LOAD_COSINES

        // Rows 0 and 1.
        LOAD_INPUTS(0, 0, 2, 1, 1, 4)
        LOAD_INPUTS(2, 5, 7, 3, 6, 13)
        "bl          1f\n"
        "b           2f\n"

        // The one-dimensional transform of four inputs.
        "1:\n"
        "ps_neg      19, 11\n"
        "ps_mul      16, 1, 9\n"
        "ps_mul      17, 3, 11\n"
        "ps_mul      18, 7, 9\n"
        "ps_mul      19, 5, 19\n"
        "ps_sub      20, 16, 17\n"
        "ps_add      17, 16, 17\n"
        "ps_sub      21, 18, 19\n"
        "ps_add      19, 19, 19\n"
        "ps_mul      16, 4, 20\n"
        "ps_mul      18, 4, 21\n"
        "ps_mul      20, 4, 8\n"
        "ps_mul      21, 2, 10\n"
        "ps_mul      23, 6, 10\n"
        "ps_sub      24, 20, 21\n"
        "ps_add      21, 20, 21\n"
        "ps_add      25, 20, 16\n"
        "ps_sub      26, 18, 23\n"
        "ps_sub      22, 20, 16\n"
        "ps_add      23, 18, 23\n"
        "ps_add      8, 21, 17\n"
        "ps_sub      15, 21, 17\n"
        "ps_add      9, 25, 23\n"
        "ps_sub      10, 25, 23\n"
        "ps_add      11, 24, 19\n"
        "ps_sub      12, 24, 19\n"
        "ps_add      13, 22, 26\n"
        "ps_sub      14, 22, 26\n"
        "blr\n"

        "2:\n"
        STORE_ROWS(0)

        // Rows 2 and 3.
        LOAD_INPUTS(0, 3, 9, 1, 8, 11)
        LOAD_INPUTS(2, 12, 18, 3, 17, 24)
        "bl          1b\n"
        STORE_ROWS(2)

        // The columns, two at a time.
        "li          0, 4\n"
        "mtctr       0\n"
        "3:\n"
        "psq_l       8, 0x00(5), 0, 5\n"
        "psq_l       9, 0x10(5), 0, 5\n"
        "psq_l       10, 0x20(5), 0, 5\n"
        "psq_l       11, 0x30(5), 0, 5\n"
        "bl          1b\n"
        STORE_COLUMNS
        "bdnz        3b\n"

        SCALE_BLOCK
        "mtlr        6\n"
        RESTORE_REGISTERS);
}

// A block with only a DC coefficient has the same residual at every pixel.
void IDct1_GC(const short *coefficients, const short *quant, short *residual)
{
    unsigned int *output = (unsigned int *)residual;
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

// Widen a block of pixels, whole-pixel motion included, into the prediction buffer.
void UnpackBlock_GC(const unsigned char *source, short *dest, int pitch)
{
    asm("mtctr       %0\n"
        "1:\n"
        "psq_l       0, 0(%1), 0, 2\n"
        "psq_l       1, 2(%1), 0, 2\n"
        "psq_l       2, 4(%1), 0, 2\n"
        "psq_l       3, 6(%1), 0, 2\n"
        "add         %1, %1, %3\n"
        "psq_st      0, 0(%2), 0, 5\n"
        "psq_st      1, 4(%2), 0, 5\n"
        "psq_st      2, 8(%2), 0, 5\n"
        "psq_st      3, 12(%2), 0, 5\n"
        "addi        %2, %2, 16\n"
        "bdnz        1b"
        : : "r"(8), "b"(source), "b"(dest), "r"(pitch));
}

// Blend each pixel of a block with the one a step after it, which is to its right or below it.
void FilterBlock1dBil_GC(const unsigned char *source, short *dest, int pitch, int step, const int *weights)
{
    // 0 to 3: a row, 4 to 7: the pixels to blend it with, 8 and 9: the two weights, 10: rounding.
    asm("psq_l       8, 3(%6), 1, 2\n"
        "psq_l       9, 7(%6), 1, 2\n"
        "psq_l       10, 0(%0), 1, 0\n"
        "mtctr       %1\n"
        "add         %5, %2, %5\n"
        "ps_merge00  10, 10, 10\n"
        "1:\n"
        "psq_l       0, 0(%2), 0, 2\n"
        "psq_l       1, 2(%2), 0, 2\n"
        "psq_l       2, 4(%2), 0, 2\n"
        "psq_l       3, 6(%2), 0, 2\n"
        "add         %2, %2, %4\n"
        "psq_l       4, 0(%5), 0, 2\n"
        "psq_l       5, 2(%5), 0, 2\n"
        "psq_l       6, 4(%5), 0, 2\n"
        "psq_l       7, 6(%5), 0, 2\n"
        "add         %5, %5, %4\n"
        "ps_madds0   0, 0, 8, 10\n"
        "ps_madds0   1, 1, 8, 10\n"
        "ps_madds0   2, 2, 8, 10\n"
        "ps_madds0   3, 3, 8, 10\n"
        "ps_madds0   0, 4, 9, 0\n"
        "ps_madds0   1, 5, 9, 1\n"
        "ps_madds0   2, 6, 9, 2\n"
        "ps_madds0   3, 7, 9, 3\n"
        "psq_st      0, 0(%3), 0, 6\n"
        "psq_st      1, 4(%3), 0, 6\n"
        "psq_st      2, 8(%3), 0, 6\n"
        "psq_st      3, 12(%3), 0, 6\n"
        "addi        %3, %3, 16\n"
        "bdnz        1b"
        : : "b"(&lbl_806EE9D4), "r"(8), "b"(source), "b"(dest), "r"(pitch), "b"(step), "b"(weights));
}

// Blend a block sideways, one row more than it has, then blend each row of that with the row below it.
void FilterBlock2dBil_GC(const unsigned char *source, short *dest, int pitch, const int *horizontal,
                         const int *vertical)
{
    // 0 to 3: a row, 4 to 7: the pixels to blend it with, 8 and 9: the two weights, 10: rounding.
    asm("psq_l       8, 3(%6), 1, 2\n"
        "psq_l       9, 7(%6), 1, 2\n"
        "psq_l       10, 0(%1), 1, 0\n"
        "mtctr       %2\n"
        "addi        %6, %3, 1\n"
        "ps_merge00  10, 10, 10\n"
        "1:\n"
        "psq_l       0, 0(%3), 0, 2\n"
        "psq_l       1, 2(%3), 0, 2\n"
        "psq_l       2, 4(%3), 0, 2\n"
        "psq_l       3, 6(%3), 0, 2\n"
        "add         %3, %3, %5\n"
        "psq_l       4, 0(%6), 0, 2\n"
        "psq_l       5, 2(%6), 0, 2\n"
        "psq_l       6, 4(%6), 0, 2\n"
        "psq_l       7, 6(%6), 0, 2\n"
        "add         %6, %6, %5\n"
        "ps_madds0   0, 0, 8, 10\n"
        "ps_madds0   1, 1, 8, 10\n"
        "ps_madds0   2, 2, 8, 10\n"
        "ps_madds0   3, 3, 8, 10\n"
        "ps_madds0   0, 4, 9, 0\n"
        "ps_madds0   1, 5, 9, 1\n"
        "ps_madds0   2, 6, 9, 2\n"
        "ps_madds0   3, 7, 9, 3\n"
        "psq_st      0, 0(%0), 0, 6\n"
        "psq_st      1, 4(%0), 0, 6\n"
        "psq_st      2, 8(%0), 0, 6\n"
        "psq_st      3, 12(%0), 0, 6\n"
        "addi        %0, %0, 16\n"
        "bdnz        1b\n"

        // Back to the first row of what that left, to blend it downward.
        "li          %2, 8\n"
        "subi        %3, %0, 9*16\n"
        "psq_l       8, 3(%7), 1, 2\n"
        "psq_l       9, 7(%7), 1, 2\n"
        "mtctr       %2\n"
        "addi        %6, %3, 16\n"
        "2:\n"
        "psq_l       0, 0(%3), 0, 3\n"
        "psq_l       1, 4(%3), 0, 3\n"
        "psq_l       2, 8(%3), 0, 3\n"
        "psq_l       3, 12(%3), 0, 3\n"
        "addi        %3, %3, 16\n"
        "psq_l       4, 0(%6), 0, 3\n"
        "psq_l       5, 4(%6), 0, 3\n"
        "psq_l       6, 8(%6), 0, 3\n"
        "psq_l       7, 12(%6), 0, 3\n"
        "addi        %6, %6, 16\n"
        "ps_madds0   0, 0, 8, 10\n"
        "ps_madds0   1, 1, 8, 10\n"
        "ps_madds0   2, 2, 8, 10\n"
        "ps_madds0   3, 3, 8, 10\n"
        "ps_madds0   0, 4, 9, 0\n"
        "ps_madds0   1, 5, 9, 1\n"
        "ps_madds0   2, 6, 9, 2\n"
        "ps_madds0   3, 7, 9, 3\n"
        "psq_st      0, 0(%4), 0, 6\n"
        "psq_st      1, 4(%4), 0, 6\n"
        "psq_st      2, 8(%4), 0, 6\n"
        "psq_st      3, 12(%4), 0, 6\n"
        "addi        %4, %4, 16\n"
        "bdnz        2b"
        : : "b"(lbl_8069C7A8), "b"(&lbl_806EE9D4), "r"(8 + 1), "b"(source), "b"(dest), "r"(pitch),
            "b"(horizontal), "b"(vertical));
}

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
            FilterBlock1dBil_GC(first, dest, pitch, 1, BilinearFiltersGC[x]);
        } else if (offset == pitch) {
            FilterBlock1dBil_GC(first, dest, pitch, pitch, BilinearFiltersGC[y]);
        } else if (offset == pitch - 1) {
            FilterBlock2dBil_GC(first - 1, dest, pitch, BilinearFiltersGC[x], BilinearFiltersGC[y]);
        } else {
            FilterBlock2dBil_GC(first, dest, pitch, BilinearFiltersGC[x], BilinearFiltersGC[y]);
        }
    } else if (offset == 1) {
        FilterBlock1d(first, dest, pitch, 1, 8, 8, BicubicFiltersGC[x]);
    } else if (offset == pitch) {
        FilterBlock1d(first, dest, pitch, pitch, 8, 8, BicubicFiltersGC[y]);
    } else if (offset == pitch - 1) {
        FilterBlock2d(first - 1, dest, pitch, BicubicFiltersGC[x], BicubicFiltersGC[y]);
    } else {
        FilterBlock2d(first, dest, pitch, BicubicFiltersGC[x], BicubicFiltersGC[y]);
    }
}
