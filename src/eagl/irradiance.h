#ifndef EAGL_IRRADIANCE_H
#define EAGL_IRRADIANCE_H

#include "realcore/realmath.h"

namespace EAGL {

// A set of irradiance coefficients. Layout read from its clear and light update.
class Irradiance {
public:
    COORD4 mCoefficients[10];

    Irradiance();
    void Clear();
};

} // namespace EAGL

#endif
