// The SN maps anchor the end of shpclone.cpp. The provisional start is the size
// routine reached by the clone wrapper, after the separate directory lookup pair.
#include "shape.h"

#include "libc/stdio.h"

extern "C" void MEM_move(void* destination, const void* source, int size);

// Keep the copied record alignment relative to the first record.
extern "C" int SHAPE_clonesize(SHAPE* shape) {
    int size = 0;
    int align32 = (((int)shape + 31) & ~31) - (int)shape;
    int align16 = (((int)shape + 15) & ~15) - (int)shape;
    if (shape) {
        int clutBase = align32 - 16;
        do {
            int recordSize = SHAPE_size(shape);
            if (size) {
                if (SHAPE_isclut(shape->type)) {
                    size = ((size - align32 + 47) & ~31) + clutBase;
                } else {
                    size = ((size - align16 + 15) & ~15) + align16;
                }
            }
            size += recordSize;
            shape = NextShape(shape);
        } while (shape);
    }
    return size;
}

// Rebuild the copied chain's links and refresh the name of an embedded material.
extern "C" void SHAPE_cloneat(SHAPE* dest, SHAPE* shape) {
    int align32 = (((int)shape + 31) & ~31) - (int)shape;
    int align16 = (((int)shape + 15) & ~15) - (int)shape;
    int size = 0;
    SHAPE* next = 0;
    if (shape) {
        int clutBase = align32 - 16;
        do {
            int recordSize = SHAPE_size(shape);
            if (size) {
                if (SHAPE_isclut(shape->type)) {
                    size = ((size - align32 + 47) & ~31) + clutBase;
                } else {
                    size = ((size - align16 + 15) & ~15) + align16;
                }
            }
            SHAPE* last = next;
            next = (SHAPE*)((char*)dest + size);
            if (last) {
                last->next = (char*)next - (char*)last;
            }
            next->next = 0;
            if (recordSize) {
                MEM_move(next, shape, recordSize);
                if (next->type == SHP_METAL && recordSize > 20) {
                    sprintf((char*)(next + 1), "EAGL%d", next->width);
                }
            }
            size += recordSize;
            shape = NextShape(shape);
        } while (shape);
    }
}

// Allocate a new copy of the complete shape and its attached records.
extern "C" SHAPE* SHAPE_clone(SHAPE* shape) {
    int size = SHAPE_clonesize(shape);
    SHAPE* dest = (SHAPE*)SHAPE_memallocalign(SHAPE_longname(shape), size, 0, 16, 0x400);
    SHAPE_cloneat(dest, shape);
    return dest;
}
