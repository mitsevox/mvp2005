#ifndef CAMERAVIEW_H
#define CAMERAVIEW_H

#include "common/animation/sceneobject.h"

// A placed camera with a projection scale and cached view axes. In progress: the
// camera constructor identifies the cSceneObject base and its derived table at 0x80664788.
class cCameraView : public cSceneObject {
public:
    virtual ~cCameraView();
    float GetProjectionScale() const;
    void CopyViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) const;
    void RefreshViewAxes();
    virtual void CopyViewTransform(EAGL::Transform* transform);

private:
    void BuildViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX);
    void RefreshViewTransform();

    char mPad9C[0x08];  // Fields between the scene object and the projection parameters.
    float mProjectionScale;
    float mProjectionOffset;
    float mProjectionRatio;
    char mPadB0[0xB0];  // The rest of the camera state before the view axes.
    COORD3 mViewAxisZ;
    COORD3 mViewAxisY;
    COORD3 mViewAxisNegativeX;
    char mPad184[0x5C];  // Remaining camera state through the 0x1E0 object extent.
};

#endif
