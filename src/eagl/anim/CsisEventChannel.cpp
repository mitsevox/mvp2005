#include "eagl/anim/CsisEventChannel.h"
#include "eagl/anim/RawEventChannel.h"

namespace EAGLAnim {

// Unpacks a sound event's parameters and hands the event to its handler.
void CsisEventChannel::HandleEvents(float time, EventHandler** handlers, void* data,
                                    CsisEvent& event) {
    const CsisSounds* sounds = mSounds;
    RawEvent rawEvent;
    rawEvent.mId = sounds->mSounds[event.mSound].mEventId;
    rawEvent.mTime = event.mTime;
    rawEvent.mUnk08 = 0.0f;
    rawEvent.mUnk0C = 0.0f;
    CsisEventData eventData;
    int values[256];
    int numValues = sounds->mSounds[event.mSound].mNumValues;
    eventData.mUnk04 = sounds->mSounds[event.mSound].mUnk06;
    eventData.mData = data;
    eventData.mNumValues = numValues;
    eventData.mValues = values;
    const unsigned char* bits = mBits + mOffsets[event.mOffset];
    unsigned int shift = 0;
    for (int i = 0; i < numValues; i++) {
        int bitsLeft = sounds->GetBitCount(event.mSound, i);
        int valueShift = 0;
        int value = 0;
        do {
            int count = bitsLeft;
            if (count > (int)(8 - shift)) {
                count = 8 - shift;
            }
            value |= ((*bits >> shift) & ((1 << count) - 1)) << valueShift;
            bitsLeft -= count;
            shift += count;
            valueShift += count;
            if (shift > 7) {
                shift = 0;
                bits++;
            }
        } while (bitsLeft > 0);
        values[i] = sounds->GetLowest(event.mSound, i) + value;
    }
    EventHandler* handler = handlers[rawEvent.mId];
    if (handler) {
        handler->HandleEvent(time, &rawEvent, &eventData);
    }
}

// As RawEventChannel::Eval, for sound events.
void CsisEventChannel::Eval(float previousTime, float time, int& index, float& lastTime,
                            EventHandler** handlers, void* data) {
    int numEvents = mNumEvents;
    CsisEvent* events = mEvents;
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
