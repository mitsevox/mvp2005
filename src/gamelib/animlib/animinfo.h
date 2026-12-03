#ifndef GAMELIB_ANIMLIB_ANIMINFO_H
#define GAMELIB_ANIMLIB_ANIMINFO_H

#include "common/parsable.h"
#include "gamelib/tunables.h"

// A marker's two name hashes and the playback window associated with it.
struct cAnimationEventEntry {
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

private:
    int mCount;
    cAnimationEventEntry* mEntries;
};

// The playback settings registered under the retail name "cAnimInfo". In progress.
class cAnimInfo : public cTunables {
public:
    cAnimInfo();
    virtual ~cAnimInfo();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot6();

    static const char* GetTypeName();
    static cAnimInfo* Find(unsigned int nameHash);

private:
    float mDataRate;
    char mLoop;
    char mPad09[3]; // Padding or playback fields between loop and mirror are not established.
    bool mMirror;
    cAnimationEventList mEvents;
};

#endif
