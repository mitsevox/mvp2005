// viewvolume.h: what the camera can see of the scene, between six planes. The file name is ours.
#ifndef VIEWVOLUME_H
#define VIEWVOLUME_H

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
    // The angles between the middle of the picture and its sides. The left and the bottom are below zero.
    // No known code reads the cosines.
    float mTanLeft;   // 0x00
    float mCosLeft;   // 0x04
    float mTanRight;  // 0x08
    float mCosRight;  // 0x0C
    float mTanTop;    // 0x10
    float mCosTop;    // 0x14
    float mTanBottom; // 0x18
    float mCosBottom; // 0x1C
    // How far each side is from the middle of the view port. 1 is where it is when nothing is off the
    // screen.
    float mLeft;      // 0x20
    float mRight;     // 0x24
    float mTop;       // 0x28
    float mBottom;    // 0x2C
    cViewPlane mTopPlane;    // 0x30
    cViewPlane mBottomPlane; // 0x40
    cViewPlane mLeftPlane;   // 0x50
    cViewPlane mRightPlane;  // 0x60
    cViewPlane mNearPlane;   // 0x70
    cViewPlane mFarPlane;    // 0x80
    char mPad90[8];          // 0x90 no known code uses it
};

#endif
