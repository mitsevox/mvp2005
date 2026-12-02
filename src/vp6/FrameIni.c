#include "frameini.h"
#include "duck_mem.h"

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
            pbi->aboveContextY = (unsigned char *)ALIGN32(pbi->aboveContextYAllocation);
            if ((pbi->aboveContextUAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                pbi->aboveContextU = (unsigned char *)ALIGN32(pbi->aboveContextUAllocation);
                if ((pbi->aboveContextVAllocation = duck_malloc((pbi->yBlocksAcross / 2) * 16 + 160, 0)) != 0) {
                    pbi->aboveContextV = (unsigned char *)ALIGN32(pbi->aboveContextVAllocation);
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

    if ((pbi->currentFrameAllocation = duck_malloc(pbi->yFrameStride + bufferBytes, 0)) != 0) {
        pbi->currentFrame = (unsigned char *)ALIGN32(pbi->currentFrameAllocation);
        if ((pbi->goldenFrameAllocation = duck_malloc(pbi->yFrameStride + bufferBytes, 0)) != 0) {
            pbi->goldenFrame = (unsigned char *)ALIGN32(pbi->goldenFrameAllocation);
            if ((pbi->lastFrameAllocation = duck_malloc(pbi->yFrameStride + bufferBytes, 0)) != 0) {
                pbi->lastFrame = (unsigned char *)ALIGN32(pbi->lastFrameAllocation);
                return 1;
            }
        }
    }
    VP6_DeleteFrameInfo(pbi);
    return 0;
}

// VP6 samples the luma plane in eight-by-eight blocks.
void VP6_InitialiseConfiguration(PB_INSTANCE *pbi)
{
    pbi->blockWidth = 8;
    pbi->blockHeight = 8;
}
