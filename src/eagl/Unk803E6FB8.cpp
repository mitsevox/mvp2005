#include "eagl/base.h"
#include "realcore/realmem/memalloc.h"

namespace EAGLInternal {

void* DefaultMalloc(unsigned int size, const char* name);
void DefaultFree(void* storage, unsigned int size);

void* (*EAGLMalloc)(unsigned int size, const char* msg) = DefaultMalloc;
void (*EAGLFree)(void* ptr, unsigned int size) = DefaultFree;

// Allocates named storage from the default memory class.
void* DefaultMalloc(unsigned int size, const char* name) {
    return MEM_allocz(name, size, 0);
}

// Returns storage allocated by the default EAGL callback.
void DefaultFree(void* storage, unsigned int) {
    MEM_free(storage);
}

} // namespace EAGLInternal
