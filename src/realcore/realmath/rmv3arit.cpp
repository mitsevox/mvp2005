// The FIFA 2005 and UEFA maps place these array operations in rmv3arit.cpp.
// The tail is provisional because the related games also link v3distance.
#include "realcore/realmath.h"

// Adds the same vector to each vector in an array.
extern "C" void v3add(int count, const COORD3* left, const COORD3* right, COORD3* result) {
    for (int i = 0; i < count; i++) {
        result[i].x = left[i].x + right->x;
        result[i].y = left[i].y + right->y;
        result[i].z = left[i].z + right->z;
    }
}

// Subtracts the same vector from each vector in an array.
extern "C" void v3sub(int count, const COORD3* left, const COORD3* right, COORD3* result) {
    for (int i = 0; i < count; i++) {
        result[i].x = left[i].x - right->x;
        result[i].y = left[i].y - right->y;
        result[i].z = left[i].z - right->z;
    }
}

// Applies one scalar to every vector in the array.
extern "C" void v3scale(int count, const COORD3* source, float scale, COORD3* result) {
    for (int i = 0; i < count; i++) {
        result[i].x = source[i].x * scale;
        result[i].y = source[i].y * scale;
        result[i].z = source[i].z * scale;
    }
}
