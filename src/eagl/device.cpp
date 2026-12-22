// device.cpp: libeaglSNz.a(device.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name is
// theirs. The GameCube device: building it and its parts, and starting EAGL up.
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/model.h"
#include "eagl/rendermethod.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include <dolphin/os/OSFastCast.h>

using namespace EAGL;
using namespace EAGLInternal;

Device* DevicePrivate::gpCurrentDevice = 0;
RenderContext* DevicePrivate::gpCurrentRenderContext = 0;
TextureRenderContext* DevicePrivate::gpCurrentTextureRenderContext = 0;
RenderContextBase* DevicePrivate::gpCurrentContext = 0;
unsigned int DevicePrivate::gMaxMemory = 0;

// The head of the list the linked render methods put themselves in as they are built.
RenderMethod* EAGLInternal::gpRenderMethodList = 0;

const int DeviceExtension::DEFAULT_BASE_VERBOSITY = 3;
// Sets the log verbosity for the GameCube device extension.
VerbosityControl DeviceExtension::sVerbosityControl(DEFAULT_BASE_VERBOSITY);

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

    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpProjectionMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpViewMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelViewMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpViewProjectionMatrix");
    DynamicLoader::UnRegisterVar("EAGL::ViewPort::gpModelViewProjectionMatrix");
    DynamicLoader::gSymbolPool.FreeMemory();
    DynamicLoader::gRuntimeAllocConsPool.FreeMemory();
    DynamicLoader::gConsPool.FreeMemory();

    for (RenderMethod* method = gpRenderMethodList; method != 0; method = method->mNext)
        DynamicLoader::UnRegisterVar(method->mName);
}

// Starts EAGL up: teaches the dynamic loader to build the objects model files hold, and gives it
// EAGL's matrices and every linked render method by name, so loaded models can find them.
bool Device::Init() {
    mPrivate.mAmInitialized = true;
    OSInitFastCast();
    SymbolInit();
    RenderMethod* method = gpRenderMethodList;
    DevicePrivate::gpCurrentDevice = this;

    DynamicLoader::gConsPool.AddType("EAGL::TAR", TARConstructor, TARDestructor);
    DynamicLoader::gConsPool.AddType("Model", ModelConstructor, ModelDestructor);
    DynamicLoader::gRuntimeAllocConsPool.AddType("EAGL::GeoPrimState",
                                                 RuntimeAllocGeoPrimStateConstructor,
                                                 RuntimeAllocGeoPrimStateDestructor);
    DynamicLoader::gRuntimeAllocConsPool.AddType("EAGL::TAR", RuntimeAllocTARConstructor,
                                                 RuntimeAllocTARDestructor);

    while (method != 0) {
        DynamicLoader::RegisterVar(method->mName, method);
        method = method->mNext;
    }

    return true;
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
