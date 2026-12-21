// tevstage.cpp: libeaglSNz.a(tevstage.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name is
// theirs. EAGL's copy of the GPU's TEV stages (the colour combiner).
#include "eagl/tevstage.h"
#include <dolphin/gx/GXTev.h>

using namespace EAGL;

unsigned char TevStage::gNumActiveStages = 1;
// Set when a stage changes, so SetHardware knows to send the stages again.
bool TevStage::gTevStageDirtyFlag = true;
bool TevStage::gPS2StyleOverBrightColours = false;
bool TevStage::gPS2StyleOverBrightAlpha = false;
TevStage TevStages::gTevStages[16];

// Sends the active colour combiner stages to GX when their settings have changed.
void TevStage::SetHardware() {
    if (!gTevStageDirtyFlag)
        return;

    gTevStageDirtyFlag = false;
    const int numStages = gNumActiveStages;
    GXSetNumTevStages(numStages);
    for (int i = 0; i < numStages; ++i) {
        const TevStage& stage = TevStages::gTevStages[i];
        GXTevScale colourScale = stage.mCscale;
        GXTevScale alphaScale = stage.mAscale;
        if (i == numStages - 1) {
            if (gPS2StyleOverBrightColours) {
                if (colourScale == GX_CS_SCALE_1)
                    colourScale = GX_CS_SCALE_2;
                else if (colourScale == GX_CS_SCALE_2)
                    colourScale = GX_CS_SCALE_4;
                else if (colourScale == GX_CS_DIVIDE_2)
                    colourScale = GX_CS_SCALE_1;
            }
            if (gPS2StyleOverBrightAlpha) {
                if (stage.mAscale == GX_CS_SCALE_1)
                    alphaScale = GX_CS_SCALE_2;
                else if (stage.mAscale == GX_CS_SCALE_2)
                    alphaScale = GX_CS_SCALE_4;
                else if (stage.mAscale == GX_CS_DIVIDE_2)
                    alphaScale = GX_CS_SCALE_1;
            }
        }
        const GXTevStageID stageID = (GXTevStageID)i;
        // GX range-checks the map after removing only GX_TEX_DISABLE.
        GXSetTevOrder(stageID, stage.mCoord, (GXTexMapID)(stage.mMap & 0x7FFFFFFFu), stage.mColour);
        GXSetTevAlphaIn(stageID, stage.mAa, stage.mAb, stage.mAc, stage.mAd);
        GXSetTevAlphaOp(stageID, stage.mAop, stage.mAbias, alphaScale, stage.mAclamp, stage.mAout_reg);
        GXSetTevColorIn(stageID, stage.mCa, stage.mCb, stage.mCc, stage.mCd);
        GXSetTevColorOp(stageID, stage.mCop, stage.mCbias, colourScale, stage.mCclamp, stage.mCout_reg);
        GXSetTevKColorSel(stageID, stage.mKColourSel);
        GXSetTevKAlphaSel(stageID, stage.mKAlphaSel);
        GXSetTevSwapMode(stageID, stage.mRasSel, stage.mTexSel);
    }
}

// A stage that modulates the texture by the vertex colour, with no swaps.
TevStage::TevStage() {
    mAa = GX_CA_ZERO;
    mAb = GX_CA_TEXA;
    mAc = GX_CA_RASA;
    mAd = GX_CA_ZERO;
    mCa = GX_CC_ZERO;
    mCb = GX_CC_TEXC;
    mCc = GX_CC_RASC;
    mCd = GX_CC_ZERO;
    mAop = GX_TEV_ADD;
    mAbias = GX_TB_ZERO;
    mAscale = GX_CS_SCALE_1;
    mAclamp = 1;
    mAout_reg = GX_TEVPREV;
    mCop = GX_TEV_ADD;
    mCbias = GX_TB_ZERO;
    mCscale = GX_CS_SCALE_1;
    mCclamp = 1;
    mCout_reg = GX_TEVPREV;
    mMap = GX_TEXMAP0;
    mCoord = GX_TEXCOORD0;
    mColour = GX_COLOR0A0;
    mKColourSel = GX_TEV_KCSEL_K0;
    mKAlphaSel = GX_TEV_KASEL_1;
    mRasSel = GX_TEV_SWAP0;
    mTexSel = GX_TEV_SWAP0;
}

// Sets the four alpha inputs.
void TevStage::SetAlphaIn(GXTevAlphaArg a, GXTevAlphaArg b, GXTevAlphaArg c, GXTevAlphaArg d) {
    mAa = a;
    mAb = b;
    mAc = c;
    mAd = d;
    gTevStageDirtyFlag = true;
}

// Sets the four colour inputs.
void TevStage::SetColourIn(GXTevColorArg a, GXTevColorArg b, GXTevColorArg c, GXTevColorArg d) {
    mCa = a;
    mCb = b;
    mCc = c;
    mCd = d;
    gTevStageDirtyFlag = true;
}

// Sets how the colour inputs combine and where the result goes.
void TevStage::SetColourOp(GXTevOp op, GXTevBias bias, GXTevScale scale, unsigned char clamp,
                           GXTevRegID outReg) {
    mCop = op;
    mCbias = bias;
    mCscale = scale;
    mCclamp = clamp;
    mCout_reg = outReg;
    gTevStageDirtyFlag = true;
}

// Picks the constant colour this stage reads.
void TevStage::SetKColourSel(GXTevKColorSel sel) {
    mKColourSel = sel;
    gTevStageDirtyFlag = true;
}

// Picks the constant alpha this stage reads.
void TevStage::SetKAlphaSel(GXTevKAlphaSel sel) {
    mKAlphaSel = sel;
    gTevStageDirtyFlag = true;
}

// Picks the texture map and the texture coordinates this stage reads.
void TevStage::SetTextureMapAndUVs(GXTexMapID map, GXTexCoordID coord) {
    mMap = map;
    mCoord = coord;
    gTevStageDirtyFlag = true;
}

// Makes this the given stage's settings.
void TevStage::Use(unsigned int stage) const {
    TevStage& target = TevStages::gTevStages[stage];
    if (&target == this)
        return;
    target = *this;
    gTevStageDirtyFlag = true;
}

// Turns PS2-style overbright on or off for the last stage's colour and alpha.
void TevStage::SetPS2StyleOverBright(bool colours, bool alpha) {
    if (gPS2StyleOverBrightColours != colours || gPS2StyleOverBrightAlpha != alpha)
        gTevStageDirtyFlag = true;
    gPS2StyleOverBrightColours = colours;
    gPS2StyleOverBrightAlpha = alpha;
}

// Whether PS2-style overbright is on for colour and for alpha.
void TevStage::GetPS2StyleOverBright(bool& colours, bool& alpha) {
    colours = gPS2StyleOverBrightColours;
    alpha = gPS2StyleOverBrightAlpha;
}

// Sets how many stages GX runs.
void TevStage::SetNumActiveStages(unsigned char numStages) {
    gNumActiveStages = numStages;
    gTevStageDirtyFlag = true;
}

// Puts every stage back to its start: stage 0 modulates the texture by the vertex colour; the
// others read texture map and coordinate set i and output white with the constant alpha; the
// four swap tables are RGBA, red, green and blue; only stage 0 is active.
void TevStage::ResetToDefault() {
    TevStage defaultStage;
    TevStages::gTevStages[0] = defaultStage;
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);

    for (int i = 1; i < 16; i++) {
        TevStages::gTevStages[i] = defaultStage;
        TevStages::gTevStages[i].SetTextureMapAndUVs((GXTexMapID)i, (GXTexCoordID)i);
        TevStages::gTevStages[i].SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
        TevStages::gTevStages[i].SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevSwapMode((GXTevStageID)i, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }

    SetNumActiveStages(1);
}
