#include "eagl/anim/FnEventBlender.h"

namespace EAGLAnim {

// Dispatches the interval to the active event tracks in their local time.
void FnEventBlender::Eval(float previousTime, float time, float* values) {
    if (time <= mTransitionBegin) {
        mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
    } else if (time >= mTransitionEnd) {
        mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
    } else {
        switch (mMode) {
        case 0:
            mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
            break;
        case 1:
            mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
            break;
        default:
            mFirst->Eval(previousTime - mFirstStart, time - mFirstStart, values);
            mSecond->Eval(previousTime - mSecondStart, time - mSecondStart, values);
            break;
        }
    }
}

// Destroys the blender and lets its sized delete return its storage.
FnEventBlender::~FnEventBlender() {
}

// Releases event blender memory through the current EAGL allocator.
void FnEventBlender::operator delete(void* pointer, unsigned int size) {
    EAGLInternal::EAGLFree(pointer, size);
}

} // namespace EAGLAnim
