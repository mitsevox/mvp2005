#ifndef EAGL_FNRAWEVENTCHANNEL_H
#define EAGL_FNRAWEVENTCHANNEL_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"

namespace EAGLAnim {

// Something that happens at a set time of an animation.
struct RawEvent {
    int mId; // Picks the handler.
    float mTime;
    float mUnk08; // The last two are for the handler. A sound event leaves them 0.
    float mUnk0C;
};

// Does what an event asks for. In progress: the first member isn't known.
class EventHandler {
public:
    int mUnk00;
    virtual void HandleEvent(float time, const RawEvent* event, void* data);
};

// A track of events, in the order of their times.
class RawEventChannel : public AnimMemoryMap {
public:
    void HandleEvents(float time, EventHandler** handlers, void* data, const RawEvent& event) {
        EventHandler* handler = handlers[event.mId];
        if (handler) {
            handler->HandleEvent(time, &event, data);
        }
    }
    void Eval(float previousTime, float time, int& index, float& lastTime, EventHandler** handlers,
              void* data);

    int mNumEvents;
    RawEvent mEvents[1];
};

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
