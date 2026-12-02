// rendermethod.cpp: libeaglSNz.a(rendermethod.o) in the FIFA 2005 and UEFA CL 04-05 maps; the
// file name is theirs. Render methods and the vertex arrays GX draws from. In progress: the
// empty static initializer (0x803DA43C) and its global constructor (0x803DA4C0) stay in asm.
#include "eagl/geoprim.h"
#include "eagl/rendermethod.h"
#include <dolphin/gx/GXGeometry.h>

using namespace EAGL;

// Moves one attribute's array on by count vertices and gives GX the new start.
static inline void AdvanceArray(GXAttr attr, int count) {
    RenderMethod::gVertexArrays[attr] += RenderMethod::gVertexStrides[attr] * count;
    GXSetArray(attr, RenderMethod::gVertexArrays[attr], RenderMethod::gVertexStrides[attr]);
}

// Steps every array the current vertex format uses past count vertices, so the next primitive
// draws from where the last one ended.
void RenderMethod::IncrementArrays(int count) {
    unsigned int format, dataType;
    GeoPrimStateExtension::GetCurrentVertex(format, dataType);

    if (format & Coordinates)
        AdvanceArray(GX_VA_POS, count);
    if (format & Normals)
        AdvanceArray(GX_VA_NRM, count);
    if (format & Colour0)
        AdvanceArray(GX_VA_CLR0, count);
    if (format & UV0)
        AdvanceArray(GX_VA_TEX0, count);
    if (format & (Colour1 | UV1 | UV2 | UV3 | UV4 | UV5 | UV6 | UV7)) {
        if (format & Colour1)
            AdvanceArray(GX_VA_CLR1, count);
        if (format & UV1)
            AdvanceArray(GX_VA_TEX1, count);
        if (format & UV2)
            AdvanceArray(GX_VA_TEX2, count);
        if (format & UV3)
            AdvanceArray(GX_VA_TEX3, count);
        if (format & UV4)
            AdvanceArray(GX_VA_TEX4, count);
        if (format & UV5)
            AdvanceArray(GX_VA_TEX5, count);
        if (format & UV6)
            AdvanceArray(GX_VA_TEX6, count);
        if (format & UV7)
            AdvanceArray(GX_VA_TEX7, count);
    }
}

// A render method, added to the head of the list.
RenderMethod::RenderMethod(void (*draw)(GeoPrim* prim), char** fieldNames, int* fieldSizes,
                           char* name)
    : Draw(draw), mFieldNames(fieldNames), mFieldSizes(fieldSizes), mName(name), mNext(0) {
    mNext = gpFirstRenderMethod;
    gpFirstRenderMethod = this;
}

// Gives GX an attribute's array and keeps it, so IncrementArrays can step it on.
void RenderMethod::SetArray(GXAttr attr, void* data, unsigned char stride) {
    GXSetArray(attr, data, stride);
    gVertexStrides[attr] = stride;
    gVertexArrays[attr] = (char*)data;
}

// The GameCube default accepts the primitive without modifying its commands.
bool GeoPrim::Optimize(int) {
    return true;
}
