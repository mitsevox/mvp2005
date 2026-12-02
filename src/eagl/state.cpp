// state.cpp: libeaglSNz.a(state.o) in the FIFA 2005 and UEFA CL 04-05 maps. The extension is ours.
// Primitive draw settings and the cached GX vertex descriptor.
#include "eagl/state.h"
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXGet.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXVert.h>

using namespace EAGL;

// Establishes the default diagnostic level for primitive state.
VerbosityControl GeoPrimStateExtension::sVerbosityControl(4);

// Applies a vertex layout to GX when it differs from the cached layout.
void GeoPrimStateExtension::SetCurrentVertex(unsigned int format, unsigned int dataType) {
    if (format != gVertexFormat || dataType != gVertexDataType) {
        if (dataType != (unsigned int)Custom) {
            GXClearVtxDesc();
            if (format & MatrixIndices)
                GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
            if (format & Tex0MatIdx)
                GXSetVtxDesc(GX_VA_TEX0MTXIDX, GX_DIRECT);
            if (format & Tex1MatIdx)
                GXSetVtxDesc(GX_VA_TEX1MTXIDX, GX_DIRECT);
            if (format & Tex2MatIdx)
                GXSetVtxDesc(GX_VA_TEX2MTXIDX, GX_DIRECT);
            if (format & Tex3MatIdx)
                GXSetVtxDesc(GX_VA_TEX3MTXIDX, GX_DIRECT);
            if (format & Tex4MatIdx)
                GXSetVtxDesc(GX_VA_TEX4MTXIDX, GX_DIRECT);
            if (format & Tex5MatIdx)
                GXSetVtxDesc(GX_VA_TEX5MTXIDX, GX_DIRECT);
            if (format & Tex6MatIdx)
                GXSetVtxDesc(GX_VA_TEX6MTXIDX, GX_DIRECT);
            if (format & Tex7MatIdx)
                GXSetVtxDesc(GX_VA_TEX7MTXIDX, GX_DIRECT);
            if (format & Coordinates)
                GXSetVtxDesc(GX_VA_POS, (GXAttrType)dataType);
            if (format & Normals)
                GXSetVtxDesc(GX_VA_NRM, (GXAttrType)dataType);
            if (format & NormBinormTan)
                GXSetVtxDesc(GX_VA_NBT, (GXAttrType)dataType);
            if (format & Colour0)
                GXSetVtxDesc(GX_VA_CLR0, (GXAttrType)dataType);
            if (format & Colour1)
                GXSetVtxDesc(GX_VA_CLR1, (GXAttrType)dataType);
            if (format & UV0)
                GXSetVtxDesc(GX_VA_TEX0, (GXAttrType)dataType);
            if (format & UV1)
                GXSetVtxDesc(GX_VA_TEX1, (GXAttrType)dataType);
            if (format & UV2)
                GXSetVtxDesc(GX_VA_TEX2, (GXAttrType)dataType);
            if (format & UV3)
                GXSetVtxDesc(GX_VA_TEX3, (GXAttrType)dataType);
            if (format & UV4)
                GXSetVtxDesc(GX_VA_TEX4, (GXAttrType)dataType);
            if (format & UV5)
                GXSetVtxDesc(GX_VA_TEX5, (GXAttrType)dataType);
            if (format & UV6)
                GXSetVtxDesc(GX_VA_TEX6, (GXAttrType)dataType);
            if (format & UV7)
                GXSetVtxDesc(GX_VA_TEX7, (GXAttrType)dataType);
        }
        gVertexFormat = format;
        gVertexDataType = dataType;
    }
}

// Reapplies culling and the depth and colour write masks when the render target changes.
void GeoPrimStateExtension::SetRenderContextStates() {
    const State& state = gCurrentState;
    bool cullClockwise = gCullClockwise;
    bool zWritesEnable = gZWritesEnable;
    if (state.mCullDirection != GCCullDirNA)
        cullClockwise = state.mCullDirection == GCCullFront;
    if (state.mZWritesEnable != GCZWritesNA)
        zWritesEnable = state.mZWritesEnable == GCZWritesEnable;

    if (state.mCullEnable)
        GXSetCullMode(cullClockwise ? GX_CULL_FRONT : GX_CULL_BACK);
    else
        GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, (GXCompare)gCurrentState.mDepthTestMethod,
               zWritesEnable ? GX_TRUE : GX_FALSE);
    GXSetColorUpdate(gColourWritesEnable ? GX_TRUE : GX_FALSE);
}

// Gives GX a reference triangle for coplanar depth comparisons.
void GeoPrimStateExtension::EnableCoPlanarZMode(const COORD3* triangle) {
    GXVtxDescList descriptors[GX_VA_MAX_ATTR + 1];
    GXCullMode cullMode;
    unsigned int format = gVertexFormat;
    unsigned int dataType = gVertexDataType;
    GXGetVtxDescv(descriptors);
    SetCurrentVertex(Coordinates, Direct);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    if (gCoPlanarZModeEnabled)
        DisableCoPlanarZMode();
    GXGetCullMode(&cullMode);
    GXSetCullMode(GX_CULL_ALL);
    GXBegin(GX_TRIANGLES, GX_VTXFMT5, 3);
    GXPosition3f32(triangle[0].x, triangle[0].y, triangle[0].z);
    GXPosition3f32(triangle[1].x, triangle[1].y, triangle[1].z);
    GXPosition3f32(triangle[2].x, triangle[2].y, triangle[2].z);
    GXEnd();
    GXSetCullMode(cullMode);
    GXSetVtxDescv(descriptors);
    SetCurrentVertex(format, dataType);
    GXSetCoPlanar(GX_TRUE);
    gCoPlanarZModeEnabled = true;
}

// Loader callback for releasing a heap-allocated primitive state.
void EAGLInternal::RuntimeAllocGeoPrimStateDestructor(void* object, int) {
    delete (GeoPrimState*)object;
}

// Starts a primitive with the platform's default draw settings.
GeoPrimState::GeoPrimState() {}

// Releases the platform state before returning its allocation to EAGL.
GeoPrimState::~GeoPrimState() {}

// Unsupported primitive modes fall back to points and report failure.
bool GeoPrimState::SetPrimitiveType(PrimitiveType type) {
    if (type < 0) {
        if (type >= PT_SPRITE) {
            EXTENSION_OBJ.mState.mPrimitiveType = PT_POINTLIST;
            return false;
        }
    }
    EXTENSION_OBJ.mState.mPrimitiveType = type;
    return true;
}

// Reports the primitive mode currently stored for the draw.
bool GeoPrimState::GetPrimitiveType(PrimitiveType& type) const {
    type = (PrimitiveType)EXTENSION_OBJ.mState.mPrimitiveType;
    return true;
}

// Rejects the common shading setting on GX.
bool GeoPrimState::SetShading(Shading) { return false; }

// Controls whether this primitive uses face culling.
bool GeoPrimState::SetCullEnable(bool enable) {
    EXTENSION_OBJ.mState.mCullEnable = enable;
    return true;
}

// Selects the test against the depth buffer.
bool GeoPrimState::SetDepthTestMethod(DepthTestMethod method) {
    EXTENSION_OBJ.mState.mDepthTestMethod = method;
    return true;
}

// Selects how the primitive blends with the current frame.
bool GeoPrimState::SetAlphaBlendMode(AlphaBlendMode mode) {
    EXTENSION_OBJ.mState.mBlendMode = mode;
    return true;
}

// Controls whether fragments are tested against the alpha reference.
bool GeoPrimState::SetAlphaTestEnable(bool enable) {
    EXTENSION_OBJ.mState.mAlphaTestEnable = enable;
    return true;
}

// Sets the reference value for fragment alpha tests.
bool GeoPrimState::SetAlphaCompareValue(int value) {
    EXTENSION_OBJ.mState.mAlphaCompareValue = value;
    return true;
}

// Selects the comparison used for fragment alpha tests.
bool GeoPrimState::SetAlphaTestMethod(AlphaTestMethod method) {
    EXTENSION_OBJ.mState.mAlphaTestMethod = method;
    return true;
}

// Rejects the common texture enable setting on GX.
bool GeoPrimState::SetTextureEnable(bool) { return false; }

// Rejects the common texture coordinate representation override on GX.
bool GeoPrimState::SetTextureCoordType(TextureCoordType) { return false; }

// Selects how the primitive treats transparent fragments.
bool GeoPrimState::SetTransparencyMethod(TransparencyMethod method) {
    EXTENSION_OBJ.mState.mTransparencyMethod = method;
    return true;
}

// Rejects the common chroma-key colour setting on GX.
bool GeoPrimState::SetChromaColour(const Colour&) { return false; }

// Gives primitives the default modes before their properties are applied.
GeoPrimStateExtension::GeoPrimStateExtension() {
    mState.mPrimitiveType = PT_TRIANGLELIST;
    mState.mDepthTestMethod = DTM_LEQUAL;
    mState.mAlphaCompareValue = 16;
    mState.mAlphaTestMethod = ATM_GREATER;
    mState.mAlphaUpdate = true;
    mState.mZWritesEnable = GCZWritesNA;
    mState.mBlendMode = ABM_OFF;
    mState.mTransparencyMethod = TM_OPAQUE;
    mState.mCullEnable = false;
    mState.mAlphaTestEnable = true;
    mState.mCullDirection = GCCullDirNA;
}

// The platform state owns only its value fields.
GeoPrimStateExtension::~GeoPrimStateExtension() {}

// Overrides depth writes for this primitive.
void GeoPrimStateExtension::SetZWritesEnable(bool enable) {
    if (enable)
        mState.mZWritesEnable = GCZWritesEnable;
    else
        mState.mZWritesEnable = GCZWritesDisable;
}

// Chooses which face winding this primitive culls.
void GeoPrimStateExtension::SetCullDirection(CullDirection direction) {
    if (direction == CD_CLOCKWISE)
        mState.mCullDirection = GCCullFront;
    else
        mState.mCullDirection = GCCullBack;
}

// Uses the caller's GX blend factors instead of a common preset.
void GeoPrimStateExtension::SetBlendMode(GXBlendMode mode, GXBlendFactor source,
                                        GXBlendFactor destination, GXLogicOp operation) {
    mState.mBlendMode = ABM_CUSTOM;
    mState.mGXBlendMode = mode;
    mState.mGXBlendSrcFactor = source;
    mState.mGXBlendDestFactor = destination;
    mState.mGXBlendLogicOp = operation;
}

// Returns the cached GX vertex descriptor settings.
void GeoPrimStateExtension::GetCurrentVertex(unsigned int& format, unsigned int& dataType) {
    format = gVertexFormat;
    dataType = gVertexDataType;
}

// Sets the storage format for one vertex attribute.
void GeoPrimStateExtension::SetAttributeFormat(int formatnumber, GCAttr attribute, GCCompCnt count,
                                               GCCompType type, unsigned char frac) {
    GXSetVtxAttrFmt((GXVtxFmt)formatnumber, (GXAttr)attribute, (GXCompCnt)count, (GXCompType)type,
                   frac);
}

// Restores ordinary depth comparisons after a coplanar draw.
void GeoPrimStateExtension::DisableCoPlanarZMode() {
    GXSetCoPlanar(GX_FALSE);
    gCoPlanarZModeEnabled = false;
}
