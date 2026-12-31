#ifndef EAGL_ANIM_STATELESSQ_H
#define EAGL_ANIM_STATELESSQ_H

#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

class AttributeBlock;
class FnStatelessF3;

// Whole rotations for every stored frame, as four halfwords each, with the track of the positions
// that go with them. Without frame numbers every frame is stored.
class StatelessQ : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBoneIndices;
    FnStatelessF3* mPositionTrack;
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones; // Their indices and rotations follow those of the others.
    unsigned short mRotations[1];
};

} // namespace EAGLAnim

#endif
