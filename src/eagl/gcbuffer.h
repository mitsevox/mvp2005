#ifndef EAGL_GCBUFFER_H
#define EAGL_GCBUFFER_H

#include "eagl/base.h"

namespace EAGL {

// The linked runtime allocates 0x10 bytes for a command buffer and leaves the overflow
// message argument unused. The archive's 0x14-byte debug type has a separate message field.
class GCBuffer {
public:
    GCBuffer(const char* overflowMessage);
    ~GCBuffer() {
        EAGLInternal::EAGLFree(mbegin, msize);
        msize = 0;
    }

    // EAGL's allocator macro; the DWARF's __nw(size) and __dl(ptr, size).
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    // Replaces the storage with an empty buffer of the given size.
    bool SetSize(unsigned int size) {
        if (mbegin) {
            delete[] mbegin;
            msize = 0;
            mcurpos = 0;
            mbegin = 0;
        }
        mbegin = (char*)EAGLInternal::EAGLMalloc(size, "EAGL::GCBuffer::mbegin");
        mcurpos = mbegin;
        if (!mbegin) {
            msize = 0;
            return false;
        }
        msize = size;
        return true;
    }

    // Moves on to the next multiple of an alignment.
    void Align(int alignment) {
        int past = mposasint & (alignment - 1);
        if (past)
            mposasint = mposasint + alignment - past;
    }

    char* mbegin;
    union {
        char* mcurpos;
        int mposasint;
    };
    unsigned int msize;
    int mhighwater;
};

} // namespace EAGL

#endif
