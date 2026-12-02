#ifndef EAGL_GCBUFFER_H
#define EAGL_GCBUFFER_H

namespace EAGL {

// The linked runtime allocates 0x10 bytes for a command buffer and leaves the overflow
// message argument unused. The archive's 0x14-byte debug type has a separate message field.
class GCBuffer {
public:
    GCBuffer(const char* overflowMessage);

    static void operator delete(void* ptr, unsigned int size);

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
