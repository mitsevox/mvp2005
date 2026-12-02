// libeaglSNz.a(tar.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The loader's archive parsers remain in assembly.
#include "eagl/tar.h"
#include "eagl/device.h"
#include "eagl/rendercontext.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/os.h>

using namespace EAGL;
using namespace EAGLInternal;

extern "C" const SHAPEFILE gDefaultTextureShapeFile;

// Initializes the GX texture and uses the default image when the archive is empty.
int TARExtension::InitFromShape(const SHAPE* shape) {
    if (shape) {
        mShape = shape;
    } else {
        mShape = (const SHAPE*)((const char*)&gDefaultTextureShapeFile +
                                gDefaultTextureShapeFile.tbl[0].offset);
    }
    mNumMipLevels = mShape->mipmaps + 1;
    if (mNumMipLevels > 1 && ((mShape->width & (mShape->width - 1)) ||
                             (mShape->height & (mShape->height - 1)))) {
        mNumMipLevels = 1;
    }

    mIndexed = 0;
    switch (mShape->type) {
    case GSH_L_4:
        mFormat = GX_TF_I4;
        break;
    case GSH_L_8:
        mFormat = GX_TF_I8;
        break;
    case GSH_AL_44:
        mFormat = GX_TF_IA4;
        break;
    case GSH_AL_88:
        mFormat = GX_TF_IA8;
        break;
    case GSH_RGB_565:
        mFormat = GX_TF_RGB565;
        break;
    case GSH_5A3:
        mFormat = GX_TF_RGB5A3;
        break;
    case GSH_ARGB_8888:
        mFormat = GX_TF_RGBA8;
        break;
    case GSH_P_4:
        mFormat = (GXTexFmt)GX_TF_C4;
        mIndexed = 1;
        break;
    case GSH_P_8:
        mFormat = (GXTexFmt)GX_TF_C8;
        mIndexed = 1;
        break;
    case 0x1A:
        mFormat = (GXTexFmt)GX_TF_C14X2;
        mIndexed = 1;
        break;
    case GSH_DXT1:
        mFormat = GX_TF_CMPR;
        break;
    default:
        mFormat = GX_TF_CMPR;
        break;
    }

    if (mIndexed) {
        SetClut(SHAPE_clut(mShape));
        GXInitTexObjCI(&mTexObj, (void*)INLINESHAPE_data(mShape), mShape->width,
                       mShape->height, (GXCITexFmt)mFormat, (GXTexWrapMode)mWrapU,
                       (GXTexWrapMode)mWrapV, GX_FALSE, 0);
    } else {
        GXInitTexObj(&mTexObj, (void*)INLINESHAPE_data(mShape), mShape->width,
                     mShape->height, mFormat, (GXTexWrapMode)mWrapU,
                     (GXTexWrapMode)mWrapV, GX_FALSE);
    }
    return 1;
}

// Applies the render context's sampler overrides to this archive's GX texture.
void TARExtension::SetTextureLODStates() {
    GXTexFilter minFilter = GX_LINEAR;
    RenderContext* context = Device::GetCurrentDevice()->GetCurrentRenderContext();
    int maxLod = mNumMipLevels - 1;
    if (maxLod != 0) {
        minFilter = GX_LIN_MIP_NEAR;
    }

    MipMapModeOverride mipOverride;
    context->EXTENSION_OBJ.GetOverrideMipMapMode(mipOverride);
    MIPMAPMode mipMode = (MIPMAPMode)mipOverride;
    if (mipOverride == MMMO_NOOVERRIDE) {
        mipMode = mMipMapMode;
    }
    switch (mipMode) {
    case MMM_OFF:
        maxLod = 0;
        break;
    case MMM_LINEAR:
        if (!mIndexed) {
            minFilter = GX_LINEAR;
            if (maxLod != 0) {
                minFilter = GX_LIN_MIP_LIN;
            }
        } else {
            minFilter = GX_LINEAR;
        }
        break;
    }

    FilterModeOverride filterOverride;
    float biasOverride;
    context->EXTENSION_OBJ.GetOverrideFilterMode(filterOverride);
    context->EXTENSION_OBJ.GetOverrideMipmapLODBias(biasOverride);
    FilterMode filter = mFilterMode;
    float lodBias = mMipMapLODBias;
    switch (filterOverride) {
    case FMO_POINT:
        filter = FM_POINT;
        break;
    case FMO_BILINEAR:
        filter = FM_BILINEAR;
        break;
    case FMO_ANISOTROPIC:
        filter = FM_ANISOTROPIC;
        break;
    }
    if (biasOverride != 0.0f) {
        lodBias = biasOverride;
    }

    AnisotropyOverride anisoOverride;
    GXAnisotropy maxAniso = GX_ANISO_4;
    context->EXTENSION_OBJ.GetOverrideMaxAniso(anisoOverride);
    switch (anisoOverride) {
    case AO_ANISO_1:
        maxAniso = GX_ANISO_1;
        break;
    case AO_ANISO_2:
        maxAniso = GX_ANISO_2;
        break;
    case AO_ANISO_4:
        break;
    }
    if (mIndexed && filter == FM_ANISOTROPIC) {
        filter = FM_BILINEAR;
    }

    switch (filter) {
    case FM_POINT:
        GXInitTexObjLOD(&mTexObj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, lodBias,
                        mBiasClamp, GX_FALSE, GX_ANISO_1);
        break;
    case FM_BILINEAR:
        GXInitTexObjLOD(&mTexObj, minFilter, GX_LINEAR, 0.0f, maxLod, lodBias,
                        mBiasClamp, GX_FALSE, GX_ANISO_1);
        break;
    case FM_ANISOTROPIC:
        GXInitTexObjLOD(&mTexObj, minFilter, GX_LINEAR, 0.0f, maxLod, lodBias,
                        mBiasClamp, GX_FALSE, maxAniso);
        break;
    }
}

// Releases the texture archives in order, then returns the loader allocation.
void EAGLInternal::RuntimeAllocTARDestructor(void* ptr, int count) {
    RuntimeTARSlot* slots = (RuntimeTARSlot*)ptr;
    for (int i = 0; i < count; ++i) {
        slots[i].mArchive.~TAR();
    }
    EAGLFree(ptr, count * sizeof(RuntimeTARSlot));
}

// Releases the archive owned by one dynamic-loader entry.
void EAGLInternal::TARDestructor(void* ptr) {
    ((TAR*)ptr)->~TAR();
}

// An archive with default settings and no source texture yet.
TAR::TAR() {}

// Uses repeating coordinates for power-of-two textures and clamping for the rest.
TAR::TAR(const SHAPE* shape) {
    if ((shape->width & (shape->width - 1)) ||
        (shape->height & (shape->height - 1))) {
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
    if (((shape->width & (shape->width - 1)) != 0 ||
         (shape->height & (shape->height - 1)) != 0) && mode != CM_CLAMP) {
        mode = CM_CLAMP;
    }
    EXTENSION_OBJ.mWrapU = EXTENSION_OBJ.mWrapV = (GCClampMode)mode;
    GXInitTexObjWrapMode(&EXTENSION_OBJ.mTexObj, (GXTexWrapMode)mode,
                        (GXTexWrapMode)mode);
    return true;
}

// Changes horizontal wrapping, keeping non-power-of-two widths clamped.
void TARExtension::SetClampModeU(GCClampMode mode) {
    if ((mShape->width & (mShape->width - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mWrapU = mode;
    GXInitTexObjWrapMode(&mTexObj, (GXTexWrapMode)mode,
                        (GXTexWrapMode)mWrapV);
}

// Changes vertical wrapping, keeping non-power-of-two heights clamped.
void TARExtension::SetClampModeV(GCClampMode mode) {
    if ((mShape->height & (mShape->height - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mWrapV = mode;
    GXInitTexObjWrapMode(&mTexObj, (GXTexWrapMode)mWrapU,
                        (GXTexWrapMode)mode);
}

// Binds the texture and loads the second palette plane for 32-bit cluts.
void TARExtension::Use(GXTexMapID map, unsigned int tlut) {
    SetTextureLODStates();
    if (mIndexed) {
        GXLoadTlut(&mTlutObj, tlut);
        GXInitTexObjTlut(&mTexObj, tlut);
    }
    GXLoadTexObj(&mTexObj, map);
    const SHAPE* clut = SHAPE_clut(mShape);
    if (clut && clut->type == GSH_CLUT_ARGB_8888) {
        const unsigned char* data = (const unsigned char*)INLINESHAPE_data(clut);
        unsigned short entries = clut->width;
        GXTlutObj second;
        void* secondPlane = (void*)OSRoundUp32B(data + (entries << 1));
        ++tlut;
        GXInitTlutObj(&second, secondPlane, GX_TL_IA8, entries);
        GXLoadTlut(&second, tlut);
        GXInitTexObjTlut(&mTexObj, tlut);
        GXLoadTexObj(&mTexObj, (GXTexMapID)(map + 1));
    }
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

// Creates a GX palette for an indexed texture using the shape's entry format.
bool TARExtension::SetClut(const SHAPE* shape) {
    if (mIndexed && shape) {
        GXTlutFmt format;
        switch (shape->type) {
        case GSH_CLUT_RGB_565:
            format = GX_TL_RGB565;
            break;
        case GSH_CLUT_5A3:
            format = GX_TL_RGB5A3;
            break;
        case GSH_CLUT_ARGB_8888:
            format = GX_TL_IA8;
            break;
        default:
            format = GX_TL_IA8;
            break;
        }
        unsigned short entries = shape->width;
        const void* data = INLINESHAPE_data(shape);
        GXInitTlutObj(&mTlutObj, (void*)data, format, entries);
        return true;
    }
    return false;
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
