// libeaglSNz.a(model.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The start is provisional at SetTextures. The ctor-table entry ends the unit.
#include "eagl/model.h"

#include "eagl/Unk803D7868.h"
#include "eagl/device.h"
#include "eagl/geoprim.h"
#include "eagl/rendercontext.h"
#include "eagl/rendermethod.h"
#include "eagl/singledraw.h"
#include "eagl/tar.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"
#include "realcore/realmem.h"
#include "realgraph/realshape/shape.h"
#include <dolphin/mtx.h>
#include <string.h>

using namespace EAGL;
using namespace EAGLInternal;

// Finds the image with the given name in a shape file.
static inline SHAPE* FindShape(SHAPEFILE* directory, const char* name) {
    int count = directory->num;
    for (int i = 0; i < count; ++i) {
        SHAPE* shape = INLINESHAPE_pointer(directory, i);
        char shortName[5];
        char* entryName = SHAPE_longname(shape);
        if (entryName == 0 || strlen(entryName) > 4) {
            SHAPE_name(directory, i, shortName);
            for (char* p = shortName + 3; p >= shortName && *p == ' '; --p)
                *p = 0;
            entryName = shortName;
        }
        entryName[4] = 0;
        if (strcmp(name, entryName) == 0)
            return shape;
    }
    return 0;
}

// Gives the model's textures their images from a shape file, matched by name. With no file, every
// texture loses its image.
void Model::SetTextures(const char* shapes) {
    for (ModelShape_iterator entry = ModelShape_begin(), last = ModelShape_end(); entry != last;
         ++entry) {
        const char* name = (*entry).mName;
        SHAPE* shape = 0;
        if (shapes != 0)
            shape = FindShape((SHAPEFILE*)shapes, name);
        for (ModelShape::TAR_iterator texture = (*entry).TAR_begin();
             texture != (*entry).TAR_end(); ++texture) {
            TAR* tar = *texture;
            if (shape != 0)
                tar->SwapShape(shape);
            else if (shapes == 0)
                tar->SwapShape(0);
        }
    }
}

// Finds the textures with the given name, or an empty list.
Model::TARList Model::GetTARList(const char* name) const {
    ModelShape result(0, 0, 0, 0, 0);
    if (name != 0) {
        for (ModelShape_iterator entry = ModelShape_begin(), last = ModelShape_end(); entry != last;
             ++entry) {
            if (strcmp((*entry).mName, name) == 0) {
                result = *entry;
                return result;
            }
        }
    }
    return result;
}

// Puts one image on every texture in the list.
void Model::SetTexture(const TARList& textures, SHAPE* shape) {
    for (ModelShape::TAR_iterator texture = textures.TAR_begin(); texture != textures.TAR_end();
         ++texture)
        (*texture)->SwapShape(shape);
}

// Default logging level for loaded models.
VerbosityControl Model::sVerbosityControl(4);

// Draws the primitives of every visible group. A model without groups draws them all.
inline void Model::DrawGeometry() {
    if (mGeometry == 0)
        return;

    if (mGroupCount == 0) {
        const int* command = mGeometry + 1;
        int count = *command++;
        while (count--) {
            GeoPrim* prim = (GeoPrim*)*command++;
            prim->mpRenderMethod->Draw(prim);
        }
    } else {
        const int* command = mGeometry + 1;
        for (int group = 0; group < mGroupCount; group++) {
            int count = *command++;
            if (IsGroupVisible(group)) {
                while (count--) {
                    GeoPrim* prim = (GeoPrim*)*command++;
                    prim->mpRenderMethod->Draw(prim);
                }
            } else {
                command += count;
            }
        }
    }
}

// Draws the model and the models attached to it, unless it is outside the camera's view.
void Model::Draw(MATRIX4& matrix) {
    if (mPrimitiveCount == 0)
        return;

    ViewPort* viewPort = Device::Get()->GetCurrentContext()->GetCurrentViewPort();
    if (viewPort->GetEnableModelSphereCull()) {
        COORD3 centre;
        COORD3 transformed;
        centre.x = mBoundingSphere.x;
        centre.y = mBoundingSphere.y;
        centre.z = mBoundingSphere.z;
        transformed.x = centre.x * matrix.m[0] + centre.y * matrix.m[4] +
                        centre.z * matrix.m[8] + matrix.m[12];
        transformed.y = centre.x * matrix.m[1] + centre.y * matrix.m[5] +
                        centre.z * matrix.m[9] + matrix.m[13];
        transformed.z = centre.x * matrix.m[2] + centre.y * matrix.m[6] +
                        centre.z * matrix.m[10] + matrix.m[14];
        if (!viewPort->IsSphereInView(transformed, mBoundingSphere.w))
            return;
    }

    mLastDrawFrame = RenderContext::gCurrentFrameNumber;
    gGlobalModelMatrix = matrix;
    PSMTX44Concat(gGlobalModelMatrix.m44, gGlobalViewMatrix.m44, gGlobalModelViewMatrix.m44);
    if (mPatches != 0)
        Patch(mPatches);
    EAGLInternal::CurrentVariation = mVariation;
    if (RenderContextExtension::GetDebugTokenEnable())
        RenderContextExtension::SendDebugToken();

    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    DrawGeometry();
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }

    if ((int)mSharedChildren | (int)mWorldChildren | (int)mLocalChildren) {
        Model* model;
        for (model = mSharedChildren; model != 0; model = model->mNext)
            model->Draw(matrix);
        for (model = mWorldChildren; model != 0; model = model->mNext)
            model->Draw(model->mMatrix);
        for (model = mLocalChildren; model != 0; model = model->mNext) {
            Transform transform;
            transform.m = model->mMatrix;
            transform.PrependMatrix(&matrix);
            model->Draw(transform.m);
        }
    }
}

// Draws a range of copies of the model. Each visible copy has its own transform, texture variation
// and values for the model's variables.
void Model::DrawInstances(ModelInstance* instance, int first, int count) {
    if (mPrimitiveCount == 0)
        return;

    int end = first + count;
    int variableCount = instance->mVariableCount;
    ModelInstance::InstanceVariable* variables = instance->mVariables;
    const ModelInstance::InstanceState* states = instance->mStates;
    const MATRIX4* matrices = instance->mMatrices;
    ViewPort* viewPort;
    TextureRenderContext* textureContext =
        Device::Get()->GetCurrentTextureRenderContext();
    if (textureContext != 0)
        viewPort = textureContext->GetCurrentViewPort();
    else
        viewPort = Device::Get()->GetCurrentRenderContext()->GetCurrentViewPort();
    int check = viewPort->GetEnableModelSphereCull();
    COORD3 centre;
    centre.x = mBoundingSphere.x;
    centre.y = mBoundingSphere.y;
    centre.z = mBoundingSphere.z;
    float radius = mBoundingSphere.w;

    GeoPrim::gLastIdentifier = 0;
    GeoPrim::gLastCompBlockIdx = -1;
    for (int i = first; i < end; i++) {
        if (!states[i].mIsVisible)
            continue;
        if (check) {
            COORD3 transformed;
            const MATRIX4& matrix = matrices[i];
            transformed.x = centre.x * matrix.m[0] + centre.y * matrix.m[4] +
                            centre.z * matrix.m[8] + matrix.m[12];
            transformed.y = centre.x * matrix.m[1] + centre.y * matrix.m[5] +
                            centre.z * matrix.m[9] + matrix.m[13];
            transformed.z = centre.x * matrix.m[2] + centre.y * matrix.m[6] +
                            centre.z * matrix.m[10] + matrix.m[14];
            if (!viewPort->IsSphereInView(transformed, radius))
                continue;
        }
        instance->mDrawCount++;
        EAGLInternal::CurrentVariation = states[i].mVariation;
        for (int j = 0; j < variableCount; j++) {
            if (variables[j].mValues != 0) {
                MEM_copy(variables[j].mDestination,
                         (const char*)variables[j].mValues + i * variables[j].mStride,
                         variables[j].mStride);
            }
        }
        gGlobalModelMatrix = matrices[i];
        PSMTX44Concat(gGlobalModelMatrix.m44, gGlobalViewMatrix.m44, gGlobalModelViewMatrix.m44);
        if (RenderContextExtension::GetDebugTokenEnable())
            RenderContextExtension::SendDebugToken();
        DrawGeometry();
    }
    if (RenderMethod::gCleanUpFunction) {
        RenderMethod::gCleanUpFunction();
        RenderMethod::gCleanUpFunction = 0;
    }
}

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
    gGlobalModelMatrix = mMatrix;
    PSMTX44Concat(gGlobalModelMatrix.m44, gGlobalViewProjectionMatrix.m44, gGlobalModelViewProjectionMatrix.m44);
    PSMTX44Concat(gGlobalModelMatrix.m44, gGlobalViewMatrix.m44, gGlobalModelViewMatrix.m44);
    EAGLInternal::CurrentVariation = 0;
    if (RenderContextExtension::GetDebugTokenEnable())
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
