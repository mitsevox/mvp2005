// MVPInstanceFlag.cpp: EA's render method of that name, from the disc's libmatz.a. Draws the
// stadium's flags. One flag model is drawn many times under three lights, and each copy brings its
// own matrix, colour and place in the texture.
#include "rendermethods/rendermethods.h"

extern RenderMethod rm_MVPInstanceFlag;

// The primitive this method draws: 11 inputs, matched to a model's data by name.
struct GeoPrim_MVPInstanceFlag : GeoPrim {
    struct { int nElem; int (*data)[4]; } Parameters;
    struct { int nElem; const MATRIX4* data; } MVMatrix;
    struct { int nElem; const MATRIX4* data; } ViewMatrix;
    struct { int nElem; COORD3_s16* data; } Coordinates;
    struct { int nElem; COORD3_s16* data; } Normals;
    struct { int nElem; COORD2_s16* data; } UV;
    struct { int nElem; TAR* data; } Texture;
    struct { int nElem; GeoPrimState* data; } GeoPrimState;
    struct { int nElem; COORD4* data; } GeomName_InstanceColour;
    struct { int nElem; COORD4* data; } GeomName_UVOffset;
    struct { int nElem; LightBlock* data; } LightSources;

    // Points the inputs that have a registered name at their variables.
    GeoPrim_MVPInstanceFlag() {
        bool valid;
        mpRenderMethod = &rm_MVPInstanceFlag;
        mpcode = 0;
        MVMatrix.data = (const MATRIX4*)DynamicLoader::GetRegisteredVar(
            "EAGL::ViewPort::gpModelViewMatrix", valid);
        MVMatrix.nElem = 1;
        ViewMatrix.data =
            (const MATRIX4*)DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpViewMatrix", valid);
        ViewMatrix.nElem = 1;
        Texture.data = (TAR*)DynamicLoader::GetRegisteredVar("FlagTexture", valid);
        Texture.nElem = 1;
        GeoPrimState.data =
            (EAGL::GeoPrimState*)DynamicLoader::GetRegisteredVar("InstanceState", valid);
        GeoPrimState.nElem = 1;
        LightSources.data = (LightBlock*)DynamicLoader::GetRegisteredVar("FlagLightBlock", valid);
        LightSources.nElem = 1;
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

static char* MVPInstanceFlag_FieldNames[] = {
    "Parameters", "MVMatrix", "ViewMatrix", "Coordinates", "Normals", "UV", "Texture",
    "GeoPrimState", "GeomName_InstanceColour", "GeomName_UVOffset", "LightSources", 0
};
static int MVPInstanceFlag_FieldSizes[] = {
    sizeof(int[4]), sizeof(MATRIX4), sizeof(MATRIX4), sizeof(COORD3_s16), sizeof(COORD3_s16),
    sizeof(COORD2_s16), sizeof(TAR), sizeof(GeoPrimState), sizeof(COORD4), sizeof(COORD4),
    sizeof(LightBlock)
};

int GeoPrim_MVPInstanceFlag::gIdentifier;
void* GeoPrim_MVPInstanceFlag::gVolatileData[1];
void* GeoPrim_MVPInstanceFlag::gLastVolatileSource[1];
int GeoPrim_MVPInstanceFlag::gNumVolatiles = 0;
void* GeoPrim_MVPInstanceFlag::gNoUploadsConstantSize[1];
void* GeoPrim_MVPInstanceFlag::gNoUploadsVariableSize[1];
unsigned char GeoPrim_MVPInstanceFlag::gDefaultPCode[] = {TEXTURE_CHANGED, 0, nil, nil};

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPInstanceFlag(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[7].data;
    }
    Transform t1;
    t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
    Transform::Transpose(t1, t1);
    GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    Transform tnrm;
    tnrm.m = *(const MATRIX4*)pcodedata.pairs[1].data;
    Transform::Transpose(tnrm, tnrm);
    GXLoadNrmMtxImm(tnrm.m.m44, GX_PNMTX0);
    LightBlock* light = (LightBlock*)pcodedata.pairs[10].data;
    int lightnum = 0;
    int lightmask = 0;
    int currentlight = 1;
    Transform toviewspace;
    toviewspace.m = *(const MATRIX4*)pcodedata.pairs[2].data;
    toviewspace.m.m44[3][0] = 0.0f;
    toviewspace.m.m44[3][1] = 0.0f;
    toviewspace.m.m44[3][2] = 0.0f;
    toviewspace.m.m44[3][3] = 1.0f;
    GXSetNumChans(1);
    GXColor mat = {255, 255, 255, 255};
    GXSetChanMatColor(GX_COLOR0A0, mat);
    GXColor amb;
    amb.a = 255;
    amb.r = light->Colours[3].x * 255.0f;
    amb.g = light->Colours[3].y * 255.0f;
    amb.b = light->Colours[3].z * 255.0f;
    GXSetChanAmbColor(GX_COLOR0A0, amb);
    {
        GXLightObj lightobj;
        GXColor lightcol;
        if (light->Colours[lightnum].x != 0.0f || light->Colours[lightnum].y != 0.0f ||
            light->Colours[lightnum].z != 0.0f) {
            // These lights only have a direction, so put them very far away.
            const float BIGNUM = 1048576.0f;
            COORD4 viewspacedir;
            lightcol.a = 255;
            lightcol.r = light->Colours[lightnum].x * 255.0f;
            lightcol.g = light->Colours[lightnum].y * 255.0f;
            lightcol.b = light->Colours[lightnum].z * 255.0f;
            GXInitLightColor(&lightobj, lightcol);
            toviewspace.TransformPoint(light->Position[lightnum], viewspacedir);
            GXInitLightPos(&lightobj, viewspacedir.x * BIGNUM, viewspacedir.y * BIGNUM,
                           viewspacedir.z * BIGNUM);
            GXLoadLightObjImm(&lightobj, (GXLightID)currentlight);
            lightmask |= currentlight;
        }
        lightnum++;
        currentlight <<= 1;
    }
    {
        GXLightObj lightobj;
        GXColor lightcol;
        if (light->Colours[lightnum].x != 0.0f || light->Colours[lightnum].y != 0.0f ||
            light->Colours[lightnum].z != 0.0f) {
            // These lights only have a direction, so put them very far away.
            const float BIGNUM = 1048576.0f;
            COORD4 viewspacedir;
            lightcol.a = 255;
            lightcol.r = light->Colours[lightnum].x * 255.0f;
            lightcol.g = light->Colours[lightnum].y * 255.0f;
            lightcol.b = light->Colours[lightnum].z * 255.0f;
            GXInitLightColor(&lightobj, lightcol);
            toviewspace.TransformPoint(light->Position[lightnum], viewspacedir);
            GXInitLightPos(&lightobj, viewspacedir.x * BIGNUM, viewspacedir.y * BIGNUM,
                           viewspacedir.z * BIGNUM);
            GXLoadLightObjImm(&lightobj, (GXLightID)currentlight);
            lightmask |= currentlight;
        }
        lightnum++;
        currentlight <<= 1;
    }
    {
        GXLightObj lightobj;
        GXColor lightcol;
        if (light->Colours[lightnum].x != 0.0f || light->Colours[lightnum].y != 0.0f ||
            light->Colours[lightnum].z != 0.0f) {
            // These lights only have a direction, so put them very far away.
            const float BIGNUM = 1048576.0f;
            COORD4 viewspacedir;
            lightcol.a = 255;
            lightcol.r = light->Colours[lightnum].x * 255.0f;
            lightcol.g = light->Colours[lightnum].y * 255.0f;
            lightcol.b = light->Colours[lightnum].z * 255.0f;
            GXInitLightColor(&lightobj, lightcol);
            toviewspace.TransformPoint(light->Position[lightnum], viewspacedir);
            GXInitLightPos(&lightobj, viewspacedir.x * BIGNUM, viewspacedir.y * BIGNUM,
                           viewspacedir.z * BIGNUM);
            GXLoadLightObjImm(&lightobj, (GXLightID)currentlight);
            lightmask |= currentlight;
        }
        lightnum++;
        currentlight <<= 1;
    }
    GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, lightmask, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    {
        // This copy's own colour.
        GXColor colour;
        COORD4* c4colour = (COORD4*)pcodedata.pairs[8].data;
        colour.r = c4colour->x * 255.0f;
        colour.g = c4colour->y * 255.0f;
        colour.b = c4colour->z * 255.0f;
        colour.a = c4colour->w * 255.0f;
        GXSetChanMatColor(GX_COLOR0A0, colour);
    }
    RenderMethod::gCleanUpFunction = TARExtension::ResetTexCoordGens;
    if (pcodedata.textureChange[0])
        ((TAR*)pcodedata.pairs[6].data)->Use();
    {
        // Slide the texture by this draw's offset.
        Mtx mt;
        PSMTXTrans(mt, ((COORD4*)pcodedata.pairs[9].data)->x,
                   ((COORD4*)pcodedata.pairs[9].data)->y, 0.0f);
        GXLoadTexMtxImm(mt, GX_TEXMTX0, GX_MTX2x4);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                                     GX_PTIDENTITY);
    }
    staticdata.state->EXTENSION_OBJ.Use();
    if (!staticdata.implicitDisplayList)
        GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}

// Draws one primitive: works out what changed since the last one, describes the vertex
// data to GX and draws it.
static void RenderMVPInstanceFlag(GeoPrim* pGeoPrim) {
    static StaticData staticdata = {0};
    PCodeData pcodedata;
    pcodedata.identifier = &GeoPrim_MVPInstanceFlag::gIdentifier;
    pcodedata.defaultPCode = GeoPrim_MVPInstanceFlag::gDefaultPCode;
    pcodedata.numVolatiles = GeoPrim_MVPInstanceFlag::gNumVolatiles;
    pcodedata.lastVolatileSource = GeoPrim_MVPInstanceFlag::gLastVolatileSource;
    pcodedata.volatileData = GeoPrim_MVPInstanceFlag::gVolatileData;
    pcodedata.noUploadsConstantSize = GeoPrim_MVPInstanceFlag::gNoUploadsConstantSize;
    pcodedata.noUploadsVariableSize = GeoPrim_MVPInstanceFlag::gNoUploadsVariableSize;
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
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_POS, GCCC_POS_XYZ, GCCT_S16, 8);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_NRM, GCCC_NRM_XYZ, GCCT_S16, 14);
        GeoPrimStateExtension::SetAttributeFormat(0, GCA_VA_TEX0, GCCC_TEX_ST, GCCT_S16, 8);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                     GX_PTIDENTITY);
        TARExtension::SetNumTexGens(1);
        GXSetNumChans(0);
        staticdata.vertexFormat = Coordinates | Normals | UV0;
        staticdata.nVertComponents = 3;
        staticdata.implicitDisplayList = true;
        GeoPrimStateExtension::SetCurrentVertex(Coordinates | Normals | UV0, Custom);
    }
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[3].data,
                                           "ASSERT - Coordinate address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_POS, pcodedata.pairs[3].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[4].data,
                                           "ASSERT - Normal address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_NRM, pcodedata.pairs[4].data, sizeof(COORD3_s16));
    DeviceExtension::AssertValidMemAddress(pcodedata.pairs[5].data,
                                           "ASSERT - Texture0 UV address is out of bounds\n");
    RenderMethod::SetArray(GX_VA_TEX0, pcodedata.pairs[5].data, sizeof(COORD2_s16));
    CompBlock000MVPInstanceFlag(pcodedata, staticdata);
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

RenderMethod rm_MVPInstanceFlag(RenderMVPInstanceFlag, MVPInstanceFlag_FieldNames,
                                MVPInstanceFlag_FieldSizes,
                                "MVPInstanceFlag");
