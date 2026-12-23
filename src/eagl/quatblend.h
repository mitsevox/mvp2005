// quatblend.h: mixing two rotations, for the players that mix poses. The file name is ours.
#ifndef EAGL_QUATBLEND_H
#define EAGL_QUATBLEND_H

#include "realcore/realmath.h"

#include <math.h>

// Scales a quaternion to length 1.
static inline void QuatNormalize(COORD4& q) {
    float scale = 1.0f / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    q.x *= scale;
    q.y *= scale;
    q.z *= scale;
    q.w *= scale;
}

// Mixes two rotations the short way round: b counts as -b when it lies in the other half.
static inline void QuatBlend(const COORD4& a, const COORD4& b, float weight, COORD4& result) {
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w > 0.0f) {
        result.x = a.x + weight * (b.x - a.x);
        result.y = a.y + weight * (b.y - a.y);
        result.z = a.z + weight * (b.z - a.z);
        result.w = a.w + weight * (b.w - a.w);
    } else {
        result.x = a.x - weight * (b.x + a.x);
        result.y = a.y - weight * (b.y + a.y);
        result.z = a.z - weight * (b.z + a.z);
        result.w = a.w - weight * (b.w + a.w);
    }
    QuatNormalize(result);
}

#endif
