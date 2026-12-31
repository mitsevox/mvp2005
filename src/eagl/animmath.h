#ifndef EAGL_ANIMMATH_H
#define EAGL_ANIMMATH_H

#include "eagl/quatblend.h"
#include "realcore/realmath.h"

#include <math.h>

namespace EAGLAnim {

static inline float DegToRad(float degrees) {
    return degrees * 0.017453292f;
}

// Turns three angles about x, y and z into a rotation.
static inline void EulerToQuat(const float* angles, float* quat) {
    float x = angles[0] * 0.5f;
    float y = angles[1] * 0.5f;
    float z = angles[2] * 0.5f;
    float cosX = cosf(x);
    float cosY = cosf(y);
    float cosZ = cosf(z);
    float sinX = sinf(x);
    float sinY = sinf(y);
    float sinZ = sinf(z);
    float cosXCosZ = cosX * cosZ;
    float sinXCosZ = sinX * cosZ;
    float cosXSinZ = cosX * sinZ;
    float sinXSinZ = sinX * sinZ;
    quat[0] = cosY * sinXCosZ - sinY * cosXSinZ;
    quat[1] = cosY * sinXSinZ + sinY * cosXCosZ;
    quat[2] = cosY * cosXSinZ - sinY * sinXCosZ;
    quat[3] = cosY * cosXCosZ + sinY * sinXSinZ;
}

// Mixes two rotations part by part, without the way round or the length.
static inline void Lerp(const COORD4& from, const COORD4& to, float weight, COORD4& result) {
    result.x = weight * (to.x - from.x) + from.x;
    result.y = weight * (to.y - from.y) + from.y;
    result.z = weight * (to.z - from.z) + from.z;
    result.w = weight * (to.w - from.w) + from.w;
}

// Mixes two values.
static inline float Lerp(float from, float to, float weight) {
    return (to - from) * weight + from;
}

// Mixes two rotations part by part and brings the result back to length 1.
static inline void LerpNormalize(const COORD4& from, const COORD4& to, float weight,
                                 COORD4& result) {
    COORD4 blended;
    Lerp(from, to, weight, blended);
    QuatNormalize(blended);
    result = blended;
}

// Quaternions are (x, y, z, w), w the scalar part.

// The rotation a followed by the rotation b. The result can't be one of the inputs.
static inline void QuatMultiply(const COORD4* a, const COORD4* b, COORD4* result) {
    result->x = a->x * b->w - a->y * b->z + a->z * b->y + a->w * b->x;
    result->y = a->x * b->z + a->y * b->w - a->z * b->x + a->w * b->y;
    result->z = -a->x * b->y + a->y * b->x + a->z * b->w + a->w * b->z;
    result->w = -a->x * b->x - a->y * b->y - a->z * b->z + a->w * b->w;
}

// Turns a point by a rotation.
static inline void QuatRotatePoint(const COORD4& q, const COORD4& point, COORD4& result) {
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float wx = q.w * x2;
    float wy = q.w * y2;
    float wz = q.w * z2;
    float xx = q.x * x2;
    float xy = q.x * y2;
    float xz = q.x * z2;
    float yy = q.y * y2;
    float yz = q.y * z2;
    float zz = q.z * z2;

    result.x = point.x * (1.0f - (yy + zz)) + point.y * (xy - wz) + point.z * (xz + wy);
    result.y = point.x * (xy + wz) + point.y * (1.0f - (xx + zz)) + point.z * (yz - wx);
    result.z = point.x * (xz - wy) + point.y * (yz + wx) + point.z * (1.0f - (xx + yy));
    result.w = 1.0f;
}

// The rotation about the y axis that takes one ground direction to another.
static inline void QuatFromFacings(const float* from, const float* to, COORD4& result) {
    float cosine = (from[0] * to[0] + from[1] * to[1]) /
                   (sqrtf(from[0] * from[0] + from[1] * from[1]) *
                    sqrtf(to[0] * to[0] + to[1] * to[1]));
    float half = (cosine + 1.0f) * 0.5f;
    result.x = 0.0f;
    result.y = sqrtf(1.0f - half);
    result.z = 0.0f;
    result.w = sqrtf(half);
    if (from[0] * to[1] - from[1] * to[0] > 0.0f) {
        result.y = -result.y;
    }
}

// How many whole ranges a time lies outside of the range. Past the end the range just finished
// counts too.
static inline int CountCycles(float time, float start, float end) {
    float duration = end - start;
    if (time < start) {
        time = start - time;
        return (int)(time / duration);
    }
    if (time >= end) {
        time -= end;
        return (int)(time / duration) + 1;
    }
    return 0;
}

// Brings a time outside the range back into it, whole ranges at a time.
static inline float WrapTime(float time, float start, float end) {
    float duration = end - start;
    float over;
    int cycles;
    if (time < start) {
        over = start - time;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return end - rest;
    } else if (time >= end) {
        over = time - end;
        cycles = (int)(over / duration);
        float rest = over - cycles * duration;
        return start + rest;
    }
    return time;
}

} // namespace EAGLAnim

#endif
