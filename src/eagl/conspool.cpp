// libeaglSNz.a(conspool.o) in the FIFA 2005 and UEFA CL 04-05 maps.
#include "eagl/conspool.h"

using namespace EAGL;

// Releases the ordinary object callbacks in registration order before member teardown.
ConstructorPool::~ConstructorPool() {
    conspool.~SymbolPool();
    despool.~SymbolPool();
}

// Unregisters both callbacks for a loaded object type.
void ConstructorPool::RemoveType(const char* type) {
    conspool.RemoveSymbol(type);
    despool.RemoveSymbol(type);
}

// Registers the callbacks used when a loaded object is created and destroyed.
void ConstructorPool::AddType(const char* type, Constructor constructor, Destructor destructor) {
    conspool.AddSymbol(type, (void*)constructor);
    despool.AddSymbol(type, (void*)destructor);
}

// Returns the constructor for a registered type, or zero if the type is absent.
ConstructorPool::Constructor ConstructorPool::FindConstructor(const char* type) {
    bool found;
    Constructor constructor = (Constructor)conspool.Search(type, found);
    if (!found)
        constructor = 0;
    return constructor;
}

// Returns the destructor for a registered type, or zero if the type is absent.
ConstructorPool::Destructor ConstructorPool::FindDestructor(const char* type) {
    bool found;
    Destructor destructor = (Destructor)despool.Search(type, found);
    if (!found)
        destructor = 0;
    return destructor;
}

// Releases the runtime allocation callbacks in registration order before member teardown.
RuntimeAllocConstructorPool::~RuntimeAllocConstructorPool() {
    conspool.~SymbolPool();
    despool.~SymbolPool();
}

// Unregisters both callbacks for a runtime-allocated type.
void RuntimeAllocConstructorPool::RemoveType(const char* type) {
    conspool.RemoveSymbol(type);
    despool.RemoveSymbol(type);
}

// Registers callbacks for the objects whose storage the loader obtains at runtime.
void RuntimeAllocConstructorPool::AddType(const char* type, Constructor constructor,
                                         Destructor destructor) {
    conspool.AddSymbol(type, (void*)constructor);
    despool.AddSymbol(type, (void*)destructor);
}

// Returns the runtime allocator for this type, or zero if the type is absent.
RuntimeAllocConstructorPool::Constructor RuntimeAllocConstructorPool::FindConstructor(
    const char* type) {
    bool found;
    Constructor constructor = (Constructor)conspool.Search(type, found);
    if (!found)
        constructor = 0;
    return constructor;
}

// Returns the runtime destructor for this type, or zero if the type is absent.
RuntimeAllocConstructorPool::Destructor RuntimeAllocConstructorPool::FindDestructor(
    const char* type) {
    bool found;
    Destructor destructor = (Destructor)despool.Search(type, found);
    if (!found)
        destructor = 0;
    return destructor;
}

// Releases the memory used by both runtime callback tables.
void RuntimeAllocConstructorPool::FreeMemory() {
    conspool.FreeMemory();
    despool.FreeMemory();
}

// Releases the memory used by both ordinary callback tables.
void ConstructorPool::FreeMemory() {
    conspool.FreeMemory();
    despool.FreeMemory();
}
