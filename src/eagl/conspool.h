#ifndef EAGL_CONSPOOL_H
#define EAGL_CONSPOOL_H

#include "eagl/sympool.h"

namespace EAGL {

class DynamicLoader;

// Constructor and destructor lookups for loaded objects. Retail libmatd.a DWARF at 0x1500D.
struct ConstructorPool {
    typedef void (*Constructor)(void*, DynamicLoader*, const char*);
    typedef void (*Destructor)(void*);

    SymbolPool conspool;
    SymbolPool despool;

    ~ConstructorPool();
    void RemoveType(const char* type);
    void AddType(const char* type, Constructor constructor, Destructor destructor);
    Constructor FindConstructor(const char* type);
    Destructor FindDestructor(const char* type);
    void FreeMemory();
};

// Separate lookups for loaded objects that allocate at runtime. Retail libmatd.a DWARF at 0x1508E.
struct RuntimeAllocConstructorPool {
    typedef void* (*Constructor)(const char*, DynamicLoader*, int&, bool&, const char*);
    typedef void (*Destructor)(void*, int);

    SymbolPool conspool;
    SymbolPool despool;

    ~RuntimeAllocConstructorPool();
    void RemoveType(const char* type);
    void AddType(const char* type, Constructor constructor, Destructor destructor);
    Constructor FindConstructor(const char* type);
    Destructor FindDestructor(const char* type);
    void FreeMemory();
};

} // namespace EAGL

#endif
