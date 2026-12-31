#ifndef EAGL_ANIM_FNPHASECHAN_H
#define EAGL_ANIM_FNPHASECHAN_H

#include "eagl/anim/AnimMemoryMap.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// The stride track of a run: when the first step starts, how long the steps take, and the points of
// the stride as angles, one for every 1, 2, 4 or 8 frames.
class PhaseChannel : public AnimMemoryMap {
public:
    // The angles follow the step lengths.
    const unsigned char* GetAngles() const {
        int numSteps = mNumSteps > 1 ? mNumSteps : 2;
        return &mStepLengths[numSteps];
    }
    // A byte covers the whole circle.
    float GetAngle(int key) const {
        return GetAngles()[key] / 255.0f * 360.0f - 180.0f;
    }

    unsigned short mNumFrames;
    unsigned short mStartFrame;
    // Bit 0: the steps count from mStartFrame, else from the second step. Bit 1: a cycle. Bits 3 to
    // 6: 1, 2, 4 or 8 frames for each angle.
    unsigned char mFlags;
    unsigned char mNumSteps;
    unsigned char mStepLengths[2]; // In frames. There is room for two even when mNumSteps is 1.
};

// Plays the stride track of a run. In progress: mUnk10 isn't known.
class FnPhaseChan : public FnAnimWithMap {
public:
    FnPhaseChan() : mUnk10(0), mFramesPerAngle(1) { mKind = AnimTypeId::Phase; }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual PhaseChannel* GetPhaseChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mUnk10; // Cleared when the player binds a map.
    unsigned short mStartFrame;
    bool mFlag14; // Inverse of the map's low flag bit.
    unsigned char mFramesPerAngle;
};

} // namespace EAGLAnim

#endif
