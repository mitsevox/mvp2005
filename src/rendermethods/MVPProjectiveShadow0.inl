// MVPProjectiveShadow0.inl: the setup half of MVPProjectiveShadow.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPProjectiveShadow(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[7].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
        Transform tnrm;
        tnrm.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(tnrm, tnrm);
        GXLoadNrmMtxImm(tnrm.m.m44, GX_PNMTX0);
        // Project the shadow texture from the vertex positions.
        Transform texture1;
        texture1.m = *(const MATRIX4*)pcodedata.pairs[2].data;
        Transform::Transpose(texture1, texture1);
        GXLoadTexMtxImm(texture1.m.m44, GX_TEXMTX0, GX_MTX3x4);
        TARExtension::SetNumTexGens(2);
        TARExtension::SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE,
                                     GX_PTIDENTITY);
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
    if (pcodedata.textureChange[0])
        ((TAR*)GeoPrim_MVPProjectiveShadow::gVolatileData[0])->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}
