// libeaglSNz.a(tar.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// EAGL's textures: how the loader builds them from a loaded object and how they reach GX.
#include "eagl/tar.h"
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/printmessage.h"
#include "eagl/propertyparser.h"
#include "eagl/rendercontext.h"
#include "libc/stdio.h"
#include "libc/stdlib.h"
#include "realgraph/realshape/shape.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTexture.h>
#include <dolphin/os.h>

using namespace EAGL;
using namespace EAGLInternal;

// How many texture coordinates the current material makes.
int TARExtension::gNumTexGens = 1;
const int TARExtension::DEFAULT_BASE_VERBOSITY = 4;

// The "fail" picture shown for a missing texture. The build takes its bytes from the original.
unsigned char gDefaultTextureShapeFile[] __attribute__((aligned(32))) = {
#include "eagl/failtexture.inc"
};

TARExtension::TexGens TARExtension::gTexGens;
// Establishes the default diagnostic level for the platform texture archive.
VerbosityControl TARExtension::sVerbosityControl(4);

// The texture settings common to every platform, by EAGL's names for them.
inline int StringToCommonTAREnum(const char* name) {
    if (strncmp(name, "EAGL::CM_", 9) == 0) {
        if (strcmp(name, "EAGL::CM_CLAMP") == 0) {
            return CM_CLAMP;
        }
        if (strcmp(name, "EAGL::CM_WRAP") == 0) {
            return CM_WRAP;
        }
        if (strcmp(name, "EAGL::CM_MIRROR") == 0) {
            return CM_MIRROR;
        }
    } else if (strncmp(name, "EAGL::FM_", 9) == 0) {
        if (strcmp(name, "EAGL::FM_POINT") == 0) {
            return FM_POINT;
        }
        if (strcmp(name, "EAGL::FM_BILINEAR") == 0) {
            return FM_BILINEAR;
        }
        if (strcmp(name, "EAGL::FM_ANISOTROPIC") == 0) {
            return FM_ANISOTROPIC;
        }
        if (strcmp(name, "EAGL::FM_QUINCUNX") == 0) {
            return FM_QUINCUNX;
        }
        if (strcmp(name, "EAGL::FM_GAUSSIANCUBIC") == 0) {
            return FM_GAUSSIANCUBIC;
        }
    } else if (strncmp(name, "EAGL::MMM_", 10) == 0) {
        if (strcmp(name, "EAGL::MMM_OFF") == 0) {
            return MMM_OFF;
        }
        if (strcmp(name, "EAGL::MMM_NEAREST") == 0) {
            return MMM_NEAREST;
        }
        if (strcmp(name, "EAGL::MMM_LINEAR") == 0) {
            return MMM_LINEAR;
        }
    }
    PrintMessage(0, "INTERNAL ERROR: Invalid TAR api function parameter '%s'\n", name);
    return 0;
}

// An argument as a flag.
inline bool StringToBool(const char* text) { return strcmp(text, "true") == 0; }

// An argument as a hexadecimal number.
inline unsigned int StringToHex(const char* text) {
    unsigned int value;
    sscanf(text, "%x", &value);
    return value;
}

// Applies one of the texture settings common to every platform.
inline void HandleDefaultTARProp(TAR& texture, const Property& property) {
    if (property.Matches("SetClampMode", 1)) {
        texture.SetClampMode((ClampMode)StringToCommonTAREnum(property.mArguments[0].mText));
    } else if (property.Matches("SetFilterMode", 1)) {
        texture.SetFilterMode((FilterMode)StringToCommonTAREnum(property.mArguments[0].mText));
    } else if (property.Matches("SetMIPMAPLODBias", 1)) {
        texture.SetMIPMAPLODBias(atof(property.mArguments[0].mText));
    } else if (property.Matches("SetMIPMAPMode", 1)) {
        texture.SetMIPMAPMode((MIPMAPMode)StringToCommonTAREnum(property.mArguments[0].mText));
    }
}

// The GameCube's per-axis wrapping modes, by EAGL's names for them.
inline int StringToPlatformTAREnum(const char* name) {
    if (strncmp(name, "EAGL::GCCM_", 11) == 0) {
        if (strcmp(name, "EAGL::GCCM_CLAMP") == 0) {
            return GCCM_CLAMP;
        }
        if (strcmp(name, "EAGL::GCCM_WRAP") == 0) {
            return GCCM_WRAP;
        }
        if (strcmp(name, "EAGL::GCCM_MIRROR") == 0) {
            return GCCM_MIRROR;
        }
    }
    PrintMessage(0, "INTERNAL ERROR: Invalid TAR value %s\n", name);
    return 0;
}

// Builds the textures a loaded object asks for by name. The first one is found by its shape, set
// up from the property list and then copied for each object that shares it.
void* EAGLInternal::RuntimeAllocTARConstructor(const char* properties, DynamicLoader* loader,
                                               int& count, bool& isUnique, const char*) {
    PropertyParser parser(properties);
    int numTextures = 1;
    RuntimeTARSlot* textures = 0;
    for (int i = 0; i < parser.mNumProperties; i++) {
        const Property& property = parser.GetProperty(i);
        if (property.Is("UID")) {
            isUnique = true;
        } else if (property.Is("SHAPENAME")) {
            if (textures == 0) {
                const char* id = property.mArguments[0].mText;
                numTextures = atoi(property.mArguments[1].mText);
                char name[] = "shape_\0\0\0\0\0";
                name[6] = id[0];
                name[7] = id[1];
                name[8] = id[2];
                name[9] = id[3];
                name[10] = '\0';
                bool found;
                const SHAPE* shape = (const SHAPE*)DynamicLoader::gSymbolPool.Search(name, found);
                if (!found) {
                    void* address;
                    loader->GetAddr(DynamicLoader::ShapeType, name, address);
                    shape = (const SHAPE*)address;
                }
                if (shape == 0) {
                    shape = (const SHAPE*)((const char*)gDefaultTextureShapeFile +
                                           ((const SHAPEFILE*)gDefaultTextureShapeFile)->tbl[0].offset);
                }
                textures = (RuntimeTARSlot*)EAGLMalloc(numTextures * sizeof(RuntimeTARSlot), 0);
                new (&textures[0].mArchive) TAR(shape);
                textures[0].mArchive.GetShape();
            }
        } else if (textures != 0) {
            TAR& texture = textures[0].mArchive;
            if (property.Matches("CLUTNAME", 1)) {
                const SHAPE* clut = 0;
                const char* id = property.mArguments[0].mText;
                char name[] = "shape_\0\0\0\0\0";
                name[6] = id[0];
                name[7] = id[1];
                name[8] = id[2];
                name[9] = id[3];
                name[10] = '\0';
                bool found;
                clut = (const SHAPE*)DynamicLoader::gSymbolPool.Search(name, found);
                if (!found) {
                    void* address;
                    clut = 0;
                    loader->GetAddr(DynamicLoader::ShapeType, name, address);
                }
                if (clut) {
                    if (clut->type < GSH_CLUT_AL_88 || clut->type > GSH_CLUT_5A3)
                        clut = SHAPE_clut(clut);
                    if (clut)
                        texture.SwapClut(clut);
                }
            } else if (property.HasPrefix("GCEXTOBJ")) {
                if (property.Matches("GCEXTOBJ_SetLODBiasClamp", 1)) {
                    texture.EXTENSION_OBJ.SetLODBiasClamp(
                        StringToBool(property.mArguments[0].mText));
                } else if (property.Matches("GCEXTOBJ_SetClampModeU", 1)) {
                    texture.EXTENSION_OBJ.SetClampModeU(
                        (GCClampMode)StringToPlatformTAREnum(property.mArguments[0].mText));
                } else if (property.Matches("GCEXTOBJ_SetClampModeV", 1)) {
                    texture.EXTENSION_OBJ.SetClampModeV(
                        (GCClampMode)StringToPlatformTAREnum(property.mArguments[0].mText));
                }
            } else {
                HandleDefaultTARProp(texture, property);
            }
        }
    }
    for (int j = 1; j < numTextures; j++)
        new (&textures[j].mArchive) TAR(textures[0].mArchive);
    count = numTextures;
    return textures;
}

// Clamps or repeats each axis as the record says.
inline void SetClampModes(TAR* texture, const TARRecord& record) {
    if (record.mClampModeU == 0)
        texture->EXTENSION_OBJ.SetClampModeU(GCCM_CLAMP);
    else
        texture->EXTENSION_OBJ.SetClampModeU(GCCM_WRAP);
    if (record.mClampModeV == 0)
        texture->EXTENSION_OBJ.SetClampModeV(GCCM_CLAMP);
    else
        texture->EXTENSION_OBJ.SetClampModeV(GCCM_WRAP);
}

// Builds a texture over the record a loaded object stores for it.
void EAGLInternal::TARConstructor(void* object, DynamicLoader* loader, const char*) {
    TARRecord record = *(TARRecord*)object;
    char shapeName[24];
    sprintf(shapeName, "shape_%.4s", ((TARRecord*)object)->mShapeName);
    bool shapeFound;
    const SHAPE* shape = (const SHAPE*)DynamicLoader::gSymbolPool.Search(shapeName, shapeFound);
    if (!shapeFound) {
        void* address = 0;
        loader->GetAddr(DynamicLoader::ShapeType, shapeName, address);
        shape = (const SHAPE*)address;
    }

    RuntimeTARSlot* slot = (RuntimeTARSlot*)object;
    if (shape) {
        new (&slot->mArchive) TAR(shape);
    } else {
        PrintMessage(11, "Shape %4.4s not found. Using dummy texture!\n", record.mShapeName);
        new (&slot->mArchive) TAR((const SHAPE*)((const char*)gDefaultTextureShapeFile +
                                                 ((const SHAPEFILE*)gDefaultTextureShapeFile)->tbl[0].offset));
    }
    TAR* texture = &slot->mArchive;
    SetClampModes(texture, record);

    if (record.mHasClut) {
        char clutName[24];
        sprintf(clutName, "shape_%.4s", record.mClutName);
        bool clutFound;
        const SHAPE* clut = (const SHAPE*)DynamicLoader::gSymbolPool.Search(clutName, clutFound);
        if (!clutFound) {
            void* address = 0;
            loader->GetAddr(DynamicLoader::ShapeType, clutName, address);
            clut = (const SHAPE*)address;
        }
        if (clut) {
            if (clut->type < GSH_CLUT_AL_88 || clut->type > GSH_CLUT_5A3)
                clut = SHAPE_clut(clut);
            if (clut)
                texture->SwapClut(clut);
        }
    }
}

// Initializes the GX texture and uses the default image when the archive is empty.
int TARExtension::InitFromShape(const SHAPE* shape) {
    if (shape) {
        mpShape = shape;
    } else {
        mpShape = (const SHAPE*)((const char*)gDefaultTextureShapeFile +
                                ((const SHAPEFILE*)gDefaultTextureShapeFile)->tbl[0].offset);
    }
    mMipmapLevels = mpShape->mipmaps + 1;
    if (mMipmapLevels > 1 && ((mpShape->width & (mpShape->width - 1)) ||
                             (mpShape->height & (mpShape->height - 1)))) {
        mMipmapLevels = 1;
    }

    mHasTlut = 0;
    switch (mpShape->type) {
    case GSH_L_4:
        mTexFormat = GX_TF_I4;
        break;
    case GSH_L_8:
        mTexFormat = GX_TF_I8;
        break;
    case GSH_AL_44:
        mTexFormat = GX_TF_IA4;
        break;
    case GSH_AL_88:
        mTexFormat = GX_TF_IA8;
        break;
    case GSH_RGB_565:
        mTexFormat = GX_TF_RGB565;
        break;
    case GSH_5A3:
        mTexFormat = GX_TF_RGB5A3;
        break;
    case GSH_ARGB_8888:
        mTexFormat = GX_TF_RGBA8;
        break;
    case GSH_P_4:
        mTexFormat = GX_TF_C4;
        mHasTlut = 1;
        break;
    case GSH_P_8:
        mTexFormat = GX_TF_C8;
        mHasTlut = 1;
        break;
    case 0x1A:
        mTexFormat = GX_TF_C14X2;
        mHasTlut = 1;
        break;
    case GSH_DXT1:
        mTexFormat = GX_TF_CMPR;
        break;
    default:
        mTexFormat = GX_TF_CMPR;
        break;
    }

    if (mHasTlut) {
        SetClut(SHAPE_clut(mpShape));
        GXInitTexObjCI(&mTexObj, (void*)INLINESHAPE_data(mpShape), mpShape->width,
                       mpShape->height, (GXCITexFmt)mTexFormat, mXClampMode,
                       mYClampMode, GX_FALSE, 0);
    } else {
        GXInitTexObj(&mTexObj, (void*)INLINESHAPE_data(mpShape), mpShape->width,
                     mpShape->height, (GXTexFmt)mTexFormat, mXClampMode,
                     mYClampMode, GX_FALSE);
    }
    return 1;
}

// Applies the render context's sampler overrides to this archive's GX texture.
void TARExtension::SetTextureLODStates() {
    GXTexFilter minFilter = GX_LINEAR;
    RenderContext* context = Device::Get()->GetCurrentRenderContext();
    int maxLod = mMipmapLevels - 1;
    if (maxLod != 0) {
        minFilter = GX_LIN_MIP_NEAR;
    }

    MipMapModeOverride mipOverride;
    context->EXTENSION_OBJ.GetMipMapModeOverride(mipOverride);
    MIPMAPMode mipMode;
    if (mipOverride != MMMO_NOOVERRIDE)
        mipMode = (MIPMAPMode)mipOverride;
    else
        mipMode = (MIPMAPMode)mMipmapMode;
    switch (mipMode) {
    case MMM_OFF:
        maxLod = 0;
        break;
    case MMM_LINEAR:
        if (!mHasTlut) {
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
    context->EXTENSION_OBJ.GetFilterModeOverride(filterOverride);
    context->EXTENSION_OBJ.GetMipmapLODBiasOverride(biasOverride);
    int filter = mFilterMode;
    float lodBias = mLODBias;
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
    context->EXTENSION_OBJ.GetMaxAnisotropyOverride(anisoOverride);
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
    if (mHasTlut && filter == FM_ANISOTROPIC) {
        filter = FM_BILINEAR;
    }

    switch (filter) {
    case FM_POINT:
        GXInitTexObjLOD(&mTexObj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, lodBias,
                        mLODBiasClamp, GX_FALSE, GX_ANISO_1);
        break;
    case FM_BILINEAR:
        GXInitTexObjLOD(&mTexObj, minFilter, GX_LINEAR, 0.0f, maxLod, lodBias,
                        mLODBiasClamp, GX_FALSE, GX_ANISO_1);
        break;
    case FM_ANISOTROPIC:
        GXInitTexObjLOD(&mTexObj, minFilter, GX_LINEAR, 0.0f, maxLod, lodBias,
                        mLODBiasClamp, GX_FALSE, maxAniso);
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
        EXTENSION_OBJ.mYClampMode = EXTENSION_OBJ.mXClampMode = GX_CLAMP;
    } else {
        EXTENSION_OBJ.mYClampMode = EXTENSION_OBJ.mXClampMode = GX_REPEAT;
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
const SHAPE* TAR::GetShape() const {
    return EXTENSION_OBJ.mpShape;
}

// Applies the same wrapping on both axes, clamping non-power-of-two textures.
bool TAR::SetClampMode(ClampMode mode) {
    const SHAPE* shape = EXTENSION_OBJ.mpShape;
    if (((shape->width & (shape->width - 1)) != 0 ||
         (shape->height & (shape->height - 1)) != 0) && mode != CM_CLAMP) {
        mode = CM_CLAMP;
    }
    EXTENSION_OBJ.mXClampMode = EXTENSION_OBJ.mYClampMode = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&EXTENSION_OBJ.mTexObj, (GXTexWrapMode)mode,
                        (GXTexWrapMode)mode);
    return true;
}

// Changes horizontal wrapping, keeping non-power-of-two widths clamped.
void TARExtension::SetClampModeU(GCClampMode mode) {
    if ((mpShape->width & (mpShape->width - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mXClampMode = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&mTexObj, (GXTexWrapMode)mode,
                        mYClampMode);
}

// Changes vertical wrapping, keeping non-power-of-two heights clamped.
void TARExtension::SetClampModeV(GCClampMode mode) {
    if ((mpShape->height & (mpShape->height - 1)) != 0 && mode != GCCM_CLAMP) {
        mode = GCCM_CLAMP;
    }
    mYClampMode = (GXTexWrapMode)mode;
    GXInitTexObjWrapMode(&mTexObj, mXClampMode,
                        (GXTexWrapMode)mode);
}

// Binds the texture and loads the second palette plane for 32-bit cluts.
void TARExtension::Use(GXTexMapID map, unsigned int tlut) {
    SetTextureLODStates();
    if (mHasTlut) {
        GXLoadTlut(&mTlutObj, tlut);
        GXInitTexObjTlut(&mTexObj, tlut);
    }
    GXLoadTexObj(&mTexObj, map);
    const SHAPE* clut = SHAPE_clut(mpShape);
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
void TARExtension::SetLODBiasClamp(bool enabled) {
    mLODBiasClamp = enabled;
}

// Changes the filter for direct-colour textures. The two legacy filters share a rejected mode.
bool TAR::SetFilterMode(FilterMode mode) {
    if (mode != FM_QUINCUNX && !EXTENSION_OBJ.mHasTlut) {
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
    EXTENSION_OBJ.mLODBias = bias;
    return inRange;
}

// Indexed textures fall back to nearest mipmap sampling when linear is requested.
bool TAR::SetMIPMAPMode(MIPMAPMode mode) {
    if (EXTENSION_OBJ.mHasTlut && mode == MMM_LINEAR) {
        EXTENSION_OBJ.mMipmapMode = MMM_NEAREST;
        return false;
    }
    EXTENSION_OBJ.mMipmapMode = mode;
    return true;
}

// Replaces the palette associated with the archive.
bool TAR::SwapClut(const SHAPE* shape) {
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
    if (mHasTlut && shape) {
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
        case GSH_CLUT_AL_88:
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
void TARExtension::SetNumTexGens(int count) {
    gNumTexGens = count;
    GXSetNumTexGens(count);
}

// Keeps the new generator settings in the cache and applies them to GX.
void TARExtension::SetTexCoordGen(GXTexCoordID coord, GXTexGenType type, GXTexGenSrc source,
                                 unsigned int matrix, unsigned char normalize,
                                 unsigned int postMatrix) {
    gTexGens.mTexGenType[coord] = type;
    gTexGens.mTexGenSrc[coord] = source;
    gTexGens.mTexGenMtx[coord] = matrix;
    gTexGens.mNormalize[coord] = normalize;
    gTexGens.mTexGenPostMtx[coord] = postMatrix;
    GXSetTexCoordGen2(coord, gTexGens.mTexGenType[coord], gTexGens.mTexGenSrc[coord],
                     gTexGens.mTexGenMtx[coord], gTexGens.mNormalize[coord],
                     gTexGens.mTexGenPostMtx[coord]);
}

// Restores pass-through texture coordinates in the cache for the next pass.
void TARExtension::ResetTexCoordGens() {
    gTexGens.Reset();
}

// Defaults to repeat wrapping and leaves the shape and palette empty.
TARExtension::TARExtension()
    : mpShape(0), mMipmapLevels(0), mFilterMode(FM_BILINEAR), mMipmapMode(MMM_LINEAR),
      mLODBias(0.0f), mXClampMode(GX_REPEAT), mYClampMode(GX_REPEAT), mLODBiasClamp(0), mHasTlut(0) {}

// GX owns no separately allocated memory in an extension.
TARExtension::~TARExtension() {}
