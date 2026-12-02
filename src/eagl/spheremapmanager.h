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
    char mPad00[8];
    EAGL::ViewPort** mViews;
    EAGL::TAR* mSphereMap;
    char mPad10[0x28];
    int mViewCount;
    int mViewSize;
    char mPad40[0xC];
    int mColumns;
    int mRows;
    float mViewScale;
    char mPad58[4];
    const SphereMapViewData** mViewData;
    char mPad60[8];
};

} // namespace EAGLUtil

#endif
