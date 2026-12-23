#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"

class cTPScene;

// The camera of one of a scene's layers (constructor 0x802D39EC, table 0x80664430).
// In progress. The lookup request stores a name and its key before the camera is looked up.
class cPresentationCamera : public cLibNode {
public:
    // With the last argument set the debug cameras are left out.
    cPresentationCamera(cTPScene* scene, cPresentationView* view, int unkC4);
    virtual ~cPresentationCamera();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    // The name of the gameplay camera that shows a camera state.
    virtual const char* GetStateCameraName(int state);
    // Whether this is the camera that watches a ball that was hit, and no script has replaced it.
    virtual int IsPostHitCamera();
    virtual int Slot10();

    void RequestNamedCamera(int useName, const char* name);

    // A script has replaced the gameplay camera, with its own camera or its own movement.
    bool IsOverridden() const { return mMovementOverridden || mCameraOverridden; }

    // The settings of the camera that the layer is seen from.
    cCameraTunables* GetTunables() const { return mView->mCameraView->GetTunables(); }

    // Moves straight to the next camera instead of blending to it.
    void Snap() { mSnap = 1; }

    int mDebugCameraOn; // Someone flies the camera by hand.
    int mAssignmentsCameraOn; // The menu's line AssignmentsCamera is on.

private:
    int mCameraOverridden;
    char mPad18[0x10]; // The script's camera names and the start of its movement settings.
    int mMovementOverridden;
    char mPad2C[0x34]; // Movement settings.
    cTPScene* mScene;
    cPresentationView* mView; // The layer it is the camera of.
    char mPad68[0xC]; // The views before the debug camera's.

public:
    cCameraView* mDebugView; // Where the debug camera looks from.

private:
    char mPad78[0x1C]; // Camera state preceding the view behind home.

public:
    int mIsBehindHome; // 0x94 the fielders are seen from the seats behind home plate

private:
    int mUseNamedCamera;
    unsigned int mCameraKey;

public:
    int mShowName; // Whether the name of the camera is shown.

private:
    char mCameraName[32];
    char mPadC4[0x64]; // Unmodeled camera state.

public:
    char mShotName[0x20]; // The camera script being shown, by name.

private:
    int mSnap;
    char mPad14C[0x1C]; // Unmodeled camera state.
};

// The camera of a layer that shows one of the bases.
class cBaseCamera : public cPresentationCamera {
public:
    cBaseCamera(cTPScene* scene, cPresentationView* view);
};

#endif
