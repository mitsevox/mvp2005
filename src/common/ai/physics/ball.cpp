// ball.cpp: the baseball: its flight, bounces and spin (EA's C:/mvp2004/source/common/ai/physics/ball.cpp).
// Tuning records, the flight model, and the ball actor's controls and queries.
// The actor constructor at 0x80187190 builds the flight object through 0x80195404. The actor
// update call at 0x801873BC and event search call at 0x8018CDA4 link these groups across the
// path references at 0x8018B9D8 and 0x8018E0CC. Placement here is provisional, with both inner edges open.
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include <math.h>

extern "C" unsigned int lbl_8068BEAC;
extern "C" cBallTunables* lbl_8068BF0C;
extern "C" int lbl_8061C954;

// Reloads ball tuning and prepares the flight model for the scene.
void cBallActor::LoadSceneTuning()
{
    lbl_8068BF0C = cBallTunables::Find(lbl_8068BEAC);
    mFlight->InitSceneFlight();
    mUnk4B0 = 0.0f;
}

// Advances motion one frame through the animation client's update slot.
void cBallActor::ClientSlot5()
{
    Unk8018D894(1.0f / 60.0f, 0);
}

// Keeps the three components supplied by the batter's swing code with state flag 23.
void cBallActor::SetUnk4B8(int enabled, float x, float y, float z)
{
    mFlagBits.mFlag4A4_800000 = enabled;
    mUnk4B8.x = x;
    mUnk4B8.y = y;
    mUnk4B8.z = z;
}

// Stores the float supplied by the pitcher AI.
void cBallActor::SetUnk4B0(float value)
{
    mUnk4B0 = value;
}

// Returns the integer setting at +0x4B4.
int cBallActor::GetUnk4B4()
{
    return mUnk4B4;
}

// Stores the integer setting at +0x4B4.
void cBallActor::SetUnk4B4(int value)
{
    mUnk4B4 = value;
}

// Checks the four rating codes singled out by the ball's pitcher adjustment.
bool cBallActor::HasPitcherRatingKind()
{
    int code = mScene->GetPlayer(0)->cPlayerRatings::Get(0);
    return code == 2140 || code == 2122 || code == 2125 || code == 2133;
}

// Returns the stored vector at +0xC04.
COORD3 cBallActor::GetUnkC04()
{
    return mUnkC04;
}

// Whether scene time has yet to reach the saved threshold.
bool cBallActor::Unk80188EF4()
{
    return mUnk4E8 > mScene->mFrameCount * (1.0f / 60.0f);
}

// Sets the scene-time threshold relative to the current frame.
void cBallActor::SetUnk4E8(float seconds)
{
    mUnk4E8 = mScene->mFrameCount * (1.0f / 60.0f) + seconds;
}

// Clears the holder when the animated model is set to have no pose.
void cBallActor::SetModelNoPose(int noPose)
{
    mModelNoPose = noPose;
    if (noPose != 0)
        AttachToPlayer(0);
}

// Uses the held position or samples the predicted path after the given offset.
COORD3 cBallActor::Unk8018959C(float time)
{
    if (mAttachedPlayer != 0)
        return mPosition;
    time += mFlightTime;
    return mFlight->SamplePosition(time);
}

// While held, the ball has no free-flight velocity.
COORD3 cBallActor::Unk80189618(float time)
{
    if (mAttachedPlayer != 0)
        return gZeroCoord3;
    time += mFlightTime;
    return mFlight->SampleVelocity(time);
}

// The held ball uses its saved pose state instead of looking forward along the flight model.
int cBallActor::GetPoseStateAtOffset(float time)
{
    if (mAttachedPlayer)
        return mPoseState;
    time += mFlightTime;
    return mFlight->GetPoseState(time);
}

// Returns the final stored entry's scalar with the actor's offset, or -1 without a track.
float cBallActor::GetUnkTrackTotal()
{
    if (mBallTrack == 0)
        return -1.0f;
    return mBallTrack[119].mUnk00 + mUnk418;
}

// Detaches the ball and clears the state used by its current prediction.
void cBallActor::ResetPrediction()
{
    mFlightTime = 0.0f;
    AttachToPlayer(0);
    mFlags &= 0xC9FFFFFFu;
    mUnk3F8 = 0.0f;
    mUnk4E0 = 0;
    mUnk4D4 = 0;
    mUnk384 = 0.0f;
    mUnk374 = 0;
    mUnk378 = 0;
    mUnk37C = 0.0f;
    mUnk380 = 0;
    mUnk4DC = 0;
}

// Time left in the flight model, held at zero once it has elapsed.
float cBallActor::Unk8018A214()
{
    float remaining = mFlight->mUnk48 - mFlightTime;
    if (remaining < 0.0f)
        remaining = 0.0f;
    return remaining;
}

// Adjusts a prediction interval relative to the ball's current time.
void cBallActor::Unk8018A8C4(const COORD3& point, int mode, float start, float end, float limit)
{
    if (limit > 0.0f)
        limit += mFlightTime;
    mFlight->Unk801965CC(point, mode, mFlightTime + start, mFlightTime + end, limit);
}

// Identifies the pitch group the pitch-target code handles together.
bool Unk8018AA44(int pitch)
{
    return pitch == 1 || pitch == 2 || pitch == 4 || pitch == 3 || pitch == 5 ||
           pitch == 10 || pitch == 12 || pitch == 13 || pitch == 14;
}

// Whether the pitch is outside that group.
bool Unk8018AA98(int pitch)
{
    return !Unk8018AA44(pitch);
}

// Returns the saved state flag in bit 21.
bool cBallActor::Unk8018AD20()
{
    return (mFlags >> 21) & 1;
}

// State 1 and exits from state 1 to state 4 are subject to an extra test in scene mode 0.
bool cBallActor::Unk8018AD2C()
{
    if (!(mUnk38C == 1 || (mUnk38C == 4 && mUnk390 == 1)))
        return true;
    if (mScene->mMode != 0)
        return true;
    return mUnk4C4 == 1;
}

// Tests the distance on the ground from a fielding lineup player to the given point.
int cBallActor::IsLineupPlayerInRange(int index, const COORD3* position, float radius)
{
    cPlayer* player = mScene->GetLineupPlayer(4, index);
    if (player) {
        float distanceSquared = (position->x - player->mPosition.x) * (position->x - player->mPosition.x)
                              + (position->z - player->mPosition.z) * (position->z - player->mPosition.z);
        if (distanceSquared <= (12.0f * radius) * (12.0f * radius))
            return 1;
    }
    return 0;
}

// Returns the saved state flag in bit 22.
bool cBallActor::Unk8018B648()
{
    return (mFlags >> 22) & 1;
}

// Supplies the stored launch angles in radians and launch speed.
void cBallActor::GetLaunchParameters(float& azimuth, float& elevation, float& speed)
{
    azimuth = mLaunchAzimuth;
    elevation = mLaunchElevation;
    speed = mLaunchSpeed;
}

// Finds the first kind-3 event on the current predicted path.
float cBallActor::GetFirstEvent3Time()
{
    return mFlight->FindNextEventTime(0.0f, 3);
}

// Finds the first kind-6 event on the current predicted path.
float cBallActor::GetFirstEvent6Time()
{
    return mFlight->FindNextEventTime(0.0f, 6);
}

// Finds the first kind-11 event on the current predicted path.
float cBallActor::GetFirstEvent11Time()
{
    return mFlight->FindNextEventTime(0.0f, 11);
}

// Finds the first kind-10 event on the current predicted path.
float cBallActor::GetFirstEvent10Time()
{
    return mFlight->FindNextEventTime(0.0f, 10);
}

// Queries kind 3 from the beginning of the prediction.
float cBallActor::Unk8018CB68()
{
    return mFlight->FindNextEventTime(0.0f, 3);
}

// Returns the first scalar in the flight model's auxiliary record.
float cBallActor::Unk8018CBA4()
{
    return mFlight->mUnkAB4.mRecord.mData.mUnk00;
}

// Time from the ball to the first kind-6 event, preserving a nonpositive result.
float cBallActor::GetRemainingEvent6Time()
{
    float eventTime = mFlight->FindNextEventTime(0.0f, 6);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// Time from the ball to the first kind-7 event, preserving a nonpositive result.
float cBallActor::GetRemainingEvent7Time()
{
    float eventTime = mFlight->FindNextEventTime(0.0f, 7);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// Time from the ball to the first kind-8 event, preserving a nonpositive result.
float cBallActor::GetRemainingEvent8Time()
{
    float eventTime = mFlight->FindNextEventTime(0.0f, 8);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// Time from the ball to the first kind-9 event, preserving a nonpositive result.
float cBallActor::GetRemainingEvent9Time()
{
    float eventTime = mFlight->FindNextEventTime(0.0f, 9);
    if (eventTime > 0.0f)
        eventTime -= mFlightTime;
    return eventTime;
}

// Finds the first recorded event at or after a time on the predicted path.
const cBallFlightEntry* cBallActor::FindNextEvent(float time)
{
    return mFlight->FindNextEvent(time);
}

// Finds the next time of the requested kind on the predicted path.
float cBallActor::FindNextEventTime(float time, int kind)
{
    return mFlight->FindNextEventTime(time, kind);
}

// Finds the last event before a time on the predicted path.
const cBallFlightEntry* cBallActor::FindPreviousEvent(float time)
{
    return mFlight->FindPreviousEvent(time);
}

// Selects one of nine zones, mirroring the horizontal coordinate when requested.
int cBallActor::GetZoneIndex(int flip, const COORD2* point)
{
    int zone[] = {1, 0, 2, 4, 3, 5, 7, 6, 8};
    COORD2 location = mZonePoint;
    if (point)
        location = *point;
    float x = location.x;
    int column = 1;
    int row = 1;
    if (flip)
        x = -x;
    float y = location.y;
    const float high = 0.5f;
    if (!(x >= -0.5f))
        column = 0;
    else if (!(x <= high))
        column = 2;
    if (!(y >= -0.5f))
        row = 0;
    else if (!(y <= high))
        row = 2;
    return zone[row * 3 + column];
}

// Whether the stored two-dimensional location falls in one of four selected zones.
bool cBallActor::HasUnkZoneKind()
{
    int zone = GetZoneIndex(0, 0);
    bool selected = false;
    if (zone == 1 || zone == 2 || zone == 7 || zone == 8)
        selected = true;
    return selected;
}

// The per-step call before attachment handling has no work in this build.
void cBallActor::Unk8018D254()
{
}

// Selects the earliest positive time among the five event kinds of interest.
float cBallActor::GetFirstSelectedEventTime(int* kind)
{
    float earliest = -1.0f;
    if (kind)
        *kind = 0;
    int kinds[] = {11, 10, 3, 4, 12};
    for (int i = 0; i < 5; ++i) {
        float time = FindNextEventTime(0.0f, kinds[i]);
        if (!(time <= 0.0f) && (earliest < 0.0f || !(time >= earliest))) {
            if (kind)
                *kind = kinds[i];
            earliest = time;
        }
    }
    return earliest;
}

// Updates placement and leaves the world matrix to be rebuilt on the next use.
void cBallActor::SetPosition(const COORD3& position)
{
    cSceneObject::SetPosition(position);
}

// Updates placement from three axes and invalidates the cached world matrix.
void cBallActor::SetPosition(float x, float y, float z)
{
    cSceneObject::SetPosition(x, y, z);
}

// Dispatches play events for the scene's active ball while its event flag is set.
void cBallActor::UpdatePrimaryBallEvents()
{
    cBallActor* ball = mScene->mBall;
    if (ball == this && (ball->mFlags & (1u << 24))) {
        ball->Unk8018ED00();
        ball->Unk8018EB14();
        ball->CheckFlightDeflection();
        if (ball->mScene->mMode)
            ball->Unk8018E8C4();
    }
}

// Runs the ball update for scene mode 7 only.
void cBallActor::Unk8018E8C4()
{
    if (mScene->mMode == 7)
        Unk8018E4CC();
}

// Checks the last frame for a deflection and splits the path at a recorded flight event.
void cBallActor::CheckFlightDeflection()
{
    if (mUnk38C == 1 && mScene->mMode == 0) {
        COORD3 position = mPosition;
        COORD3 previous = Unk8018959C(-1.0f / 60.0f);
        float previousTime = mFlightTime - 1.0f / 60.0f;
        const cBallFlightEntry* event = mFlight->mUnk58.FindNextEvent(previousTime);
        if (event && !(event->mTime >= mFlightTime)) {
            if (!TryDeflection(previous, event->mPosition))
                TryDeflection(event->mPosition, position);
        } else {
            TryDeflection(previous, position);
        }
    }
}

// Maps a collision surface kind to the ball's saved surface group.
int cBallActor::GetSurfaceGroup(int kind)
{
    int group = 2;
    switch (kind) {
    case 5:
    case 6:
    case 7:
    case 8:
        group = 0;
        break;
    case 9:
    case 10:
        group = 1;
        break;
    case 3:
    case 4:
    case 12:
        group = 2;
        break;
    case 1:
    case 2:
    case 13:
    case 14:
        group = 3;
        break;
    case 0:
    case 11:
        group = 4;
        break;
    default:
        break;
    }
    return group;
}

// Consults the scene before updating a secondary ball in normal play.
bool cBallActor::ShouldUpdateBall()
{
    cScene* scene = mScene;
    if (scene->mMode == 0 && scene->mBall != this && !scene->Unk801A2400())
        return false;
    return true;
}

// Saves the holder, pending player and threshold state after the base animation pose.
int cBallActor::SavePose(unsigned int** stream)
{
    if (mModelNoPose != 0)
        return 0;

    cAnimActor::SavePose(stream);
    unsigned int* out = *stream;
    bool withinThreshold = Unk80188EF4();
    // port: These player references occupy 32-bit words in the retail pose stream.
    out[0] = (unsigned int)mAttachedPlayer;
    out[1] = (unsigned int)mUnk4D4;
    out[2] = withinThreshold;
    *stream = out + 3;
    return 1;
}

// Clears the animation track and disables its pose before clearing the ball's track state.
void cBallActor::ClearTrack(int track)
{
    ResetTrack(track);
    SetNoPose(1);
    mUnk370 = 0;
}

// Stores the integer supplied by the pitcher AI.
void cBallActor::SetUnk394(int value)
{
    mUnk394 = value;
}

// Returns the stored scalar read by batter and animation code.
float cBallActor::GetUnk41C()
{
    return mUnk41C;
}

// Queries the predicted path for a plane crossing and writes the point and time.
int cBallActor::FindPlaneCrossing(const GeomPlane& plane, COORD3& position, float& time)
{
    return mFlight->FindPlaneCrossing(plane, position, time);
}

// Clears the secondary state word on the ball reset path.
void cBallActor::ClearUnkBF8()
{
    mUnkBF8 = 0;
}

// Writing a sample discards any later samples for the same playback track.
void cBallActor::RecordPlaybackSample(const COORD3* position, float time, const COORD3* detail,
                                     int mode, int flag)
{
    int index = mUnkBF8;
    for (int i = 0; i < mUnkBF8; ++i) {
        float sampleTime = mPlaybackSamples[i].mTime;
        if (!(time >= sampleTime)) {
            index = i;
            break;
        }
    }
    if (index < 50) {
        mPlaybackSamples[index].mTime = time;
        mPlaybackSamples[index].mPosition = *position;
        mPlaybackSamples[index].mUnk10 = *detail;
        mPlaybackSamples[index].mFlag = flag;
        mPlaybackSamples[index].mMode = mode;
        mUnkBF8 = index + 1;
    }
}

// Brackets playback time with samples whose mode is set and finds their blend weights.
int cBallActor::FindPlaybackSamples(float time, int* fromMarked, int* from, int* to,
                                   float* markedBlend, float* blend)
{
    if (lbl_8061C954) {
        *fromMarked = -1;
        *from = -1;
        for (int i = 0; i < mUnkBF8; ++i) {
            float sampleTime = mPlaybackSamples[i].mTime;
            if (!(sampleTime >= time)) {
                *from = i;
                if (mPlaybackSamples[i].mMode != 0)
                    *fromMarked = i;
                if (sampleTime < time)
                    continue;
            }
            if (*fromMarked < 0 || i <= 0 || mPlaybackSamples[i].mMode == 0)
                continue;

            *to = i;
            float markedTime = mPlaybackSamples[*fromMarked].mTime;
            *markedBlend = (time - markedTime) / (sampleTime - markedTime);
            *markedBlend = *markedBlend > 1.0f ? 1.0f
                         : *markedBlend >= 0.0f ? *markedBlend : 0.0f;

            if (*from == *to - 1) {
                float previousTime = mPlaybackSamples[*from].mTime;
                *blend = (time - previousTime) / (sampleTime - previousTime);
                *blend = *blend > 1.0f ? 1.0f : *blend >= 0.0f ? *blend : 0.0f;
            } else {
                *blend = 0.0f;
            }
            return 1;
        }
    }
    *fromMarked = 0;
    *from = 0;
    *to = 0;
    *markedBlend = 0.0f;
    *blend = 0.0f;
    return 0;
}

// Updates the current prediction and advances its time by one frame.
int cBallState::AdvancePredictionStep()
{
    int result = Unk80193AB0();
    Unk8019427C();
    mUnk58 += 1.0f / 60.0f;
    return result;
}

// Checks the current state and the auxiliary record before selecting a flight time limit.
bool cBallFlight::Unk80195E60(const cBallFlightUnkAB4& record)
{
    if (mUnk4C == 0)
        return false;

    const cBallState& state = mUnk58;
    if (state.mUnk24 == 3 && state.mPose.mUnk1C == 3)
        return false;
    if (state.mUnk68 != 0 || state.mUnk6C != 0)
        return true;
    if (state.mUnk24 == 3 && record.mRecord.mData.mUnk24 == 0)
        return true;
    return state.mUnk24 == 2;
}

// Returns the shorter time limit for the active state, or the flight model's default.
float cBallFlight::GetUnk80195EE0()
{
    if (Unk80195E60(mUnkAB4)) {
        const cBallState& state = mUnk58;
        if (state.mUnk68 != 0 || state.mUnk24 == 2)
            return 0.1f;
        return 0.25f;
    }
    return mUnk34;
}

// Refreshes the prediction within its time limit when the current state allows it.
void cBallFlight::Unk80195F50(float time)
{
    float limit = GetUnk80195EE0();
    if (IsWithinLimit(time) == 1) {
        float lookahead = time + mUnk30 - mUnk48;
        if (lookahead > limit)
            lookahead = limit;
        Unk8019601C(lookahead);
    }
}

cBall::cBall() : cTunables(0x0F245603) {}

void cBall::Register()
{
    SetTag("bll");
    AddFloat("Fatigue", &Fatigue, "0.0,5.0,.01", "1.0");
    AddFloat("MinSpinRPM", &MinSpinRPM, "0,3000,0", "400");
    AddFloat("MaxSpinRPM", &MaxSpinRPM, "0,3000,0", "600");
}

cBall* cBall::Find(const char* name)
{
    return (cBall*)cTunablesList::Get()->Find(0x0F245603, name);
}

cTunables* cBall::Create()
{
    return new (gMainHeap) cBall;
}

cBallTunables::cBallTunables() : cTunables(0xDA319B21) {}

void cBallTunables::Register()
{
    SetTag("blt");
    AddFloat("MaxRPM", &MaxRPM, "0,3000,0", 0);
    AddFloat("MaxDistance", &MaxDistance, "0, 60, 0", 0);
    AddInt("MaxIterations", &MaxIterations, 0, 0);
    AddFloat("MinError", &MinError, "0, 100, 0", 0);
    AddFloat("mHighRangeThrowSpeed", &mHighRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("mLowRangeThrowSpeed", &mLowRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("MinThrowSpeed", &MinThrowSpeed, "0, 120, 0", 0);
    BeginGroup("Orientation");
    AddBool("Override", &Override, 0, 0);
    AddFloat("R", &R, "0,5,.05", 0);
    AddFloat("X", &X, "-1,1,.01", 0);
    AddFloat("Y", &Y, "-1,1,.01", 0);
    AddFloat("Z", &Z, "-1,1,.01", 0);
    EndGroup("Orientation");
}

cBallTunables* cBallTunables::Find(unsigned int nameHash)
{
    return (cBallTunables*)cTunablesList::Get()->Find(0xDA319B21, nameHash, 0);
}

cTunables* cBallTunables::Create()
{
    return new (gMainHeap) cBallTunables;
}

// The starting values depend on the kind carried by the flight state.
cBallFlightUnkRecord::cBallFlightUnkRecord(int kind) : mKind(kind)
{
    switch (kind) {
    case 1:
    case 2:
        mData.mUnk00 = -1.0f;
        break;
    case 3:
        mData.mUnk00 = -1.0f;
        mData.mUnk04 = gZeroCoord3;
        mData.mUnk10 = -1.0f;
        mData.mUnk14 = gZeroCoord3;
        mData.mUnk24 = 0;
        mData.mUnk20 = -1.0f;
        break;
    }
}

cBallState::cBallState() : mEntries(0)
{
}

cBallState::cBallState(cBallFlight* flight)
{
    Reset(flight);
}

void cBallState::Reset(cBallFlight* flight)
{
    mUnk24 = 0;
    mPose.mUnk1C = 3;
    mUnk28 = gZeroCoord3;
    mUnk34 = gZeroCoord3;
    mUnk40 = gZeroCoord3;
    mUnk4C = gZeroCoord3;
    mUnk58 = 0.0f;
    mUnk5C = 1.0f;
    mUnk64 = 0;
    mUnk68 = 0;
    mUnk6C = 0;
    mUnk60 = 0.0f;
    mEventCount = 0;
    mFlight = flight;
    mEntries = flight->mEntries;
    mUnk70 = 0;
}

// Finds the first entry at or after the requested time.
const cBallFlightEntry* cBallState::FindNextEvent(float time)
{
    if (mEntries == 0)
        return 0;
    for (int i = 0; i < mEventCount; ++i) {
        const cBallFlightEntry& entry = mEntries[i];
        if (time <= entry.mTime)
            return &entry;
    }
    return 0;
}

// The next timestamp matching the requested category, or -1 when none qualifies.
float cBallState::FindNextEventTime(float time, int kind)
{
    if (mEntries == 0)
        return -1.0f;
    for (int i = 0; i < mEventCount; ++i) {
        const cBallFlightEntry& entry = mEntries[i];
        if (!(time > entry.mTime) && kind == entry.mKind)
            return entry.mTime;
    }
    return -1.0f;
}

// Finds the latest chronological entry strictly before the requested time.
const cBallFlightEntry* cBallState::FindPreviousEvent(float time)
{
    if (mEntries == 0)
        return 0;
    for (int i = mEventCount - 1; i >= 0; --i) {
        const cBallFlightEntry& entry = mEntries[i];
        if (time > entry.mTime)
            return &entry;
    }
    return 0;
}

// The previous timestamp matching the requested category, or -1 when none qualifies.
float cBallState::FindPreviousEventTime(float time, int kind)
{
    if (mEntries == 0)
        return -1.0f;
    for (int i = mEventCount - 1; i >= 0; --i) {
        const cBallFlightEntry& entry = mEntries[i];
        if (!(time <= entry.mTime) && kind == entry.mKind)
            return entry.mTime;
    }
    return -1.0f;
}

// Keeps the flight events in time order while room is available in the prediction table.
void cBallState::InsertEvent(const cBallFlightEntry& event)
{
    if (mEntries == 0)
        return;
    float time = event.mTime;
    if (mEventCount >= 100)
        return;

    int index = -1;
    if (mEventCount == 0 || !(time < mEntries[mEventCount - 1].mTime)) {
        index = mEventCount;
    } else {
        for (int i = 0; i < mEventCount; ++i) {
            if (!(time >= mEntries[i].mTime)) {
                index = i;
                break;
            }
        }
    }
    if (index != -1) {
        for (int i = mEventCount; i > index; --i)
            mEntries[i] = mEntries[i - 1];
        mEntries[index] = event;
        ++mEventCount;
    }
}

// Records the position and pose state at a flight event.
void cBallState::RecordPoseEvent(const cBallPose& pose, int kind, float time)
{
    cBallFlightEntry event(pose, kind, time);
    InsertEvent(event);
}

cBallFlight::cBallFlight(cAnimActor* actor, int mode)
    : mActor(actor),
      mUnk28(mode ? 2.0f : 0.5f),
      mUnk2C(mode ? 12.25f : 2.5f),
      mUnk30(mode ? 13.0f : 3.5f),
      mUnk34(mode ? 2.0f : 0.5f),
      mUnk38(mode ? 6.0f : 2.75f),
      mUnk3C(mode ? 4.0f : 2.75f),
      mUnk58(this),
      mUnkA34(this),
      mUnkAB0(0),
      mUnkAF0(1)
{
    Reset();
}

cBallFlight::~cBallFlight()
{
    delete[] mUnkAB0;
    mUnkAB0 = 0;
}

void cBallFlight::Reset()
{
    cBallState& start = mUnkA34;
    mUnk48 = 0.0f;
    mUnk44 = 0.0f;
    mUnk50 = 0;
    mUnk54 = 0;
    mUnk58 = start;
    mUnk4C = 0;
    mUnkAB4 = cBallFlightUnkAB4(start.mUnk24);
}

void cBallFlight::SetStart(const COORD3& position, const COORD3& unk34, const COORD3& unk40,
                           const COORD3& unk4C, const cQuat& orientation, int unk24, float unk5C)
{
    mUnkA34.Reset(this);
    mUnkA34.mPose.SetPosition(position);
    mUnkA34.mPose.mOrientation = orientation;
    mUnkA34.mUnk40 = unk40;
    mUnkA34.OnSetUnk40();
    mUnkA34.mUnk4C = unk4C;
    mUnkA34.OnSetUnk4C();
    mUnkA34.mUnk24 = unk24;
    mUnkA34.mUnk28 = position;
    mUnkA34.mUnk34 = unk34;
    mUnkA34.mUnk5C = unk5C;
}

void cBallFlight::SelectUnkAF8(int index)
{
    for (int i = 0; i < 3; i++)
        mUnkAF8[i] = 0;
    index = index > 2 ? 2 : index < 0 ? 0 : index;
    mUnkAF8[index] = 1;
}

int cBallFlight::IsWithinLimit(float t)
{
    float d = mUnk48 - t;
    if (d <= mUnk2C && !mUnk58.mUnk70)
        return 1;
    return 0;
}

// Gives the ring-buffer sample and optional fractional frame for a prediction time.
int cBallFlight::FindSampleIndex(float time, float* blend)
{
    time -= mUnk44;
    if (!(time >= 0.0f)) {
        if (blend)
            *blend = 0.0f;
        return mUnk50;
    }
    if (!(time <= mUnk48 - mUnk44)) {
        if (blend)
            *blend = 0.0f;
        int index = mUnk54 - 1;
        if (index < 0)
            index = mSampleCapacity - 1;
        return index;
    }
    float wholeFrames = floor(time * 60.0f);
    if (blend)
        *blend = time * 60.0f - wholeFrames;
    return ((int)wholeFrames + mUnk50) % mSampleCapacity;
}

// Gets two poses around the time. At the last sample both outputs use that pose.
float cBallFlight::GetSamplePair(cBallPose& from, cBallPose& to, float time)
{
    float blend;
    int index = FindSampleIndex(time, &blend);
    int next = (index + 1) % mSampleCapacity;
    if (next == mUnk54)
        next = index;
    from = mUnkAB0[index];
    to = mUnkAB0[next];
    return blend;
}

// Chooses the state from the nearer predicted pose, with ties going to the later pose.
int cBallFlight::GetPoseState(float time)
{
    cBallPose from;
    cBallPose to;
    float blend = GetSamplePair(from, to, time);
    const float halfway = 0.5f;
    if (blend >= halfway)
        return to.mUnk1C;
    return from.mUnk1C;
}

// Interpolates the predicted position between the adjacent sampled poses.
COORD3 cBallFlight::SamplePosition(float time)
{
    cBallPose from;
    cBallPose to;
    float blend = GetSamplePair(from, to, time);
    COORD3 displacement;
    displacement.x = to.mPosition.x - from.mPosition.x;
    displacement.y = to.mPosition.y - from.mPosition.y;
    displacement.z = to.mPosition.z - from.mPosition.z;
    COORD3 step;
    step.x = displacement.x * blend;
    step.y = displacement.y * blend;
    step.z = displacement.z * blend;
    COORD3 result;
    result.x = from.mPosition.x + step.x;
    result.y = from.mPosition.y + step.y;
    result.z = from.mPosition.z + step.z;
    return result;
}

int cBallState::IsRunning()
{
    if (mUnk70)
        return 0;
    if (mPose.mUnk1C == 6 || mPose.mUnk1C == 2)
        mUnk70 = 1;
    return 1;
}

float LevelDistance(int level, float t)
{
    int i = level > 3 ? 3 : level < 0 ? 0 : level;
    const float maxT = 10.0f;
    float distance[4] = { 400.0f, 800.0f, 1200.0f, 1600.0f };
    float scale = t / maxT;
    scale = scale > 1.0f ? 1.0f : scale < 0.0f ? 0.0f : scale;
    return scale * distance[i];
}
