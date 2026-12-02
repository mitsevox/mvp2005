// Both SN maps anchor this entire reader. The preceding object's end
// remains provisional.
#include "shape.h"

// Finds the hotspot coordinates attached to this shape.
extern "C" void* SHAPE_hotspots(SHAPE* shape) {
    while (shape) {
        if (shape->type == SHP_HOT_SPOTS) {
            return (char*)shape + 8;
        }
        shape = NextShape(shape);
    }
    return 0;
}
