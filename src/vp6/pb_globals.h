#ifndef VP6_PB_GLOBALS_H
#define VP6_PB_GLOBALS_H

#include "postproc.h"
#include "quantize.h"

// In progress. Retail playback teardown and reconstruction establish this part of the decoder state.
typedef struct {
    unsigned char unknown_000[0x13c]; // Playback state before the quantizer pointer.
    QUANTIZER *quantizer;
    unsigned char unknown_140[0x124]; // Playback state before the temporary buffer views.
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
} PB_INSTANCE;

#endif
