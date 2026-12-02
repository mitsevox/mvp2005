#include "pb_globals.h"
#include "vp6decoder.h"
#include "duck_mem.h"

// Release the decoder's temporary pixel and transform buffers.
void VP6_DeleteTmpBuffers(PB_INSTANCE *pbi)
{
    if (pbi->residualAllocation) {
        duck_free(pbi->residualAllocation);
    }
    if (pbi->predictionAreaAllocation) {
        duck_free(pbi->predictionAreaAllocation);
    }
    if (pbi->predictionAllocation) {
        duck_free(pbi->predictionAllocation);
    }
    if (pbi->scratchBlockAllocation) {
        duck_free(pbi->scratchBlockAllocation);
    }
    if (pbi->unknownBuffer264Allocation) {
        duck_free(pbi->unknownBuffer264Allocation);
    }
    pbi->unknownBuffer264 = 0;
    pbi->residualAllocation = 0;
    pbi->predictionAreaAllocation = 0;
    pbi->predictionAllocation = 0;
    pbi->scratchBlockAllocation = 0;
    pbi->unknownBuffer264Allocation = 0;
    pbi->residual = 0;
    pbi->predictionArea = 0;
    pbi->prediction = 0;
    pbi->scratchBlock = 0;
}

// Prepare aligned scratch buffers and clean up the entire set on failure.
int VP6_AllocateTmpBuffers(PB_INSTANCE *pbi)
{
    VP6_DeleteTmpBuffers(pbi);

    pbi->residualAllocation = duck_malloc(64 * sizeof(short) + 32, 0);
    if (pbi->residualAllocation != 0) {
        pbi->residual = (short *)(((unsigned long)pbi->residualAllocation + 31) & ~31UL);
        pbi->predictionAllocation = duck_malloc(64 * sizeof(short) + 32, 0);
        if (pbi->predictionAllocation != 0) {
            pbi->prediction = (short *)(((unsigned long)pbi->predictionAllocation + 31) & ~31UL);
            pbi->predictionAreaAllocation = duck_malloc(256 + 32, 0);
            if (pbi->predictionAreaAllocation != 0) {
                pbi->predictionArea = (unsigned char *)
                    (((unsigned long)pbi->predictionAreaAllocation + 31) & ~31UL);
                pbi->scratchBlockAllocation = duck_malloc(128 + 32, 0);
                if (pbi->scratchBlockAllocation != 0) {
                    pbi->scratchBlock = (void *)(((unsigned long)pbi->scratchBlockAllocation + 31) & ~31UL);
                    return 1;
                }
            }
        }
    }
    VP6_DeleteTmpBuffers(pbi);
    return 0;
}

// Release playback state and clear its owner's reference.
void VP6_DeletePBInstance(PB_INSTANCE **pbi)
{
    if (*pbi != 0) {
        VP6_DeleteTmpBuffers(*pbi);
        VP6_DeleteQuantizer(&(*pbi)->quantizer);
        DeletePostProcInstance(&(*pbi)->postProc);
    }
    duck_free(*pbi);
    *pbi = 0;
}

// Library shutdown leaves the platform callbacks installed.
void VP6_VPDeInitLibrary(void)
{
}
