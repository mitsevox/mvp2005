#include "shape.h"

// Finds the comment text attached to this shape.
extern "C" char* SHAPE_comment(SHAPE* shape) {
    while (shape) {
        if (shape->type == SHP_COMMENT) {
            return (char*)shape + 8;
        }
        shape = NextShape(shape);
    }
    return 0;
}
