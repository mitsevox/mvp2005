#ifndef EAGL_FNSTATELESSQ_H
#define EAGL_FNSTATELESSQ_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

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

// Plays a track of whole rotations and the track of positions that goes with it.
class FnStatelessQ : public FnAnimWithMap {
public:
    FnStatelessQ();
    virtual ~FnStatelessQ();
    virtual void UseFPS(bool enable);
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual int GetDimension() const;
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual const AttributeBlock* GetAttributeBlock();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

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
