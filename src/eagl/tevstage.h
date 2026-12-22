// tevstage.h: EAGL's TEV stages, its copy of the GPU's texture-environment (colour combiner)
// settings (libeaglSNz.a(tevstage.o) in the FIFA 2005 and UEFA CL 04-05 maps). The file name is
// ours. The layouts are EA's, from the DWARF in the disc's libmatd.a (InstanceCrowd.o .debug
// offsets; all 25 objects agree). That DWARF leaves out member functions that are not inline, so
// the methods declared are the ones the matched code needs, under the names the reference maps
// give where they give one. Left out: the operator new and delete overloads.
#ifndef EAGL_TEVSTAGE_H
#define EAGL_TEVSTAGE_H

#include "eagl/base.h"
#include <dolphin/gx/GXEnum.h>

namespace EAGL {

// One TEV stage's settings (0x16421). Changing one marks the stages dirty, and SetHardware sends
// all the active stages to GX the next time it runs.
class TevStage {
public:
    GXTevAlphaArg mAa;           // 0x00
    GXTevAlphaArg mAb;           // 0x04
    GXTevAlphaArg mAc;           // 0x08
    GXTevAlphaArg mAd;           // 0x0C
    GXTevColorArg mCa;           // 0x10
    GXTevColorArg mCb;           // 0x14
    GXTevColorArg mCc;           // 0x18
    GXTevColorArg mCd;           // 0x1C
    GXTevOp mAop;                // 0x20
    GXTevBias mAbias;            // 0x24
    GXTevScale mAscale;          // 0x28
    unsigned char mAclamp;       // 0x2C
    GXTevRegID mAout_reg;        // 0x30
    GXTevOp mCop;                // 0x34
    GXTevBias mCbias;            // 0x38
    GXTevScale mCscale;          // 0x3C
    unsigned char mCclamp;       // 0x40
    GXTevRegID mCout_reg;        // 0x44
    unsigned int mMap;           // 0x48
    GXTexCoordID mCoord;         // 0x4C
    GXChannelID mColour;         // 0x50
    GXTevKColorSel mKColourSel;  // 0x54
    GXTevKAlphaSel mKAlphaSel;   // 0x58
    GXTevSwapSel mRasSel;        // 0x5C
    GXTevSwapSel mTexSel;        // 0x60

    static unsigned char gNumActiveStages;
    static bool gTevStageDirtyFlag;
    static bool gPS2StyleOverBrightColours;
    static bool gPS2StyleOverBrightAlpha;

    TevStage();
    void SetAlphaIn(GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d);
    void SetColourIn(GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d);
    void SetColourOp(GXTevOp op, GXTevBias bias, GXTevScale scale, unsigned char clamp,
                     GXTevRegID outReg);
    void SetKColourSel(GXTevKColorSel sel);
    void SetKAlphaSel(GXTevKAlphaSel sel);
    void SetTextureMapAndUVs(GXTexMapID map, GXTexCoordID coord);
    void Use(unsigned int stage) const;
    static void SetPS2StyleOverBright(bool colours, bool alpha);
    static void GetPS2StyleOverBright(bool& colours, bool& alpha);
    static void SetNumActiveStages(unsigned char numStages);
    static void SetHardware();
    static void ResetToDefault();
    static TevStage& GetTevStage(unsigned int stagenum);
};

// The stages themselves (0x1A5B1).
class TevStages {
public:
    static TevStage gTevStages[16] EAGL_DATA;
};

// The settings of one of the stages.
inline TevStage& TevStage::GetTevStage(unsigned int stagenum) {
    return TevStages::gTevStages[stagenum];
}

} // namespace EAGL

#endif
