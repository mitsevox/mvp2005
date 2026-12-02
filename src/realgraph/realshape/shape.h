#ifndef REALGRAPH_SHAPE_H
#define REALGRAPH_SHAPE_H

// SHAPE is named in the SN maps. The metadata walkers use its packed record prefix.
struct SHAPE {
    unsigned int type : 8;
    int nextOffset : 24;

    SHAPE* Next() {
        const int offset = nextOffset;
        SHAPE* next = 0;
        if (offset) {
            next = (SHAPE*)((char*)this + offset);
        }
        return next;
    }
};

// Shape directory entry as read by SHAPE_name.
struct ShapeDirectoryEntry {
    int name;
    int offset;
};

// In progress. The directory count and variable-length entries are used here.
struct ShapeDirectory {
    // The preceding header fields are outside the name lookup.
    char mPad00[8];
    int count;
    // This header word precedes the directory.
    char mPad0C[4];
    ShapeDirectoryEntry entries[1];
};

#endif
