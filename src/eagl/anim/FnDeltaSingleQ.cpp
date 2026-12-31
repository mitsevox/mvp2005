#pragma implementation "FnDeltaSingleQ.h"

#include "eagl/anim/FnDeltaSingleQ.h"

namespace EAGLAnim {

// The same where a turns about x only and b about y only.
static inline void QuatMultiplyXY(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w;
    result.y = a.w * b.y;
    result.z = -a.x * b.y;
    result.w = a.w * b.w;
}

// The rotation a followed by the rotation b, where a turns about x only.
static inline void QuatMultiplyByX(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w + a.w * b.x;
    result.y = a.x * b.z + a.w * b.y;
    result.z = -a.x * b.y + a.w * b.z;
    result.w = -a.x * b.x + a.w * b.w;
}

// The same where b turns about z only.
static inline void QuatMultiplyZ(const COORD4& a, const COORD4& b, COORD4& result) {
    result.x = a.x * b.w - a.y * b.z;
    result.y = a.x * b.z + a.y * b.w;
    result.z = a.z * b.w + a.w * b.z;
    result.w = -a.z * b.z + a.w * b.w;
}

// Three rotations: a about x, then b about y, then c about z.
static inline void QuatMultiplyXYZ(const COORD4& a, const COORD4& b, const COORD4& c,
                                   COORD4& result) {
    COORD4 ab;
    QuatMultiplyXY(a, b, ab);
    QuatMultiplyZ(ab, c, result);
}

// Puts the rotations at a time into a pose, in the way of FnDeltaQ::EvalSQT, for bones that turn
// about one axis. Going backwards always starts at the first frame of the bin.
bool FnDeltaSingleQ::EvalSQT(float time, float* pose, const BoneMask* mask) {
    if (mask != 0) {
        return EvalSQTMasked(time, mask, pose);
    }
    InitBuffersAsRequired();
    DeltaSingleQ* map = (DeltaSingleQ*)mMap;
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
    DeltaSingleQPhysical* physical = (DeltaSingleQPhysical*)(mBins + bin * mBinSize);
    const unsigned char* bones = map->mBones;
    int cachedBinFrame;
    if (mKey == -1 || bin != cachedBin || key < mKey) {
        for (int i = 0; i < map->mNumBones; i++) {
            physical[i].Unpack(mRanges[i].mAxis, mRotations[i]);
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        DeltaSingleQDelta* delta =
            (DeltaSingleQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                DeltaSingleQScale scale;
                mRanges[i].Unpack(scale);
                delta->Unpack(scale, step);
                mRotations[i].x += step.x;
                mRotations[i].y += step.y;
                mRotations[i].z += step.z;
                mRotations[i].w += step.w;
                delta++;
            }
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
        DeltaSingleQPhysical* nextPhysical =
            (DeltaSingleQPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                COORD4 rotation;
                nextPhysical[i].Unpack(mRanges[i].mAxis, step);
                LerpNormalize(mRotations[i], step, weight, rotation);
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], rotation,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
            }
        } else {
            DeltaSingleQDelta* delta =
                (DeltaSingleQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                COORD4 step;
                COORD4 rotation;
                DeltaSingleQScale scale;
                mRanges[i].Unpack(scale);
                delta->Unpack(scale, step);
                step.x += mRotations[i].x;
                step.y += mRotations[i].y;
                step.z += mRotations[i].z;
                step.w += mRotations[i].w;
                LerpNormalize(mRotations[i], step, weight, rotation);
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], rotation,
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
                delta++;
            }
        }
    } else {
        for (int i = 0; i < map->mNumBones; i++) {
            switch (mRanges[i].mAxis) {
            case TurnAxis::X:
                QuatMultiplyByX(mRotations[i], mAfter[i],
                                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            case TurnAxis::Y:
                QuatMultiplyXYZ(mBefore[i], mRotations[i], mAfter[i],
                                *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            case TurnAxis::Z:
            default:
                QuatMultiplyZ(mBefore[i], mRotations[i],
                              *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                break;
            }
        }
    }
    return true;
}

// The same for the bones of a mask only. EA's mistake: unlike FnDeltaQ::EvalSQTMasked it keeps the
// key it reached, so the next call can take rotations of other bones that belong to an earlier key.
bool FnDeltaSingleQ::EvalSQTMasked(float time, const BoneMask* mask, float* pose) {
    InitBuffersAsRequired();
    DeltaSingleQ* map = (DeltaSingleQ*)mMap;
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
    DeltaSingleQPhysical* physical = (DeltaSingleQPhysical*)(mBins + bin * mBinSize);
    const unsigned char* bones = map->mBones;
    int cachedBinFrame;
    if (mKey == -1 || bin != cachedBin || key < mKey) {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                physical[i].Unpack(mRanges[i].mAxis, mRotations[i]);
            }
        }
        cachedBinFrame = 0;
    } else {
        cachedBinFrame = mKey & binMask;
    }
    int nextKey = key + 1;
    if (cachedBinFrame < binFrame) {
        DeltaSingleQDelta* delta =
            (DeltaSingleQDelta*)(physical + map->mNumBones) + cachedBinFrame * map->mNumBones;
        for (int f = cachedBinFrame; f < binFrame; f++) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    DeltaSingleQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    mRotations[i].x += step.x;
                    mRotations[i].y += step.y;
                    mRotations[i].z += step.z;
                    mRotations[i].w += step.w;
                }
                delta++;
            }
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
        DeltaSingleQPhysical* nextPhysical =
            (DeltaSingleQPhysical*)(mBins + nextBin * mBinSize);
        if (nextBin != bin) {
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    COORD4 rotation;
                    nextPhysical[i].Unpack(mRanges[i].mAxis, step);
                    LerpNormalize(mRotations[i], step, weight, rotation);
                    switch (mRanges[i].mAxis) {
                    case TurnAxis::X:
                        QuatMultiplyByX(rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Y:
                        QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Z:
                    default:
                        QuatMultiplyZ(mBefore[i], rotation,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    }
                }
            }
        } else {
            DeltaSingleQDelta* delta =
                (DeltaSingleQDelta*)(nextPhysical + map->mNumBones) + binFrame * map->mNumBones;
            for (int i = 0; i < map->mNumBones; i++) {
                if (mask->IsBoneSet(bones[i])) {
                    COORD4 step;
                    COORD4 rotation;
                    DeltaSingleQScale scale;
                    mRanges[i].Unpack(scale);
                    delta->Unpack(scale, step);
                    step.x += mRotations[i].x;
                    step.y += mRotations[i].y;
                    step.z += mRotations[i].z;
                    step.w += mRotations[i].w;
                    LerpNormalize(mRotations[i], step, weight, rotation);
                    switch (mRanges[i].mAxis) {
                    case TurnAxis::X:
                        QuatMultiplyByX(rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Y:
                        QuatMultiplyXYZ(mBefore[i], rotation, mAfter[i],
                                        *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    case TurnAxis::Z:
                    default:
                        QuatMultiplyZ(mBefore[i], rotation,
                                      *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                        break;
                    }
                }
                delta++;
            }
        }
    } else {
        for (int i = 0; i < map->mNumBones; i++) {
            if (mask->IsBoneSet(bones[i])) {
                switch (mRanges[i].mAxis) {
                case TurnAxis::X:
                    QuatMultiplyByX(mRotations[i], mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Y:
                    QuatMultiplyXYZ(mBefore[i], mRotations[i], mAfter[i],
                                    *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                case TurnAxis::Z:
                default:
                    QuatMultiplyZ(mBefore[i], mRotations[i],
                                  *(COORD4*)&pose[bones[i] * FLOATS_PER_BONE + 4]);
                    break;
                }
            }
        }
    }
    return true;
}

// Starts the delta player with an empty sample cache.
FnDeltaSingleQ::FnDeltaSingleQ()
    : mRanges(0), mBins(0), mBinSize(-1), mKey(-1), mSampleBuffer(0), mRotations(0), mBefore(0),
      mAfter(0) {
    mKind = AnimTypeId::DeltaSingleQuaternion;
}

// Gives the player's owned decode storage back to the pool.
FnDeltaSingleQ::~FnDeltaSingleQ() {
    if (mSampleBuffer != 0) {
        gMemoryPoolManager->FreeBlockAux(mSampleBuffer);
        gMemoryPoolManager->FreeBlockAux(mBefore);
        gMemoryPoolManager->FreeBlockAux(mAfter);
    }
}

} // namespace EAGLAnim
