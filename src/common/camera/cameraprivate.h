// cameraprivate.h: what the source files of the cameras share. The path and the names are ours.
#ifndef CAMERAPRIVATE_H
#define CAMERAPRIVATE_H

#include "realcore/realmath.h"
#include <math.h>

extern const COORD3 gUnitZ;

float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent,
                              float t);

// The range and the step of a setting that is an angle in radians.
static const char* sAngleRange = "-3.1415,3.1415,.001";

// The angles of a view that looks from one point at another.
static COORD3 GetLookAngles(COORD3 from, COORD3 to) {
    COORD3 angles = gZeroCoord3;
    COORD3 direction = Subtract(to, from);
    COORD3 flat = direction;
    flat.y = 0.0f;
    angles.y = atan2f(direction.x, direction.z);
    angles.x = atan2f(direction.y, Length(flat));
    return angles;
}

#endif
