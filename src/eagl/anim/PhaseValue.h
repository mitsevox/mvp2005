#ifndef EAGL_ANIM_PHASEVALUE_H
#define EAGL_ANIM_PHASEVALUE_H

namespace EAGLAnim {

// A point of the stride, as the phase track gives it: an angle from -180 to 180 degrees.
class PhaseValue {
public:
    PhaseValue() : mValue(0.0f) {}

    float mValue;
};

} // namespace EAGLAnim

#endif
