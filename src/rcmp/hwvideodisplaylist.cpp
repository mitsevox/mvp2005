// The aligned UEFA and FIFA 2005 maps corroborate the existing librcmpvdz.a object edges.
#include "hwvideodisplaylist.h"

#include "eagl/rendercontext.h"

// Use the destination framebuffer mode when positioning the movie display.
RCMP::VD* RCMP::EAGL_VD_create(DECODER* decoder, FRAME* frame, EAGL::Device*,
                             EAGL::RenderContext* context)
{
    void* buffer;
    GXRenderModeObj* renderMode;
    context->EXTENSION_OBJ.GetXFBInformation(buffer, renderMode);
    return new GCHW_VD(decoder, frame, renderMode);
}

// A display borrows its decoder from the playback session.
inline RCMP::VD::~VD()
{
}

// Release the GX textures and retire the last displayed picture.
GCHW_VD::~GCHW_VD()
{
    DELETE_tBigYUVSwizzler(mSwizzler);
    if (mFrame)
        mDecoder->ReleaseFrame(mFrame);
}

// Move the picture's origin and reposition its opposite corner at the current scale.
void GCHW_VD::SetPosition(float x, float y, float z)
{
    mLeft = x;
    mTop = y;
    mZ = z;
    mRight = mWidth * mScaleX + x;
    mBottom = mHeight * mScaleY + y;
}

// Resize the picture around its upper-left corner.
void GCHW_VD::SetScale(float x, float y)
{
    mScaleX = x;
    mScaleY = y;
    mRight = mWidth * x + mLeft;
    mBottom = mHeight * y + mTop;
}

// Return the old picture to its decoder before presenting the replacement.
void GCHW_VD::Draw(RCMP::FRAME* frame)
{
    if (mFrame)
        mDecoder->ReleaseFrame(mFrame);
    mFrame = frame;
    iDraw();
}

// Reuse the last decoded picture when the movie clock has not advanced.
void GCHW_VD::Redraw()
{
    iDraw();
}

// The next decode requires no GX preparation.
void GCHW_VD::BeforeDecode()
{
}

// Movie displays whose next frame needs no preparation can leave this slot empty.
void RCMP::VD::BeforeDecode()
{
}
