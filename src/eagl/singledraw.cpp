// The two EA maps anchor the singledraw.o entry at SetUpGeoPrim. The end follows DrawTextured's
// state accessor and precedes the allocator callback that the Need for Speed Underground map names.
#include "eagl/singledraw.h"

#include "eagl/dlopen.h"
#include "eagl/model.h"
#include "eagl/pcode.h"
#include "eagl/printmessage.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include "eagl/viewport.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/os/OSCache.h>
#include <string.h>

// The display list being filled, and its size.
unsigned char* gpDisplayList = 0;
int gDisplayListSize = 0;

namespace EAGL {

using EAGLInternal::EAGLFree;
using EAGLInternal::EAGLMalloc;
using EAGLInternal::GeoPrimPair;

enum { SingleDrawCapacity = 192 };

// The Parameters input of the primitive being drawn. Its first number is the vertex count.
static int gDrawParameters[4];

// The payload size is stored immediately before the stream for FreeDrawBuffer.
static inline void* AllocateDrawBuffer(int size, const char* name)
{
    int* block = (int*)EAGLMalloc(size + sizeof(int), name);
    *block = size;
    return block + 1;
}

// A null array has never been allocated.
static inline void FreeDrawBuffer(void* ptr)
{
    if (ptr) {
        int* block = (int*)ptr;
        --block;
        EAGLFree(block, *block + sizeof(int));
    }
}

// Binds the vertex arrays and optional count parameter for one batch.
void DrawArray::SetUpGeoPrim(int batch)
{
    int first = batch * mBatchStep;
    gDrawParameters[0] = mVertexCount - first;
    if (gDrawParameters[0] > mBatchVertexLimit)
        gDrawParameters[0] = mBatchVertexLimit;

    GeoPrimPair* vars = (GeoPrimPair*)(mpGeoPrim + 1);
    for (int i = 0; i < mUserVarCount; ++i) {
        if (mUserVarData[i].mStride) {
            vars[i].data = (char*)mUserVarData[i].mpData + first * mUserVarData[i].mStride;
            if (mUserVarData[i].mCount == -1)
                vars[i].count = gDrawParameters[0];
            else
                vars[i].count = mUserVarData[i].mCount;
        }
    }
    if (mParamIndex != -1) {
        vars[mParamIndex].data = gDrawParameters;
        vars[mParamIndex].count = 1;
    }
}

// Keeps a model and a scratch display list ready for the next draw.
DrawArray::DrawArray()
{
    mPrimitiveType = PT_POINTLIST;
    mpGeoPrim = 0;
    mUserVarData = 0;
    mUserVarCount = 0;
    mBatchCount = 0;
    mLocked = 0;
    mVertexCount = 0;
    mVertexLimit = mBatchStep = mBatchVertexLimit = 0;
    mParamIndex = -1;
    mBatchOverlap = 0;
    mpModel = new DynamicModel;
    mpCommandBuffer = (CommandBuffer*)EAGLMalloc(sizeof(CommandBuffer), 0);
    mpCommandBuffer->mPrimitive = -1;
}

// Drops the per-variable bindings, the draw model and its temporary command storage.
DrawArray::~DrawArray()
{
    FreeDrawBuffer(mUserVarData);
    delete mpModel;
    EAGLFree(mpCommandBuffer, sizeof(*mpCommandBuffer));
}

// Reserves one client-array binding for each input the render method names.
bool DrawArray::SetGeoPrim(GeoPrim* prim)
{
    bool result = false;
    mpGeoPrim = prim;
    mpModel->AddGeoPrim(prim);
    mUserVarCount = 0;
    while (mpGeoPrim->mpRenderMethod->mFieldNames[mUserVarCount])
        ++mUserVarCount;

    mUserVarData =
        (UserVarData*)AllocateDrawBuffer(mUserVarCount * sizeof(UserVarData), "mUserVarData");
    if (mUserVarData) {
        for (int i = 0; i < mUserVarCount; ++i) {
            mUserVarData[i].mpData = 0;
            mUserVarData[i].mStride = 0;
            mUserVarData[i].mCount = -1;
        }
        result = true;
    }
    return result;
}

// Triangle strips repeat two vertices at batch boundaries to stay connected.
bool DrawArray::SetPrimitiveType(PrimitiveType type)
{
    bool result = false;
    switch (type) {
    case PT_POINTLIST:
        mBatchOverlap = 0;
        break;
    case PT_LINELIST:
        mBatchOverlap = 0;
        break;
    case PT_TRIANGLELIST:
        mBatchOverlap = 0;
        break;
    case PT_TRIANGLESTRIP:
        mBatchOverlap = 2;
        break;
    case PT_QUADLIST:
        mBatchOverlap = 0;
        break;
    case PT_SPRITE:
        mBatchOverlap = 0;
        break;
    case PT_TRIANGLEFAN:
        // A new batch would need both the fan's centre and its previous edge.
        mBatchOverlap = -1;
        break;
    default:
        mBatchOverlap = -1;
        break;
    }

    if (mBatchOverlap != -1) {
        mPrimitiveType = type;
        mBatchStep = 0xFFFF - mBatchOverlap;
        mVertexLimit = mBatchVertexLimit = mBatchStep + mBatchOverlap;
        result = true;
    }
    return result;
}

// Selects the input that receives the current batch's vertex count.
bool DrawArray::SetParamName(const char* name)
{
    int index = -1;
    for (int i = 0; i < mUserVarCount; ++i) {
        if (!strcmp(name, mpGeoPrim->mpRenderMethod->mFieldNames[i])) {
            index = i;
            break;
        }
    }
    mParamIndex = index;
    if (index != -1)
        return true;
    return false;
}

// Binds a user variable by its render-method field name.
bool DrawArray::SetVar(const char* name, void* data, int stride, int count)
{
    int index = -1;
    for (int i = 0; i < mUserVarCount; ++i) {
        if (!strcmp(name, mpGeoPrim->mpRenderMethod->mFieldNames[i])) {
            index = i;
            break;
        }
    }
    return SetVar(index, data, stride, count);
}

// A zero stride binds a single value. A nonzero stride advances the input between batches.
bool DrawArray::SetVar(int index, void* data, int stride, int count)
{
    bool result = false;
    if (index != -1) {
        if ((unsigned long)data & 3)
            PrintMessage(0, "DrawArray: User Var: %s is not aligned to %d-byte boundary!\n",
                         mpGeoPrim->mpRenderMethod->mFieldNames[index], 4);
        mUserVarData[index].mpData = data;
        mUserVarData[index].mStride = stride;
        GeoPrimPair* value = (GeoPrimPair*)(mpGeoPrim + 1) + index;
        if (stride == 0) {
            value->data = mUserVarData[index].mpData;
            value->count = 1;
        } else {
            mUserVarData[index].mCount = count;
        }
        result = true;
    }
    return result;
}

// The client can rewrite its arrays after GX finishes using them.
bool DrawArray::Lock()
{
    RenderContextExtension::WaitForDrawsToComplete();
    mLocked = 1;
    return true;
}

// Publishes the arrays written since Lock before GX reads them.
bool DrawArray::Unlock()
{
    if (mLocked) {
        for (int i = 0; i < mUserVarCount; ++i) {
            if (mUserVarData[i].mStride && mUserVarData[i].mCount > 0) {
                DCStoreRangeNoSync(mUserVarData[i].mpData,
                                   mpGeoPrim->mpRenderMethod->mFieldSizes[i] * mUserVarData[i].mCount);
            }
        }
        GXInvalidateVtxCache();
        PPCSync();
    }
    mLocked = 0;
    return true;
}

// Submits a batch at a time while the scratch display list is available to the render method.
bool DrawArray::Draw(int count)
{
    bool result = false;
    if (!mLocked) {
        mVertexCount = count;
        mBatchCount = (count - mBatchOverlap - 1) / mBatchStep + 1;
        if (mpCommandBuffer->mPrimitive == -1 ||
            *(unsigned char*)&mpCommandBuffer->mPrimitive == (unsigned char)mPrimitiveType) {
            gpDisplayList = (unsigned char*)mpCommandBuffer;
            gDisplayListSize = sizeof(*mpCommandBuffer);
        }
        for (int i = 0; i < mBatchCount; ++i) {
            SetUpGeoPrim(i);
            mpModel->Draw();
        }
        gpDisplayList = 0;
        gDisplayListSize = 0;
        result = true;
    }
    return result;
}

// Changes the transform used by the draw model.
bool DrawArray::SetLocalMatrix(MATRIX4& matrix)
{
    mpModel->SetModelMatrix(matrix);
    return true;
}

// Gives the colour buffer its render method and state.
DrawGouraud::DrawGouraud()
    : mpCoordinates(0), mpColours(0), mVertexCount(0), mPrimitive(PT_POINTLIST)
{
}

// Releases both vertex streams before the draw state and model are destroyed.
DrawGouraud::~DrawGouraud()
{
    FreeDrawBuffer(mpCoordinates);
    FreeDrawBuffer(mpColours);
}

// Allocates the vertex streams and binds the inputs used by the colour render method.
bool DrawGouraud::Init()
{
    mpCoordinates = (COORD3*)AllocateDrawBuffer(SingleDrawCapacity * sizeof(COORD3),
                                                "EAGL::SingleDraw Coord Buf");
    mpColours = (Colour*)AllocateDrawBuffer(SingleDrawCapacity * sizeof(Colour),
                                            "EAGL::SingleDraw Colour Buf");
    mState.SetPrimitiveType(mPrimitive);
    mDrawArray.SetGeoPrim(&mGeoPrim);
    mDrawArray.SetPrimitiveType(mPrimitive);
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Coordinates", mpCoordinates, sizeof(COORD3), -1);
    mDrawArray.SetVar("Colours", mpColours, sizeof(Colour), -1);
    mDrawArray.SetVar("Parameters", mParameters, 0, -1);
    mDrawArray.SetVar("State", &mState, 0, -1);
    mDrawArray.SetVar("MVMatrix", (MATRIX4*)ViewPort::gpModelViewProjectionMatrix, 0, -1);
    mVertexCount = 0;
    return true;
}

// Ends the current coloured vertex batch.
void DrawGouraud::InternalFlush()
{
    if (mVertexCount) {
        mDrawArray.Draw(mVertexCount);
        mVertexCount = 0;
    }
}

// A change in topology drains the previous batch before opening the streams for writes.
void DrawGouraud::Begin(PrimitiveType type)
{
    if (type != mPrimitive) {
        InternalFlush();
        mPrimitive = type;
        mDrawArray.SetPrimitiveType(mPrimitive);
        mState.SetPrimitiveType(mPrimitive);
    }
    mDrawArray.Lock();
}

// Closes the vertex stream and checks the strip queue once more.
void DrawGouraud::End()
{
    mDrawArray.Unlock();
    InternalFlush();
    if (mPrimitive == PT_TRIANGLESTRIP || mPrimitive == PT_LINESTRIP)
        InternalFlush();
}

// When a strip fills the queue, carry its last vertices into the next batch.
void DrawGouraud::AddVertex(const COORD3& coordinate, const Colour& colour)
{
    if (mVertexCount == SingleDrawCapacity) {
        mDrawArray.Unlock();
        InternalFlush();
        mDrawArray.Lock();
        switch (mPrimitive) {
        case PT_TRIANGLESTRIP:
            AddVertex(mpCoordinates[SingleDrawCapacity - 2], mpColours[SingleDrawCapacity - 2]);
            AddVertex(mpCoordinates[SingleDrawCapacity - 1], mpColours[SingleDrawCapacity - 1]);
            break;
        case PT_LINESTRIP:
            AddVertex(mpCoordinates[SingleDrawCapacity - 1], mpColours[SingleDrawCapacity - 1]);
            break;
        default:
            break;
        }
    }
    mpCoordinates[mVertexCount] = coordinate;
    mpColours[mVertexCount] = colour;
    ++mVertexCount;
}

// A state change must preserve the vertex topology chosen for the queue.
void DrawGouraud::SetState(GeoPrimState& state)
{
    mState = state;
    mState.SetPrimitiveType(mPrimitive);
}

// Gives callers the state they can change for subsequent vertices.
GeoPrimState* DrawGouraud::GetState()
{
    return &mState;
}

// Changes the transform used for queued coloured vertices.
void DrawGouraud::SetModelMatrix(MATRIX4& matrix)
{
    mDrawArray.mpModel->SetModelMatrix(matrix);
}

// Gives the texture buffers their render method and state.
DrawTextured::DrawTextured()
    : mpCoordinates(0), mpColours(0), mpTexCoords(0), mVertexCount(0), mPrimitive(PT_TRIANGLESTRIP)
{
}

// Releases all three vertex streams before the draw state and model are destroyed.
DrawTextured::~DrawTextured()
{
    FreeDrawBuffer(mpCoordinates);
    FreeDrawBuffer(mpColours);
    FreeDrawBuffer(mpTexCoords);
}

// Allocates the vertex streams and binds the inputs used by the textured render method.
bool DrawTextured::Init()
{
    mpCoordinates = (COORD3*)AllocateDrawBuffer(SingleDrawCapacity * sizeof(COORD3),
                                                "EAGL::SingleDraw Coord  Buf");
    mpColours = (Colour*)AllocateDrawBuffer(SingleDrawCapacity * sizeof(Colour),
                                            "EAGL::SingleDraw Colour Buf");
    mpTexCoords = (COORD2*)AllocateDrawBuffer(SingleDrawCapacity * sizeof(COORD2),
                                               "EAGL::SingleDraw UV     Buf");
    mState.SetPrimitiveType(mPrimitive);
    mDrawArray.SetGeoPrim(&mGeoPrim);
    mDrawArray.SetPrimitiveType(mPrimitive);
    mDrawArray.SetParamName("Parameters");
    mDrawArray.SetVar("Coordinates", mpCoordinates, sizeof(COORD3), -1);
    mDrawArray.SetVar("Colours", mpColours, sizeof(Colour), -1);
    mDrawArray.SetVar("UV", mpTexCoords, sizeof(COORD2), -1);
    mDrawArray.SetVar("Texture", 0, 0, -1);
    mDrawArray.SetVar("Parameters", mParameters, 0, -1);
    mDrawArray.SetVar("State", &mState, 0, -1);
    mDrawArray.SetVar("MVMatrix", (MATRIX4*)ViewPort::gpModelViewProjectionMatrix, 0, -1);
    mVertexCount = 0;
    return true;
}

// Ends the current textured vertex batch.
void DrawTextured::InternalFlush()
{
    if (mVertexCount) {
        mDrawArray.Draw(mVertexCount);
        mVertexCount = 0;
    }
}

// A change in topology drains the previous batch before opening the streams for writes.
void DrawTextured::Begin(PrimitiveType type)
{
    if (type != mPrimitive) {
        InternalFlush();
        mPrimitive = type;
        mDrawArray.SetPrimitiveType(mPrimitive);
        mState.SetPrimitiveType(mPrimitive);
    }
    mDrawArray.Lock();
}

// Closes the vertex stream and checks the strip queue once more.
void DrawTextured::End()
{
    mDrawArray.Unlock();
    InternalFlush();
    if (mPrimitive == PT_TRIANGLESTRIP || mPrimitive == PT_LINESTRIP)
        InternalFlush();
}

// Carry the strip's last vertices and their texture coordinates into the next batch.
void DrawTextured::AddVertex(const COORD3& coordinate, const Colour& colour, const COORD2& uv)
{
    if (mVertexCount == SingleDrawCapacity) {
        mDrawArray.Unlock();
        InternalFlush();
        mDrawArray.Lock();
        switch (mPrimitive) {
        case PT_TRIANGLESTRIP:
            AddVertex(mpCoordinates[SingleDrawCapacity - 2], mpColours[SingleDrawCapacity - 2],
                      mpTexCoords[SingleDrawCapacity - 2]);
            AddVertex(mpCoordinates[SingleDrawCapacity - 1], mpColours[SingleDrawCapacity - 1],
                      mpTexCoords[SingleDrawCapacity - 1]);
            break;
        case PT_LINESTRIP:
            AddVertex(mpCoordinates[SingleDrawCapacity - 1], mpColours[SingleDrawCapacity - 1],
                      mpTexCoords[SingleDrawCapacity - 1]);
            break;
        default:
            break;
        }
    }
    mpCoordinates[mVertexCount] = coordinate;
    mpColours[mVertexCount] = colour;
    mpTexCoords[mVertexCount] = uv;
    ++mVertexCount;
}

// Gives callers the state they can change for subsequent vertices.
GeoPrimState* DrawTextured::GetState()
{
    return &mState;
}

// Queued vertices keep the previous texture until they have been submitted.
void DrawTextured::SetTexture(TAR* texture)
{
    InternalFlush();
    mDrawArray.SetVar("Texture", texture, 0, -1);
}

} // namespace EAGL
