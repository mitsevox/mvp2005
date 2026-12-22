// MVPPlanarShadow.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a shape's
// flat shadow on the ground, in one colour.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_MVPPlanarShadow;

// The primitive this method draws: 7 inputs, matched to a model's data by name.
struct GeoPrim_MVPPlanarShadow : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; const MATRIX4* data; } ViewMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD3* data; } ReferenceTriangle;
    struct { int nElem; COORD4* data; } ShadowColour;
    struct { int nElem; GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_MVPPlanarShadow() {
        bool valid;
        mpRenderMethod = &rm_MVPPlanarShadow;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        ViewMatrix.data =
            (const MATRIX4*)DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", valid);
        ViewMatrix.nElem = 1;
        ReferenceTriangle.data =
            (COORD3*)DynamicLoader::GetRegisteredVar("ReferenceTriangle", valid);
        ReferenceTriangle.nElem = 1;
        ShadowColour.data = (COORD4*)DynamicLoader::GetRegisteredVar("gShadowColour", valid);
        ShadowColour.nElem = 1;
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

static char* MVPPlanarShadow_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Coordinates", "ReferenceTriangle", "ShadowColour",
    "State", 0
};
static int MVPPlanarShadow_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(MATRIX4), sizeof(COORD3), sizeof(COORD3),
    sizeof(COORD4), sizeof(GeoPrimState)
};

int GeoPrim_MVPPlanarShadow::gIdentifier;
void* GeoPrim_MVPPlanarShadow::gVolatileData[1];
void* GeoPrim_MVPPlanarShadow::gLastVolatileSource[1];
int GeoPrim_MVPPlanarShadow::gNumVolatiles = 0;
void* GeoPrim_MVPPlanarShadow::gNoUploadsConstantSize[1];
void* GeoPrim_MVPPlanarShadow::gNoUploadsVariableSize[1];
unsigned char GeoPrim_MVPPlanarShadow::gDefaultPCode[] = {nil, nil};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPPlanarShadow(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[6].data;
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
        TARExtension::SetNumTexGens(0);
        TevStage stage0;
        stage0.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
        stage0.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        stage0.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        stage0.Use(0);
        // The whole shadow is one flat colour.
        GXColor amb = {255, 255, 255, 255};
        GXColor mat;
        mat.r = ((COORD4*)pcodedata.pairs[5].data)->x * 255.0f;
        mat.g = ((COORD4*)pcodedata.pairs[5].data)->y * 255.0f;
        mat.b = ((COORD4*)pcodedata.pairs[5].data)->z * 255.0f;
        mat.a = ((COORD4*)pcodedata.pairs[5].data)->w * 255.0f;
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetChanMatColor(GX_COLOR0A0, mat);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        // Nothing is drawn twice, so overlapping parts do not come out darker.
        staticdata.state->SetDepthTestMethod(DTM_LESS);
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
        {
            // Take the ground's depth from the reference triangle, so the shadow lies flat on it.
            Transform t;
            t.m = *(const MATRIX4*)pcodedata.pairs[2].data;
            Transform::Transpose(t, t);
            GXLoadPosMtxImm(t.m.m44, GX_PNMTX0);
            GXSetCurrentMtx(GX_PNMTX0);
            GeoPrimStateExtension::EnableCoPlanarZMode((COORD3*)pcodedata.pairs[4].data);
            RenderMethod::gCleanUpFunction = GeoPrimStateExtension::DisableCoPlanarZMode;
        }
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
    }
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderMVPPlanarShadow(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_MVPPlanarShadow::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_MVPPlanarShadow::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_MVPPlanarShadow::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_MVPPlanarShadow::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_MVPPlanarShadow::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_MVPPlanarShadow::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_MVPPlanarShadow::gNoUploadsVariableSize;
    ProcessPCode(pcodedata, pGeoPrim, -1);
    if (pcodedata.firstPacket) {
        GXColor white = {255, 255, 255, 255};
        GXSetChanAmbColor(GX_COLOR0A0, white);
        GXSetChanMatColor(GX_COLOR0A0, white);
        TevStage::ResetToDefault();
        TARExtension::ResetTexCoordGens();
    }
    if (pcodedata.newRenderMethod ||
        pcodedata.use8bitIndices[10] != staticdata.prevUse8bitIndices[10]) {
        pcodedata.useFastDisplayList = false;
        GXClearVtxDesc();
        staticdata.prevUse8bitIndices[10] = pcodedata.use8bitIndices[10];
        if (pcodedata.use8bitIndices[10])
            GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        else
            GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    }
    if (pcodedata.newRenderMethod) {
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_F32, 0);
        TARExtension::SetNumTexGens(0);
        GXSetNumChans(0);
        staticdata.vertexFormat = Coordinates;
        staticdata.nVertComponents = 1;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates, Custom);
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[3].data, sizeof(COORD3));
    CompBlock000MVPPlanarShadow(pcodedata, staticdata);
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

RenderMethod rm_MVPPlanarShadow(RenderMVPPlanarShadow, MVPPlanarShadow_FieldNames,
                                MVPPlanarShadow_FieldSizes,
                                "MVPPlanarShadow");
