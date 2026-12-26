#ifndef GAMELIB_ANIMLIB_ANIMINFO_H
#define GAMELIB_ANIMLIB_ANIMINFO_H

#include "common/parsable.h"
#include "gamelib/animlib/posenode.h"
#include "gamelib/tunables.h"

class cAnimationEvent;
class cWarpObject;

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
    void DispatchEvents(cWarpObject* target, const int* indices, int count, cNodeSource* nodes,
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

extern unsigned int lbl_8069593C; // the hash of "cAnimInfo"

// The playback settings registered under the retail name "cAnimInfo". In progress.
class cAnimInfo : public cTunables {
public:
    cAnimInfo();
    virtual ~cAnimInfo();
    virtual void Register();
    // Supplies the class name used by the shared tuning system.
    virtual const char* GetName() { return GetTypeName(); }
    // The registry keys these records by the hash of their class name.
    virtual unsigned int GetTypeId() { return lbl_8069593C; }
    virtual cTunables* Create();
    virtual void ResetValues();

    // Names the playback settings class for registration and lookup.
    static const char* GetTypeName() { return "cAnimInfo"; }
    static cAnimInfo* Find(unsigned int nameHash);

    // Frames per second.
    float GetDataRate() const { return mPlayback.mDataRate; }
    const cAnimPlaybackSettings* GetPlayback() const { return &mPlayback; }
    bool IsMirrored() const { return mPlayback.mMirror; }
    cAnimationEventList& GetEvents() { return mEvents; }

private:
    cAnimPlaybackSettings mPlayback;
    cAnimationEventList mEvents;
};

#endif
