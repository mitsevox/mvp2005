#ifndef EAGL_TAR_H
#define EAGL_TAR_H

#include "eagl/base.h"
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>

struct SHAPE;

namespace EAGL {
class DynamicLoader;
}

namespace EAGLInternal {

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xD56F. No data members.
class TARPrivate {};

} // namespace EAGLInternal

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
    FM_POINT = 1,
    FM_BILINEAR = 2,
    FM_ANISOTROPIC = 3,
    FM_QUINCUNX = -1,
    FM_GAUSSIANCUBIC = -1
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xD592.
class TARExtension {
public:
    // Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xD5E8.
    struct TexGens {
        GXTexGenType mTexGenType[GX_MAX_TEXCOORD];
        GXTexGenSrc mTexGenSrc[GX_MAX_TEXCOORD];
        unsigned int mTexGenMtx[GX_MAX_TEXCOORD];
        unsigned char mNormalize[GX_MAX_TEXCOORD];
        unsigned int mTexGenPostMtx[GX_MAX_TEXCOORD];

        // Discards the previous pass's coordinate generation settings.
        void Reset() {
            for (int i = 0; i < GX_MAX_TEXCOORD; ++i) {
                mTexGenType[i] = GX_TG_MTX2x4;
                mTexGenSrc[i] = (GXTexGenSrc)(GX_TG_TEX0 + i);
                mTexGenMtx[i] = GX_IDENTITY;
                mNormalize[i] = GX_FALSE;
                mTexGenPostMtx[i] = GX_PTIDENTITY;
            }
        }

        // The texture coordinate cache starts with pass-through generators.
        TexGens() { Reset(); }
    };

    const SHAPE* mpShape;
    int mMipmapLevels;
    int mTexFormat;
    int mFilterMode;
    int mMipmapMode;
    float mLODBias;
    GXTexWrapMode mXClampMode;
    GXTexWrapMode mYClampMode;
    GXTexObj mTexObj;
    GXTlutObj mTlutObj;
    unsigned char mLODBiasClamp;
    int mHasTlut;

    static VerbosityControl sVerbosityControl EAGL_DATA;
    static TexGens gTexGens EAGL_DATA;
    static int gNumTexGens EAGL_DATA;
    static const int DEFAULT_BASE_VERBOSITY EAGL_DATA;

    TARExtension();
    ~TARExtension();
    int InitFromShape(const SHAPE* shape);
    void SetClampModeU(GCClampMode mode);
    void SetClampModeV(GCClampMode mode);
    void SetTextureLODStates();
    void Use(GXTexMapID map, unsigned int tlut);
    void SetLODBiasClamp(bool enabled);
    bool SetClut(const SHAPE* shape);
    static void SetNumTexGens(int count);
    static void SetTexCoordGen(GXTexCoordID coord, GXTexGenType type, GXTexGenSrc source,
                              unsigned int matrix, unsigned char normalize, unsigned int postMatrix);
    static void ResetTexCoordGens();
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xD19C.
class TAR {
public:
    EAGLInternal::TARPrivate mPrivate;
    TARExtension EXTENSION_OBJ;

    static VerbosityControl sVerbosityControl;
    static const int DEFAULT_BASE_VERBOSITY;

    TAR();
    TAR(const SHAPE* shape);
    TAR(const TAR& other);
    ~TAR();
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void* operator new(unsigned int, void* ptr) { return ptr; }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }
    void Use();
    const SHAPE* GetShape() const;
    bool SetClampMode(ClampMode mode);
    bool SetFilterMode(FilterMode mode);
    bool SetMIPMAPLODBias(float bias);
    bool SetMIPMAPMode(MIPMAPMode mode);
    bool SwapShape(const SHAPE* shape);
    bool SwapClut(const SHAPE* shape);
};

} // namespace EAGL

namespace EAGLInternal {

// The dynamic loader stores each archive at the start of a 0x60-byte slot.
// The role of the last eight bytes remains unknown.
struct RuntimeTARSlot {
    EAGL::TAR mArchive;
    unsigned char mUnknown58[8];
};

// A texture as a loaded object stores it, before TARConstructor builds the TAR in its place. The
// roles of the other words are unknown.
struct TARRecord {
    int mUnknown00;
    char mShapeName[4]; // 0x04
    int mUnknown08[5];
    int mClampModeU;    // 0x1C
    int mClampModeV;    // 0x20
    int mUnknown24;
    int mHasClut;       // 0x28
    char mClutName[4];  // 0x2C
    int mUnknown30[10];
};

// What the dynamic loader calls to build and destroy the texture archives in a loaded object.
void TARConstructor(void* object, EAGL::DynamicLoader* loader, const char* name);
void TARDestructor(void* ptr);
void* RuntimeAllocTARConstructor(const char* properties, EAGL::DynamicLoader* loader, int& count,
                                 bool& isUnique, const char* name);
void RuntimeAllocTARDestructor(void* ptr, int count);

} // namespace EAGLInternal

#endif
