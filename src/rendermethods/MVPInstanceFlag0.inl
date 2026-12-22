// MVPInstanceFlag0.inl: the setup half of MVPInstanceFlag.cpp, which includes it.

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
