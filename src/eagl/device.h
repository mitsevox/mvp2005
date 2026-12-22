// device.h: EAGL's device, the owner of every render target (libeaglSNz.a(device.o,
// device_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps). The file name is ours. Layouts are EA's,
// from the DWARF in the disc's libmatd.a (InstanceCrowd.o .debug offsets; all 25 objects agree).
// That DWARF leaves out member functions that are not inline, so the methods declared are the ones
// the matched code needs. Left out: the inline members whose bodies it does not record
// (Device's operator new[], delete[] and the debug and placement new overloads).
#ifndef EAGL_DEVICE_H
#define EAGL_DEVICE_H

#include "eagl/base.h"
#include "eagl/rendercontext.h"

namespace EAGL {

class Device;

// The per-object extension slot (0xAF56).
struct DeviceExtension {
    Device* mpBaseObject; // 0x0

    static VerbosityControl sVerbosityControl EAGL_DATA;
    static const int DEFAULT_BASE_VERBOSITY;

    DeviceExtension(Device* baseObject);
    ~DeviceExtension();
    TextureRenderContext* NewTextureRenderContext();
    void DeleteTextureRenderContext(TextureRenderContext* textureRenderContext);

    // Debug builds log the message when an address is outside the console's memory. The game's
    // build checks nothing, but the callers' messages are still in it.
    static void AssertValidMemAddress(void* address, char* message) {}
};

} // namespace EAGL

namespace EAGLInternal {

// The device's state: its render targets and which ones are current (0xB022).
class DevicePrivate {
public:
    void* (*mpNewOverride)(unsigned int size, const char* msg); // 0x0
    void (*mpDeleteOverride)(void* ptr, unsigned int size);     // 0x4
    EAGL::RenderContextBase* mFirstRenderContext;               // 0x8
    bool mAmInitialized;                                        // 0xC

    static EAGL::Device* gpCurrentDevice;
    static EAGL::RenderContext* gpCurrentRenderContext;
    static EAGL::TextureRenderContext* gpCurrentTextureRenderContext;
    static EAGL::RenderContextBase* gpCurrentContext;
    static unsigned int gMaxMemory;

    DevicePrivate();
    ~DevicePrivate();
    void SetCurrentRenderContext(EAGL::RenderContext* renderContext);
    void SetCurrentTextureRenderContext(EAGL::TextureRenderContext* textureRenderContext);
};

} // namespace EAGLInternal

namespace EAGL {

// The graphics device: it starts EAGL up and owns the render targets (0xAB55).
class Device {
public:
    DeviceExtension EXTENSION_OBJ;      // 0x0
    EAGLInternal::DevicePrivate mPrivate; // 0x4

    static VerbosityControl sVerbosityControl;
    static bool gGameLink;
    static const int DEFAULT_BASE_VERBOSITY;

    // EAGL's allocator macro; the DWARF's __nw(size) and __dl(ptr, size).
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    Device();
    ~Device();
    bool Init();
    RenderContext* NewRenderContext();
    TextureRenderContext* NewTextureRenderContext();
    void DeleteRenderContext(RenderContext* renderContext);
    void DeleteTextureRenderContext(TextureRenderContext* textureRenderContext);
    void AddRenderContext(RenderContextBase* renderContext);
    void RemoveRenderContext(RenderContextBase* renderContext);

    RenderContext* GetCurrentRenderContext() const;
    TextureRenderContext* GetCurrentTextureRenderContext();
    RenderContextBase* GetCurrentContext() const;
    static void SetNewOverride(void* (*newOverride)(unsigned int size, const char* msg));
    static void SetDeleteOverride(void (*deleteOverride)(void* ptr, unsigned int size));
    static Device* Get();
};

} // namespace EAGL

#endif
