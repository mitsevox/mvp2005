#include "eagl/fndeltaf1.h"
#include "eagl/animmath.h"
#include "eagl/animmemorymap.h"
#include "eagl/animtypeid.h"
#include "eagl/bonemask.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/skeleton.h"

extern "C" int gStepsBack;

namespace EAGLAnim {

// The same as FnDeltaF3::EvalSQT for single values.
bool FnDeltaF1::EvalSQT(float time, float* pose, const BoneMask* mask) {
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
    const DeltaF1* map = (const DeltaF1*)mMap;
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
    int numBones = map->mNumBoneOffsets;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const unsigned short* physical = map->GetBin(bin);
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        float* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || binFrame == 0 || restart) {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            mCurrentSamples[i] = mDecodeTable[i].Unpack(physical[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        const unsigned char* delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mCurrentSamples[i] += mDecodeTable[i].UnpackStep(delta[i]);
            }
            delta += numBones;
        }
    } else if (cachedBinFrame > binFrame) {
        const unsigned char* delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                mCurrentSamples[i] -= mDecodeTable[i].UnpackStep(delta[i]);
            }
            delta -= numBones;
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
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    mNextSamples[i] = mDecodeTable[i].Unpack(physical[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            } else {
                const unsigned char* delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    mNextSamples[i] = mCurrentSamples[i] + mDecodeTable[i].UnpackStep(delta[i]);
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            pose[offsets[i]] = mCurrentSamples[i];
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            pose[offset] = *constValues++;
        }
    }
    return true;
}

// The room that the masked calls of FnDeltaF3 and FnDeltaF1 have for the bones of their tracks.
// They don't check that a map stays below it.
enum { MAX_MASKED_TRACKS = 80 };

// The same as EvalSQT for the bones of a mask.
bool FnDeltaF1::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mNextKey = mKey = -1;
    }
    const DeltaF1* map = (const DeltaF1*)mMap;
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
    int numBones = map->mNumBoneOffsets;
    int bin = key >> binShift;
    int cachedBin = mKey >> binShift;
    int binMask = map->GetBinMask();
    int binFrame = key & binMask;
    const unsigned short* physical = map->GetBin(bin);
    const unsigned short* boneOffsets = map->mBoneOffsets;
    unsigned char bones[MAX_MASKED_TRACKS];
    int i = 0;
    if (numBones != 0) {
        do {
            bones[i] = boneOffsets[i] / FLOATS_PER_BONE;
            i++;
        } while (i < map->mNumBoneOffsets);
    }
    bool restart = key < mKey && !gStepsBack;
    int cachedBinFrame;
    if (key == mNextKey) {
        float* current = mCurrentSamples;
        mCurrentSamples = mNextSamples;
        mNextSamples = current;
        mNextKey = -1;
        mKey = key;
        cachedBinFrame = binFrame;
    } else if (mKey == -1 || bin != cachedBin || restart) {
        for (i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                mCurrentSamples[i] = mDecodeTable[i].Unpack(physical[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    const unsigned char* delta;
    if (cachedBinFrame < binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame);
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mCurrentSamples[i] += mDecodeTable[i].UnpackStep(delta[i]);
                }
            }
            delta += numBones;
        }
    } else if (cachedBinFrame > binFrame) {
        delta = map->GetDelta(physical, cachedBinFrame - 1);
        for (int f = cachedBinFrame - 1; f >= binFrame; f--) {
            for (int i = 0; i < map->mNumBoneOffsets; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    mCurrentSamples[i] -= mDecodeTable[i].UnpackStep(delta[i]);
                }
            }
            delta -= numBones;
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
        if (nextKey == mNextKey) {
            for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                if (mask->IsBoneSet(bones[i])) {
                    pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                }
            }
        } else {
            if (nextBin != bin) {
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mNextSamples[i] = mDecodeTable[i].Unpack(physical[i]);
                        pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                    }
                }
            } else {
                delta = map->GetDelta(physical, binFrame);
                for (int i = 0; i < map->mNumBoneOffsets; offsets++, i++) {
                    if (mask->IsBoneSet(bones[i])) {
                        mNextSamples[i] = mCurrentSamples[i] + mDecodeTable[i].UnpackStep(delta[i]);
                        pose[*offsets] = Lerp(mCurrentSamples[i], mNextSamples[i], weight);
                    }
                }
            }
            mNextKey = nextKey;
        }
    } else {
        for (int i = 0; i < map->mNumBoneOffsets; i++) {
            if (mask->IsBoneSet(bones[i])) {
                pose[offsets[i]] = mCurrentSamples[i];
            }
        }
    }
    if (map->mNumConstBones != 0) {
        const unsigned short* place = map->GetConstBoneIdx();
        const float* constValues = map->GetConstPhysical();
        for (int i = 0; i < map->mNumConstBones; i++) {
            unsigned short offset = *place++;
            if (mask->IsBoneSet(offset / FLOATS_PER_BONE)) {
                pose[offset] = *constValues++;
            } else {
                constValues++;
            }
        }
    }
    return true;
}

// Reserve both sample buffers and expand the packed channel parameters.
void FnDeltaF1::InitBuffersAsRequired() {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    if (channel->mNumBoneOffsets == 0) {
        return;
    }
    mSampleBuffer = mCurrentSamples =
        (float*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mNextSampleBuffer = mNextSamples =
        (float*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(float));
    mDecodeTable = (DecodeParameters*)gMemoryPoolManager->NewBlockAux(channel->mNumBoneOffsets * sizeof(DecodeParameters));
    const DeltaF1::ChannelParameters* input = channel->mChannelParameters;
    for (int i = 0; i < channel->mNumBoneOffsets; ++i, ++input) {
        mDecodeTable[i].mBase = input->mBase;
        mDecodeTable[i].mAbsoluteStep = input->mRange;
        mDecodeTable[i].mAbsoluteStep *= 1.0f / 65535.0f;
        float bias = (int)input->mBias * (1.0f / 65535.0f);
        mDecodeTable[i].mBias = (bias + bias) * input->mRange - input->mRange;
        float delta = (int)input->mDelta * (1.0f / 65535.0f);
        mDecodeTable[i].mDeltaStep = (delta + delta) * input->mRange;
        mDecodeTable[i].mDeltaStep *= 1.0f / 255.0f;
    }
}

// Starts an unbound delta player with no cached samples.
FnDeltaF1::FnDeltaF1()
    : mKey(-1), mSampleBuffer(0), mCurrentSamples(0), mNextKey(-1),
      mNextSampleBuffer(0), mNextSamples(0) {
    mKind = AnimTypeId::DeltaSingleComponent;
}

// Releases the three allocations made for delta sample decoding.
FnDeltaF1::~FnDeltaF1() {
    if (mCurrentSamples != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mNextSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mDecodeTable);
    }
}

// Binds the new map and invalidates both cached samples.
void FnDeltaF1::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mNextKey = mKey = -1;
}

// The last indexed frame determines the duration of a sparse channel.
bool FnDeltaF1::GetLength(float& length) const {
    const DeltaF1* channel = (const DeltaF1*)mMap;
    int frames = channel->mFrameNumbers == 0
                     ? channel->mNumFrames
                     : channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
    length = (unsigned short)frames;
    return true;
}

// Samples the single-component delta track at the interval endpoint.
void FnDeltaF1::Eval(float, float time, float* values) {
    EvalSQT(time, values, 0);
}

// Passes the same time to both ends of the single-component sample interval.
bool FnDeltaF1::EvalAtTime(float time, float* values) {
    Eval(time, time, values);
    return true;
}

// The single-component velocity track is sampled at one time.
bool FnDeltaF1::EvalVel2D(float time, float* velocity) {
    Eval(time, time, velocity);
    return true;
}

// Collects the bones animated by the single-component delta channels.
bool FnDeltaF1::GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
    const DeltaF1* channel = (const DeltaF1*)mMap;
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
