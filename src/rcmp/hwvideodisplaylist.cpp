// The aligned UEFA and FIFA 2005 maps corroborate the existing librcmpvdz.a object edges.
#include "hwvideodisplaylist.h"

#include "eagl/rendercontext.h"
#include "eagl/state.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/base/PPCArch.h>
#include <dolphin/os.h>

// Use the destination framebuffer mode when positioning the movie display.
RCMP::VD* RCMP::EAGL_VD_create(DECODER* decoder, FRAME* frame, EAGL::Device*,
                             EAGL::RenderContext* context)
{
    void* buffer;
    GXRenderModeObj* renderMode;
    context->EXTENSION_OBJ.GetXFBInformation(buffer, renderMode);
    return new GCHW_VD(decoder, frame, renderMode);
}

// Put the picture in the middle of the screen at its own size, and make the texture objects.
GCHW_VD::GCHW_VD(RCMP::DECODER* decoder, RCMP::FRAME* frame, GXRenderModeObj* renderMode)
    : RCMP::VD(decoder)
{
    SHAPE* shape = frame->GetShape();
    int width = shape->width;
    int height = shape->height;
    mWidth = width;
    mHeight = height;
    mRenderMode = renderMode;
    if (frame->GetFormat() == RCMP::FRAME::FORMAT_VP6) {
        width += 2 * RCMP::FRAME::BORDER;
        height += 2 * RCMP::FRAME::BORDER;
    }
    int x = (renderMode->fbWidth - width) / 2;
    int y = (renderMode->efbHeight - height) / 2;
    mZ = 0.0f;
    mLeft = x;
    mTop = y;
    mRight = mLeft + width;
    mBottom = mTop + height;
    mScaleX = 1.0f;
    mScaleY = 1.0f;

    GXInitTexObjCI(&mLumaTexture, 0, width, height, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT2);
    GXInitTexObjLOD(&mLumaTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    GXInitTexObjCI(&mVTexture, 0, width / 2, height / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT1);
    GXInitTexObjLOD(&mVTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    GXInitTexObjCI(&mUTexture, 0, width / 2, height / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT0);
    GXInitTexObjLOD(&mUTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    mSwizzler = NEW_tBigYUVSwizzlerTexture(&mLumaTexture, &mVTexture, &mUTexture);
    mFrame = 0;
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

// Release the GX textures and retire the last displayed picture.
GCHW_VD::~GCHW_VD()
{
    DELETE_tBigYUVSwizzler(mSwizzler);
    if (mFrame)
        mDecoder->ReleaseFrame(mFrame);
}

// Draw the current picture as one rectangle.
void GCHW_VD::iDraw()
{
    SHAPE* shape = mFrame->GetShape();
    unsigned char* y = (unsigned char*)INLINESHAPE_data(shape);
    int width = shape->width;
    int height = shape->height;
    unsigned char* u;
    unsigned char* v;
    if (mFrame->GetFormat() == RCMP::FRAME::FORMAT_VP6) {
        // The frame has a border, and of it the texture keeps the left and the right side.
        width += 2 * RCMP::FRAME::BORDER;
        height += 2 * RCMP::FRAME::BORDER;
        u = y + width * height;
        v = u + width / 2 * (height / 2);
        int skip = width * RCMP::FRAME::BORDER;
        y += skip;
        skip = width / 2 * (RCMP::FRAME::BORDER / 2);
        u += skip;
        v += skip;
        height -= 2 * RCMP::FRAME::BORDER;
    } else {
        u = y + width * height;
        v = u + width / 2 * (height / 2);
    }
    unsigned int size = width * height;

    EAGL::GeoPrimState state;
    state.SetPrimitiveType(EAGL::PT_QUADLIST);
    state.SetCullEnable(false);
    state.EXTENSION_OBJ.Use();
    GXSetCurrentMtx(GX_IDENTITY);
    EAGL::GeoPrimStateExtension::SetCurrentVertex(EAGL::Coordinates | EAGL::Colour0 | EAGL::UV0, EAGL::Direct);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    EAGL::GeoPrimStateExtension::SetAttributeFormat(GX_VTXFMT7, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetNumTevStages(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

    DCFlushRangeNoSync(y, size);
    DCFlushRangeNoSync(v, size / 4);
    DCFlushRangeNoSync(u, size / 4);
    GXInitTexObjCI(&mLumaTexture, y, width, height, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT2);
    GXInitTexObjLOD(&mLumaTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    GXInitTexObjCI(&mVTexture, v, width / 2, height / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT1);
    GXInitTexObjLOD(&mVTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    GXInitTexObjCI(&mUTexture, u, width / 2, height / 2, GX_TF_C8, GX_CLAMP, GX_CLAMP, GX_FALSE,
                   GX_TLUT0);
    GXInitTexObjLOD(&mUTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    tBigYUVSwizzler_DrawSetup(mSwizzler, &mLumaTexture, &mVTexture, &mUTexture);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    // Vertex format 0 is the game's, so it is put back below.
    GXAttr attributes[3] = {GX_VA_POS, GX_VA_CLR0, GX_VA_TEX0};
    GXCompCnt counts[3];
    GXCompType types[3];
    unsigned char fractions[3];
    unsigned int i;
    for (i = 0; i < 3; i++) {
        GXGetVtxAttrFmt(GX_VTXFMT0, attributes[i], &counts[i], &types[i], &fractions[i]);
    }
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    PPCSync();

    float left;
    float right;
    float top;
    float bottom;
    if (mFrame->GetFormat() == RCMP::FRAME::FORMAT_VP6) {
        left = (float)RCMP::FRAME::BORDER / width;
        right = (float)(width - RCMP::FRAME::BORDER) / width;
        top = 1.0f;
        bottom = 0.0f;
    } else {
        left = 0.0f;
        right = 1.0f;
        top = 0.0f;
        bottom = 1.0f;
    }
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(mLeft, mTop, mZ);
    GXColor1u32(0xFFFFFFFF);
    GXTexCoord2f32(left, top);
    GXPosition3f32(mRight, mTop, mZ);
    GXColor1u32(0xFFFFFFFF);
    GXTexCoord2f32(right, top);
    GXPosition3f32(mRight, mBottom, mZ);
    GXColor1u32(0xFFFFFFFF);
    GXTexCoord2f32(right, bottom);
    GXPosition3f32(mLeft, mBottom, mZ);
    GXColor1u32(0xFFFFFFFF);
    GXTexCoord2f32(left, bottom);
    GXEnd();

    GXSetNumIndStages(0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTevDirect(GX_TEVSTAGE3);
    GXSetTevDirect(GX_TEVSTAGE4);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    for (i = 0; i < 3; i++) {
        GXSetVtxAttrFmt(GX_VTXFMT0, attributes[i], counts[i], types[i], fractions[i]);
    }
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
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
