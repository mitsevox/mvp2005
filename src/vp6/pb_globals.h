#ifndef VP6_PB_GLOBALS_H
#define VP6_PB_GLOBALS_H

#include "boolhuff.h"
#include "postproc.h"
#include "quantize.h"

// In progress. Retail playback teardown and reconstruction establish this part of the decoder state.
typedef struct PB_INSTANCE {
    void *fragmentScratchAllocation;
    unsigned char *fragmentScratch;
    unsigned char unknown_008[0x104]; // Playback state before the fragment buffers.
    unsigned char *aboveContextY;
    unsigned char *aboveContextU;
    unsigned char *aboveContextV;
    void *aboveContextYAllocation;
    void *aboveContextUAllocation;
    void *aboveContextVAllocation;
    unsigned char unknown_124[0x18]; // State between fragment buffers and the quantizer.
    QUANTIZER *quantizer;
    unsigned char unknown_140[8]; // State between the quantizer and the per-block word table.
    unsigned int *blockWordTable;
    void *blockWordTableAllocation;
    BOOL_CODER br;
    unsigned char unknown_168[0x50]; // Playback state before the frame strides.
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
    unsigned char unknown_29c[0x450]; // Decoder state before the per-macroblock tables.
    unsigned char *macroblockStorage;
    unsigned char *macroblockByteTable;
    unsigned int *macroblockWordTable;
    void *macroblockStorageAllocation;
    void *macroblockByteTableAllocation;
    void *macroblockWordTableAllocation;
} PB_INSTANCE;

void VP6_DeletePBInstance(PB_INSTANCE **pbi);

#endif
