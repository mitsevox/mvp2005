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
