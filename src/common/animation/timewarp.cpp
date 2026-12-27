// Four animation timing records identified by their retail tuning names.
// The original inner source path is unknown.
#include "common/animation/timewarp.h"

#include "common/animation/chooser.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/batter/batterai.h"
#include "common/assetmanager/assetmanager.h"
#include "gamelib/animlib/animinfo.h"

// These defaults are the ids of the ordinary Start and End animation events.
static const unsigned int gStartWarpEventId = HashString("Start", 0);
static const unsigned int gEndWarpEventId = HashString("End", 0);

const char* cSwingTimeWarp::sName = "cSwingTimeWarp";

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

// Plays the swing at the speed that gets the bat to the ball in time.
void cSwingTimeWarp::AdjustTime(cWarpPlayback* playback, cChoice* choice, cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    float rate = 1.0f;
    cAIManager* manager = player->mScene->mUnk700;
    if (manager)
        rate = manager->mUnk3A4->mSwing.mRate;
    rate = CLAMP(rate, 0.1f, 10.0f);
    int count = choice->mAssetCount;
    for (int i = 0; i < count; i++) {
        float advance = playback[i].mFraction - playback[i].mLastFraction;
        advance *= rate;
        playback[i].mFraction = playback[i].mLastFraction + advance;
    }
}

// Creates a swing warp on the game's main heap.
cTunables* cSwingTimeWarp::Create()
{
    return new (cMemHeap::sMain) cSwingTimeWarp;
}

const char* cTimeWarp::sName = "cTimeWarp";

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

// Hands the player's play rate to the animations, between the two events, for as long as the rate
// differs from 1.
void cTimeWarp::AdjustTime(cWarpPlayback* playback, cChoice* choice, cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    if (!choice->mFit.mHasRate) {
        choice->mFit.mRate = player->mChooserValues.Get(kValue09);
        if (choice->mFit.mRate > 0.0f
            && (choice->mFit.mRate <= 0.9999f || choice->mFit.mRate >= 1.0001f)) {
            choice->mFit.mHasRate = 1;
            int find = 0;
            if (mStart == gStartWarpEventId) {
                choice->mFit.mRateStart = 0.0f;
            } else {
                find = 1;
                choice->mFit.mRateStart = -1.0f;
            }
            if (mEnd == gEndWarpEventId) {
                choice->mFit.mRateEnd = 1.0f;
            } else {
                find = 1;
                choice->mFit.mRateEnd = -1.0f;
            }
            if (find) {
                cAnimationEventList& events = playback->mInfo->GetEvents();
                float duration = gAssetManager->GetAnimationDuration(playback->mAnimName);
                if (choice->mFit.mRateStart < 0.0f)
                    choice->mFit.mRateStart
                        = events.GetEventTime(events.FindEventType(mStart)) / duration;
                if (choice->mFit.mRateEnd < 0.0f)
                    choice->mFit.mRateEnd = events.GetEventTime(events.FindEventType(mEnd)) / duration;
            }
        }
    } else {
        choice->mFit.mRate = player->mChooserValues.Get(kValue09);
        if (choice->mFit.mRate <= 0.0f)
            choice->mFit.mHasRate = 0;
        if (choice->mFit.mRate > 0.9999f && choice->mFit.mRate < 1.0001f)
            choice->mFit.mHasRate = 0;
    }
}

// Creates an event-bounded time warp on the game's main heap.
cTunables* cTimeWarp::Create()
{
    return new (cMemHeap::sMain) cTimeWarp;
}

const char* cGenericTimeWarp::sName = "cGenericTimeWarp";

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

// Mode 0 plays a run at the speed the player covers the ground, as a share of 10 metres a second.
// Mode 1 plays a pitch so that the ball leaves the hand on a whole frame.
void cGenericTimeWarp::AdjustTime(cWarpPlayback* playback, cChoice* choice, cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    if (player->mAnimFixed || !mEnabled)
        return;
    switch (mMode) {
    case 0: {
        float speed = player->mChooserValues.Get(kValue01) / 393.7008f;
        float ratio = GetRunSpeedRatio(player);
        float rate = speed / ratio;
        float scale = player->mModelScaleFactor;
        scale = CLAMP(scale, 0.01f, 20.0f);
        rate /= scale;
        int count = choice->mAssetCount;
        for (int i = 0; i < count; i++) {
            float last = playback[i].mLastFraction;
            float fraction = playback[i].mFraction;
            float advance = fraction - last;
            advance *= rate;
            playback[i].mFraction = last + advance;
        }
        break;
    }
    case 1: {
        static const unsigned int sReleaseBall = HashString("cReleaseBall", 0);
        float duration = gAssetManager->GetAnimationDuration(playback->mAnimName);
        duration -= 1.0f;
        if (duration > 0.0f) {
            float dataRate = playback->mInfo->GetDataRate();
            float left = player->mNodes618[0]->GetTimeToEvent(sReleaseBall, 1);
            int count = choice->mAssetCount;
            if (left > 0.0f) {
                float margin = 0.003f;
                if (count == 1)
                    margin = 0.0001f;
                left += margin;
                float frames = left / (gFrameStep / 60.0f);
                int whole = (int)frames;
                float part = frames - whole;
                if (part > 0.5f) {
                    part -= 1.0f;
                    whole++;
                }
                float step = dataRate * (gFrameStep / 60.0f);
                if (step <= 0.0f)
                    step = 1.0f;
                float steps = whole / step;
                float rate = 1.0f;
                if (steps > 0.0f)
                    rate = part / steps + 1.0f;
                rate = CLAMP(rate, 0.2f, 5.0f);
                for (int i = 0; i < count; i++) {
                    float last = playback[i].mLastFraction;
                    float fraction = playback[i].mFraction;
                    float advance = fraction - last;
                    advance *= rate;
                    playback[i].mFraction = last + advance;
                }
            }
        }
        break;
    }
    }
}

// Creates a generic time warp on the game's main heap.
cTunables* cGenericTimeWarp::Create()
{
    return new (cMemHeap::sMain) cGenericTimeWarp;
}

const char* cCycleTimeSpaceWarp::sName = "cCycleTimeSpaceWarp";

// How far a step in another direction goes in a frame at a speed of 1, 150 inches a second, and how
// much that counts against the distance the animation covers.
float gSideStepLength = 150.0f * (1.0f / 60.0f);
float gSideStepShare = 0.0f;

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
void cCycleTimeSpaceWarp::Begin(cChoice*, cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    mStartPosition = player->mPosition;
    mStartHeading = player->mNodes618[0]->GetHeading();
}

// Plays the cycle slower by as much as the steps are longer, or at the player's play rate.
void cCycleTimeSpaceWarp::AdjustTime(cWarpPlayback* playback, cChoice* choice,
                                     cChooseContext* context)
{
    cPlayer* player = context->GetPlayer();
    if (player->mAnimFixed)
        return;
    float rate = 1.0f;
    if (mTimeSpace) {
        float stretch = player->mChooserValues.Get(kValue27);
        if (stretch > 0.0f)
            rate = 1.0f / stretch;
    } else if (mTime) {
        float asked = player->mChooserValues.Get(kValue09);
        if (asked > 0.0f)
            rate = asked;
    }
    if (rate != 1.0f) {
        int count = choice->mAssetCount;
        for (int i = 0; i < count; i++) {
            float advance = playback[i].mFraction - playback[i].mLastFraction;
            advance *= rate;
            playback[i].mFraction = playback[i].mLastFraction + advance;
        }
    }
}

// Stretches the ground the player covers in a step, or sends the step another way.
void cCycleTimeSpaceWarp::Apply(cWarpPlayback*, cChoice* choice, cChooseContext* context,
                                cWarpObject*)
{
    cPlayer* player = context->GetPlayer();
    if (player->mAnimFixed)
        return;
    if (mTimeSpace) {
        float stretch = player->mChooserValues.Get(kValue27);
        if (stretch != 1.0f) {
            COORD3 position = player->mPosition;
            float heading = player->mNodes618[0]->GetHeading();
            COORD3 way = Subtract(position, mStartPosition);
            float turn = heading - mStartHeading;
            way.x *= stretch;
            way.z *= stretch;
            turn *= stretch;
            COORD3 end = Add(mStartPosition, way);
            float endHeading = mStartHeading + turn;
            player->SetPosition(end);
            player->SetWrappedHeading(endHeading);
        }
    } else if (mDirection) {
        float direction = player->mChooserValues.Get(kValue34);
        float across = sinf(direction);
        float along = cosf(direction);
        COORD3 position = player->mPosition;
        float distance = Length(Subtract(position, mStartPosition));
        float speed = player->mChooserValues.Get(kValue10);
        if (speed > 0.0f) {
            speed = CLAMP(speed, 0.1f, 2.5f);
            distance = gSideStepShare * (gSideStepLength * speed)
                       + (1.0f - gSideStepShare) * (distance * speed);
        }
        int count = choice->mAssetCount;
        for (int i = 0; i < count; i++) {
            COORD3 step = gZeroCoord3;
            step.x = distance * across;
            step.z = distance * along;
            COORD3 end = Add(mStartPosition, step);
            player->SetPosition(end);
        }
    }
}

// Creates a cycle time and space warp on the game's main heap.
cTunables* cCycleTimeSpaceWarp::Create()
{
    return new (cMemHeap::sMain) cCycleTimeSpaceWarp;
}
