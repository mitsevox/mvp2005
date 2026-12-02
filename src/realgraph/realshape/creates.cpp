// The SN maps anchor the shape creation family. The provisional start follows the
// isolated leaf after fontkern, and the end precedes the directory lookup pair.
#include "shape.h"

#include "realcore/realmem.h"
#include "libc/stdio.h"

// Resolve a requested color depth before sizing the pixels, with 32 as the default.
int SHAPE_bpctobpp(int depth) {
    if (!depth) {
        depth = 32;
    }
    unsigned char type = SHAPE_type(depth);
    return SHAPE_depth(&type);
}

// Mip levels after the base image start on 32-byte boundaries.
int SHAPE_imagesize(int width, int height, int depth, int mipmaps) {
    int bpp = SHAPE_bpctobpp(depth);
    int size = 0;
    int bits = 16;
    if (bpp != 15) {
        bits = bpp;
    }
    if (width < 1 || width > 65536 || height < 1 || height > 65536 ||
        width * height > 1000000000 || !SHAPE_type(bpp)) {
        return 0;
    }
    for (int mipmap = 0; mipmap <= mipmaps; ++mipmap) {
        int mipWidth = width >> mipmap;
        int mipHeight = height >> mipmap;
        if (mipWidth < 1) {
            mipWidth = 1;
        }
        if (mipHeight < 1) {
            mipHeight = 1;
        }
        if (size) {
            size = (size + 31) & ~31;
        }
        size += ((mipWidth * bits + 7) / 8) * mipHeight;
        if (mipWidth == 1 && mipHeight == 1) {
            break;
        }
    }
    return size;
}


// Indexed pixels use a palette of 16 or 256 colors.
int SHAPE_clutentries(int depth) {
    switch (depth) {
    case 8:
        return 256;
    case 4:
        return 16;
    default:
        return 0;
    }
}

// Include the optional palette, comment and material records in the allocation.
extern "C" int SHAPE_createsize(int width, int height, int depth, int clutDepth, int mipmaps,
                                int commentSize, int metalSize) {
    int bits = SHAPE_bpctobpp(depth);
    int size = SHAPE_imagesize(width, height, depth, mipmaps);
    size += sizeof(SHAPE);
    if (bits <= 8 && clutDepth) {
        if (clutDepth == 15) {
            clutDepth = 16;
        }
        if (size) {
            size = (size + 31) & ~31;
        }
        int clutSize = (SHAPE_clutentries(bits) * clutDepth) / 8 + sizeof(SHAPE);
        size = ((size + 15) & ~15) + clutSize;
    }
    if (commentSize) {
        size += 8 + commentSize;
    }
    if (metalSize) {
        size += sizeof(SHAPE) + metalSize;
    }
    return size;
}

// Lay out the shape header, pixels and any requested metadata in the supplied storage.
extern "C" void SHAPE_createat(SHAPE* shape, int width, int height, int bpp, int clutbpp, int mipmaps,
                                int commentSize, int metalSize) {
    if (!bpp) {
        bpp = 32;
    }
    SHAPE* last = shape;
    int type = SHAPE_type(bpp);
    MEM_fill(shape, 0, sizeof(SHAPE));
    shape->type = type;
    shape->width = width;
    shape->height = height;
    shape->mipmaps = mipmaps;
    SHAPE* next = (SHAPE*)((char*)(shape + 1) + SHAPE_imagesize(width, height, bpp, mipmaps));

    if (bpp <= 8 && clutbpp) {
        int colors = SHAPE_clutentries(bpp);
        int clutType = SHAPE_cluttype(clutbpp);
        int clutBits = 16;
        if (clutbpp != 15) {
            clutBits = clutbpp;
        }
        int offset = ((char*)next - (char*)last + 31) & ~31;
        next = (SHAPE*)((char*)last + offset);
        last->next = (char*)next - (char*)last;
        MEM_fill(next, 0, sizeof(SHAPE));
        next->type = clutType;
        next->height = 1;
        next->width = colors;

        int bits;
        if (clutbpp > 31) {
            unsigned char* data = (unsigned char*)INLINESHAPE_data(next);
            bits = colors * clutBits;
            for (int i = 0; i < colors; ++i) {
                data[i * 4] = 255;
                data[i * 4 + 1] = data[i * 4 + 2] = data[i * 4 + 3] = i;
            }
        } else {
            void* data = INLINESHAPE_data(next);
            bits = colors * clutBits;
            MEM_fill(data, ~0U, bits / 8);
        }
        last = next;
        next = (SHAPE*)((char*)(next + 1) + bits / 8);
    }

    if (commentSize) {
        last->next = (char*)next - (char*)last;
        int size = commentSize + 8;
        MEM_fill(next, 0, size);
        last = next;
        ((SHAPECOMMENT*)next)->size = commentSize;
        next->type = SHP_COMMENT;
        next = (SHAPE*)((char*)next + size);
    }
    if (metalSize) {
        last->next = (char*)next - (char*)last;
        MEM_fill(next, 0, metalSize + sizeof(SHAPE));
        next->height = 16;
        next->type = SHP_METAL;
    }
}

// Allocate a labeled shape and initialize it once storage is available.
extern "C" SHAPE* SHAPE_create(int width, int height, int bpp, int clutbpp, int mipmaps, int memtype,
                               int commentSize, int metalSize) {
    SHAPE* shape = 0;
    int size = SHAPE_createsize(width, height, bpp, clutbpp, mipmaps, commentSize, metalSize);
    if (size) {
        char name[16];
        sprintf(name, "SHP%dx%dx%d", width, height, bpp);
        shape = (SHAPE*)SHAPE_memalloc(name, size, 0, 16, memtype);
        if (shape) {
            SHAPE_createat(shape, width, height, bpp, clutbpp, mipmaps, commentSize, metalSize);
        }
    }
    return shape;
}
