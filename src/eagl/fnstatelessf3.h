#ifndef EAGL_FNSTATELESSF3_H
#define EAGL_FNSTATELESSF3_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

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

// Plays a track of whole positions.
class FnStatelessF3 : public FnAnimWithMap {
public:
    FnStatelessF3();
    virtual ~FnStatelessF3();
    virtual void UseFPS(bool enable);
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual int GetDimension() const;
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual const AttributeBlock* GetAttributeBlock();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    bool EvalSQTfast(float time, float* pose, const BoneMask* mask, bool interpolate, int key,
                     float weight);

    // Releases player storage through the same allocator as the channel pool.
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate, int key,
                     float weight);

    unsigned short mKeyIndex;
    unsigned char mUseFPS;
    unsigned char mFramesPerSecond;
    const BoneMask* mCachedMask;
};

} // namespace EAGLAnim

#endif
