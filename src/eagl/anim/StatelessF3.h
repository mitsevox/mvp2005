#ifndef EAGL_ANIM_STATELESSF3_H
#define EAGL_ANIM_STATELESSF3_H

#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

class AttributeBlock;

// Three-part values, such as positions, for every stored frame. In progress: Range's other floats
// and mUnk14 aren't known.
class StatelessF3 : public AnimMemoryMap {
public:
    // How the samples of a three-component value are packed.
    struct Range {
        float mUnk00[4];
        float mScale[3];
        float mUnk1C;
    };

    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned short* mComponentOffsets;
    unsigned short mNumFrames;
    unsigned char mNumComponents;
    unsigned char mNumConstComponents; // Their offsets and values follow those of the others.
    int mUnk14;
    Range mRanges[1];
};

} // namespace EAGLAnim

#endif
