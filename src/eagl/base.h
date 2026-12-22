// base.h: small types every EAGL class uses. The file name is ours. Layouts are EA's, from the
// DWARF in the disc's libmatd.a (InstanceCrowd.o .debug offsets; all 25 objects agree). Left out:
// the remaining inline members whose bodies that DWARF does not record (VerbosityControl's default
// constructor and Get/Set/ResetClassBaseVerbosity, Colour's other constructors, assignment and
// conversion, the operator new and delete overloads).
#ifndef EAGL_BASE_H
#define EAGL_BASE_H

// Keeps a static member in .data. EAGL's GameCube classes do this with statics that would
// otherwise start out in .bss.
#define EAGL_DATA __attribute__((section(".data")))

namespace EAGLInternal {

// The allocator EAGL's classes get their memory through, set by the game (the DWARF's
// EAGLMalloc and EAGLFree; both start out as EAGL's default malloc and free).
extern void* (*EAGLMalloc)(unsigned int size, const char* msg);
extern void (*EAGLFree)(void* ptr, unsigned int size);

} // namespace EAGLInternal

namespace EAGL {

// Per-class log verbosity (0x5644).
class VerbosityControl {
public:
    int mBaseVerbosity;        // 0x0
    int mDefaultBaseVerbosity; // 0x4
    int mInitialized;          // 0x8

    static const int sUninitializedVerbosity;

    // Starts the class log at its default verbosity.
    VerbosityControl(int defaultBaseVerbosity)
        : mBaseVerbosity(defaultBaseVerbosity), mDefaultBaseVerbosity(defaultBaseVerbosity), mInitialized(1) {
    }
};

// A packed colour (0x2C93).
struct Colour {
    unsigned int c; // 0x0

    // The DWARF's Colour(unsigned int a) (0x33CF).
    Colour(unsigned int a = 0) : c(a) {}

    // EAGL's allocator macro; the DWARF's __vn(size) and __vd(ptr, size).
    static void* operator new[](unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
};

} // namespace EAGL

#endif
