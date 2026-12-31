#include "eagl/fndeltaq.h"
#include "eagl/animmath.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/skeleton.h"

extern "C" int gStepsBack;

namespace EAGLAnim {

// Finds the parts of the map and makes room for one set of rotations.
inline void FnDeltaQ::InitBuffersAsRequired() {
    if (mBins == 0) {
        DeltaQ* map = (DeltaQ*)mMap;
        DeltaQRange* ranges = map->mRanges;
        mBins = (unsigned char*)&ranges[map->mNumBones];
        mConstBones = map->GetConstBoneIdx();
        mConstRotations = map->GetConstPhysical();
        mBinSize = map->GetBinSize();
        if (map->mNumBones != 0) {
            mSampleBuffer = (COORD4*)gMemoryPoolManager->NewBlockAux(map->mNumBones * sizeof(COORD4));
            mRotations = mSampleBuffer;
            mRanges = ranges;
        }
    }
}

// Puts the rotations at a time into a pose, in the way of FnDeltaQFast::EvalSQT. The rotations of
// the next key are not kept.
bool FnDeltaQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask != 0) {
        return EvalSQTMasked(time, mask, pose);
    }
    InitBuffersAsRequired();
    DeltaQ* map = (DeltaQ*)mMap;
    if (map->mNumBones != 0) {
        int frame = (int)time;
        int wholeFrames = frame;
        int key;
        if (map->mFrameNumbers == 0) {
            if (frame < 0) {
                key = 0;
            } else if (frame >= map->mNumFrames) {
                key = map->mNumFrames - 1;
            } else {
                key = frame;
            }
        } else {
            if (frame < map->mFrameNumbers[0]) {
                key = 0;
            } else {
                int last;
                if (mKey <= 0) {
                    last = 0;
                } else {
                    last = mKey - 1;
                }
                if (map->mFrameNumbers[last] <= frame) {
                    while (last < map->mNumFrames - 2 &&
                           map->mFrameNumbers[last + 1] <= frame) {
                        last++;
                    }
                } else {
                    while (last > 0 && map->mFrameNumbers[last] > frame) {
                        last--;
                    }
                }
                key = last + 1;
            }
        }
        int binShift = map->mBinShift;
        int bin = key >> binShift;
        int cachedBin = mKey >> binShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        DeltaQPhysical* physical = (DeltaQPhysical*)(mBins + bin * mBinSize);
        const unsigned char* bones = map->mBones;
        COORD4 step;
        bool restart = key < mKey && !gStepsBack;
        int cachedBinFrame;
        if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
            for (int i = 0; i < map->mNumBones; i++) {
                physical[i].Unpack(mRotations[i]);
            }
            cachedBinFrame = 0;
        } else if (key < mKey) {
            // Backwards and forwards start from the same frame.
            cachedBinFrame = mKey & binMask;
        } else {
            cachedBinFrame = mKey & binMask;
        }
        int nextKey = key + 1;
        if (cachedBinFrame < binFrame) {
            DeltaQDelta* delta =
                (DeltaQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
            for (int frame = cachedBinFrame; frame < binFrame; frame++) {
                for (int i = 0; i < map->mNumBones; i++) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x += step.x;
                    mRotations[i].y += step.y;
                    mRotations[i].z += step.z;
                    delta++;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                QuatFindW(mRotations[i], delta->mNegativeW);
                delta++;
            }
        } else if (cachedBinFrame > binFrame) {
            DeltaQDelta* delta = (DeltaQDelta*)(physical + map->mNumBones) +
                                 (cachedBinFrame * map->mNumBones - 1);
            for (int frame = cachedBinFrame - 1; frame >= binFrame; frame--) {
                for (int i = map->mNumBones - 1; i >= 0; i--) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x -= step.x;
                    mRotations[i].y -= step.y;
                    mRotations[i].z -= step.z;
                    delta--;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                QuatFindW(mRotations[i], delta->mNegativeW);
                delta++;
            }
        }
        mKey = key;
        bool interpolate;
        float weight;
        if (map->mFrameNumbers == 0) {
            interpolate = time != wholeFrames;
            if (interpolate) {
                weight = time - wholeFrames;
            }
        } else if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)map->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)map->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            int nextBin = nextKey >> binShift;
            DeltaQPhysical* nextPhysical = (DeltaQPhysical*)(mBins + nextBin * mBinSize);
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBones; i++) {
                    nextPhysical[i].Unpack(step);
                    LerpNormalize(mRotations[i], step, weight,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                }
            } else {
                DeltaQDelta* delta =
                    (DeltaQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
                for (int i = 0; i < map->mNumBones; i++) {
                    DeltaQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    step.x += mRotations[i].x;
                    step.y += mRotations[i].y;
                    step.z += mRotations[i].z;
                    QuatFindW(step, delta->mNegativeW);
                    LerpNormalize(mRotations[i], step, weight,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    delta++;
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4] = mRotations[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        for (int i = 0; i < map->mNumConstBones; i++) {
            mConstRotations[i].Unpack(*(COORD4*)&pose[mConstBones[i] * FLOATS_PER_BONE + 4]);
        }
    }
    return true;
}

// The same for the bones of a mask only.
bool FnDeltaQ::EvalSQTMasked(float time, const BoneMask* mask, float* pose) {
    InitBuffersAsRequired();
    DeltaQ* map = (DeltaQ*)mMap;
    if (map->mNumBones != 0) {
        int frame = (int)time;
        int wholeFrames = frame;
        int key;
        if (map->mFrameNumbers == 0) {
            if (frame < 0) {
                key = 0;
            } else if (frame >= map->mNumFrames) {
                key = map->mNumFrames - 1;
            } else {
                key = frame;
            }
        } else {
            if (frame < map->mFrameNumbers[0]) {
                key = 0;
            } else {
                int last;
                if (mKey <= 0) {
                    last = 0;
                } else {
                    last = mKey - 1;
                }
                if (map->mFrameNumbers[last] <= frame) {
                    while (last < map->mNumFrames - 2 &&
                           map->mFrameNumbers[last + 1] <= frame) {
                        last++;
                    }
                } else {
                    while (last > 0 && map->mFrameNumbers[last] > frame) {
                        last--;
                    }
                }
                key = last + 1;
            }
        }
        int binShift = map->mBinShift;
        int bin = key >> binShift;
        int cachedBin = mKey >> binShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        DeltaQPhysical* physical = (DeltaQPhysical*)(mBins + bin * mBinSize);
        const unsigned char* bones = map->mBones;
        COORD4 step;
        bool restart = key < mKey && !gStepsBack;
        int cachedBinFrame;
        if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    physical[i].Unpack(mRotations[i]);
                }
            }
            cachedBinFrame = 0;
        } else if (key < mKey) {
            // Backwards and forwards start from the same frame.
            cachedBinFrame = mKey & binMask;
        } else {
            cachedBinFrame = mKey & binMask;
        }
        int nextKey = key + 1;
        if (cachedBinFrame < binFrame) {
            DeltaQDelta* delta =
                (DeltaQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
            for (int frame = cachedBinFrame; frame < binFrame; frame++) {
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        mRotations[i].x += step.x;
                        mRotations[i].y += step.y;
                        mRotations[i].z += step.z;
                    }
                    delta++;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    QuatFindW(mRotations[i], delta->mNegativeW);
                }
                delta++;
            }
        } else if (cachedBinFrame > binFrame) {
            DeltaQDelta* delta = (DeltaQDelta*)(physical + map->mNumBones) +
                                 (cachedBinFrame * map->mNumBones - 1);
            for (int frame = cachedBinFrame - 1; frame >= binFrame; frame--) {
                for (int i = map->mNumBones - 1; i >= 0; i--) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        mRotations[i].x -= step.x;
                        mRotations[i].y -= step.y;
                        mRotations[i].z -= step.z;
                    }
                    delta--;
                }
            }
            delta = (DeltaQDelta*)(physical + map->mNumBones) + (binFrame - 1) * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    QuatFindW(mRotations[i], delta->mNegativeW);
                }
                delta++;
            }
        }
        mKey = key;
        bool interpolate;
        float weight;
        if (map->mFrameNumbers == 0) {
            interpolate = time != wholeFrames;
            if (interpolate) {
                weight = time - wholeFrames;
            }
        } else if (key == 0) {
            interpolate = time != 0.0f;
            if (interpolate) {
                weight = time / (float)map->mFrameNumbers[0];
            }
        } else {
            float keyTime = (float)map->mFrameNumbers[key - 1];
            interpolate = time != keyTime;
            if (interpolate) {
                weight = (time - keyTime) /
                         ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            int nextBin = nextKey >> binShift;
            DeltaQPhysical* nextPhysical = (DeltaQPhysical*)(mBins + nextBin * mBinSize);
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        nextPhysical[i].Unpack(step);
                        LerpNormalize(mRotations[i], step, weight,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    }
                }
            } else {
                DeltaQDelta* delta =
                    (DeltaQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
                for (int i = 0; i < map->mNumBones; i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        DeltaQScale scale;
                        mRanges[i].Unpack(scale);
                        delta->Unpack(scale, step);
                        step.x += mRotations[i].x;
                        step.y += mRotations[i].y;
                        step.z += mRotations[i].z;
                        QuatFindW(step, delta->mNegativeW);
                        LerpNormalize(mRotations[i], step, weight,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    }
                    delta++;
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4] = mRotations[i];
                }
            }
        }
    }
    if (map->mNumConstBones != 0) {
        // EA's mistake: the mask is asked about the bones that move, not about those in
        // mConstBones. With more still bones than moving ones it also reads past mBones.
        const unsigned char* bones = map->mBones;
        for (int i = 0; i < map->mNumConstBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mConstRotations[i].Unpack(
                    *(COORD4*)&pose[mConstBones[i] * FLOATS_PER_BONE + 4]);
            }
        }
    }
    // The other bones still have their rotations of an earlier key.
    mKey = -1;
    return true;
}

// The numbers of the bones that do not move. They follow the last bin, which can be short.
inline unsigned char* DeltaQ::GetConstBoneIdx() {
    int numBins = mNumFrames / (unsigned int)GetBinLength();
    DeltaQRange* ranges = mRanges;
    unsigned char* data = (unsigned char*)&ranges[mNumBones] + GetBinSize() * numBins;
    int rest = mNumFrames - numBins * GetBinLength();
    if (rest > 0) {
        data += GetFramesSize(rest);
    }
    return data;
}

// Their rotations, from the next even address.
inline DeltaQPhysical* DeltaQ::GetConstPhysical() {
    return (DeltaQPhysical*)(((int)GetConstBoneIdx() + mNumConstBones + 1) & ~1);
}

// Starts the delta player with an empty sample cache.
FnDeltaQ::FnDeltaQ()
    : mRanges(0), mBins(0), mBinSize(-1), mKey(-1), mSampleBuffer(0), mRotations(0),
      mConstBones(0), mConstRotations(0) {
    mKind = AnimTypeId::DeltaQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaQ::~FnDeltaQ() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
    }
}

// Attaches the map used by the quaternion delta sampler.
void FnDeltaQ::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaQ::GetLength(float& length) const {
    const DeltaQ* channel = (const DeltaQ*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// Samples the full delta pose at the end of the interval.
void FnDeltaQ::Eval(float, float time, float* values) {
    EvalSQTMasked(time, 0, values);
}

// Adds the quaternion delta track’s animated bones to the shared selection.
bool FnDeltaQ::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaQ* channel = (const DeltaQ*)mMap;
    for (int i = channel->mNumBones - 1; i >= 0; --i) {
        unsigned char bone = channel->mBones[i];
        if (mask->IsBoneSet(bone)) {
            continue;
        }
        if (count == 0) {
            last = first = bone;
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
    return true;
}

} // namespace EAGLAnim
