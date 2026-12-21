#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

#include "common/ai/player/player.h"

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
    virtual void Slot8();
    virtual int Slot9();
    virtual void Slot10();

    void RequestNamedCamera(int useName, const char* name);

private:
    char mPad0C[0x8C]; // Camera state preceding the named request.
    int mUseNamedCamera;
    unsigned int mCameraKey;
    int mRequestPending;
    char mCameraName[32];
};

#endif
