// Four animation timing records identified by their retail tuning names.
// The original inner source path is unknown.
#include "common/animation/timewarp.h"

#include "common/animation/chooser.h"

// These defaults are the ids of the ordinary Start and End animation events.
extern unsigned int gStartWarpEventId;
extern unsigned int gEndWarpEventId;

// Supplies the stock bounds on swing playback scaling.
cSwingTimeWarp::cSwingTimeWarp() : cAnimationWarp(0xDEA30859)
{
    mMinWarpPercent = 0.75f;
    mMaxWarpPercent = 1.333f;
}

// Exposes the minimum and maximum swing warp settings.
void cSwingTimeWarp::Register()
{
    AddFloat("MinWarpPercent", &mMinWarpPercent, "0.01,1.0,2", 0);
    AddFloat("MaxWarpPercent", &mMaxWarpPercent, "1.0,99,2", 0);
}

// Releases the tuning record along with the warp.
cSwingTimeWarp::~cSwingTimeWarp()
{
}

// Creates a swing warp on the game's main heap.
cTunables* cSwingTimeWarp::Create()
{
    return new (gMainHeap) cSwingTimeWarp;
}

// Uses the standard animation endpoints until the tuning data overrides them.
cTimeWarp::cTimeWarp() : cAnimationWarp(0x1C105B31)
{
    mStart = gStartWarpEventId;
    mEnd = gEndWarpEventId;
}

// Lets tuning data choose which animation events bound the time warp.
void cTimeWarp::Register()
{
    AddHashEnum("start", &mStart, "Start,cReleaseBall,cCatchBall,cBlend1,cBlend2,cBlend3");
    AddHashEnum("end", &mEnd, "End,cReleaseBall,cCatchBall,cBlend1,cBlend2,cBlend3");
}

// Releases the tuning record along with the warp.
cTimeWarp::~cTimeWarp()
{
}

// Creates an event-bounded time warp on the game's main heap.
cTunables* cTimeWarp::Create()
{
    return new (gMainHeap) cTimeWarp;
}

// Enables the warp with the run-speed timing mode by default.
cGenericTimeWarp::cGenericTimeWarp() : cAnimationWarp(0xBFEB4CCE)
{
    mEnabled = true;
    mMode = 0;
}

// Exposes the switch and the two playback timing modes.
void cGenericTimeWarp::Register()
{
    AddBool("enabled", &mEnabled, 0, 0);
    AddEnum("Mode", &mMode, "ScaleRunSpeed,TimePitchRelease");
}

// Releases the tuning record along with the warp.
cGenericTimeWarp::~cGenericTimeWarp()
{
}

// Creates a generic time warp on the game's main heap.
cTunables* cGenericTimeWarp::Create()
{
    return new (gMainHeap) cGenericTimeWarp;
}

// Enables the warp while leaving its three cycle adjustments off.
cCycleTimeSpaceWarp::cCycleTimeSpaceWarp()
    : cAnimationWarp(0x05B43FAD), mEnabled(true), mTimeSpace(false),
      mTime(false), mDirection(false)
{
}

// Exposes the cycle warp's switch and three adjustment options.
void cCycleTimeSpaceWarp::Register()
{
    AddBool("enabled", &mEnabled, 0, 0);
    AddBool("timespace", &mTimeSpace, 0, 0);
    AddBool("time", &mTime, 0, 0);
    AddBool("direction", &mDirection, 0, 0);
}

// Releases the tuning record along with the warp.
cCycleTimeSpaceWarp::~cCycleTimeSpaceWarp()
{
}

// Captures the player's position and heading before applying cycle adjustments.
void cCycleTimeSpaceWarp::Begin(cWarpPlaybackState*, cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    mStartPosition = player->mPosition;
    mStartHeading = ((cPlayerNode618*)player->mNodes618[0])->GetHeading();
}

// Creates a cycle time and space warp on the game's main heap.
cTunables* cCycleTimeSpaceWarp::Create()
{
    return new (gMainHeap) cCycleTimeSpaceWarp;
}
