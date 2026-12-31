// posemath.h: arithmetic on turns and on the bones of a pose. Every name here is ours
// (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_POSEMATH_H
#define GAMELIB_ANIMLIB_POSEMATH_H

#include "common/animation/quaternion.h"
#include "realcore/realmath.h"
#include <math.h>

// A quaternion that is kept as four plain numbers, for the functions that take a cQuat. The result
// is the function's own copy, so it only lasts for the call it is passed to.
inline const cQuat& AsQuat(COORD4 quat)
{
    return *(cQuat*)&quat;
}

// How long a vector is.
inline float Magnitude(const COORD3& v)
{
    float squared = v.x * v.x + v.y * v.y + v.z * v.z;
    return sqrtf(squared);
}

// The turn that is b followed by a.
inline void MultiplyTurns(const COORD4& a, const COORD4& b, COORD4* turn)
{
    turn->x = a.x * b.w - a.y * b.z + a.z * b.y + a.w * b.x;
    turn->y = a.x * b.z + a.y * b.w - a.z * b.x + a.w * b.y;
    turn->z = -a.x * b.y + a.y * b.x + a.z * b.w + a.w * b.z;
    turn->w = -a.x * b.x - a.y * b.y - a.z * b.z + a.w * b.w;
}

// How alike two turns are: 1 for the same one, and below 0 when one of them goes the long way
// round.
inline float DotProduct(const COORD4& a, const COORD4& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// Mixes two rotations, going the short way round, and makes the result a unit quaternion again.
inline void BlendTurns(const COORD4& from, const COORD4& to, float t, COORD4* result)
{
    float dot; // Not used.
    float fraction = t;
    float scale;
    if (DotProduct(from, to) > 0.0f) {
        result->x = from.x + fraction * (to.x - from.x);
        result->y = from.y + fraction * (to.y - from.y);
        result->z = from.z + fraction * (to.z - from.z);
        result->w = from.w + fraction * (to.w - from.w);
    } else {
        result->x = from.x - fraction * (to.x + from.x);
        result->y = from.y - fraction * (to.y + from.y);
        result->z = from.z - fraction * (to.z + from.z);
        result->w = from.w - fraction * (to.w + from.w);
    }
    float lengthSquared = result->x * result->x + result->y * result->y + result->z * result->z +
                          result->w * result->w;
    scale = 1.0f / sqrtf(lengthSquared);
    result->x *= scale;
    result->y *= scale;
    result->z *= scale;
    result->w *= scale;
}

// A turn to a heading, in radians.
inline void MakeHeadingTurn(COORD4* turn, float heading)
{
    float half = heading * 0.5f;
    turn->x = turn->z = 0.0f;
    turn->y = sinf(half);
    turn->w = cosf(half);
}

// A turn by an angle around an axis of any length.
inline void MakeAxisTurn(const COORD3& axis, float angle, COORD4* turn)
{
    float scale = sinf(angle * 0.5f) / Magnitude(axis);
    turn->x = scale * axis.x;
    turn->y = scale * axis.y;
    turn->z = scale * axis.z;
    turn->w = cosf(angle * 0.5f);
}

// Turns a vector by a quaternion of length one.
inline void TurnVector(const COORD4& q, const COORD3& v, COORD3* turned)
{
    float s = 2.0f;
    float xs = q.x * s;
    float ys = q.y * s;
    float zs = q.z * s;
    float wx = q.w * xs;
    float wy = q.w * ys;
    float wz = q.w * zs;
    float xx = q.x * xs;
    float xy = q.x * ys;
    float xz = q.x * zs;
    float yy = q.y * ys;
    float yz = q.y * zs;
    float zz = q.z * zs;
    turned->x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    turned->y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    turned->z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
}

// A bone's place in a pose: its scale, its rotation as a quaternion and its position, each in
// four of the twelve numbers.
inline void SetBoneScale(float* pose, int bone, const COORD3& scale)
{
    pose += bone * 12;
    pose[0] = scale.x;
    pose[1] = scale.y;
    pose[2] = scale.z;
}

inline void SetBoneRotation(float* pose, int bone, const COORD4& rotation)
{
    pose += bone * 12 + 4;
    pose[0] = rotation.x;
    pose[1] = rotation.y;
    pose[2] = rotation.z;
    pose[3] = rotation.w;
}

inline void GetBoneRotation(const float* pose, int bone, COORD4* rotation)
{
    pose += bone * 12 + 4;
    rotation->x = pose[0];
    rotation->y = pose[1];
    rotation->z = pose[2];
    rotation->w = pose[3];
}

inline void SetBonePosition(float* pose, int bone, const COORD3& position)
{
    pose += bone * 12 + 8;
    pose[0] = position.x;
    pose[1] = position.y;
    pose[2] = position.z;
}

inline void GetBonePosition(const float* pose, int bone, COORD3* position)
{
    pose += bone * 12 + 8;
    position->x = pose[0];
    position->y = pose[1];
    position->z = pose[2];
}

// The smaller of two numbers.
inline float Smaller(float a, float b)
{
    return a > b ? b : a;
}

// The larger of two numbers.
inline float Larger(float a, float b)
{
    return a > b ? a : b;
}

#endif
