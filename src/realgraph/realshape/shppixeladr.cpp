// Provisional pixel-addressing unit. Both entries compute the same bit offset
// and fill the interval between the aligned destroy and hotspot units.
#include "shape.h"

int GetSwizzledPixelOffset(int x, int y, int width, int height, int depth);

// DXT1 addresses blocks. Other formats use their stored bits per pixel.
static inline int GetPixelOffset(const SHAPE* shape, int x, int y, int mipmap) {
    int width = shape->width;
    int height = shape->height;
    int blockX = x;
    int bpp = SHAPE_depth(shape);
    int blockY = y;
    int pixelOffset = 0;
    int mipOffset = 0;
    if (bpp == 15) {
        bpp = 16;
    }

    if (shape->type == GSH_DXT1) {
        width = ((width + 7) & ~7) >> 2;
        height = ((height + 7) & ~7) >> 2;
        bpp = 64;
    }

    int level = 0;
    if (level < mipmap) {
        do {
            mipOffset = (mipOffset + 31) & ~31;
            mipOffset += width * height * bpp;
            if (width > 1) {
                width >>= 1;
            }
            if (height > 1) {
                height >>= 1;
            }
        } while (++level < mipmap);
    }

    if (shape->type == GSH_DXT1) {
        blockX = x / 4;
        blockY = y / 4;
    }

    if (shape->swizzled) {
        pixelOffset = GetSwizzledPixelOffset(blockX, blockY, width, height, bpp);
    } else {
        pixelOffset = blockY * ((width * bpp + 7) & ~7) + blockX * bpp;
    }
    return pixelOffset + mipOffset;
}

// Return the bit offset, preserving the nibble selector of an indexed pixel.
extern "C" int SHAPE_getpixeloffset(const SHAPE* shape, int x, int y, int mipmap) {
    return GetPixelOffset(shape, x, y, mipmap);
}

// Return the byte containing a pixel (or DXT1 block) in the requested level.
extern "C" void* SHAPE_getpixeladr(SHAPE* shape, int x, int y, int mipmap) {
    unsigned char* data = (unsigned char*)INLINESHAPE_data(shape);
    return data + (GetPixelOffset(shape, x, y, mipmap) >> 3);
}
