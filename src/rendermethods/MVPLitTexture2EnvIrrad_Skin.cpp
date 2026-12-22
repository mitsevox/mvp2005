// MVPLitTexture2EnvIrrad_Skin.cpp: EA's render method of that name, from the disc's libmatz.a.
// Draws a model that bends with a skeleton and has two textures: the second is laid over the first
// where it is not see-through. The result is lit like MVPLitTextureEnvIrrad_Skin's.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_MVPLitTexture2EnvIrrad_Skin;

// The primitive this method draws: 15 inputs, matched to a model's data by name.
struct GeoPrim_MVPLitTexture2EnvIrrad_Skin : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; MATRIX4** data; } PalletMatrix;
    struct { int nElem; COORD4* data; } Weights;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3_s16* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; COORD2_s16* data; } UV;
    struct { int nElem; COORD2_s16* data; } UV1;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; TAR* data; } Texture1;
    struct { int nElem; TAR* data; } SphereMap;
    struct { int nElem; COORD4* data; } GlobalDiffuse;
    struct { int nElem; GeoPrimState* data; } State;
    struct { int nElem; COORD4* data; } SphereMapScaleOffset;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_MVPLitTexture2EnvIrrad_Skin() {
        bool valid;
        mpRenderMethod = &rm_MVPLitTexture2EnvIrrad_Skin;
        mpcode = 0;
        PalletMatrix.data =
            (MATRIX4**)DynamicLoader::GetRegisteredVar("EAGLAnimationBuffer", valid);
        PalletMatrix.nElem = 1;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        SphereMap.data = (TAR*)DynamicLoader::GetRegisteredVar("SphereMap", valid);
        SphereMap.nElem = 1;
        GlobalDiffuse.data = (COORD4*)DynamicLoader::GetRegisteredVar("GlobalDiffuse", valid);
        GlobalDiffuse.nElem = 1;
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[1];
    static void* gLastVolatileSource[1];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[2];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* MVPLitTexture2EnvIrrad_Skin_FieldNames[] = {
    "Parameters", "PalletMatrix", "Weights", "MVMatrix", "Coordinates", "Normals", "UV", "UV1",
    "Colours", "Texture", "Texture1", "SphereMap", "GlobalDiffuse", "State", "SphereMapScaleOffset",
    0
};
static int MVPLitTexture2EnvIrrad_Skin_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4*), sizeof(COORD4), sizeof(MATRIX4), sizeof(COORD3_s16),
    sizeof(COORD3_s16), sizeof(COORD2_s16), sizeof(COORD2_s16), sizeof(Colour), sizeof(TAR),
    sizeof(TAR), sizeof(TAR), sizeof(COORD4), sizeof(GeoPrimState), sizeof(COORD4)
};

int GeoPrim_MVPLitTexture2EnvIrrad_Skin::gIdentifier;
void* GeoPrim_MVPLitTexture2EnvIrrad_Skin::gVolatileData[1];
void* GeoPrim_MVPLitTexture2EnvIrrad_Skin::gLastVolatileSource[1];
int GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNumVolatiles = 0;
void* GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNoUploadsConstantSize[2];
void* GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNoUploadsVariableSize[1];
unsigned char GeoPrim_MVPLitTexture2EnvIrrad_Skin::gDefaultPCode[] = {
    TEXTURE_CHANGED, 0, TEXTURE_CHANGED, 1, SETUP_NOUPLOADS_CONSTANT_SIZE, 0, 1, 0, 0, 1, 0, 0, 0,
    0, nil, nil
};

#include "rendermethods/MVPLitTexture2EnvIrrad_Skin0.inl"

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderMVPLitTexture2EnvIrrad_Skin(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_MVPLitTexture2EnvIrrad_Skin::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_MVPLitTexture2EnvIrrad_Skin::gNoUploadsVariableSize;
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
        pcodedata.use8bitIndices[16] != staticdata.prevUse8bitIndices[16] ||
        pcodedata.use8bitIndices[17] != staticdata.prevUse8bitIndices[17] ||
        pcodedata.use8bitIndices[14] != staticdata.prevUse8bitIndices[14]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX2MTXIDX, GX_DIRECT);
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
        staticdata.prevUse8bitIndices[16] = pcodedata.use8bitIndices[16];
        if (pcodedata.use8bitIndices[16])
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        staticdata.prevUse8bitIndices[17] = pcodedata.use8bitIndices[17];
        if (pcodedata.use8bitIndices[17])
            GXSetVtxDesc(GX_VA_TEX1, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_TEX1, GX_INDEX16);
        staticdata.prevUse8bitIndices[14] = pcodedata.use8bitIndices[14];
        if (pcodedata.use8bitIndices[14])
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_S16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_NRM, GCCC_NRM_XYZ, GCCT_S16, 14);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX1, GCCC_TEX_ST, GCCT_S16, 10);
        TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
        TARExtension::SetNumTexGens(2);
        GXSetNumChans(1);
        staticdata.vertexFormat = MatrixIndices | Tex2MatIdx | Coordinates | Normals | Colour0 |
                                  UV0 | UV1;
        staticdata.nVertComponents = 5;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(MatrixIndices | Tex2MatIdx | Coordinates |
                                                Normals | Colour0 | UV0 | UV1, Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[4].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, pcodedata.pairs[5].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[6].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[6].data, sizeof(COORD2_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[7].data,
                                           "ASSERT - Texture1 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX1, pcodedata.pairs[7].data, sizeof(COORD2_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[8].data,
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, pcodedata.pairs[8].data, sizeof(Colour));
    CompBlock000MVPLitTexture2EnvIrrad_Skin(pcodedata, staticdata);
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

RenderMethod rm_MVPLitTexture2EnvIrrad_Skin(RenderMVPLitTexture2EnvIrrad_Skin,
                                            MVPLitTexture2EnvIrrad_Skin_FieldNames,
                                            MVPLitTexture2EnvIrrad_Skin_FieldSizes,
                                            "MVPLitTexture2EnvIrrad_Skin");
