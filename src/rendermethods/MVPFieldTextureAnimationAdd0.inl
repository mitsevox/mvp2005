// MVPFieldTextureAnimationAdd0.inl: the setup half of MVPFieldTextureAnimationAdd.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPFieldTextureAnimationAdd(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[7].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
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
    }
    if (pcodedata.textureChange[0])
        ((TAR*)pcodedata.pairs[5].data)->Use();
    {
        // Slide the texture by this draw's offset.
        Mtx mt;
        PSMTXTrans(mt, ((COORD4*)pcodedata.pairs[6].data)->x,
                   ((COORD4*)pcodedata.pairs[6].data)->y, 0.0f);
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
