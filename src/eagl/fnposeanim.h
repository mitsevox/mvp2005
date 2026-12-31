#ifndef EAGL_FNPOSEANIM_H
#define EAGL_FNPOSEANIM_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

// Whole poses that tracks refer to by number.
struct PosePalette {
    const float* mPoses; // Each pose has its rotations, then its positions, 4 floats each.
    const unsigned short* mOffsets; // Where each of them goes in a player's pose.
    unsigned char mUnk08;
    unsigned char mNumRotations;
    unsigned char mNumPositions;
};

// The palettes of one animation bank.
class PosePaletteBank {
public:
    int mUnk00;
    int mUnk04;
    const PosePalette* mPalettes[1];
};

// A track of poses taken from a palette.
class PoseAnim : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    unsigned short mNumFrames;
    unsigned char mPalette;
    const unsigned char* mPoses; // The palette's pose for each key.
    const unsigned short* mFrameNumbers;
};

// Plays a track of poses taken from a palette.
class FnPoseAnim : public FnAnimWithMap {
public:
    FnPoseAnim();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual int GetDimension() const;
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mKeyIndex;
};

} // namespace EAGLAnim

#endif
