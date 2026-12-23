#ifndef EAGL_SKELETON_H
#define EAGL_SKELETON_H

#include "eagl/transform.h"

namespace EAGLAnim {

class BoneMask;

// A bone's part of a pose: its scale, rotation and translation, 4 floats each.
enum {
    BONE_ROTATION = 4, // Where the rotation starts.
    BONE_TRANSLATION = 8,
    FLOATS_PER_BONE = 12
};

// In progress. The skeleton stores a variable number of bone records after its header.
class Skeleton {
public:
    struct StillPose {
        COORD4 scale;
        COORD4 rotation;
        COORD4 translation;
    };

    // The pose of the bare skeleton, for each bone of the mask (all without one).
    void GetStillPose(float* pose, const BoneMask* mask) const;
    // Turns such a pose into one transform for each bone, in the space of the root.
    void PoseSQTToGlobal(float* pose, EAGL::Transform* output, BoneMask* mask);
    // The same, ready to move the points of the model's skin.
    void PoseSQTToSkin(float* pose, EAGL::Transform* output, BoneMask* mask);
    // Makes the transforms for the skin from those that PoseSQTToGlobal made.
    void PoseGlobalToSkin(EAGL::Transform* global, EAGL::Transform* output, BoneMask* mask);
    // Mirrors a pose for the bones from first to last: each bone trades places with its partner on
    // the other side of the body. Without keepRoot the root is also turned half a circle.
    void MirrorPose(int first, int last, float* pose, float* output, bool keepRoot);
    // The same for every bone of the mask, or for the whole pose without one.
    void MirrorPose(float* pose, float* output, bool keepRoot, const BoneMask* mask);
    void GetBoneStillPose(int bone, StillPose* output) const;
    void PostMultiplyBoneSkinTransform(int bone, const EAGL::Transform& transform);

    int GetBoneCount() const { return mBoneCount; }
    void GetBoneSkinTransform(int bone, EAGL::Transform* output) const {
        *output = mBones[bone].skinTransform;
    }
    void SetBoneSkinTransform(int bone, const EAGL::Transform& transform) {
        mBones[bone].skinTransform = transform;
    }

private:
    struct Bone {
        COORD3 scale;
        int parent; // Negative for the root.
        COORD4 rotation;
        COORD3 translation;
        int mirrorBone; // Its partner on the other side of the body, or the bone itself.
        EAGL::Transform skinTransform; // From the space of the model to that of the bone.
    };

    char mPad00[8]; // Header fields that the functions known so far don't use.
    int mBoneCount;
    float* mScaleW; // The fourth number of each bone's scale. Null when all are 1.
    Bone mBones[1];
};

} // namespace EAGLAnim

#endif
