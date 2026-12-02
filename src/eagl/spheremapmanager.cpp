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

extern "C" int MEM_free(void* pointer);

using namespace EAGL;
using namespace EAGLUtil;

// Releases the target first, then the texture and the geometry backing its views.
SphereMapManager::~SphereMapManager() {
    if (Device::GetCurrentDevice()) {
        if (mTextureContext) {
            Device::GetCurrentDevice()->DeleteTextureRenderContext(mTextureContext);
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
        if (mMesh->mCoordinates)
            EAGLInternal::EAGLFree(mMesh->mCoordinates, mMeshVertexCount * sizeof(*mMesh->mCoordinates));
        if (mMesh->mNormals)
            EAGLInternal::EAGLFree(mMesh->mNormals, mMeshVertexCount * sizeof(*mMesh->mNormals));
        if (mMeshState) {
            delete mMeshState;
            mMeshState = 0;
        }
        if (mIrradiance) {
            EAGLInternal::EAGLFree(mIrradiance, sizeof(*mIrradiance));
            mIrradiance = 0;
        }
        EAGLInternal::EAGLFree(mMesh, sizeof(*mMesh));
        mMesh = 0;
    }
    if (mDynamicModel) {
        delete mDynamicModel;
        mDynamicModel = 0;
    }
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
    transform.SetMatrix(matrix);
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
