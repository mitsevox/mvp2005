#ifndef EAGL_GCBUFFER_H
#define EAGL_GCBUFFER_H

namespace EAGL {

// The linked runtime allocates 0x10 bytes for a command buffer. The disc's 0x14-byte
// debug type has an additional overflow-message field beyond this runtime allocation.
class GCBuffer {
public:
    GCBuffer(const char* overflowMessage);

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
