// rendercontext.cpp: libeaglSNz.a(rendercontext.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The screen render target and its controls for copies, fog, and command buffers.
#include "eagl/rendercontext.h"

#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXManage.h>
#include <dolphin/os/OSCache.h>

#include "eagl/viewport.h"

using namespace EAGL;
using namespace EAGLInternal;

// Shares an extension and private state between screen and texture targets.
RenderContextBase::RenderContextBase(DerivedContextType objectType,
                                     RenderContextExtensionBase& extension,
                                     RenderContextPrivateBase& privateState)
    : EXTENSION_OBJ(extension), mObjectType(objectType), mPrivate(privateState) {}

// Deletes the views still attached to the render target.
RenderContextBase::~RenderContextBase() {
    while (mPrivate.mFirstViewPort != 0)
        DeleteViewPort(mPrivate.mFirstViewPort);
}

// Changes the dimensions reported to the views on this screen.
void RenderContext::SetSize(float width, float height) {
    mPrivate.mScreenWidth = width;
    mPrivate.mScreenHeight = height;
}

// The screen's dimensions in pixels.
void RenderContext::GetSize(float& width, float& height) const {
    width = mPrivate.mScreenWidth;
    height = mPrivate.mScreenHeight;
}

// The screen's colour depth in bits.
int RenderContext::GetColourDepth() const {
    return mPrivate.mColourDepth;
}

// Waits for pending GX draws and advances the frame number used to retire data.
void RenderContextExtension::WaitForDrawsToComplete() {
    GXDrawDone();
    RenderContext::gCurrentFrameNumber += 5;
}

// The active buffer of the pair that alternates each frame.
GCBuffer* RenderContextExtension::GetCurrentVolatileBuffer() {
    return gVolatileBuffers[gCurrentVolatileBuffer];
}

// Invalidates stale CPU cache lines before routing GX writes into the buffer.
void RenderContextExtension::StartDataStuffing(void* buffer, unsigned int size) {
    DCInvalidateRange(buffer, size);
    if (gDataStuffing)
        EndDataStuffing();
    gDataStuffing = true;
    GXRedirectWriteGatherPipe(buffer);
}

// Restores GX writes to the FIFO.
void RenderContextExtension::EndDataStuffing() {
    GXRestoreWriteGatherPipe();
    gDataStuffing = false;
}

// Starts a render target's list of views empty.
RenderContextPrivateBase::RenderContextPrivateBase(RenderContextBase* baseObject)
    : mNextRC(0), mpBaseObject(baseObject), mpCurrentViewPort(0), mFirstViewPort(0) {}

// Disposes of the base private state.
RenderContextPrivateBase::~RenderContextPrivateBase() {}

// Starts a target without fog, with range adjustment ready if it is enabled.
RenderContextExtensionBase::RenderContextExtensionBase(RenderContextBase* baseObject)
    : mFogEnable(false), mFogStartZ(0.0f), mFogEndZ(0.0f), mFogType(FTM_NONE),
      mFogColour(0), mFogRangeAdjust(true), mpBaseObject(baseObject) {}

// Disposes of the target's extension state.
RenderContextExtensionBase::~RenderContextExtensionBase() {}

// Turns fog on or off for the active view.
void RenderContextExtensionBase::SetFogEnable(bool enable) {
    mFogEnable = enable;
    EnactFogSettings();
}

// Chooses the fog curve for the active view.
void RenderContextExtensionBase::SetFogTableMode(FogTableMode mode) {
    mFogType = mode;
    EnactFogSettings();
}

// Moves the start of the fog toward or away from the camera.
void RenderContextExtensionBase::SetFogStartZ(float startZ) {
    mFogStartZ = startZ;
    EnactFogSettings();
}

// Sets the far distance used by the fog curve.
void RenderContextExtensionBase::SetFogEndZ(float endZ) {
    mFogEndZ = endZ;
    EnactFogSettings();
}

// Sets the active view's fog colour.
void RenderContextExtensionBase::SetFogColour(const Colour& colour) {
    mFogColour = colour;
    EnactFogSettings();
}

// Sets whether the active view corrects fog for position across the screen.
void RenderContextExtensionBase::SetFogRangeAdjust(bool enable) {
    mFogRangeAdjust = enable;
    EnactFogSettings();
}

// Applies fog with the current view's projection once the target has an active view.
void RenderContextExtensionBase::EnactFogSettings() const {
    ViewPort* viewPort = mpBaseObject->GetCurrentViewPort();
    if (viewPort != 0)
        viewPort->mPrivate.EnactFogSettings();
}

// The global bias used to override a texture's mipmap level selection.
bool RenderContextExtensionBase::GetOverrideMipmapLODBias(float& bias) {
    bias = gOverrideMipmapLODBias;
    return true;
}

// The global texture filter override.
bool RenderContextExtensionBase::GetOverrideFilterMode(FilterModeOverride& mode) {
    mode = gOverrideFilterMode;
    return true;
}

// The global alpha-write override.
bool RenderContextExtensionBase::GetOverrideAlphaWrites(AlphaWritesOverride& mode) {
    mode = gOverrideAlphaWrites;
    return true;
}

// The global mipmap filter override.
bool RenderContextExtensionBase::GetOverrideMipMapMode(MipMapModeOverride& mode) {
    mode = gOverrideMipMapMode;
    return true;
}

// The global upper limit on texture anisotropy.
void RenderContextExtensionBase::GetOverrideMaxAniso(AnisotropyOverride& maxAniso) {
    maxAniso = gOverrideMaxAniso;
}

// Controls whether the display copy clears the embedded frame buffer.
void EAGL::EnableScreenClear(bool enable) {
    RenderContextExtension::gDoScreenClear = enable ? GX_TRUE : GX_FALSE;
}

// Whether presenting this screen also clears the embedded frame buffer.
bool EAGL::IsScreenClearEnabled() {
    return RenderContextExtension::gDoScreenClear == GX_TRUE;
}

// Describes the embedded frame buffer rectangle and the destination texture for a GX copy.
void RenderContextExtension::SetEFBCopy(int left, int top, int width, int height, int textureWidth,
                                        int textureHeight, GXTexFmt format, unsigned char mipmap) {
    GXSetTexCopySrc(left, top, width, height);
    GXSetTexCopyDst(textureWidth, textureHeight, format, mipmap);
}
