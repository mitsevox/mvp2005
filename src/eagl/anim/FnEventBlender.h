#ifndef EAGL_ANIM_FNEVENTBLENDER_H
#define EAGL_ANIM_FNEVENTBLENDER_H

#include "eagl/anim/FnAnim.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Blends the source tracks' events. In progress.
class FnEventBlender : public FnAnim {
public:
    FnEventBlender() { mKind = AnimTypeId::EventBlend; }
    virtual ~FnEventBlender();
    virtual void Eval(float previousTime, float time, float* values);
    static void operator delete(void* pointer, unsigned int size);

private:
    FnAnim* mFirst;
    FnAnim* mSecond;
    float mFirstStart;
    float mSecondStart;
    float mTransitionBegin;
    float mTransitionEnd;
    char mPad24[4]; // State outside event dispatch.
    int mMode;
};

} // namespace EAGLAnim

#endif
