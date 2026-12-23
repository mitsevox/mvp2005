#ifndef RCMP_HWVIDEODISPLAYLIST_H
#define RCMP_HWVIDEODISPLAYLIST_H

#include "bigyuvswizzler.h"
#include "rcmpbase.h"
#include <stddef.h>

namespace EAGL {
class Device;
class RenderContext;
}

namespace RCMP {

// In progress. The movie host draws a new frame or redraws the current one through this interface.
class VD {
public:
    // A display borrows its decoder from the player.
    virtual ~VD() {}
    virtual void SetPosition(float x, float y, float z) = 0;
    virtual void SetScale(float x, float y) = 0;
    virtual void Draw(FRAME* frame) = 0;
    virtual void Redraw() = 0;
    // A display that has nothing to get ready for the next frame leaves this empty.
    virtual void BeforeDecode() {}

protected:
    VD(DECODER* decoder) : mDecoder(decoder) {}
    DECODER* mDecoder;
};

VD* EAGL_VD_create(DECODER* decoder, FRAME* frame, EAGL::Device* device,
                   EAGL::RenderContext* context);

}

// Draws a movie frame through GX with independent luminance and chroma textures.
class GCHW_VD : public RCMP::VD {
public:
    // Keep the display in the same movie heap as its frame and texture state.
    void* operator new(size_t size) {
        return RCMP::rcmp_sys.mAlloc("", size, 0, 0, RCMP::rcmp_sys.mAllocContext);
    }
    // Return a deleted display to the movie host's allocator.
    void operator delete(void* ptr) { RCMP::rcmp_sys.mFree(ptr); }

    GCHW_VD(RCMP::DECODER* decoder, RCMP::FRAME* frame, GXRenderModeObj* renderMode);
    virtual ~GCHW_VD();
    virtual void SetPosition(float x, float y, float z);
    virtual void SetScale(float x, float y);
    virtual void Draw(RCMP::FRAME* frame);
    virtual void Redraw();
    virtual void BeforeDecode();

private:
    void iDraw();

    tBigYUVSwizzler* mSwizzler;
    GXTexObj mLumaTexture;
    GXTexObj mUTexture;
    GXTexObj mVTexture;
    RCMP::FRAME* mFrame;
    float mWidth;
    float mHeight;
    float mZ;
    float mLeft;
    float mTop;
    float mRight;
    float mBottom;
    float mScaleX;
    float mScaleY;
    GXRenderModeObj* mRenderMode;
};

#endif
