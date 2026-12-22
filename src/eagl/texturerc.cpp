// Drawing to a texture in EAGL's GameCube embedded framebuffer.
#include "eagl/device.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXFrameBuffer.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/gx/GXVert.h>

using namespace EAGL;
using namespace EAGLInternal;

// The GameCube part of a texture target logs at level 4 unless told otherwise.
const int TextureRenderContextExtension::DEFAULT_BASE_VERBOSITY = 4;
VerbosityControl TextureRenderContextExtension::sVerbosityControl(DEFAULT_BASE_VERBOSITY);

// Selects the texture target and applies its draw state to GX.
void TextureRenderContext::BeginFrame() {
    TextureRenderContextPrivate& privateState = mPrivate;
    float screenWidth = 640.0f;
    float screenHeight = 480.0f;
    Device* device = Device::Get();
    RenderContext* screen = device->GetCurrentRenderContext();
    if (screen) {
        screen->GetSize(screenWidth, screenHeight);
    }
    float width, height;
    privateState.mpBaseObject->GetSize(width, height);
    Device::Get()->mPrivate.SetCurrentTextureRenderContext(this);
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    GeoPrimStateExtension::gCullClockwise = mPrivate.mCullClockwise;
    GeoPrimStateExtension::gZWritesEnable = mPrivate.mZWritesEnable;
    GeoPrimStateExtension::SetRenderContextStates();
    bool destinationAlpha = EXTENSION_OBJ.GetDestinationAlphaEnable();
    if (destinationAlpha != RenderContextExtensionBase::gEnableDestinationAlpha) {
        if (destinationAlpha) {
            GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
        } else {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }
    }
    if (destinationAlpha) {
        GXSetDither(mPrivate.mDitherEnable ? GX_TRUE : GX_FALSE);
    }
}

// Copies the drawn rectangle into the texture and restores the screen draw state.
void TextureRenderContext::EndFrame() {
    TextureRenderContextPrivate& privateState = mPrivate;
    Device::Get()->mPrivate.SetCurrentTextureRenderContext(0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);

    unsigned short copyWidth = mPrivate.mTexture->GetShape()->width;
    unsigned short copyHeight = mPrivate.mTexture->GetShape()->height;
    float screenWidth = 640.0f;
    float screenHeight = 480.0f;
    Device* device = Device::Get();
    RenderContext* screen = device->GetCurrentRenderContext();
    if (screen) {
        screen->GetSize(screenWidth, screenHeight);
    }
    float width, height;
    privateState.mpBaseObject->GetSize(width, height);
    float offset = screenWidth + width <= 640.0f ? screenWidth : 0.0f;
    GXSetTexCopySrc((unsigned short)(int)offset, 0, copyWidth, copyHeight);
    GXSetTexCopyDst(copyWidth, copyHeight, (GXTexFmt)mPrivate.mTexture->EXTENSION_OBJ.mTexFormat, GX_FALSE);

    void* frameBuffer;
    GXRenderModeObj* renderMode;
    device = Device::Get();
    device->GetCurrentRenderContext()->EXTENSION_OBJ.GetXFBInformation(frameBuffer, renderMode);
    GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_FALSE, renderMode->vfilter);
    const SHAPE* shape = mPrivate.mTexture->GetShape();
    const unsigned char* payload;
    if (shape->referenced) {
        payload = (const unsigned char*)shape + *(const unsigned int*)(shape + 1);
    } else {
        payload = (const unsigned char*)(shape + 1);
    }
    GXCopyTex((void*)payload, GX_TRUE);
    GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_TRUE, renderMode->vfilter);

    if (EXTENSION_OBJ.GetDestinationAlphaEnable() != RenderContextExtensionBase::gEnableDestinationAlpha) {
        if (RenderContextExtensionBase::gEnableDestinationAlpha) {
            GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
        } else {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
        }
    }
    device = Device::Get();
    device->GetCurrentRenderContext()->mPrivate.SetRenderContextStates();
}

// Uses otherwise-unused space to the right of the screen when the texture fits.
float TextureRenderContextPrivate::GetPhysicalXOffset() const {
    float screenWidth = 640.0f;
    float screenHeight = 480.0f;
    Device* device = Device::Get();
    RenderContext* screen = device->GetCurrentRenderContext();
    if (screen) {
        screen->GetSize(screenWidth, screenHeight);
    }
    float width, height;
    mpBaseObject->GetSize(width, height);
    if (screenWidth + width <= 640.0f) {
        return screenWidth;
    }
    return 0.0f;
}

// Reports the dimensions of the texture attached to this target.
void TextureRenderContext::GetSize(float& width, float& height) const {
    width = mPrivate.mTexture->GetShape()->width;
    height = mPrivate.mTexture->GetShape()->height;
}

// Applies depth writes to the texture target and the active draw state.
bool TextureRenderContext::SetZWritesEnable(bool enable) {
    mPrivate.mZWritesEnable = enable;
    GeoPrimStateExtension::gZWritesEnable = enable;
    GeoPrimStateExtension::SetRenderContextStates();
    return true;
}

// Selects the texture receiving the next copy from the embedded framebuffer.
bool TextureRenderContext::SetupFrameBuffers(TAR* texture, TAR*) {
    mPrivate.mTexture = texture;
    return true;
}

// Starts a texture target using the default framebuffer pixel format.
TextureRenderContextExtension::TextureRenderContextExtension(TextureRenderContext* baseObject)
    : RenderContextExtensionBase(baseObject), mpBaseObject(baseObject), mOverrideDestinationAlpha(false) {
}

// Releases the shared render-context extension.
TextureRenderContextExtension::~TextureRenderContextExtension() {
}

// Whether the target keeps an alpha channel: its own setting if it has one, else the screen's.
bool TextureRenderContextExtension::GetDestinationAlphaEnable() const {
    if (mOverrideDestinationAlpha) {
        return mDestinationAlphaEnable;
    }
    return gEnableDestinationAlpha;
}

// Initializes a texture target's draw state before a texture is attached.
TextureRenderContextPrivate::TextureRenderContextPrivate(TextureRenderContext* baseObject)
    : RenderContextPrivateBase(baseObject), mpBaseObject(baseObject) {
    mUnknown1C = 0;
    mUnknown20 = 0;
    mUnknown24 = 0;
    mUnknown28 = 0;
    mCullClockwise = false;
    mZWritesEnable = true;
    mDitherEnable = true;
}

// Releases the shared render-context state.
TextureRenderContextPrivate::~TextureRenderContextPrivate() {
}
