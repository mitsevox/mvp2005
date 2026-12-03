#ifndef EAGL_SKELETON_H
#define EAGL_SKELETON_H

#include "eagl/transform.h"

namespace EAGLAnim {

// In progress. The skeleton stores a variable number of bone records after its header.
class Skeleton {
public:
    struct StillPose {
        COORD4 scale;
        COORD4 rotation;
        COORD4 translation;
    };

    void GetBoneStillPose(int bone, StillPose* output) const;
    void PostMultiplyBoneSkinTransform(int bone, const EAGL::Transform& transform);

private:
    struct Bone {
        StillPose pose;
        EAGL::Transform skinTransform;
    };

    char mPad00[0x10]; // Header fields outside the single-bone operations.
    Bone mBones[1];
};

} // namespace EAGLAnim

#endif
