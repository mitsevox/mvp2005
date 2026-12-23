#ifndef RCMP_BIGSWIZZLER_H
#define RCMP_BIGSWIZZLER_H

#include <dolphin/gx.h>

// A tile grid describes the units stored together in a GX texture.
struct BigSwizzlerTileGrid {
    unsigned int tileWidth;
    unsigned int tileHeight;
    unsigned int width;
    unsigned int height;
    unsigned int columns;
    unsigned int rows;
    unsigned int tileArea;
};

// The X and Y of a texel after its linear index has been routed through the tile grid.
struct BigSwizzlerTexel {
    unsigned int x;
    unsigned int y;
};

// The GX map textures hold tile numbers and offsets within the original tiles.
struct tBigSwizzler {
    unsigned int tileWidth;
    unsigned int tileHeight;
    unsigned int width;
    unsigned int height;
    unsigned char (*tileData)[2];
    GXTexObj tileTexture;
    unsigned int offsetWidth;
    unsigned int offsetHeight;
    unsigned char (*offsetData)[2];
    GXTexObj offsetTexture;
};

void InitBigSwizzlerTileGrid(BigSwizzlerTileGrid* grid, unsigned int tileWidth,
                            unsigned int tileHeight, unsigned int width, unsigned int height);
void MapBigSwizzlerTexel(BigSwizzlerTexel* texel, unsigned int x, unsigned int y,
                        BigSwizzlerTileGrid* grid);
int BigSwizzlerIA8Offset(int x, int y, int width);
void DELETE_tBigSwizzler(tBigSwizzler* swizzler);
tBigSwizzler* NEW_tBigSwizzlerTexture(GXTexObj* texture);

#endif
