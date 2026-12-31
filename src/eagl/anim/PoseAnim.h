#ifndef EAGL_ANIM_POSEANIM_H
#define EAGL_ANIM_POSEANIM_H

#include "eagl/anim/AnimMemoryMap.h"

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

} // namespace EAGLAnim

#endif
