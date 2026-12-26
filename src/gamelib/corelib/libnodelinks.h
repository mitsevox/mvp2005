#ifndef CORELIB_LIBNODELINKS_H
#define CORELIB_LIBNODELINKS_H

class cLibNode;

// Each connection has separate entries in its source and destination lists.
struct cLibNodeLink {
    enum { kMaxLinks = 1024 };
    // The links of all nodes, free and used.
    static cLibNodeLink sLinks[kMaxLinks];

    int mFree;
    int mNext;
    int mPrevious;
    int mReciprocal;
    cLibNode* mNode;
};

// Connects the two nodes with reciprocal entries in their link lists.
void ConnectLibNodes(cLibNode* source, cLibNode* destination);
// Would undo it, but is empty in this build.
void DisconnectLibNodes(cLibNode* source, cLibNode* destination);

#endif
