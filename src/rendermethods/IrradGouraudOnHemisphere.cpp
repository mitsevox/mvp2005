// IrradGouraudOnHemisphere.cpp: EA's render method of that name, from the disc's libmatz.a. Draws
// an untextured shape coloured by the light that reaches it. The processor works out each vertex's
// colour from the light's ten coefficients and the vertex normal.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_IrradGouraudOnHemisphere;

// The primitive this method draws: 6 inputs, matched to a model's data by name.
struct GeoPrim_IrradGouraudOnHemisphere : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } ViewMatrix;
    struct { int nElem; COORD4* data; } IrradBlock;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD4* data; } Normals;
    struct { int nElem; GeoPrimState* data; } State;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_IrradGouraudOnHemisphere() {
        bool valid;
        mpRenderMethod = &rm_IrradGouraudOnHemisphere;
        mpcode = 0;
        ViewMatrix.data =
            (const MATRIX4*)DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", valid);
        ViewMatrix.nElem = 1;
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

static char* IrradGouraudOnHemisphere_FieldNames[] = {
    "Parameters", "ViewMatrix", "IrradBlock", "Coordinates", "Normals", "State", 0
};
static int IrradGouraudOnHemisphere_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD4), sizeof(COORD3), sizeof(COORD4),
    sizeof(GeoPrimState)
};

int GeoPrim_IrradGouraudOnHemisphere::gIdentifier;
void* GeoPrim_IrradGouraudOnHemisphere::gVolatileData[1];
void* GeoPrim_IrradGouraudOnHemisphere::gLastVolatileSource[1];
int GeoPrim_IrradGouraudOnHemisphere::gNumVolatiles = 0;
void* GeoPrim_IrradGouraudOnHemisphere::gNoUploadsConstantSize[1];
void* GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize[1];
unsigned char GeoPrim_IrradGouraudOnHemisphere::gDefaultPCode[] = {
    SETUP_NOUPLOADS_VARIABLE_SIZE, 0, 4, 0xFF, 0, nil, nil
};

#include "rendermethods/IrradGouraudOnHemisphere0.inl"

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderIrradGouraudOnHemisphere(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_IrradGouraudOnHemisphere::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_IrradGouraudOnHemisphere::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_IrradGouraudOnHemisphere::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_IrradGouraudOnHemisphere::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_IrradGouraudOnHemisphere::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_IrradGouraudOnHemisphere::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize;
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
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[3].data, sizeof(COORD3));
    DeviceExtension::AssertValidMemAddress(
        GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize[0],
        "ASSERT - Colour address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_CLR0, GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize[0],
                           sizeof(Colour));
    CompBlock000IrradGouraudOnHemisphere(pcodedata, staticdata);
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

RenderMethod rm_IrradGouraudOnHemisphere(RenderIrradGouraudOnHemisphere,
                                         IrradGouraudOnHemisphere_FieldNames,
                                         IrradGouraudOnHemisphere_FieldSizes,
                                         "IrradGouraudOnHemisphere");
