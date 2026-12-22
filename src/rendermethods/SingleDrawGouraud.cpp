// SingleDrawGouraud.cpp: EA's render method of that name, from the disc's libmatz.a. Draws the
// untextured shapes of EAGL's SingleDraw calls, coloured by their vertices.
#include "rendermethods/rendermethods.h"

// The primitive this method draws: 5 inputs, matched to a model's data by name.
struct GeoPrim_SingleDrawGouraud : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; GeoPrimState* data; } State;

    // Points the inputs the game supplies by name at their data.
    GeoPrim_SingleDrawGouraud() {
        bool valid;
        MVMatrix.data =
            (const MATRIX4*)DynamicLoader::gSymbolPool.Search("EAGL::ViewPort::gpModelViewMatrix",
                                                              valid);
    }

    static const int MaxElem;
    static int gIdentifier;
    static void* gVolatileData[2];
    static void* gLastVolatileSource[2];
    static int gNumVolatiles;
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* SingleDrawGouraud_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Colours", "State", 0
};
static int SingleDrawGouraud_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD3), sizeof(Colour), sizeof(GeoPrimState)
};

int GeoPrim_SingleDrawGouraud::gIdentifier;
void* GeoPrim_SingleDrawGouraud::gVolatileData[2];
void* GeoPrim_SingleDrawGouraud::gLastVolatileSource[2];
int GeoPrim_SingleDrawGouraud::gNumVolatiles = 2;
void* GeoPrim_SingleDrawGouraud::gNoUploadsConstantSize[1];
void* GeoPrim_SingleDrawGouraud::gNoUploadsVariableSize[1];
unsigned char GeoPrim_SingleDrawGouraud::gDefaultPCode[] = {
    SETUP_VOLATILES, 2, 12, 3, 4, 0xFF, 0xFF, nil, nil
};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000SingleDrawGouraud(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[4].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        TARExtension::SetNumTexGens(0);
        TevStage stage0;
        stage0.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
        stage0.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        stage0.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        stage0.Use(0);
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
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderSingleDrawGouraud(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_SingleDrawGouraud::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_SingleDrawGouraud::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_SingleDrawGouraud::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_SingleDrawGouraud::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_SingleDrawGouraud::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_SingleDrawGouraud::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_SingleDrawGouraud::gNoUploadsVariableSize;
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
        pcodedata.use8bitIndices[14] != staticdata.prevUse8bitIndices[14]) {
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
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_CLR0, GCCC_CLR_RGBA, GCCT_RGBA8, 0);
        TARExtension::SetNumTexGens(0);
        GXSetNumChans(1);
        staticdata.vertexFormat = Coordinates | Colour0;
        staticdata.nVertComponents = 2;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Colour0, Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(GeoPrim_SingleDrawGouraud::gVolatileData[0],
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, GeoPrim_SingleDrawGouraud::gVolatileData[0], sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(GeoPrim_SingleDrawGouraud::gVolatileData[1],
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, GeoPrim_SingleDrawGouraud::gVolatileData[1], sizeof(Colour));
    CompBlock000SingleDrawGouraud(pcodedata, staticdata);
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

RenderMethod rm_SingleDrawGouraud(RenderSingleDrawGouraud, SingleDrawGouraud_FieldNames,
                                  SingleDrawGouraud_FieldSizes,
                                  "SingleDrawGouraud");
