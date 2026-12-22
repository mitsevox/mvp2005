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
typedef void (*VP6_IDCT)(const short *coefficients, const short *quant, short *residual);

extern VP6_IDCT lbl_8069C4A0[65];
extern VP6_IDCT lbl_8069C5A4[65];

// The frame-header reader loads big-endian words from an unaligned stream.
typedef struct {
    const unsigned char *buffer;
    unsigned int value;
    unsigned int bitsRemaining;
    unsigned int offset;
} HEADER_BUFFER;

// Position of an AC token's probability: plane type, size of the token before it, scan band, tree branch.
#define AC_PROBABILITY(plane, previous, band, node) \
    ((plane) * 3 * 6 * 11 + (previous) * 6 * 11 + (band) * 11 + (node))

// In progress. Retail playback teardown and reconstruction establish this part of the decoder state.
typedef struct PB_INSTANCE {
    void *fragmentScratchAllocation;
    short *fragmentScratch;
    int blockMode;
    int blockModes[6];
    MOTION_VECTOR blockMotion[6];
    MOTION_VECTOR lastNearestMotion;
    MOTION_VECTOR lastNextNearestMotion;
    int lastNearestIndex;
    MOTION_VECTOR goldenNearestMotion;
    MOTION_VECTOR goldenNextNearestMotion;
    int goldenNearestIndex;
    unsigned char unknown_054[0x10]; // Playback state before the active block's position in the picture.
    int blockRow;
    int blockColumn;
    unsigned char unknown_06c[4]; // State between the block's position and its frame location.
    int reconstructionOffset;
    int blockPitch;
    int blockPlane;
    int motionShift;
    int motionMask;
    unsigned char unknown_084[4]; // State between the vector precision and reference pitch.
    int referencePitch;
    unsigned char unknown_08c[0x30]; // Playback state before the active block's contexts.
    BLOCK_CONTEXT *blockAbove;
    BLOCK_CONTEXT *blockLeft;
    short *blockLastDC;
    int macroblockInterlaced;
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
    BOOL_CODER coefficientBr;
    BIT_READER coefficientBits;
    unsigned char version;
    unsigned char profile;
    int postProcessLevel;
    unsigned int processorFrequency;
    int cpuFree;
    unsigned char frameType;
    VP6_POSTPROC_CONFIG config;
    unsigned int frameBytes;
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
    unsigned char *postprocessFrame;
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
    unsigned char unknown_29c[0x100]; // Decoder state before the last coding mode.
    int lastMode;
    unsigned char dcProbability[2][11];
    unsigned char acProbability[2 * 3 * 6 * 11];
    unsigned char dcContextProbability[2][3][5];
    unsigned char zeroRunProbability[2][14];
    unsigned char mergedScanOrder[64];
    unsigned char coefficientScan[64];
    unsigned char coefficientScanLimit[64];
    unsigned char scanBands[64];
    unsigned char unknown_67c[2][11]; // Set to even odds on a key frame, with no use established.
    unsigned char filterMode;
    unsigned char filterMotionLimit;
    unsigned int filterVarianceLimit;
    int refreshGolden;
    unsigned char unknown_69c[4]; // State between the golden refresh flag and the averaged quantizer.
    unsigned int averageQIndex;
    unsigned char unknown_6a4[4]; // State between the averaged quantizer and the neighbor offsets.
    int motionNeighborOffsets[12];
    unsigned char unknown_6d8[0x10]; // Decoder state between neighbor offsets and the interlacing odds.
    int interlacedProbability;
    unsigned char *macroblockStorage;
    signed char *macroblockModes;
    MOTION_VECTOR *macroblockMotion;
    void *macroblockStorageAllocation;
    void *macroblockModesAllocation;
    void *macroblockMotionAllocation;
    unsigned char mvSignProbability[2];
    unsigned char mvShortProbability[2];
    unsigned char mvShortTreeProbability[2][7];
    unsigned char unknown_716[6]; // State between the short and long vector trees.
    unsigned char mvLongBitProbability[2][8];
    unsigned char modeProbability[4][2][10];
    unsigned char sameModeProbability[4][10];
    unsigned char modeTreeProbability[4][10][9];
    unsigned char unknown_90c[0x38]; // State between the mode tree and the partition flag.
    int separateCoefficients;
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
    unsigned char unknown_44fc[0x10]; // Decoder state between the Huffman tables and the header reader.
    HEADER_BUFFER header;
    unsigned int coefficientOffset;
    int useHuffman;
    int dcRunLength[2];
    int acRunLength[2];
    unsigned char filterType;
    unsigned char unknown_4535[0x407]; // Decoder state between the filter flag and display controls.
    int blackClamp;
    int whiteClamp;
    int deInterlace;
    int addNoise;
    unsigned char unknown_494c[8]; // Decoder state after the display controls.
} PB_INSTANCE;

PB_INSTANCE *VP6_CreatePBInstance(void);
int VP6_ReadTokensPredictA(PB_INSTANCE *pbi, short *coefficients, unsigned int plane, BLOCK_CONTEXT *above,
                           BLOCK_CONTEXT *left);
void VP6_DecodeFrameMbs(PB_INSTANCE *pbi);
void VP6_DeletePBInstance(PB_INSTANCE **pbi);
extern unsigned int lbl_806EF39C;

#endif
