// Both SN maps place the complete GetSwizzledPixelOffset body at the start
// of this object. Its four helpers fill the candidate tail before 0x803ED170.
static int GetSwizzledPixelOffset32(int x, int y, int width);
static int GetSwizzledPixelOffset16(int x, int y, int width);
static int GetSwizzledPixelOffset8(int x, int y, int width);
static int GetSwizzledPixelOffset4(int x, int y, int width);

// Returns a tiled pixel's bit offset, or zero for an unsupported depth.
int GetSwizzledPixelOffset(int x, int y, int width, int, int depth) {
    int offset = 0;
    switch (depth) {
    case 32:
        offset = GetSwizzledPixelOffset32(x, y, width);
        break;
    case 15:
        offset = GetSwizzledPixelOffset16(x, y, width);
        break;
    case 16:
        offset = GetSwizzledPixelOffset16(x, y, width);
        break;
    case 8:
        offset = GetSwizzledPixelOffset8(x, y, width);
        break;
    case 4:
        offset = GetSwizzledPixelOffset4(x, y, width);
        if (x & 1) {
            return (offset << 3) | 4;
        }
        break;
    }
    return offset << 3;
}

// Returns the byte offset of a 32-bit pixel's first halfword plane.
static int GetSwizzledPixelOffset32(int x, int y, int width) {
    const int tile = (y >> 2) * ((width + 3) >> 2) + (x >> 2);
    const int pixel = ((y & 3) << 3) + ((x & 3) << 1);
    return (tile << 6) | pixel;
}

// Returns the byte offset of a 16-bit pixel in a 4x4 tile.
static int GetSwizzledPixelOffset16(int x, int y, int width) {
    const int tile = (y >> 2) * ((width + 3) >> 2) + (x >> 2);
    const int pixel = ((y & 3) << 3) + ((x & 3) << 1);
    return (tile << 5) + pixel;
}

// Returns the byte offset of an 8-bit pixel in an 8x4 tile.
static int GetSwizzledPixelOffset8(int x, int y, int width) {
    const int tile = (y >> 2) * ((width + 7) >> 3) + (x >> 3);
    const int pixel = ((y & 3) << 3) + (x & 7);
    return (tile << 5) + pixel;
}

// Returns the containing byte's offset for a 4-bit pixel in an 8x8 tile.
static int GetSwizzledPixelOffset4(int x, int y, int width) {
    const int tile = (y >> 3) * ((width + 7) >> 3) + (x >> 3);
    const int pixel = ((y & 7) << 2) + ((x >> 1) & 3);
    return (tile << 5) + pixel;
}
