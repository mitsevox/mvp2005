// The two EA maps anchor the singledraw.o entry at SetUpGeoPrim. The end follows DrawTextured's
// state accessor and precedes the allocator callback that the Need for Speed Underground map names.
#include "eagl/singledraw.h"

#include "eagl/dlopen.h"
#include "eagl/model.h"
#include "eagl/printmessage.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include <dolphin/base/PPCArch.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/os/OSCache.h>
#include <string.h>

extern "C" {
extern int lbl_806AAB5C;
extern void* lbl_8062C660;
extern int lbl_8062C664;
extern EAGL::RenderMethod lbl_80693CFC;
extern EAGL::RenderMethod lbl_806AABD0;
}

namespace EAGL {

using EAGLInternal::EAGLFree;
using EAGLInternal::EAGLMalloc;

// A null array has never been allocated.
static inline void FreeDrawBuffer(void* ptr)
{
    if (ptr) {
        DrawBufferHeader* block = (DrawBufferHeader*)ptr - 1;
        EAGLFree(block, block->mSize + sizeof(*block));
    }
}

// Binds the vertex arrays and optional count parameter for one batch.
void DrawArray::SetUpGeoPrim(int batch)
{
    int first = batch * mBatchStep;
    lbl_806AAB5C = mVertexCount - first;
    if (lbl_806AAB5C > mBatchVertexLimit)
        lbl_806AAB5C = mBatchVertexLimit;

    SingleDrawVar* vars = (SingleDrawVar*)(mpGeoPrim + 1);
    for (int i = 0; i < mUserVarCount; ++i) {
        if (mUserVarData[i].mStride) {
            vars[i].mpData = (char*)mUserVarData[i].mpData + first * mUserVarData[i].mStride;
            if (mUserVarData[i].mCount == -1)
                vars[i].mCount = lbl_806AAB5C;
            else
                vars[i].mCount = mUserVarData[i].mCount;
        }
    }
    if (mParamIndex != -1) {
        vars[mParamIndex].mpData = &lbl_806AAB5C;
        vars[mParamIndex].mCount = 1;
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

    int size = mUserVarCount * sizeof(UserVarData);
    DrawBufferHeader* block = (DrawBufferHeader*)EAGLMalloc(size + sizeof(DrawBufferHeader), "mUserVarData");
    block->mSize = size;
    mUserVarData = (UserVarData*)(block + 1);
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
    case PT_SPRITE:
    case PT_QUADLIST:
    case PT_TRIANGLELIST:
    case PT_LINELIST:
    case PT_POINTLIST:
        mBatchOverlap = 0;
        break;
    case PT_TRIANGLESTRIP:
        mBatchOverlap = 2;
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
        SingleDrawVar* value = (SingleDrawVar*)(mpGeoPrim + 1) + index;
        if (stride == 0) {
            value->mpData = mUserVarData[index].mpData;
            value->mCount = 1;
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
            lbl_8062C660 = mpCommandBuffer;
            lbl_8062C664 = sizeof(*mpCommandBuffer);
        }
        for (int i = 0; i < mBatchCount; ++i) {
            SetUpGeoPrim(i);
            mpModel->Draw();
        }
        lbl_8062C660 = 0;
        lbl_8062C664 = 0;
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

// Single-draw primitives take their model-view matrix from the current viewport.
inline SingleDrawGeoPrim::SingleDrawGeoPrim(RenderMethod* method)
{
    bool exported;
    mpRenderMethod = method;
    mpcode = 0;
    mModelViewMatrix.mpData = DynamicLoader::SearchSymbol("EAGL::ViewPort::gpModelViewMatrix", exported);
    mModelViewMatrix.mCount = 1;
}

// Gives the colour buffer its render method and state.
DrawGouraud::DrawGouraud()
    : mpCoordinates(0), mpColours(0), mVertexCount(0), mPrimitive(PT_POINTLIST), mGeoPrim(&lbl_80693CFC)
{
}

// Releases both vertex streams before the draw state and model are destroyed.
DrawGouraud::~DrawGouraud()
{
    FreeDrawBuffer(mpCoordinates);
    FreeDrawBuffer(mpColours);
}

// Ends the current coloured vertex batch.
void DrawGouraud::InternalFlush()
{
    if (mVertexCount) {
        mDrawArray.Draw(mVertexCount);
        mVertexCount = 0;
    }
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
    : mpCoordinates(0), mpColours(0), mpTexCoords(0), mVertexCount(0), mPrimitive(PT_TRIANGLESTRIP),
      mGeoPrim(&lbl_806AABD0)
{
}

// Releases all three vertex streams before the draw state and model are destroyed.
DrawTextured::~DrawTextured()
{
    FreeDrawBuffer(mpCoordinates);
    FreeDrawBuffer(mpColours);
    FreeDrawBuffer(mpTexCoords);
}

// Ends the current textured vertex batch.
void DrawTextured::InternalFlush()
{
    if (mVertexCount) {
        mDrawArray.Draw(mVertexCount);
        mVertexCount = 0;
    }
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
