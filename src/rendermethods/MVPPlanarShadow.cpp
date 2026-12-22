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

#include "rendermethods/MVPPlanarShadow0.inl"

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
