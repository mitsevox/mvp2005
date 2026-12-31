// The settings an animation is played with.
#include "gamelib/animlib/animinfo.h"

// The hash of the class's name.
unsigned int gAnimInfoTypeId = HashString("cAnimInfo", 0);

// Restores the standard rate, with looping and mirroring disabled.
void cAnimPlaybackSettings::Reset()
{
    mLoop = 0;
    mDataRate = 60.0f;
    mMirror = false;
}

// Keeps the active playback settings when no override record is present.
void cAnimPlaybackSettings::CopyFrom(const cAnimPlaybackSettings* other)
{
    if (other) {
        *this = *other;
    }
}

// The first animation's settings count for the whole pose.
void cAnimPlaybackSettings::Combine(const cAnimPlaybackSettings*)
{
}

// Registers the record and starts with no event markers.
cAnimInfo::cAnimInfo()
    : cTunables(gAnimInfoTypeId)
{
}

// Exposes the playback options and the available types for event registration.
void cAnimInfo::Register()
{
    AddByte("loop", &mPlayback.mLoop, "0,10", 0);
    AddBool("mirror", &mPlayback.mMirror, "0,1", "0");
    AddFloat("data_rate", &mPlayback.mDataRate, "1,200,3", 0);
    char tags[2000];
    int remaining = sizeof(tags);
    ListSelectableTuningTypes(tags, &remaining);
    AddParsable("event", "anim_tags", &mEvents, tags);
}

// The event list releases its markers before the tuning record goes away.
cAnimInfo::~cAnimInfo()
{
}

// The tuning system uses the main heap for a new playback settings record.
cTunables* cAnimInfo::Create()
{
    return new (cMemHeap::sMain) cAnimInfo;
}

// Finds the playback settings for a named animation.
cAnimInfo* cAnimInfo::Find(unsigned int nameHash)
{
    return (cAnimInfo*)cTunablesList::Get()->Find(gAnimInfoTypeId, nameHash, 0);
}

// Resets playback values without disturbing the event list.
void cAnimInfo::ResetValues()
{
    mPlayback.Reset();
}
