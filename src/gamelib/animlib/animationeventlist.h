// animationeventlist.h: the events that an animation was authored with. Every name here is ours
// (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_ANIMATIONEVENTLIST_H
#define GAMELIB_ANIMLIB_ANIMATIONEVENTLIST_H

#include "common/parsable.h"

class cAnimationEvent;
class cLibNode;
class cNodeSource;

// A marker's two name hashes and the playback window associated with it.
struct cAnimationEventEntry {
    cAnimationEventEntry() : mEventType(0), mName(0), mTime(0.0f), mDuration(0.0f) {}

    unsigned int mEventType;
    unsigned int mName;
    float mTime;
    float mDuration;
};

// Event markers authored with an animation. In progress: the entry layout is held separately.
class cAnimationEventList : public cParsable {
public:
    cAnimationEventList();
    virtual void Parse(const char* text, int size);
    virtual ~cAnimationEventList();
    // Looks up the event class and name recorded at an index.
    cAnimationEvent* GetEvent(int index);
    // Returns the first event of this type or -1.
    int FindEventType(unsigned int type);
    // What a list of indices holds where an animation ended or a repeating one started over.
    enum { kEnded = -1, kStartedOver = -2 };
    // Delivers the events at these indices to the listener. An event with a place first gets where
    // its limb is.
    void DispatchEvents(cLibNode* target, const int* indices, int count, cNodeSource* nodes,
                        cLibNode* listener);
    int GetCount() const { return mCount; }
    unsigned int GetEventType(int index) const { return mEntries[index].mEventType; }
    // When the event at index happens, in frames.
    float GetEventTime(int index) const { return mEntries[index].mTime; }
    // How long it lasts, in frames.
    float GetEventDuration(int index) const { return mEntries[index].mDuration; }

private:
    int mCount;
    cAnimationEventEntry* mEntries;
};

#endif
