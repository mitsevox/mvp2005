#include "eagl/fndeltaf3.h"
#include "eagl/animmath.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/skeleton.h"

extern "C" int gStepsBack;

namespace EAGLAnim {

// Puts the positions at a time into a pose, in the way of FnDeltaQFast::EvalSQT.
bool FnDeltaF3::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mCurrentSamples == 0) {
        InitBuffersAsRequired();
    }
    if (mask != 0) {
        return EvalSQTMask(time, pose, mask);
    }
    if (mCachedMask != 0) {
        mCachedMask = 0;
        mNextKey = mKey = -1;
    }
    const DeltaF3* map = (const DeltaF3*)mMap;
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
    int binShift = map->mBinShift;
    int deltaSize = map->GetDeltaSize();
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const DeltaF3Physical* physical = map->GetBin(bin);
    COORD4 step;
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        COORD4* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            mDecodeTable[i].Unpack(physical[i], mCurrentSamples[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    const DeltaF3Delta* delta;
    int f;
    if (cachedBinFrame < binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame);
        for (f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mDecodeTable[i].UnpackStep(delta[i], step);
                mCurrentSamples[i].x += step.x;
                mCurrentSamples[i].y += step.y;
                mCurrentSamples[i].z += step.z;
            }
            delta = (const DeltaF3Delta*)((const char*)delta + deltaSize);
        }
    } else if (cachedBinFrame > binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mDecodeTable[i].UnpackStep(delta[i], step);
                mCurrentSamples[i].x -= step.x;
                mCurrentSamples[i].y -= step.y;
                mCurrentSamples[i].z -= step.z;
            }
            delta = (const DeltaF3Delta*)((const char*)delta - deltaSize);
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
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
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        const DeltaF3Physical* next = physical;
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, next++, i++) {
                    mDecodeTable[i].Unpack(*next, mNextSamples[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            } else {
                delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    COORD4 step;
                    COORD4 unused; // Nothing uses it.
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mNextSamples[i].x = mCurrentSamples[i].x + step.x;
                    mNextSamples[i].y = mCurrentSamples[i].y + step.y;
                    mNextSamples[i].z = mCurrentSamples[i].z + step.z;
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            *(COORD3*)&pose[offsets[i]] = *(COORD3*)&mCurrentSamples[i];
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            int offset = *place++;
            pose[offset++] = *constValues++;
            pose[offset++] = *constValues++;
            pose[offset] = *constValues++;
        }
    }
    return true;
}

// The room that the masked calls of FnDeltaF3 and FnDeltaF1 have for the bones of their tracks.
// They don't check that a map stays below it.
enum { MAX_MASKED_TRACKS = 80 };

// The same as EvalSQT for the bones of a mask.
bool FnDeltaF3::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    const DeltaF3* map = (const DeltaF3*)mMap;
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
    int binShift = map->mBinShift;
    int deltaSize = map->GetDeltaSize();
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const DeltaF3Physical* physical = map->GetBin(bin);
    const unsigned short* boneOffsets = map->mBoneOffsets;
    COORD4 step;
    unsigned char bones[MAX_MASKED_TRACKS];
    int i = 0;
    if (map->mNumBoneOffsets != 0) {
        do {
            bones[i] = boneOffsets[i] / FLOATS_PER_BONE;
            i++;
        } while (i < map->mNumBoneOffsets);
    }
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        COORD4* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || restart) {
        for (i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mDecodeTable[i].Unpack(physical[i], mCurrentSamples[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        const DeltaF3Delta* delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mCurrentSamples[i].x += step.x;
                    mCurrentSamples[i].y += step.y;
                    mCurrentSamples[i].z += step.z;
                }
            }
            delta = (const DeltaF3Delta*)((const char*)delta + deltaSize);
        }
    } else if (cachedBinFrame > binFrame) {
        const DeltaF3Delta* delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mDecodeTable[i].UnpackStep(delta[i], step);
                    mCurrentSamples[i].x -= step.x;
                    mCurrentSamples[i].y -= step.y;
                    mCurrentSamples[i].z -= step.z;
                }
            }
            delta = (const DeltaF3Delta*)((const char*)delta - deltaSize);
        }
    }
    mKey = key;
    bool interpolate;
    float weight = 1.0f;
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
            weight = (time - keyTime) / ((float)map->mFrameNumbers[key] - keyTime);
        }
    }
    const unsigned short* offsets = map->mBoneOffsets;
    if (interpolate && key < map->mNumFrames - 1) {
        int nextBin = nextKey >> binShift;
        physical = map->GetBin(nextBin);
        const DeltaF3Physical* next = physical;
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                if (mask->IsBoneSet(bones[i])) {
                    pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                    pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                    pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                }
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, next++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mDecodeTable[i].Unpack(*next, mNextSamples[i]);
                        mNextKey = nextKey;
                        pose[*offsets] = Lerp(mCurrentSamples[i].x, mNextSamples[i].x, weight);
                        pose[*offsets + 1] = Lerp(mCurrentSamples[i].y, mNextSamples[i].y, weight);
                        pose[*offsets + 2] = Lerp(mCurrentSamples[i].z, mNextSamples[i].z, weight);
                    }
                }
            } else {
                const DeltaF3Delta* delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        COORD4 step;
                        mDecodeTable[i].UnpackStep(delta[i], step);
                        mNextKey = nextKey;
                        mNextSamples[i].x = mCurrentSamples[i].x + step.x;
                        mNextSamples[i].y = mCurrentSamples[i].y + step.y;
                        mNextSamples[i].z = mCurrentSamples[i].z + step.z;
                        pose[*offsets] = step.x * weight + mCurrentSamples[i].x;
                        pose[*offsets + 1] = step.y * weight + mCurrentSamples[i].y;
                        pose[*offsets + 2] = step.z * weight + mCurrentSamples[i].z;
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                *(COORD3*)&pose[offsets[i]] = *(COORD3*)&mCurrentSamples[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            if (mask->IsBoneSet(offset / FLOATS_PER_BONE)) {
                pose[offset++] = *constValues++;
                pose[offset++] = *constValues++;
                pose[offset] = *constValues++;
            } else {
                constValues += 3;
            }
        }
    }
    return true;
}

// Reserve both sample buffers and expand the packed channel parameters.
void FnDeltaF3::InitBuffersAsRequired() {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    if (channel->mNumBoneOffsets == 0) {
        return;
    }
    mSampleBuffer = mCurrentSamples =
        (COORD4*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(COORD4));
    mNextSampleBuffer = mNextSamples =
        (COORD4*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(COORD4));
    mDecodeTable = (DecodeParameters*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
    const DeltaF3::ChannelParameters* input = channel->mChannelParameters;
    for (int i = 0; i < channel->mNumBoneOffsets; ++input, ++i) {
        for (int component = 0; component < 3; ++component) {
            mDecodeTable[i].mBase[component] = input->mBase[component];
            mDecodeTable[i].mAbsoluteStep[component] = input->mRange[component];
            mDecodeTable[i].mAbsoluteStep[component] *= 1.0f / 65535.0f;
            float bias = (int)input->mBias[component] * (1.0f / 65535.0f);
            mDecodeTable[i].mBias[component] = (bias + bias) * input->mRange[component] - input->mRange[component];
            float delta = (int)input->mDelta[component] * (1.0f / 65535.0f);
            mDecodeTable[i].mDeltaStep[component] = (delta + delta) * input->mRange[component];
            mDecodeTable[i].mDeltaStep[component] *= 1.0f / 255.0f;
        }
    }
}

// Starts an unbound delta player with no cached samples.
FnDeltaF3::FnDeltaF3()
    : mKey(-1), mSampleBuffer(0), mCurrentSamples(0), mNextKey(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaThreeComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF3::~FnDeltaF3() {
    if (mCurrentSamples != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mNextSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mDecodeTable);
    }
}

// Binds the new map and invalidates both cached samples.
void FnDeltaF3::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mNextKey = mKey = -1;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaF3::GetLength(float& length) const {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// Samples the three-component delta pose at the interval endpoint.
void FnDeltaF3::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Passes the same time to both ends of the three-component sample interval.
bool FnDeltaF3::EvalAtTime(float time, float* values) {
    Eval(time, time, values);
    return true;
}

// Supplies planar velocity by sampling the delta track at one time.
bool FnDeltaF3::EvalVel2D(float time, float* velocity) {
    Eval(time, time, velocity);
    return true;
}

// Collects the bones animated by the three-component delta channels.
bool FnDeltaF3::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaF3* channel = (const DeltaF3*)mMap;
    for (int i = channel->mNumBoneOffsets - 1; i >= 0; --i) {
        unsigned short bone = channel->mBoneOffsets[i] / FLOATS_PER_BONE;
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
