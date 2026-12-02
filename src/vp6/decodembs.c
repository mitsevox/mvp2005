#include "pb_globals.h"
#include <string.h>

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
                const unsigned char *probability = &pbi->acProbability[plane * 3 * 6 * 11 + previous * 6 * 11 + band * 11];
                BoolTreeToHuffCodes(probability, pbi->acHuffFrequency[previous][plane][band]);
                VP6_BuildHuffTree(pbi->acHuffTree[previous][plane][band], pbi->acHuffFrequency[previous][plane][band], 12);
                VP6_BuildHuffLookupTable(pbi->acHuffTree[previous][plane][band], pbi->acHuffLookup[previous][plane][band]);
                VP6_CreateCodeArray(pbi->acHuffTree[previous][plane][band], 0,
                    pbi->acHuffCode[previous][plane][band], pbi->acHuffLength[previous][plane][band], 0, 0);
            }
        }
    }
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
