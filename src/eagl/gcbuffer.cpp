#include "eagl/gcbuffer.h"

using namespace EAGL;

// Starts a command buffer without an allocation.
GCBuffer::GCBuffer(const char*) {
    mbegin = 0;
    msize = 0;
    mhighwater = 0;
    mcurpos = 0;
}
