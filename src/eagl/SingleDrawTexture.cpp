// SingleDrawTexture.cpp: EA's render method of that name, from the disc's libmatz.a. Draws the
// textured shapes of EAGL's SingleDraw calls: the texture times the vertex colours.
#include "rendermethods/rendermethods.h"

// The primitive this method draws: 7 inputs, matched to a model's data by name.
struct GeoPrim_SingleDrawTexture : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; GeoPrimState* data; } State;

    // Points the inputs the game supplies by name at their data.
    GeoPrim_SingleDrawTexture() {
        bool valid;
        MVMatrix.data =
            (const MATRIX4*)DynamicLoader::gSymbolPool.Search("EAGL::ViewPort::gpModelViewMatrix",
                                                              valid);
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[3];
    static void* gLastVolatileSource[3];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* SingleDrawTexture_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Colours", "UV", "Texture", "State", 0
};
static int SingleDrawTexture_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD3), sizeof(Colour), sizeof(COORD2), sizeof(TAR),
    sizeof(GeoPrimState)
};

int GeoPrim_SingleDrawTexture::gIdentifier;
void* GeoPrim_SingleDrawTexture::gVolatileData[3];
void* GeoPrim_SingleDrawTexture::gLastVolatileSource[3];
int GeoPrim_SingleDrawTexture::gNumVolatiles = 3;
void* GeoPrim_SingleDrawTexture::gNoUploadsConstantSize[1];
void* GeoPrim_SingleDrawTexture::gNoUploadsVariableSize[1];
unsigned char GeoPrim_SingleDrawTexture::gDefaultPCode[] = {
    TEXTURE_CHANGED, 0, SETUP_VOLATILES, 2, 12, 3, 4, 4, 8, 0xFF, 0xFF, nil, nil
};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000SingleDrawTexture(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[6].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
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
        ((TAR*)pcodedata.pairs[5].data)->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderSingleDrawTexture(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_SingleDrawTexture::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_SingleDrawTexture::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_SingleDrawTexture::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_SingleDrawTexture::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_SingleDrawTexture::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_SingleDrawTexture::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_SingleDrawTexture::gNoUploadsVariableSize;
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
        pcodedata.use8bitIndices[14] != staticdata.prevUse8bitIndices[14] ||
        pcodedata.use8bitIndices[16] != staticdata.prevUse8bitIndices[16]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        staticdata.prevUse8bitIndices[10] = pcodedata.use8bitIndices[10];
        if (pcodedata.use8bitIndices[10])
            GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.prevUse8bitIndices[14] = pcodedata.use8bitIndices[14];
        if (pcodedata.use8bitIndices[14])
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        staticdata.prevUse8bitIndices[16] = pcodedata.use8bitIndices[16];
        if (pcodedata.use8bitIndices[16])
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_F32, 0);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(1);
        staticdata.vertexFormat = Coordinates | Colour0 | UV0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Colour0 | UV0, Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(GeoPrim_SingleDrawTexture::gVolatileData[0],
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, GeoPrim_SingleDrawTexture::gVolatileData[0], sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(GeoPrim_SingleDrawTexture::gVolatileData[1],
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, GeoPrim_SingleDrawTexture::gVolatileData[1], sizeof(Colour));
    DeviceExtension::AssertValidMemAddress(GeoPrim_SingleDrawTexture::gVolatileData[2],
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, GeoPrim_SingleDrawTexture::gVolatileData[2], sizeof(COORD2));
    CompBlock000SingleDrawTexture(pcodedata, staticdata);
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

RenderMethod rm_SingleDrawTexture(RenderSingleDrawTexture, SingleDrawTexture_FieldNames,
                                  SingleDrawTexture_FieldSizes,
                                  "SingleDrawTexture");
