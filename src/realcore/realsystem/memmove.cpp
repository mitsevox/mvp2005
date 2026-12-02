#include "realcore/realmem.h"

// Move a byte range backward only if a forward copy would overwrite unread input.
extern "C" void MEM_move(void* destination, const void* source, int size) {
    unsigned char* out = (unsigned char*)destination;
    const unsigned char* in = (const unsigned char*)source;
    // port: The overlap test uses the target's flat address ordering.
    if (out <= in || out >= in + size) {
        MEM_copy(destination, source, size);
    } else {
        out += size;
        in += size;
        while (size--) {
            *--out = *--in;
        }
    }
}
