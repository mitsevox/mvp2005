#ifndef VP6_PB_GLOBALS_H
#define VP6_PB_GLOBALS_H

#include "boolhuff.h"
#include "huffman.h"
#include "postproc.h"
#include "quantize.h"

// In progress. The 16-byte neighboring block state feeds coefficient prediction.
typedef struct {
    unsigned char hasNonzeroDC;
    unsigned char unknown_01[3]; // State between the DC flag and coding mode.
    int codingMode;
    unsigned short referenceFrame;
    short dc;
    unsigned char unknown_0c[4]; // State after the DC predictor.
} BLOCK_CONTEXT;

// One signed displacement in each direction, in the active plane's motion units.
typedef struct {
    short x;
    short y;
} MOTION_VECTOR;

// In progress. Retail playback teardown and reconstruction establish this part of the decoder state.
typedef struct PB_INSTANCE {
    void *fragmentScratchAllocation;
    unsigned char *fragmentScratch;
    unsigned char unknown_008[0x34]; // Playback state before the neighboring motion vectors.
    MOTION_VECTOR lastNearestMotion;
    unsigned char unknown_040[4]; // State between the last-frame vector and its nearest index.
    int lastNearestIndex;
    MOTION_VECTOR goldenNearestMotion;
    unsigned char unknown_04c[4]; // State between the golden-frame vector and its nearest index.
    int goldenNearestIndex;
    unsigned char unknown_054[0x20]; // Playback state before the active block's pitches.
    int blockPitch;
    unsigned char unknown_078[4]; // State between the block pitch and vector precision.
    int motionShift;
    unsigned char unknown_080[8]; // State between the vector precision and reference pitch.
    int referencePitch;
    unsigned char unknown_08c[0x40]; // Playback state before the contexts to the left.
    BLOCK_CONTEXT leftContext[4];
    BLOCK_CONTEXT *aboveContextY;
    BLOCK_CONTEXT *aboveContextU;
    BLOCK_CONTEXT *aboveContextV;
    void *aboveContextYAllocation;
    void *aboveContextUAllocation;
    void *aboveContextVAllocation;
    short lastDCY[3];
    unsigned char unknown_12a[2]; // Space between the Y and U DC histories.
    short lastDCU[3];
    unsigned char unknown_132[2]; // Space between the U and V DC histories.
    short lastDCV[3];
    unsigned char unknown_13a[2]; // Space between the V DC history and the quantizer.
    QUANTIZER *quantizer;
    unsigned char unknown_140[8]; // State between the quantizer and the per-block word table.
    unsigned int *blockWordTable;
    void *blockWordTableAllocation;
    BOOL_CODER br;
    unsigned char unknown_168[0x34]; // Playback state before the bitstream version.
    unsigned char version;
    unsigned char unknown_19d[0x1b]; // Playback options before the frame strides.
    int yFrameStride;
    unsigned char unknown_1bc[4]; // Field between luma frame stride and the block dimensions.
    unsigned int blockWidth;
    unsigned int blockHeight;
    unsigned char unknown_1c8[0x30]; // State between block dimensions and the fragment counts.
    unsigned int yBlocksAcross;
    unsigned int blockCount;
    unsigned char unknown_200[0x28]; // Derived frame geometry before the macroblock count.
    unsigned int macroblockCount;
    unsigned char unknown_22c[0x18]; // State between macroblock count and the frame allocations.
    unsigned char *currentFrame;
    void *currentFrameAllocation;
    unsigned char *goldenFrame;
    void *goldenFrameAllocation;
    unsigned char *lastFrame;
    void *lastFrameAllocation;
    unsigned char unknown_25c[4]; // Field before the postprocess frame allocation.
    void *postprocessFrameAllocation;
    void *unknownBuffer264;
    void *unknownBuffer264Allocation;
    unsigned char unknown_26c[4]; // Field between the first scratch allocation and the residual buffer.
    short *residual;
    void *residualAllocation;
    unsigned char unknown_278[4]; // Field between the residual and block buffers.
    void *scratchBlock;
    void *scratchBlockAllocation;
    short *prediction;
    void *predictionAllocation;
    void *predictionAreaAllocation;
    unsigned char *predictionArea;
    unsigned char unknown_294[4]; // Field between the prediction area and postprocessor.
    POSTPROC_INSTANCE *postProc;
    unsigned char unknown_29c[0x104]; // Decoder state before the DC token probabilities.
    unsigned char dcProbability[2][11];
    unsigned char acProbability[2 * 3 * 6 * 11];
    unsigned char dcContextProbability[2][3][5];
    unsigned char zeroRunProbability[2][14];
    unsigned char unknown_57c[0x40]; // Decoder state before the coefficient scan.
    unsigned char coefficientScan[64];
    unsigned char coefficientScanLimit[64];
    unsigned char unknown_63c[0xb0]; // Decoder state before the per-macroblock tables.
    unsigned char *macroblockStorage;
    unsigned char *macroblockByteTable;
    unsigned int *macroblockWordTable;
    void *macroblockStorageAllocation;
    void *macroblockByteTableAllocation;
    void *macroblockWordTableAllocation;
    unsigned char mvSignProbability[2];
    unsigned char mvShortProbability[2];
    unsigned char mvShortTreeProbability[2][7];
    unsigned char unknown_716[6]; // State between the short and long vector trees.
    unsigned char mvLongBitProbability[2][8];
    unsigned char unknown_72c[0x50]; // Decoder state before the derived mode probabilities.
    unsigned char sameModeProbability[3][10];
    unsigned char unknown_79a[0xa]; // State between repeated-mode and branch probabilities.
    unsigned char modeTreeProbability[3][10][9];
    unsigned char unknown_8b2[0x96]; // State between the mode tree and coefficient Huffman tables.
    unsigned int dcHuffCode[2][12];
    unsigned char dcHuffLength[2][12];
    int dcHuffFrequency[2][12];
    HUFF_NODE dcHuffTree[2][12];
    unsigned int acHuffCode[3][2][6][12];
    unsigned char acHuffLength[3][2][6][12];
    int acHuffFrequency[3][2][6][12];
    HUFF_NODE acHuffTree[3][2][6][12];
    unsigned int zeroRunHuffCode[2][14];
    unsigned char zeroRunHuffLength[2][14];
    int zeroRunHuffFrequency[2][14];
    HUFF_NODE zeroRunHuffTree[2][14];
    unsigned short dcHuffLookup[2][64];
    unsigned short acHuffLookup[3][2][6][64];
    unsigned short zeroRunHuffLookup[2][64];
} PB_INSTANCE;

void VP6_DeletePBInstance(PB_INSTANCE **pbi);

#endif
