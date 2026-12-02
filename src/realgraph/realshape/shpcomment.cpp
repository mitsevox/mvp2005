#include "shape.h"

// Finds the comment text attached to this shape.
extern "C" char* SHAPE_comment(SHAPE* shape) {
    while (shape) {
        if (shape->type == 0x6F) {
            return (char*)shape + 8;
        }
        shape = shape->Next();
    }
    return 0;
}
