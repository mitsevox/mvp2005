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

extern const int *lbl_806EF454;
extern int *(*lbl_806EF3F4)(POSTPROC_INSTANCE *, int);

// Select the correction table for the frame quantizer before filtering its edges.
void SetupDeblocker(POSTPROC_INSTANCE *postProc)
{
    if (postProc->version > 1)
        postProc->deblockBounds = SetupDeblockValueArray_Generic(postProc, lbl_806EF454[postProc->frameQIndex]);
    else
        postProc->deblockBounds = lbl_806EF3F4(postProc, lbl_806EF454[postProc->frameQIndex]);
}
