#include "eagl/fndeltaqfast.h"
#include "eagl/animmath.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/memorypoolmanager.h"

extern "C" int gStepsBack;

namespace EAGLAnim {

// Finds the parts of the new map and makes room for the bones' scales and two sets of rotations.
// A player that already had a map would lose its earlier allocation.
void FnDeltaQFast::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    DeltaQFast* channel = (DeltaQFast*)map;
    DeltaQFastRange* ranges = channel->mRanges;
    mBins = (unsigned char*)&ranges[channel->mNumBones];
    mConstBones = channel->GetConstBoneIdx();
    mConstRotations = channel->GetConstPhysical();
    mBinSize = channel->GetBinSize();
    if (channel->mNumBones != 0) {
        int rangesSize = channel->mNumBones * sizeof(DeltaQFastScale);
        int samplesSize = channel->mNumBones * sizeof(COORD4);
        char* block = (char*)gMemoryPoolManager->NewBlockAux(samplesSize * 2 + rangesSize);
        mScales = (DeltaQFastScale*)block;
        mUnk20 = (COORD4*)(block + rangesSize);
        mRotations = mUnk20;
        mUnk2C = (COORD4*)(block + rangesSize + samplesSize);
        mNextRotations = mUnk2C;
        for (int i = 0; i < channel->mNumBones; i++) {
            ranges[i].Unpack(mScales[i]);
        }
    }
}

// The numbers of the bones that do not move. They follow the last bin, which can be short.
inline unsigned char* DeltaQFast::GetConstBoneIdx() {
    int numBins = mNumFrames / (unsigned int)GetBinLength();
    DeltaQFastRange* ranges = mRanges;
    unsigned char* data = (unsigned char*)&ranges[mNumBones] + GetBinSize() * numBins;
    int rest = mNumFrames - numBins * GetBinLength();
    if (rest > 0) {
        data += GetFramesSize(rest);
    }
    return data;
}

// Their rotations, from the next even address.
inline DeltaQFastPhysical* DeltaQFast::GetConstPhysical() {
    return (DeltaQFastPhysical*)(((int)GetConstBoneIdx() + mNumConstBones + 1) & ~1);
}

// Takes the rotations of a bin from its frame first to its frame last, one step for each frame.
inline void FnDeltaQFast::AddDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                   int last, COORD4* rotations) {
    DeltaQFastDelta* delta = (DeltaQFastDelta*)(physical + map->mNumBones) + first * map->mNumBones;
    for (int frame = first; frame < last; frame++) {
        for (int i = 0; i < map->mNumBones; i++) {
            COORD4 step;
            delta->Unpack(mScales[i], step);
            rotations[i].x += step.x;
            rotations[i].y += step.y;
            rotations[i].z += step.z;
            rotations[i].w += step.w;
            delta++;
        }
    }
}

// The same backwards, from a later frame to an earlier one.
inline void FnDeltaQFast::SubDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                   int last, COORD4* rotations) {
    DeltaQFastDelta* delta =
        (DeltaQFastDelta*)(physical + map->mNumBones) + (first * map->mNumBones - 1);
    for (int frame = first - 1; frame >= last; frame--) {
        for (int i = map->mNumBones - 1; i >= 0; i--) {
            COORD4 step;
            delta->Unpack(mScales[i], step);
            rotations[i].x -= step.x;
            rotations[i].y -= step.y;
            rotations[i].z -= step.z;
            rotations[i].w -= step.w;
            delta--;
        }
    }
}

// Puts the rotations at a time into a pose. The player keeps the rotations of the last key and
// reaches a key nearby by single steps; another bin starts from its whole rotations.
bool FnDeltaQFast::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mNextKey = mKey = -1;
        }
        DeltaQFast* map = (DeltaQFast*)mMap;
        COORD4* rotations = (COORD4*)(pose + 4);
        const unsigned char* bones = map->mBones;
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
            int cachedBin = mKey >> map->mBinShift;
            int bin = key >> map->mBinShift;
            int binMask = map->GetBinMask();
            int binFrame = key & binMask;
            int nextKey = key + 1;
            if (mNextKey == key) {
                COORD4* next = mNextRotations;
                COORD4* current = mRotations;
                mRotations = next;
                mNextRotations = current;
                mNextKey = mKey;
            } else {
                if (mKey == nextKey) {
                    for (int i = 0; i < map->mNumBones; i++) {
                        mNextRotations[i] = mRotations[i];
                    }
                    mNextKey = mKey;
                }
                DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + bin * mBinSize);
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
                if (cachedBinFrame < binFrame) {
                    AddDelta(physical, map, cachedBinFrame, binFrame, mRotations);
                } else if (cachedBinFrame > binFrame) {
                    SubDelta(physical, map, cachedBinFrame, binFrame, mRotations);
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
                UpdateNextQs(map, nextKey, bin, binFrame);
                for (int i = 0; i < map->mNumBones; i++) {
                    Lerp(mRotations[i], mNextRotations[i], weight, rotations[bones[i] * 3]);
                }
            } else {
                for (int i = 0; i < map->mNumBones; i++) {
                    rotations[bones[i] * 3] = mRotations[i];
                }
            }
        }
        if (map->mNumConstBones != 0) {
            for (int i = 0; i < map->mNumConstBones; i++) {
                mConstRotations[i].Unpack(rotations[mConstBones[i] * 3]);
            }
        }
        return true;
    }
    return EvalSQTMask(time, pose, mask);
}

// Makes the rotations of the key after the current one: a step on, or the start of the next bin.
void FnDeltaQFast::UpdateNextQs(DeltaQFast* map, int key, int bin, int binFrame) {
    if (key != mNextKey) {
        int nextBin = key >> map->mBinShift;
        DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                physical[i].Unpack(mNextRotations[i]);
            }
        } else {
            DeltaQFastDelta* delta =
                (DeltaQFastDelta*)(physical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                mNextRotations[i].x = step.x + mRotations[i].x;
                mNextRotations[i].y = step.y + mRotations[i].y;
                mNextRotations[i].z = step.z + mRotations[i].z;
                mNextRotations[i].w = step.w + mRotations[i].w;
                delta++;
            }
        }
        mNextKey = key;
    }
}

// The same as EvalSQT for the bones of a mask.
bool FnDeltaQFast::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    DeltaQFast* map = (DeltaQFast*)mMap;
    COORD4* rotations = (COORD4*)(pose + 4);
    const unsigned char* bones = map->mBones;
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
                    while (last < map->mNumFrames - 2 && map->mFrameNumbers[last + 1] <= frame) {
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
        int cachedBin = mKey >> map->mBinShift;
        int bin = key >> map->mBinShift;
        int binMask = map->GetBinMask();
        int binFrame = key & binMask;
        int nextKey = key + 1;
        if (mNextKey == key) {
            COORD4* next = mNextRotations;
            COORD4* current = mRotations;
            mRotations = next;
            mNextRotations = current;
            mNextKey = mKey;
        } else {
            if (mKey == nextKey) {
                for (int i = 0; i < map->mNumBones; i++) {
                    mNextRotations[i] = mRotations[i];
                }
                mNextKey = mKey;
            }
            DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + bin * mBinSize);
            bool restart = key < mKey && !gStepsBack;
            int cachedBinFrame;
            if (mKey == -1 || bin != cachedBin || restart) {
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
            if (cachedBinFrame < binFrame) {
                AddDeltaMask(physical, map, cachedBinFrame, binFrame, mRotations, mask);
            } else if (cachedBinFrame > binFrame) {
                SubDeltaMask(physical, map, cachedBinFrame, binFrame, mRotations, mask);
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
                weight =
                    (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
            }
        }
        if (interpolate && key < map->mNumFrames - 1) {
            UpdateNextQsMask(map, nextKey, bin, binFrame, mask);
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    Lerp(mRotations[i], mNextRotations[i], weight, rotations[bones[i] * 3]);
                }
            }
        } else {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    rotations[bones[i] * 3] = mRotations[i];
                }
            }
        }
    }
    if (map->mNumConstBones != 0) {
        for (int i = 0; i < map->mNumConstBones; i++) {
            if (mask->IsBoneSet(mConstBones[i])) {
                mConstRotations[i].Unpack(rotations[mConstBones[i] * 3]);
            }
        }
    }
    return true;
}

// AddDelta for the bones of a mask.
void FnDeltaQFast::AddDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                int last, COORD4* rotations, const BoneMask* mask) {
    const unsigned char* bones = map->mBones;
    DeltaQFastDelta* delta = (DeltaQFastDelta*)(physical + map->mNumBones) + first * map->mNumBones;
    for (int frame = first; frame < last; frame++) {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                rotations[i].x += step.x;
                rotations[i].y += step.y;
                rotations[i].z += step.z;
                rotations[i].w += step.w;
            }
            delta++;
        }
    }
}

// SubDelta for the bones of a mask.
void FnDeltaQFast::SubDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first,
                                int last, COORD4* rotations, const BoneMask* mask) {
    const unsigned char* bones = map->mBones;
    DeltaQFastDelta* delta =
        (DeltaQFastDelta*)(physical + map->mNumBones) + (first * map->mNumBones - 1);
    for (int frame = first - 1; frame >= last; frame--) {
        for (int i = map->mNumBones - 1; i >= 0; i--) {
            if (mask->IsBoneSet(bones[i])) {
                COORD4 step;
                delta->Unpack(mScales[i], step);
                rotations[i].x -= step.x;
                rotations[i].y -= step.y;
                rotations[i].z -= step.z;
                rotations[i].w -= step.w;
            }
            delta--;
        }
    }
}

// UpdateNextQs for the bones of a mask.
void FnDeltaQFast::UpdateNextQsMask(DeltaQFast* map, int key, int bin, int binFrame,
                                    const BoneMask* mask) {
    if (key != mNextKey) {
        int nextBin = key >> map->mBinShift;
        const unsigned char* bones = map->mBones;
        DeltaQFastPhysical* physical = (DeltaQFastPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    physical[i].Unpack(mNextRotations[i]);
                }
            }
        } else {
            DeltaQFastDelta* delta =
                (DeltaQFastDelta*)(physical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    delta->Unpack(mScales[i], step);
                    mNextRotations[i].x = step.x + mRotations[i].x;
                    mNextRotations[i].y = step.y + mRotations[i].y;
                    mNextRotations[i].z = step.z + mRotations[i].z;
                    mNextRotations[i].w = step.w + mRotations[i].w;
                }
                delta++;
            }
        }
        mNextKey = key;
    }
}

// Starts fast quaternion playback with no bound map or decoded samples.
FnDeltaQFast::FnDeltaQFast()
    : mScales(0), mBins(0), mBinSize(-1), mKey(-1), mUnk20(0), mRotations(0), mNextKey(-1),
      mUnk2C(0), mNextRotations(0), mConstBones(0), mConstRotations(0), mCachedMask(0) {
    mKind = AnimTypeId::DeltaFastQuaternion;
}

// Returns the allocation that backs the fast player's sample buffers.
FnDeltaQFast::~FnDeltaQFast() {
    if (mScales != 0) {
        gMemoryPoolManager->FreeBlockAux(mScales);
    }
}

// The fast quaternion track's length in frames. With a frame list it ends at its last frame.
bool FnDeltaQFast::GetLength(float& length) const {
    const DeltaQFast* channel = (const DeltaQFast*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = frames;
    return true;
}

// Samples the entire quaternion delta pose at the end of the interval.
void FnDeltaQFast::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Adds the fast quaternion track’s animated bones to the shared selection.
bool FnDeltaQFast::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaQFast* channel = (const DeltaQFast*)mMap;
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
