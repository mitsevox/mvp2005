#ifndef REALGRAPH_SHAPE_H
#define REALGRAPH_SHAPE_H

// Shape header used by the texture archive. In progress. The offsets come from
// SHAPE_clut and TAR width and height checks in tar.cpp.
struct SHAPE {
    unsigned int type : 8;
    int nextOffset : 24;
    short mWidth;
    short mHeight;
};

#endif
