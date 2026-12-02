#include "shape.h"

// Finds the shape's extended name, if the file supplies one.
extern "C" char* SHAPE_longname(SHAPE* shape) {
    while (shape) {
        if (shape->type == SHP_NAME) {
            return (char*)shape + 4;
        }
        shape = NextShape(shape);
    }
    return 0;
}
