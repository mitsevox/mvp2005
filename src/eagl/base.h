// base.h: small types every EAGL class uses. The file name is ours. Layouts are EA's, from the
// DWARF in the disc's libmatd.a (InstanceCrowd.o .debug offsets; all 25 objects agree). Left out:
// the remaining inline members whose bodies that DWARF does not record (VerbosityControl's default
// constructor and Get/Set/ResetClassBaseVerbosity, FloatColour's and Colour's other members, the
// operator new and delete overloads).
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

// A colour as four numbers from 0 to 1 (0x34C8).
struct FloatColour {
    float a; // 0x0
    float r; // 0x4
    float g; // 0x8
    float b; // 0xC

    // (0x3CA7)
    FloatColour() { a = r = g = b = 0.0f; }
    // (0x3CF4)
    FloatColour(float fr, float fg, float fb, float fa) : a(fa), r(fr), g(fg), b(fb) {}
    // (0x3F5A)
    void Set(float fr, float fg, float fb, float fa)
    {
        r = fr;
        g = fg;
        b = fb;
        a = fa;
    }
};

// A packed colour (0x2C93).
struct Colour {
    unsigned int c; // 0x0

    // The DWARF's Colour(unsigned int a) (0x33CF).
    Colour(unsigned int a = 0) : c(a) {}
    // Packs red, green, blue and alpha, from the top byte down (0x40F6).
    Colour(FloatColour c);

    // EAGL's allocator macro; the DWARF's __vn(size) and __vd(ptr, size).
    static void* operator new[](unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
};

inline Colour::Colour(FloatColour c)
{
    this->c = ((unsigned int)(c.r * 255.0f) << 24) | ((unsigned int)(c.g * 255.0f) << 16)
              | ((unsigned int)(c.b * 255.0f) << 8) | (unsigned int)(c.a * 255.0f);
}

} // namespace EAGL

#endif
