#ifndef EAGL_ANIM_FNCOMPOUNDCHANNEL_H
#define EAGL_ANIM_FNCOMPOUNDCHANNEL_H

#include "eagl/anim/AnimMemoryMap.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// A channel with other animation maps stored after its header.
class CompoundChannel : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

private:
    friend class FnCompoundChannel;
    const AttributeBlock* mAttributes;
    unsigned short mNumChildren;
    unsigned short mNumFrames;
    AnimMemoryMap* mChildren[1];
};

// Evaluation of the compound map's child tracks. In progress.
class FnCompoundChannel : public FnAnimWithMap {
public:
    FnCompoundChannel() : mChildren(0), mUseFPS(false), mFramesPerSecond(0) {
        mKind = AnimTypeId::Compound;
    }
    virtual ~FnCompoundChannel();
    virtual void UseFPS(bool enabled);
    virtual bool EvalAtTime(float time, float* values);
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool EvalVel2D(float time, float* velocity);
    virtual bool EvalState(float time, State* state);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool FindTime(const StateTest& test, float time, float& match);
    virtual int GetDimension() const;
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual PhaseChannel* GetPhaseChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual const AttributeBlock* GetAttributeBlock();

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim** mChildren;
    bool mUseFPS;
    unsigned char mFramesPerSecond;
};

} // namespace EAGLAnim

#endif
