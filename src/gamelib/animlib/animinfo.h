#ifndef GAMELIB_ANIMLIB_ANIMINFO_H
#define GAMELIB_ANIMLIB_ANIMINFO_H

#include "gamelib/animlib/animationeventlist.h"
#include "gamelib/animlib/nodesource.h"
#include "gamelib/tunables.h"

extern unsigned int gAnimInfoTypeId; // the hash of "cAnimInfo"

// The playback settings registered under the retail name "cAnimInfo". In progress.
class cAnimInfo : public cTunables {
public:
    cAnimInfo();
    virtual ~cAnimInfo();
    virtual void Register();
    // Supplies the class name used by the shared tuning system.
    virtual const char* GetName() { return GetTypeName(); }
    // The registry keys these records by the hash of their class name.
    virtual unsigned int GetTypeId() { return gAnimInfoTypeId; }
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
