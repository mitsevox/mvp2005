// Texture_Skin.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a textured
// surface that bends with a skeleton: the texture times the vertex colours.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_Texture_Skin;

// The primitive this method draws: 9 inputs, matched to a model's data by name.
struct GeoPrim_Texture_Skin : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; MATRIX4** data; } PalletMatrix;
    struct { int nElem; COORD4* data; } Weights;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; Colour* data; } Colours;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_Texture_Skin() {
        bool valid;
        mpRenderMethod = &rm_Texture_Skin;
        mpcode = 0;
        PalletMatrix.data =
            (MATRIX4**)DynamicLoader::GetRegisteredVar("EAGLAnimationBuffer", valid);
        PalletMatrix.nElem = 1;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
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

static char* Texture_Skin_FieldNames[] = {
    "Parameters", "PalletMatrix", "Weights", "MVMatrix", "Coordinates", "Colours", "UV", "Texture",
    "State", 0
};
static int Texture_Skin_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4*), sizeof(COORD4), sizeof(MATRIX4), sizeof(COORD3),
    sizeof(Colour), sizeof(COORD2), sizeof(TAR), sizeof(GeoPrimState)
};

int GeoPrim_Texture_Skin::gIdentifier;
void* GeoPrim_Texture_Skin::gVolatileData[1];
void* GeoPrim_Texture_Skin::gLastVolatileSource[1];
int GeoPrim_Texture_Skin::gNumVolatiles = 0;
void* GeoPrim_Texture_Skin::gNoUploadsConstantSize[1];
void* GeoPrim_Texture_Skin::gNoUploadsVariableSize[1];
unsigned char GeoPrim_Texture_Skin::gDefaultPCode[] = {
    TEXTURE_CHANGED, 0, SETUP_NOUPLOADS_CONSTANT_SIZE, 0, 1, 0, 0, 0, 0, nil, nil
};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000Texture_Skin(PCodeData& pcodedata, StaticData& staticdata) {
    {
        // Blend the skeleton's matrices into the ones this primitive's vertices index.
        COORD4* weights = (COORD4*)pcodedata.pairs[2].data;
        int numweights = pcodedata.pairs[2].count;
        MATRIX4* matrixpalette = (MATRIX4*)pcodedata.pairs[1].data;
        MATRIX4* worldmatrix = (MATRIX4*)pcodedata.pairs[3].data;
        SkinGeneratePosMatrices(weights, numweights, matrixpalette, worldmatrix);
    }
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[8].data;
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
        ((TAR*)pcodedata.pairs[7].data)->Use();
    TevStage::SetHardware();
    unsigned char* pDisplayList = pcodedata.pDisplayList;
    unsigned int displayListLen = pcodedata.displayListLen;
    DeviceExtension::AssertValidMemAddress(pDisplayList,
                                           "ASSERT - Display List address is out of bounds\n");
    if (pcodedata.useFastDisplayList)
        GXFastCallDisplayList(pDisplayList, displayListLen);
    else
        GXCallDisplayList(pDisplayList, displayListLen);
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderTexture_Skin(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_Texture_Skin::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_Texture_Skin::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_Texture_Skin::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_Texture_Skin::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_Texture_Skin::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_Texture_Skin::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_Texture_Skin::gNoUploadsVariableSize;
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
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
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
        staticdata.vertexFormat = MatrixIndices | Coordinates | Colour0 | UV0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(MatrixIndices | Coordinates | Colour0 | UV0,
                                                Custom);
        staticdata.hasColours = true;
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[4].data, sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, pcodedata.pairs[5].data, sizeof(Colour));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[6].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[6].data, sizeof(COORD2));
    CompBlock000Texture_Skin(pcodedata, staticdata);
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

RenderMethod rm_Texture_Skin(RenderTexture_Skin, Texture_Skin_FieldNames, Texture_Skin_FieldSizes,
                             "Texture_Skin");
