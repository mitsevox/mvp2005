#ifndef CORELIB_LIBNODELINKS_H
#define CORELIB_LIBNODELINKS_H

class cLibNode;

// Each connection has separate entries in its source and destination lists.
struct cLibNodeLink {
    int mFree;
    int mNext;
    int mPrevious;
    int mReciprocal;
    cLibNode* mNode;
};

#endif
