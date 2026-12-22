#ifndef EAGL_IRRADIANCE_H
#define EAGL_IRRADIANCE_H

#include "eagl/base.h"
#include "eagl/transform.h"

namespace EAGL {

// The light that falls on a surface from all around, as a quadratic in the surface normal (x, y, z).
// The ten coefficients are, in order, those of 1, x*x, y*y, z*z, x*y, x*z, y*z, x, y and z, each with
// four channels (red, green, blue, alpha). They can be read as vectors or by channel. The method is
// Ramamoorthi and Hanrahan's "An Efficient Representation for Irradiance Environment Maps" (2001).
// Member names are descriptive.
class Irradiance {
public:
    union {
        COORD4 mCoefficients[10];
        float mChannels[10][4];
    };

    Irradiance();
    void Clear();
    void InitByHarmonics(float* harmonics);
    void UpdateCoeffs(COORD4 colour, float weight, float x, float y, float z);
    void AddScaled(const Irradiance& source, Colour colour, float weight);
    void Rotate(Transform transform);
    void UpdateByDirectionalLight(COORD4 direction, COORD4 colour);
};

} // namespace EAGL

#endif
