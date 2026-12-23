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
        swizzler->vPalette[i][1] = (int)(chroma * -0.35705f + 85.333336f);
        swizzler->uPalette[i][0] = (int)(chroma * -0.17205f + 42.666668f);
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
