// LitTextureEnvIrrad_Skin.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a
// textured surface that bends with a skeleton, lit through a sphere map: a picture of the light
// from every direction, looked up with the vertex normal.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_LitTextureEnvIrrad_Skin;

// The primitive this method draws: 11 inputs, matched to a model's data by name.
struct GeoPrim_LitTextureEnvIrrad_Skin : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; MATRIX4** data; } PalletMatrix;
    struct { int nElem; COORD4* data; } Weights;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; TAR* data; } SphereMap;
    struct { int nElem; GeoPrimState* data; } State;
    struct { int nElem; COORD4* data; } SphereMapScaleOffset;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_LitTextureEnvIrrad_Skin() {
        bool valid;
        mpRenderMethod = &rm_LitTextureEnvIrrad_Skin;
        mpcode = 0;
        PalletMatrix.data =
            (MATRIX4**)DynamicLoader::GetRegisteredVar("EAGLAnimationBuffer", valid);
        PalletMatrix.nElem = 1;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        SphereMap.data = (TAR*)DynamicLoader::GetRegisteredVar("SphereMap", valid);
        SphereMap.nElem = 1;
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

static char* LitTextureEnvIrrad_Skin_FieldNames[] = {
    "Parameters", "PalletMatrix", "Weights", "MVMatrix", "Coordinates", "Normals", "UV", "Texture",
    "SphereMap", "State", "SphereMapScaleOffset", 0
};
static int LitTextureEnvIrrad_Skin_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4*), sizeof(COORD4), sizeof(MATRIX4), sizeof(COORD3),
    sizeof(COORD3_s16), sizeof(COORD2), sizeof(TAR), sizeof(TAR), sizeof(GeoPrimState),
    sizeof(COORD4)
};

int GeoPrim_LitTextureEnvIrrad_Skin::gIdentifier;
void* GeoPrim_LitTextureEnvIrrad_Skin::gVolatileData[1];
void* GeoPrim_LitTextureEnvIrrad_Skin::gLastVolatileSource[1];
int GeoPrim_LitTextureEnvIrrad_Skin::gNumVolatiles = 0;
void* GeoPrim_LitTextureEnvIrrad_Skin::gNoUploadsConstantSize[2];
void* GeoPrim_LitTextureEnvIrrad_Skin::gNoUploadsVariableSize[1];
unsigned char GeoPrim_LitTextureEnvIrrad_Skin::gDefaultPCode[] = {
    TEXTURE_CHANGED, 0, SETUP_NOUPLOADS_CONSTANT_SIZE, 0, 1, 0, 0, 1, 0, 0, 0, 0, nil, nil
};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000LitTextureEnvIrrad_Skin(PCodeData& pcodedata, StaticData& staticdata) {
    {
        // Blend the skeleton's matrices into the ones this primitive's vertices index.
        COORD4* weights = (COORD4*)pcodedata.pairs[2].data;
        int numweights = pcodedata.pairs[2].count;
        MATRIX4* matrixpalette = (MATRIX4*)pcodedata.pairs[1].data;
        MATRIX4* worldmatrix = (MATRIX4*)pcodedata.pairs[3].data;
        SkinGeneratePosNormalAndNormTexMapMatrices(weights, numweights, matrixpalette, worldmatrix);
    }
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[9].data;
        {
            // The second stage lights the first one with the sphere map, looked up by the vertex
            // normal.
            TAR* spheremap = (TAR*)pcodedata.pairs[8].data;
            spheremap->SetClampMode(CM_CLAMP);
            TARExtension::SetNumTexGens(2);
            TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0, GX_TRUE,
                                         GX_PTTEXMTX0);
            TevStage::SetNumActiveStages(2);
            TevStage::GetTevStage(1).SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                                 GX_TEVPREV);
            TevStage::GetTevStage(1).SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
            TevStage::GetTevStage(1).SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            if (pcodedata.textureChange[1])
                ((TAR*)pcodedata.pairs[8].data)->EXTENSION_OBJ.Use(GX_TEXMAP1, 1);
        }
        {
            // Turn a normal into a place on the sphere map: half its size around the middle, then
            // this map's part of the texture.
            Mtx ms;
            Mtx mt;
            Mtx scaleoffset;
            scaleoffset[0][0] = ((COORD4*)pcodedata.pairs[10].data)->x;
            scaleoffset[0][1] = 0.0f;
            scaleoffset[0][2] = 0.0f;
            scaleoffset[0][3] = ((COORD4*)pcodedata.pairs[10].data)->z;
            scaleoffset[1][0] = 0.0f;
            scaleoffset[1][1] = ((COORD4*)pcodedata.pairs[10].data)->y;
            scaleoffset[1][2] = 0.0f;
            scaleoffset[1][3] = ((COORD4*)pcodedata.pairs[10].data)->w;
            scaleoffset[2][0] = 0.0f;
            scaleoffset[2][1] = 0.0f;
            scaleoffset[2][2] = 1.0f;
            scaleoffset[2][3] = 0.0f;
            PSMTXScale(ms, 0.5f, -0.5f, 0.0f);
            PSMTXTrans(mt, 0.5f, 0.5f, 1.0f);
            PSMTXConcat(scaleoffset, mt, mt);
            PSMTXConcat(mt, ms, mt);
            GXLoadTexMtxImm(mt, GX_PTTEXMTX0, GX_MTX3x4);
        }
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
    TevStage::GetTevStage(0).SetKAlphaSel(GX_TEV_KASEL_1);
    TevStage::GetTevStage(0).SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    TevStage::GetTevStage(0).SetAlphaIn(GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO);
    if (pcodedata.textureChange[0])
        ((TAR*)pcodedata.pairs[7].data)->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderLitTextureEnvIrrad_Skin(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_LitTextureEnvIrrad_Skin::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_LitTextureEnvIrrad_Skin::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_LitTextureEnvIrrad_Skin::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_LitTextureEnvIrrad_Skin::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_LitTextureEnvIrrad_Skin::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_LitTextureEnvIrrad_Skin::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_LitTextureEnvIrrad_Skin::gNoUploadsVariableSize;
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
        pcodedata.use8bitIndices[16] != staticdata.prevUse8bitIndices[16]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1MTXIDX, GX_DIRECT);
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
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_NRM, GCCC_NRM_XYZ, GCCT_S16, 14);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_F32, 0);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(0);
        staticdata.vertexFormat = MatrixIndices | Tex1MatIdx | Coordinates | Normals | UV0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(MatrixIndices | Tex1MatIdx | Coordinates |
                                                Normals | UV0, Custom);
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[4].data, sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, pcodedata.pairs[5].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[6].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[6].data, sizeof(COORD2));
    CompBlock000LitTextureEnvIrrad_Skin(pcodedata, staticdata);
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

RenderMethod rm_LitTextureEnvIrrad_Skin(RenderLitTextureEnvIrrad_Skin,
                                        LitTextureEnvIrrad_Skin_FieldNames,
                                        LitTextureEnvIrrad_Skin_FieldSizes,
                                        "LitTextureEnvIrrad_Skin");
