// libeaglSNz.a(tar.o) in the FIFA 2005 and UEFA CL 04-05 maps. The leading
// archive reader and texture initialization remain in assembly.
#include "eagl/tar.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTexture.h>

using namespace EAGL;
using namespace EAGLInternal;

// Releases the archive owned by one dynamic-loader entry.
void EAGLInternal::TARDestructor(void* ptr) {
    ((TAR*)ptr)->~TAR();
}

// An archive with default settings and no source texture yet.
TAR::TAR() {}

// Uses repeating coordinates for power-of-two textures and clamping for the rest.
TAR::TAR(const SHAPE* shape) {
    if ((shape->mWidth & (shape->mWidth - 1)) ||
        (shape->mHeight & (shape->mHeight - 1))) {
        EXTENSION_OBJ.mWrapV = EXTENSION_OBJ.mWrapU = GCCM_CLAMP;
    } else {
        EXTENSION_OBJ.mWrapV = EXTENSION_OBJ.mWrapU = GCCM_WRAP;
    }
    EXTENSION_OBJ.InitFromShape(shape);
}

// Copies another archive's texture and sampler settings.
TAR::TAR(const TAR& other) {
    EXTENSION_OBJ = other.EXTENSION_OBJ;
}

// Tears down the embedded extension before releasing a dynamically owned archive.
TAR::~TAR() {}

// Binds the archive to the first texture and palette slots.
void TAR::Use() {
    EXTENSION_OBJ.Use(GX_TEXMAP0, 0);
}

// The source shape associated with this archive.
const SHAPE* TAR::GetShape() {
    return EXTENSION_OBJ.mShape;
}

// Applies the same wrapping on both axes, clamping non-power-of-two textures.
bool TAR::SetClampMode(ClampMode mode) {
    const SHAPE* shape = EXTENSION_OBJ.mShape;
    if (((shape->mWidth & (shape->mWidth - 1)) != 0 ||
         (shape->mHeight & (shape->mHeight - 1)) != 0) && mode != CM_CLAMP) {
        mode = CM_CLAMP;
    }
    EXTENSION_OBJ.mWrapU = EXTENSION_OBJ.mWrapV = (GCClampMode)mode;
    GXInitTexObjWrapMode(&EXTENSION_OBJ.mTexObj, (GXTexWrapMode)mode,
                        (GXTexWrapMode)mode);
    return true;
}

// Changes horizontal wrapping, keeping non-power-of-two widths clamped.
void TARExtension::SetClampModeU(GCClampMode mode) {
    if ((mShape->mWidth & (mShape->mWidth - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mWrapU = mode;
    GXInitTexObjWrapMode(&mTexObj, (GXTexWrapMode)mode,
                        (GXTexWrapMode)mWrapV);
}

// Changes vertical wrapping, keeping non-power-of-two heights clamped.
void TARExtension::SetClampModeV(GCClampMode mode) {
    if ((mShape->mHeight & (mShape->mHeight - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mWrapV = mode;
    GXInitTexObjWrapMode(&mTexObj, (GXTexWrapMode)mWrapU,
                        (GXTexWrapMode)mode);
}

// Sets whether GX clamps the texture's mipmap LOD bias.
void TARExtension::SetLODBiasClamp(unsigned char enabled) {
    mBiasClamp = enabled;
}

// Changes the filter for direct-colour textures when a mode is specified.
bool TAR::SetFilterMode(FilterMode mode) {
    if (mode != FM_UNSPECIFIED && !EXTENSION_OBJ.mIndexed) {
        EXTENSION_OBJ.mFilterMode = mode;
        return true;
    }
    return false;
}

// Keeps the bias in the range GX represents and reports whether it fit.
bool TAR::SetMIPMAPLODBias(float bias) {
    bool inRange = true;
    if (bias > 3.99f) {
        bias = 3.99f;
        inRange = false;
    } else if (bias < -4.0f) {
        bias = -4.0f;
        inRange = false;
    }
    EXTENSION_OBJ.mMipMapLODBias = bias;
    return inRange;
}

// Indexed textures fall back to nearest mipmap sampling when linear is requested.
bool TAR::SetMIPMAPMode(MIPMAPMode mode) {
    if (EXTENSION_OBJ.mIndexed && mode == MMM_LINEAR) {
        EXTENSION_OBJ.mMipMapMode = MMM_NEAREST;
        return false;
    }
    EXTENSION_OBJ.mMipMapMode = mode;
    return true;
}

// Replaces the palette associated with the archive.
bool TAR::SetClut(const SHAPE* shape) {
    return EXTENSION_OBJ.SetClut(shape);
}

// Rebuilds the archived texture from a replacement shape.
bool TAR::SwapShape(const SHAPE* shape) {
    if (EXTENSION_OBJ.InitFromShape(shape) == 0) {
        return false;
    }
    return true;
}

// Enables the number of texture coordinate generators used by the pass.
void TARExtension::SetNumTexGens(unsigned int count) {
    gNumTexGens = count;
    GXSetNumTexGens(count);
}

// Keeps the new generator settings in the cache and applies them to GX.
void TARExtension::SetTexCoordGen(GXTexCoordID coord, GXTexGenType type, GXTexGenSrc source,
                                 unsigned int matrix, unsigned char normalize,
                                 unsigned int postMatrix) {
    gTexCoordGens.mType[coord] = type;
    gTexCoordGens.mSource[coord] = source;
    gTexCoordGens.mMatrix[coord] = matrix;
    gTexCoordGens.mNormalize[coord] = normalize;
    gTexCoordGens.mPostMatrix[coord] = postMatrix;
    GXSetTexCoordGen2(coord, gTexCoordGens.mType[coord], gTexCoordGens.mSource[coord],
                     gTexCoordGens.mMatrix[coord], gTexCoordGens.mNormalize[coord],
                     gTexCoordGens.mPostMatrix[coord]);
}

// Restores pass-through texture coordinates in the cache for the next pass.
void TARExtension::ResetTexCoordGens() {
    for (int i = 0; i < GX_MAX_TEXCOORD; ++i) {
        gTexCoordGens.mType[i] = GX_TG_MTX2x4;
        gTexCoordGens.mSource[i] = (GXTexGenSrc)(GX_TG_TEX0 + i);
        gTexCoordGens.mMatrix[i] = GX_IDENTITY;
        gTexCoordGens.mNormalize[i] = GX_FALSE;
        gTexCoordGens.mPostMatrix[i] = GX_PTIDENTITY;
    }
}

// Defaults to repeat wrapping and leaves the shape and palette empty.
TARExtension::TARExtension()
    : mShape(0), mNumMipLevels(0), mFilterMode(FM_BILINEAR), mMipMapMode(MMM_LINEAR),
      mMipMapLODBias(0.0f), mWrapU(GCCM_WRAP), mWrapV(GCCM_WRAP), mBiasClamp(0), mIndexed(0) {}

// GX owns no separately allocated memory in an extension.
TARExtension::~TARExtension() {}
