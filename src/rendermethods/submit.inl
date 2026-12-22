// submit.inl: the end of the setup half of 24 render methods. It sends the primitive to the GPU,
// from its display list when it has one, or by writing the vertex indices out here. EA's files each
// had their own copy of this text; keeping it in one file is our choice, and so is the file's name.
    if (!pcodedata.handBuilt) {
        unsigned char* pDisplayList = pcodedata.pDisplayList;
        unsigned int displayListLen = pcodedata.displayListLen;
        DeviceExtension::AssertValidMemAddress(pDisplayList,
                                               "ASSERT - Display List address is out of bounds\n");
        if (pcodedata.useFastDisplayList)
            GXFastCallDisplayList(pDisplayList, displayListLen);
        else
            GXCallDisplayList(pDisplayList, displayListLen);
    } else {
        PrimitiveType primtype;
        staticdata.state->GetPrimitiveType(primtype);
        int num = *(int*)pcodedata.pairs[0].data;
        if (gpDisplayList) {
            // Draw as much as possible with one small list of 8-bit indices, moving the arrays on
            // after each call.
            int elemPerDisplayList = (gDisplayListSize - 3) / staticdata.nVertComponents;
            elemPerDisplayList = elemPerDisplayList / 12 * 12;
            GeoPrimStateExtension::SetCurrentVertex(staticdata.vertexFormat, Index8);
            if (*(int*)gpDisplayList == -1) {
                gpDisplayList[0] = primtype;
                *(unsigned short*)(gpDisplayList + 1) = elemPerDisplayList;
                unsigned char* ptr = gpDisplayList + 3;
                for (unsigned char i = 0; i < elemPerDisplayList; i++) {
                    for (int j = 0; j < staticdata.nVertComponents; j++)
                        *ptr++ = i;
                }
                while (ptr < gpDisplayList + gDisplayListSize)
                    *ptr++ = 0;
                DCStoreRange(gpDisplayList, gDisplayListSize);
            }
            unsigned int nbytes =
                (elemPerDisplayList * staticdata.nVertComponents + 3 + 31) / 32 * 32;
            bool fast = false;
            while (num >= elemPerDisplayList) {
                if (fast) {
                    GXFastCallDisplayList(gpDisplayList, nbytes);
                } else {
                    GXCallDisplayList(gpDisplayList, nbytes);
                    fast = true;
                }
                int inc = elemPerDisplayList;
                if (primtype == PT_TRIANGLESTRIP)
                    inc -= 2;
                RenderMethod::IncrementArrays(inc);
                num -= inc;
            }
            // The rest goes to the GPU directly, still with 8-bit indices.
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            GXWGFifo.u8 = primtype;
            GXWGFifo.u16 = num;
            unsigned int i;
            if (staticdata.nVertComponents == 4) {
                for (i = 0; i < num; i++)
                    GXWGFifo.u32 = i | i << 8 | i << 16 | i << 24;
            } else if (staticdata.nVertComponents == 3) {
                for (i = 0; i < num; i++) {
                    GXWGFifo.u16 = i | i << 8;
                    GXWGFifo.u8 = i;
                }
            } else if (staticdata.nVertComponents == 2) {
                for (i = 0; i < num; i++)
                    GXWGFifo.u16 = i | i << 8;
            } else if (staticdata.nVertComponents == 1) {
                for (i = 0; i < num; i++)
                    GXWGFifo.u8 = i;
            } else {
                for (i = 0; i < num; i++) {
                    for (int j = 0; j < staticdata.nVertComponents; j++)
                        GXWGFifo.u8 = i;
                }
            }
            num *= staticdata.nVertComponents;
            num += 3;
            // Fill the last 32 bytes with GX_NOPs.
            while (num & 31) {
                num++;
                GXWGFifo.u8 = 0;
            }
            GXEnd();
        } else {
            // No list to fill: write every index out, 16 bits each.
            GXBegin(GX_TRIANGLES, GX_VTXFMT0, 0);
            GXWGFifo.u8 = primtype;
            GXWGFifo.u16 = num;
            unsigned int i;
            if (staticdata.nVertComponents == 4) {
                for (i = 0; i < num; i++) {
                    GXWGFifo.u32 = i | i << 16;
                    GXWGFifo.u32 = i | i << 16;
                }
            } else if (staticdata.nVertComponents == 3) {
                for (i = 0; i < num; i++) {
                    GXWGFifo.u32 = i | i << 16;
                    GXWGFifo.u16 = i;
                }
            } else if (staticdata.nVertComponents == 2) {
                for (i = 0; i < num; i++)
                    GXWGFifo.u32 = i | i << 16;
            } else if (staticdata.nVertComponents == 1) {
                for (i = 0; i < num; i++)
                    GXWGFifo.u16 = i;
            } else {
                for (i = 0; i < num; i++) {
                    for (int j = 0; j < staticdata.nVertComponents; j++)
                        GXWGFifo.u16 = i;
                }
            }
            num *= 2 * staticdata.nVertComponents;
            num += 3;
            // Fill the last 32 bytes with GX_NOPs.
            while (num & 31) {
                num++;
                GXWGFifo.u8 = 0;
            }
            GXEnd();
        }
    }
