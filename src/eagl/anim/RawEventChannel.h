#ifndef EAGL_ANIM_RAWEVENTCHANNEL_H
#define EAGL_ANIM_RAWEVENTCHANNEL_H

#include "eagl/anim/AnimMemoryMap.h"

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

} // namespace EAGLAnim

#endif
