#include "frameini.h"
#include "duck_mem.h"
#include "vp6decoder.h"

// Release all per-fragment work buffers before changing the frame dimensions.
void VP6_DeleteFragmentInfo(PB_INSTANCE *pbi)
{
    if (pbi->fragmentScratchAllocation != 0) {
        duck_free(pbi->fragmentScratchAllocation);
    }
    pbi->fragmentScratchAllocation = 0;
    pbi->fragmentScratch = 0;
    if (pbi->blockWordTableAllocation != 0) {
        duck_free(pbi->blockWordTableAllocation);
    }
    pbi->blockWordTableAllocation = 0;
    pbi->blockWordTable = 0;
    if (pbi->aboveContextYAllocation != 0) {
        duck_free(pbi->aboveContextYAllocation);
    }
    pbi->aboveContextYAllocation = 0;
    pbi->aboveContextY = 0;
    if (pbi->aboveContextUAllocation != 0) {
        duck_free(pbi->aboveContextUAllocation);
    }
    pbi->aboveContextUAllocation = 0;
    pbi->aboveContextU = 0;
    if (pbi->aboveContextVAllocation != 0) {
        duck_free(pbi->aboveContextVAllocation);
    }
    pbi->aboveContextVAllocation = 0;
    pbi->aboveContextV = 0;
    if (pbi->macroblockStorageAllocation != 0) {
        duck_free(pbi->macroblockStorageAllocation);
    }
    pbi->macroblockStorageAllocation = 0;
    pbi->macroblockStorage = 0;
    if (pbi->macroblockMotionAllocation != 0) {
        duck_free(pbi->macroblockMotionAllocation);
    }
    pbi->macroblockMotionAllocation = 0;
    pbi->macroblockMotion = 0;
    if (pbi->macroblockModesAllocation != 0) {
        duck_free(pbi->macroblockModesAllocation);
    }
    pbi->macroblockModesAllocation = 0;
    pbi->macroblockModes = 0;
}

// Size the work tables for the new frame and leave them clear on allocation failure.
int VP6_AllocateFragmentInfo(PB_INSTANCE *pbi)
{
    VP6_DeleteFragmentInfo(pbi);

    if ((pbi->fragmentScratchAllocation = duck_malloc(0x300 + 32, 0)) != 0) {
        pbi->fragmentScratch = (short *)ALIGN32(pbi->fragmentScratchAllocation);
        if ((pbi->aboveContextYAllocation = duck_malloc(pbi->yBlocksAcross * 16 + 160, 0)) != 0) {
            pbi->aboveContextY = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextYAllocation);
            if ((pbi->aboveContextUAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                pbi->aboveContextU = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextUAllocation);
                if ((pbi->aboveContextVAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                    pbi->aboveContextV = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextVAllocation);
                    if ((pbi->macroblockStorageAllocation = duck_malloc(pbi->macroblockCount + 32, 0)) != 0) {
                        pbi->macroblockStorage = (unsigned char *)ALIGN32(pbi->macroblockStorageAllocation);
                        if ((pbi->macroblockModesAllocation = duck_malloc(pbi->macroblockCount + 32, 0)) != 0) {
                            pbi->macroblockModes = (signed char *)ALIGN32(pbi->macroblockModesAllocation);
                            if ((pbi->macroblockMotionAllocation = duck_malloc(pbi->macroblockCount * sizeof(MOTION_VECTOR) + 32, 0)) != 0) {
                                pbi->macroblockMotion = (MOTION_VECTOR *)ALIGN32(pbi->macroblockMotionAllocation);
                                if ((pbi->blockWordTableAllocation = duck_malloc(pbi->blockCount * sizeof(unsigned int) + 32, 0)) != 0) {
                                    pbi->blockWordTable = (unsigned int *)ALIGN32(pbi->blockWordTableAllocation);
                                    return 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    VP6_DeleteFragmentInfo(pbi);
    return 0;
}

// Drop the decoded frame and its references before allocating a new group.
void VP6_DeleteFrameInfo(PB_INSTANCE *pbi)
{
    if (pbi->currentFrameAllocation != 0) {
        duck_free(pbi->currentFrameAllocation);
    }
    if (pbi->goldenFrameAllocation != 0) {
        duck_free(pbi->goldenFrameAllocation);
    }
    if (pbi->lastFrameAllocation != 0) {
        duck_free(pbi->lastFrameAllocation);
    }
    if (pbi->postprocessFrameAllocation != 0) {
        duck_free(pbi->postprocessFrameAllocation);
    }
    pbi->currentFrameAllocation = 0;
    pbi->goldenFrameAllocation = 0;
    pbi->lastFrameAllocation = 0;
    pbi->currentFrame = 0;
    pbi->goldenFrame = 0;
    pbi->lastFrame = 0;
    pbi->postprocessFrameAllocation = 0;
}

// Keep three aligned picture buffers with enough room to step across the frame border.
int VP6_AllocateFrameInfo(PB_INSTANCE *pbi, unsigned int frameBytes)
{
    unsigned int bufferBytes = frameBytes + 32;
    VP6_DeleteFrameInfo(pbi);

    if ((pbi->currentFrameAllocation = duck_malloc(pbi->config.yPitch + bufferBytes, 0)) != 0) {
        pbi->currentFrame = (unsigned char *)ALIGN32(pbi->currentFrameAllocation);
        if ((pbi->goldenFrameAllocation = duck_malloc(pbi->config.yPitch + bufferBytes, 0)) != 0) {
            pbi->goldenFrame = (unsigned char *)ALIGN32(pbi->goldenFrameAllocation);
            if ((pbi->lastFrameAllocation = duck_malloc(pbi->config.yPitch + bufferBytes, 0)) != 0) {
                pbi->lastFrame = (unsigned char *)ALIGN32(pbi->lastFrameAllocation);
                return 1;
            }
        }
    }
    VP6_DeleteFrameInfo(pbi);
    return 0;
}

// Row and column steps to the twelve nearest macroblocks, nearest first.
const int lbl_80608AC8[12][2] = {
    {-1,  0},
    {0, -1},
    {-1, -1},
    {-1,  1},
    {-2,  0},
    {0, -2},
    {-1, -2},
    {-2, -1},
    {-2,  1},
    {-1,  2},
    {-2, -2},
    {-2,  2}
};

// Rebuild the block geometry and prediction surfaces after changing the video dimensions.
int VP6_InitFrameDetails(PB_INSTANCE *pbi)
{
    unsigned int frameBytes;
    int i;

    if (pbi->cpuFree != 0) {
        VP6_SetPbParam(pbi, PBC_SET_CPU_FREE, pbi->cpuFree);
    }

    pbi->config.yPitch = pbi->config.width + 96;
    pbi->config.uvPitch = (int)pbi->config.yPitch / 2;

    pbi->yPlaneBytes = pbi->config.width * pbi->config.height;
    pbi->uvPlaneBytes = pbi->yPlaneBytes / 4;
    pbi->yBlocksAcross = pbi->config.width / pbi->config.blockWidth;
    pbi->yBlocksDown = pbi->config.height / pbi->config.blockHeight;
    pbi->yBlockCount = pbi->yBlocksDown * pbi->yBlocksAcross;
    pbi->blockCount = pbi->yBlockCount * 3 / 2;
    pbi->uvBlockCount = pbi->yBlockCount / 4;

    pbi->yBorderedBytes = pbi->config.yPitch * (pbi->config.height + 96);
    pbi->uvBorderedBytes = pbi->yBorderedBytes / 4;
    frameBytes = pbi->yBorderedBytes + 2 * pbi->uvBorderedBytes;

    pbi->yPlaneOffset = 0;
    pbi->uPlaneOffset = pbi->yPlaneBytes;
    pbi->vPlaneOffset = pbi->yPlaneBytes + pbi->uvPlaneBytes;
    pbi->yBorderedOffset = 0;
    pbi->uBorderedOffset = pbi->yBorderedBytes;
    pbi->vBorderedOffset = pbi->yBorderedBytes + pbi->uvBorderedBytes;

    pbi->macroblockRows = pbi->config.height / 16 + 6 + (pbi->config.height % 16 != 0);
    pbi->macroblockColumns = pbi->config.width / 16 + 6 + (pbi->config.width % 16 != 0);
    pbi->macroblockCount = pbi->macroblockRows * pbi->macroblockColumns;
    for (i = 0; i < 12; ++i) {
        pbi->motionNeighborOffsets[i] = lbl_80608AC8[i][0] * pbi->macroblockColumns + lbl_80608AC8[i][1];
    }

    ChangePostProcConfiguration(pbi->postProc, &pbi->config);
    if (!VP6_AllocateFragmentInfo(pbi)) {
        return 0;
    }
    if (!VP6_AllocateFrameInfo(pbi, frameBytes)) {
        VP6_DeleteFragmentInfo(pbi);
        return 0;
    }
    if (pbi->unknownBuffer264 == 0 && pbi->outputWidth != 0 &&
        (pbi->config.width != pbi->outputWidth || pbi->config.height != pbi->outputHeight)) {
        pbi->unknownBuffer264Allocation = duck_malloc(
            3 * (pbi->outputWidth + 32) * (pbi->outputHeight + 32) / 2 + 32, 0);
        pbi->unknownBuffer264 = (unsigned char *)ALIGN32(pbi->unknownBuffer264Allocation);
    }
    return 1;
}

// VP6 samples the luma plane in eight-by-eight blocks.
void VP6_InitialiseConfiguration(PB_INSTANCE *pbi)
{
    pbi->config.blockWidth = 8;
    pbi->config.blockHeight = 8;
}
