// The related SN maps place v3crossprod, v3unit and v3dot in rmv3math.cpp.
// Between the first two, the target also keeps the wrapper that calls both.
// The tail is provisional because the related layouts carry different extra routines.
#include "realcore/realmath.h"

// Produces the perpendicular vector using the right-hand rule.
extern "C" void v3crossprod(const COORD3* left, const COORD3* right, COORD3* result) {
    float x = left->y * right->z - left->z * right->y;
    float y = left->z * right->x - left->x * right->z;
    float z = left->x * right->y - left->y * right->x;
    result->x = x;
    result->y = y;
    result->z = z;
}

extern "C" void v3unit(const COORD3* source, COORD3* result);

// Produces a unit normal to the plane spanned by the two vectors.
extern "C" void v3unitcrossprod(const COORD3* left, const COORD3* right, COORD3* result) {
    COORD3 cross;
    v3crossprod(left, right, &cross);
    v3unit(&cross, result);
}

// Scales a nonzero vector to unit length.
extern "C" void v3unit(const COORD3* source, COORD3* result) {
    float scale = 1.0f / v3length(source);
    result->x = source->x * scale;
    result->y = source->y * scale;
    result->z = source->z * scale;
}

// Takes one dot product per input against a fixed reference vector.
extern "C" void v3dot(int count, const COORD3* source, const COORD3* vector, float* result) {
    for (int i = 0; i < count; i++) {
        result[i] = source[i].x * vector->x + source[i].y * vector->y + source[i].z * vector->z;
    }
}
