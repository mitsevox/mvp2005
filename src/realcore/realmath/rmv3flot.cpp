#include "realcore/realmath.h"
#include <math.h>

// Returns the length of a three-dimensional vector.
float v3length(const COORD3* vector) {
    float lengthSquared = vector->x * vector->x + vector->y * vector->y;
    lengthSquared += vector->z * vector->z;
    return sqrt(lengthSquared);
}
