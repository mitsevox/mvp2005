#ifndef EAGL_TAR_H
#define EAGL_TAR_H

#include "eagl/base.h"
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>

struct SHAPE;

namespace EAGL {

// The archive's shared horizontal and vertical wrapping mode.
enum ClampMode {
    CM_CLAMP = GX_CLAMP,
    CM_WRAP = GX_REPEAT,
    CM_MIRROR = GX_MIRROR
};

// EAGL's per-axis GX wrapping mode.
enum GCClampMode {
    GCCM_CLAMP = GX_CLAMP,
    GCCM_WRAP = GX_REPEAT,
    GCCM_MIRROR = GX_MIRROR
};

// Mipmap sampling mode as read by the texture archive.
enum MIPMAPMode {
    MMM_OFF = 0,
    MMM_NEAREST = 1,
    MMM_LINEAR = 2
};

// Texture filtering modes accepted by the archive reader.
enum FilterMode {
    FM_UNSPECIFIED = -1,
    FM_POINT = 1,
    FM_BILINEAR = 2,
    FM_ANISOTROPIC = 3
};

// Cached GX settings for the eight texture coordinate generators. The arrays
// are laid out by the cache writes in SetTexCoordGen.
struct TexCoordGens {
    GXTexGenType mType[GX_MAX_TEXCOORD];
    GXTexGenSrc mSource[GX_MAX_TEXCOORD];
    unsigned int mMatrix[GX_MAX_TEXCOORD];
    unsigned char mNormalize[GX_MAX_TEXCOORD];
    unsigned int mPostMatrix[GX_MAX_TEXCOORD];
};

extern TexCoordGens gTexCoordGens;
extern unsigned int gNumTexGens;

// Texture settings and GX objects. In progress. The layout is read from the
// constructor and the GX and SHAPE operations in tar.cpp.
class TARExtension {
public:
    const SHAPE* mShape;
    int mNumMipLevels;
    GXTexFmt mFormat;
    FilterMode mFilterMode;
    MIPMAPMode mMipMapMode;
    float mMipMapLODBias;
    GCClampMode mWrapU;
    GCClampMode mWrapV;
    GXTexObj mTexObj;
    GXTlutObj mTlutObj;
    unsigned char mBiasClamp;
    int mIndexed;

    TARExtension();
    ~TARExtension();
    int InitFromShape(const SHAPE* shape);
    void SetClampModeU(GCClampMode mode);
    void SetClampModeV(GCClampMode mode);
    void SetTextureLODStates();
    void Use(GXTexMapID map, unsigned int tlut);
    void SetLODBiasClamp(unsigned char enabled);
    bool SetClut(const SHAPE* shape);
    static void SetNumTexGens(unsigned int count);
    static void SetTexCoordGen(GXTexCoordID coord, GXTexGenType type, GXTexGenSrc source,
                              unsigned int matrix, unsigned char normalize, unsigned int postMatrix);
    static void ResetTexCoordGens();
};

// A texture archive holding the settings for one source shape. In progress.
// The TAR constructors place the extension at +4 and the destructor frees 0x58 bytes.
class TAR {
public:
    char mPad00[4]; // The word before the embedded extension is unresolved.
    TARExtension EXTENSION_OBJ;

    TAR();
    TAR(const SHAPE* shape);
    TAR(const TAR& other);
    ~TAR();
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
    void Use();
    const SHAPE* GetShape();
    bool SetClampMode(ClampMode mode);
    bool SetFilterMode(FilterMode mode);
    bool SetMIPMAPLODBias(float bias);
    bool SetMIPMAPMode(MIPMAPMode mode);
    bool SwapShape(const SHAPE* shape);
    bool SetClut(const SHAPE* shape);
};

} // namespace EAGL

namespace EAGLInternal {

// The dynamic loader stores each archive at the start of a 0x60-byte slot.
// The role of the last eight bytes remains unknown.
struct RuntimeTARSlot {
    EAGL::TAR mArchive;
    unsigned char mUnknown58[8];
};

void TARDestructor(void* ptr);
void RuntimeAllocTARDestructor(void* ptr, int count);

} // namespace EAGLInternal

#endif
