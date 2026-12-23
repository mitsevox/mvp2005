// The aligned UEFA and FIFA 2005 maps corroborate the existing librcmpvdz.a object edges.
#include "bigswizzler.h"
#include "rcmpbase.h"

#include <dolphin/os.h>

// Round each image dimension up to a whole number of tiles.
void InitBigSwizzlerTileGrid(BigSwizzlerTileGrid* grid, unsigned int tileWidth,
                            unsigned int tileHeight, unsigned int width, unsigned int height)
{
    grid->tileWidth = tileWidth;
    grid->tileHeight = tileHeight;
    grid->width = width;
    grid->height = height;
    const unsigned int lastX = width - 1;
    const unsigned int lastY = height - 1;
    grid->columns = (lastX + tileWidth) / tileWidth;
    grid->rows = (lastY + tileHeight) / tileHeight;
    grid->tileArea = tileWidth * tileHeight;
}

// Convert linear scan order to a tile column and a position within that tile.
void MapBigSwizzlerTexel(BigSwizzlerTexel* texel, unsigned int x, unsigned int y,
                        BigSwizzlerTileGrid* grid)
{
    unsigned int index = y * grid->width + x;
    unsigned int tile = index / grid->tileArea;
    unsigned int column = tile % grid->columns;
    unsigned int xInTile = x % grid->tileWidth;
    unsigned int yInTile = (index % grid->tileArea) / grid->tileWidth;
    unsigned int row = y / grid->tileHeight;
    texel->x = xInTile + column * grid->tileWidth;
    texel->y = yInTile + row * grid->tileHeight;
}

// Each GX IA8 block is four by four texels with two bytes per texel.
int BigSwizzlerIA8Offset(int x, int y, int width)
{
    return (((y >> 2) * ((width + 3) >> 2) + (x >> 2)) << 5) +
           (((y & 3) << 3) + ((x & 3) << 1));
}

// Free both GX lookup images before returning their owner to the movie allocator.
void DELETE_tBigSwizzler(tBigSwizzler* swizzler)
{
    RCMP::rcmp_sys.mFree(swizzler->tileData);
    RCMP::rcmp_sys.mFree(swizzler->offsetData);
    RCMP::rcmp_sys.mFree(swizzler);
}

// Make the two maps that let GX read a linear picture as if it were tiled: for each texel, the tile
// that holds it and its place in the tile. The maps repeat for each row of tiles.
tBigSwizzler* NEW_tBigSwizzlerTexture(GXTexObj* texture)
{
    unsigned int tileWidth = 0;
    unsigned int tileHeight = 0;
    unsigned int width = GXGetTexObjWidth(texture);
    unsigned int height = GXGetTexObjHeight(texture);
    switch (GXGetTexObjFmt(texture)) {
    case GX_TF_I4:
    case GX_TF_C4:
        tileWidth = 8;
        tileHeight = 8;
        break;
    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_C8:
        tileWidth = 8;
        tileHeight = 4;
        break;
    case GX_TF_IA8:
    case GX_TF_RGB565:
    case GX_TF_RGB5A3:
        tileWidth = 4;
        tileHeight = 4;
        break;
    }

    BigSwizzlerTileGrid grid;
    InitBigSwizzlerTileGrid(&grid, tileWidth, tileHeight, width, height);

    const char* name = "VD::tBigSwizzler";
    tBigSwizzler* swizzler = (tBigSwizzler*)RCMP::rcmp_sys.mAlloc(name, sizeof(tBigSwizzler), 0, 0,
                                                                RCMP::rcmp_sys.mAllocContext);
    swizzler->tileWidth = tileWidth;
    swizzler->tileHeight = tileHeight;
    swizzler->width = width;
    swizzler->height = tileHeight;
    swizzler->tileData = (unsigned char(*)[2])RCMP::rcmp_sys.mAlloc(
        name, width * tileHeight * 2, 32, 0, RCMP::rcmp_sys.mAllocContext);
    swizzler->offsetWidth = width;
    swizzler->offsetHeight = tileHeight;
    swizzler->offsetData = (unsigned char(*)[2])RCMP::rcmp_sys.mAlloc(
        name, width * tileHeight * 2, 32, 0, RCMP::rcmp_sys.mAllocContext);

    unsigned int x;
    unsigned int y;
    BigSwizzlerTexel texel;
    for (y = 0; y < swizzler->height; y++) {
        for (x = 0; x < swizzler->width; x++) {
            MapBigSwizzlerTexel(&texel, x, y, &grid);
            int offset = BigSwizzlerIA8Offset(x, y, swizzler->offsetWidth);
            unsigned char* pair = swizzler->tileData[offset / 2];
            pair[0] = texel.x / tileWidth;
            pair[1] = texel.y / tileHeight;
        }
    }
    GXInitTexObj(&swizzler->tileTexture, swizzler->tileData, swizzler->width, swizzler->height,
                 GX_TF_IA8, GX_CLAMP, GX_REPEAT, 0);
    GXInitTexObjLOD(&swizzler->tileTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, 0, 0, GX_ANISO_1);

    for (y = 0; y < swizzler->offsetHeight; y++) {
        for (x = 0; x < swizzler->offsetWidth; x++) {
            MapBigSwizzlerTexel(&texel, x, y, &grid);
            int offset = BigSwizzlerIA8Offset(x, y, swizzler->offsetWidth);
            unsigned char* pair = swizzler->offsetData[offset / 2];
            pair[0] = texel.x % tileWidth;
            // The row counts from this one, and 128 stands for no change.
            pair[1] = texel.y % tileHeight - y + 128;
        }
    }
    GXInitTexObj(&swizzler->offsetTexture, swizzler->offsetData, swizzler->offsetWidth,
                 swizzler->offsetHeight, GX_TF_IA8, GX_CLAMP, GX_REPEAT, 0);
    GXInitTexObjLOD(&swizzler->offsetTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, 0, 0, GX_ANISO_1);

    DCFlushRange(swizzler->tileData, swizzler->width * swizzler->height * 2);
    DCFlushRange(swizzler->offsetData, swizzler->offsetWidth * swizzler->offsetHeight * 2);
    return swizzler;
}
