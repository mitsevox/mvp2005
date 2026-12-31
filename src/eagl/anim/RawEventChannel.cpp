#include "eagl/anim/RawEventChannel.h"

namespace EAGLAnim {

// Tells the handlers about the events between the last playback time and this one. Playback that
// jumps back starts again from the event at the new place, and playback past the end of the track
// runs through to its last event first. A handler is found by the event's number.
void RawEventChannel::Eval(float previousTime, float time, int& index, float& lastTime,
                           EventHandler** handlers, void* data) {
    int numEvents = mNumEvents;
    const RawEvent* events = mEvents;
    int i;
    if (previousTime < lastTime) {
        for (i = index; i >= 0; i--) {
            if (events[i].mTime <= previousTime) {
                break;
            }
        }
        index = i + 1;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime > previousTime) {
            break;
        }
    }
    index = i;
    if (previousTime == time) {
        if (index >= numEvents) {
            index = numEvents - 1;
        }
        for (i = index; i >= 0; i--) {
            if (events[i].mTime < time) {
                break;
            }
        }
        index = i + 1;
    } else if (time < previousTime) {
        for (i = index; i < numEvents; i++) {
            HandleEvents(time, handlers, data, events[i]);
        }
        index = 0;
    }
    for (i = index; i < numEvents; i++) {
        if (events[i].mTime <= time) {
            HandleEvents(time, handlers, data, events[i]);
        } else {
            break;
        }
    }
    index = i;
    if (index >= numEvents) {
        index = numEvents - 1;
    }
    lastTime = time;
}

} // namespace EAGLAnim
