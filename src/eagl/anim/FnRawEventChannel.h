#ifndef EAGL_ANIM_FNRAWEVENTCHANNEL_H
#define EAGL_ANIM_FNRAWEVENTCHANNEL_H

#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/anim/RawEventChannel.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Hands the events that the playback passes to their handlers.
class FnRawEventChannel : public FnAnimWithMap {
public:
    FnRawEventChannel() : mIndex(0), mLastTime(0.0f) { mKind = AnimTypeId::RawEvent; }
    virtual ~FnRawEventChannel() {}
    virtual void SetAnimMemoryMap(AnimMemoryMap* map) {
        mMap = map;
        mIndex = 0;
        mLastTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        ((RawEventChannel*)mMap)->Eval(previousTime, time, mIndex, mLastTime, handlers, data);
        return true;
    }
    // The values are the event handlers here.
    virtual void Eval(float previousTime, float time, float* values) {
        EvalEvent(previousTime, time, (EventHandler**)values, 0);
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    int mIndex; // The next event.
    float mLastTime;
};

} // namespace EAGLAnim

#endif
