// libeaglutilSNz.a(spheremapmanager.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// Both unit edges are provisional while the neighboring functions remain unplaced.
#include "eagl/spheremapmanager.h"

#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/irradiance.h"
#include "eagl/model.h"
#include "eagl/printmessage.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "eagl/transform.h"
#include "eagl/viewport.h"
#include "realcore/realfile/hlsfile.h"
#include "realcore/realmem.h"
#include "realgraph/realshape/shape.h"
#include "rendermethods/IrradGouraudOnHemisphere.h"
#include <dolphin/os/OSCache.h>
#include <math.h>

using namespace EAGL;
using namespace EAGLUtil;

// Releases the target first, then the texture and the geometry backing its views.
SphereMapManager::~SphereMapManager() {
    if (Device::Get()) {
        if (mTextureContext) {
            Device::Get()->DeleteTextureRenderContext(mTextureContext);
            mTextureContext = 0;
            if (mViews) {
                EAGLInternal::EAGLFree(mViews, mViewCount * sizeof(*mViews));
                mViews = 0;
            }
        }
        mTextureContext = 0;
    }
    if (mSphereMap) {
        MEM_free((SHAPE*)mSphereMap->GetShape());
        delete mSphereMap;
        mSphereMap = 0;
    }
    if (mLoader) {
        delete mLoader;
        mLoader = 0;
    }
    if (mViewData) {
        EAGLInternal::EAGLFree(mViewData, mViewCount * sizeof(*mViewData));
        mViewData = 0;
    }
    if (mMesh) {
        if (mMesh->Coordinates.data)
            EAGLInternal::EAGLFree(mMesh->Coordinates.data,
                                   mMeshParameters[0] * sizeof(*mMesh->Coordinates.data));
        if (mMesh->Normals.data)
            EAGLInternal::EAGLFree(mMesh->Normals.data,
                                   mMeshParameters[0] * sizeof(*mMesh->Normals.data));
        if (mMeshState) {
            delete mMeshState;
            mMeshState = 0;
        }
        if (mIrradiance) {
            EAGLInternal::EAGLFree(mIrradiance, sizeof(*mIrradiance));
            mIrradiance = 0;
        }
        delete mMesh;
        mMesh = 0;
    }
    if (mDynamicModel) {
        delete mDynamicModel;
        mDynamicModel = 0;
    }
}

// Fills in the mesh the pictures are drawn on: a flat square of rows and columns, as one triangle
// strip. Each vertex gets the normal of a half sphere bulging out of the square, or a level one
// when it lies outside the circle. Two more vertices lead from each row to the next.
void BuildHemisphere(unsigned int columns, unsigned int rows, COORD3* vertices, COORD4* normals) {
    float lengthSquared;
    for (unsigned int row = 0; row < rows - 1; ++row) {
        float top = 2.0f * (float)row / (float)(rows - 1) - 1.0f;
        float bottom = 2.0f * (float)(row + 1) / (float)(rows - 1) - 1.0f;
        for (unsigned int column = 0; column < columns; ++column) {
            float x = 2.0f * (float)column / (float)(columns - 1) - 1.0f;
            vertices->x = x;
            vertices->y = top;
            vertices->z = -2.0f;
            normals->x = x;
            normals->y = top;
            lengthSquared = x * x + top * top;
            if (lengthSquared > 1.0f) {
                normals->x /= sqrtf(lengthSquared);
                normals->y /= sqrtf(lengthSquared);
                normals->z = 0.0f;
            } else {
                normals->z = sqrtf(1.0f - lengthSquared);
            }
            ++vertices;
            ++normals;
            vertices->x = x;
            vertices->y = bottom;
            vertices->z = -2.0f;
            normals->x = x;
            normals->y = bottom;
            lengthSquared = x * x + bottom * bottom;
            if (lengthSquared > 1.0f) {
                normals->x /= sqrtf(lengthSquared);
                normals->y /= sqrtf(lengthSquared);
                normals->z = 0.0f;
            } else {
                normals->z = sqrtf(1.0f - lengthSquared);
            }
            ++vertices;
            ++normals;
        }
        // Not after the last row. This compares with the columns, which works because the only
        // caller asks for a square.
        if (row < columns - 2) {
            vertices->x = 1.0f;
            vertices->y = bottom;
            vertices->z = -2.0f;
            normals->x = 1.0f;
            normals->y = bottom;
            lengthSquared = 1.0f + bottom * bottom;
            if (lengthSquared > 1.0f) {
                normals->x /= sqrtf(lengthSquared);
                normals->y /= sqrtf(lengthSquared);
                normals->z = 0.0f;
            } else {
                normals->z = sqrtf(1.0f - lengthSquared);
            }
            ++vertices;
            ++normals;
            vertices->x = -1.0f;
            vertices->y = bottom;
            vertices->z = -2.0f;
            normals->x = -1.0f;
            normals->y = bottom;
            if (lengthSquared > 1.0f) {
                normals->x /= sqrtf(lengthSquared);
                normals->y /= sqrtf(lengthSquared);
                normals->z = 0.0f;
            } else {
                normals->z = sqrtf(1.0f - lengthSquared);
            }
            ++vertices;
            ++normals;
        }
    }
}

// Makes everything the pictures are drawn with: the shape to draw them on (the given model file's,
// or the half sphere above), one texture with room for all of them, and a view for each.
bool SphereMapManager::SetupSphereMaps() {
    if (mViewCount <= 0) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - An invalid number of sphere maps specified : %i\n", mViewCount);
        return false;
    }
    if (mViewSize & (mViewSize - 1)) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - An invalid dimension was set for the sphere maps.\nThe sphere map dimension must be a power of 2.  %i was speicified\n", mViewSize);
        return false;
    }

    if (mModelFilename) {
        mModelData = FILE_load(mModelFilename, 0);
        mModelSize = MEM_getblocksize(mModelData);
    } else if (!mModelData) {
        mDynamicModel = new DynamicModel;
        mMesh = new GeoPrim_IrradGouraudOnHemisphere;
        mMesh->Parameters.nElem = 1;
        mMesh->Parameters.data = &mMeshParameters;
        int subdivision;
        if (mMeshSubdivision == 0)
            subdivision = mViewSize >> 1;
        else
            subdivision = mMeshSubdivision;
        mMeshParameters[0] = mMeshParameters[1] = (subdivision * subdivision << 1) - 4;
        mMesh->IrradBlock.nElem = 1;
        mIrradiance = (Irradiance*)EAGLInternal::EAGLMalloc(sizeof(Irradiance), "SphereMap irradblock");
        mMesh->IrradBlock.data = mIrradiance->mCoefficients;
        mMesh->Coordinates.nElem = mMeshParameters[0];
        mMesh->Coordinates.data =
            (COORD3*)EAGLInternal::EAGLMalloc(mMeshParameters[0] * sizeof(COORD3), "SphereMap coordinates");
        mMesh->Normals.nElem = mMeshParameters[0];
        mMesh->Normals.data =
            (COORD4*)EAGLInternal::EAGLMalloc(mMeshParameters[0] * sizeof(COORD4), "SphereMap normals");
        mMesh->State.nElem = 1;
        mMesh->State.data = mMeshState = new GeoPrimState;
        mMeshState->SetPrimitiveType(PT_TRIANGLESTRIP);
        mMeshState->SetCullEnable(false);
        mMeshState->SetDepthTestMethod(DTM_ALWAYS);
        mMeshState->SetTransparencyMethod(TM_OPAQUE);
        mMeshState->SetAlphaBlendMode(ABM_OFF);
        mMeshState->SetAlphaTestEnable(false);
        BuildHemisphere(subdivision, subdivision, mMesh->Coordinates.data, mMesh->Normals.data);
        DCStoreRangeNoSync(mMesh->Normals.data, mMeshParameters[0] * sizeof(COORD4));
        DCStoreRange(mMesh->Coordinates.data, mMeshParameters[0] * sizeof(COORD3));
        mDynamicModel->AddGeoPrim(mMesh);
    }

    // The grid: as few rows as the width allows.
    int perRow = mMaxWidth / mViewSize;
    int perColumn = mMaxHeight / mViewSize;
    mRows = (mViewCount + perRow - 1) / perRow;
    mColumns = (mViewCount + mRows - 1) / mRows;
    if (mRows > perColumn) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - An invalid combination of number of sphere maps and sphere map dimension size\nwas specified.  The textures will not fit in one texture.\nThe frame buffer is %ix%i\n", mMaxWidth, mMaxHeight);
        return false;
    }

    SHAPE* shape = SHAPE_create(mColumns * mViewSize, mRows * mViewSize, 32, 0, 0, 0, 0, 0);
    if (!shape) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - Could not create a SHAPE to store the sphere map textures.\nAttempted to create sphere map shape of the size %ix%ix32bpp.\n", mColumns * mViewSize, mRows * mViewSize);
        return false;
    }
    shape->swizzled = 1;

    mSphereMap = new TAR(shape);
    if (!mSphereMap) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - Could not create a TAR to store the sphere map textures.\nAttempted to create a TAR from a shape of the size %ix%ix32bpp.\n", mColumns * mViewSize, mRows * mViewSize);
        return false;
    }
    mSphereMap->SetClampMode(CM_CLAMP);
    DynamicLoader::RegisterVar("SphereMap", mSphereMap);
    mTextureContext = mDevice->NewTextureRenderContext();
    mTextureContext->SetupFrameBuffers(mSphereMap, 0);

    mViews = (ViewPort**)EAGLInternal::EAGLMalloc(mViewCount * sizeof(ViewPort*), "Viewports for each spheremap");
    int row = 0;
    int column = 0;
    for (int i = 0; i < mViewCount; i++) {
        mViews[i] = mTextureContext->NewViewPort();
        mViews[i]->SetShape(column * mViewSize, row * mViewSize, mViewSize, mViewSize, 0.0f, 1.0f);
        mViews[i]->SetOrthographic(1.0f, 0.1f, 500.0f);
        mViews[i]->SetBackgroundColour(Colour(0));
        // The column counts one past the last before the row changes, so with more than one row
        // the views don't line up with GetUVOffset's cells.
        if (column < mColumns)
            column++;
        else {
            column = 0;
            row++;
        }
    }

    if (mModelData) {
        mLoader = new DynamicLoader(mModelData, mModelSize, 0);
        int index = 0;
        void* model;
        if (!mLoader->GetNextAddr(DynamicLoader::ModelType, index, model)) {
            PrintMessage(0, "ERROR : SphereMapManaager::SetupSphereMaps() - Could not find a model in the specified sphere map file.\n");
            return false;
        }
        mLoadedModel = (Model*)model;

        // CreateSphereMap writes each view's light into the model's own light variable. It is looked
        // up twice, and the first answer isn't used.
        const Model::VariableTable& variables = mLoadedModel->GetVariableTable();
        Model::VariableTable::iterator variable = variables.find_first("IrradLight::IrradBlock");
        variable = variables.find_first("IrradLight::IrradBlock");
        if (variable.mVariable == variables.end().mVariable) {
            PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - Could not find irradiance block in sphere model.\n");
            return false;
        }
        if (!variable.mVariable->GetModifiableValue((void*&)mIrradiance)) {
            PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - RenderMethod variable IrradLight::IrradBlock is not modifiable.\n");
            return false;
        }
        mLoader->Release();
    }

    mViewData = (Irradiance**)EAGLInternal::EAGLMalloc(mViewCount * sizeof(Irradiance*), 0);
    if (!mViewData) {
        PrintMessage(0, "ERROR : SphereMapManager::SetupSphereMaps() - Could not allocate memory for %i irradiance blocks.\n", mViewCount);
        return false;
    }
    return true;
}

// Renders one sphere into each texture cell with that cell's irradiance.
bool SphereMapManager::CreateSphereMap() {
    if (!mTextureContext) {
        PrintMessage(0, "ERROR : SphereMapManager::CreateSphereMap() - SphereMapManager::SetupSphereMaps() must be called before this function is used\n");
        return false;
    }

    mTextureContext->BeginFrame();
    for (int i = 0; i < mViewCount; i++) {
        mViews[i]->BeginView();
        *mIrradiance = *mViewData[i];
        if (mLoadedModel)
            mLoadedModel->Draw(mLoadedModel->mMatrix);
        else
            mDynamicModel->Draw();
        mViews[i]->EndView();
    }
    mTextureContext->EndFrame();
    return true;
}

// Starts with no views and uses the supplied render target's size as the grid limit.
SphereMapManager::SphereMapManager(Device* device, RenderContext* renderContext)
    : mDevice(device), mViewScale(1.0f) {
    mTextureContext = 0;
    mViews = 0;
    mSphereMap = 0;
    mMesh = 0;
    mMeshState = 0;
    mDynamicModel = 0;
    mMeshSubdivision = 0;
    mLoader = 0;
    mLoadedModel = 0;
    mViewCount = 0;
    mViewSize = 0;
    mModelFilename = 0;
    mModelData = 0;
    mModelSize = 0;
    mColumns = 0;
    mRows = 0;
    mIrradiance = 0;
    mViewData = 0;
    if (renderContext) {
        float width, height;
        renderContext->GetSize(width, height);
        mMaxWidth = (int)width;
        mMaxHeight = (int)height;
    } else {
        mMaxWidth = 0;
        mMaxHeight = 0;
    }
}

// Sets the number of views available to the sphere-map grid.
void SphereMapManager::SetNumSphereMaps(int count) {
    mViewCount = count;
}

// Sets the width and height of a grid cell in pixels.
void SphereMapManager::SetSphereMapSize(int size) {
    mViewSize = size;
}

// Returns the fraction of the texture covered by one grid cell.
void SphereMapManager::GetUVScale(float& u, float& v) const {
    u = 1.0f / mColumns;
    v = 1.0f / mRows;
}

// Finds a view's texture coordinates within the grid.
void SphereMapManager::GetUVOffset(int view, float& u, float& v) const {
    int row = view / mColumns;
    int column = view % mColumns;
    u = (float)column / mColumns;
    v = (float)row / mRows;
}

// Sets the scaled viewing transform on each allocated viewport.
void SphereMapManager::SetViewMatrix(MATRIX4& matrix) {
    EAGL::Transform transform;
    transform.BuildMatrix(&matrix);
    transform.AppendScale(mViewScale, mViewScale, mViewScale, 1.0f);
    for (int i = 0; i < mViewCount; ++i) {
        if (mViews[i] != 0)
            mViews[i]->SetViewMatrix(transform.m);
    }
}

// Gives the caller the texture that holds the sphere-map grid.
EAGL::TAR* SphereMapManager::GetSphereMap() {
    return mSphereMap;
}

// Associates rendering data with a grid view once its slots have been allocated.
void SphereMapManager::SetIrradBlock(int view, Irradiance* data) {
    if (mViewData != 0)
        mViewData[view] = data;
}
