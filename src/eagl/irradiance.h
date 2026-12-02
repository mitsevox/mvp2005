#ifndef EAGL_IRRADIANCE_H
#define EAGL_IRRADIANCE_H

#include "eagl/base.h"
#include "realcore/realmath.h"

namespace EAGL {

// Lighting coefficients indexed either as vectors or by their individual channels.
// In progress: the target stores 10 four-float coefficients. Member names are descriptive.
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
    void UpdateByDirectionalLight(COORD4 direction, COORD4 colour);
};

} // namespace EAGL

#endif
