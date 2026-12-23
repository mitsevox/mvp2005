// The aligned UEFA and FIFA 2005 maps corroborate the existing librcmpvdz.a object edges.
#include "bigswizzler.h"
#include "rcmpbase.h"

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
