#include "eagl/fnstatelessq.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/attributeblock.h"
#include "eagl/bonemask.h"
#include "eagl/fnstatelessf3.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// Rotations are stored in half words: a float without its lowest 15 bits and the top bit of its
// exponent, which is 0 for values below 2.
static inline void ExpandHalf(unsigned short half, float* value) {
    *(unsigned int*)value = ((half & 0x8000) << 16) | ((half & 0x7FFF) << 15);
}

// Puts the rotations at a time into a pose, as FnStatelessF3::EvalSQT does for positions, and then
// the positions of the track that goes with them. The blended rotations are not normalized.
bool FnStatelessQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    int i;
    int index;
    if (mUseFPS) {
        time *= mFramesPerSecond;
    }
    int frame = (int)time;
    int wholeFrames = frame;
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int key;
    bool interpolate;
    float weight = 0.0f;
    if (channel->mFrameNumbers == 0) {
        if (frame < 0) {
            key = 0;
        } else if (frame >= channel->mNumFrames) {
            key = channel->mNumFrames - 1;
        } else {
            key = frame;
        }
        interpolate = time != wholeFrames;
        weight = time - wholeFrames;
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    } else {
        if (frame < channel->mFrameNumbers[0]) {
            key = 0;
        } else {
            int last = mKeyIndex > 0 ? mKeyIndex - 1 : 0;
            if (channel->mFrameNumbers[last] <= frame) {
                while (last < channel->mNumFrames - 2 &&
                       channel->mFrameNumbers[last + 1] <= frame) {
                    last++;
                }
            } else {
                while (last > 0 && channel->mFrameNumbers[last] > frame) {
                    last--;
                }
            }
            key = last + 1;
        }
        if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)channel->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)channel->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)channel->mFrameNumbers[key] - keyTime);
            }
        }
        if (key >= channel->mNumFrames - 1) {
            interpolate = false;
        }
    }
    mKeyIndex = key;
    if (mask == 0) {
        // Nothing else reads mCachedMask.
        if (mCachedMask != 0) {
            mCachedMask = 0;
        }
        int numBones = channel->mNumBones;
        const unsigned short* rotations = channel->mRotations;
        const unsigned short* rotation = rotations + key * 4 * numBones;
        float* values = pose + 4;
        const unsigned char* bones = channel->mBoneIndices;
        if (interpolate && key < channel->mNumFrames - 1) {
            const unsigned short* nextRotation = rotations + (key + 1) * 4 * numBones;
            for (i = 0; i < numBones; i++) {
                COORD4 from;
                COORD4 to;
                ExpandHalf(*rotation++, &from.x);
                ExpandHalf(*rotation++, &from.y);
                ExpandHalf(*rotation++, &from.z);
                ExpandHalf(*rotation++, &from.w);
                ExpandHalf(*nextRotation++, &to.x);
                ExpandHalf(*nextRotation++, &to.y);
                ExpandHalf(*nextRotation++, &to.z);
                ExpandHalf(*nextRotation++, &to.w);
                index = bones[i] * FLOATS_PER_BONE;
                values[index] = weight * (to.x - from.x) + from.x;
                values[index + 1] = weight * (to.y - from.y) + from.y;
                values[index + 2] = weight * (to.z - from.z) + from.z;
                values[index + 3] = weight * (to.w - from.w) + from.w;
            }
        } else {
            for (i = 0; i < numBones; i++) {
                index = bones[i] * FLOATS_PER_BONE;
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index++]);
                ExpandHalf(*rotation++, &values[index]);
            }
        }
        int numConstBones = channel->mNumConstBones;
        if (numConstBones > 0) {
            const unsigned short* constRotation =
                rotations + channel->mNumFrames * 4 * channel->mNumBones;
            const unsigned char* constBones = channel->mBoneIndices + channel->mNumBones;
            for (i = 0; i < numConstBones; i++) {
                index = constBones[i] * FLOATS_PER_BONE;
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index]);
            }
        }
    } else {
        EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    if (channel->mPositionTrack != 0) {
        channel->mPositionTrack->EvalSQTfast(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// The rotations for the bones of a mask. The stored rotations of the bones that do not move are
// only passed over for bones in the mask.
bool FnStatelessQ::EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate,
                               int key, float weight) {
    int i;
    int index;
    const unsigned short* from16;
    const unsigned short* to16;
    // Nothing else reads mCachedMask: every frame is whole, so a new mask needs no new start.
    if (mask != mCachedMask) {
        mCachedMask = mask;
    }
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int numBones = channel->mNumBones;
    const unsigned char* bones = channel->mBoneIndices;
    const unsigned short* rotations = channel->mRotations;
    const unsigned short* rotation = rotations + key * 4 * numBones;
    float* values = pose + 4;
    if (interpolate && key < channel->mNumFrames - 1) {
        const unsigned short* nextRotation = rotations + (key + 1) * 4 * numBones;
        for (i = 0; i < numBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                from16 = rotation + i * 4;
                to16 = nextRotation + i * 4;
                COORD4 from;
                COORD4 to;
                ExpandHalf(*from16++, &from.x);
                ExpandHalf(*from16++, &from.y);
                ExpandHalf(*from16++, &from.z);
                ExpandHalf(*from16++, &from.w);
                ExpandHalf(*to16++, &to.x);
                ExpandHalf(*to16++, &to.y);
                ExpandHalf(*to16++, &to.z);
                ExpandHalf(*to16++, &to.w);
                index = bones[i] * FLOATS_PER_BONE;
                values[index] = weight * (to.x - from.x) + from.x;
                values[index + 1] = weight * (to.y - from.y) + from.y;
                values[index + 2] = weight * (to.z - from.z) + from.z;
                values[index + 3] = weight * (to.w - from.w) + from.w;
            }
        }
    } else {
        for (i = 0; i < numBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                from16 = rotation + i * 4;
                index = bones[i] * FLOATS_PER_BONE;
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index++]);
                ExpandHalf(*from16++, &values[index]);
            }
        }
    }
    int numConstBones = channel->mNumConstBones;
    if (numConstBones > 0) {
        const unsigned short* constRotation =
            rotations + channel->mNumFrames * 4 * channel->mNumBones;
        const unsigned char* constBones = channel->mBoneIndices + channel->mNumBones;
        for (i = 0; i < numConstBones; i++) {
            if (mask->IsBoneSet(constBones[i])) {
                index = constBones[i] * FLOATS_PER_BONE;
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index++]);
                ExpandHalf(*constRotation++, &values[index]);
            }
        }
    }
    return true;
}

// Reports the quaternion track's sample width.
int FnStatelessQ::GetDimension() const {
    return mMap->mDimension;
}

// Starts quaternion sampling at the first key of an unbound track.
FnStatelessQ::FnStatelessQ() {
    mKind = AnimTypeId::StatelessQuaternion;
    mKeyIndex = 0;
}

// Ends quaternion playback; deleting the player releases its own storage.
FnStatelessQ::~FnStatelessQ() {
}

// Attaches the loaded quaternion track.
void FnStatelessQ::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// Uses the last sparse frame if present, otherwise each frame has one sample.
bool FnStatelessQ::GetLength(float& length) const {
    const StatelessQ* channel = (const StatelessQ*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// Supplies optional track metadata such as frame-rate information.
const AttributeBlock* FnStatelessQ::GetAttributeBlock() {
    return ((const StatelessQ*)mMap)->mAttributes;
}

// Samples the final quaternion pose with all bones enabled.
void FnStatelessQ::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnStatelessQ::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
}

// Starts a quaternion track's bone scan with an empty selection.
bool FnStatelessQ::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

// Adds quaternion tracks' bones to the selection, then includes its position track.
bool FnStatelessQ::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const StatelessQ* channel = (const StatelessQ*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        int bone = channel->mBoneIndices[i];
        if (!mask->IsBoneSet(bone)) {
            if (count == 0) {
                first = bone;
                last = bone;
            } else {
                if (bone < first) {
                    first = bone;
                }
                if (bone > last) {
                    last = bone;
                }
            }
            ++count;
            mask->SetBone(bone, true);
        }
    }
    if (channel->mPositionTrack != 0) {
        return channel->mPositionTrack->GetAnimatedBonesAux(mask, count, first, last);
    }
    return true;
}

} // namespace EAGLAnim
