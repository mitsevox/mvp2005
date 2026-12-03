#ifndef NATIVE_RENDER_API_H
#define NATIVE_RENDER_API_H

namespace EAGL {
class TAR;
}

class cRenderView;
class cStadiumComponentFlags;

extern "C" void SetRenderCollectionComponentFlag(cStadiumComponentFlags* destination, int slot,
                                                  int flag);

// In progress. This target owns the texture passed to the framebuffer copy helper.
class RenderTargetBuffers
{
public:
    void CaptureFramebuffer();

private:
    char mPad00[0x10]; // The viewport, context, and two shape pointers precede the capture texture.
    EAGL::TAR* mpCaptureTexture;
};

// In progress. The device holds a default view and the embedded texture target.
struct RenderDeviceTargets
{
    char mPad00[0x0C]; // The device, render context, and the unresolved word before the default view.
    cRenderView* mpDefaultView;
    RenderTargetBuffers mTextureTarget;
};

// In progress. Only the pointer that reaches the render resources is declared here.
class cRenderManager
{
public:
    void ReleaseTextureTarget();
    cRenderView* GetDefaultView();

private:
    char mPad00[0x38]; // The virtual dispatch prefix and render state before the device targets.
    RenderDeviceTargets* mpTargets;
};

#endif
