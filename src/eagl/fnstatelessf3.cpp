#include "eagl/fnstatelessf3.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/attributeblock.h"
#include "eagl/bonemask.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// The next address that a float can have.
static inline const void* Align4(const void* data) {
    return (const void*)(((int)data + 3) & ~3);
}

// Reads three packed values and moves on to the next three.
static inline void UnpackF3(const StatelessF3::Range& range, const short*& sample, COORD3& value) {
    value.x = range.mScale[0] * sample[0];
    value.y = range.mScale[1] * sample[1];
    value.z = range.mScale[2] * sample[2];
    sample += 3;
}

// Puts the positions at a time into a pose, between two of the stored frames when the time falls
// there. A track without frame numbers has every frame.
bool FnStatelessF3::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mUseFPS) {
        time *= mFramesPerSecond;
    }
    int frame = (int)time;
    int wholeFrames = frame;
    const StatelessF3* channel = (const StatelessF3*)mMap;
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
        int numComponents = channel->mNumComponents;
        const StatelessF3::Range* ranges = channel->mRanges;
        const unsigned short* offsets = channel->mComponentOffsets;
        const short* samples = (const short*)(ranges + numComponents);
        const short* sample = samples + key * 3 * numComponents;
        int i;
        if (interpolate) {
            const short* nextSample = samples + (key + 1) * 3 * numComponents;
            for (i = 0; i < numComponents; i++) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                int offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        } else {
            for (i = 0; i < numComponents; i++) {
                int offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
        if (channel->mNumConstComponents != 0) {
            const COORD3* values = (const COORD3*)Align4(
                samples + channel->mNumFrames * 3 * channel->mNumComponents);
            const unsigned short* constOffsets =
                channel->mComponentOffsets + channel->mNumComponents;
            for (i = 0; i < channel->mNumConstComponents; i++) {
                int offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// The same for the bones of a mask, with the key and the weight already found. The stored positions
// are only passed over for bones in the mask, so the ones after a bone outside it shift. The bones
// that keep one position are tested with the numbers of the first moving bones.
bool FnStatelessF3::EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate,
                                int key, float weight) {
    int i;
    int offset;
    // Nothing else reads mCachedMask: every frame is whole, so a new mask needs no new start.
    if (mask != mCachedMask) {
        mCachedMask = mask;
    }
    const StatelessF3* channel = (const StatelessF3*)mMap;
    int numComponents = channel->mNumComponents;
    const StatelessF3::Range* ranges = channel->mRanges;
    const unsigned short* offsets = channel->mComponentOffsets;
    const short* samples = (const short*)(ranges + numComponents);
    const short* sample = samples + key * 3 * numComponents;
    unsigned char bones[120];
    int j = 0;
    if (numComponents != 0) {
        do {
            bones[j] = offsets[j] / FLOATS_PER_BONE;
            j++;
        } while (j < channel->mNumComponents);
    }
    if (interpolate) {
        const short* nextSample = samples + (key + 1) * 3 * channel->mNumComponents;
        for (i = 0; i < numComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        }
    } else {
        for (i = 0; i < numComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
    }
    if (channel->mNumConstComponents != 0) {
        const COORD3* values = (const COORD3*)Align4(
            samples + channel->mNumFrames * 3 * channel->mNumComponents);
        const unsigned short* constOffsets = channel->mComponentOffsets + channel->mNumComponents;
        for (i = 0; i < channel->mNumConstComponents; i++) {
            if (mask->IsBoneSet(bones[i])) {
                offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    }
    return true;
}

// EvalSQT with the key and the weight that the rotation track already found.
bool FnStatelessF3::EvalSQTfast(float time, float* pose, const BoneMask* mask, bool interpolate,
                                int key, float weight) {
    mKeyIndex = key;
    if (mask == 0) {
        const StatelessF3* channel = (const StatelessF3*)mMap;
        int numComponents = channel->mNumComponents;
        const StatelessF3::Range* ranges = channel->mRanges;
        const unsigned short* offsets = channel->mComponentOffsets;
        const short* samples = (const short*)(ranges + numComponents);
        const short* sample = samples + key * 3 * numComponents;
        int i;
        if (interpolate) {
            const short* nextSample = samples + (key + 1) * 3 * numComponents;
            for (i = 0; i < numComponents; i++) {
                COORD3 from;
                COORD3 to;
                UnpackF3(ranges[i], sample, from);
                UnpackF3(ranges[i], nextSample, to);
                int offset = offsets[i];
                pose[offset] = weight * (to.x - from.x) + from.x;
                pose[offset + 1] = weight * (to.y - from.y) + from.y;
                pose[offset + 2] = weight * (to.z - from.z) + from.z;
            }
        } else {
            for (i = 0; i < numComponents; i++) {
                int offset = offsets[i];
                const float* scale = ranges[i].mScale;
                pose[offset] = scale[0] * sample[0];
                pose[offset + 1] = scale[1] * sample[1];
                pose[offset + 2] = scale[2] * sample[2];
                sample += 3;
            }
        }
        if (channel->mNumConstComponents != 0) {
            const COORD3* values = (const COORD3*)Align4(
                samples + channel->mNumFrames * 3 * channel->mNumComponents);
            const unsigned short* constOffsets =
                channel->mComponentOffsets + channel->mNumComponents;
            for (i = 0; i < channel->mNumConstComponents; i++) {
                int offset = constOffsets[i];
                pose[offset] = values[i].x;
                pose[offset + 1] = values[i].y;
                pose[offset + 2] = values[i].z;
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask, interpolate, key, weight);
    }
    return true;
}

// Reports the three-component track's sample width.
int FnStatelessF3::GetDimension() const {
    return mMap->mDimension;
}

// Identifies an unbound three-component player for the animation pool.
FnStatelessF3::FnStatelessF3() {
    mKind = AnimTypeId::StatelessThreeComponent;
}

// Ends position playback; deleting the player releases its own storage.
FnStatelessF3::~FnStatelessF3() {
}

// Attaches the loaded three-component track.
void FnStatelessF3::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// The length includes the final frame in a sparse track.
bool FnStatelessF3::GetLength(float& length) const {
    const StatelessF3* channel = (const StatelessF3*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// Supplies optional track metadata such as frame-rate information.
const AttributeBlock* FnStatelessF3::GetAttributeBlock() {
    return ((const StatelessF3*)mMap)->mAttributes;
}

// Samples the final three-component pose with all bones enabled.
void FnStatelessF3::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Plays by seconds instead of frames, when the map says how many frames a second has.
void FnStatelessF3::UseFPS(bool enabled) {
    mUseFPS = enabled;
    if (mFramesPerSecond == 0 && mUseFPS) {
        GetAttribute(AttributeId::FramesPerSecond, mFramesPerSecond);
    }
}

// Starts a three-component track's bone scan with an empty selection.
bool FnStatelessF3::GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last) {
    mask->SetAll(false);
    count = 0;
    return GetAnimatedBonesAux(mask, count, first, last);
}

// Counts and marks the bones selected by the position track's component offsets.
bool FnStatelessF3::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const StatelessF3* channel = (const StatelessF3*)mMap;
    for (int i = channel->mNumComponents - 1; i >= 0; --i) {
        int bone = channel->mComponentOffsets[i] / FLOATS_PER_BONE;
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
    return true;
}

} // namespace EAGLAnim
