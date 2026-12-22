// rendermethod.h: EAGL's render methods, the drawing functions loaded primitives name, and the
// vertex arrays they draw from (libeaglSNz.a(rendermethod.o) in the FIFA 2005 and UEFA CL 04-05
// maps). The file name is ours. The layout is EA's, from the DWARF in the disc's libmatd.a
// (InstanceCrowd.o .debug offsets; all 25 objects agree). That DWARF leaves out member functions
// that are not inline, so the methods declared are the ones the matched code needs, under the
// names the reference maps give.
#ifndef EAGL_RENDERMETHOD_H
#define EAGL_RENDERMETHOD_H

#include "eagl/state.h"
#include <dolphin/gx/GXEnum.h>

namespace EAGL {

class GCBuffer;
struct GeoPrim;

// A named way to draw a primitive (0xFD4A). Each one links itself into a list when it is built;
// the device walks that list when it starts and when it is destroyed.
class RenderMethod {
public:
    void (*Draw)(GeoPrim* prim);           // 0x00
    const char* const* const mFieldNames; // 0x04
    const int* const mFieldSizes;          // 0x08
    char* mName;                           // 0x0C
    RenderMethod* mNext;                   // 0x10

    static void (*gCleanUpFunction)();
    // The vertex array GX was last given for each attribute, and its stride.
    static char* gVertexArrays[GCA_VA_MAX_ATTR];
    static unsigned char gVertexStrides[GCA_VA_MAX_ATTR];

    RenderMethod(void (*draw)(GeoPrim* prim), char** fieldNames, int* fieldSizes, char* name);
    static void IncrementArrays(int count);
    static void InsertUserDraw(void (*callBack)());
    static void SetVolatileBufferSize(unsigned int size);
    static unsigned int GetVolatileBufferHighWaterMark();
    static void ResetVolatileBufferHighWaterMark();
    static GCBuffer* GetCurrentVolatileBuffer();
    static void StartDataStuffing(void* dest, unsigned int numbytes);
    static void StuffData(const void* data, unsigned int numbytes);
    static void StopDataStuffing();
    static void SetArray(GXAttr attr, void* data, unsigned char stride);
};

} // namespace EAGL

namespace EAGLInternal {

// The most recently built render method, the head of the list.
extern EAGL::RenderMethod* gpRenderMethodList;

} // namespace EAGLInternal

#endif
