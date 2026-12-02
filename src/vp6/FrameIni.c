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
    if (pbi->macroblockWordTableAllocation != 0) {
        duck_free(pbi->macroblockWordTableAllocation);
    }
    pbi->macroblockWordTableAllocation = 0;
    pbi->macroblockWordTable = 0;
    if (pbi->macroblockByteTableAllocation != 0) {
        duck_free(pbi->macroblockByteTableAllocation);
    }
    pbi->macroblockByteTableAllocation = 0;
    pbi->macroblockByteTable = 0;
}

#define ALIGN32(p) (((unsigned long)(p) + 31) & ~31UL)

// Size the work tables for the new frame and leave them clear on allocation failure.
int VP6_AllocateFragmentInfo(PB_INSTANCE *pbi)
{
    VP6_DeleteFragmentInfo(pbi);

    if ((pbi->fragmentScratchAllocation = duck_malloc(0x300 + 32, 0)) != 0) {
        pbi->fragmentScratch = (unsigned char *)ALIGN32(pbi->fragmentScratchAllocation);
        if ((pbi->aboveContextYAllocation = duck_malloc(pbi->yBlocksAcross * 16 + 160, 0)) != 0) {
            pbi->aboveContextY = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextYAllocation);
            if ((pbi->aboveContextUAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                pbi->aboveContextU = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextUAllocation);
                if ((pbi->aboveContextVAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                    pbi->aboveContextV = (BLOCK_CONTEXT *)ALIGN32(pbi->aboveContextVAllocation);
                    if ((pbi->macroblockStorageAllocation = duck_malloc(pbi->macroblockCount + 32, 0)) != 0) {
                        pbi->macroblockStorage = (unsigned char *)ALIGN32(pbi->macroblockStorageAllocation);
                        if ((pbi->macroblockByteTableAllocation = duck_malloc(pbi->macroblockCount + 32, 0)) != 0) {
                            pbi->macroblockByteTable = (unsigned char *)ALIGN32(pbi->macroblockByteTableAllocation);
                            if ((pbi->macroblockWordTableAllocation = duck_malloc(pbi->macroblockCount * sizeof(unsigned int) + 32, 0)) != 0) {
                                pbi->macroblockWordTable = (unsigned int *)ALIGN32(pbi->macroblockWordTableAllocation);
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
    pbi->postprocessFrameAllocation = 0;
    pbi->currentFrameAllocation = 0;
    pbi->goldenFrameAllocation = 0;
    pbi->lastFrameAllocation = 0;
    pbi->currentFrame = 0;
    pbi->goldenFrame = 0;
    pbi->lastFrame = 0;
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

extern const int lbl_80608AC8[][2];

// Rebuild the block geometry and prediction surfaces after changing the video dimensions.
int VP6_InitFrameDetails(PB_INSTANCE *pbi)
{
    unsigned int width, height;
    unsigned int yBytes, uvBytes, yBorderedBytes, uvBorderedBytes;
    unsigned int frameBytes;
    int i;

    if (pbi->cpuFree != 0) {
        VP6_SetPbParam(pbi, PBC_SET_CPU_FREE, pbi->cpuFree);
    }
    width = pbi->config.width;
    height = pbi->config.height;
    pbi->config.yPitch = width + 96;
    pbi->config.uvPitch = (int)pbi->config.yPitch / 2;
    pbi->yPlaneOffset = 0;
    pbi->yBorderedOffset = 0;
    pbi->yBlocksAcross = width / pbi->config.blockWidth;
    pbi->yBlocksDown = height / pbi->config.blockHeight;
    pbi->yBlockCount = pbi->yBlocksAcross * pbi->yBlocksDown;
    yBorderedBytes = pbi->config.yPitch * (height + 96);
    yBytes = width * height;
    pbi->blockCount = pbi->yBlockCount * 3 / 2;
    pbi->uvBlockCount = pbi->yBlockCount / 4;
    uvBorderedBytes = yBorderedBytes / 4;
    uvBytes = yBytes / 4;
    pbi->vPlaneOffset = yBytes + uvBytes;
    pbi->vBorderedOffset = yBorderedBytes + uvBorderedBytes;
    pbi->yPlaneBytes = yBytes;
    pbi->uvPlaneBytes = uvBytes;
    pbi->yBorderedBytes = yBorderedBytes;
    pbi->uvBorderedBytes = uvBorderedBytes;
    pbi->uPlaneOffset = yBytes;
    pbi->uBorderedOffset = yBorderedBytes;
    frameBytes = yBorderedBytes + 2 * uvBorderedBytes;
    pbi->macroblockRows = height / 16 + 6 + (height % 16 != 0);
    pbi->macroblockColumns = width / 16 + 6 + (width % 16 != 0);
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
            ((pbi->outputHeight + 32) * 3) * (pbi->outputWidth + 32) / 2 + 32, 0);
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
