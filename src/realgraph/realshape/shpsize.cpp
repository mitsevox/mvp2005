#include "shape.h"

#include "libc/string.h"

extern "C" int sizerefpack(const void* data, int* packedSize);

int SHAPE_swizzlesize32(int width, int height);
int SHAPE_swizzlesize16(int width, int height);
int SHAPE_swizzlesize8(int width, int height);
int SHAPE_swizzlesize4(int width, int height);

// Count the header and all levels, including padding between linear mipmaps.
int SHAPE_size(int type, int width, int height, unsigned int mipmaps, bool swizzled) {
    SHAPE shape;
    shape.type = type;
    int size = 0;
    int bpp = SHAPE_depth(&shape);
    if (bpp == 15) {
        bpp = 16;
    }
    unsigned int mipmap;
    if (swizzled) {
        for (mipmap = 0; mipmap <= mipmaps; ++mipmap) {
            switch (bpp) {
            case 32:
                size += SHAPE_swizzlesize32(width >> mipmap, height >> mipmap);
                break;
            case 15:
            case 16:
                size += SHAPE_swizzlesize16(width >> mipmap, height >> mipmap);
                break;
            case 8:
                size += SHAPE_swizzlesize8(width >> mipmap, height >> mipmap);
                break;
            case 4:
                size += SHAPE_swizzlesize4(width >> mipmap, height >> mipmap);
                break;
            }
        }
    } else {
        for (mipmap = 0; mipmap <= mipmaps; ++mipmap) {
            int mipWidth = width >> mipmap;
            int mipHeight = height >> mipmap;
            if (mipWidth < 1) {
                mipWidth = 1;
            }
            if (mipHeight < 1) {
                mipHeight = 1;
            }
            if (type == GSH_DXT1) {
                mipWidth = (mipWidth + 7) & ~7;
                mipHeight = (mipHeight + 7) & ~7;
            }
            if (size) {
                size = (size + 31) & ~31;
            }
            size += ((mipWidth * bpp + 7) / 8) * mipHeight;
        }
    }
    if (size) {
        size += sizeof(SHAPE);
    }
    return size;
}

// Return the bytes occupied by this record, using its stored size when compressed.
extern "C" int SHAPE_size(SHAPE* shape) {
    int size = 0;
    switch (shape->type) {
    case SHP_NAME:
        return sizeof(unsigned int) + strlen(((SHAPENAME*)shape)->name) + 1;
    case SHP_COMMENT:
        return sizeof(SHAPECOMMENT) + ((SHAPECOMMENT*)shape)->size;
    case SHP_HOT_SPOTS:
        return sizeof(SHAPEHOTSPOTS) + ((SHAPEHOTSPOTS*)shape)->count * 8;
    case SHP_METAL:
        if (shape->height & 16) {
            return sizeof(SHAPE) + (unsigned short)shape->width;
        }
        return sizeof(SHAPE);
    }
    if (shape->type & 0x80) {
        int packedSize = 0;
        if (sizerefpack(INLINESHAPE_data(shape), &packedSize)) {
            size = packedSize + sizeof(SHAPE);
        }
    } else {
        size = SHAPE_size(shape->type, shape->width, shape->height, shape->mipmaps, shape->swizzled);
    }
    return size;
}
