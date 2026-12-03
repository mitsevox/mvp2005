#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

// In progress. The lookup request stores a name and its key before the camera is looked up.
class cPresentationCamera {
public:
    void RequestNamedCamera(int useName, const char* name);

private:
    char mPad00[0x98]; // Camera state preceding the named request.
    int mUseNamedCamera;
    unsigned int mCameraKey;
    int mRequestPending;
    char mCameraName[32];
};

#endif
