// MVPLitTextureEnvIrradEnvmap_Skin0.inl: the setup half of MVPLitTextureEnvIrradEnvmap_Skin.cpp, which includes it.

// Sets up the GPU for the draw and sends the primitive.
static void CompBlock000MVPLitTextureEnvIrradEnvmap_Skin(PCodeData& pcodedata,
                                                         StaticData& staticdata) {
    {
        // Blend the skeleton's matrices into the ones this primitive's vertices index.
        COORD4* weights = (COORD4*)pcodedata.pairs[2].data;
        int numweights = pcodedata.pairs[2].count;
        MATRIX4* matrixpalette = (MATRIX4*)pcodedata.pairs[1].data;
        MATRIX4* worldmatrix = (MATRIX4*)pcodedata.pairs[3].data;
        SkinGeneratePosNormalAndNormTexMapMatrices(weights, numweights, matrixpalette, worldmatrix);
    }
    if (pcodedata.firstPacket) {
        staticdata.state = (GeoPrimState*)pcodedata.pairs[13].data;
        GXColor amb;
        TevStage::GetTevStage(0).SetKAlphaSel(GX_TEV_KASEL_1);
        TevStage::GetTevStage(0).SetColourIn(GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
        TevStage::GetTevStage(0).SetAlphaIn(GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_ZERO);
        {
            // The second stage lights the first one with the sphere map, looked up by the vertex
            // normal.
            TAR* spheremap = (TAR*)pcodedata.pairs[9].data;
            spheremap->SetClampMode(CM_CLAMP);
            TARExtension::SetNumTexGens(2);
            TARExtension::SetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0, GX_TRUE,
                                         GX_PTTEXMTX0);
            TevStage::SetNumActiveStages(2);
            TevStage::GetTevStage(1).SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                                 GX_TEVPREV);
            TevStage::GetTevStage(1).SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
            TevStage::GetTevStage(1).SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            if (pcodedata.textureChange[1])
                ((TAR*)pcodedata.pairs[9].data)->EXTENSION_OBJ.Use(GX_TEXMAP1, 1);
        }
        {
            // Turn a normal into a place on the sphere map: half its size around the middle, then
            // this map's part of the texture.
            Mtx ms;
            Mtx mt;
            Mtx scaleoffset;
            scaleoffset[0][0] = ((COORD4*)pcodedata.pairs[14].data)->x;
            scaleoffset[0][1] = 0.0f;
            scaleoffset[0][2] = 0.0f;
            scaleoffset[0][3] = ((COORD4*)pcodedata.pairs[14].data)->z;
            scaleoffset[1][0] = 0.0f;
            scaleoffset[1][1] = ((COORD4*)pcodedata.pairs[14].data)->y;
            scaleoffset[1][2] = 0.0f;
            scaleoffset[1][3] = ((COORD4*)pcodedata.pairs[14].data)->w;
            scaleoffset[2][0] = 0.0f;
            scaleoffset[2][1] = 0.0f;
            scaleoffset[2][2] = 1.0f;
            scaleoffset[2][3] = 0.0f;
            PSMTXScale(ms, 0.5f, -0.5f, 0.0f);
            PSMTXTrans(mt, 0.5f, 0.5f, 1.0f);
            PSMTXConcat(scaleoffset, mt, mt);
            PSMTXConcat(mt, ms, mt);
            GXLoadTexMtxImm(mt, GX_PTTEXMTX0, GX_MTX3x4);
        }
        {
            // The third stage adds the environment map's reflection, as strong as its colour's
            // alpha.
            TAR* spheremap = (TAR*)pcodedata.pairs[10].data;
            COORD4* EnvMapScale = (COORD4*)pcodedata.pairs[11].data;
            spheremap->SetClampMode(CM_CLAMP);
            TARExtension::SetNumTexGens(3);
            TARExtension::SetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX1, GX_TRUE,
                                         GX_PTTEXMTX1);
            GXColor colour;
            colour.a = EnvMapScale->w * 255.0f;
            GXSetTevKColor(GX_KCOLOR0, colour);
            TevStage::SetNumActiveStages(3);
            TevStage::GetTevStage(2).SetKColourSel(GX_TEV_KCSEL_K0_A);
            TevStage::GetTevStage(2).SetColourOp(GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                                 GX_TEVPREV);
            TevStage::GetTevStage(2).SetColourIn(GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
            TevStage::GetTevStage(2).SetAlphaIn(GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
            if (pcodedata.textureChange[2])
                ((TAR*)pcodedata.pairs[10].data)->EXTENSION_OBJ.Use(GX_TEXMAP2, 2);
        }
        {
            Mtx spheremtx;
            spheremtx[0][0] = 0.5f;
            spheremtx[0][1] = 0.0f;
            spheremtx[0][2] = 0.0f;
            spheremtx[0][3] = 0.5f;
            spheremtx[1][0] = 0.0f;
            spheremtx[1][1] = -0.5f;
            spheremtx[1][2] = 0.0f;
            spheremtx[1][3] = 0.5f;
            spheremtx[2][0] = 0.0f;
            spheremtx[2][1] = 0.0f;
            spheremtx[2][2] = 0.0f;
            spheremtx[2][3] = 1.0f;
            GXLoadTexMtxImm(spheremtx, GX_PTTEXMTX1, GX_MTX3x4);
        }
        // The scene's overall light. A see-through one is applied to the vertex alpha as well.
        amb.r = ((COORD4*)pcodedata.pairs[12].data)->x * 255.0f;
        amb.g = ((COORD4*)pcodedata.pairs[12].data)->y * 255.0f;
        amb.b = ((COORD4*)pcodedata.pairs[12].data)->z * 255.0f;
        amb.a = ((COORD4*)pcodedata.pairs[12].data)->w * 255.0f;
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        if (amb.a == 255) {
            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        } else {
            GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        }
        staticdata.state->EXTENSION_OBJ.Use();
        if (!staticdata.implicitDisplayList)
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index16);
    }
    if (pcodedata.textureChange[0])
        ((TAR*)pcodedata.pairs[8].data)->Use();
    TevStage::SetHardware();
    #include "rendermethods/submit.inl"
}
