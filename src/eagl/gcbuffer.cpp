// libeaglSNz.a(gcbuffer.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The end edge is provisional while the following function remains unplaced.
#include "eagl/gcbuffer.h"

using namespace EAGL;

// Starts a command buffer without an allocation.
GCBuffer::GCBuffer(const char*) {
    mbegin = 0;
    msize = 0;
    mhighwater = 0;
    mcurpos = 0;
}
