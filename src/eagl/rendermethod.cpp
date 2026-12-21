// rendermethod.cpp: libeaglSNz.a(rendermethod.o) in the FIFA 2005 and UEFA CL 04-05 maps; the
// file name is theirs. Render methods and the vertex arrays GX draws from. In progress: every
// function is here; 0x24 bytes of .data at 0x806279CC, before the vertex arrays, are not explained.
#include "eagl/geoprim.h"
#include "eagl/printmessage.h"
#include "eagl/profiler.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include <dolphin/gx/GXGeometry.h>

using namespace EAGL;
using namespace EAGLInternal;

int* GeoPrim::gLastIdentifier = 0;
int GeoPrim::gLastCompBlockIdx = -1;
void (*RenderMethod::gCleanUpFunction)() = 0;

// What the profiler charges drawing time to.
InternalProfilerRegion ProfilePolySubmission("Poly Submission", 0);
InternalProfilerRegion ProfileStateChanges("State Changes", 0);
InternalProfilerRegion ProfileSkinning("Skinning", 0);
InternalProfilerRegion ProfileMemoryFlushing("Memory Flushing", 0);
InternalProfilerRegion ProfileUseTexture("Use Texture", 0);
InternalProfilerRegion ProfileDrawSetup("Draw Setup", 0);
InternalProfilerRegion ProfileMemCopies("Mem Copies", 0);
InternalProfilerRegion ProfileDeferredDraws("Deferred Draws", 0);

char* RenderMethod::gVertexArrays[GCA_VA_MAX_ATTR] = {0};
unsigned char RenderMethod::gVertexStrides[GCA_VA_MAX_ATTR] = {0};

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

// The calls games made on RenderMethod before EAGL 4.09. Each one says it is on its way out.
void RenderMethod::InsertUserDraw(void (*callBack)()) {
    EAGL_DEPRECATED("RenderMethod::InsertUserDraw", "4.09.00", "nothing (no longer supported)");
}

void RenderMethod::SetVolatileBufferSize(unsigned int size) {
    EAGL_DEPRECATED("RenderMethod::SetVolatileBufferSize", "4.09.00",
                    "RenderContextExtension::SetVolatileBufferSize");
    RenderContextExtension::SetVolatileBufferSize(size);
}

unsigned int RenderMethod::GetVolatileBufferHighWaterMark() {
    EAGL_DEPRECATED("RenderMethod::GetVolatileBufferHighWaterMark", "4.09.00",
                    "RenderContextExtension::GetVolatileBufferHighWaterMark");
    return RenderContextExtension::GetVolatileBufferHighWaterMark();
}

void RenderMethod::ResetVolatileBufferHighWaterMark() {
    EAGL_DEPRECATED("RenderMethod::ResetVolatileBufferHighWaterMark", "4.09.00",
                    "RenderContextExtension::ResetVolatileBufferHighWaterMark");
    RenderContextExtension::ResetVolatileBufferHighWaterMark();
}

GCBuffer* RenderMethod::GetCurrentVolatileBuffer() {
    EAGL_DEPRECATED("RenderMethod::GetCurrentVolatileBuffer", "4.09.00",
                    "RenderContextExtension::GetCurrentVolatileBuffer");
    return RenderContextExtension::GetCurrentVolatileBuffer();
}

void RenderMethod::StartDataStuffing(void* dest, unsigned int numbytes) {
    EAGL_DEPRECATED("RenderMethod::StartDataStuffing", "4.09.00",
                    "RenderContextExtension::StartDataStuffing(void *dest, unsigned int numbytes)");
    RenderContextExtension::StartDataStuffing(dest, numbytes);
}

void RenderMethod::StuffData(const void* data, unsigned int numbytes) {
    EAGL_DEPRECATED("RenderMethod::StuffData", "4.09.00", "RenderContextExtension::StuffData");
    RenderContextExtension::StuffData(data, numbytes);
}

void RenderMethod::StopDataStuffing() {
    EAGL_DEPRECATED("RenderMethod::StopDataStuffing", "4.09.00",
                    "RenderContextExtension::StopDataStuffing");
    RenderContextExtension::StopDataStuffing();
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
