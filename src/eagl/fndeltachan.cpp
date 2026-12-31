#pragma implementation "fndeltachan.h"

#include "eagl/fndeltachan.h"
#include "eagl/animmemorymap.h"
#include "eagl/bonemask.h"
#include "eagl/deltacompresseddata.h"
#include "eagl/memorypoolmanager.h"
#include "eagl/quatblend.h"
#include "eagl/skeleton.h"

namespace EAGLAnim {

// The last key at or before a time. Key 0 is the start of the track, which the list leaves out: the
// frame of key 1 is the list's first. The search starts at the key of the last call.
inline int FnKeyDeltaChan::FindKey(float time) {
    const KeyDeltaMap* map = (const KeyDeltaMap*)mMap;
    int frame = (int)time;
    const unsigned short* frameNumbers = map->mFrameNumbers;
    int numKeys = map->GetNumFrames();
    if (time < frameNumbers[0]) {
        return 0;
    }
    int i;
    if (mCachedFrame <= 0) {
        i = 0;
    } else {
        i = mCachedFrame - 1;
    }
    if (frameNumbers[i] <= frame) {
        while (i < numKeys - 2 && frameNumbers[i + 1] <= frame) {
            i++;
        }
    } else {
        while (i > 0 && frameNumbers[i] > frame) {
            i--;
        }
    }
    return i + 1;
}

// Binds a delta track and prepares storage for its decoded channels.
void FnDeltaChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    const DeltaPlaybackMap* delta = (const DeltaPlaybackMap*)map;
    if (mSampleBuffer != 0) {
        int requested = delta->mData->mNumChannels;
        int previous = ((const DeltaPlaybackMap*)mMap)->mData->mNumChannels;
        if (requested >= previous) {
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
            mSampleBuffer =
                (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer =
            (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
    }
    mMap = map;
    mCachedFrame = -1;
}

// Brings the sample buffer to a frame of the track, or to the nearest one it has.
inline void FnDeltaChan::DecompressFrame(int frame) {
    const DeltaPlaybackMap* map = (const DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numFrames = map->GetNumFrames();
    if (frame >= numFrames) {
        frame = numFrames - 1;
    } else if (frame < 0) {
        frame = 0;
    }
    data->DecompressValues(0, data->mNumChannels, mCachedFrame, frame, mSampleBuffer,
                           mSampleBuffer);
    mCachedFrame = frame;
}

// The same for the groups that the mask picks.
inline void FnDeltaChan::DecompressFrame(int groupSize, int frame) {
    const DeltaPlaybackMap* map = (const DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numFrames = map->GetNumFrames();
    if (frame >= numFrames) {
        frame = numFrames - 1;
    } else if (frame < 0) {
        frame = 0;
    }
    data->DecompressValues(groupSize, mCachedFrame, frame, mSampleBuffer, mSampleBuffer,
                           mIndexedBoneCount, mIndexedBones);
    mCachedFrame = frame;
}

// Puts the values at a time where the track says they go, blended between two frames when the time
// falls there.
void FnDeltaLerpChan::Eval(float, float time, float* values) {
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(frame);
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    int numFrames = map->GetNumFrames();
    unsigned short* places = map->mBoneOffsets;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (int i = 0; i < numChannels; i++) {
            values[places[i]] = mSampleBuffer[i];
        }
    } else {
        data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, values, 1,
                                      places, time - wholeFrames);
    }
}

// Does what Eval does, for a pose. With a mask it unpacks only the values of the mask's bones.
bool FnDeltaLerpChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        int frame = (int)time;
        int wholeFrames = frame;
        int nextFrame = frame + 1;
        DecompressFrame(frame);
        DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
        int numFrames = map->GetNumFrames();
        unsigned short* places = map->mBoneOffsets;
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        if (time == wholeFrames || nextFrame >= numFrames) {
            for (int i = 0; i < numChannels; i++) {
                pose[places[i]] = mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, pose, 1,
                                          places, time - wholeFrames);
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The first call lists the values that belong to the mask's bones. EA's mistake: the list is never
// made again, not for another mask and not for another track, so a second mask still moves the
// bones of the first one.
bool FnDeltaLerpChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    unsigned short* places = map->mBoneOffsets;
    int numFrames = map->GetNumFrames();
    int numChannels = data->mNumChannels;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        for (i = 0; i < numChannels; i++) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(1, frame);
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            pose[places[index]] = mSampleBuffer[index];
        }
    } else {
        data->DecompressValuesIndexed(frame, nextFrame, mSampleBuffer, pose, 1, places,
                                      time - wholeFrames, mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// As FnDeltaLerpChan::Eval, for rotations: four values go to each place.
void FnDeltaQuatChan::Eval(float, float time, float* values) {
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(frame);
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    int numFrames = map->GetNumFrames();
    unsigned short* places = map->mBoneOffsets;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (int i = 0, group = 0; i < numChannels; i += 4, group++) {
            *(COORD4*)&values[places[group]] = *(COORD4*)&mSampleBuffer[i];
        }
    } else {
        data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, values, 4,
                                      places, time - wholeFrames);
    }
}

// Puts the rotations at a time into a pose, for all bones or for those of a mask.
bool FnDeltaQuatChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
        unsigned short* places = map->mBoneOffsets;
        const DeltaCompressedData* data = map->mData;
        int numFrames = map->GetNumFrames();
        int numChannels = data->mNumChannels;
        int frame = (int)time;
        int wholeFrames = frame;
        int nextFrame = frame + 1;
        DecompressFrame(frame);
        if (time == wholeFrames || nextFrame >= numFrames) {
            for (int i = 0, group = 0; i < numChannels; i += 4, group++) {
                *(COORD4*)&pose[places[group]] = *(COORD4*)&mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, frame, nextFrame, mSampleBuffer, pose, 4,
                                          places, time - wholeFrames);
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The first call lists the rotations that belong to the mask's bones. The list stays the same for a
// second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnDeltaQuatChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    DeltaPlaybackMap* map = (DeltaPlaybackMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    unsigned short* places = map->mBoneOffsets;
    int numFrames = map->GetNumFrames();
    int numChannels = data->mNumChannels;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        int channel;
        for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int frame = (int)time;
    int wholeFrames = frame;
    int nextFrame = frame + 1;
    DecompressFrame(4, frame);
    if (time == wholeFrames || nextFrame >= numFrames) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            *(COORD4*)&pose[places[index]] = *(COORD4*)&mSampleBuffer[index * 4];
        }
    } else {
        data->DecompressValuesIndexed(frame, nextFrame, mSampleBuffer, pose, 4, places,
                                      time - wholeFrames, mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// Binds a keyed map and retains the decode buffer when it has spare capacity.
void FnKeyDeltaChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    const KeyDeltaMap* delta = (const KeyDeltaMap*)map;
    if (mSampleBuffer != 0) {
        int requested = delta->mData->mNumChannels;
        int previous = ((const KeyDeltaMap*)mMap)->mData->mNumChannels;
        if (requested >= previous) {
            gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
            mSampleBuffer =
                (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
        }
    } else {
        mSampleBuffer =
            (float*)gMemoryPoolManager->NewBlockAux(delta->mData->mNumChannels * sizeof(float));
    }
    mMap = map;
    mCachedFrame = -1;
}

// Brings the sample buffer to the key at or before a time and returns its number.
inline int FnKeyDeltaChan::DecompressKey(float time) {
    int key = FindKey(time);
    const DeltaCompressedData* data = ((const KeyDeltaMap*)mMap)->mData;
    data->DecompressValues(0, data->mNumChannels, mCachedFrame, key, mSampleBuffer, mSampleBuffer);
    mCachedFrame = key;
    return key;
}

// The same for the groups that the mask picks.
inline int FnKeyDeltaChan::DecompressKey(int groupSize, float time) {
    int key = FindKey(time);
    const DeltaCompressedData* data = ((const KeyDeltaMap*)mMap)->mData;
    data->DecompressValues(groupSize, mCachedFrame, key, mSampleBuffer, mSampleBuffer,
                           mIndexedBoneCount, mIndexedBones);
    mCachedFrame = key;
    return key;
}

// Puts the values at a time into a pose, blended between the key before the time and the next one.
// Past the last key and before the start nothing is blended.
bool FnKeyLerpChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        int key = DecompressKey(time);
        KeyDeltaMap* map = (KeyDeltaMap*)mMap;
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        int numKeys = map->GetNumFrames();
        const unsigned short* frameNumbers = map->mFrameNumbers;
        unsigned short* places = map->mBoneOffsets;
        int keyFrame;
        if (key == 0) {
            keyFrame = 0;
        } else {
            keyFrame = frameNumbers[key - 1];
        }
        if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
            (key == 0 && time < 0.0f)) {
            for (int i = 0; i < numChannels; i++) {
                pose[places[i]] = mSampleBuffer[i];
            }
        } else {
            data->DecompressValuesIndexed(0, numChannels, key, key + 1, mSampleBuffer, pose, 1,
                                          places,
                                          (time - keyFrame) / (frameNumbers[key] - keyFrame));
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The same for the values that belong to the mask's bones. The first call lists them, and the list
// stays the same for a second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnKeyLerpChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    KeyDeltaMap* map = (KeyDeltaMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    int numKeys = map->GetNumFrames();
    const unsigned short* frameNumbers = map->mFrameNumbers;
    unsigned short* places = map->mBoneOffsets;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        for (i = 0; i < numChannels; i++) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int key = DecompressKey(1, time);
    int keyFrame;
    if (key == 0) {
        keyFrame = 0;
    } else {
        keyFrame = frameNumbers[key - 1];
    }
    if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
        (key == 0 && time < 0.0f)) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            pose[places[index]] = mSampleBuffer[index];
        }
    } else {
        data->DecompressValuesIndexed(key, key + 1, mSampleBuffer, pose, 1, places,
                                      (time - keyFrame) / (frameNumbers[key] - keyFrame),
                                      mIndexedBoneCount, mIndexedBones);
    }
    return true;
}

// As FnKeyLerpChan::EvalSQT, for rotations. The next key's rotation is unpacked for each bone and
// the two are blended with QuatBlend.
bool FnKeyQuatChan::EvalSQT(float time, float* pose, const BoneMask* mask) {
    int i;
    int channel;
    if (mask == 0) {
        if (mCachedMask != 0) {
            mCachedMask = 0;
            mCachedFrame = -1;
        }
        KeyDeltaMap* map = (KeyDeltaMap*)mMap;
        int numKeys = map->GetNumFrames();
        const DeltaCompressedData* data = map->mData;
        int numChannels = data->mNumChannels;
        const unsigned short* frameNumbers = map->mFrameNumbers;
        unsigned short* places = map->mBoneOffsets;
        int key = DecompressKey(time);
        int keyFrame;
        if (key == 0) {
            keyFrame = 0;
        } else {
            keyFrame = frameNumbers[key - 1];
        }
        if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
            (key == 0 && time < 0.0f)) {
            for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
                *(COORD4*)&pose[places[i]] = *(COORD4*)&mSampleBuffer[channel];
            }
        } else {
            float weight = (time - keyFrame) / (frameNumbers[key] - keyFrame);
            COORD4 next;
            for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
                data->DecompressValues(channel, 4, key, key + 1, &mSampleBuffer[channel],
                                       (float*)&next);
                COORD4* bone = (COORD4*)&pose[places[i]];
                QuatBlend(*(COORD4*)&mSampleBuffer[channel], next, weight, *bone);
            }
        }
    } else {
        return EvalSQTMask(time, pose, mask);
    }
    return true;
}

// The same for the rotations of the mask's bones. The first call lists them, and the list stays the
// same for a second mask, as in FnDeltaLerpChan::EvalSQTMask.
bool FnKeyQuatChan::EvalSQTMask(float time, float* pose, const BoneMask* mask) {
    int i;
    if (mask != mCachedMask) {
        mCachedMask = mask;
        mCachedFrame = -1;
    }
    KeyDeltaMap* map = (KeyDeltaMap*)mMap;
    const DeltaCompressedData* data = map->mData;
    int numChannels = data->mNumChannels;
    int numKeys = map->GetNumFrames();
    const unsigned short* frameNumbers = map->mFrameNumbers;
    unsigned short* places = map->mBoneOffsets;
    if (mIndexedBones == 0 && numChannels != 0) {
        mIndexedBones =
            (unsigned short*)gMemoryPoolManager->NewBlockAux(numChannels * sizeof(unsigned short));
        int channel;
        for (i = 0, channel = 0; channel < numChannels; i++, channel += 4) {
            unsigned char bone = places[i] / FLOATS_PER_BONE;
            if (mask->IsBoneSet(bone)) {
                mIndexedBones[mIndexedBoneCount++] = i;
            }
        }
    }
    int key = DecompressKey(4, time);
    int keyFrame;
    if (key == 0) {
        keyFrame = 0;
    } else {
        keyFrame = frameNumbers[key - 1];
    }
    if (keyFrame == time || (key == numKeys - 1 && time > frameNumbers[numKeys - 2]) ||
        (key == 0 && time < 0.0f)) {
        for (i = 0; i < mIndexedBoneCount; i++) {
            int index = mIndexedBones[i];
            *(COORD4*)&pose[places[index]] = *(COORD4*)&mSampleBuffer[index * 4];
        }
    } else {
        float weight = (time - keyFrame) / (frameNumbers[key] - keyFrame);
        COORD4 next;
        for (i = 0; i < mIndexedBoneCount; i++) {
            data->DecompressValues(mIndexedBones[i] * 4, 4, key, key + 1,
                                   &mSampleBuffer[mIndexedBones[i] * 4], (float*)&next);
            COORD4* bone = (COORD4*)&pose[places[mIndexedBones[i]]];
            QuatBlend(*(COORD4*)&mSampleBuffer[mIndexedBones[i] * 4], next, weight,
                      *bone);
        }
    }
    return true;
}

// Starts the delta player with an empty sample cache.
FnDeltaChan::FnDeltaChan()
    : mCachedFrame(-1), mSampleBuffer(0), mIndexedBoneCount(0), mIndexedBones(0), mCachedMask(0) {
}

} // namespace EAGLAnim
