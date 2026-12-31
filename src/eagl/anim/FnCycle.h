#ifndef EAGL_ANIM_FNCYCLE_H
#define EAGL_ANIM_FNCYCLE_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Plays the stretch from mStart to mEnd of another player over and over.
class FnCycle : public FnAnim {
    // Moves a time after the stretch back into it. EA's mistake: a time before the stretch comes
    // out past its end, because the rest is negative there and is taken away from mEnd.
    float WrapTime(float time) const {
        int cycles;
        if (time < mStart) {
            time -= mStart;
            cycles = (int)(time / mLength);
            return mEnd - (time - cycles * mLength);
        } else if (time > mEnd) {
            time -= mEnd;
            cycles = (int)(time / mLength);
            return mStart + (time - cycles * mLength);
        }
        return time;
    }

public:
    FnCycle() { mKind = AnimTypeId::Cycle; }
    virtual ~FnCycle() {}
    virtual void Eval(float previousTime, float time, float* values) {
        mPlayer->Eval(WrapTime(previousTime), WrapTime(time), values);
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        return mPlayer->EvalEvent(WrapTime(previousTime), WrapTime(time), handlers, data);
    }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask) {
        return mPlayer->EvalSQT(WrapTime(time), pose, mask);
    }
    virtual bool EvalPhase(float time, PhaseValue& phase) {
        return mPlayer->EvalPhase(WrapTime(time), phase);
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    float mStart;
    float mEnd;
    float mLength;
    FnAnim* mPlayer;
};

} // namespace EAGLAnim

#endif
