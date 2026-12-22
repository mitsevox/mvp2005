// LitTextureEnvIrrad.cpp: EA's render method of that name, from the disc's libmatz.a. Draws a
// textured surface lit through a sphere map: a picture of the light from every direction, looked up
// with the vertex normal.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_LitTextureEnvIrrad;

// The primitive this method draws: 9 inputs, matched to a model's data by name.
struct GeoPrim_LitTextureEnvIrrad : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; COORD3* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; COORD2* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; TAR* data; } SphereMap;
    struct { int nElem; GeoPrimState* data; } State;
    struct { int nElem; COORD4* data; } SphereMapScaleOffset;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_LitTextureEnvIrrad() {
        bool valid;
        mpRenderMethod = &rm_LitTextureEnvIrrad;
        mpcode = 0;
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
    static void* gNoUploadsConstantSize[1];
    static void* gNoUploadsVariableSize[1];
    static unsigned char gDefaultPCode[];
};

static char* LitTextureEnvIrrad_FieldNames[] = {
    "Parameters", "MVMatrix", "Coordinates", "Normals", "UV", "Texture", "SphereMap", "State",
    "SphereMapScaleOffset", 0
};
static int LitTextureEnvIrrad_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(COORD3), sizeof(COORD3_s16), sizeof(COORD2),
    sizeof(TAR), sizeof(TAR), sizeof(GeoPrimState), sizeof(COORD4)
};

int GeoPrim_LitTextureEnvIrrad::gIdentifier;
void* GeoPrim_LitTextureEnvIrrad::gVolatileData[1];
void* GeoPrim_LitTextureEnvIrrad::gLastVolatileSource[1];
int GeoPrim_LitTextureEnvIrrad::gNumVolatiles = 0;
void* GeoPrim_LitTextureEnvIrrad::gNoUploadsConstantSize[1];
void* GeoPrim_LitTextureEnvIrrad::gNoUploadsVariableSize[1];
unsigned char GeoPrim_LitTextureEnvIrrad::gDefaultPCode[] = {TEXTURE_CHANGED, 0, nil, nil};

#include "rendermethods/LitTextureEnvIrrad0.inl"

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderLitTextureEnvIrrad(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_LitTextureEnvIrrad::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_LitTextureEnvIrrad::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_LitTextureEnvIrrad::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_LitTextureEnvIrrad::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_LitTextureEnvIrrad::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_LitTextureEnvIrrad::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_LitTextureEnvIrrad::gNoUploadsVariableSize;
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
        staticdata.vertexFormat = Coordinates | Normals | UV0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Normals | UV0, Custom);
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
    CompBlock000LitTextureEnvIrrad(pcodedata, staticdata);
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

RenderMethod rm_LitTextureEnvIrrad(RenderLitTextureEnvIrrad, LitTextureEnvIrrad_FieldNames,
                                   LitTextureEnvIrrad_FieldSizes,
                                   "LitTextureEnvIrrad");
