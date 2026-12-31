// quaternion.h: rotations as quaternions. The file name is ours; the code is in sceneobject.h's
// library file (0x80379324 on).
#ifndef QUATERNION_H
#define QUATERNION_H

#include "realcore/realmath.h"

// A rotation as a quaternion (x, y, z, w). The default constructor (0x80379324) sets all four to 0.
class cQuat : public COORD4 {
public:
    cQuat();
    cQuat(const COORD4& q);
    cQuat(float xValue, float yValue, float zValue, float wValue);
    // The scalar and the vector part.
    cQuat(float scalar, const COORD3& vector);
    cQuat(const cQuat& q);
};

// The turn by angle around an axis.
cQuat QuatFromAxisAngle(const COORD3& axis, float angle);
// The shortest turn from one direction to another (bat.cpp).
cQuat QuatBetween(const COORD3& from, const COORD3& to);
// The angle around the x axis, in radians.
float QuaternionRoll(const cQuat& rotation);
// The three angles of a rotation, in radians.
COORD3 QuaternionToAngles(const cQuat& rotation);

// The identity rotation (0, 0, 0, 1), filled in at startup.
extern cQuat gIdentityQuat;
// The zero quaternion (all four 0), filled in at startup.
extern cQuat gZeroQuat;

#endif
