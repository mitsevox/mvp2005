// singledraw.o is named in the FIFA 2005 and UEFA maps. The Draw classes are in progress.
// The maps name their methods, and the retail constructors and draw paths establish the fields.
#ifndef EAGL_SINGLEDRAW_H
#define EAGL_SINGLEDRAW_H

#include "eagl/geoprim.h"
#include "eagl/state.h"
#include "realcore/realmath.h"

// The display list the next render method fills, and its size.
extern unsigned char* gpDisplayList;
extern int gDisplayListSize;

namespace EAGL {

class DynamicModel;
class TAR;

// Vertex buffers and variable bindings carry their payload size before the first entry.
struct DrawBufferHeader {
    int mSize;
};

// The argument records immediately following the GeoPrim header for a single draw.
struct SingleDrawVar {
    int mCount;
    void* mpData;
};

// The two render inputs common to the single-draw primitives.
struct SingleDrawGeoPrim : GeoPrim {
    SingleDrawGeoPrim(RenderMethod* method);

    SingleDrawVar mParameters;
    SingleDrawVar mModelViewMatrix;
};

// Draws one geometry primitive over a set of vertex arrays, breaking large submissions into batches.
class DrawArray {
public:
    DrawArray();
    ~DrawArray();
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    bool SetGeoPrim(GeoPrim* prim);
    bool SetPrimitiveType(PrimitiveType type);
    bool SetParamName(const char* name);
    bool SetVar(const char* name, void* data, int stride, int count);
    bool SetVar(int index, void* data, int stride, int count);
    bool Lock();
    bool Unlock();
    bool Draw(int count);
    bool SetLocalMatrix(MATRIX4& matrix);

private:
    friend class DrawGouraud;
    friend class DynamicModel;

    struct UserVarData {
        void* mpData;
        int mStride;
        int mCount;
    };

    struct CommandBuffer {
        int mPrimitive;
        unsigned char mCommands[0x100];
    };

    void SetUpGeoPrim(int batch);

    PrimitiveType mPrimitiveType;    // 0x00
    DynamicModel* mpModel;           // 0x04
    GeoPrim* mpGeoPrim;              // 0x08
    UserVarData* mUserVarData;       // 0x0C
    int mUserVarCount;               // 0x10
    int mBatchCount;                 // 0x14
    int mLocked;                     // 0x18
    int mVertexCount;                // 0x1C
    int mBatchVertexLimit;           // 0x20
    int mBatchStep;                  // 0x24
    int mVertexLimit;                // 0x28
    int mParamIndex;                 // 0x2C
    int mBatchOverlap;               // 0x30
    int mModelVertexCount;          // 0x34
    CommandBuffer* mpCommandBuffer;  // 0x38
};

// Queues coloured vertices for a Gouraud-shaded draw.
class DrawGouraud {
public:
    DrawGouraud();
    ~DrawGouraud();
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    bool Init();
    void Begin(PrimitiveType type);
    void End();
    void AddVertex(const COORD3& coordinate, const Colour& colour);
    // The same for a position with its w set, which the draw ignores.
    void AddVertex(const COORD4& coordinate, const Colour& colour) {
        AddVertex((const COORD3&)coordinate, colour);
    }
    void InternalFlush();
    void Flush() { InternalFlush(); }
    void SetState(GeoPrimState& state);
    GeoPrimState* GetState();
    void SetModelMatrix(MATRIX4& matrix);

private:
    COORD3* mpCoordinates;       // 0x00
    Colour* mpColours;           // 0x04
    int mVertexCount;            // 0x08
    DrawArray mDrawArray;        // 0x0C
    PrimitiveType mPrimitive;    // 0x48
    SingleDrawGeoPrim mGeoPrim;   // 0x4C
    SingleDrawVar mArgs[3];       // 0x64
    GeoPrimState mState;         // 0x7C
    char mParameters[0x10];      // 0xB8: initial Parameters binding, contents unknown
};

// Queues coloured vertices and texture coordinates for a textured draw.
class DrawTextured {
public:
    DrawTextured();
    ~DrawTextured();
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* ptr, unsigned int size) { EAGLInternal::EAGLFree(ptr, size); }

    bool Init();
    void Begin(PrimitiveType type);
    void End();
    void AddVertex(const COORD3& coordinate, const Colour& colour, const COORD2& uv);
    void InternalFlush();
    GeoPrimState* GetState();
    void SetTexture(TAR* texture);

private:
    COORD3* mpCoordinates;       // 0x00
    Colour* mpColours;           // 0x04
    COORD2* mpTexCoords;         // 0x08
    int mVertexCount;            // 0x0C
    DrawArray mDrawArray;        // 0x10
    PrimitiveType mPrimitive;    // 0x4C
    SingleDrawGeoPrim mGeoPrim;   // 0x50
    SingleDrawVar mArgs[5];       // 0x68
    GeoPrimState mState;         // 0x90
    char mParameters[0x10];      // 0xCC: initial Parameters binding, contents unknown
};

} // namespace EAGL

#endif
