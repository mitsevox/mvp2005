#include "eagl/base.h"
#include "realcore/realmem/memalloc.h"

namespace EAGLInternal {

// Gives EAGL zero-initialized storage in the default memory class.
void* DefaultMalloc(unsigned int size, const char* name) {
    return MEM_allocz(name, size, 0);
}

// Returns storage allocated by the default EAGL callback.
void DefaultFree(void* storage, unsigned int) {
    MEM_free(storage);
}

} // namespace EAGLInternal
