#pragma implementation "scratchbuffer.h"

#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/eventnametable.h"
#include "eagl/quatblend.h"
#include "eagl/scratchbuffer.h"
#include "eagl/skeleton.h"

#include <string.h>

extern "C" char* gUnk80627284;

void Multiply(EAGL::Transform* result, const EAGL::Transform* parent, const EAGL::Transform* local);

namespace EAGLAnim {

// The product that poses are turned into transforms with.
void (*gMultiply)(EAGL::Transform*, const EAGL::Transform*, const EAGL::Transform*) = Multiply;

// The pool that InitInternal makes.
MemoryPoolManager* gDefaultPoolManager = 0;

// The pool in use: the game can put its own here before InitInternal.
MemoryPoolManager* gMemoryPoolManager = 0;

ScratchBuffer ScratchBuffer::sBuffers[NUM_BUFFERS];

// Swaps the two sides of the body: a bone's partner gets its scale, rotation and translation,
// mirrored in z. In place, each pair is swapped once and a bone in the middle is only mirrored. The
// scales are left where they are then.
void Skeleton::MirrorPose(float* pose, float* output, bool keepRoot, const BoneMask* mask) {
    int count = mBoneCount;
    int i;
    StillPose* out;
    if (mask != 0) {
        if (pose == output) {
            for (i = 0; i < count; i++) {
                if (mask->IsBoneSet(i)) {
                    int partner = mBones[i].mirrorBone;
                    if (partner > i) {
                        StillPose* other = (StillPose*)&output[i * FLOATS_PER_BONE];
                        out = (StillPose*)&output[partner * FLOATS_PER_BONE];
                        float old = out->rotation.x;
                        out->rotation.x = -other->rotation.x;
                        other->rotation.x = -old;
                        old = out->rotation.y;
                        out->rotation.y = -other->rotation.y;
                        other->rotation.y = -old;
                        old = out->rotation.z;
                        out->rotation.z = other->rotation.z;
                        other->rotation.z = old;
                        old = out->rotation.w;
                        out->rotation.w = other->rotation.w;
                        other->rotation.w = old;
                        old = out->translation.x;
                        out->translation.x = other->translation.x;
                        other->translation.x = old;
                        old = out->translation.y;
                        out->translation.y = other->translation.y;
                        other->translation.y = old;
                        old = out->translation.z;
                        out->translation.z = -other->translation.z;
                        other->translation.z = -old;
                    } else if (partner == i) {
                        out = (StillPose*)&output[i * FLOATS_PER_BONE];
                        out->rotation.x = -out->rotation.x;
                        out->rotation.y = -out->rotation.y;
                        out->translation.z = -out->translation.z;
                    }
                }
            }
        } else {
            for (i = 0; i < count; i++) {
                if (mask->IsBoneSet(i)) {
                    const StillPose* in = (const StillPose*)&pose[i * FLOATS_PER_BONE];
                    out = (StillPose*)&output[mBones[i].mirrorBone * FLOATS_PER_BONE];
                    out->scale.x = in->scale.x;
                    out->scale.y = in->scale.y;
                    out->scale.z = in->scale.z;
                    out->rotation.x = -in->rotation.x;
                    out->rotation.y = -in->rotation.y;
                    out->rotation.z = in->rotation.z;
                    out->rotation.w = in->rotation.w;
                    out->translation.x = in->translation.x;
                    out->translation.y = in->translation.y;
                    out->translation.z = -in->translation.z;
                }
            }
        }
    } else {
        if (pose == output) {
            for (i = 0; i < count; i++) {
                int partner = mBones[i].mirrorBone;
                if (partner > i) {
                    StillPose* other = (StillPose*)&output[i * FLOATS_PER_BONE];
                    out = (StillPose*)&output[partner * FLOATS_PER_BONE];
                    float old = out->rotation.x;
                    out->rotation.x = -other->rotation.x;
                    other->rotation.x = -old;
                    old = out->rotation.y;
                    out->rotation.y = -other->rotation.y;
                    other->rotation.y = -old;
                    old = out->rotation.z;
                    out->rotation.z = other->rotation.z;
                    other->rotation.z = old;
                    old = out->rotation.w;
                    out->rotation.w = other->rotation.w;
                    other->rotation.w = old;
                    old = out->translation.x;
                    out->translation.x = other->translation.x;
                    other->translation.x = old;
                    old = out->translation.y;
                    out->translation.y = other->translation.y;
                    other->translation.y = old;
                    old = out->translation.z;
                    out->translation.z = -other->translation.z;
                    other->translation.z = -old;
                } else if (partner == i) {
                    out = (StillPose*)&output[i * FLOATS_PER_BONE];
                    out->rotation.x = -out->rotation.x;
                    out->rotation.y = -out->rotation.y;
                    out->translation.z = -out->translation.z;
                }
            }
        } else {
            for (i = 0; i < count; i++) {
                const StillPose* in = (const StillPose*)&pose[i * FLOATS_PER_BONE];
                out = (StillPose*)&output[mBones[i].mirrorBone * FLOATS_PER_BONE];
                out->scale.x = in->scale.x;
                out->scale.y = in->scale.y;
                out->scale.z = in->scale.z;
                out->rotation.x = -in->rotation.x;
                out->rotation.y = -in->rotation.y;
                out->rotation.z = in->rotation.z;
                out->rotation.w = in->rotation.w;
                out->translation.x = in->translation.x;
                out->translation.y = in->translation.y;
                out->translation.z = -in->translation.z;
            }
        }
    }
    if (!keepRoot) {
        out = (StillPose*)output;
        COORD4 rotation = out->rotation;
        out->rotation.x = rotation.z;
        out->rotation.y = rotation.w;
        out->rotation.z = -rotation.x;
        out->rotation.w = -rotation.y;
        out->translation.x = -out->translation.x;
        out->translation.z = -out->translation.z;
    }
}

// The same for a run of bones, without a mask.
void Skeleton::MirrorPose(int first, int last, float* pose, float* output, bool keepRoot) {
    int i;
    StillPose* out;
    if (pose == output) {
        for (i = first; i <= last; i++) {
            int partner = mBones[i].mirrorBone;
            if (partner > i) {
                StillPose* other = (StillPose*)&output[i * FLOATS_PER_BONE];
                out = (StillPose*)&output[partner * FLOATS_PER_BONE];
                float old = out->rotation.x;
                out->rotation.x = -other->rotation.x;
                other->rotation.x = -old;
                old = out->rotation.y;
                out->rotation.y = -other->rotation.y;
                other->rotation.y = -old;
                old = out->rotation.z;
                out->rotation.z = other->rotation.z;
                other->rotation.z = old;
                old = out->rotation.w;
                out->rotation.w = other->rotation.w;
                other->rotation.w = old;
                old = out->translation.x;
                out->translation.x = other->translation.x;
                other->translation.x = old;
                old = out->translation.y;
                out->translation.y = other->translation.y;
                other->translation.y = old;
                old = out->translation.z;
                out->translation.z = -other->translation.z;
                other->translation.z = -old;
            } else if (partner == i) {
                out = (StillPose*)&output[i * FLOATS_PER_BONE];
                out->rotation.x = -out->rotation.x;
                out->rotation.y = -out->rotation.y;
                out->translation.z = -out->translation.z;
            }
        }
    } else {
        for (i = first; i <= last; i++) {
            const StillPose* in = (const StillPose*)&pose[i * FLOATS_PER_BONE];
            out = (StillPose*)&output[mBones[i].mirrorBone * FLOATS_PER_BONE];
            out->scale.x = in->scale.x;
            out->scale.y = in->scale.y;
            out->scale.z = in->scale.z;
            out->rotation.x = -in->rotation.x;
            out->rotation.y = -in->rotation.y;
            out->rotation.z = in->rotation.z;
            out->rotation.w = in->rotation.w;
            out->translation.x = in->translation.x;
            out->translation.y = in->translation.y;
            out->translation.z = -in->translation.z;
        }
    }
    if (!keepRoot) {
        out = (StillPose*)output;
        COORD4 rotation = out->rotation;
        out->rotation.x = rotation.z;
        out->rotation.y = rotation.w;
        out->rotation.z = -rotation.x;
        out->rotation.w = -rotation.y;
        out->translation.x = -out->translation.x;
        out->translation.z = -out->translation.z;
    }
}

// Each bone's transform is its own scale, rotation and translation, then that of its parent, which
// comes before it in the skeleton.
void Skeleton::PoseSQTToGlobal(float* pose, EAGL::Transform* output, BoneMask* mask) {
    if (mask != 0) {
        int count = mBoneCount;
        StillPose* bone = (StillPose*)pose;
        for (int i = 0; i < count; i++) {
            if (mask->IsBoneSet(i)) {
                output[i].BuildSQT(bone->scale.x, bone->scale.y, bone->scale.z, bone->rotation.x,
                                   bone->rotation.y, bone->rotation.z, bone->rotation.w,
                                   bone->translation.x, bone->translation.y, bone->translation.z);
                output[i].m.m44[0][0] *= bone->scale.w;
                output[i].m.m44[1][0] *= bone->scale.w;
                output[i].m.m44[2][0] *= bone->scale.w;
                int parent = mBones[i].parent;
                if (parent >= 0) {
                    gMultiply(&output[i], &output[parent], &output[i]);
                }
            }
            bone++;
        }
    } else {
        int count = mBoneCount;
        StillPose* bone = (StillPose*)pose;
        for (int i = 0; i < count; i++) {
            output[i].BuildSQT(bone->scale.x, bone->scale.y, bone->scale.z, bone->rotation.x,
                               bone->rotation.y, bone->rotation.z, bone->rotation.w,
                               bone->translation.x, bone->translation.y, bone->translation.z);
            output[i].m.m44[0][0] *= bone->scale.w;
            output[i].m.m44[1][0] *= bone->scale.w;
            output[i].m.m44[2][0] *= bone->scale.w;
            int parent = mBones[i].parent;
            if (parent >= 0) {
                gMultiply(&output[i], &output[parent], &output[i]);
            }
            bone++;
        }
    }
}

// The skin's points are stored in the space of the whole model, so each bone first takes them to
// its own space. The result is turned over, rows for columns, as the graphics chip reads it.
// The mask doesn't save the first step: every bone gets its transform.
void Skeleton::PoseSQTToSkin(float* pose, EAGL::Transform* output, BoneMask* mask) {
    if (mask != 0) {
        int count = mBoneCount;
        PoseSQTToGlobal(pose, output, 0);
        for (int i = 0; i < count; i++) {
            if (mask->IsBoneSet(i)) {
                gMultiply(&output[i], &output[i], &mBones[i].skinTransform);
                output[i].Transpose();
            }
        }
    } else {
        int count = mBoneCount;
        PoseSQTToGlobal(pose, output, 0);
        for (int i = 0; i < count; i++) {
            gMultiply(&output[i], &output[i], &mBones[i].skinTransform);
            output[i].Transpose();
        }
    }
}

// Writes the pose in which the model was built.
void Skeleton::GetStillPose(float* pose, const BoneMask* mask) const {
    int count = mBoneCount;
    StillPose* out = (StillPose*)pose;
    int i;
    if (mask != 0) {
        if (mScaleW != 0) {
            for (i = 0; i < count; i++) {
                if (mask->IsBoneSet(i)) {
                    const Bone& bone = mBones[i];
                    out->scale.x = bone.scale.x;
                    out->scale.y = bone.scale.y;
                    out->scale.z = bone.scale.z;
                    out->scale.w = mScaleW[i];
                    out->rotation.x = bone.rotation.x;
                    out->rotation.y = bone.rotation.y;
                    out->rotation.z = bone.rotation.z;
                    out->rotation.w = bone.rotation.w;
                    out->translation.x = bone.translation.x;
                    out->translation.y = bone.translation.y;
                    out->translation.z = bone.translation.z;
                    out->translation.w = 1.0f;
                }
                out++;
            }
        } else {
            for (i = 0; i < count; i++) {
                if (mask->IsBoneSet(i)) {
                    const Bone& bone = mBones[i];
                    out->scale.x = bone.scale.x;
                    out->scale.y = bone.scale.y;
                    out->scale.z = bone.scale.z;
                    out->scale.w = 1.0f;
                    out->rotation.x = bone.rotation.x;
                    out->rotation.y = bone.rotation.y;
                    out->rotation.z = bone.rotation.z;
                    out->rotation.w = bone.rotation.w;
                    out->translation.x = bone.translation.x;
                    out->translation.y = bone.translation.y;
                    out->translation.z = bone.translation.z;
                    out->translation.w = 1.0f;
                }
                out++;
            }
        }
    } else {
        if (mScaleW != 0) {
            for (i = 0; i < count; i++) {
                const Bone& bone = mBones[i];
                out->scale.x = bone.scale.x;
                out->scale.y = bone.scale.y;
                out->scale.z = bone.scale.z;
                out->scale.w = mScaleW[i];
                out->rotation.x = bone.rotation.x;
                out->rotation.y = bone.rotation.y;
                out->rotation.z = bone.rotation.z;
                out->rotation.w = bone.rotation.w;
                out->translation.x = bone.translation.x;
                out->translation.y = bone.translation.y;
                out->translation.z = bone.translation.z;
                out->translation.w = 1.0f;
                out++;
            }
        } else {
            for (i = 0; i < count; i++) {
                const Bone& bone = mBones[i];
                out->scale.x = bone.scale.x;
                out->scale.y = bone.scale.y;
                out->scale.z = bone.scale.z;
                out->scale.w = 1.0f;
                out->rotation.x = bone.rotation.x;
                out->rotation.y = bone.rotation.y;
                out->rotation.z = bone.rotation.z;
                out->rotation.w = bone.rotation.w;
                out->translation.x = bone.translation.x;
                out->translation.y = bone.translation.y;
                out->translation.z = bone.translation.z;
                out->translation.w = 1.0f;
                out++;
            }
        }
    }
}

// The second step of PoseSQTToSkin.
void Skeleton::PoseGlobalToSkin(EAGL::Transform* global, EAGL::Transform* output, BoneMask* mask) {
    int count = mBoneCount;
    if (mask != 0) {
        for (int i = 0; i < count; i++) {
            if (mask->IsBoneSet(i)) {
                gMultiply(&output[i], &global[i], &mBones[i].skinTransform);
                output[i].Transpose();
            }
        }
    } else {
        for (int i = 0; i < count; i++) {
            gMultiply(&output[i], &global[i], &mBones[i].skinTransform);
            output[i].Transpose();
        }
    }
}

// Returns a bone's still pose with homogeneous scale and translation.
void Skeleton::GetBoneStillPose(int bone, StillPose* output) const {
    const Bone& pose = mBones[bone];
    output->scale.x = pose.scale.x;
    output->scale.y = pose.scale.y;
    output->scale.z = pose.scale.z;
    output->scale.w = 1.0f;
    output->rotation.x = pose.rotation.x;
    output->rotation.y = pose.rotation.y;
    output->rotation.z = pose.rotation.z;
    output->rotation.w = pose.rotation.w;
    output->translation.x = pose.translation.x;
    output->translation.y = pose.translation.y;
    output->translation.z = pose.translation.z;
    output->translation.w = 1.0f;
}

// Updates the bone's stored skin transform in row-vector order.
void Skeleton::PostMultiplyBoneSkinTransform(int bone, const EAGL::Transform& transform) {
    mBones[bone].skinTransform.PostMult(transform);
}

// Mixes two positions.
static inline void PositionBlend(const COORD4& a, const COORD4& b, float weight, COORD4& result) {
    result.x = a.x + weight * (b.x - a.x);
    result.y = a.y + weight * (b.y - a.y);
    result.z = a.z + weight * (b.z - a.z);
}

// Mixes the rotations and the translations of two poses. The scales of the output are not written.
void FnPoseBlender::Blend(int boneCount, float weight, const float* from, const float* to,
                          float* output, const BoneMask* mask) {
    int bone;
    if (mask == 0) {
        int channel = 0;
        for (bone = 0; bone < boneCount; bone++) {
            channel += 4;
            QuatBlend(*(const COORD4*)&from[channel], *(const COORD4*)&to[channel], weight,
                      *(COORD4*)&output[channel]);
            channel += 4;
            PositionBlend(*(const COORD4*)&from[channel], *(const COORD4*)&to[channel], weight,
                          *(COORD4*)&output[channel]);
            channel += 4;
        }
    } else {
        int channel = 0;
        for (bone = 0; bone < boneCount; bone++) {
            channel += 4;
            if (mask->IsBoneSet(bone)) {
                QuatBlend(*(const COORD4*)&from[channel], *(const COORD4*)&to[channel], weight,
                          *(COORD4*)&output[channel]);
                channel += 4;
                PositionBlend(*(const COORD4*)&from[channel], *(const COORD4*)&to[channel], weight,
                              *(COORD4*)&output[channel]);
                channel += 4;
            } else {
                channel += 8;
            }
        }
    }
}

// Moves the bone in the pose by mAlign, so that the second animation goes on where the first one
// has brought it.
inline void FnPoseBlender::AlignBone(float* pose, int index) {
    Skeleton::StillPose* bone = (Skeleton::StillPose*)&pose[index * FLOATS_PER_BONE];
    EAGL::Transform transform;
    transform.BuildSQT(bone->scale.x, bone->scale.y, bone->scale.z, bone->rotation.x,
                       bone->rotation.y, bone->rotation.z, bone->rotation.w, bone->translation.x,
                       bone->translation.y, bone->translation.z);
    transform.PostMult(mAlign);
    COORD4 rotation;
    COORD4 translation;
    transform.ExtractQuatTrans(&rotation, &translation);
    bone->rotation.x = rotation.x;
    bone->rotation.y = rotation.y;
    bone->rotation.z = rotation.z;
    bone->rotation.w = rotation.w;
    bone->translation.x = translation.x;
    bone->translation.y = translation.y;
    bone->translation.z = translation.z;
}

// Before the blend this is the first player's pose and after it the second's. In between the
// rotations are mixed, and of the translations only one: that of the aligned bone, or of the root
// when no bone is aligned. The other bones keep the translation that the output had.
// EA bug: the aligned bone's translation is looked for at mAlignBone + BONE_TRANSLATION, without
// the FLOATS_PER_BONE for each bone before it. That is right only for the root.
bool FnPoseBlender::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (time <= mBlendStart) {
        if (!mFrom->EvalSQT(time - mFromStart, pose, mask)) {
            return false;
        }
    } else if (time >= mBlendEnd) {
        if (!mTo->EvalSQT(time - mToStart, pose, mask)) {
            return false;
        }
        if (mAlignBone >= 0 && (mask == 0 || mask->IsBoneSet(mAlignBone))) {
            AlignBone(pose, mAlignBone);
        }
    } else {
        float weight = (time - mBlendStart) / mBlendLength;
        if (mFillFromPose) {
            mSkeleton->GetStillPose(mFromPose, mask);
        }
        if (mFillToPose) {
            mSkeleton->GetStillPose(mToPose, mask);
        }
        if (!mFrom->EvalSQT(time - mFromStart, mFromPose, mask)) {
            return false;
        }
        if (!mTo->EvalSQT(time - mToStart, mToPose, mask)) {
            return false;
        }
        int bone;
        if (mask == 0) {
            if (mAlignBone >= 0) {
                for (bone = mSkeleton->GetBoneCount() - 1; bone >= 0; bone--) {
                    if (bone == mAlignBone) {
                        AlignBone(mToPose, bone);
                        PositionBlend(*(const COORD4*)&mFromPose[mAlignBone + BONE_TRANSLATION],
                                      *(const COORD4*)&mToPose[mAlignBone + BONE_TRANSLATION], weight,
                                      *(COORD4*)&pose[mAlignBone + BONE_TRANSLATION]);
                    }
                    int channel = bone * FLOATS_PER_BONE + BONE_ROTATION;
                    QuatBlend(*(const COORD4*)&mFromPose[channel],
                              *(const COORD4*)&mToPose[channel], weight,
                              *(COORD4*)&pose[channel]);
                }
            } else {
                for (bone = mSkeleton->GetBoneCount() - 1; bone >= 0; bone--) {
                    int channel = bone * FLOATS_PER_BONE + BONE_ROTATION;
                    QuatBlend(*(const COORD4*)&mFromPose[channel],
                              *(const COORD4*)&mToPose[channel], weight,
                              *(COORD4*)&pose[channel]);
                }
                PositionBlend(*(const COORD4*)&mFromPose[BONE_TRANSLATION],
                              *(const COORD4*)&mToPose[BONE_TRANSLATION], weight,
                              *(COORD4*)&pose[BONE_TRANSLATION]);
            }
        } else {
            if (mAlignBone >= 0) {
                for (bone = mSkeleton->GetBoneCount() - 1; bone >= 0; bone--) {
                    if (mask->IsBoneSet(bone)) {
                        if (bone == mAlignBone) {
                            AlignBone(mToPose, bone);
                            PositionBlend(*(const COORD4*)&mFromPose[mAlignBone + BONE_TRANSLATION],
                                          *(const COORD4*)&mToPose[mAlignBone + BONE_TRANSLATION], weight,
                                          *(COORD4*)&pose[mAlignBone + BONE_TRANSLATION]);
                        }
                        int channel = bone * FLOATS_PER_BONE + BONE_ROTATION;
                        QuatBlend(*(const COORD4*)&mFromPose[channel],
                                  *(const COORD4*)&mToPose[channel], weight,
                                  *(COORD4*)&pose[channel]);
                    }
                }
            } else {
                for (bone = mSkeleton->GetBoneCount() - 1; bone >= 0; bone--) {
                    if (mask->IsBoneSet(bone)) {
                        int channel = bone * FLOATS_PER_BONE + BONE_ROTATION;
                        QuatBlend(*(const COORD4*)&mFromPose[channel],
                                  *(const COORD4*)&mToPose[channel], weight,
                                  *(COORD4*)&pose[channel]);
                    }
                }
                if (mask->IsBoneSet(0)) {
                    PositionBlend(*(const COORD4*)&mFromPose[BONE_TRANSLATION],
                                  *(const COORD4*)&mToPose[BONE_TRANSLATION], weight,
                                  *(COORD4*)&pose[BONE_TRANSLATION]);
                }
            }
        }
    }
    return true;
}

// The same for all bones, with players that also need the time of the last frame. EA's bug with the
// aligned bone's translation is here too.
void FnPoseBlender::Eval(float previousTime, float time, float* values) {
    if (time <= mBlendStart) {
        mFrom->Eval(previousTime - mFromStart, time - mFromStart, values);
    } else if (time >= mBlendEnd) {
        mTo->Eval(previousTime - mToStart, time - mToStart, values);
        if (mAlignBone >= 0) {
            AlignBone(values, mAlignBone);
        }
    } else {
        float weight = (time - mBlendStart) / mBlendLength;
        if (mFillFromPose) {
            mSkeleton->GetStillPose(mFromPose, 0);
        }
        if (mFillToPose) {
            mSkeleton->GetStillPose(mToPose, 0);
        }
        mFrom->Eval(previousTime - mFromStart, time - mFromStart, mFromPose);
        mTo->Eval(previousTime - mToStart, time - mToStart, mToPose);
        if (mAlignBone >= 0) {
            for (int bone = mSkeleton->GetBoneCount() - 1; bone >= 0; bone--) {
                if (bone == mAlignBone) {
                    AlignBone(mToPose, bone);
                    PositionBlend(*(const COORD4*)&mFromPose[mAlignBone + BONE_TRANSLATION],
                                  *(const COORD4*)&mToPose[mAlignBone + BONE_TRANSLATION], weight,
                                  *(COORD4*)&values[mAlignBone + BONE_TRANSLATION]);
                }
                int channel = bone * FLOATS_PER_BONE + BONE_ROTATION;
                QuatBlend(*(const COORD4*)&mFromPose[channel],
                          *(const COORD4*)&mToPose[channel], weight,
                          *(COORD4*)&values[channel]);
            }
        } else {
            for (int channel = (mSkeleton->GetBoneCount() - 1) * FLOATS_PER_BONE + BONE_ROTATION;
                 channel >= BONE_ROTATION; channel -= FLOATS_PER_BONE) {
                QuatBlend(*(const COORD4*)&mFromPose[channel],
                          *(const COORD4*)&mToPose[channel], weight,
                          *(COORD4*)&values[channel]);
            }
            PositionBlend(*(const COORD4*)&mFromPose[BONE_TRANSLATION],
                          *(const COORD4*)&mToPose[BONE_TRANSLATION], weight,
                          *(COORD4*)&values[BONE_TRANSLATION]);
        }
    }
}

// The players and the poses belong to whoever set the blend up.
FnPoseBlender::~FnPoseBlender() {
}

void FnPoseBlender::operator delete(void* pointer, unsigned int size) {
    EAGLInternal::EAGLFree(pointer, size);
}

// Gives the number of the event that a variable in a loaded file names, as "event.x" or
// "csisEvent.x". A name that is new gets the next free number. Returns false for a variable that is
// not an event.
bool EventNameTable::GetEventIndex(const char* variable, int* index) {
    unsigned short& count = mCount;
    int prefixLength = 6;
    if (variable != 0) {
        bool isEvent = false;
        if (strstr(variable, "event.") == variable) {
            isEvent = true;
        } else if (strstr(variable, "csisEvent.") == variable) {
            isEvent = true;
            prefixLength = 10;
        }
        if (isEvent) {
            const char* name = variable + prefixLength;
            int insertionIndex;
            int i;
            *index = Find(name, &insertionIndex);
            if (*index >= 0) {
                return true;
            }
            if (count + 1 < mCapacity) {
                for (i = count; i >= insertionIndex; i--) {
                    if (i > 0) {
                        mEntries[i] = mEntries[i - 1];
                    }
                }
                mEntries[insertionIndex].name =
                    (char*)EAGLInternal::EAGLMalloc(strlen(name) + 1, "eventName");
                strcpy(mEntries[insertionIndex].name, name);
                mNames[count] = mEntries[insertionIndex].name;
                mEntries[insertionIndex].index = count;
                count++;
            } else {
                Entry* oldEntries = mEntries;
                char** oldNames = mNames;
                int oldCapacity = mCapacity;
                mCapacity += mGrowBy;
                mEntries = (Entry*)EAGLInternal::EAGLMalloc(mCapacity * sizeof(Entry),
                                                            "eventMapping");
                mNames = (char**)EAGLInternal::EAGLMalloc(mCapacity * sizeof(char*), "eventNames");
                for (i = count; i >= insertionIndex; i--) {
                    if (i > 0) {
                        mEntries[i] = oldEntries[i - 1];
                    }
                }
                for (i = insertionIndex - 1; i >= 0; i--) {
                    mEntries[i] = oldEntries[i];
                }
                mEntries[insertionIndex].name =
                    (char*)EAGLInternal::EAGLMalloc(strlen(name) + 1, "eventName");
                strcpy(mEntries[insertionIndex].name, name);
                mNames[count] = mEntries[insertionIndex].name;
                memcpy(mNames, oldNames, count * sizeof(char*));
                mEntries[insertionIndex].index = count;
                if (oldEntries != 0) {
                    EAGLInternal::EAGLFree(oldEntries, oldCapacity * sizeof(Entry));
                }
                if (oldNames != 0) {
                    EAGLInternal::EAGLFree(oldNames, oldCapacity * sizeof(char*));
                }
                count++;
            }
            *index = count - 1;
            return true;
        }
    }
    return false;
}

// Frees the names, which both lists point to, and then the lists.
void EventNameTable::FreeEntries() {
    if (mEntries != 0) {
        for (int i = mCount - 1; i >= 0; i--) {
            char* name = mEntries[i].name;
            if (name != 0) {
                EAGLInternal::EAGLFree(name, strlen(name) + 1);
            }
        }
        EAGLInternal::EAGLFree(mEntries, mCapacity * sizeof(Entry));
    }
    if (mNames != 0) {
        EAGLInternal::EAGLFree(mNames, mCapacity * sizeof(char*));
    }
}

// Returns the matching index, or writes the insertion index and returns -1 on a miss.
int EventNameTable::Find(const char* name, int* insertionIndex) const {
    *insertionIndex = 0;
    int last = mCount - 1;
    while (*insertionIndex <= last) {
        int middle = (*insertionIndex + last) >> 1;
        int order = strcmp(name, mEntries[middle].name);
        if (order > 0) {
            *insertionIndex = middle + 1;
        } else if (order < 0) {
            last = middle - 1;
        } else {
            return mEntries[middle].index;
        }
    }
    return -1;
}

} // namespace EAGLAnim

// Sets result to local times parent. The result may be one of the two.
void Multiply(EAGL::Transform* result, const EAGL::Transform* parent, const EAGL::Transform* local) {
    EAGL::Transform product;
    product.m.m44[0][0] = local->m.m44[0][0] * parent->m.m44[0][0] + local->m.m44[0][1] * parent->m.m44[1][0] +
                          local->m.m44[0][2] * parent->m.m44[2][0] + local->m.m44[0][3] * parent->m.m44[3][0];
    product.m.m44[0][1] = local->m.m44[0][0] * parent->m.m44[0][1] + local->m.m44[0][1] * parent->m.m44[1][1] +
                          local->m.m44[0][2] * parent->m.m44[2][1] + local->m.m44[0][3] * parent->m.m44[3][1];
    product.m.m44[0][2] = local->m.m44[0][0] * parent->m.m44[0][2] + local->m.m44[0][1] * parent->m.m44[1][2] +
                          local->m.m44[0][2] * parent->m.m44[2][2] + local->m.m44[0][3] * parent->m.m44[3][2];
    product.m.m44[0][3] = local->m.m44[0][0] * parent->m.m44[0][3] + local->m.m44[0][1] * parent->m.m44[1][3] +
                          local->m.m44[0][2] * parent->m.m44[2][3] + local->m.m44[0][3] * parent->m.m44[3][3];
    product.m.m44[1][0] = local->m.m44[1][0] * parent->m.m44[0][0] + local->m.m44[1][1] * parent->m.m44[1][0] +
                          local->m.m44[1][2] * parent->m.m44[2][0] + local->m.m44[1][3] * parent->m.m44[3][0];
    product.m.m44[1][1] = local->m.m44[1][0] * parent->m.m44[0][1] + local->m.m44[1][1] * parent->m.m44[1][1] +
                          local->m.m44[1][2] * parent->m.m44[2][1] + local->m.m44[1][3] * parent->m.m44[3][1];
    product.m.m44[1][2] = local->m.m44[1][0] * parent->m.m44[0][2] + local->m.m44[1][1] * parent->m.m44[1][2] +
                          local->m.m44[1][2] * parent->m.m44[2][2] + local->m.m44[1][3] * parent->m.m44[3][2];
    product.m.m44[1][3] = local->m.m44[1][0] * parent->m.m44[0][3] + local->m.m44[1][1] * parent->m.m44[1][3] +
                          local->m.m44[1][2] * parent->m.m44[2][3] + local->m.m44[1][3] * parent->m.m44[3][3];
    product.m.m44[2][0] = local->m.m44[2][0] * parent->m.m44[0][0] + local->m.m44[2][1] * parent->m.m44[1][0] +
                          local->m.m44[2][2] * parent->m.m44[2][0] + local->m.m44[2][3] * parent->m.m44[3][0];
    product.m.m44[2][1] = local->m.m44[2][0] * parent->m.m44[0][1] + local->m.m44[2][1] * parent->m.m44[1][1] +
                          local->m.m44[2][2] * parent->m.m44[2][1] + local->m.m44[2][3] * parent->m.m44[3][1];
    product.m.m44[2][2] = local->m.m44[2][0] * parent->m.m44[0][2] + local->m.m44[2][1] * parent->m.m44[1][2] +
                          local->m.m44[2][2] * parent->m.m44[2][2] + local->m.m44[2][3] * parent->m.m44[3][2];
    product.m.m44[2][3] = local->m.m44[2][0] * parent->m.m44[0][3] + local->m.m44[2][1] * parent->m.m44[1][3] +
                          local->m.m44[2][2] * parent->m.m44[2][3] + local->m.m44[2][3] * parent->m.m44[3][3];
    product.m.m44[3][0] = local->m.m44[3][0] * parent->m.m44[0][0] + local->m.m44[3][1] * parent->m.m44[1][0] +
                          local->m.m44[3][2] * parent->m.m44[2][0] + local->m.m44[3][3] * parent->m.m44[3][0];
    product.m.m44[3][1] = local->m.m44[3][0] * parent->m.m44[0][1] + local->m.m44[3][1] * parent->m.m44[1][1] +
                          local->m.m44[3][2] * parent->m.m44[2][1] + local->m.m44[3][3] * parent->m.m44[3][1];
    product.m.m44[3][2] = local->m.m44[3][0] * parent->m.m44[0][2] + local->m.m44[3][1] * parent->m.m44[1][2] +
                          local->m.m44[3][2] * parent->m.m44[2][2] + local->m.m44[3][3] * parent->m.m44[3][2];
    product.m.m44[3][3] = local->m.m44[3][0] * parent->m.m44[0][3] + local->m.m44[3][1] * parent->m.m44[1][3] +
                          local->m.m44[3][2] * parent->m.m44[2][3] + local->m.m44[3][3] * parent->m.m44[3][3];
    *result = product;
}

namespace EAGLAnim {

// Installs the default pool and registers animation banks with the resource loader.
void Initializer::InitInternal(unsigned int poolSize, bool) {
    gDefaultPoolManager = new MemoryPoolManager;
    if (gMemoryPoolManager == 0) {
        gMemoryPoolManager = gDefaultPoolManager;
    }
    gMemoryPoolManager->InitAux(poolSize);
    // One byte that nothing reads. CleanupInternal gives it back.
    gUnk80627284 = static_cast<char*>(EAGLInternal::EAGLMalloc(1, 0));
    EAGL::DynamicLoader::gConsPool.AddType(EAGL::DynamicLoader::AnimBankType, AnimBank::Constructor,
                                         AnimBank::Destructor);
}

// Reports occupied space in the active animation allocator.
unsigned int GetUsedPoolSize() {
    return gMemoryPoolManager->GetUsedPoolSizeAux();
}

// Resets the active animation allocator for the next set of channels.
void ResetPool() {
    gMemoryPoolManager->ResetPoolAux();
}

// Removes animation-bank loading and releases the storage owned by the animation library.
void Initializer::CleanupInternal() {
    EAGL::DynamicLoader::gConsPool.RemoveType(EAGL::DynamicLoader::AnimBankType);
    ScratchBuffer::FreeScratchBuffers();
    // The byte from InitInternal.
    if (gUnk80627284 != 0) {
        EAGLInternal::EAGLFree(gUnk80627284, 1);
    }
    gMemoryPoolManager->CleanupAux();
    delete gDefaultPoolManager;
}

// Releases the backing storage when the last player has finished with it.
inline void ScratchBuffer::FreeBuffer() {
    --mReferences;
    if (mBuffer != 0 && mReferences <= 0) {
        EAGLInternal::EAGLFree(mBuffer, mSize);
        mBuffer = 0;
    }
}

// Picks one of the shared buffers.
inline ScratchBuffer& ScratchBuffer::GetScratchBuffer(int index) {
    return sBuffers[index];
}

// Releases the shared buffers when the animation system shuts down.
inline void ScratchBuffer::FreeScratchBuffers() {
    for (int i = 0; i < NUM_BUFFERS; i++) {
        if (sBuffers[i].mBuffer != 0) {
            EAGLInternal::EAGLFree(sBuffers[i].mBuffer, sBuffers[i].mSize);
        }
    }
}

} // namespace EAGLAnim
