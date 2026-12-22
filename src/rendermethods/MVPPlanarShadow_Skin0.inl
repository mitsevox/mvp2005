// MVPPlanarShadow_Skin0.inl: the setup half of MVPPlanarShadow_Skin.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPPlanarShadow_Skin(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[9].data;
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
        mat.r = ((COORD4*)pcodedata.pairs[8].data)->x * 255.0f;
        mat.g = ((COORD4*)pcodedata.pairs[8].data)->y * 255.0f;
        mat.b = ((COORD4*)pcodedata.pairs[8].data)->z * 255.0f;
        mat.a = ((COORD4*)pcodedata.pairs[8].data)->w * 255.0f;
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetChanMatColor(GX_COLOR0A0, mat);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
        {
            // Take the ground's depth from the reference triangle, so the shadow lies flat on it.
            Transform t;
            t.m = *(const MATRIX4*)pcodedata.pairs[4].data;
            Transform::Transpose(t, t);
            GXLoadPosMtxImm(t.m.m44, GX_PNMTX0);
            GXSetCurrentMtx(GX_PNMTX0);
            GeoPrimStateExtension::EnableCoPlanarZMode((COORD3*)pcodedata.pairs[7].data);
            RenderMethod::gCleanUpFunction = GeoPrimStateExtension::DisableCoPlanarZMode;
        }
    }
    {
        // Blend the skeleton's matrices into the ones this primitive's vertices index.
        COORD4* weights = (COORD4*)pcodedata.pairs[2].data;
        int numweights = pcodedata.pairs[2].count;
        MATRIX4* matrixpalette = (MATRIX4*)pcodedata.pairs[1].data;
        MATRIX4* worldmatrix = (MATRIX4*)pcodedata.pairs[3].data;
        SkinGeneratePosMatrices(weights, numweights, matrixpalette, worldmatrix);
    }
    TevStage::SetHardware();
    unsigned char* pDisplayList = pcodedata.pDisplayList;
    unsigned int displayListLen = pcodedata.displayListLen;
    DeviceExtension::AssertValidMemAddress(pDisplayList,
                                           "ASSERT - Display List address is out of bounds\n");
    if (pcodedata.useFastDisplayList)
        GXFastCallDisplayList(pDisplayList, displayListLen);
    else
        GXCallDisplayList(pDisplayList, displayListLen);
}
