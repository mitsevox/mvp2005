#ifndef CAMERAVIEW_H
#define CAMERAVIEW_H

#include "common/animation/sceneobject.h"

class cAnimActor;
class cCameraTunables;

// A placed camera with a projection scale and cached view axes. In progress: the
// camera constructor identifies the cSceneObject base and its derived table at 0x80664788.
class cCameraView : public cSceneObject {
public:
    cCameraView(cAnimActor* trackedActor);
    virtual ~cCameraView();
    float GetProjectionScale() const;
    void SetProjectionScale(float scale) { mProjectionScale = scale; }
    cAnimActor* GetTrackedActor() const;
    cCameraTunables* GetTunables() const { return mTunables; }
    float GetLetterbox() const { return mLetterbox; }
    float GetProjectionRatio() const { return mProjectionRatio; }
    void SetTunables(cCameraTunables* tunables, bool snap, int updateMode);
    void Place(int track);
    void DrawDebug();
    int GetTargetSlot();
    void SetAngles(const COORD3& angles) {
        cSceneObject::SetAngles(angles);
        RefreshViewAxes();
    }
    void CopyViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) const;
    void RefreshViewAxes();
    void BuildHeadingPlane(COORD3* axisY, COORD3* normal, const COORD3* point) const;
    virtual void CopyViewTransform(EAGL::Transform* transform);
    // The turn that makes something flat face the camera.
    void CopyFacingTransform(EAGL::Transform* transform)
    {
        CacheTransposedViewTransform();
        *transform = mTransposedViewTransform;
    }

private:
    void BuildViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX);
    void RefreshViewTransform();
    void CacheTransposedViewTransform();

    char mPad9C[0x04];  // Camera state between the scene object and the tuning record.
    cCameraTunables* mTunables;
    float mProjectionScale;
    float mLetterbox;
    float mProjectionRatio;
    char mPadB0[0x24];  // Camera state between projection parameters and the actor.
    cAnimActor* mTrackedActor;
    char mPadD8[0x04];  // Camera state between the actor and the update flags.
    bool mSnapOnUpdate;
    bool mForceUpdate;
    char mPadE4[0x3C];  // Camera state preceding the transposed matrix cache.
    EAGL::Transform mTransposedViewTransform;
    COORD3 mViewAxisZ;
    COORD3 mViewAxisY;
    COORD3 mViewAxisNegativeX;
    char mPad184[0x5C];  // Remaining camera state through the 0x1E0 object extent.
};

#endif
