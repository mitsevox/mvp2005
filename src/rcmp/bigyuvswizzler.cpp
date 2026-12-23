// The aligned UEFA and FIFA 2005 maps corroborate the existing librcmpvdz.a object edges.
#include "bigyuvswizzler.h"
#include "rcmpbase.h"

#include <dolphin/os.h>

// Release the luma and shared chroma maps before their palettes.
void DELETE_tBigYUVSwizzler(tBigYUVSwizzler* swizzler)
{
    DELETE_tBigSwizzler(swizzler->ySwizzler);
    DELETE_tBigSwizzler(swizzler->chromaSwizzler);
    RCMP::rcmp_sys.mFree(swizzler);
}

// Build three palettes for converting the luma and shared chroma textures in GX.
tBigYUVSwizzler* NEW_tBigYUVSwizzlerTexture(GXTexObj* yTexture, GXTexObj* vTexture,
                                          GXTexObj*)
{
    tBigYUVSwizzler* swizzler = (tBigYUVSwizzler*)RCMP::rcmp_sys.mAlloc(
        "VD::tBigSwizzler", sizeof(tBigYUVSwizzler), 32, 0, RCMP::rcmp_sys.mAllocContext);
    swizzler->ySwizzler = NEW_tBigSwizzlerTexture(yTexture);
    swizzler->chromaSwizzler = NEW_tBigSwizzlerTexture(vTexture);

    for (int i = 0; i < 256; i++) {
        float chroma = i - 128.0f;
        swizzler->yPalette[i][0] = 255;
        swizzler->yPalette[i][1] = i;
        swizzler->vPalette[i][0] = (int)(chroma * 0.701f + 128.0f);
        swizzler->vPalette[i][1] = (int)(chroma * -0.35705f + 256.0f / 3.0f);
        swizzler->uPalette[i][0] = (int)(chroma * -0.17205f + 128.0f / 3.0f);
        swizzler->uPalette[i][1] = (int)(chroma * 0.886f + 128.0f);
    }

    DCFlushRange(swizzler->yPalette, sizeof(swizzler->yPalette));
    DCFlushRange(swizzler->vPalette, sizeof(swizzler->vPalette));
    DCFlushRange(swizzler->uPalette, sizeof(swizzler->uPalette));
    GXInitTlutObj(&swizzler->yLookup, swizzler->yPalette, GX_TL_IA8, 256);
    GXInitTlutObj(&swizzler->vLookup, swizzler->vPalette, GX_TL_IA8, 256);
    GXInitTlutObj(&swizzler->uLookup, swizzler->uPalette, GX_TL_IA8, 256);
    return swizzler;
}

// Set GX up to draw a movie picture, which is stored line by line instead of in GX's tiles.
// Each plane is looked up through its two swizzler maps. The palettes turn the chroma planes into
// their parts of the red, green and blue, which the texture stages add up.
void tBigYUVSwizzler_DrawSetup(tBigYUVSwizzler* swizzler, GXTexObj* yTexture, GXTexObj* vTexture,
                               GXTexObj* uTexture)
{
    tBigSwizzler* chromaSwizzler = swizzler->chromaSwizzler;
    tBigSwizzler* ySwizzler = swizzler->ySwizzler;
    float offset[2][3];
    GXColor redGreen = {255, 255, 0, 0};
    GXColor greenBlue = {0, 255, 255, 0};

    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE2, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE3, GX_ITS_1, GX_ITS_1);

    GXInitTexObjLOD(uTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjLOD(vTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXInitTexObjLOD(yTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXLoadTlut(&swizzler->uLookup, GX_TLUT0);
    GXLoadTlut(&swizzler->vLookup, GX_TLUT1);
    GXLoadTlut(&swizzler->yLookup, GX_TLUT2);
    GXLoadTexObj(uTexture, GX_TEXMAP0);
    GXLoadTexObj(vTexture, GX_TEXMAP1);
    GXLoadTexObj(yTexture, GX_TEXMAP2);
    GXLoadTexObj(&chromaSwizzler->tileTexture, GX_TEXMAP3);
    GXLoadTexObj(&chromaSwizzler->offsetTexture, GX_TEXMAP4);
    GXLoadTexObj(&ySwizzler->tileTexture, GX_TEXMAP5);
    GXLoadTexObj(&ySwizzler->offsetTexture, GX_TEXMAP6);

    GXSetTevKColor(GX_KCOLOR0, redGreen);
    GXSetTevKColor(GX_KCOLOR1, greenBlue);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_ALPHA, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_ALPHA, GX_CH_GREEN, GX_CH_GREEN);

    GXSetNumTexGens(2);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEXCOORD0, GX_IDENTITY, GX_FALSE,
                      GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEXCOORD0, GX_IDENTITY, GX_FALSE,
                      GX_PTIDENTITY);

    // The tile map moves the lookup by whole tiles, the offset map by texels.
    offset[0][0] = chromaSwizzler->tileWidth / 16.0f;
    offset[0][1] = 0.0f;
    offset[1][1] = chromaSwizzler->tileHeight / 16.0f;
    offset[1][0] = 0.0f;
    offset[0][2] = 0.0f;
    offset[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_0, offset, 4);
    offset[0][0] = 1.0f / 16.0f;
    offset[0][1] = 0.0f;
    offset[1][1] = 1.0f / 16.0f;
    offset[1][0] = 0.0f;
    offset[0][2] = 0.0f;
    offset[1][2] = 0.0f;
    GXSetIndTexMtx(GX_ITM_1, offset, 4);

    GXSetNumIndStages(4);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP3);
    GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE, GX_ITM_0, GX_ITW_0,
                     GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE1, GX_TEXCOORD0, GX_TEXMAP4);
    GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE1, GX_ITF_8, GX_ITB_T, GX_ITM_1, GX_ITW_0,
                     GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE2, GX_TEXCOORD1, GX_TEXMAP5);
    GXSetTevIndirect(GX_TEVSTAGE3, GX_INDTEXSTAGE2, GX_ITF_8, GX_ITB_NONE, GX_ITM_0, GX_ITW_0,
                     GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    GXSetIndTexOrder(GX_INDTEXSTAGE3, GX_TEXCOORD1, GX_TEXMAP6);
    GXSetTevIndirect(GX_TEVSTAGE4, GX_INDTEXSTAGE3, GX_ITF_8, GX_ITB_T, GX_ITM_1, GX_ITW_0,
                     GX_ITW_OFF, GX_TRUE, GX_FALSE, GX_ITBA_OFF);

    GXSetNumTevStages(5);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevIndRepeat(GX_TEVSTAGE2);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE4, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);

    // Only the first of the two lookups of the chroma planes: nothing to draw yet.
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);

    // U gives its part of the green and the blue.
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP1, GX_TEV_SWAP2);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);

    // V adds its part of the red and the green.
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_SUBHALF, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP1, GX_TEV_SWAP1);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K0);

    // The first lookup of the brightness passes the colour on.
    GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);

    // The brightness itself.
    GXSetTevColorOp(GX_TEVSTAGE4, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE4, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE4, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE4, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
}
