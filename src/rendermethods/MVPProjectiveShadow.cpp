// MVPProjectiveShadow.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a
// surface with a shadow picture projected on it, the way a slide projector would.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_MVPProjectiveShadow;

// The primitive this method draws: 9 inputs, matched to a model's data by name.
struct GeoPrim_MVPProjectiveShadow : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; const MATRIX4* data; } TextureProjectionMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; COORD3* data; } LocalLightDirection;
    struct { int nElem; GeoPrimState* data; } State;
    struct { int nElem; TAR* data; } Texture;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_MVPProjectiveShadow() {
        bool valid;
        mpRenderMethod = &rm_MVPProjectiveShadow;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        TextureProjectionMatrix.data =
            (const MATRIX4*)DynamicLoader::GetRegisteredVar("TextureProjectionMatrix", valid);
        TextureProjectionMatrix.nElem = 1;
        LocalLightDirection.data =
            (COORD3*)DynamicLoader::GetRegisteredVar("LocalLightDirection", valid);
        LocalLightDirection.nElem = 1;
        Texture.data = (TAR*)DynamicLoader::GetRegisteredVar("ProjectiveTextureTAR", valid);
        Texture.nElem = 1;
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[1];
    static void* gLastVolatileSource[1];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* MVPProjectiveShadow_FieldNames[] = {
    "Parameters", "MVMatrix", "TextureProjectionMatrix", "Coordinates", "Normals", "Colours",
    "LocalLightDirection", "State", "Texture", 0
};
static int MVPProjectiveShadow_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(MATRIX4), sizeof(COORD3), sizeof(COORD3_s16),
    sizeof(Colour), sizeof(COORD3), sizeof(GeoPrimState), sizeof(TAR)
};

int GeoPrim_MVPProjectiveShadow::gIdentifier;
void* GeoPrim_MVPProjectiveShadow::gVolatileData[1];
void* GeoPrim_MVPProjectiveShadow::gLastVolatileSource[1];
int GeoPrim_MVPProjectiveShadow::gNumVolatiles = 1;
void* GeoPrim_MVPProjectiveShadow::gNoUploadsConstantSize[1];
void* GeoPrim_MVPProjectiveShadow::gNoUploadsVariableSize[1];
unsigned char GeoPrim_MVPProjectiveShadow::gDefaultPCode[] = {
    TEXTURE_CHANGED, 32, TEXTURE_CHANGED, 0, SETUP_VOLATILES, 8, 88, 0xFF, 0xFF, nil, nil
};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPProjectiveShadow(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[7].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        Transform tnrm;
        tnrm.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(tnrm, tnrm);
        GXLoadNrmMtxImm(tnrm.m.m44, GX_PNMTX0);
        // Project the shadow texture from the vertex positions.
        Transform texture1;
        texture1.m = *(const MATRIX4*)pcodedata.pairs[2].data;
        Transform::Transpose(texture1, texture1);
        GXLoadTexMtxImm(texture1.m.m44, GX_TEXMTX0, GX_MTX3x4);
        TARExtension::SetNumTexGens(2);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE,
                                     GX_PTIDENTITY);
        if (staticdata.hasColours) {
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP,
                          GX_AF_NONE);
            GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        } else {
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP,
                          GX_AF_NONE);
            GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        }
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
    }
    if (pcodedata.textureChange[0])
        ((TAR*)GeoPrim_MVPProjectiveShadow::gVolatileData[0])->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderMVPProjectiveShadow(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_MVPProjectiveShadow::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_MVPProjectiveShadow::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_MVPProjectiveShadow::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_MVPProjectiveShadow::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_MVPProjectiveShadow::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_MVPProjectiveShadow::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_MVPProjectiveShadow::gNoUploadsVariableSize;
    ProcessPCode(pcodedata, pGeoPrim, -1);
    if (pcodedata.firstPacket) {
        GXColor white = {255, 255, 255, 255};
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (pcodedata.newRenderMethod ||
        pcodedata.use8bitIndices[10] != staticdata.prevUse8bitIndices[10] ||
        pcodedata.use8bitIndices[11] != staticdata.prevUse8bitIndices[11] ||
        pcodedata.use8bitIndices[14] != staticdata.prevUse8bitIndices[14]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        staticdata.prevUse8bitIndices[10] = pcodedata.use8bitIndices[10];
        if (pcodedata.use8bitIndices[10])
            GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.prevUse8bitIndices[11] = pcodedata.use8bitIndices[11];
        if (pcodedata.use8bitIndices[11])
            GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
        staticdata.prevUse8bitIndices[14] = pcodedata.use8bitIndices[14];
        if (pcodedata.use8bitIndices[14])
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_NRM, GCCC_NRM_XYZ, GCCT_S16, 14);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
        TARExtension::SetNumTexGens(0);
        GXSetNumChans(1);
        staticdata.vertexFormat = Coordinates | Normals | Colour0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Normals | Colour0, Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[3].data, sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, pcodedata.pairs[4].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, pcodedata.pairs[5].data, sizeof(Colour));
    CompBlock000MVPProjectiveShadow(pcodedata, staticdata);
    // Undo the steps ProcessPCode took for the current variation.
    if (pcodedata.variationStrides) {
        while (*pcodedata.variationStrides == VARIATION_STRIDE) {
            pcodedata.pairs[pcodedata.variationStrides[1]].data =
                (char*)pcodedata.pairs[pcodedata.variationStrides[1]].data -
                *(int*)(pcodedata.variationStrides + 2) * CurrentVariation;
            pcodedata.variationStrides += 6;
        }
    }
}

RenderMethod rm_MVPProjectiveShadow(RenderMVPProjectiveShadow, MVPProjectiveShadow_FieldNames,
                                    MVPProjectiveShadow_FieldSizes,
                                    "MVPProjectiveShadow");
