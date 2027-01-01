#include "postproc.h"
#include "loopfilter.h"
#include "deblock.h"
#include "dering.h"
#include "scale.h"
#include "simpledeblocker.h"
#include "duck_mem.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// The routines of the postprocessor, set by PostProcMachineSpecificConfig: a build for another
// processor can bring its own.
void (*FilteringVert_12)(int qIndex, unsigned char *pixels, int pitch);
void (*FilteringHoriz_12)(int qIndex, unsigned char *pixels, int pitch);
void (*FilteringVert_8)(int qIndex, unsigned char *pixels, int pitch);
void (*FilteringHoriz_8)(int qIndex, unsigned char *pixels, int pitch);
BAND_SCALE VerticalBand_4_5_Scale;
BAND_SCALE LastVerticalBand_4_5_Scale;
BAND_SCALE VerticalBand_3_5_Scale;
BAND_SCALE LastVerticalBand_3_5_Scale;
LINE_SCALE HorizontalLine_1_2_Scale;
LINE_SCALE HorizontalLine_3_5_Scale;
LINE_SCALE HorizontalLine_4_5_Scale;
BAND_SCALE VerticalBand_1_2_Scale;
BAND_SCALE LastVerticalBand_1_2_Scale;
void (*FilterHoriz_Simple)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                           const int *bounds);
void (*FilterVert_Simple)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                          const int *bounds);
DERING_BLOCK DeringBlockWeak;
DERING_BLOCK DeringBlockStrong;
DEBLOCK_BAND DeblockLoopFilteredBand;
DEBLOCK_BAND DeblockNonFilteredBand;
DEBLOCK_BAND DeblockNonFilteredBandNewFilter;
int *(*SetupBoundingValueArray)(POSTPROC_INSTANCE *postProc, int limit);
int *(*SetupDeblockValueArray)(POSTPROC_INSTANCE *postProc, int limit);
void (*FilterHoriz)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                    const int *bounds);
void (*FilterVert)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                   const int *bounds);
void (*ClampLevels)(const POSTPROC_INSTANCE *postProc, int black, int white, unsigned char *dest,
                    const unsigned char *source);
void (*FastDeInterlace)(const unsigned char *source, unsigned char *dest, int width, int height,
                        int pitch);
void (*PlaneAddNoise)(unsigned char *start, unsigned int width, unsigned int height, int pitch,
                      int qIndex);
int gUnusedPostprocWord; // nothing sets or reads it

// Clips a pixel value from -256 to 511 to the range of a byte.
unsigned char LimitVal_VP31[768];

// Build the signed clipping lookup and select the revision-specific filter limits.
void InitPostProcessing(const int *lumaScale, const int *chromaScale, const int *legacyScale,
                        unsigned int version)
{
    int i;
    for (i = 0; i < 768; ++i) {
        int value = i - 256;
        if (value >= 0) {
            if (value > 255) {
                value = 255;
            }
            LimitVal_VP31[i] = value;
        } else {
            LimitVal_VP31[i] = 0;
        }
    }

    DCQuantScaleV2 = lumaScale;
    DCQuantScaleUV = chromaScale;
    DCQuantScaleV1 = legacyScale;
    for (i = 0; i < 64; ++i)
        DeringModifierV1[i] = legacyScale[i];

    if (version > 5) {
        LoopFilterLimitValuesV2 = LoopFilterLimitValuesVp6;
        DeblockLimitValuesV2 = DeblockLimitValuesVp6;
    } else if (version > 4) {
        LoopFilterLimitValuesV2 = LoopFilterLimitValuesVp5;
        DeblockLimitValuesV2 = DeblockLimitValuesVp5;
    } else {
        LoopFilterLimitValuesV2 = LoopFilterLimitValuesVp4;
        DeblockLimitValuesV2 = DeblockLimitValuesVp4;
    }
    PostProcMachineSpecificConfig(version);
}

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
    ySize = postProc->yPitch * (postProc->config.height + 2 * postProc->verticalBorder);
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

// Recalculate the fragment grid and the visible plane origins when picture geometry changes.
void ChangePostProcConfiguration(POSTPROC_INSTANCE *postProc, const VP6_POSTPROC_CONFIG *config)
{
    unsigned int ySize, uvSize;

    postProc->config = *config;

    postProc->horizontalFragments = postProc->config.width / 8;
    postProc->verticalFragments = postProc->config.height / 8;
    postProc->yFragmentCount = postProc->horizontalFragments * postProc->verticalFragments;
    postProc->uvFragmentCount = postProc->yFragmentCount / 4;
    postProc->fragmentCount = postProc->yFragmentCount + 2 * postProc->uvFragmentCount;

    postProc->yPitch = postProc->config.yPitch;
    postProc->uvPitch = postProc->config.uvPitch;
    postProc->verticalBorder = (postProc->yPitch - postProc->horizontalFragments * 8) / 2;

    postProc->yOffset = postProc->verticalBorder * postProc->yPitch + postProc->verticalBorder;
    ySize = postProc->yPitch * (postProc->config.height + 2 * postProc->verticalBorder);
    postProc->uOffset = ySize + postProc->verticalBorder / 2 * postProc->uvPitch + postProc->verticalBorder / 2;
    uvSize = postProc->uvPitch * (postProc->config.height / 2 + postProc->verticalBorder);
    postProc->vOffset = ySize + uvSize + postProc->verticalBorder / 2 * postProc->uvPitch +
                        postProc->verticalBorder / 2;
}

// Start with a cleared postprocessor and enable its default noise pass.
POSTPROC_INSTANCE *CreatePostProcInstance(const VP6_POSTPROC_CONFIG *config)
{
    int size = sizeof(POSTPROC_INSTANCE);
    POSTPROC_INSTANCE *postProc = duck_malloc(size, 0);

    if (postProc == 0) {
        return 0;
    }
    memset(postProc, 0, size);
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
    postProc->config.interlaced = interlaced;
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

// Scatter film-grain noise over the luma plane; coarser quantizers get a wider spread.
void PlaneAddNoise_C(unsigned char *start, unsigned int width, unsigned int height, int pitch, int qIndex)
{
    unsigned int i, j;
    signed char blackClamp[16];
    signed char whiteClamp[16];
    signed char bothClamp[16];
    signed char distribution[300];
    signed char noise[2048];
    double sigma;
    double level;
    int next = 0;
    int k;

    sigma = 1 + (63 - qIndex) * (.8 / 63.0);

    // Repeat each noise level in proportion to its weight, so a random index draws it that often.
    for (level = -32; level < 32; level++) {
        int count = (int)(.5 + 256 * gaussian(sigma, 0, level));
        if (count) {
            for (k = 0; k < count; k++) {
                distribution[next + k] = (signed char)level;
            }
            next = next + k;
        }
    }
    for (; next < 256; next++) {
        distribution[next] = 0;
    }

    for (i = 0; i < 2048; i++) {
        noise[i] = distribution[rand() & 0xff];
    }
    for (i = 0; i < 16; i++) {
        blackClamp[i] = -distribution[0];
        whiteClamp[i] = -distribution[0];
        bothClamp[i] = -2 * distribution[0];
    }

    for (i = 0; i < height; i++) {
        unsigned char *row = start + i * pitch;
        signed char *rowNoise = noise + (rand() & 0xff);

        for (j = 0; j < width; j++) {
            // Pull the sample in from the ends of its range so that the noise cannot wrap it.
            if (row[j] < -distribution[0]) {
                row[j] = -distribution[0];
            }
            if (row[j] > 255 + -distribution[0]) {
                row[j] = 255 + -distribution[0];
            }
            row[j] += rowNoise[j];
        }
    }
}

// Clean up a decoded frame for display: deblock, dering, deinterlace and add noise as the level asks.
void PostProcess(POSTPROC_INSTANCE *postProc, int version, int frameType, int level, int frameQIndex,
                 const unsigned char *decodedFrame, unsigned char *output,
                 const unsigned char *fragmentInfo, unsigned int fragmentInfoStride,
                 unsigned int codedMask)
{
    int uvBytes;

    postProc->version = version;
    postProc->frameType = frameType;
    postProc->level = level;
    postProc->frameQIndex = frameQIndex;
    postProc->decodedFrame = decodedFrame;
    postProc->output = output;
    postProc->fragmentInfo = fragmentInfo;
    postProc->fragmentInfoStride = fragmentInfoStride;
    postProc->codedMask = codedMask;

    switch (level) {
    case 8:
        UpdateFragQIndex(postProc);
        if (postProc->version > 1) {
            if (postProc->config.interlaced && postProc->deInterlace) {
                SimpleDeblockFrame(postProc, postProc->decodedFrame, postProc->frame);
                uvBytes = postProc->verticalFragments * 2 * postProc->yPitch;
                memcpy(postProc->output + postProc->uOffset, postProc->frame + postProc->uOffset, uvBytes);
                memcpy(postProc->output + postProc->vOffset, postProc->frame + postProc->vOffset, uvBytes);
                FastDeInterlace(postProc->frame + postProc->yOffset, postProc->output + postProc->yOffset,
                             8 * postProc->horizontalFragments, 8 * postProc->verticalFragments, postProc->yPitch);
            } else {
                SimpleDeblockFrame(postProc, postProc->decodedFrame, postProc->output);
            }
        } else {
            DeblockFrame(postProc, postProc->decodedFrame, postProc->output);
        }
        break;
    case 6:
    case 5:
        if (version < 5) {
            UpdateFragQIndex(postProc);
        }
        if (version >= 5 && postProc->config.interlaced) {
            if (!postProc->deInterlace) {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->output);
                UpdateUMVBorder(postProc, postProc->output);
                DeringFrameInterlaced(postProc, postProc->output, postProc->output);
            } else {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->frame);
                UpdateUMVBorder(postProc, postProc->frame);
                DeringFrameInterlaced(postProc, postProc->frame, postProc->frame);
                uvBytes = postProc->verticalFragments * 2 * postProc->yPitch;
                memcpy(postProc->output + postProc->uOffset, postProc->frame + postProc->uOffset, uvBytes);
                memcpy(postProc->output + postProc->vOffset, postProc->frame + postProc->vOffset, uvBytes);
                FastDeInterlace(postProc->frame + postProc->yOffset, postProc->output + postProc->yOffset,
                             8 * postProc->horizontalFragments, 8 * postProc->verticalFragments, postProc->yPitch);
            }
        } else {
            DeblockFrame(postProc, postProc->decodedFrame, postProc->output);
            UpdateUMVBorder(postProc, postProc->output);
            DeringFrame(postProc, postProc->output, postProc->output);
            if (postProc->addNoise) {
                PlaneAddNoise(postProc->output + postProc->yOffset, 8 * postProc->horizontalFragments,
                             8 * postProc->verticalFragments, postProc->yPitch, frameQIndex);
            }
        }
        break;
    case 7:
        if (version < 5) {
            UpdateFragQIndex(postProc);
        }
        if (version >= 5 && postProc->config.interlaced) {
            if (!postProc->deInterlace) {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->output);
            } else {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->frame);
                uvBytes = postProc->verticalFragments * 2 * postProc->yPitch;
                memcpy(postProc->output + postProc->uOffset, postProc->frame + postProc->uOffset, uvBytes);
                memcpy(postProc->output + postProc->vOffset, postProc->frame + postProc->vOffset, uvBytes);
                FastDeInterlace(postProc->frame + postProc->yOffset, postProc->output + postProc->yOffset,
                             8 * postProc->horizontalFragments, 8 * postProc->verticalFragments, postProc->yPitch);
            }
        } else {
            DeblockFrame(postProc, postProc->decodedFrame, postProc->output);
            UpdateUMVBorder(postProc, postProc->output);
            DeringFrame(postProc, postProc->output, postProc->output);
        }
        break;
    case 4:
        if (version >= 5 && postProc->config.interlaced) {
            if (!postProc->deInterlace) {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->output);
            } else {
                DeblockFrameInterlaced(postProc, postProc->decodedFrame, postProc->frame);
                uvBytes = postProc->verticalFragments * 2 * postProc->yPitch;
                memcpy(postProc->output + postProc->uOffset, postProc->frame + postProc->uOffset, uvBytes);
                memcpy(postProc->output + postProc->vOffset, postProc->frame + postProc->vOffset, uvBytes);
                FastDeInterlace(postProc->frame + postProc->yOffset, postProc->output + postProc->yOffset,
                             8 * postProc->horizontalFragments, 8 * postProc->verticalFragments, postProc->yPitch);
            }
        } else {
            if (version < 5) {
                UpdateFragQIndex(postProc);
            }
            DeblockFrame(postProc, postProc->decodedFrame, postProc->output);
        }
        break;
    case 1:
        UpdateFragQIndex(postProc);
        break;
    case 0:
        if (postProc->config.interlaced && postProc->deInterlace) {
            uvBytes = postProc->verticalFragments * 2 * postProc->yPitch;
            memcpy(postProc->output + postProc->uOffset, postProc->decodedFrame + postProc->uOffset, uvBytes);
            memcpy(postProc->output + postProc->vOffset, postProc->decodedFrame + postProc->vOffset, uvBytes);
            FastDeInterlace(postProc->decodedFrame + postProc->yOffset, postProc->output + postProc->yOffset,
                         8 * postProc->horizontalFragments, 8 * postProc->verticalFragments, postProc->yPitch);
        }
        break;
    default:
        DeblockFrame(postProc, postProc->decodedFrame, postProc->output);
        UpdateUMVBorder(postProc, postProc->output);
        DeringFrame(postProc, postProc->output, postProc->output);
        break;
    }
}
