// IrradGouraudOnHemisphere.cpp: EA's render method of that name, from the disc's libmatz.a. Draws
// an untextured shape, usually half a sphere, coloured by the light that reaches it. The processor
// works out each vertex's colour from the light's ten coefficients and the vertex normal.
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

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000IrradGouraudOnHemisphere(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[5].data;
        Transform t1;
        t1.BuildIdentity();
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
    int vertNum;
    int numVertices = ((int*)pcodedata.pairs[0].data)[1];
    Mtx modelMatrix;
    PSMTXCopy((MtxPtr)pcodedata.pairs[1].data, modelMatrix);
    modelMatrix[0][3] = 0.0f;
    modelMatrix[1][3] = 0.0f;
    modelMatrix[2][3] = 0.0f;
    RenderContextExtension::StartDataStuffing(
        GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize[0],
        ((int*)pcodedata.pairs[0].data)[1] * sizeof(Colour));
    for (vertNum = 0; vertNum < numVertices; vertNum++) {
        // Evaluate the light's ten coefficients at this vertex's normal.
        Vec worldNormal;
        PSMTXMultVec(modelMatrix, (Vec*)&((COORD4*)pcodedata.pairs[4].data)[vertNum], &worldNormal);
        float& x = worldNormal.x;
        float& y = worldNormal.y;
        float& z = worldNormal.z;
        float xx = x * x;
        float yy = y * y;
        float zz = z * z;
        float xy = x * y;
        float xz = x * z;
        float yz = y * z;
        float lightx = ((COORD4*)pcodedata.pairs[2].data)[0].x +
                       ((COORD4*)pcodedata.pairs[2].data)[1].x * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].x * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].x * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].x * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].x * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].x * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].x * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].x * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].x * z;
        float lighty = ((COORD4*)pcodedata.pairs[2].data)[0].y +
                       ((COORD4*)pcodedata.pairs[2].data)[1].y * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].y * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].y * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].y * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].y * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].y * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].y * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].y * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].y * z;
        float lightz = ((COORD4*)pcodedata.pairs[2].data)[0].z +
                       ((COORD4*)pcodedata.pairs[2].data)[1].z * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].z * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].z * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].z * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].z * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].z * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].z * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].z * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].z * z;
        if (lightx < 0.0f)
            lightx = 0.0f;
        else if (lightx > 1.0f)
            lightx = 1.0f;
        if (lighty < 0.0f)
            lighty = 0.0f;
        else if (lighty > 1.0f)
            lighty = 1.0f;
        if (lightz < 0.0f)
            lightz = 0.0f;
        else if (lightz > 1.0f)
            lightz = 1.0f;
        Colour colour = ((int)(lightx * 255.0f) << 24) + ((int)(lighty * 255.0f) << 16) +
                        ((int)(lightz * 255.0f) << 8) + 255;
        RenderContextExtension::StuffData(&colour, sizeof(Colour));
    }
    RenderContextExtension::StopDataStuffing();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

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
