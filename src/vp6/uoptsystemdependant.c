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
            lbl_8069C4A0[scanLimit] = IDct1_GC;
        else if (scanLimit <= 10)
            lbl_8069C4A0[scanLimit] = IDct10_GC;
        else
            lbl_8069C4A0[scanLimit] = IDctSlow_GC;
    }
    for (scanLimit = 0; scanLimit < 65; ++scanLimit) {
        if (scanLimit <= 1)
            lbl_8069C5A4[scanLimit] = IDct1_GC;
        else if (scanLimit <= 10)
            lbl_8069C5A4[scanLimit] = IDct10_GC;
        else
            lbl_8069C5A4[scanLimit] = IDctSlow_GC;
    }

    lbl_806EF424 = ClearSysState_C;
    lbl_806EF414 = ScalarReconIntra_GC;
    lbl_806EF418 = ScalarReconInter_GC;
    lbl_806EF41C = ScalarReconInterHalfPixel2;
    lbl_806EF434 = AverageBlock_C;
    lbl_806EF430 = UnpackBlock_GC;
    lbl_806EF428 = ReconBlock_GC;
    lbl_806EF42C = SubtractBlock_C;
    lbl_806EF438 = CopyBlock_C;
    lbl_806EF43C = Copy12x12_C;
    lbl_806EF440 = FilterBlockBil_8_C;
    lbl_806EF444 = FilterBlock_GC;
}
