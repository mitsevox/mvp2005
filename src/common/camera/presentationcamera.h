#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

#include "common/ai/player/player.h"

class cCameraView;

// What the camera's settings hold at +0x64, named by offset. In progress: only the way to the last
// word is known.
struct cCameraUnkA0 {
    int mUnk0;
    int mUnk4;              // 0x04 set where the catcher is drawn further back
};
struct cCameraUnkC {
    char mPad00[0xA0];
    cCameraUnkA0* mUnkA0;   // 0xA0
};
struct cCameraUnk64 {
    char mPad00[0xC];
    cCameraUnkC* mUnkC;     // 0x0C
};

// The camera of one of a scene's layers (0x168 bytes, constructor 0x802D39EC, table 0x80664430).
// In progress. The lookup request stores a name and its key before the camera is looked up.
class cPresentationCamera : public cLibNode {
public:
    virtual ~cPresentationCamera();
    virtual void Slot3();
    virtual void Slot4();
    virtual void Slot5();
    virtual void Slot6();
    virtual void Slot7();
    // The name of the gameplay camera that shows a camera state.
    virtual const char* GetStateCameraName(int state);
    virtual int Slot9();
    virtual int Slot10();

    void RequestNamedCamera(int useName, const char* name);

    // A script has replaced the gameplay camera, with its own camera or its own movement.
    bool IsOverridden() const { return mMovementOverridden || mCameraOverridden; }

    cCameraUnkA0* GetUnkA0() const { return mUnk64->mUnkC->mUnkA0; }

    // Moves straight to the next camera instead of blending to it.
    void Snap() { mSnap = 1; }

    int mDebugCameraOn; // Someone flies the camera by hand.
    char mPad10[0x4]; // Camera state preceding the script's camera.

private:
    int mCameraOverridden;
    char mPad18[0x10]; // The script's camera names and the start of its movement settings.
    int mMovementOverridden;
    char mPad2C[0x38]; // Movement settings.
    cCameraUnk64* mUnk64;
    char mPad68[0xC]; // The views before the debug camera's.

public:
    cCameraView* mDebugView; // Where the debug camera looks from.

private:
    char mPad78[0x20]; // Camera state preceding the named request.
    int mUseNamedCamera;
    unsigned int mCameraKey;
    int mRequestPending;
    char mCameraName[32];
    char mPadC4[0x84]; // Unmodeled camera state.
    int mSnap;
};

#endif
