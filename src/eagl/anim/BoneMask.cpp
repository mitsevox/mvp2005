#include "eagl/anim/BoneMask.h"

#include <string.h>

namespace EAGLAnim {

// An animation mask starts uniformly enabled or disabled.
BoneMask::BoneMask(bool enabled) {
    SetAll(enabled);
}

// Selects or excludes the entire skeleton.
void BoneMask::SetAll(bool enabled) {
    if (enabled) {
        memset(mBits, 0xFF, sizeof(mBits));
    } else {
        memset(mBits, 0, sizeof(mBits));
    }
}

// Changes the selection for one bone without disturbing its neighbors.
void BoneMask::SetBone(int bone, bool enabled) {
    if (enabled) {
        mBits[bone >> 5] |= 1U << (bone & 31);
    } else {
        mBits[bone >> 5] &= ~(1U << (bone & 31));
    }
}

} // namespace EAGLAnim
