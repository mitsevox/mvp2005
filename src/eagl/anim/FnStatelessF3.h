#ifndef EAGL_ANIM_FNSTATELESSF3_H
#define EAGL_ANIM_FNSTATELESSF3_H

#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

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
