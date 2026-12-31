#include "eagl/fnrawposechannel.h"
#include "eagl/animmath.h"
#include "eagl/animmemorymap.h"
#include "eagl/bonemask.h"
#include "eagl/quatblend.h"
#include "eagl/skeleton.h"

#include <stdio.h>

namespace EAGLAnim {

// Where blending two frames keeps the bone of the earlier one: a rotation, then a translation.
static float gEarlierBone[8];

// Reads a rotation stored as three angles in degrees.
inline void EulF3(float*& data, float* bone) {
    float angles[3];
    angles[0] = DegToRad(*data++);
    angles[1] = DegToRad(*data++);
    angles[2] = DegToRad(*data++);
    EulerToQuat(angles, bone);
}

// Reads a rotation stored as it is.
inline void QuatF4(float*& data, float* bone) {
    bone[0] = *data++;
    bone[1] = *data++;
    bone[2] = *data++;
    bone[3] = *data++;
}

// Reads a translation.
inline void TranF3(float*& data, float* bone) {
    bone[4] = *data++;
    bone[5] = *data++;
    bone[6] = *data++;
}

// Reads a rotation stored as angles from two frames and blends them.
inline void EulF3Interp(float weight, float*& data, float*& nextData, float* bone) {
    EulF3(data, gEarlierBone);
    EulF3(nextData, bone);
    QuatBlend(*(COORD4*)gEarlierBone, *(COORD4*)bone, weight, *(COORD4*)bone);
}

// The same for a rotation stored as it is.
inline void QuatF4Interp(float weight, float*& data, float*& nextData, float* bone) {
    QuatF4(data, gEarlierBone);
    QuatF4(nextData, bone);
    QuatBlend(*(COORD4*)gEarlierBone, *(COORD4*)bone, weight, *(COORD4*)bone);
}

// The same for a translation.
inline void TranF3Interp(float weight, float*& data, float*& nextData, float* bone) {
    TranF3(data, gEarlierBone);
    TranF3(nextData, bone);
    const float* from = gEarlierBone + 4;
    float* translation = bone + 4;
    translation[0] = weight * (translation[0] - from[0]) + from[0];
    translation[1] = weight * (translation[1] - from[1]) + from[1];
    translation[2] = weight * (translation[2] - from[2]) + from[2];
}

// Replaces the kinds of value listed for each bone with the functions that read them.
void RawPoseChannel::InitAnimMemoryMap(AnimMemoryMap* map) {
    RawPoseChannel* channel = (RawPoseChannel*)map;
    int numWords = channel->mNumLayoutWords;
    Layout* layout = channel->mLayout;
    int count;
    int i = 0;
    while (i < numWords) {
        count = layout->mCount;
        layout++;
        i++;
        for (int j = 0; j < count; j++) {
            i++;
            switch (layout->mType) {
            case EUL_F3:
                layout->mRead = EulF3;
                break;
            case QUAT_F4:
                layout->mRead = QuatF4;
                break;
            case TRAN_F3:
                layout->mRead = TranF3;
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
            layout++;
        }
    }
    Layout* readLayout = channel->mLayout;
    layout = readLayout + channel->mNumLayoutWords;
    i = 0;
    while (i < numWords) {
        count = layout->mCount;
        layout++;
        i++;
        for (int j = 0; j < count; j++) {
            i++;
            switch (layout->mType) {
            case EUL_F3:
                layout->mBlend = EulF3Interp;
                break;
            case QUAT_F4:
                layout->mBlend = QuatF4Interp;
                break;
            case TRAN_F3:
                layout->mBlend = TranF3Interp;
                break;
            default:
                printf("Bad signature channel type\n");
                break;
            }
            layout++;
        }
    }
}

// The pose at a time, blended from the frames around it when asked to.
void RawPoseChannel::Eval(float time, float* pose, bool interpolate, const BoneMask* mask) {
    int count;
    int i;
    BlendFunction blend;
    int frame = (int)time;
    if (frame < 0) {
        EvalFrame(0, pose, mask);
    } else if (frame >= mNumFrames - 1) {
        EvalFrame(mNumFrames - 1, pose, mask);
    } else {
        float weight = time - frame;
        if (weight != 0.0f && interpolate) {
            Layout* readLayout = mLayout;
            Layout* layout = readLayout + mNumLayoutWords;
            float* bone = pose;
            float* data = (float*)(layout + mNumLayoutWords) + frame * mFrameSize;
            float* nextData = (float*)(layout + mNumLayoutWords) + (frame + 1) * mFrameSize;
            Layout* end = layout + mNumLayoutWords;
            if (mask == 0) {
                while (layout < end) {
                    count = (layout++)->mCount;
                    for (i = 0; i < count; i++) {
                        blend = (layout++)->mBlend;
                        blend(weight, data, nextData, bone + 4);
                    }
                    bone += FLOATS_PER_BONE;
                }
            } else {
                int index = 0;
                while (layout < end) {
                    count = (layout++)->mCount;
                    if (mask->IsBoneSet(index)) {
                        for (i = 0; i < count; i++) {
                            blend = (layout++)->mBlend;
                            blend(weight, data, nextData, bone + 4);
                        }
                    } else {
                        for (i = 0; i < count; i++) {
                            blend = (layout++)->mBlend;
                            if (blend == EulF3Interp || blend == TranF3Interp) {
                                data += 3;
                                nextData += 3;
                            } else if (blend == QuatF4Interp) {
                                data += 4;
                                nextData += 4;
                            }
                        }
                    }
                    bone += FLOATS_PER_BONE;
                    index++;
                }
            }
        } else {
            EvalFrame(frame, pose, mask);
        }
    }
}

// The pose of one stored frame.
void RawPoseChannel::EvalFrame(int frame, float* pose, const BoneMask* mask) {
    int count;
    int i;
    ReadFunction read;
    Layout* layout = mLayout;
    float* data = (float*)(layout + mNumLayoutWords + mNumLayoutWords) + frame * mFrameSize;
    Layout* end = layout + mNumLayoutWords;
    if (mask == 0) {
        while (layout < end) {
            count = (layout++)->mCount;
            for (i = 0; i < count; i++) {
                read = (layout++)->mRead;
                read(data, pose + 4);
            }
            pose += FLOATS_PER_BONE;
        }
    } else {
        int bone = 0;
        while (layout < end) {
            count = (layout++)->mCount;
            if (mask->IsBoneSet(bone)) {
                for (i = 0; i < count; i++) {
                    read = (layout++)->mRead;
                    read(data, pose + 4);
                }
            } else {
                for (i = 0; i < count; i++) {
                    read = (layout++)->mRead;
                    if (read == EulF3 || read == TranF3) {
                        data += 3;
                    } else if (read == QuatF4) {
                        data += 4;
                    }
                }
            }
            pose += FLOATS_PER_BONE;
            bone++;
        }
    }
}

} // namespace EAGLAnim
