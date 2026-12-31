#ifndef EAGL_ANIM_FNCSISEVENTCHANNEL_H
#define EAGL_ANIM_FNCSISEVENTCHANNEL_H

#include "eagl/anim/CsisEventChannel.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// Plays the sound events that the playback passes.
class FnCsisEventChannel : public FnAnimWithMap {
public:
    FnCsisEventChannel() : mIndex(0), mLastTime(0.0f) { mKind = AnimTypeId::CsisEvent; }
    virtual ~FnCsisEventChannel() {}
    virtual void SetAnimMemoryMap(AnimMemoryMap* map) {
        mMap = map;
        mIndex = 0;
        mLastTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        ((CsisEventChannel*)mMap)->Eval(previousTime, time, mIndex, mLastTime, handlers, data);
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
