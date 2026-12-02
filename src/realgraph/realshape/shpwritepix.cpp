// The SN maps anchor the pixel writer. The following GX swizzle loop supplies
// the provisional end where the related object's head estimate crosses this body.
#include "realgraph/realshape/shape.h"

// The caller supplies a nibble-sized value for packed 4-bit textures.
extern "C" void SHAPE_writepixel(SHAPE* shape, int x, int y, int mip, unsigned int pixel) {
    if (x >= 0 && x < shape->width && y >= 0 && y < shape->height &&
        mip >= 0 && mip <= (int)shape->mipmaps) {
        const int bitOffset = SHAPE_getpixeloffset(shape, x, y, mip);
        unsigned char* data = (unsigned char*)INLINESHAPE_data(shape);
        unsigned char* address = data + (bitOffset >> 3);
        switch (SHAPE_depth(shape)) {
        case 4:
            if (bitOffset & 4) {
                *address = (*address & 0xF0) | pixel;
            } else {
                *address = (*address & 0xF) | (pixel << 4);
            }
            break;
        case 8:
            *address = pixel;
            break;
        case 15:
            *(unsigned short*)address = pixel;
            break;
        case 16:
            *(unsigned short*)address = pixel;
            break;
        case 24:
            address[0] = pixel >> 16;
            address[1] = pixel >> 8;
            address[2] = pixel;
            break;
        case 32:
            if (shape->swizzled) {
                *(unsigned short*)address = pixel >> 16;
                *(unsigned short*)(address + 32) = pixel;
            } else {
                *(unsigned int*)address = pixel;
            }
            break;
        }
    }
}
