// The SN maps anchor the depth lookup. The aligned destroy routine starts at the
// next entry and supplies the provisional end of this unit.
#include "shape.h"

// Stored color bits per pixel for each on-disc shape format.
unsigned char SHAPE_depthtable[128] = {
     0,  4,  8, 15, 24, 32, 16,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     4,  8,  8, 16, 16, 15, 32,  0,  4,  8, 16,  0, 12,  0,  4,  0,
    15, 32, 24,  0, 24,  0,  0,  0,  0, 16, 32,  0, 32, 15, 32,  0,
    16, 16, 15, 32,  0,  0,  0,  0, 32, 15,  0,  0,  0,  0,  0,  0,
     4,  8, 15, 24,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,  4,  8, 15, 16, 16, 24, 32,  0,
     4,  8,  8,  0,  8, 16, 24, 16, 16,  0, 32,  0, 12, 16,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0, 16,  4,  4,  8,  0, 32, 15, 24
};

// The high type bit marks compression and does not change the color depth.
extern "C" int SHAPE_depth(const void* shape) {
    return SHAPE_depthtable[*(const unsigned char*)shape & 0x7f];
}
