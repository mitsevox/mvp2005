#ifndef CAMERAVIEW_H
#define CAMERAVIEW_H

#include "common/animation/sceneobject.h"
#include "common/script/scriptrequest.h"

class cAnimActor;
class cCameraHandheldSettings;
class cCameraTunables;
class cPlayer;
class cTPScene;

// A camera in its place: where it stands, how it is turned, how wide it sees, and the settings that
// put it there (table 0x80664788). What it follows it finds in its scene.
class cCameraView : public cSceneObject {
public:
    // scene may be 0, for a camera that is moved by hand.
    cCameraView(cTPScene* scene);
    virtual ~cCameraView();
    float GetProjectionScale() const;
    void SetProjectionScale(float scale) { mProjectionScale = scale; }
    // The runner that the view follows.
    cAnimActor* GetTrackedActor() const;
    void SetTrackedActor(cAnimActor* actor) { mTrackedActor = actor; }
    cTPScene* GetScene() const { return mScene; }
    // What the view looks at.
    const COORD3& GetTarget() const { return mTarget; }
    void SetTarget(const COORD3& target) { mTarget = target; }
    // How the pole that the camera is on was turned, and where it stood.
    const COORD3& GetPoleAngles() const { return mPoleAngles; }
    void SetPoleAngles(const COORD3& angles) { mPoleAngles = angles; }
    const COORD3& GetPoleBase() const { return mPoleBase; }
    void SetPoleBase(const COORD3& base) { mPoleBase = base; }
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
    void SetAngles(float x, float y, float z) {
        cSceneObject::SetAngles(x, y, z);
        RefreshViewAxes();
    }
    void SetHeadingAngle(float angle) {
        cSceneObject::SetHeadingAngle(angle);
        RefreshViewAxes();
    }
    // Has the next update put the view straight at its place.
    void Snap() { mSnapOnUpdate = true; }
    // The replay events of the script that the view is shown in. The cameras of a script can stand
    // by the players of these events.
    void SetScriptArguments(ScriptDispatchArguments arguments) { mScriptArguments = arguments; }
    // Moves the view a part of the way from one view to another, from 0 to 1. Each damping says how
    // much of its part is held back.
    void Blend(const cCameraView& from, const cCameraView& to, int track,
               cCameraHandheldSettings* handheld, float blend, float posDamp, float pitchDamp,
               float headDamp, float rollDamp, float fovDamp);

    // Finds the place of an object of the list. bodyPart says which part of a player it is.
    // Returns 0 when there is no such object now.
    int FindObject(int track, int object, int bodyPart, unsigned int marker, COORD3* place,
                   float parm1, float parm2, float parm3, float parm4, float parm5);
    // Finds the way that an object faces or moves.
    void FindObjectDirection(int track, int object, COORD3* direction);
    // Finds the angles of a pole that turns with an object. Returns how much of them to use.
    float FindObjectAngles(int track, int object, COORD3* angles, float share);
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
    // The player in a field slot, as they are on a track.
    cPlayer* GetTrackPlayer(int track, int slot);

    cCameraTunables* mTunables; // 0xA0
    float mProjectionScale;     // 0xA4 the field of view
    float mLetterbox;           // 0xA8
    float mProjectionRatio;     // 0xAC
    // Unknown use: the constructor sets them to 0.
    float mUnkB0;               // 0xB0
    float mUnkB4;               // 0xB4
    float mUnkB8;               // 0xB8
    float mUnkBC;               // 0xBC
    float mUnkC0;               // 0xC0
    float mUnkC4;               // 0xC4
    float mUnkC8;               // 0xC8
    float mUnkCC;               // 0xCC
    float mUnkD0;               // 0xD0
    cAnimActor* mTrackedActor;  // 0xD4
    cTPScene* mScene;           // 0xD8
    bool mSnapOnUpdate;         // 0xDC
    bool mForceUpdate;          // 0xE0

    // Kept from one update to the next by the settings that place the view.
    COORD3 mPoleAngles;         // 0xE4 how the pole was turned
    COORD3 mPoleBase;           // 0xF0 where the pole stood
    COORD3 mTarget;             // 0xFC what the view looked at

    EAGL::Transform mTransposedViewTransform __attribute__((aligned(32))); // 0x120
    COORD3 mViewAxisZ;          // 0x160
    COORD3 mViewAxisY;          // 0x16C
    COORD3 mViewAxisNegativeX;  // 0x178
    ScriptDispatchArguments mScriptArguments; // 0x184
};

#endif
