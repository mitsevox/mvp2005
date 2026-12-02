// Both SN maps place the whole destroy routine in this object. The adjacent
// target routines have unresolved edges in the object alignment.
#include "shape.h"

extern void (*SHAPE_memfree)(void*);

// Releases an allocated shape through the active shape allocator.
extern "C" void SHAPE_destroy(SHAPE* shape) {
    shape->type = 0;
    SHAPE_memfree(shape);
}
