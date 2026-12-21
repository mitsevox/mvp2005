// device_cmn.cpp: libeaglSNz.a(device_cmn.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file
// name is theirs. The device's list of render targets, shared by every platform: making and
// deleting screens and texture targets, and which target is current.
#include "eagl/device.h"
#include "eagl/printmessage.h"

using namespace EAGL;
using namespace EAGLInternal;

// Sets the log verbosity for the shared graphics device.
const int Device::DEFAULT_BASE_VERBOSITY = 3;
VerbosityControl Device::sVerbosityControl(DEFAULT_BASE_VERBOSITY);

// Makes a new screen render target, adds it to the device's list and makes it current.
RenderContext* Device::NewRenderContext() {
    RenderContext* renderContext = new RenderContext(this);
    AddRenderContext(renderContext);
    mPrivate.SetCurrentRenderContext(renderContext);
    return renderContext;
}

// Makes a new render-to-texture target and adds it to the device's list.
TextureRenderContext* Device::NewTextureRenderContext() {
    TextureRenderContext* textureRenderContext = new TextureRenderContext(this);
    AddRenderContext(textureRenderContext);
    return textureRenderContext;
}

// Deletes a screen render target. If it was the current screen, the first other screen in the
// device's list becomes current (none if there is none).
void Device::DeleteRenderContext(RenderContext* renderContext) {
    RemoveRenderContext(renderContext);
    if (DevicePrivate::gpCurrentRenderContext == renderContext) {
        RenderContextBase* next = mPrivate.mFirstRenderContext;
        while (next != 0 && next->mObjectType != RCT_RENDERCONTEXT)
            next = next->mPrivate.mNextRC;
        DevicePrivate::gpCurrentRenderContext = (RenderContext*)next;
    }
}

// Deletes a render-to-texture target; if it was the current one, none is.
void Device::DeleteTextureRenderContext(TextureRenderContext* textureRenderContext) {
    RemoveRenderContext(textureRenderContext);
    if (DevicePrivate::gpCurrentTextureRenderContext == textureRenderContext)
        DevicePrivate::gpCurrentTextureRenderContext = 0;
}

// Puts a render target at the head of the device's list.
void Device::AddRenderContext(RenderContextBase* renderContext) {
    renderContext->mPrivate.mNextRC = mPrivate.mFirstRenderContext;
    mPrivate.mFirstRenderContext = renderContext;
}

// Takes a render target out of the device's list and deletes it. If it was the target being
// drawn into, none is.
void Device::RemoveRenderContext(RenderContextBase* renderContext) {
    RenderContextBase* previous = mPrivate.mFirstRenderContext;
    if (renderContext == previous) {
        mPrivate.mFirstRenderContext = renderContext->mPrivate.mNextRC;
        delete renderContext;
    } else {
        while (previous != 0 && previous->mPrivate.mNextRC != renderContext)
            previous = previous->mPrivate.mNextRC;
        RenderContextBase* found = previous->mPrivate.mNextRC;
        previous->mPrivate.mNextRC = found->mPrivate.mNextRC;
        delete found;
    }
    if (DevicePrivate::gpCurrentContext == renderContext)
        DevicePrivate::gpCurrentContext = 0;
}

// The current screen.
RenderContext* Device::GetCurrentRenderContext() {
    return DevicePrivate::gpCurrentRenderContext;
}

// The current render-to-texture target, or none.
TextureRenderContext* Device::GetCurrentTextureRenderContext() {
    return DevicePrivate::gpCurrentTextureRenderContext;
}

// The target being drawn into: the current texture target if there is one, else the screen.
RenderContextBase* Device::GetCurrentContext() {
    return DevicePrivate::gpCurrentContext;
}

// Makes a screen current, and the target that drawing goes into.
void DevicePrivate::SetCurrentRenderContext(RenderContext* renderContext) {
    gpCurrentRenderContext = renderContext;
    gpCurrentContext = renderContext;
}

// Makes a texture target current, so drawing goes into it; none sends drawing back to the screen.
void DevicePrivate::SetCurrentTextureRenderContext(TextureRenderContext* textureRenderContext) {
    gpCurrentTextureRenderContext = textureRenderContext;
    if (textureRenderContext == 0)
        gpCurrentContext = gpCurrentRenderContext;
    else
        gpCurrentContext = textureRenderContext;
}

// Lets the game supply the function EAGL allocates its memory with.
void Device::SetMallocFunction(void* (*mallocFunction)(unsigned int size, const char* msg)) {
    EAGLMalloc = mallocFunction;
}

// Lets the game supply the function EAGL frees its memory with.
void Device::SetFreeFunction(void (*freeFunction)(void* ptr, unsigned int size)) {
    EAGLFree = freeFunction;
}

// The device made last.
Device* Device::GetCurrentDevice() {
    return DevicePrivate::gpCurrentDevice;
}

// The calls games made on the device's extension before EAGL 4.09. Each one says it is on its way
// out and does what the device's own function does.
TextureRenderContext* DeviceExtension::NewTextureRenderContext() {
    EAGL_DEPRECATED("DeviceExtension::NewTextureRenderContext", "4.09.00",
                    "Device::NewTextureRenderContext");
    return mpBaseObject->NewTextureRenderContext();
}

void DeviceExtension::DeleteTextureRenderContext(TextureRenderContext* textureRenderContext) {
    EAGL_DEPRECATED("DeviceExtension::DeleteTextureRenderContext", "4.09.00",
                    "Device::DeleteTextureRenderContext");
    mpBaseObject->DeleteTextureRenderContext(textureRenderContext);
}
