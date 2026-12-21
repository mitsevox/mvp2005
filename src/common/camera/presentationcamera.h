#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

// In progress. The lookup request stores a name and its key before the camera is looked up.
class cPresentationCamera {
public:
    void RequestNamedCamera(int useName, const char* name);

    // A script has replaced the gameplay camera, with its own camera or its own movement.
    bool IsOverridden() const { return mMovementOverridden || mCameraOverridden; }

    // Moves straight to the next camera instead of blending to it.
    void Snap() { mSnap = 1; }

private:
    char mPad00[0x14]; // Camera state preceding the script's camera.
    int mCameraOverridden;
    char mPad18[0x10]; // The script's camera names and the start of its movement settings.
    int mMovementOverridden;
    char mPad2C[0x6C]; // Movement settings and camera state preceding the named request.
    int mUseNamedCamera;
    unsigned int mCameraKey;
    int mRequestPending;
    char mCameraName[32];
    char mPadC4[0x84]; // Unmodeled camera state.
    int mSnap;
};

#endif
