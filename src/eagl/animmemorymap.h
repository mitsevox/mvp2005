#ifndef EAGL_ANIMMEMORYMAP_H
#define EAGL_ANIMMEMORYMAP_H

#include "eagl/animtypeid.h"

namespace EAGLAnim {

// The common prefix of a loaded channel. In progress: each channel stores its own payload.
class AnimMemoryMap {
public:
    AnimTypeId GetTypeId() const { return mKind; }

    unsigned short mKind;
    unsigned short mDimension;
};

} // namespace EAGLAnim

#endif
