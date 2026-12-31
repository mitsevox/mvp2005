#include "eagl/fnphasechan.h"
#include "eagl/animmemorymap.h"

namespace EAGLAnim {

// The point of the stride at a time, blended from the packed angles around it. Past the last angle
// it goes on at the pace of the last two. A cycle starts over after its last frame. EA's mistake: a
// time below 0 comes out past the end of the cycle, as in FnCycle::WrapTime, so the runner's stride
// is read beyond the track's last angle.
void FnPhaseChan::Eval(float, float time, float* values) {
    const PhaseChannel* channel = (const PhaseChannel*)mMap;
    int lastFrame = channel->mNumFrames - 1;
    int cycles;
    if (channel->mFlags & 2) {
        if (time < 0.0f) {
            cycles = (int)(time / lastFrame);
            time = lastFrame - (time - cycles * lastFrame);
        } else if (time > lastFrame) {
            float over = time - lastFrame;
            cycles = (int)(over / lastFrame);
            time = over - cycles * lastFrame;
        }
    }
    int key = (int)time / mFramesPerAngle;
    float weight = (time - key * mFramesPerAngle) / mFramesPerAngle;
    float angle = channel->GetAngle(key);
    *values = angle; // Overwritten in both cases below.
    if (key < lastFrame / mFramesPerAngle + 1) {
        *values = (1.0f - weight) * angle + weight * channel->GetAngle(key + 1);
    } else {
        *values = (1.0f + weight) * angle - weight * channel->GetAngle(key - 1);
    }
}

// Makes the loaded phase track available to callers that align playback.
PhaseChannel* FnPhaseChan::GetPhaseChan() {
    return (PhaseChannel*)mMap;
}

// Reports the phase track's length in frames independently of its lane count.
bool FnPhaseChan::GetLength(float& length) const {
    length = ((const PhaseChannel*)mMap)->mNumFrames;
    return true;
}

// Binds a track. Its flags say how many frames lie between two angles.
void FnPhaseChan::SetAnimMemoryMap(AnimMemoryMap* map) {
    mMap = map;
    const PhaseChannel* channel = (const PhaseChannel*)map;
    mUnk10 = 0;
    mStartFrame = channel->mStartFrame;
    bool lowFlag = channel->mFlags & 1;
    mFlag14 = !lowFlag;
    unsigned char framesPerAngle;
    if (channel->mFlags & 8) {
        framesPerAngle = 1;
    } else if (channel->mFlags & 16) {
        framesPerAngle = 2;
    } else if (channel->mFlags & 32) {
        framesPerAngle = 4;
    } else {
        framesPerAngle = (channel->mFlags & 64) ? 8 : 1;
    }
    mFramesPerAngle = framesPerAngle;
}

} // namespace EAGLAnim
