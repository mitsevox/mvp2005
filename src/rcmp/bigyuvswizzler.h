#ifndef RCMP_BIGYUVSWIZZLER_H
#define RCMP_BIGYUVSWIZZLER_H

#include "bigswizzler.h"

// In progress. Three colour lookup palettes share two swizzlers because U and V have the same dimensions.
struct tBigYUVSwizzler {
    unsigned char yPalette[256][2];
    unsigned char vPalette[256][2];
    unsigned char uPalette[256][2];
    tBigSwizzler* ySwizzler;
    tBigSwizzler* chromaSwizzler;
    GXTlutObj yLookup;
    GXTlutObj vLookup;
    GXTlutObj uLookup;
    // The trailing storage between the final palette object and the allocation end is in progress.
    char mPad62C[0x14];
};

void DELETE_tBigYUVSwizzler(tBigYUVSwizzler* swizzler);
tBigYUVSwizzler* NEW_tBigYUVSwizzlerTexture(GXTexObj* yTexture, GXTexObj* vTexture,
                                          GXTexObj* uTexture);
void tBigYUVSwizzler_DrawSetup(tBigYUVSwizzler* swizzler, GXTexObj* yTexture, GXTexObj* vTexture,
                               GXTexObj* uTexture);

#endif
