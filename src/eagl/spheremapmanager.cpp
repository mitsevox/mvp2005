// libeaglutilSNz.a(spheremapmanager.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// Both unit edges are provisional while the neighboring functions remain unplaced.
#include "eagl/spheremapmanager.h"

#include "eagl/transform.h"
#include "eagl/viewport.h"

using namespace EAGLUtil;

// Sets the number of views available to the sphere-map grid.
void SphereMapManager::SetViewCount(int count) {
    mViewCount = count;
}

// Sets the width and height of a grid cell in pixels.
void SphereMapManager::SetViewSize(int size) {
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
void SphereMapManager::SetViewData(int view, const SphereMapViewData* data) {
    if (mViewData != 0)
        mViewData[view] = data;
}
