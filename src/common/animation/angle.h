// angle.h: the way from one angle to another. Every name here is ours (evidence.tsv).
#ifndef ANIMATION_ANGLE_H
#define ANIMATION_ANGLE_H

#include <math.h>

// The angle from b to a, in radians, brought into -pi to pi.
static inline float AngleBetween(float a, float b) {
    float d = a - b;
    d -= (float)floor(d * 0.15915494f + 0.5f) * 6.2831855f;
    return d;
}

// The turn from one heading to another, in radians, from -pi to pi.
static inline float GetTurnBetween(float from, float to)
{
    float turn = AngleBetween(to, from);
    turn = turn > 3.1415927f ? 3.1415927f : turn < -3.1415927f ? -3.1415927f : turn;
    return turn;
}

#endif
