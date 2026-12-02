#include "postproc.h"
#include "duck_mem.h"
#include <math.h>
#include <string.h>

void ChangePostProcConfiguration(POSTPROC_INSTANCE *postProc, const VP6_POSTPROC_CONFIG *config);

// Release the postprocessor's frame and per-fragment working buffers.
void DeletePostProcBuffers(POSTPROC_INSTANCE *postProc)
{
    if (postProc->frameAllocation) {
        duck_free(postProc->frameAllocation);
    }
    postProc->frameAllocation = 0;
    postProc->frame = 0;
    if (postProc->boundingValuesAllocation) {
        duck_free(postProc->boundingValuesAllocation);
    }
    postProc->boundingValuesAllocation = 0;
    postProc->boundingValues = 0;
    if (postProc->deblockValuesAllocation) {
        duck_free(postProc->deblockValuesAllocation);
    }
    postProc->deblockValuesAllocation = 0;
    postProc->deblockValues = 0;
    if (postProc->fragmentQIndexAllocation) {
        duck_free(postProc->fragmentQIndexAllocation);
    }
    postProc->fragmentQIndexAllocation = 0;
    postProc->fragmentQIndex = 0;
    if (postProc->variancesAllocation) {
        duck_free(postProc->variancesAllocation);
    }
    postProc->variancesAllocation = 0;
    postProc->variances = 0;
    if (postProc->fragmentBytesAllocation) {
        duck_free(postProc->fragmentBytesAllocation);
    }
    postProc->fragmentBytesAllocation = 0;
    postProc->fragmentBytes = 0;
}

// Size the aligned buffers for the padded frame and the fragment grid.
int AllocatePostProcBuffers(POSTPROC_INSTANCE *postProc)
{
    unsigned int ySize;
    DeletePostProcBuffers(postProc);
    ySize = postProc->yPitch * (postProc->height + 2 * postProc->verticalBorder);
    postProc->frameAllocation = duck_malloc(ySize * 3 / 2 + 32, 0);
    if (postProc->frameAllocation != 0) {
        postProc->frame = (unsigned char *)(((unsigned long)postProc->frameAllocation + 31) & ~31UL);
        postProc->boundingValuesAllocation = duck_malloc(512 * sizeof(int) + 32, 0);
        if (postProc->boundingValuesAllocation != 0) {
            postProc->boundingValues = (int *)(((unsigned long)postProc->boundingValuesAllocation + 31) & ~31UL);
            postProc->deblockValuesAllocation = duck_malloc(512 * sizeof(int) + 32, 0);
            if (postProc->deblockValuesAllocation != 0) {
                postProc->deblockValues = (int *)
                    (((unsigned long)postProc->deblockValuesAllocation + 31) & ~31UL);
                postProc->fragmentQIndexAllocation = duck_malloc(postProc->fragmentCount * sizeof(int) + 32, 0);
                if (postProc->fragmentQIndexAllocation != 0) {
                    postProc->fragmentQIndex = (int *)
                        (((unsigned long)postProc->fragmentQIndexAllocation + 31) & ~31UL);
                    postProc->variancesAllocation = duck_malloc(postProc->fragmentCount * sizeof(int) + 32, 0);
                    if (postProc->variancesAllocation != 0) {
                        postProc->variances = (int *)
                            (((unsigned long)postProc->variancesAllocation + 31) & ~31UL);
                        postProc->fragmentBytesAllocation = duck_malloc(postProc->fragmentCount + 32, 0);
                        if (postProc->fragmentBytesAllocation != 0) {
                            postProc->fragmentBytes = (unsigned char *)
                                (((unsigned long)postProc->fragmentBytesAllocation + 31) & ~31UL);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    DeletePostProcBuffers(postProc);
    return 0;
}

// Start with a cleared postprocessor and enable its default noise pass.
POSTPROC_INSTANCE *CreatePostProcInstance(const VP6_POSTPROC_CONFIG *config)
{
    POSTPROC_INSTANCE *postProc = duck_malloc(sizeof(*postProc), 0);
    if (postProc == 0) {
        return 0;
    }
    memset(postProc, 0, sizeof(*postProc));
    ChangePostProcConfiguration(postProc, config);
    postProc->addNoise = 1;
    return postProc;
}

// Close a postprocessor and clear the decoder's reference to it.
void DeletePostProcInstance(POSTPROC_INSTANCE **postProc)
{
    if (*postProc != 0) {
        DeletePostProcBuffers(*postProc);
        duck_free(*postProc);
        *postProc = 0;
    }
}

// Record whether the incoming pictures contain interlaced fields.
void SetPPInterlacedMode(POSTPROC_INSTANCE *postProc, int interlaced)
{
    postProc->interlaced = interlaced;
}

// Select whether to filter interlaced fields into a progressive picture.
void SetDeInterlaceMode(POSTPROC_INSTANCE *postProc, int enabled)
{
    postProc->deInterlace = enabled;
}

// Select whether postprocessing adds noise to the picture.
void SetAddNoiseMode(POSTPROC_INSTANCE *postProc, int enabled)
{
    postProc->addNoise = enabled;
}

// Carry forward the previous quantizer index for fragments that were skipped.
void UpdateFragQIndex(POSTPROC_INSTANCE *postProc)
{
    unsigned int i;
    int frameQIndex = postProc->frameQIndex;
    for (i = 0; i < postProc->fragmentCount; ++i) {
        if (postProc->fragmentInfo[i * postProc->fragmentInfoStride] & postProc->codedMask) {
            postProc->fragmentQIndex[i] = frameQIndex;
        }
    }
}

// Weight a noise sample by its distance from the distribution's mean.
double gaussian(double sigma, double mean, double sample)
{
    double distance = sample - mean;
    double weight = exp(-distance * distance / (2.0 * sigma * sigma));
    double normalization = 1.0 / (sigma * sqrt(6.2831853));
    return normalization * weight;
}
