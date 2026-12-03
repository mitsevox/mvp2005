// libeaglSNz.a(model.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The start is provisional at the SetTextures fingerprint. The ctor-table entry ends the unit.
#include "eagl/model.h"

#include "eagl/geoprim.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include "eagl/singledraw.h"
#include "eagl/viewport.h"
#include <dolphin/mtx.h>
#include <string.h>

using namespace EAGL;

// Default logging level for loaded models.
VerbosityControl Model::sVerbosityControl(4);

// An empty model starts at the local origin with an identity transform.
DynamicModel::DynamicModel() {
    mUnk40 = 0;
    mCapacity = 0;
    mCount = 0;
    mGeoPrims = 0;
    mDrawArrays = 0;
    mMatrix.m[0] = 1.0f;
    mMatrix.m[1] = 0.0f;
    mMatrix.m[2] = 0.0f;
    mMatrix.m[3] = 0.0f;
    mMatrix.m[4] = 0.0f;
    mMatrix.m[5] = 1.0f;
    mMatrix.m[6] = 0.0f;
    mMatrix.m[7] = 0.0f;
    mMatrix.m[8] = 0.0f;
    mMatrix.m[9] = 0.0f;
    mMatrix.m[10] = 1.0f;
    mMatrix.m[11] = 0.0f;
    mMatrix.m[12] = 0.0f;
    mMatrix.m[13] = 0.0f;
    mMatrix.m[14] = 0.0f;
    mMatrix.m[15] = 1.0f;
}

// Appends a primitive and returns its slot index. Draw arrays share the same slots.
int DynamicModel::AddGeoPrim(GeoPrim* prim) {
    if (mCount >= mCapacity) {
        int oldCapacity = mCapacity;
        mCapacity = oldCapacity < 16 ? 16 : oldCapacity * 2;

        GeoPrim** prims = (GeoPrim**)EAGLInternal::EAGLMalloc(mCapacity * sizeof(*prims),
                                                            "Dynamic Model Geoprim list");
        for (int i = 0; i < mCount; i++)
            prims[i] = mGeoPrims[i];
        if (mGeoPrims)
            EAGLInternal::EAGLFree(mGeoPrims, oldCapacity * sizeof(*mGeoPrims));
        mGeoPrims = prims;

        DrawArray** arrays = (DrawArray**)EAGLInternal::EAGLMalloc(mCapacity * sizeof(*arrays),
                                                                 "Dynamic Model Draw Array list");
        memset(arrays, 0, mCapacity * sizeof(*arrays));
        for (int i = 0; i < mCount; i++)
            arrays[i] = mDrawArrays[i];
        if (mDrawArrays)
            EAGLInternal::EAGLFree(mDrawArrays, oldCapacity * sizeof(*mDrawArrays));
        mDrawArrays = arrays;
    }
    mGeoPrims[mCount++] = prim;
    return mCount - 1;
}

// Draws each populated slot with the model's transform, then releases transient render state.
void DynamicModel::Draw() {
    gModelMatrix = mMatrix;
    PSMTX44Concat(gModelMatrix.m44, gViewProjectionMatrix.m44, gModelViewProjectionMatrix.m44);
    PSMTX44Concat(gModelMatrix.m44, gViewMatrix.m44, gModelViewMatrix.m44);
    EAGLInternal::CurrentVariation = 0;
    if (RenderContextExtension::IsDebugTokenEnabled())
        RenderContextExtension::SendDebugToken();

    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    for (int i = 0; i < mCount; i++) {
        if (mDrawArrays[i]) {
            mDrawArrays[i]->SetLocalMatrix(mMatrix);
            mDrawArrays[i]->Draw(mDrawArrays[i]->mModelVertexCount);
        } else {
            GeoPrim* prim = mGeoPrims[i];
            prim->mpRenderMethod->Draw(prim);
        }
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
}

// Finds the exclusive end of the entries sharing a name prefix.
Model::VariableTable::iterator Model::VariableTable::find_end(const char* prefix) const {
    const Variable* variable = end().mVariable;
    const Variable* beforeBegin = mVariables - 1;
    while (--variable != beforeBegin) {
        if (strncmp(prefix, variable->mName, strlen(prefix)) == 0) {
            ++variable;
            return iterator(variable);
        }
    }
    return end();
}

// Optimizes a freshly loaded model before the renderer tracks its first draw.
void EAGLInternal::ModelConstructor(void* object, DynamicLoader*, const char*) {
    Model* model = (Model*)object;
    model->mLastDrawFrame = RenderContext::gCurrentFrameNumber - 5;
    model->Optimize();
}

// Waits for rendering that still uses the model before the loader reclaims it.
void EAGLInternal::ModelDestructor(void* object) {
    ((Model*)object)->CheckIfSafeToDelete();
}

// Replaces the shape on textures with the given name.
void Model::SetTexture(const char* name, SHAPE* shape) {
    const TARList textures = GetTARList(name);
    SetTexture(textures, shape);
}

// Allows each primitive to prepare its commands using its index within the group.
void Model::Optimize() {
    const int* command = mGeometry;
    if (*command++ != 0)
        return;

    if (mGroupCount == 0) {
        int count = *command++;
        int index = 0;
        while (count--) {
            GeoPrim* primitive = (GeoPrim*)*command++;
            primitive->Optimize(index++);
        }
    } else {
        for (int group = 0; group < mGroupCount; group++) {
            int index = 0;
            int count = *command++;
            while (count--) {
                GeoPrim* primitive = (GeoPrim*)*command++;
                primitive->Optimize(index++);
            }
        }
    }
}

// Applies the variation's address and replacement-value pairs before the model is drawn.
void Model::Patch(Variation* variation) {
    if (variation && variation->mCount > 0) {
        unsigned int* patch = variation->mPatches;
        int count = variation->mCount;
        while (count--) {
            unsigned int* destination = (unsigned int*)*patch++;
            *destination = *patch++;
        }
    }
}

// Releases the arrays and the draw objects owned by this model's slots.
DynamicModel::~DynamicModel() {
    if (mGeoPrims)
        EAGLInternal::EAGLFree(mGeoPrims, mCapacity * sizeof(*mGeoPrims));
    mGeoPrims = 0;
    if (mDrawArrays) {
        for (int i = 0; i < mCount; i++) {
            if (mDrawArrays[i])
                delete mDrawArrays[i];
            mDrawArrays[i] = 0;
        }
        EAGLInternal::EAGLFree(mDrawArrays, mCapacity * sizeof(*mDrawArrays));
    }
    mDrawArrays = 0;
}

// Sets the transform used for subsequent draws.
void DynamicModel::SetModelMatrix(MATRIX4& matrix) {
    mMatrix = matrix;
}

// Finds the first variable whose name starts with the prefix.
Model::VariableTable::iterator Model::VariableTable::find_first(const char* prefix) const {
    const Variable* variable = mVariables;
    iterator last = end();
    if (variable != last.mVariable) {
        do {
            const char* name = variable->mName;
            if (strncmp(prefix, name, strlen(prefix)) == 0)
                break;
            ++variable;
            last = end();
        } while (variable != last.mVariable);
    }
    return iterator(variable);
}

// Only variables with a mutable input flag can be replaced.
bool Model::Variable::IsModifiable() const {
    return (mFlags & 3) != 0;
}
