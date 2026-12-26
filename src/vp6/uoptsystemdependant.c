// The UEFA build places this setup routine in uoptsystemdependant.c.
// The retail boundary with the following Duck allocation wrappers remains provisional.

#include "criticalpath.h"
#include "pb_globals.h"
#include "vputil.h"

// The GameCube's inverse transform has no runtime constant setup.
void fillidctconstants(void)
{
}

// Select the GameCube block operations and the inverse transform for each scan limit.
void UtilMachineSpecificConfig(void)
{
    int scanLimit;

    for (scanLimit = 0; scanLimit < 65; ++scanLimit) {
        if (scanLimit <= 1)
            idct[scanLimit] = IDct1_GC;
        else if (scanLimit <= 10)
            idct[scanLimit] = IDct10_GC;
        else
            idct[scanLimit] = IDctSlow_GC;
    }
    for (scanLimit = 0; scanLimit < 65; ++scanLimit) {
        if (scanLimit <= 1)
            idctc[scanLimit] = IDct1_GC;
        else if (scanLimit <= 10)
            idctc[scanLimit] = IDct10_GC;
        else
            idctc[scanLimit] = IDctSlow_GC;
    }

    ClearSysState = ClearSysState_C;
    ReconIntra = ScalarReconIntra_GC;
    ReconInter = ScalarReconInter_GC;
    ReconInterHalfPixel2 = ScalarReconInterHalfPixel2;
    AverageBlock = AverageBlock_C;
    UnpackBlock = UnpackBlock_GC;
    ReconBlock = ReconBlock_GC;
    SubtractBlock = SubtractBlock_C;
    CopyBlock = CopyBlock_C;
    Copy12x12 = Copy12x12_C;
    FilterBlockBil_8 = FilterBlockBil_8_C;
    FilterBlock = FilterBlock_GC;
}
