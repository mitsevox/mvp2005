// Returns the bytes needed for 32-bit pixels in 4x4 tiles.
int SHAPE_swizzlesize32(int width, int height) {
    return (((width + 3) >> 2) * ((height + 3) >> 2)) << 6;
}

// Returns the bytes needed for 16-bit pixels in 4x4 tiles.
int SHAPE_swizzlesize16(int width, int height) {
    return (((width + 3) >> 2) * ((height + 3) >> 2)) << 5;
}

// Returns the bytes needed for 8-bit pixels in 8x4 tiles.
int SHAPE_swizzlesize8(int width, int height) {
    return (((width + 7) >> 3) * ((height + 3) >> 2)) << 5;
}

// Returns the bytes needed for 4-bit pixels in 8x8 tiles.
int SHAPE_swizzlesize4(int width, int height) {
    return (((width + 7) >> 3) * ((height + 7) >> 3)) << 5;
}
