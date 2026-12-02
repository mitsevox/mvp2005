// libeaglSNz.a(irradiance.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// Both unit edges are provisional while the neighboring functions remain unplaced.
#include "eagl/irradiance.h"

using namespace EAGL;

// Starts with no contribution from any light.
Irradiance::Irradiance() {
    Clear();
}

// Resets all irradiance coefficients to zero.
void Irradiance::Clear() {
    for (int i = 0; i < 10; ++i) {
        mCoefficients[i].x = mCoefficients[i].y = mCoefficients[i].z =
            mCoefficients[i].w = 0.0f;
    }
}
