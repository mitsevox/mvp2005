#ifndef EAGL_SCRATCHBUFFER_H
#define EAGL_SCRATCHBUFFER_H

#pragma interface

namespace EAGLAnim {

// Room for a pose that several players share while they mix.
struct ScratchBuffer {
    enum { NUM_BUFFERS = 3 };

    ScratchBuffer() : mBuffer(0), mSize(0), mReferences(0) {}
    void FreeBuffer();

    static ScratchBuffer& GetScratchBuffer(int index);
    static void FreeScratchBuffers();

    void* mBuffer;
    unsigned int mSize;
    int mReferences; // The players that use it.

private:
    static ScratchBuffer sBuffers[NUM_BUFFERS];
};

} // namespace EAGLAnim

#endif
