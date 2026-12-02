#ifndef EAGL_GCBUFFER_H
#define EAGL_GCBUFFER_H

namespace EAGL {

// A command buffer in the retail EAGL runtime.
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
