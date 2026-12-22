// state.cpp: libeaglSNz.a(state.o) in the FIFA 2005 and UEFA CL 04-05 maps. The extension is ours.
// Primitive draw settings and the cached GX vertex descriptor.
#include "eagl/state.h"
#include "eagl/cmnstateprop.h"
#include "eagl/printmessage.h"
#include "eagl/rendercontext.h"
#include "libc/stdlib.h"
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXGet.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXVert.h>

using namespace EAGL;
using namespace EAGLInternal;

bool GeoPrimStateExtension::gStateInitialized = false;
bool GeoPrimStateExtension::gCoPlanarZModeEnabled = false;
bool GeoPrimStateExtension::gCullClockwise = false;
bool GeoPrimStateExtension::gZWritesEnable = true;
bool GeoPrimStateExtension::gColourWritesEnable = true;
unsigned int GeoPrimStateExtension::gVertexFormat = 0;
unsigned int GeoPrimStateExtension::gVertexDataType = 0;
const int GeoPrimStateExtension::DEFAULT_BASE_VERBOSITY = 4;
// Establishes the default diagnostic level for primitive state.
VerbosityControl GeoPrimStateExtension::sVerbosityControl(DEFAULT_BASE_VERBOSITY);
GeoPrimStateExtension::State GeoPrimStateExtension::gCurrentState;

// Builds the primitive state a loaded object describes as a list of properties.
void* EAGLInternal::RuntimeAllocGeoPrimStateConstructor(const char* properties, DynamicLoader*,
                                                        int&, bool& isUnique, const char*) {
    PropertyParser parser(properties);
    GeoPrimState* state = new GeoPrimState;
    for (int i = 0; i < parser.mNumProperties; i++) {
        const Property& property = parser.GetProperty(i);
        if (property.Is("UID")) {
            isUnique = true;
        } else if (property.HasPrefix("GCEXTOBJ")) {
            if (property.Matches("GCEXTOBJ_SetZWritesEnable", 1)) {
                state->EXTENSION_OBJ.SetZWritesEnable(StringToBool(property.mArguments[0].mText));
            } else if (property.Matches("GCEXTOBJ_SetCullDirection", 1)) {
                state->EXTENSION_OBJ.SetCullDirection(
                    (CullDirection)StringToCommonStateEnum(property.mArguments[0].mText));
            } else if (property.Matches("GCEXTOBJ_SetBlendMode", 4)) {
                const PropertyArgument* arguments = property.mArguments;
                GXBlendMode mode = (GXBlendMode)StringToPlatformStateEnum(arguments[0].mText);
                GXBlendFactor source = (GXBlendFactor)StringToPlatformStateEnum(arguments[1].mText);
                GXBlendFactor destination =
                    (GXBlendFactor)StringToPlatformStateEnum(arguments[2].mText);
                GXLogicOp operation = (GXLogicOp)StringToPlatformStateEnum(arguments[3].mText);
                state->EXTENSION_OBJ.SetBlendMode(mode, source, destination, operation);
            } else if (property.Matches("GCEXTOBJ_SetCurrentVertex", 2)) {
                const PropertyArgument* arguments = property.mArguments;
                unsigned int format = atoi(arguments[1].mText);
                unsigned int dataType = atoi(arguments[2].mText);
                state->EXTENSION_OBJ.SetCurrentVertex(format, dataType);
            } else if (property.Matches("GCEXTOBJ_SetAttributeFormat", 4)) {
                const PropertyArgument* arguments = property.mArguments;
                int formatNumber = atoi(arguments[0].mText);
                GCAttr attribute = (GCAttr)StringToPlatformStateEnum(arguments[1].mText);
                GCCompCnt count = (GCCompCnt)StringToPlatformStateEnum(arguments[2].mText);
                GCCompType type = (GCCompType)StringToPlatformStateEnum(arguments[3].mText);
                unsigned char frac = atoi(arguments[0].mText);
                state->EXTENSION_OBJ.SetAttributeFormat(formatNumber, attribute, count, type, frac);
            }
        } else {
            HandleDefaultStateProp(*state, property);
        }
    }
    return state;
}

// Converts the GameCube's named state values to GX's codes.
int EAGLInternal::StringToPlatformStateEnum(const char* name) {
    if (strncmp(name, "EAGL::GCBM_", 11) == 0) {
        if (strcmp(name, "EAGL::GCBM_NONE") == 0) {
            return GCBM_NONE;
        }
        if (strcmp(name, "EAGL::GCBM_BLEND") == 0) {
            return GCBM_BLEND;
        }
        if (strcmp(name, "EAGL::GCBM_LOGIC") == 0) {
            return GCBM_LOGIC;
        }
        if (strcmp(name, "EAGL::GCBM_SUBTRACT") == 0) {
            return GCBM_SUBTRACT;
        }
        if (strcmp(name, "EAGL::GCBM_MAX") == 0) {
            return GCBM_MAX;
        }
    } else if (strncmp(name, "EAGL::GCBL_", 11) == 0) {
        if (strcmp(name, "EAGL::GCBL_ZERO") == 0) {
            return GCBL_ZERO;
        }
        if (strcmp(name, "EAGL::GCBL_ONE") == 0) {
            return GCBL_ONE;
        }
        if (strcmp(name, "EAGL::GCBL_SRCCLR") == 0) {
            return GCBL_SRCCLR;
        }
        if (strcmp(name, "EAGL::GCBL_INVSRCCLR") == 0) {
            return GCBL_INVSRCCLR;
        }
        if (strcmp(name, "EAGL::GCBL_SRCALPHA") == 0) {
            return GCBL_SRCALPHA;
        }
        if (strcmp(name, "EAGL::GCBL_INVSRCALPHA") == 0) {
            return GCBL_INVSRCALPHA;
        }
        if (strcmp(name, "EAGL::GCBL_DSTALPHA") == 0) {
            return GCBL_DSTALPHA;
        }
        if (strcmp(name, "EAGL::GCBL_INVDSTALPHA") == 0) {
            return GCBL_INVDSTALPHA;
        }
        if (strcmp(name, "EAGL::GCBL_DSTCLR") == 0) {
            return GCBL_DSTCLR;
        }
        if (strcmp(name, "EAGL::GCBL_INVDSTCLR") == 0) {
            return GCBL_INVDSTCLR;
        }
    } else if (strncmp(name, "EAGL::GCLO_", 11) == 0) {
        if (strcmp(name, "EAGL::GCLO_CLEAR") == 0) {
            return GCLO_CLEAR;
        }
        if (strcmp(name, "EAGL::GCLO_AND") == 0) {
            return GCLO_AND;
        }
        if (strcmp(name, "EAGL::GCLO_REVAND") == 0) {
            return GCLO_REVAND;
        }
        if (strcmp(name, "EAGL::GCLO_COPY") == 0) {
            return GCLO_COPY;
        }
        if (strcmp(name, "EAGL::GCLO_INVAND") == 0) {
            return GCLO_INVAND;
        }
        if (strcmp(name, "EAGL::GCLO_NOOP") == 0) {
            return GCLO_NOOP;
        }
        if (strcmp(name, "EAGL::GCLO_XOR") == 0) {
            return GCLO_XOR;
        }
        if (strcmp(name, "EAGL::GCLO_OR") == 0) {
            return GCLO_OR;
        }
        if (strcmp(name, "EAGL::GCLO_NOR") == 0) {
            return GCLO_NOR;
        }
        if (strcmp(name, "EAGL::GCLO_EQUIV") == 0) {
            return GCLO_EQUIV;
        }
        if (strcmp(name, "EAGL::GCLO_INV") == 0) {
            return GCLO_INV;
        }
        if (strcmp(name, "EAGL::GCLO_REVOR") == 0) {
            return GCLO_REVOR;
        }
        if (strcmp(name, "EAGL::GCLO_INVCOPY") == 0) {
            return GCLO_INVCOPY;
        }
        if (strcmp(name, "EAGL::GCLO_INVOR") == 0) {
            return GCLO_INVOR;
        }
        if (strcmp(name, "EAGL::GCLO_NAND") == 0) {
            return GCLO_NAND;
        }
        if (strcmp(name, "EAGL::GCLO_SET") == 0) {
            return GCLO_SET;
        }
    } else if (strncmp(name, "EAGL::GCA_", 10) == 0) {
        if (strcmp(name, "EAGL::GCA_VA_PNMTXIDX") == 0) {
            return GCA_VA_PNMTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX0MTXIDX") == 0) {
            return GCA_VA_TEX0MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX1MTXIDX") == 0) {
            return GCA_VA_TEX1MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX2MTXIDX") == 0) {
            return GCA_VA_TEX2MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX3MTXIDX") == 0) {
            return GCA_VA_TEX3MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX4MTXIDX") == 0) {
            return GCA_VA_TEX4MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX5MTXIDX") == 0) {
            return GCA_VA_TEX5MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX6MTXIDX") == 0) {
            return GCA_VA_TEX6MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX7MTXIDX") == 0) {
            return GCA_VA_TEX7MTXIDX;
        }
        if (strcmp(name, "EAGL::GCA_VA_POS") == 0) {
            return GCA_VA_POS;
        }
        if (strcmp(name, "EAGL::GCA_VA_NRM") == 0) {
            return GCA_VA_NRM;
        }
        if (strcmp(name, "EAGL::GCA_VA_CLR0") == 0) {
            return GCA_VA_CLR0;
        }
        if (strcmp(name, "EAGL::GCA_VA_CLR1") == 0) {
            return GCA_VA_CLR1;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX0") == 0) {
            return GCA_VA_TEX0;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX1") == 0) {
            return GCA_VA_TEX1;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX2") == 0) {
            return GCA_VA_TEX2;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX3") == 0) {
            return GCA_VA_TEX3;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX4") == 0) {
            return GCA_VA_TEX4;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX5") == 0) {
            return GCA_VA_TEX5;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX6") == 0) {
            return GCA_VA_TEX6;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX7") == 0) {
            return GCA_VA_TEX7;
        }
        if (strcmp(name, "EAGL::GCA_VA_POS_MTX_ARRAY") == 0) {
            return GCA_VA_POS_MTX_ARRAY;
        }
        if (strcmp(name, "EAGL::GCA_VA_NRM_MTX_ARRAY") == 0) {
            return GCA_VA_NRM_MTX_ARRAY;
        }
        if (strcmp(name, "EAGL::GCA_VA_TEX_MTX_ARRAY") == 0) {
            return GCA_VA_TEX_MTX_ARRAY;
        }
        if (strcmp(name, "EAGL::GCA_VA_LIGHT_ARRAY") == 0) {
            return GCA_VA_LIGHT_ARRAY;
        }
        if (strcmp(name, "EAGL::GCA_VA_NBT") == 0) {
            return GCA_VA_NBT;
        }
        if (strcmp(name, "EAGL::GCA_VA_MAX_ATTR") == 0) {
            return GCA_VA_MAX_ATTR;
        }
        if (strcmp(name, "EAGL::GCA_VA_NULL") == 0) {
            return GCA_VA_NULL;
        }
    } else if (strncmp(name, "EAGL::GCCC_", 11) == 0) {
        if (strcmp(name, "EAGL::GCCC_POS_XY") == 0) {
            return GCCC_POS_XY;
        }
        if (strcmp(name, "EAGL::GCCC_POS_XYZ") == 0) {
            return GCCC_POS_XYZ;
        }
        if (strcmp(name, "EAGL::GCCC_NRM_XYZ") == 0) {
            return GCCC_NRM_XYZ;
        }
        if (strcmp(name, "EAGL::GCCC_NRM_NBT") == 0) {
            return GCCC_NRM_NBT;
        }
        if (strcmp(name, "EAGL::GCCC_NRM_NBT3") == 0) {
            return GCCC_NRM_NBT3;
        }
        if (strcmp(name, "EAGL::GCCC_CLR_RGB") == 0) {
            return GCCC_CLR_RGB;
        }
        if (strcmp(name, "EAGL::GCCC_CLR_RGBA") == 0) {
            return GCCC_CLR_RGBA;
        }
        if (strcmp(name, "EAGL::GCCC_TEX_S") == 0) {
            return GCCC_TEX_S;
        }
        if (strcmp(name, "EAGL::GCCC_TEX_ST") == 0) {
            return GCCC_TEX_ST;
        }
    } else if (strncmp(name, "EAGL::GCCT_", 11) == 0) {
        if (strcmp(name, "EAGL::GCCT_U8") == 0) {
            return GCCT_U8;
        }
        if (strcmp(name, "EAGL::GCCT_S8") == 0) {
            return GCCT_S8;
        }
        if (strcmp(name, "EAGL::GCCT_U16") == 0) {
            return GCCT_U16;
        }
        if (strcmp(name, "EAGL::GCCT_S16") == 0) {
            return GCCT_S16;
        }
        if (strcmp(name, "EAGL::GCCT_F32") == 0) {
            return GCCT_F32;
        }
        if (strcmp(name, "EAGL::GCCT_RGB565") == 0) {
            return GCCT_RGB565;
        }
        if (strcmp(name, "EAGL::GCCT_RGB8") == 0) {
            return GCCT_RGB8;
        }
        if (strcmp(name, "EAGL::GCCT_RGBX8") == 0) {
            return GCCT_RGBX8;
        }
        if (strcmp(name, "EAGL::GCCT_RGBA4") == 0) {
            return GCCT_RGBA4;
        }
        if (strcmp(name, "EAGL::GCCT_RGBA6") == 0) {
            return GCCT_RGBA6;
        }
        if (strcmp(name, "EAGL::GCCT_RGBA8") == 0) {
            return GCCT_RGBA8;
        }
    }
    PrintMessage(0, "INTERNAL ERROR: Invalid GeoPrimState value %s\n", name);
    return 0;
}

// Reapplies culling and the depth and colour write masks when the render target changes.
void GeoPrimStateExtension::SetRenderContextStates() {
    bool cullClockwise = gCullClockwise;
    bool zWritesEnable = gZWritesEnable;
    if (gCurrentState.mCullDirection != GCCullDirNA)
        cullClockwise = gCurrentState.mCullDirection == GCCullFront;
    if (gCurrentState.mZWritesEnable != GCZWritesNA)
        zWritesEnable = gCurrentState.mZWritesEnable == GCZWritesEnable;

    if (gCurrentState.mCullEnable)
        GXSetCullMode(cullClockwise ? GX_CULL_FRONT : GX_CULL_BACK);
    else
        GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, (GXCompare)gCurrentState.mDepthTestMethod,
               zWritesEnable ? GX_TRUE : GX_FALSE);
    GXSetColorUpdate(gColourWritesEnable ? GX_TRUE : GX_FALSE);
}

// Sends this primitive's settings to GX, skipping those GX already has. Reports false for the
// chroma key, which GX lacks.
bool GeoPrimStateExtension::Use() const {
    bool isSupported = true;
    if (!gStateInitialized) {
        gCurrentState = mState;
        unsigned char* byte = (unsigned char*)&gCurrentState;
        unsigned char* end = byte + sizeof(gCurrentState);
        for (; byte < end; byte++)
            ++*byte;
        gStateInitialized = true;
    }

    bool cullClockwise = gCullClockwise;
    bool zWritesEnable = gZWritesEnable;
    if (mState.mCullDirection != GCCullDirNA)
        cullClockwise = mState.mCullDirection == GCCullFront;
    if (mState.mZWritesEnable != GCZWritesNA)
        zWritesEnable = mState.mZWritesEnable == GCZWritesEnable;
    if (mState.mCullEnable)
        GXSetCullMode(cullClockwise ? GX_CULL_FRONT : GX_CULL_BACK);
    else
        GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, (GXCompare)mState.mDepthTestMethod, zWritesEnable ? GX_TRUE : GX_FALSE);

    int blendMode = mState.mBlendMode;
    if (mState.mTransparencyMethod != gCurrentState.mTransparencyMethod) {
        switch (mState.mTransparencyMethod) {
        case TM_OPAQUE:
            blendMode = -1;
            break;
        case TM_ALPHA:
            gCurrentState.mBlendMode = blendMode + 1;
            break;
        case TM_CHROMAKEY:
            isSupported = false;
            break;
        }
    }
    if (blendMode != gCurrentState.mBlendMode || blendMode == ABM_CUSTOM) {
        if (mState.mTransparencyMethod == TM_ALPHA || blendMode == -1) {
            GXBlendMode mode;
            GXBlendFactor source;
            GXBlendFactor destination;
            GXLogicOp operation;
            if (blendMode == -1) {
                mode = GX_BM_NONE;
                source = GX_BL_ONE;
                destination = GX_BL_ZERO;
                operation = GX_LO_COPY;
            } else {
                operation = GX_LO_COPY;
                switch (mState.mBlendMode) {
                case ABM_OFF:
                    mode = GX_BM_NONE;
                    source = GX_BL_ONE;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_BLEND:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_INVSRCALPHA;
                    break;
                case ABM_ADD:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_ONE;
                    break;
                case ABM_ATTENUATE:
                    mode = GX_BM_BLEND;
                    source = GX_BL_SRCALPHA;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_MODULATE:
                    mode = GX_BM_BLEND;
                    source = GX_BL_DSTCLR;
                    destination = GX_BL_ZERO;
                    break;
                case ABM_SUBTRACT:
                    mode = GX_BM_SUBTRACT;
                    source = GX_BL_ONE;
                    destination = GX_BL_ONE;
                    break;
                case ABM_CUSTOM:
                    mode = (GXBlendMode)mState.mGXBlendMode;
                    source = (GXBlendFactor)mState.mGXBlendSrcFactor;
                    destination = (GXBlendFactor)mState.mGXBlendDestFactor;
                    operation = (GXLogicOp)mState.mGXBlendLogicOp;
                    break;
                }
            }
            GXSetBlendMode(mode, source, destination, operation);
            GXSetZCompLoc(GX_FALSE);
        }
    }

    if (mState.mAlphaCompareValue != gCurrentState.mAlphaCompareValue && mState.mAlphaTestEnable)
        gCurrentState.mAlphaTestEnable = false;
    if (mState.mAlphaTestMethod != gCurrentState.mAlphaTestMethod && mState.mAlphaTestEnable)
        gCurrentState.mAlphaTestEnable = false;
    if (mState.mAlphaTestEnable != gCurrentState.mAlphaTestEnable) {
        if (mState.mAlphaTestEnable)
            GXSetAlphaCompare((GXCompare)mState.mAlphaTestMethod, mState.mAlphaCompareValue,
                              GX_AOP_OR, GX_NEVER, 0);
        else
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    }

    AlphaWritesOverride alphaWrites;
    RenderContextExtensionBase::GetAlphaWritesOverride(alphaWrites);
    if (alphaWrites == AWO_NOOVERRIDE && mState.mAlphaUpdate != gCurrentState.mAlphaUpdate)
        GXSetAlphaUpdate(mState.mAlphaUpdate ? GX_TRUE : GX_FALSE);
    gCurrentState = mState;
    return isSupported;
}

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
bool GeoPrimState::SetChromaColour(Colour) { return false; }

// Gives primitives the default modes before their properties are applied.
GeoPrimStateExtension::GeoPrimStateExtension() {
    mState.mPrimitiveType = PT_TRIANGLELIST;
    mState.mBlendMode = ABM_OFF;
    mState.mTransparencyMethod = TM_OPAQUE;
    mState.mCullEnable = false;
    mState.mDepthTestMethod = DTM_LEQUAL;
    mState.mAlphaCompareValue = 16;
    mState.mAlphaTestEnable = true;
    mState.mAlphaTestMethod = ATM_GREATER;
    mState.mAlphaUpdate = true;
    mState.mCullDirection = GCCullDirNA;
    mState.mZWritesEnable = GCZWritesNA;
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
void GeoPrimStateExtension::SetAttributeFormat(int formatnumber, GXAttr attribute, GXCompCnt count,
                                               GXCompType type, unsigned char frac) {
    GXSetVtxAttrFmt((GXVtxFmt)formatnumber, attribute, count, type, frac);
}

// Restores ordinary depth comparisons after a coplanar draw.
void GeoPrimStateExtension::DisableCoPlanarZMode() {
    GXSetCoPlanar(GX_FALSE);
    gCoPlanarZModeEnabled = false;
}
