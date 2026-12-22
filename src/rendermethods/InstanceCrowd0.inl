// InstanceCrowd0.inl: the setup half of InstanceCrowd.cpp, which includes it.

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
