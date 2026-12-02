#ifndef EAGL_SPHEREMAPMANAGER_H
#define EAGL_SPHEREMAPMANAGER_H

#include "realcore/realmath.h"

namespace EAGL {
class TAR;
class ViewPort;
} // namespace EAGL

namespace EAGLUtil {

struct SphereMapViewData;

// Maintains a grid of viewport images inside a texture for sphere mapping.
// In progress: the layout covers fields read or written by the recovered view and texture methods.
class SphereMapManager {
public:
    void SetViewCount(int count);
    void SetViewSize(int size);
    void GetUVScale(float& u, float& v) const;
    void GetUVOffset(int view, float& u, float& v) const;
    void SetViewMatrix(MATRIX4& matrix);
    EAGL::TAR* GetSphereMap();
    void SetViewData(int view, const SphereMapViewData* data);

private:
    char mPad00[8]; // Unknown fields before the viewport list.
    EAGL::ViewPort** mViews;
    EAGL::TAR* mSphereMap;
    char mPad10[0x28]; // Unknown fields between the texture and the view count.
    int mViewCount;
    int mViewSize;
    char mPad40[0xC]; // Unknown fields between the view size and grid dimensions.
    int mColumns;
    int mRows;
    float mViewScale;
    char mPad58[4]; // Unknown word before the per-view data pointer.
    const SphereMapViewData** mViewData;
    char mPad60[8]; // Unknown trailing fields in the target allocation.
};

} // namespace EAGLUtil

#endif
