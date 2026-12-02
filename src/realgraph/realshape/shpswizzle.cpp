#include "realgraph/realshape/shape.h"
#include "realgraph/realshape/swizzle.h"

// Tiles each mip level for GX, stopping at the first unsupported pixel depth.
int SHAPE_swizzleat(SHAPE* dest, SHAPE* source) {
    int level = 0;
    int success = 1;
    int width = source->width;
    int height = source->height;
    const int levels = source->mipmaps + 1;
    for (; level < levels && success; ++level) {
        const void* sourcePixels = SHAPE_getpixeladr(source, 0, 0, level);
        void* destPixels = SHAPE_getpixeladr(dest, 0, 0, level);
        switch (SHAPE_depth(source)) {
        case 4:
            SHAPE_swizzle4(destPixels, sourcePixels, width, height);
            break;
        case 8:
            SHAPE_swizzle8(destPixels, sourcePixels, width, height);
            break;
        case 15:
        case 16:
            SHAPE_swizzle16(destPixels, sourcePixels, width, height);
            break;
        case 32:
            SHAPE_swizzle32(destPixels, sourcePixels, width, height);
            break;
        default:
            success = 0;
            break;
        }
        width >>= 1;
        height >>= 1;
    }
    dest->swizzled = 1;
    return success;
}

// Makes a tiled clone of the source and leaves an already tiled clone alone.
SHAPE* SHAPE_swizzle(SHAPE* source) {
    SHAPE* dest = SHAPE_clone(source);
    if (dest && !dest->swizzled) {
        SHAPE_swizzleat(dest, source);
    }
    return dest;
}
