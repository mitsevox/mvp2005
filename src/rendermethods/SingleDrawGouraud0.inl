// SingleDrawGouraud0.inl: the setup half of SingleDrawGouraud.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000SingleDrawGouraud(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[4].data;
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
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
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}
