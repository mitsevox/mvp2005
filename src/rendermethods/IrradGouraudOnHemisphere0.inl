// IrradGouraudOnHemisphere0.inl: the setup half of IrradGouraudOnHemisphere.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000IrradGouraudOnHemisphere(PCodeData& pcodedata, StaticData& staticdata) {
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[5].data;
        Transform t1;
        t1.BuildIdentity();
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
    int vertNum;
    int numVertices = ((int*)pcodedata.pairs[0].data)[1];
    Mtx modelMatrix;
    PSMTXCopy((MtxPtr)pcodedata.pairs[1].data, modelMatrix);
    modelMatrix[0][3] = 0.0f;
    modelMatrix[1][3] = 0.0f;
    modelMatrix[2][3] = 0.0f;
    RenderContextExtension::StartDataStuffing(
        GeoPrim_IrradGouraudOnHemisphere::gNoUploadsVariableSize[0],
        ((int*)pcodedata.pairs[0].data)[1] * sizeof(Colour));
    for (vertNum = 0; vertNum < numVertices; vertNum++) {
        // Evaluate the light's ten coefficients at this vertex's normal.
        Vec worldNormal;
        PSMTXMultVec(modelMatrix, (Vec*)&((COORD4*)pcodedata.pairs[4].data)[vertNum], &worldNormal);
        float& x = worldNormal.x;
        float& y = worldNormal.y;
        float& z = worldNormal.z;
        float xx = x * x;
        float yy = y * y;
        float zz = z * z;
        float xy = x * y;
        float xz = x * z;
        float yz = y * z;
        float lightx = ((COORD4*)pcodedata.pairs[2].data)[0].x +
                       ((COORD4*)pcodedata.pairs[2].data)[1].x * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].x * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].x * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].x * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].x * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].x * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].x * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].x * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].x * z;
        float lighty = ((COORD4*)pcodedata.pairs[2].data)[0].y +
                       ((COORD4*)pcodedata.pairs[2].data)[1].y * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].y * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].y * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].y * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].y * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].y * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].y * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].y * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].y * z;
        float lightz = ((COORD4*)pcodedata.pairs[2].data)[0].z +
                       ((COORD4*)pcodedata.pairs[2].data)[1].z * xx +
                       ((COORD4*)pcodedata.pairs[2].data)[2].z * yy +
                       ((COORD4*)pcodedata.pairs[2].data)[3].z * zz +
                       ((COORD4*)pcodedata.pairs[2].data)[4].z * xy +
                       ((COORD4*)pcodedata.pairs[2].data)[5].z * xz +
                       ((COORD4*)pcodedata.pairs[2].data)[6].z * yz +
                       ((COORD4*)pcodedata.pairs[2].data)[7].z * x +
                       ((COORD4*)pcodedata.pairs[2].data)[8].z * y +
                       ((COORD4*)pcodedata.pairs[2].data)[9].z * z;
        if (lightx < 0.0f)
            lightx = 0.0f;
        else if (lightx > 1.0f)
            lightx = 1.0f;
        if (lighty < 0.0f)
            lighty = 0.0f;
        else if (lighty > 1.0f)
            lighty = 1.0f;
        if (lightz < 0.0f)
            lightz = 0.0f;
        else if (lightz > 1.0f)
            lightz = 1.0f;
        Colour colour = ((int)(lightx * 255.0f) << 24) + ((int)(lighty * 255.0f) << 16) +
                        ((int)(lightz * 255.0f) << 8) + 255;
        RenderContextExtension::StuffData(&colour, sizeof(Colour));
    }
    RenderContextExtension::StopDataStuffing();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}
