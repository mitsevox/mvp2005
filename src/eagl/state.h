// state.h: EAGL's primitive state (libeaglSNz.a(state.o) in the FIFA 2005 and UEFA CL 04-05 maps).
// The file name is ours. The extension layout and GC enums are from the DWARF in the disc's
// libmatd.a (InstanceCrowd.o .debug offsets, all 25 objects agree). The common property enum
// values come from the target's property parser. Namespace scope for the GC enums is inferred.
// The remaining inline members' bodies and the related allocator overloads are still open.
#ifndef EAGL_STATE_H
#define EAGL_STATE_H

#include "eagl/base.h"
#include "realcore/realmath.h"
#include <dolphin/gx/GXEnum.h>

namespace EAGL {

class DynamicLoader;

// 0x9C64.
enum GCCullDir {
    GCCullDirNA = 0,
    GCCullBack = 1,
    GCCullFront = 2,
};

// 0x9CBD.
enum GCZWrites {
    GCZWritesNA = 0,
    GCZWritesEnable = 1,
    GCZWritesDisable = 2,
};

// The vertex components a primitive carries, one bit each (0x192BB).
enum GCVertexFormat {
    MatrixIndices = 1,
    Tex0MatIdx = 2,
    Tex1MatIdx = 4,
    Tex2MatIdx = 8,
    Tex3MatIdx = 16,
    Tex4MatIdx = 32,
    Tex5MatIdx = 64,
    Tex6MatIdx = 128,
    Tex7MatIdx = 256,
    Coordinates = 512,
    Normals = 1024,
    NormBinormTan = 2048,
    Colour0 = 4096,
    Colour1 = 8192,
    UV0 = 16384,
    UV1 = 32768,
    UV2 = 65536,
    UV3 = 131072,
    UV4 = 262144,
    UV5 = 524288,
    UV6 = 1048576,
    UV7 = 2097152,
};

// How vertex components reach the GPU: inline or through an index (0x193F4).
enum GCVertexDataType {
    Direct = 1,
    Index8 = 2,
    Index16 = 3,
    Custom = -1,
};

// EAGL's copy of GX's vertex attribute names (0xA722).
enum GCAttr {
    GCA_VA_PNMTXIDX = 0,
    GCA_VA_TEX0MTXIDX = 1,
    GCA_VA_TEX1MTXIDX = 2,
    GCA_VA_TEX2MTXIDX = 3,
    GCA_VA_TEX3MTXIDX = 4,
    GCA_VA_TEX4MTXIDX = 5,
    GCA_VA_TEX5MTXIDX = 6,
    GCA_VA_TEX6MTXIDX = 7,
    GCA_VA_TEX7MTXIDX = 8,
    GCA_VA_POS = 9,
    GCA_VA_NRM = 10,
    GCA_VA_CLR0 = 11,
    GCA_VA_CLR1 = 12,
    GCA_VA_TEX0 = 13,
    GCA_VA_TEX1 = 14,
    GCA_VA_TEX2 = 15,
    GCA_VA_TEX3 = 16,
    GCA_VA_TEX4 = 17,
    GCA_VA_TEX5 = 18,
    GCA_VA_TEX6 = 19,
    GCA_VA_TEX7 = 20,
    GCA_VA_POS_MTX_ARRAY = 21,
    GCA_VA_NRM_MTX_ARRAY = 22,
    GCA_VA_TEX_MTX_ARRAY = 23,
    GCA_VA_LIGHT_ARRAY = 24,
    GCA_VA_NBT = 25,
    GCA_VA_MAX_ATTR = 26,
    GCA_VA_NULL = 255,
};

// EAGL's copy of GX's component counts (0xA95A).
enum GCCompCnt {
    GCCC_POS_XY = 0,
    GCCC_POS_XYZ = 1,
    GCCC_NRM_XYZ = 0,
    GCCC_NRM_NBT = 1,
    GCCC_NRM_NBT3 = 2,
    GCCC_CLR_RGB = 0,
    GCCC_CLR_RGBA = 1,
    GCCC_TEX_S = 0,
    GCCC_TEX_ST = 1,
};

// EAGL's copy of GX's component types (0xAA15).
enum GCCompType {
    GCCT_U8 = 0,
    GCCT_S8 = 1,
    GCCT_U16 = 2,
    GCCT_S16 = 3,
    GCCT_F32 = 4,
    GCCT_RGB565 = 0,
    GCCT_RGB8 = 1,
    GCCT_RGBX8 = 2,
    GCCT_RGBA4 = 3,
    GCCT_RGBA6 = 4,
    GCCT_RGBA8 = 5,
};

// EAGL's copy of GX's blend modes (0xA227).
enum GCBlendMode {
    GCBM_NONE = 0,
    GCBM_BLEND = 1,
    GCBM_LOGIC = 2,
    GCBM_SUBTRACT = 3,
    GCBM_MAX = 4,
};

// EAGL's copy of GX's blend factors (0xA298).
enum GCBlendFactor {
    GCBL_ZERO = 0,
    GCBL_ONE = 1,
    GCBL_SRCCLR = 2,
    GCBL_INVSRCCLR = 3,
    GCBL_SRCALPHA = 4,
    GCBL_INVSRCALPHA = 5,
    GCBL_DSTALPHA = 6,
    GCBL_INVDSTALPHA = 7,
    GCBL_DSTCLR = 2,
    GCBL_INVDSTCLR = 3,
};

// EAGL's copy of GX's blend logic operations (0xA36F).
enum GCLogicOp {
    GCLO_CLEAR = 0,
    GCLO_AND = 1,
    GCLO_REVAND = 2,
    GCLO_COPY = 3,
    GCLO_INVAND = 4,
    GCLO_NOOP = 5,
    GCLO_XOR = 6,
    GCLO_OR = 7,
    GCLO_NOR = 8,
    GCLO_EQUIV = 9,
    GCLO_INV = 10,
    GCLO_REVOR = 11,
    GCLO_INVCOPY = 12,
    GCLO_INVOR = 13,
    GCLO_NAND = 14,
    GCLO_SET = 15,
};

// Primitive identifiers in the state-property parser. Negative values describe modes GX lacks.
enum PrimitiveType {
    PT_POINTLIST = 0xB8,
    PT_LINELIST = 0xA8,
    PT_LINESTRIP = 0xB0,
    PT_LINELOOP = -1,
    PT_TRIANGLELIST = 0x90,
    PT_TRIANGLESTRIP = 0x98,
    PT_TRIANGLEFAN = 0xA0,
    PT_QUADLIST = 0x80,
    PT_QUADSTRIP = -2,
    PT_POLYGON = -3,
    PT_SPRITE = -4,
};

// The names and values are those accepted by the state-property parser.
enum Shading { S_FLAT = 0, S_GOURAUD = 1, S_SPECULAR = 2 };
enum TextureCoordType { TCT_STQ = 0, TCT_UV = 1 };
enum CullDirection { CD_CLOCKWISE = 0, CD_COUNTERCLOCKWISE = 1 };
enum DepthTestMethod {
    DTM_NEVER = 0,
    DTM_LESS = 1,
    DTM_EQUAL = 2,
    DTM_LEQUAL = 3,
    DTM_GREATER = 4,
    DTM_NOTEQUAL = 5,
    DTM_GEQUAL = 6,
    DTM_ALWAYS = 7,
};
enum AlphaTestMethod {
    ATM_NEVER = 0,
    ATM_LESS = 1,
    ATM_EQUAL = 2,
    ATM_LEQUAL = 3,
    ATM_GREATER = 4,
    ATM_NOTEQUAL = 5,
    ATM_GEQUAL = 6,
    ATM_ALWAYS = 7,
};
enum AlphaBlendMode {
    ABM_OFF = 0,
    ABM_BLEND = 1,
    ABM_ADD = 2,
    ABM_ATTENUATE = 3,
    ABM_MODULATE = 4,
    ABM_SUBTRACT = 5,
    ABM_CUSTOM = 6,
};
enum TransparencyMethod { TM_OPAQUE = 0, TM_ALPHA = 1, TM_CHROMAKEY = 2 };

// A primitive's render state, and the cache of what the GPU was last set to (0x96C4).
class GeoPrimStateExtension {
public:
    // 0x9723.
    struct State {
        int mPrimitiveType;       // 0x00
        int mDepthTestMethod;     // 0x04
        int mBlendMode;           // 0x08
        int mAlphaCompareValue;   // 0x0C
        int mAlphaTestMethod;     // 0x10
        int mTransparencyMethod;  // 0x14
        int mGXBlendMode;         // 0x18
        int mGXBlendSrcFactor;    // 0x1C
        int mGXBlendDestFactor;   // 0x20
        int mGXBlendLogicOp;      // 0x24
        GCCullDir mCullDirection; // 0x28
        GCZWrites mZWritesEnable; // 0x2C
        int mAlphaTestEnable;     // 0x30
        int mCullEnable;          // 0x34
        int mAlphaUpdate;         // 0x38
    };

    State mState; // 0x00

    static VerbosityControl sVerbosityControl EAGL_DATA;
    static unsigned int gVertexFormat EAGL_DATA;
    static unsigned int gVertexDataType EAGL_DATA;
    static State gCurrentState EAGL_DATA;
    static bool gStateInitialized EAGL_DATA;
    static bool gCoPlanarZModeEnabled EAGL_DATA;
    static bool gCullClockwise EAGL_DATA;
    static bool gZWritesEnable EAGL_DATA;
    static bool gColourWritesEnable EAGL_DATA;
    static bool gShowReferenceTriangle;
    static const int DEFAULT_BASE_VERBOSITY EAGL_DATA;

    GeoPrimStateExtension();
    ~GeoPrimStateExtension();

    static void SetCurrentVertex(unsigned int format, unsigned int dataType);
    static void GetCurrentVertex(unsigned int& format, unsigned int& dataType);
    static void SetRenderContextStates();
    // Marks the cache of GX state stale, so the next primitive sets everything again.
    static void InvalidateGlobalCachedState() { gStateInitialized = false; }
    static void SetAttributeFormat(int formatnumber, GXAttr attribute, GXCompCnt count,
                                   GXCompType type, unsigned char frac);
    // The same with EAGL's own names for the attributes.
    static void SetAttributeFormat(int formatnumber, GCAttr attribute, GCCompCnt count,
                                   GCCompType type, unsigned char frac) {
        SetAttributeFormat(formatnumber, (GXAttr)attribute, (GXCompCnt)count, (GXCompType)type,
                           frac);
    }
    static void EnableCoPlanarZMode(const COORD3* triangle);
    static void DisableCoPlanarZMode();
    void SetZWritesEnable(bool enable);
    bool Use() const;
    void SetCullDirection(CullDirection direction);
    void SetBlendMode(GXBlendMode mode, GXBlendFactor source, GXBlendFactor destination,
                      GXLogicOp operation);
};

// The common primitive interface for the renderer's state settings.
class GeoPrimState {
public:
    GeoPrimStateExtension EXTENSION_OBJ;

    static VerbosityControl sVerbosityControl;
    static const int DEFAULT_BASE_VERBOSITY;

    GeoPrimState();
    ~GeoPrimState();

    // EAGL's allocator macro.
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) {
        EAGLInternal::EAGLFree(ptr, size);
    }

    bool SetPrimitiveType(PrimitiveType type);
    bool GetPrimitiveType(PrimitiveType& type) const;
    bool SetShading(Shading shading);
    bool SetCullEnable(bool enable);
    bool SetDepthTestMethod(DepthTestMethod method);
    bool SetAlphaBlendMode(AlphaBlendMode mode);
    bool SetAlphaTestEnable(bool enable);
    bool SetAlphaCompareValue(int value);
    bool SetAlphaTestMethod(AlphaTestMethod method);
    bool SetTextureEnable(bool enable);
    bool SetTextureCoordType(TextureCoordType type);
    bool SetTransparencyMethod(TransparencyMethod method);
    bool SetChromaColour(Colour colour);
};

} // namespace EAGL

namespace EAGLInternal {

// What the dynamic loader calls to build and destroy the primitive states in a loaded object.
void* RuntimeAllocGeoPrimStateConstructor(const char* properties, EAGL::DynamicLoader* loader,
                                          int& count, bool& isUnique, const char* name);
void RuntimeAllocGeoPrimStateDestructor(void* object, int);

} // namespace EAGLInternal

#endif
