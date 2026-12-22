// InstanceCrowd.cpp: EA's render method of that name, from the disc's libmatz.a. Draws the people
// in the stands. A few crowd models are drawn many times, and each copy brings its own matrix,
// colour and place in the texture.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_InstanceCrowd;

// The primitive this method draws: 8 inputs, matched to a model's data by name.
struct GeoPrim_InstanceCrowd : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3_s16* data; } Coordinates;
    struct { int nElem; COORD2_u8* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; GeoPrimState* data; } GeoPrimState;
    struct { int nElem; COORD4* data; } GeomName_InstanceColour;
    struct { int nElem; COORD4* data; } GeomName_UVOffset;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_InstanceCrowd() {
        bool valid;
        mpRenderMethod = &rm_InstanceCrowd;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        Texture.data = (TAR*)DynamicLoader::GetRegisteredVar("InstanceTexture", valid);
        Texture.nElem = 1;
        GeoPrimState.data =
            (EAGL::GeoPrimState*)DynamicLoader::GetRegisteredVar("InstanceState", valid);
        GeoPrimState.nElem = 1;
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

static char* InstanceCrowd_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "UV", "Texture", "GeoPrimState",
    "GeomName_InstanceColour", "GeomName_UVOffset", 0
};
static int InstanceCrowd_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD3_s16), sizeof(COORD2_u8), sizeof(TAR),
    sizeof(GeoPrimState), sizeof(COORD4), sizeof(COORD4)
};

int GeoPrim_InstanceCrowd::gIdentifier;
void* GeoPrim_InstanceCrowd::gVolatileData[1];
void* GeoPrim_InstanceCrowd::gLastVolatileSource[1];
int GeoPrim_InstanceCrowd::gNumVolatiles = 0;
void* GeoPrim_InstanceCrowd::gNoUploadsConstantSize[1];
void* GeoPrim_InstanceCrowd::gNoUploadsVariableSize[1];
unsigned char GeoPrim_InstanceCrowd::gDefaultPCode[] = {TEXTURE_CHANGED, 0, nil, nil};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000InstanceCrowd(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[5].data;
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
        RenderMethod::gCleanUpFunction = TARExtension::ResetTexCoordGens;
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
        if (pcodedata.textureChange[0])
            ((TAR*)pcodedata.pairs[4].data)->Use();
    }
    Transform t1;
    t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
    Transform::Transpose(t1, t1);
    GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    {
        // This copy's own colour.
        GXColor colour;
        COORD4* c4colour = (COORD4*)pcodedata.pairs[6].data;
        colour.r = c4colour->x * 255.0f;
        colour.g = c4colour->y * 255.0f;
        colour.b = c4colour->z * 255.0f;
        colour.a = c4colour->w * 255.0f;
        GXSetChanMatColor(GX_COLOR0A0, colour);
    }
    {
        // Slide the texture by this draw's offset.
        Mtx mt;
        PSMTXTrans(mt, ((COORD4*)pcodedata.pairs[7].data)->x,
                   ((COORD4*)pcodedata.pairs[7].data)->y, 0.0f);
        GXLoadTexMtxImm(mt, GX_TEXMTX0, GX_MTX2x4);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                                     GX_PTIDENTITY);
    }
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderInstanceCrowd(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_InstanceCrowd::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_InstanceCrowd::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_InstanceCrowd::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_InstanceCrowd::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_InstanceCrowd::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_InstanceCrowd::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_InstanceCrowd::gNoUploadsVariableSize;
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
        pcodedata.use8bitIndices[16] != staticdata.prevUse8bitIndices[16]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        staticdata.prevUse8bitIndices[10] = pcodedata.use8bitIndices[10];
        if (pcodedata.use8bitIndices[10])
            GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        staticdata.prevUse8bitIndices[16] = pcodedata.use8bitIndices[16];
        if (pcodedata.use8bitIndices[16])
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_S16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_U8, 7);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(0);
        staticdata.vertexFormat = Coordinates | UV0;
        staticdata.nVertComponents = 2;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | UV0, Custom);
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[2].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[2].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[3].data, sizeof(COORD2_u8));
    CompBlock000InstanceCrowd(pcodedata, staticdata);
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

RenderMethod rm_InstanceCrowd(RenderInstanceCrowd, InstanceCrowd_FieldNames,
                              InstanceCrowd_FieldSizes,
                              "InstanceCrowd");
