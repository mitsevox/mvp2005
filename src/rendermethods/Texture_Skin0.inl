// Texture_Skin0.inl: the setup half of Texture_Skin.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000Texture_Skin(PCodeData& pcodedata, StaticData& staticdata) {
    {
        // Blend the skeleton's matrices into the ones this primitive's vertices index.
        COORD4* weights = (COORD4*)pcodedata.pairs[2].data;
        int numweights = pcodedata.pairs[2].count;
        MATRIX4* matrixpalette = (MATRIX4*)pcodedata.pairs[1].data;
        MATRIX4* worldmatrix = (MATRIX4*)pcodedata.pairs[3].data;
        SkinGeneratePosMatrices(weights, numweights, matrixpalette, worldmatrix);
    }
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[8].data;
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
        ((TAR*)pcodedata.pairs[7].data)->Use();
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
