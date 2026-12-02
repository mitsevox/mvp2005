#include "shape.h"

// Finds the shape's extended name, if the file supplies one.
extern "C" char* SHAPE_longname(SHAPE* shape) {
    while (shape) {
        if (shape->type == 0x70) {
            return (char*)shape + 4;
        }
        shape = shape->Next();
    }
    return 0;
}
