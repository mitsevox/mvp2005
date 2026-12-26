#include "duck_mem.h"
#include "quantize.h"
#include <string.h>

// Which dequantization table each block of a macroblock uses: luma or chroma.
const unsigned char kBlockQuantTable[6] = {0, 0, 0, 0, 1, 1};

// Picks the coefficient index builder for the processor.
void (*VP6_BuildQuantIndex)(QUANTIZER *);

// Step sizes from the coarsest to the finest quality: the luma coefficients after the first, the
// same for chroma, then the first (DC) coefficient of luma and of chroma.
const VP6_QUANT_SCALE kLumaAcSteps = {{
    94, 92, 90, 88, 86, 82, 78, 74,
    70, 66, 62, 58, 54, 53, 52, 51,
    50, 49, 48, 47, 46, 45, 44, 43,
    42, 40, 39, 37, 36, 35, 34, 33,
    32, 31, 30, 29, 28, 27, 26, 25,
    24, 23, 22, 21, 20, 19, 18, 17,
    16, 15, 14, 13, 12, 11, 10,  9,
     8,  7,  6,  5,  4,  3,  2,  1
}};

const unsigned int kChromaAcSteps[64] = {
    94, 92, 90, 88, 86, 82, 78, 74,
    70, 66, 62, 58, 54, 53, 52, 51,
    50, 49, 48, 47, 46, 45, 44, 43,
    42, 40, 39, 37, 36, 35, 34, 33,
    32, 31, 30, 29, 28, 27, 26, 25,
    24, 23, 22, 21, 20, 19, 18, 17,
    16, 15, 14, 13, 12, 11, 10,  9,
     8,  7,  6,  5,  4,  3,  2,  1
};

const unsigned short VP6_DcQuant[64] = {
    47, 47, 47, 47, 45, 43, 43, 43, 43, 43, 42, 41, 41, 40, 40, 40,
    40, 35, 35, 35, 35, 33, 33, 33, 33, 32, 32, 32, 27, 27, 26, 26,
    25, 25, 24, 24, 23, 23, 19, 19, 19, 19, 18, 18, 17, 16, 16, 16,
    16, 16, 15, 11, 11, 11, 10, 10,  9,  8,  7,  5,  3,  3,  2,  2
};

const unsigned short kChromaDcSteps[64] = {
    47, 47, 47, 47, 45, 43, 43, 43, 43, 43, 42, 41, 41, 40, 40, 40,
    40, 35, 35, 35, 35, 33, 33, 33, 33, 32, 32, 32, 27, 27, 26, 26,
    25, 25, 24, 24, 23, 23, 19, 19, 19, 19, 18, 18, 17, 16, 16, 16,
    16, 16, 15, 11, 11, 11, 10, 10,  9,  8,  7,  5,  3,  3,  2,  2
};

static const unsigned int zigZagOrder[64] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

static const unsigned int linearScanOrder[64] = {
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63
};

// Restore the frame's index-to-scale lookup to the VP6 defaults.
void VP6_InitQTables(QUANTIZER *quantizer, unsigned char version)
{
    quantizer->acScale = kLumaAcSteps;
}

// Map coefficient positions to zigzag slots and select the generic scan order.
void VP6_BuildQuantIndex_Generic(QUANTIZER *quantizer)
{
    int i;
    quantizer->scanOrder = linearScanOrder;
    for (i = 0; i < 64; ++i) {
        quantizer->quantIndex[zigZagOrder[i]] = i;
    }
}

// Set the DC gains independently from the gains for the other coefficients.
void VP6_init_dequantizer(QUANTIZER *quantizer, int version)
{
    int coefficient;
    for (coefficient = 1; coefficient < 64; ++coefficient) {
        quantizer->dequant[0][quantizer->quantIndex[coefficient]] =
            (unsigned short)kLumaAcSteps.values[quantizer->frameQIndex] << 2;
    }
    quantizer->dequant[0][0] = VP6_DcQuant[quantizer->frameQIndex] << 2;
    for (coefficient = 1; coefficient < 64; ++coefficient) {
        quantizer->dequant[1][quantizer->quantIndex[coefficient]] =
            (unsigned short)kChromaAcSteps[quantizer->frameQIndex] << 2;
    }
    quantizer->dequant[1][0] = kChromaDcSteps[quantizer->frameQIndex] << 2;
}

// Rebuild the scan and dequantization tables only when the scale changes.
void VP6_UpdateQ(QUANTIZER *quantizer, int version)
{
    if (quantizer->acScale.values[quantizer->frameQIndex] != quantizer->lastQScale) {
        quantizer->lastQScale = quantizer->frameQScale;
        VP6_BuildQuantIndex(quantizer);
        VP6_init_dequantizer(quantizer, version);
    }
}

// Release the original allocation addresses and clear both aligned table views.
static void DeleteQuantizerBuffers(QUANTIZER *quantizer)
{
    if (quantizer->dequantAllocation[0] != 0) {
        duck_free(quantizer->dequantAllocation[0]);
    }
    quantizer->dequantAllocation[0] = 0;
    quantizer->dequant[0] = 0;
    if (quantizer->dequantAllocation[1] != 0) {
        duck_free(quantizer->dequantAllocation[1]);
    }
    quantizer->dequantAllocation[1] = 0;
    quantizer->dequant[1] = 0;
}

// Provide two 32-byte-aligned tables and leave neither allocated on failure.
static int AllocateQuantizerBuffers(QUANTIZER *quantizer)
{
    DeleteQuantizerBuffers(quantizer);
    quantizer->dequantAllocation[0] = duck_malloc(64 * sizeof(short) + 32, 0);
    if (quantizer->dequantAllocation[0] != 0) {
        quantizer->dequant[0] = (short *)(((unsigned long)quantizer->dequantAllocation[0] + 31) & ~31UL);
        quantizer->dequantAllocation[1] = duck_malloc(64 * sizeof(short) + 32, 0);
        if (quantizer->dequantAllocation[1] != 0) {
            quantizer->dequant[1] = (short *)(((unsigned long)quantizer->dequantAllocation[1] + 31) & ~31UL);
            return 1;
        }
    }
    DeleteQuantizerBuffers(quantizer);
    return 0;
}

// Release a decoder's quantizer and clear the owning pointer.
void VP6_DeleteQuantizer(QUANTIZER **quantizer)
{
    if (*quantizer != 0) {
        DeleteQuantizerBuffers(*quantizer);
        duck_free(*quantizer);
        *quantizer = 0;
    }
}

// Allocate a quantizer with cleared state and ready-to-use dequantization buffers.
QUANTIZER *VP6_CreateQuantizer(void)
{
    int size = sizeof(QUANTIZER);
    QUANTIZER *quantizer = 0;

    quantizer = duck_malloc(size, 0);
    if (quantizer == 0) {
        return 0;
    }
    memset(quantizer, 0, size);
    if (!AllocateQuantizerBuffers(quantizer)) {
        VP6_DeleteQuantizer(&quantizer);
    }
    return quantizer;
}
