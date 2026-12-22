// MVPPlanarShadow0.inl: the setup half of MVPPlanarShadow.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPPlanarShadow(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[6].data;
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
        TARExtension::SetNumTexGens(0);
        TevStage stage0;
        stage0.SetTextureMapAndUVs(GX_TEXMAP_NULL, GX_TEXCOORD_NULL);
        stage0.SetColourIn(GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        stage0.SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        stage0.Use(0);
        // The whole shadow is one flat colour.
        GXColor amb = {255, 255, 255, 255};
        GXColor mat;
        mat.r = ((COORD4*)pcodedata.pairs[5].data)->x * 255.0f;
        mat.g = ((COORD4*)pcodedata.pairs[5].data)->y * 255.0f;
        mat.b = ((COORD4*)pcodedata.pairs[5].data)->z * 255.0f;
        mat.a = ((COORD4*)pcodedata.pairs[5].data)->w * 255.0f;
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetChanMatColor(GX_COLOR0A0, mat);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        // Nothing is drawn twice, so overlapping parts do not come out darker.
        staticdata.state->SetDepthTestMethod(DTM_LESS);
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
        {
            // Take the ground's depth from the reference triangle, so the shadow lies flat on it.
            Transform t;
            t.m = *(const MATRIX4*)pcodedata.pairs[2].data;
            Transform::Transpose(t, t);
            GXLoadPosMtxImm(t.m.m44, GX_PNMTX0);
            GXSetCurrentMtx(GX_PNMTX0);
            GeoPrimStateExtension::EnableCoPlanarZMode((COORD3*)pcodedata.pairs[4].data);
            RenderMethod::gCleanUpFunction = GeoPrimStateExtension::DisableCoPlanarZMode;
        }
        Transform t1;
        t1.m = *(const MATRIX4*)pcodedata.pairs[1].data;
        Transform::Transpose(t1, t1);
        GXLoadPosMtxImm(t1.m.m44, GX_PNMTX0);
        GXSetCurrentMtx(GX_PNMTX0);
    }
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}
