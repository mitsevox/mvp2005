#include "shape.h"

// Find the first palette in the shape's chain of records.
extern "C" const SHAPE* SHAPE_clut(const SHAPE* shape) {
    while (shape) {
        if (SHAPE_isclut(shape->type)) {
            return shape;
        }
        shape = NextShape(shape);
    }
    return 0;
}
