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

// Convert inverse-quantized coefficients into an eight-by-eight residual block.
typedef void (*VP6_IDCT)(const short *coefficients, const short *quant, unsigned int *output);

extern VP6_IDCT lbl_8069C4A0[65];
extern VP6_IDCT lbl_8069C5A4[65];

// In progress. Retail playback teardown and reconstruction establish this part of the decoder state.
typedef struct PB_INSTANCE {
    void *fragmentScratchAllocation;
    unsigned char *fragmentScratch;
    int blockMode;
    unsigned char unknown_00c[0x30]; // Playback state before the neighboring motion vectors.
    MOTION_VECTOR lastNearestMotion;
    unsigned char unknown_040[4]; // State between the last-frame vector and its nearest index.
    int lastNearestIndex;
    MOTION_VECTOR goldenNearestMotion;
    unsigned char unknown_04c[4]; // State between the golden-frame vector and its nearest index.
    int goldenNearestIndex;
    unsigned char unknown_054[0x1c]; // Playback state before the active block's frame location.
    int reconstructionOffset;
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
    unsigned char unknown_19d[3]; // Bitstream options before the postprocessing level.
    int postProcessLevel;
    unsigned int processorFrequency;
    int cpuFree;
    unsigned char unknown_1ac[4]; // Frame coding state before the video configuration.
    VP6_POSTPROC_CONFIG config;
    unsigned char unknown_1e8[4]; // Frame state before the decoded plane sizes.
    unsigned int yPlaneBytes;
    unsigned int uvPlaneBytes;
    unsigned int yBlocksDown;
    unsigned int yBlocksAcross;
    unsigned int blockCount;
    unsigned int yBlockCount;
    unsigned int uvBlockCount;
    unsigned int yBorderedBytes;
    unsigned int uvBorderedBytes;
    unsigned int yPlaneOffset;
    unsigned int uPlaneOffset;
    unsigned int vPlaneOffset;
    unsigned int yBorderedOffset;
    unsigned int uBorderedOffset;
    unsigned int vBorderedOffset;
    unsigned int macroblockCount;
    unsigned int macroblockRows;
    unsigned int macroblockColumns;
    unsigned int scaledWidth;
    unsigned int scaledHeight;
    unsigned int outputWidth;
    unsigned int outputHeight;
    unsigned char *currentFrame;
    void *currentFrameAllocation;
    unsigned char *goldenFrame;
    void *goldenFrameAllocation;
    unsigned char *lastFrame;
    void *lastFrameAllocation;
    unsigned char unknown_25c[4]; // Field before the postprocess frame allocation.
    void *postprocessFrameAllocation;
    unsigned char *unknownBuffer264;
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
    VP6_IDCT *inverseTransform;
    POSTPROC_INSTANCE *postProc;
    unsigned char unknown_29c[0x104]; // Decoder state before the DC token probabilities.
    unsigned char dcProbability[2][11];
    unsigned char acProbability[2 * 3 * 6 * 11];
    unsigned char dcContextProbability[2][3][5];
    unsigned char zeroRunProbability[2][14];
    unsigned char unknown_57c[0x40]; // Decoder state before the coefficient scan.
    unsigned char coefficientScan[64];
    unsigned char coefficientScanLimit[64];
    unsigned char unknown_63c[0x6c]; // Decoder state before the motion-vector neighbor offsets.
    int motionNeighborOffsets[12];
    unsigned char unknown_6d8[0x14]; // Decoder state between neighbor offsets and macroblock tables.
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
    unsigned char unknown_44fc[0x440]; // Decoder state between the Huffman tables and display controls.
    int blackClamp;
    int whiteClamp;
    int deInterlace;
    int addNoise;
    unsigned char unknown_494c[8]; // Decoder state after the display controls.
} PB_INSTANCE;

PB_INSTANCE *VP6_CreatePBInstance(void);
void VP6_DeletePBInstance(PB_INSTANCE **pbi);
extern unsigned int lbl_806EF39C;

#endif
