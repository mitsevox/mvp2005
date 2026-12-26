#include "criticalpath.h"
#include "decodemode.h"
#include "decodemv.h"
#include "dframer.h"
#include "pb_globals.h"
#include "tokenentropy.h"
#include <string.h>

// A token's smallest value, and the probabilities of the extra bits added to it.
typedef struct {
    unsigned short base;
    short extraBits;
    unsigned char probability[12];
} TOKEN_VALUE;

const TOKEN_VALUE lbl_806084B4[12] = {
    { 0, -1, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 1,  0, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 2,  0, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 3,  0, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 4,  0, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 5,  0, {159,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    { 7,  1, {145, 165,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    {11,  2, {140, 148, 173,   0,   0,   0,   0,   0,   0,   0,   0,   0}},
    {19,  3, {135, 140, 155, 176,   0,   0,   0,   0,   0,   0,   0,   0}},
    {35,  4, {130, 134, 141, 157, 180,   0,   0,   0,   0,   0,   0,   0}},
    {67, 10, {129, 130, 133, 140, 153, 177, 196, 230, 243, 254, 254,   0}},
    { 0, -1, {  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0}}
};

// Scan band of each coefficient position.
const int VP6_CoeffToBand[65] = {
    -1,  0,  1,  1,  1,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,
     3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
     4,  4,  4,  4,  4,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,
     5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,
     7
};

#define PROBABILITY(a, b) (((a) * (b)) >> 8)

// Traverse DC first, then visit AC coefficients by the stream's scan bands.
void BuildScanOrder(PB_INSTANCE *pbi, const unsigned char *bands)
{
    unsigned int i, scanEnd;
    int j;

    pbi->coefficientScan[0] = 0;
    scanEnd = 1;
    for (i = 0; i < 16; ++i) {
        for (j = 1; j < 64; ++j) {
            if (bands[j] == i) {
                pbi->coefficientScan[scanEnd] = j;
                ++scanEnd;
            }
        }
    }
    scanEnd = 0;
    for (i = 0; i < 64; ++i) {
        if (pbi->coefficientScan[i] > scanEnd) {
            scanEnd = pbi->coefficientScan[i];
        }
        pbi->coefficientScanLimit[i] = scanEnd;
        if (pbi->version > 6) {
            pbi->coefficientScanLimit[i] = scanEnd + 1;
        }
    }
}

// Convert the coefficient decisions into weights for the Huffman tree.
void BoolTreeToHuffCodes(const unsigned char *probability, int *frequency)
{
    unsigned int remaining, branch;

    frequency[11] = PROBABILITY((unsigned int)probability[0], probability[1]);
    frequency[0] = PROBABILITY((unsigned int)probability[0], 255 - probability[1]);
    remaining = 255 - probability[0];
    frequency[1] = PROBABILITY(remaining, probability[2]);
    remaining = PROBABILITY(remaining, 255 - probability[2]);
    branch = PROBABILITY(remaining, probability[3]);
    frequency[2] = PROBABILITY(branch, probability[4]);
    branch = PROBABILITY(branch, 255 - probability[4]);
    frequency[3] = PROBABILITY(branch, probability[5]);
    frequency[4] = PROBABILITY(branch, 255 - probability[5]);
    remaining = PROBABILITY(remaining, 255 - probability[3]);
    branch = PROBABILITY(remaining, probability[6]);
    frequency[5] = PROBABILITY(branch, probability[7]);
    frequency[6] = PROBABILITY(branch, 255 - probability[7]);
    remaining = PROBABILITY(remaining, 255 - probability[6]);
    branch = PROBABILITY(remaining, probability[8]);
    frequency[7] = PROBABILITY(branch, probability[9]);
    frequency[8] = PROBABILITY(branch, 255 - probability[9]);
    remaining = PROBABILITY(remaining, 255 - probability[8]);
    frequency[9] = PROBABILITY(remaining, probability[10]);
    frequency[10] = PROBABILITY(remaining, 255 - probability[10]);
}

// Convert the zero-run decisions into weights for the separate Huffman tree.
void ZerosBoolTreeToHuffCodes(const unsigned char *probability, int *frequency)
{
    unsigned int branch;

    branch = PROBABILITY((unsigned int)probability[0], probability[1]);
    frequency[0] = PROBABILITY(branch, probability[2]);
    frequency[1] = PROBABILITY(branch, 255 - probability[2]);
    branch = PROBABILITY((unsigned int)probability[0], 255 - probability[1]);
    frequency[2] = PROBABILITY(branch, probability[3]);
    frequency[3] = PROBABILITY(branch, 255 - probability[3]);
    branch = PROBABILITY(255U - probability[0], probability[4]);
    branch = PROBABILITY(branch, probability[5]);
    frequency[4] = PROBABILITY(branch, probability[6]);
    frequency[5] = PROBABILITY(branch, 255 - probability[6]);
    branch = PROBABILITY(255U - probability[0], probability[4]);
    branch = PROBABILITY(branch, 255 - probability[5]);
    frequency[6] = PROBABILITY(branch, probability[7]);
    frequency[7] = PROBABILITY(branch, 255 - probability[7]);
    branch = PROBABILITY(255U - probability[0], 255 - probability[4]);
    frequency[8] = branch;
}

// Build the fast Huffman codes from the frame's boolean coefficient probabilities.
void ConvertBoolTrees(PB_INSTANCE *pbi)
{
    unsigned int plane, run, band;
    int previous;

    for (plane = 0; plane < 2; ++plane) {
        BoolTreeToHuffCodes(pbi->dcProbability[plane], pbi->dcHuffFrequency[plane]);
        VP6_BuildHuffTree(pbi->dcHuffTree[plane], pbi->dcHuffFrequency[plane], 12);
        VP6_BuildHuffLookupTable(pbi->dcHuffTree[plane], pbi->dcHuffLookup[plane]);
        VP6_CreateCodeArray(pbi->dcHuffTree[plane], 0, pbi->dcHuffCode[plane], pbi->dcHuffLength[plane], 0, 0);
    }
    for (run = 0; run < 2; ++run) {
        ZerosBoolTreeToHuffCodes(pbi->zeroRunProbability[run], pbi->zeroRunHuffFrequency[run]);
        VP6_BuildHuffTree(pbi->zeroRunHuffTree[run], pbi->zeroRunHuffFrequency[run], 9);
        VP6_BuildHuffLookupTable(pbi->zeroRunHuffTree[run], pbi->zeroRunHuffLookup[run]);
        VP6_CreateCodeArray(pbi->zeroRunHuffTree[run], 0, pbi->zeroRunHuffCode[run], pbi->zeroRunHuffLength[run], 0, 0);
    }
    for (previous = 0; previous < 3; ++previous) {
        for (plane = 0; plane < 2; ++plane) {
            for (band = 0; band < 6; ++band) {
                const unsigned char *probability = &pbi->acProbability[AC_PROBABILITY(plane, previous, band, 0)];
                BoolTreeToHuffCodes(probability, pbi->acHuffFrequency[previous][plane][band]);
                VP6_BuildHuffTree(pbi->acHuffTree[previous][plane][band], pbi->acHuffFrequency[previous][plane][band], 12);
                VP6_BuildHuffLookupTable(pbi->acHuffTree[previous][plane][band], pbi->acHuffLookup[previous][plane][band]);
                VP6_CreateCodeArray(pbi->acHuffTree[previous][plane][band], 0,
                    pbi->acHuffCode[previous][plane][band], pbi->acHuffLength[previous][plane][band], 0, 0);
            }
        }
    }
}

// Read the frame's changes to the coefficient probabilities and to the scan order. A key frame gives
// every token it does not resend the last value sent for that branch of the tree.
void VP6_ConfigureEntropyDecoder(PB_INSTANCE *pbi, int frameType)
{
    unsigned int plane, band, i, j;
    int previous;
    unsigned char last[11];

    memset(last, 128, sizeof(last));

    for (plane = 0; plane < 2; ++plane) {
        for (i = 0; i < 11; ++i) {
            if (nDecodeBool(&pbi->br, VP6_DcUpdateProbs[plane][i])) {
                last[i] = VP6_bitread(&pbi->br, 7) << 1;
                last[i] += (last[i] == 0);
                pbi->dcProbability[plane][i] = last[i];
            } else if (frameType == 0) {
                pbi->dcProbability[plane][i] = last[i];
            }
        }
    }

    if (frameType == 0)
        memcpy(pbi->zeroRunProbability, ZeroRunProbDefaults, sizeof(pbi->zeroRunProbability));

    if (nDecodeBool(&pbi->br, 128)) {
        for (i = 1; i < 64; ++i) {
            if (nDecodeBool(&pbi->br, ScanBandUpdateProbs[i]))
                pbi->scanBands[i] = VP6_bitread(&pbi->br, 4);
        }
        BuildScanOrder(pbi, pbi->scanBands);
    }

    for (i = 0; i < 2; ++i) {
        for (j = 0; j < 14; ++j) {
            if (nDecodeBool(&pbi->br, ZrlUpdateProbs[i][j])) {
                pbi->zeroRunProbability[i][j] = VP6_bitread(&pbi->br, 7) << 1;
                pbi->zeroRunProbability[i][j] += (pbi->zeroRunProbability[i][j] == 0);
            }
        }
    }

    for (previous = 0; previous < 3; ++previous) {
        for (plane = 0; plane < 2; ++plane) {
            for (band = 0; band < 6; ++band) {
                for (i = 0; i < 11; ++i) {
                    if (nDecodeBool(&pbi->br, VP6_AcUpdateProbs[previous][plane][band][i])) {
                        last[i] = VP6_bitread(&pbi->br, 7) << 1;
                        last[i] += (last[i] == 0);
                        pbi->acProbability[AC_PROBABILITY(plane, previous, band, i)] = last[i];
                    } else if (frameType == 0) {
                        pbi->acProbability[AC_PROBABILITY(plane, previous, band, i)] = last[i];
                    }
                }
            }
        }
    }

    VP6_ConfigureContexts(pbi);
}

// Start a macroblock row with no prediction history to its left.
void VP6_ResetLeftContext(PB_INSTANCE *pbi)
{
    memset(&pbi->leftContext[0], 0, sizeof(pbi->leftContext[0]));
    memset(&pbi->leftContext[1], 0, sizeof(pbi->leftContext[1]));
    memset(&pbi->leftContext[2], 0, sizeof(pbi->leftContext[2]));
    memset(&pbi->leftContext[3], 0, sizeof(pbi->leftContext[3]));

    pbi->leftContext[3].codingMode = pbi->leftContext[2].codingMode =
        pbi->leftContext[1].codingMode = pbi->leftContext[0].codingMode = -1;
    pbi->leftContext[3].referenceFrame = pbi->leftContext[2].referenceFrame =
        pbi->leftContext[1].referenceFrame = pbi->leftContext[0].referenceFrame = 4;
}

// Reset prediction state above all visible and border blocks before decoding a frame.
void VP6_ResetAboveContext(PB_INSTANCE *pbi)
{
    unsigned int i;

    for (i = 0; i < pbi->yBlocksAcross + 8; ++i) {
        pbi->aboveContextY[i].codingMode = -1;
        pbi->aboveContextY[i].referenceFrame = 4;
        pbi->aboveContextY[i].dc = 0;
        pbi->aboveContextY[i].hasNonzeroDC = 0;
    }

    for (i = 0; i < pbi->yBlocksAcross / 2 + 8; ++i) {
        pbi->aboveContextU[i].codingMode = -1;
        pbi->aboveContextU[i].referenceFrame = 4;
        pbi->aboveContextU[i].hasNonzeroDC = 0;
        pbi->aboveContextU[i].dc = 0;
        pbi->aboveContextV[i].codingMode = -1;
        pbi->aboveContextV[i].referenceFrame = 4;
        pbi->aboveContextV[i].hasNonzeroDC = 0;
        pbi->aboveContextV[i].dc = 0;
    }

    if (pbi->version <= 5) {
        pbi->aboveContextU[1].codingMode = 0;
        pbi->aboveContextU[1].referenceFrame = 0;
        pbi->aboveContextV[1].codingMode = 0;
        pbi->aboveContextV[1].referenceFrame = 0;
    }

    pbi->lastDCV[0] = pbi->lastDCU[0] = 128;
    pbi->lastDCY[0] = 0;
    for (i = 1; i < 3; ++i) {
        pbi->lastDCY[i] = 0;
        pbi->lastDCU[i] = 0;
        pbi->lastDCV[i] = 0;
    }
}

// Read a coefficient's sign, a bit with even odds, without the cost of a call.
static inline int ReadSign(BOOL_CODER *br)
{
    unsigned int range = br->range;
    unsigned int value = br->value;
    int count = br->count;
    unsigned int split = (range + 1) >> 1;
    unsigned int bigSplit = split << 24;
    int sign;

    sign = value >= bigSplit;
    range = sign ? range - split : split;
    if (sign)
        value -= bigSplit;

    value += value;
    range += range;
    if (--count == 0) {
        count = 8;
        value |= br->buffer[br->pos];
        ++br->pos;
    }

    br->count = count;
    br->value = value;
    br->range = range;
    return sign;
}

// Decode one block's coefficients with the arithmetic decoder, each token's odds coming from the size of
// the one before it. Returns how much of the block the inverse transform has to look at.
int VP6_ReadTokensPredictA(PB_INSTANCE *pbi, short *coefficients, unsigned int plane, BLOCK_CONTEXT *above,
                           BLOCK_CONTEXT *left)
{
    const unsigned int *scanOrder = pbi->quantizer->scanOrder;
    const unsigned char *acProbability = &pbi->acProbability[AC_PROBABILITY(plane, 0, 0, 0)];
    const unsigned char *probability;
    const unsigned char *context;
    const unsigned char *zeroRun;
    BOOL_CODER *br;
    unsigned char position;
    int token, previous;
    int value, bits, nonzero, sign;
    unsigned int run;

    if (pbi->separateCoefficients || pbi->profile == 0)
        br = &pbi->coefficientBr;
    else
        br = &pbi->br;

    // The DC coefficient's odds depend on whether the blocks above and to the left had one.
    probability = pbi->dcProbability[plane];
    context = pbi->dcContextProbability[plane][left->hasNonzeroDC + above->hasNonzeroDC];

    if (!nDecodeBool(br, context[0])) {
        previous = 0;
        above->hasNonzeroDC = left->hasNonzeroDC = 0;
    } else {
        above->hasNonzeroDC = left->hasNonzeroDC = 1;
        if (nDecodeBool(br, context[2])) {
            previous = 2;
            if (nDecodeBool(br, context[3])) {
                if (nDecodeBool(br, probability[6])) {
                    if (nDecodeBool(br, probability[8]))
                        token = 9 + nDecodeBool(br, probability[10]);
                    else
                        token = 7 + nDecodeBool(br, probability[9]);
                } else {
                    token = 5 + nDecodeBool(br, probability[7]);
                }

                value = lbl_806084B4[token].base;
                bits = lbl_806084B4[token].extraBits;
                do {
                    value += nDecodeBool(br, lbl_806084B4[token].probability[bits]) << bits;
                    --bits;
                } while (bits >= 0);

                sign = ReadSign(br);
                coefficients[0] = (value ^ -sign) + sign;
            } else {
                if (nDecodeBool(br, context[4]))
                    token = 3 + nDecodeBool(br, probability[5]);
                else
                    token = 2;

                sign = ReadSign(br);
                coefficients[0] = (token ^ -sign) + sign;
            }
        } else {
            previous = 1;
            sign = ReadSign(br);
            coefficients[0] = (1 ^ -sign) + sign;
        }
    }

    position = 1;
    do {
        probability = acProbability + AC_PROBABILITY(0, previous, VP6_CoeffToBand[position], 0);

        // The block cannot end straight after a zero, so that branch is not sent.
        if (position > 1 && previous == 0)
            nonzero = 1;
        else
            nonzero = nDecodeBool(br, probability[0]);

        if (!nonzero) {
            if (!nDecodeBool(br, probability[1])) {
                ++position;
                break;
            }

            previous = 0;
            zeroRun = pbi->zeroRunProbability[0];
            if (position > 5)
                zeroRun = pbi->zeroRunProbability[1];

            if (!nDecodeBool(br, zeroRun[0])) {
                if (!nDecodeBool(br, zeroRun[1]))
                    run = 1 + nDecodeBool(br, zeroRun[2]);
                else
                    run = 3 + nDecodeBool(br, zeroRun[3]);
            } else if (!nDecodeBool(br, zeroRun[4])) {
                if (!nDecodeBool(br, zeroRun[5]))
                    run = 5 + nDecodeBool(br, zeroRun[6]);
                else
                    run = 7 + nDecodeBool(br, zeroRun[7]);
            } else {
                run = nDecodeBool(br, zeroRun[8]);
                run += nDecodeBool(br, zeroRun[9]) << 1;
                run += nDecodeBool(br, zeroRun[10]) << 2;
                run += nDecodeBool(br, zeroRun[11]) << 3;
                run += nDecodeBool(br, zeroRun[12]) << 4;
                run += nDecodeBool(br, zeroRun[13]) << 5;
                run += 9;
            }
            position += run;
        } else {
            if (nDecodeBool(br, probability[2])) {
                previous = 2;
                if (nDecodeBool(br, probability[3])) {
                    if (nDecodeBool(br, probability[6])) {
                        if (nDecodeBool(br, probability[8]))
                            token = 9 + nDecodeBool(br, probability[10]);
                        else
                            token = 7 + nDecodeBool(br, probability[9]);
                    } else {
                        token = 5 + nDecodeBool(br, probability[7]);
                    }

                    value = lbl_806084B4[token].base;
                    bits = lbl_806084B4[token].extraBits;
                    do {
                        value += nDecodeBool(br, lbl_806084B4[token].probability[bits]) << bits;
                        --bits;
                    } while (bits >= 0);

                    sign = ReadSign(br);
                    coefficients[scanOrder[pbi->coefficientScan[position]]] = (value ^ -sign) + sign;
                } else {
                    if (nDecodeBool(br, probability[4]))
                        token = 3 + nDecodeBool(br, probability[5]);
                    else
                        token = 2;

                    sign = ReadSign(br);
                    coefficients[scanOrder[pbi->coefficientScan[position]]] = (token ^ -sign) + sign;
                }
            } else {
                previous = 1;
                sign = ReadSign(br);
                coefficients[scanOrder[pbi->coefficientScan[position]]] = (1 ^ -sign) + sign;
            }
            ++position;
        }
    } while (position < 64);

    --position;
    return pbi->coefficientScanLimit[position];
}

// Decode every macroblock of a frame, after loading or updating the probabilities they are coded with.
// The outer three macroblocks on each side are border and are not in the stream.
void VP6_DecodeFrameMbs(PB_INSTANCE *pbi)
{
    unsigned int row, column, i;
    unsigned int rows = pbi->macroblockRows;
    unsigned int columns = pbi->macroblockColumns;

    if (pbi->frameType != 0) {
        VP6_DecodeModeProbs(pbi);
        VP6_ConfigureMvEntropyDecoder(pbi, pbi->frameType);
        pbi->lastMode = 0;
    } else {
        memcpy(pbi->modeProbability, VP6_BaselineXmittedProbs, sizeof(pbi->modeProbability));
        memcpy(pbi->mvShortProbability, kMvIsShortDefaults, sizeof(pbi->mvShortProbability));
        memcpy(pbi->mvShortTreeProbability, DefaultMvShortProbs, sizeof(pbi->mvShortTreeProbability));
        memcpy(pbi->mvSignProbability, kMvSignDefaults, sizeof(pbi->mvSignProbability));
        memcpy(pbi->mvLongBitProbability, DefaultMvLongProbs, sizeof(pbi->mvLongBitProbability));
        memset(pbi->unknown_67c[0], 128, sizeof(pbi->unknown_67c[0]));
        memset(pbi->unknown_67c[1], 128, sizeof(pbi->unknown_67c[1]));
        memset(pbi->macroblockModes, 1, pbi->macroblockCount);

        if (pbi->config.interlaced == 1)
            memcpy(pbi->scanBands, DefaultInterlacedScanBands, sizeof(pbi->scanBands));
        else
            memcpy(pbi->scanBands, DefaultNonInterlacedScanBands, sizeof(pbi->scanBands));
        BuildScanOrder(pbi, pbi->scanBands);
    }

    VP6_ConfigureEntropyDecoder(pbi, pbi->frameType);

    for (i = 0; i < 64; ++i)
        pbi->mergedScanOrder[i] = pbi->quantizer->scanOrder[pbi->coefficientScan[i]];

    if (pbi->useHuffman)
        ConvertBoolTrees(pbi);

    if (pbi->config.interlaced == 1)
        pbi->interlacedProbability = (unsigned char)VP6_bitread(&pbi->br, 8);

    VP6_ResetAboveContext(pbi);
    memset(pbi->fragmentScratch, 0, 6 * 64 * sizeof(short));

    pbi->dcRunLength[0] = 0;
    pbi->dcRunLength[1] = 0;
    pbi->acRunLength[0] = 0;
    pbi->acRunLength[1] = 0;

    for (row = 3; row < rows - 3; ++row) {
        VP6_ResetLeftContext(pbi);
        for (column = 3; column < columns - 3; ++column)
            VP6_DecodeMacroBlock(pbi, row, column);
    }
}
