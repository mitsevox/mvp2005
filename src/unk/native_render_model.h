#ifndef NATIVE_RENDER_MODEL_H
#define NATIVE_RENDER_MODEL_H

#include "common/animation/animactor.h"

// Shared render clients. In progress: the allocations establish their full extents.
class cSharedRenderClient : public cAnimClient {
public:
    cSharedRenderClient(int capacity);

private:
    char mPad24[0xD8]; // Unrecovered client storage.
};

class cRenderClientPool : public cAnimClient {
public:
    cRenderClientPool(int, int, int, int);

private:
    char mPad24[0x144]; // Unrecovered pool storage.
};

// Holds the shared render client while this owner uses it. In progress: only the slot is known.
class cSharedRenderClientHandle {
public:
    ~cSharedRenderClientHandle();
    void Initialize();
    void Release();

private:
    cSharedRenderClient* mClient;
    char mPad04[0x14]; // Member state initialized by the retail constructor.
};

#endif
