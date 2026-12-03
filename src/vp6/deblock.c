#include "deblock.h"
#include <string.h>

// Center the deblocker's signed correction table on a zero edge difference.
int *SetupDeblockValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit)
{
    int *table = postProc->deblockValues;
    int *bounds = table + 256;
    int i;

    memset(table, 0, 512 * sizeof(*table));
    for (i = 0; i < limit; ++i) {
        bounds[-(limit + i)] = -limit + i;
        bounds[-i] = -i;
        bounds[i] = i;
        bounds[limit + i] = limit - i;
    }
    return bounds;
}

// Select the correction table for the frame quantizer before filtering its edges.
void SetupDeblocker(POSTPROC_INSTANCE *postProc)
{
    if (postProc->version > 1)
        postProc->deblockBounds = SetupDeblockValueArray_Generic(postProc, lbl_806EF454[postProc->frameQIndex]);
    else
        postProc->deblockBounds = lbl_806EF3F4(postProc, lbl_806EF454[postProc->frameQIndex]);
}

// Reset per-frame variances and select the filter used by the stream version.
void DeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest)
{
    memset(postProc->variances, 0, postProc->fragmentCount * sizeof(*postProc->variances));
    if (postProc->version > 1)
        SetupDeblocker(postProc);

    if (postProc->version > 4) {
        DeblockPlaneNew(postProc, postProc->yPitch, 0, postProc->horizontalFragments,
            postProc->verticalFragments, source + postProc->yOffset, dest + postProc->yOffset,
            lbl_806EF448);
        DeblockPlaneNew(postProc, postProc->uvPitch, 0, postProc->horizontalFragments / 2,
            postProc->verticalFragments / 2, source + postProc->uOffset, dest + postProc->uOffset,
            lbl_806EF44C);
        DeblockPlaneNew(postProc, postProc->uvPitch, 0, postProc->horizontalFragments / 2,
            postProc->verticalFragments / 2, source + postProc->vOffset, dest + postProc->vOffset,
            lbl_806EF44C);
    } else {
        DeblockPlane(postProc, source, dest, 0);
        DeblockPlane(postProc, source, dest, 1);
        DeblockPlane(postProc, source, dest, 2);
    }
}

// Filter alternate luma rows as separate fields while retaining separate chroma planes.
void DeblockFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                            unsigned char *dest)
{
    int *variances;

    SetupDeblocker(postProc);
    variances = postProc->variances;
    memset(variances, 0, postProc->fragmentCount * sizeof(*variances));

    DeblockPlaneNew(postProc, postProc->yPitch * 2, 0, postProc->horizontalFragments,
        postProc->verticalFragments / 2, source + postProc->yOffset, dest + postProc->yOffset,
        lbl_806EF448);
    postProc->variances += postProc->horizontalFragments * postProc->verticalFragments / 2;
    DeblockPlaneNew(postProc, postProc->yPitch * 2, 0, postProc->horizontalFragments,
        postProc->verticalFragments / 2, source + (postProc->yOffset + postProc->yPitch),
        dest + (postProc->yOffset + postProc->yPitch), lbl_806EF448);

    postProc->variances = variances;
    DeblockPlaneNew(postProc, postProc->uvPitch, postProc->yFragmentCount,
        postProc->horizontalFragments / 2, postProc->verticalFragments / 2,
        source + postProc->uOffset, dest + postProc->uOffset, lbl_806EF44C);
    DeblockPlaneNew(postProc, postProc->uvPitch, postProc->yFragmentCount + postProc->uvFragmentCount,
        postProc->horizontalFragments / 2, postProc->verticalFragments / 2,
        source + postProc->vOffset, dest + postProc->vOffset, lbl_806EF44C);
}

// Preserve the outer rows and apply the final band's vertical-edge filter.
void DeblockPlaneNew(POSTPROC_INSTANCE *postProc, unsigned int pitch,
                     unsigned int firstFragment, unsigned int fragmentsAcross,
                     unsigned int fragmentsDown, const unsigned char *source,
                     unsigned char *dest, const int *scale)
{
    DEBLOCK_BAND filterBottom = DeblockVerticalEdgesInNonFilteredBandNewFilter;
    DEBLOCK_BAND filterBand = lbl_806EF3EC;
    unsigned int row;
    unsigned int fragmentRow;

    for (row = 0; row < 4; ++row)
        memcpy(dest + row * pitch, source + row * pitch, pitch);

    for (fragmentRow = 1; fragmentRow < fragmentsDown; ++fragmentRow) {
        source += pitch * 8;
        dest += pitch * 8;
        filterBand(postProc, source, dest, pitch, fragmentsAcross, firstFragment, scale);
        firstFragment += fragmentsAcross;
    }

    for (row = 0; row < 4; ++row)
        memcpy(dest + (row + 4) * pitch, source + (row + 4) * pitch, pitch);

    filterBottom(postProc, source, dest, pitch, fragmentsAcross, firstFragment, scale);
}
