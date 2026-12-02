// The FIFA 2005 and UEFA maps place floating-point math wrappers in rmtrigfl.cpp.
// The tail is provisional because the related games link additional wrappers.
#include "realcore/realmath.h"
#include <math.h>

// Returns the single-precision square root used by RealMath callers.
float Sqrt(float x) {
    return sqrt(x);
}

// Returns the sine of an angle measured in turns.
float rsin(float turns) {
    return sin(turns * (2.0 * M_PI));
}

// Returns the cosine of an angle measured in turns.
float rcos(float turns) {
    return cos(turns * (2.0 * M_PI));
}

// Supplies both coefficients for a rotation through the angle in turns.
extern "C" void rsincos(const float* turns, float* sine, float* cosine) {
    *sine = rsin(*turns);
    *cosine = rcos(*turns);
}
