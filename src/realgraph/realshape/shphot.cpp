// Both SN maps anchor this entire reader. The preceding object's end
// remains provisional.
#include "shape.h"

// Finds the hotspot coordinates attached to this shape.
extern "C" void* SHAPE_hotspots(SHAPE* shape) {
    while (shape) {
        if (shape->type == 0x7C) {
            return (char*)shape + 8;
        }
        shape = shape->Next();
    }
    return 0;
}
