// viewvolume.h: what the camera can see of the scene, between six planes. The file name is ours.
#ifndef VIEWVOLUME_H
#define VIEWVOLUME_H

#include "eagl/viewport.h"
#include "realcore/realmath.h"

// A side of the volume. A point is in front of it, on the inside, when its dot product with the normal
// and the distance add up to 0 or more.
struct cViewPlane {
    COORD3 mNormal;  // 0x0
    float mDistance; // 0xC
};

// The volume that the camera sees, from the camera's own place. cRenderManager has one. The stands, the
// crowd and the things around the field ask it what they can leave out.
class cViewVolume {
public:
    // Works the volume out from the view port that is in use.
    void Update();
    // Whether all of a box is in the volume, and whether any of it is.
    bool TestBox(const COORD3& low, const COORD3& high, int* isVisible) const;
    // Whether a box is not completely behind one of the planes.
    bool IsBoxVisible(const COORD3& low, const COORD3& high) const;

private:
    // The same as a view port keeps for itself, but worked out again here. The tangents of the left and the
    // bottom are below zero. A scale is 1 when nothing on that side is off the screen. No known code reads
    // the sines.
    EAGLInternal::VPCullData mCullData; // 0x00
    cViewPlane mTopPlane;    // 0x30
    cViewPlane mBottomPlane; // 0x40
    cViewPlane mLeftPlane;   // 0x50
    cViewPlane mRightPlane;  // 0x60
    cViewPlane mNearPlane;   // 0x70
    cViewPlane mFarPlane;    // 0x80
    char mPad90[8];          // 0x90 no known code uses it
};

#endif
