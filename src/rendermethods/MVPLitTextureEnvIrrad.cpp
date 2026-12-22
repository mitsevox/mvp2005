// MVPLitTextureEnvIrrad.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a
// player's gear that does not bend, such as a helmet: the texture times the vertex colours, tinted
// by the scene's overall light and lit through a sphere map.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_MVPLitTextureEnvIrrad;

// The primitive this method draws: 11 inputs, matched to a model's data by name.
struct GeoPrim_MVPLitTextureEnvIrrad : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; TAR* data; } SphereMap;
    struct { int nElem; COORD4* data; } GlobalDiffuse;
    struct { int nElem; GeoPrimState* data; } State;
    struct { int nElem; COORD4* data; } SphereMapScaleOffset;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_MVPLitTextureEnvIrrad() {
        bool valid;
        mpRenderMethod = &rm_MVPLitTextureEnvIrrad;
        mpcode = 0;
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
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* MVPLitTextureEnvIrrad_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Normals", "UV", "Colours", "Texture", "SphereMap",
    "GlobalDiffuse", "State", "SphereMapScaleOffset", 0
};
static int MVPLitTextureEnvIrrad_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD3), sizeof(COORD3_s16), sizeof(COORD2),
    sizeof(Colour), sizeof(TAR), sizeof(TAR), sizeof(COORD4), sizeof(GeoPrimState), sizeof(COORD4)
};

int GeoPrim_MVPLitTextureEnvIrrad::gIdentifier;
void* GeoPrim_MVPLitTextureEnvIrrad::gVolatileData[1];
void* GeoPrim_MVPLitTextureEnvIrrad::gLastVolatileSource[1];
int GeoPrim_MVPLitTextureEnvIrrad::gNumVolatiles = 0;
void* GeoPrim_MVPLitTextureEnvIrrad::gNoUploadsConstantSize[1];
void* GeoPrim_MVPLitTextureEnvIrrad::gNoUploadsVariableSize[1];
unsigned char GeoPrim_MVPLitTextureEnvIrrad::gDefaultPCode[] = {TEXTURE_CHANGED, 0, nil, nil};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPLitTextureEnvIrrad(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[9].data;
        GXColor amb;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        {
            // The second stage lights the first one with the sphere map, looked up by the vertex
            // normal.
            TAR* spheremap = (TAR*)pcodedata.pairs[7].data;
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
                ((TAR*)pcodedata.pairs[7].data)->EXTENSION_OBJ.Use(GX_TEXMAP1, 1);
        }
        {
            // The normals turn with the model, without its translation.
            Mtx m;
            m[0][0] = t1.m.m44[0][0];
            m[0][1] = t1.m.m44[0][1];
            m[0][2] = t1.m.m44[0][2];
            m[0][3] = 0.0f;
            m[1][0] = t1.m.m44[1][0];
            m[1][1] = t1.m.m44[1][1];
            m[1][2] = t1.m.m44[1][2];
            m[1][3] = 0.0f;
            m[2][0] = t1.m.m44[2][0];
            m[2][1] = t1.m.m44[2][1];
            m[2][2] = t1.m.m44[2][2];
            m[2][3] = 0.0f;
            GXLoadTexMtxImm(m, GX_TEXMTX0, GX_MTX3x4);
            // Turn a normal into a place on the sphere map: half its size around the middle, moved
            // to this map's part of the texture.
            m[0][0] = ((COORD4*)pcodedata.pairs[10].data)->x * 0.5f;
            m[0][1] = 0.0f;
            m[0][2] = 0.0f;
            m[0][3] = ((COORD4*)pcodedata.pairs[10].data)->z + m[0][0];
            m[1][0] = 0.0f;
            m[1][1] = ((COORD4*)pcodedata.pairs[10].data)->y * -0.5f;
            m[1][2] = 0.0f;
            m[1][3] = ((COORD4*)pcodedata.pairs[10].data)->w - m[1][1];
            m[2][0] = 0.0f;
            m[2][1] = 0.0f;
            m[2][2] = 0.0f;
            m[2][3] = 1.0f;
            GXLoadTexMtxImm(m, GX_PTTEXMTX0, GX_MTX3x4);
        }
        // The scene's overall light. A see-through one is applied to the vertex alpha as well.
        amb.r = ((COORD4*)pcodedata.pairs[8].data)->x * 255.0f;
        amb.g = ((COORD4*)pcodedata.pairs[8].data)->y * 255.0f;
        amb.b = ((COORD4*)pcodedata.pairs[8].data)->z * 255.0f;
        amb.a = ((COORD4*)pcodedata.pairs[8].data)->w * 255.0f;
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        if (amb.a == 255) {
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        } else {
            GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        }
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
    }
    TevStage::GetTevStage(0).SetKAlphaSel(GX_TEV_KASEL_1);
    TevStage::GetTevStage(0).SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
    TevStage::GetTevStage(0).SetAlphaIn(GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO);
    if (pcodedata.textureChange[0])
        ((TAR*)pcodedata.pairs[6].data)->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderMVPLitTextureEnvIrrad(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_MVPLitTextureEnvIrrad::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_MVPLitTextureEnvIrrad::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_MVPLitTextureEnvIrrad::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_MVPLitTextureEnvIrrad::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_MVPLitTextureEnvIrrad::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_MVPLitTextureEnvIrrad::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_MVPLitTextureEnvIrrad::gNoUploadsVariableSize;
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
        staticdata.prevUse8bitIndices[16] = pcodedata.use8bitIndices[16];
        if (pcodedata.use8bitIndices[16])
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        staticdata.prevUse8bitIndices[14] = pcodedata.use8bitIndices[14];
        if (pcodedata.use8bitIndices[14])
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_NRM, GCCC_NRM_XYZ, GCCT_S16, 14);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_F32, 0);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(1);
        staticdata.vertexFormat = Coordinates | Normals | Colour0 | UV0;
        staticdata.nVertComponents = 4;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Normals | Colour0 | UV0, Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[2].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[2].data, sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, pcodedata.pairs[3].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[4].data, sizeof(COORD2));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, pcodedata.pairs[5].data, sizeof(Colour));
    CompBlock000MVPLitTextureEnvIrrad(pcodedata, staticdata);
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

RenderMethod rm_MVPLitTextureEnvIrrad(RenderMVPLitTextureEnvIrrad,
                                      MVPLitTextureEnvIrrad_FieldNames,
                                      MVPLitTextureEnvIrrad_FieldSizes,
                                      "MVPLitTextureEnvIrrad");
