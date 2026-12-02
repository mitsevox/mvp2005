#include "realgraph/realshape/shape.h"

// Returns zero outside the image and reads the requested packed or linear pixel.
extern "C" unsigned int SHAPE_readpixel(const SHAPE* shape, int x, int y, int mip) {
    unsigned int pixel = 0;
    if (x >= 0 && x < shape->width && y >= 0 && y < shape->height &&
        mip >= 0 && mip <= (int)shape->mipmaps) {
        const int bitOffset = SHAPE_getpixeloffset(shape, x, y, mip);
        const unsigned char* data = (const unsigned char*)INLINESHAPE_data(shape);
        const unsigned char* address = data + (bitOffset >> 3);
        switch (SHAPE_depth(shape)) {
        case 4:
            if (bitOffset & 4) {
                pixel = *address & 0xF;
            } else {
                pixel = *address >> 4;
            }
            break;
        case 8:
            pixel = *address;
            break;
        case 15:
        case 16:
            pixel = *(const unsigned short*)address;
            break;
        case 24:
            pixel = (address[0] << 16) | (address[1] << 8) | address[2];
            break;
        case 32:
            if (shape->swizzled) {
                pixel = ((unsigned int)*(const unsigned short*)address << 16) |
                        *(const unsigned short*)(address + 32);
            } else {
                pixel = *(const unsigned int*)address;
            }
            break;
        }
    }
    return pixel;
}
