// device.cpp: libeaglSNz.a(device.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name is
// theirs. The GameCube device: building it and its parts. In progress: Init (0x803D7D20)
// still runs from the original object.
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/rendermethod.h"

using namespace EAGL;
using namespace EAGLInternal;

// Sets the log verbosity for the GameCube device extension.
VerbosityControl DeviceExtension::sVerbosityControl(3);

// The device; the one made last is the current one.
Device::Device() : EXTENSION_OBJ(this) {
    DevicePrivate::gpCurrentDevice = this;
}

// Drops the device's render targets and releases their registrations with the object loader.
Device::~Device() {
    while (mPrivate.mFirstRenderContext != 0)
        RemoveRenderContext(mPrivate.mFirstRenderContext);

    DevicePrivate::gpCurrentRenderContext = 0;
    DevicePrivate::gpCurrentTextureRenderContext = 0;
    DynamicLoader::gConsPool.RemoveType("EAGL::TAR");
    DynamicLoader::gConsPool.RemoveType("Model");
    DynamicLoader::gRuntimeAllocConsPool.RemoveType("EAGL::TAR");
    DynamicLoader::gRuntimeAllocConsPool.RemoveType("EAGL::GeoPrimState");

    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpProjectionMatrix");
    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpViewMatrix");
    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpModelMatrix");
    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpModelViewMatrix");
    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpViewProjectionMatrix");
    DynamicLoader::RemoveSymbol("EAGL::ViewPort::gpModelViewProjectionMatrix");
    DynamicLoader::gSymbolPool.FreeMemory();
    DynamicLoader::gRuntimeAllocConsPool.FreeMemory();
    DynamicLoader::gConsPool.FreeMemory();

    for (RenderMethod* method = gpFirstRenderMethod; method != 0; method = method->mNext)
        DynamicLoader::RemoveSymbol(method->mName);
}

// No render targets yet.
DevicePrivate::DevicePrivate() {
    mFirstRenderContext = 0;
    mAmInitialized = false;
}

// Nothing to release.
DevicePrivate::~DevicePrivate() {
}

// The platform part of the device; on GameCube it holds only its owner.
DeviceExtension::DeviceExtension(Device* baseObject) : mpBaseObject(baseObject) {
}

// Nothing to release.
DeviceExtension::~DeviceExtension() {
}
