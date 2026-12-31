#ifndef EAGL_ANIM_FNDELTACHAN_H
#define EAGL_ANIM_FNDELTACHAN_H

#pragma interface

#include "eagl/anim/BoneMask.h"
#include "eagl/anim/DeltaCompressedData.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/MemoryPoolManager.h"
#include "eagl/base.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// What the two players of packed tracks with a key for every frame share.
class FnDeltaChan : public FnAnimWithMap {
public:
    FnDeltaChan();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    // Reports the loaded delta track duration in frames.
    virtual bool GetLength(float& length) const {
        length = ((const DeltaPlaybackMap*)mMap)->GetNumFrames();
        return true;
    }

    // Gives the player's owned decode storage back to the pool.
    virtual ~FnDeltaChan() {
        if (mSampleBuffer != 0) {
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        }
        if (mIndexedBones != 0) {
            gMemoryPoolManager->FreeBlockAux(mIndexedBones);
        }
    }

    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

protected:
    void DecompressFrame(int frame);
    void DecompressFrame(int groupSize, int frame);

    int mCachedFrame;
    float* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// Plays such a track of plain values.
class FnDeltaLerpChan : public FnDeltaChan {
public:
    FnDeltaLerpChan() { mKind = AnimTypeId::DeltaLerp; }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

    // Samples the interpolated delta track over a zero-length interval.
    virtual bool EvalAtTime(float time, float* values) {
        Eval(time, time, values);
        return true;
    }

    // Supplies planar velocity from a single point on the interpolated track.
    virtual bool EvalVel2D(float time, float* velocity) {
        Eval(time, time, velocity);
        return true;
    }

    // Collects the bones animated by the interpolated delta channels.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
        const DeltaPlaybackMap* channel = (const DeltaPlaybackMap*)mMap;
        for (int i = channel->mData->mNumChannels - 1; i >= 0; --i) {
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

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Plays such a track of rotations.
class FnDeltaQuatChan : public FnDeltaChan {
public:
    FnDeltaQuatChan() { mKind = AnimTypeId::DeltaQuat; }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

    // Collects the bones animated by the four-component delta channels.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
        const DeltaPlaybackMap* channel = (const DeltaPlaybackMap*)mMap;
        int numChannels = channel->mData->mNumChannels;
        for (int i = numChannels / 4 - 1; i >= 0; --i) {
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

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Shared map and decode cache for the two keyed delta players.
class FnKeyDeltaChan : public FnAnimWithMap {
public:
    FnKeyDeltaChan()
        : mCachedFrame(-1), mSampleBuffer(0), mIndexedBoneCount(0), mIndexedBones(0),
          mCachedMask(0) {}
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    // Releases the separately allocated keyed samples and selected bone indices.
    virtual ~FnKeyDeltaChan() {
        if (mSampleBuffer != 0) {
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        }
        if (mIndexedBones != 0) {
            gMemoryPoolManager->FreeBlockAux(mIndexedBones);
        }
    }

    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

    // The keyed channel includes the last indexed frame in its duration.
    virtual bool GetLength(float& length) const {
        const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
        int frames = channel->mFrameNumbers[channel->mNumFrames - 2] + 1;
        length = frames;
        return true;
    }

protected:
    int FindKey(float time);
    int DecompressKey(int key);
    int DecompressKey(int groupSize, int key);

    int mCachedFrame;
    float* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// Plays a keyed track of plain values.
class FnKeyLerpChan : public FnKeyDeltaChan {
public:
    FnKeyLerpChan() { mKind = AnimTypeId::KeyLerp; }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

    // Samples the interpolated keyed pose at the interval endpoint.
    virtual void Eval(float, float time, float* values) {
        EvalSQT(time, values, 0);
    }

    // Collects the bones animated by the interpolated key channels.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
        const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
        for (int i = channel->mData->mNumChannels - 1; i >= 0; --i) {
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

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Plays a keyed track of rotations.
class FnKeyQuatChan : public FnKeyDeltaChan {
public:
    FnKeyQuatChan() { mKind = AnimTypeId::KeyQuat; }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

    // Samples the keyed quaternion pose at the interval endpoint.
    virtual void Eval(float, float time, float* values) {
        EvalSQT(time, values, 0);
    }

    // Collects the bones animated by the four-component keyed channels.
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last) {
        const KeyDeltaMap* channel = (const KeyDeltaMap*)mMap;
        int numChannels = channel->mData->mNumChannels;
        for (int i = numChannels / 4 - 1; i >= 0; --i) {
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

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

} // namespace EAGLAnim

#endif
