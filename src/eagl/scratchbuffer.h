#ifndef EAGL_SCRATCHBUFFER_H
#define EAGL_SCRATCHBUFFER_H

namespace EAGLAnim {

// Shared temporary storage retained by animation players while sampling.
struct ScratchBuffer {
    void FreeBuffer();

    void* mBuffer;
    unsigned int mSize;
    int mReferences;
};

ScratchBuffer& GetScratchBuffer(int index);

} // namespace EAGLAnim

#endif
