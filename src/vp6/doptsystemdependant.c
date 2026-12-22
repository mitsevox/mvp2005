#include "deblock.h"
#include "dering.h"
#include "loopfilter.h"
#include "postproc.h"
#include "scale.h"
#include "simpledeblocker.h"

// Point the postprocessor at its working routines. This build uses the plain C version of each.
void PostProcMachineSpecificConfig(unsigned int version)
{
    lbl_806EF3F8 = FilterHoriz_Generic;
    lbl_806EF3FC = FilterVert_Generic;
    lbl_806EF3F0 = SetupBoundingValueArray_Generic;
    lbl_806EF3F4 = SetupDeblockValueArray_Generic;
    lbl_806EF3DC = DeringBlockWeak_C;
    lbl_806EF3E0 = DeringBlockStrong_C;
    lbl_806EF3E4 = DeblockLoopFilteredBand_C;
    lbl_806EF3E8 = DeblockNonFilteredBand_C;
    lbl_806EF3EC = DeblockNonFilteredBandNewFilter_C;
    lbl_806EF3D4 = FilterHoriz_Simple_C;
    lbl_806EF3D8 = FilterVert_Simple_C;

    lbl_806EF3C0 = HorizontalLine_1_2_Scale_C;
    lbl_806EF3CC = VerticalBand_1_2_Scale_C;
    lbl_806EF3D0 = LastVerticalBand_1_2_Scale_C;
    lbl_806EF3C4 = HorizontalLine_3_5_Scale_C;
    lbl_806EF3B8 = VerticalBand_3_5_Scale_C;
    lbl_806EF3BC = LastVerticalBand_3_5_Scale_C;
    lbl_806EF3C8 = HorizontalLine_4_5_Scale_C;
    lbl_806EF3B0 = VerticalBand_4_5_Scale_C;
    lbl_806EF3B4 = LastVerticalBand_4_5_Scale_C;

    lbl_806EF3AC = FilteringHoriz_8_C;
    lbl_806EF3A8 = FilteringVert_8_C;
    lbl_806EF3A4 = FilteringHoriz_12_C;
    lbl_806EF3A0 = FilteringVert_12_C;

    lbl_806EF404 = CFastDeInterlace;
    lbl_806EF400 = ClampLevels_C;
    lbl_806EF408 = PlaneAddNoise_C;
}
