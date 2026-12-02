// Helpers for the batting AI's swing choices, timing and ground-distance tests.
#ifndef BATTERHELPERS_H
#define BATTERHELPERS_H

#include "common/animation/chooser.h"
#include "realcore/realmath.h"

// Draws a scaled random float from the scene generator.
static inline float SampleBatterRandom(cRandomGenerator* generator, float top, const char* file, int line) {
    return generator->Random(1000000, file, line) * top * 0.000001f;
}

// Blends the two swing values at the given fraction.
static inline float BatterInterpolate(float start, float fraction, float end) {
    return start + fraction * (end - start);
}

// Measures the horizontal length of a point in the playing field.
static inline float BatterHorizontalLength(COORD3 point) {
    return Sqrt(point.x * point.x + point.z * point.z);
}

#endif
