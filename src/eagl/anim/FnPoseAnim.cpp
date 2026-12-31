#include "eagl/anim/FnPoseAnim.h"
#include "eagl/anim/AnimMemoryMap.h"
#include "eagl/anim/PoseAnim.h"
#include "eagl/quatblend.h"

namespace EAGLAnim {

// Puts the palette's pose at a time into a pose. Between two keys the weight follows a smooth
// curve. A palette lists its values from the first bone, and the loops run from the last.
bool FnPoseAnim::EvalPose(float time, const PosePaletteBank* palette, float* pose) {
    const PoseAnim* channel = (const PoseAnim*)mMap;
    int frame = (int)time;
    bool interpolate = false;
    float weight = 0.0f;
    int key;
    int i;
    if (time <= channel->mFrameNumbers[0]) {
        key = 0;
    } else {
        if (time >= channel->mFrameNumbers[channel->mNumFrames - 1]) {
            key = channel->mNumFrames - 1;
        } else {
            const unsigned short* frameNumbers = channel->mFrameNumbers;
            key = mKeyIndex;
            if (frameNumbers[key] <= frame) {
                while (key < channel->mNumFrames - 1 && frameNumbers[key + 1] <= frame) {
                    key++;
                }
            } else {
                while (key > 0 && frameNumbers[key] > frame) {
                    key--;
                }
            }
            if (channel->mNumFrames != 0) {
                float keyTime = (float)frameNumbers[key];
                interpolate = time != keyTime;
                if (interpolate) {
                    weight = (time - keyTime) /
                             ((float)frameNumbers[key + 1] - keyTime);
                }
            }
        }
    }
    mKeyIndex = key;
    const PosePalette* poses = palette->mPalettes[channel->mPalette];
    int index = channel->mPoses[key];
    const float* values = poses->mPoses;
    int numRotations = poses->mNumRotations;
    int numPositions = poses->mNumPositions;
    const unsigned short* offsets = poses->mOffsets;
    if (interpolate) {
        int nextIndex = channel->mPoses[key + 1];
        weight = weight * ((3.0f - 2.0f * weight) * weight);
        int from = (index + 1) * ((numRotations + numPositions) * 4) - 4;
        int to = (nextIndex + 1) * ((numRotations + numPositions) * 4) - 4;
        for (i = numPositions - 1; i >= 0; i--) {
            int offset = offsets[numRotations + i];
            pose[offset] = (values[to] - values[from]) * weight + values[from];
            pose[offset + 1] = (values[to + 1] - values[from + 1]) * weight + values[from + 1];
            pose[offset + 2] = (values[to + 2] - values[from + 2]) * weight + values[from + 2];
            from -= 4;
            to -= 4;
        }
        for (i = numRotations - 1; i >= 0; i--) {
            QuatBlend(*(const COORD4*)&values[from], *(const COORD4*)&values[to], weight,
                      *(COORD4*)&pose[offsets[i]]);
            from -= 4;
            to -= 4;
        }
    } else {
        int from = (index + 1) * ((numRotations + numPositions) * 4) - 4;
        for (i = numPositions - 1; i >= 0; i--) {
            int offset = offsets[numRotations + i];
            pose[offset] = values[from];
            pose[offset + 1] = values[from + 1];
            pose[offset + 2] = values[from + 2];
            from -= 4;
        }
        for (i = numRotations - 1; i >= 0; i--) {
            int offset = offsets[i];
            pose[offset] = values[from];
            pose[offset + 1] = values[from + 1];
            pose[offset + 2] = values[from + 2];
            pose[offset + 3] = values[from + 3];
            from -= 4;
        }
    }
    return true;
}

// Reports the palette animation's sample width.
int FnPoseAnim::GetDimension() const {
    return mMap->mDimension;
}

// Starts palette pose sampling with the first key selected.
FnPoseAnim::FnPoseAnim() {
    mKind = AnimTypeId::PalettePose;
    mKeyIndex = 0;
}

// Starts palette sampling from the first key in the new map.
void FnPoseAnim::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    mKeyIndex = 0;
}

// A palette track doesn't know its length.
bool FnPoseAnim::GetLength(float& length) const {
    int frames = 0;
    length = frames;
    return true;
}

} // namespace EAGLAnim
