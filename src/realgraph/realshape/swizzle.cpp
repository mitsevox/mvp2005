// The FIFA 2005 and UEFA CL 04-05 maps place this family in swizzle.cpp.
// The first entry follows SHAPE_writepixel and the last ends at swizzlesize.cpp.
#include "realgraph/realshape/swizzle.h"

// Arranges each 4x4 tile into separate alpha/red and green/blue halfword planes.
void GC_swizzle32(const unsigned char* source, int width, int height, int pitch, unsigned char* dest) {
    const int tilesWide = (width + 3) >> 2;
    width *= 4;
    for (int y = 0; y < height; ++y) {
        const int tileRow = (y >> 2) * tilesWide;
        const int row = (y & 3) << 3;
        const int sourceRow = y * pitch;
        for (int x = 0; x < width; ++x) {
            const int tile = (x >> 4) + tileRow;
            const int offset = (tile << 6) + row + ((x & 2) << 4) + ((x >> 1) & 6) + (x & 1);
            dest[offset] = source[x + sourceRow];
        }
    }
}

// Packs pairs of pixel bytes into 4x4 texture tiles.
void GC_swizzle16(const unsigned char* source, int width, int height, int pitch, unsigned char* dest) {
    const int tilesWide = (width + 3) >> 2;
    width *= 2;
    for (int y = 0; y < height; ++y) {
        const int tileRow = (y >> 2) * tilesWide;
        const int row = (y & 3) << 3;
        const int sourceRow = y * pitch;
        for (int x = 0; x < width; ++x) {
            const int tile = (x >> 3) + tileRow;
            const int offset = (tile << 5) + ((x & 7) + row);
            dest[offset] = source[x + sourceRow];
        }
    }
}

// Packs byte pixels into 8x4 texture tiles.
void GC_swizzle8(const unsigned char* source, int width, int height, int pitch, unsigned char* dest) {
    const int tilesWide = (width + 7) >> 3;
    for (int y = 0; y < height; ++y) {
        const int tileRow = (y >> 2) * tilesWide;
        const int row = (y & 3) << 3;
        const int sourceRow = y * pitch;
        for (int x = 0; x < width; ++x) {
            const int tile = (x >> 3) + tileRow;
            const int offset = (tile << 5) + ((x & 7) + row);
            dest[offset] = source[x + sourceRow];
        }
    }
}

// Copies packed nibbles into 8x8 tiles, retaining the last byte of an odd row.
void GC_swizzle4(const unsigned char* source, int width, int height, int pitch, unsigned char* dest) {
    const int tilesWide = (width + 7) >> 3;
    width = (width + 1) / 2;
    for (int y = 0; y < height; ++y) {
        const int tileRow = (y >> 3) * tilesWide;
        const int row = (y & 7) << 2;
        const int sourceRow = y * pitch;
        for (int x = 0; x < width; ++x) {
            const int tile = (x >> 2) + tileRow;
            const int offset = (tile << 5) + ((x & 3) + row);
            dest[offset] = source[x + sourceRow];
        }
    }
}

// Swizzles a tightly packed 32-bit image into the destination texture.
int SHAPE_swizzle32(void* dest, const void* source, int width, int height) {
    GC_swizzle32((const unsigned char*)source, width, height, (width * 32) >> 3, (unsigned char*)dest);
    return 1;
}

// Swizzles a tightly packed 16-bit image into the destination texture.
int SHAPE_swizzle16(void* dest, const void* source, int width, int height) {
    GC_swizzle16((const unsigned char*)source, width, height, (width * 16) >> 3, (unsigned char*)dest);
    return 1;
}

// Swizzles a tightly packed 8-bit image into the destination texture.
int SHAPE_swizzle8(void* dest, const void* source, int width, int height) {
    GC_swizzle8((const unsigned char*)source, width, height, (width * 8) >> 3, (unsigned char*)dest);
    return 1;
}

// Swizzles a tightly packed 4-bit image, rounding its source rows to whole bytes.
int SHAPE_swizzle4(void* dest, const void* source, int width, int height) {
    GC_swizzle4((const unsigned char*)source, width, height, (width * 4 + 7) >> 3, (unsigned char*)dest);
    return 1;
}
