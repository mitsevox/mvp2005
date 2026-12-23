// ball.h: the baseball: its tuning records, its flight model and the ball in play. The folder is
// ball.cpp's (EA's path string); this header's own path is not in the binary. The names of the
// tuning records and of their members are EA's: the type ids and the names each record registers.
// The other names are ours (evidence.tsv).
#ifndef BALL_H
#define BALL_H

#include "gamelib/corelib/libnode.h"
#include "gamelib/tunables.h"
#include "common/animation/sceneobject.h"
#include "common/animation/animactor.h"

// Ball flight and throw tuning, filed under "blt": the flight solver's limits, the throw speeds
// fielders use, and an optional fixed orientation for the ball.
class cBallTunables : public cTunables {
public:
    float MaxRPM;                   // 0x4
    float MaxDistance;              // 0x8
    float MinError;                 // 0xC
    int MaxIterations;              // 0x10
    float mHighRangeThrowSpeed;     // 0x14
    float mLowRangeThrowSpeed;      // 0x18
    float MinThrowSpeed;            // 0x1C
    bool Override;                  // 0x20 use the orientation below
    COORD3 mAxis;                   // 0x24 X, Y and Z in the menu: what it is turned around
    float R;                        // 0x30

    cBallTunables();
    float GetMinThrowSpeed() { return MinThrowSpeed; }
    virtual ~cBallTunables() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0xDA319B21; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cBallTunables"; }
    // The record registered under the name with this hash (HashString).
    static cBallTunables* Find(unsigned int nameHash);
};

// Spin tuning for the ball, filed under "bll": the range of spin a pitch can put on it.
class cBall : public cTunables {
public:
    float Fatigue;      // 0x4 default 1.0
    float MaxSpinRPM;   // 0x8 default 600
    float MinSpinRPM;   // 0xC default 400

    cBall();
    virtual ~cBall() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x0F245603; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cBall"; }
    // The record registered under name.
    static cBall* Find(const char* name);
};

class cBallFlight;
class cPlayer;
class cTPScene;
class cGameEvent;

// What was last done with the ball.
enum eBallAction {
    BALL_HELD = 0,
    BALL_HIT = 1,
    BALL_PITCHED = 2,
    BALL_THROWN = 3,
    BALL_LOOSE = 4      // dropped, or knocked off its path
};

// What the ball in play has touched, for the umpires and the fielders.
enum eBallContact {
    BALL_CONTACT_PLAYER = 0,
    BALL_CONTACT_BASE = 1,
    BALL_CONTACT_GLOVE = 2,     // of a fielder who then drops it
    BALL_CONTACT_TARGET = 3     // in the batting mini game
};

// How the ball is moving.
enum eBallPoseState {
    BALL_IN_HAND = 1,
    BALL_CAUGHT_UP = 2, // it flew into something that holds it, such as a net
    BALL_IN_AIR = 3,
    BALL_BOUNCING = 4,
    BALL_ROLLING = 5,
    BALL_STOPPED = 6
};

// What can happen to the ball along its path. In progress: the kinds that nothing reads by name
// are only described.
enum eBallFlightEvent {
    FLIGHT_STOPPED = 1,
    FLIGHT_STARTS_ROLLING = 2,
    FLIGHT_OVER_WALL = 3,               // it passes over the top of a wall
    FLIGHT_CAUGHT_UP = 4,
    FLIGHT_ABOVE_TEN_FEET = 5,          // before it is over a wall, on the way up
    FLIGHT_BELOW_TEN_FEET = 6,          // before it is over a wall, on the way down
    FLIGHT_FIRST_BELOW_SIX_FEET = 7,    // before it is over a wall
    FLIGHT_BELOW_TEN_FEET_AGAIN = 8,    // at any time
    FLIGHT_BELOW_FIVE_FEET = 9,         // at any time
    FLIGHT_BALLPARK = 10,               // something in the ballpark other than the ground
    FLIGHT_GROUND = 11,
    FLIGHT_FOUL_POLE = 12,
    FLIGHT_HARD_WALL = 13,
    FLIGHT_WALL = 14,
    FLIGHT_UNK_15 = 15,                 // something of wood in the batting mini game
    FLIGHT_TARGET_50 = 16,              // the batting mini game's targets, by their points
    FLIGHT_TARGET_100 = 17,
    FLIGHT_TARGET_100_B = 18,
    FLIGHT_TARGET_200 = 19,
    FLIGHT_TARGET_400 = 20,
    FLIGHT_FENCE = 21,
    FLIGHT_UNK_22 = 22,                 // something of metal in the batting mini game
    FLIGHT_SECOND_FOUL_POLE = 23,
    FLIGHT_TRAMPOLINE = 24,
    FLIGHT_PEAK = 25
};

// Where the ball is, how it is turned and how it is moving.
class cBallPose {
public:
    cBallPose() : mOrientation(gZeroQuat), mPosition(gZeroCoord3), mState(0) {}
    const COORD3& GetPosition() const { return mPosition; }
    const cQuat& GetOrientation() const { return mOrientation; }
    int GetState() const { return mState; }
    void SetPosition(const COORD3& position) { mPosition = position; }
    void SetState(int state) { mState = state; }
    // Moves the pose to position, in the air.
    void SetInAir(const COORD3& position) { mPosition = position; mState = BALL_IN_AIR; }

    cQuat mOrientation;  // 0x00
    COORD3 mPosition;    // 0x10
    int mState;          // 0x1C an eBallPoseState
};

// One event in the flight model's table of 100. The event retains its pose state and position.
class cBallFlightEntry {
public:
    // Keeps where the ball was and what it was doing when the thing happened.
    cBallFlightEntry(const cBallPose& pose, int kind, float time)
        : mKind(kind), mTime(time), mPosition(pose.mPosition), mPoseState(pose.mState) {}
    cBallFlightEntry() : mKind(0), mTime(-1.0f) {}

    int GetKind() const { return mKind; }
    int GetPoseState() const { return mPoseState; }

    int mKind;           // 0x00 an eBallFlightEvent
    float mTime;         // 0x04
    COORD3 mPosition;    // 0x08 position at the event
    int mPoseState;      // 0x14 pose state at the event
};

// What the ball can hit.
enum eBallSurface {
    SURFACE_GROUND = 0,
    SURFACE_WALL = 1,       // any wall, where the walls are tested and not the triangles
    SURFACE_BODY = 2,
    SURFACE_NET = 3,
    SURFACE_FOUL_POLE = 4,
    SURFACE_BASE = 5,       // one of the three bags
    SURFACE_LEFT_WALL = 6,
    SURFACE_CENTER_WALL = 7,
    SURFACE_RIGHT_WALL = 8,
    // Only the batting mini game's ballpark has these.
    SURFACE_WOOD = 9,
    SURFACE_TARGET_50 = 10, // the targets, by their points
    SURFACE_TARGET_100 = 11,
    SURFACE_TARGET_100_B = 12,
    SURFACE_TARGET_200 = 13,
    SURFACE_TARGET_400 = 14,
    SURFACE_FENCE = 15,
    SURFACE_METAL = 16,
    SURFACE_SECOND_FOUL_POLE = 17
};

// How a ballpark's ground takes a bounce.
struct cBallSurface {
    float mInfieldDamping;  // 0x00 part of the speed into the ground that is lost
    float mOutfieldDamping; // 0x04
    float mGrip;            // 0x08 part of the ball's slide that a bounce takes away
    float mLeastRoll;       // 0x0C the least a sliding ball keeps, in inches a second
    float mSpinKept;        // 0x10 part of the spin that a bounce leaves
};

// How a ballpark's walls take a hit.
struct cBallWall {
    float mDamping; // 0x0 part of the speed into the wall that is lost
};

// How a ballpark's air acts on the ball.
struct cBallAir {
    float mDrag;    // 0x0
    float mLift;    // 0x4 the pull of its spin across its path
    float mGyro;    // 0x8 the pull along the axis that it is turned around
};

// The ground, walls and air of one ballpark.
struct cBallConditions {
    cBallSurface mSurface;  // 0x00
    cBallWall mWall;        // 0x14
    cBallAir mAir;          // 0x18
};

class cBallPrediction;

// A moment of the ball's flight, which the flight model moves on one frame at a time.
class cBallState {
public:
    cBallState();
    cBallState(cBallFlight* flight);
    // Back to the starting values, owned by flight.
    void Reset(cBallFlight* flight);
    int GetAction() const { return mAction; }
    int IsOverWall() const { return mIsOverWall; }
    const COORD3& GetPosition() const { return mPose.GetPosition(); }
    const COORD3& GetFrom() const { return mFrom; }
    const COORD3& GetTarget() const { return mTarget; }
    const COORD3& GetVelocity() const { return mVelocity; }
    const COORD3& GetSpin() const { return mSpin; }
    int IsNearWalls() const { return mNearWalls; }
    // Called right after the velocity and the spin are set. Both are empty in this build.
    void OnSetVelocity();
    void OnSetSpin();
    void SetPosition(const COORD3& position) { mPose.mPosition = position; }
    void SetOrientation(const cQuat& orientation) { mPose.mOrientation = orientation; }
    void SetVelocity(const COORD3& velocity) { mVelocity = velocity; OnSetVelocity(); }
    void SetSpin(const COORD3& spin) { mSpin = spin; OnSetSpin(); }
    // 0 once mFinished is set; otherwise sets it when the ball has stopped, and returns 1.
    int IsRunning();
    const cBallFlightEntry* FindNextEvent(float time);
    float FindNextEventTime(int kind, float time);
    const cBallFlightEntry* FindPreviousEvent(float time);
    float FindPreviousEventTime(int kind, float time);
    // Bounces the ball off whatever it meets between two points. 1 when it met something.
    int CollideWithBallpark(const COORD3& from, const COORD3& to);
    int MoveStep();
    void AccelerateStep();
    // Fills in the prediction as the ball passes the moments it asks for. 1 once it has passed
    // them.
    int UpdatePrediction(cBallPrediction* prediction, const cBallState* previous);
    void InsertEvent(const cBallFlightEntry& event);
    void RecordPoseEvent(const cBallPose& pose, int kind, float time);
    int AdvancePredictionStep();

    cBallFlight* mFlight;       // 0x00
    cBallPose mPose;            // 0x04
    int mAction;                // 0x24 an eBallAction
    COORD3 mFrom;               // 0x28 where it set off
    COORD3 mTarget;             // 0x34 where it is meant to go
    COORD3 mVelocity;           // 0x40 inches a second
    COORD3 mSpin;               // 0x4C the axis it turns around, as long as it turns fast
    float mTime;                // 0x58 seconds since it set off
    float mTimeScale;           // 0x5C how fast its time runs
    float mRollTimer;           // 0x60 until a rolling ball counts as off the ground
    int mPastPeak;              // 0x64
    int mIsOverWall;            // 0x68 it has gone over a wall
    int mNearWalls;             // 0x6C it has come near enough to the walls to test them
    int mFinished;              // 0x70 it has stopped for good
    int mEventCount;            // 0x74 number of entries in use
    cBallFlightEntry* mEntries; // 0x78 the owner's table
};

// What a prediction works out about a throw.
struct cThrowOutcome {
    float mTargetHeightTime;    // 0x00 when it falls to its target's height
    COORD3 mTargetHeightPoint;  // 0x04
    float mStopTime;            // 0x10 when it stops
    COORD3 mStopPoint;          // 0x14
    float mArrivalTime;         // 0x20 when it reaches its target's plane
    int mHasStopped;            // 0x24
};

// What a prediction works out, which depends on what was done with the ball.
class cBallOutcome {
public:
    cBallOutcome() : mAction(BALL_HELD) {}
    cBallOutcome(int action);

    int mAction;                // 0x00 an eBallAction
    union {
        float mPeakHeight;      // 0x04 how high a hit goes
        float mPlateTime;       // 0x04 when a pitch reaches its target's plane
        cThrowOutcome mThrow;   // 0x04
    };
};

// Where and when the ball is predicted to come down or arrive.
class cBallPrediction {
public:
    cBallPrediction() : mPosition(gZeroCoord3), mTime(0.0f) {}
    cBallPrediction(int action) : mPosition(gZeroCoord3), mTime(0.0f), mOutcome(action) {}
    cBallPrediction(const cBallPrediction& other) { *this = other; }

    const COORD3& GetPosition() const { return mPosition; }
    float GetTime() const { return mTime; }
    cThrowOutcome& GetThrow() { return mOutcome.mThrow; }

    void Set(const COORD3& position, float time) { mPosition = position; mTime = time; }
    void SetTime(float time) { mTime = time; }

    COORD3 mPosition;           // 0x00
    float mTime;                // 0x0C
    cBallOutcome mOutcome;      // 0x10
};

class cBallActor;

// The ball's flight model, 0xB04 bytes, which the ball actor points to. It keeps the ball's path
// predicted for some seconds ahead. mode picks between two sets of times: how much path it keeps,
// how far ahead it looks and how long its steps are.
class cBallFlight {
public:
    cBallFlight(cBallActor* actor, int mode);
    ~cBallFlight();
    // Goes back to the start (mStart) with nothing predicted.
    void Reset();
    // Selects the state of the nearer sampled pose.
    int GetPoseState(float time);
    // Sets up flight state and sample storage for the scene.
    void InitSceneFlight();
    // Sets where and how the ball sets off.
    void SetStart(const COORD3& position, const COORD3& target, const COORD3& velocity,
                  const COORD3& spin, const cQuat& orientation, int action, float timeScale);
    // Works out where a ball would go without changing the prediction that is under way.
    cBallPrediction Predict(float timeScale, const COORD3& from, const COORD3& target,
                            const COORD3& velocity, const COORD3& spin, int action);
    // Event lookups use the current prediction's state.
    const cBallFlightEntry* FindNextEvent(float time) { return mCurrent.FindNextEvent(time); }
    float FindNextEventTime(float time, int kind) { return mCurrent.FindNextEventTime(kind, time); }
    const cBallFlightEntry* FindPreviousEvent(float time)
    {
        return mCurrent.FindPreviousEvent(time);
    }
    float FindPreviousEventTime(float time, int kind) {
        return mCurrent.FindPreviousEventTime(kind, time);
    }
    int HasEvent(int kind) { return FindNextEventTime(0.0f, kind) >= 0.0f; }
    void SetHeightOverWall(float height) { mHeightOverWall = height; }
    // Marks one of the three walls (held to 0..2) as the hard one.
    void SelectHardWall(int index);
    // 1 while what is predicted beyond time is short and the ball has not stopped.
    int IsWithinLimit(float time);
    int FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time);
    bool NeedsShortSteps(const cBallPrediction& prediction);
    float GetStepSeconds();
    void KeepAhead(float time);
    cBallPrediction Extend(float seconds);
    void BendPath(float start, float end, float limit, const COORD3& point, int easeIn);
    int FindSampleIndex(float time, float* blend);
    float GetSamplePair(cBallPose& from, cBallPose& to, float time);
    COORD3 SamplePosition(float time);
    COORD3 SampleVelocity(float time);
    float GetThrowTime(cPlayer* player, const COORD3& from, const COORD3& to, float speed);
    cQuat SampleOrientation(float time);
    // The velocity of a throw or a pitch, as the ball's throw solver works it out.
    COORD3 FindVelocity(const COORD3& from, const COORD3& to, const COORD3& spin, int action,
                        int maxTries, cBallPrediction* prediction, float speed, float lob,
                        float timeScale, float unk4, float maxError);

    cBallActor* mActor;                 // 0x00
    cBallConditions mConditions;        // 0x04 what the ballpark does to the ball
    float mUnk28;                       // 0x28 0.5, or 2: seconds of path kept besides those
    float mMaxAhead;                    // 0x2C 2.5, or 12.25: more is predicted when less is left
    float mTargetAhead;                 // 0x30 3.5, or 13: how far ahead that takes it
    float mMaxStep;                     // 0x34 0.5, or 2: most seconds predicted in one go
    float mFirstStep;                   // 0x38 2.75, or 6: seconds predicted when it sets off
    float mFirstLooseStep;              // 0x3C 2.75, or 4: the same for a loose ball
    int mSampleCapacity;                // 0x40 number of positions in the sample buffer
    float mStartTime;                   // 0x44 time of the oldest sample
    float mEndTime;                     // 0x48 time of the newest
    int mReachedTarget;                 // 0x4C the prediction has passed all it was asked about
    int mFirstSample;                   // 0x50 index of the oldest sample
    int mNextSample;                    // 0x54 index the next sample goes to
    cBallState mCurrent;                // 0x58 the end of what is predicted
    cBallFlightEntry mEntries[100];     // 0xD4
    cBallState mStart;                  // 0xA34 how the ball set off
    cBallPose* mSamples;                // 0xAB0 sampled poses, freed by the destructor
    cBallPrediction mPrediction;        // 0xAB4
    int mUsesBallpark;                  // 0xAF0 the ballpark's walls are tested; 1 when built
    float mHeightOverWall;               // 0xAF4 how far above the top of the wall it went over
    int mHardWalls[3];                  // 0xAF8 one of the three is hard (SelectHardWall)
};

// level's distance (400, 800, 1200 or 1600; level is held to 0..3) scaled by t / 10, held to 0..1.
float LevelDistance(int level, float t);
bool Unk8018AA44(int pitch);
bool Unk8018AA98(int pitch);

// Where the ball was at a moment of the play, kept for its replay.
struct cBallPlaybackSample {
    float mTime;          // 0x00
    COORD3 mPosition;     // 0x04
    COORD3 mFlightPosition; // 0x10 where the flight model has it
    int mFlag;            // 0x1C the ball is on the ground
    int mMode;            // 0x20 not 0 for the samples that a replay takes its place from
};

// One point of a pitch's path, kept so that the trail and the replays can draw the path again.
struct cPitchPathPoint {
    cPitchPathPoint() { Reset(); }
    void Reset() {
        mTime = 0.0f;
        mPosition = gZeroCoord3;
        mOrientation = gZeroQuat;
    }

    float mTime;          // 0x00 since the pitch was released
    COORD3 mPosition;     // 0x04
    cQuat mOrientation;   // 0x10
};

// Bounces the ball off a surface: changes its velocity, and its spin with it. surface is what it
// hits, an eBallSurface.
bool BounceBall(COORD3& velocity, const COORD3& position, const COORD3& normal, COORD3& spin,
                const cBallConditions& conditions, int surface, bool isHard);
// How steeply a throw is aimed above its target for its speed: more for the slow ones.
float GetThrowLob(float speed);

// The ball in play. It is in somebody's hand, or it follows the path that its flight model
// predicts.
class cBallActor : public cAnimActor, public cLibNodeUser {
public:
    // Points in the path of a pitch.
    enum { kPathPoints = 120 };

    // A nonzero mode keeps the path of each pitch and is passed on as the flight model's mode.
    cBallActor(cTPScene* scene, int mode);
    virtual ~cBallActor();
    virtual void ClientSlot5();
    virtual int SavePose(unsigned int** stream);
    virtual void SetTrack(int track, const unsigned int* from, const unsigned int* to,
                          float weight);
    virtual void ApplyTrack(int track);
    virtual void ClearTrack(int track);
    virtual void Update();
    virtual void SetModelNoPose(int noPose);
    // Called by the player who has it in their hand while they are drawn.
    virtual void Draw(cPlayer* player);
    // Does nothing in this build.
    virtual void Slot11();

    // Puts the ball back to how it starts a game, in nobody's hands.
    void Init();
    // Whether it is still loose in the hand of the player who has it, who may be juggling it.
    bool IsLooseInHand();
    // Whether the trail of a pitch is shown.
    bool ShowsTrail();
    // Position after a time offset, or the held ball's current position.
    COORD3 GetPositionAfter(float);
    // Velocity after a time offset, or zero while the ball is held.
    COORD3 GetVelocityAfter(float);
    // Remaining time in the flight model, held at zero.
    float GetRemainingTime();
    void ResetPrediction();
    void BendPath(float start, float end, float limit, const COORD3& point, int easeIn);
    // False for a hit ball in a game that nobody will be able to play.
    bool IsPlayable();
    bool IsHomeRun();
    void SetTrailStrength(float value);
    int GetTrailLength();
    void SetTrailLength(int value);
    void SetSwingRange(int enabled, float from, float best, float to);
    bool HasPitcherRatingKind();
    COORD3 GetPathOffset();
    // It is loose in the hand for some seconds from now (EA's event ANIMEVENT_LOOSEBALL).
    void SetLooseInHand(float seconds);
    bool IsFoul();
    void GetLaunchParameters(float& azimuth, float& elevation, float& speed);
    // How fast the pitch is, in miles an hour.
    float GetPitchSpeed() const { return mReleaseSpeed * (1.0f / 17.6f); }
    // The saved state of the ball's pose: rolling, thrown and so on.
    int GetPoseState() const { return mPoseState; }
    int GetAction() const { return mAction; }
    bool IsHit() const { return mAction == BALL_HIT; }
    void SetHasMoved(int value) { mFlagBits.mHasMoved = value; }

    // The home run showdown's marks on a ball.
    int IsMoneyBall() const { return mFlagBits.mMoneyBall; }
    void SetMoneyBall(int moneyBall) { mFlagBits.mMoneyBall = moneyBall; }
    int IsMeasured() const { return mFlagBits.mMeasured; }
    void SetMeasured(int measured) { mFlagBits.mMeasured = measured; }
    // The time along the current prediction, in seconds.
    float GetFlightTime() { return mFlightTime; }
    // How far into its frame the bat met the ball, in seconds.
    float GetContactOffset() { return mContactOffset; }

    float GetOverWallTime();
    float GetFallBelowTenFeetTime();
    float GetFirstGroundTime();
    float GetFirstWallTime();
    float GetWallClearedTime();
    float GetPeakHeight();
    float GetTimeUntilBelowTenFeet();
    float GetTimeUntilBelowSixFeet();
    float GetTimeUntilBelowTenFeetAgain();
    float GetTimeUntilBelowFiveFeet();
    const cBallFlightEntry* FindNextEvent(float time);
    float FindNextEventTime(float time, int kind);
    const cBallFlightEntry* FindPreviousEvent(float time);
    int GetZoneIndex(int flip, const COORD2* point);
    bool IsInZoneCorner();
    int IsLineupPlayerInRange(int index, COORD3 position, float radius);
    float GetFirstSelectedEventTime(int* kind);
    int GetPoseStateAtOffset(float time);
    bool ShouldUpdateBall();
    void UpdatePrimaryBallEvents();
    // Event handlers called by UpdatePrimaryBallEvents.
    void CheckHitBatter();
    void CheckBodyHits();
    void CheckFlightDeflection();
    int TryDeflection(const COORD3& from, const COORD3& to);
    void LoadSceneTuning();
    void RecordPlaybackSample(COORD3 position, float time, COORD3 flightPosition, int mode,
                              int flag);
    int FindPlaybackSamples(float time, int* fromMarked, int* from, int* to,
                            float* markedBlend, float* blend);
    void AttachToPlayer(cPlayer* player);
    void Catch(cPlayer* player, float time);
    // Has the ball held in the bare hand for a while: from now if they hold it, or once they do.
    void HoldInBareHand(cPlayer* player, float seconds);
    float GetPathEndTime();
    virtual void SetPosition(float x, float y, float z);
    virtual void SetPosition(const COORD3& position);
    void SetPitch(int value);
    float GetPlateTime();
    void ClearPlayback();
    void Unk8018D254();
    void Advance(int mode, float seconds);
    void MeasureMeeting(float time, const COORD3& point, COORD3* meeting, float* distance);
    float FindNearestTime(const COORD3& point, float from, float to, COORD3* meeting,
                          float* distance);
    void CheckMiniGameTargets();
    // Whether the pitch is aimed at the edge of the strike zone.
    int IsOnZoneEdge();
    void UpdateMiniGame();
    int GetBodyRegion(int part);
    int FindPlaneCrossing(const cPlane& plane, COORD3& position, float& time);

    // Sends the ball off on a new path.
    cBallPrediction Launch(const COORD3& from, const COORD3& target, const COORD3& velocity,
                           const COORD3& spin, int action, int keepOrientation);
    // The pitcher lets go of the ball, which is to cross the plate at a point of the strike zone.
    void Pitch(const COORD3& from, const COORD2& zonePoint, const COORD3& spin, float speed,
               float timeScale);
    // Throws the ball to a target. The speed is the thrower's own for any milesPerHour but 0, which
    // makes it a random one. isExact bends the path so that the ball does get there.
    void Throw(const COORD3& target, cPlayer* thrower, cPlayer* receiver, int isExact,
               float milesPerHour);
    // Bends the path so that the ball passes through point, ahead seconds from now, from start
    // on. reach is how many feet a second it may be moved by, or below 0 for no limit. movesTrail
    // moves what is shown of the path with it.
    void BendToCatch(const COORD3& point, int movesTrail, float start, float ahead, float reach);
    // The ball leaves the bat.
    void Hit(const COORD3& from, float contactOffset, const COORD3& velocity, const COORD3& spin,
             float timing, float leftRight);
    // Sends the ball off on another path. It counts as loose from then on, except for a hit that
    // has not come down yet and only touches somebody (isDeflected). from is 0 for where the ball
    // is now.
    void Deflect(int isDeflected, const COORD3& velocity, const COORD3& spin, const COORD3* from,
                 float time);
    // Hits the ball as the debug menu asks for.
    void LaunchDebugBall(const COORD3& from, const COORD3& velocity, const COORD3& spin);
    // The ball gets away from whoever it was thrown to.
    void BreakLoose();
    // What is drawn of the ball besides itself.
    void DrawShadow();
    void DrawTrail();
    float DrawPath(int isTrail);
    void TintNearSwing(const COORD3& point);
    int GetPathPoint(COORD3* point);
    void FindShadowPoint(const COORD3& light, const COORD3& point, COORD3& shadow);
    void GetShadowCorners(float height, const COORD3& center, COORD3& a, COORD3& b, COORD3& c,
                          COORD3& d);
    // How many points of the path the trail of a pitch covers to begin with, 0 for no trail.
    int GetDefaultTrailLength();
    // Where the bat can meet a pitch that is aimed at a point of the strike zone.
    COORD3 GetPlatePoint(const COORD2& zonePoint);
    // The middle of the strike zone of the batter at the plate.
    COORD3 GetBatterZoneCenter() {
        COORD3 center = mZoneBottom;
        center.y *= GetBatterScale();
        return center;
    }
    // How tall the batter's model is, 1 for the usual height or without a batter.
    float GetBatterScale();
    // Tells the scene what the ball hits this frame.
    void RaiseCollisionEvents();
    void CheckIvyDouble();
    // Has the batter get out of the way of a pitch that is about to hit them.
    void CheckDodge(cPlayer* batter);
    // Works out whether the pitch will hit the batter, and where (mHitBatterCheck, mHitBatterRegion).
    void PredictHitBatter(cPlayer* batter);
    // Bounces the ball off the player or umpire if it hit them this frame, and tells where. It
    // leaves no faster than maxSpeed, unless that is 0. It can be told to pass the feet and shins.
    bool HitBody(cPlayer* person, int* part, float maxSpeed, int ignoreLowerLegs);
    // Keeps the path of the pitch just thrown.
    void RecordPitchPath();
    // The three things that can be asked about a throw (cThrowSolver).
    float GetThrowTime(cPlayer* player, const COORD3& from, const COORD3& to, float speed);
    float GetThrowSpeed(const COORD3& from, const COORD3& to, float time);
    float GetMaxThrowSpeed(const COORD3& from, const COORD3& to);
    // Whether the hit ball lands foul.
    bool CheckFoul();
    // Whether the hit ball goes out of the ballpark.
    bool CheckHomeRun();
    // Works out whether the hit ball can be played.
    bool CheckPlayable();
    // Changes what was last done with the ball, and what that makes of its path.
    void SetAction(int action) {
        mLastAction = mAction;
        mAction = action;
        mFlagBits.mIsFoul = CheckFoul();
        mFlagBits.mIsHomeRun = CheckHomeRun();
    }

    cPlayer* mAttachedPlayer; // 0x36C holder, or 0 during free motion
    cPlayer* mDrawingPlayer; // 0x370 the player who draws the ball with them, or 0
    cPlayer* mReceiver;     // 0x374 who the ball was thrown to, cleared on prediction reset
    cPlayer* mThrower;      // 0x378 who threw it, cleared on prediction reset
    float mThrowTime;       // 0x37C seconds the throw takes, cleared on prediction reset
    int mThrowTimeKnown;    // 0x380 mThrowTime needs no more work, cleared on prediction reset
    float mBareHandUntil;   // 0x384 scene time at which the ball leaves the bare hand
    int mPoseState;         // 0x388 an eBallPoseState
    int mAction;            // 0x38C an eBallAction
    int mLastAction;        // 0x390 the one before it
    int mPitch;             // 0x394 which pitch it is; 15 for none
    char mPad398[0x20];     // 0x398 layout unknown
    COORD2 mZonePoint;      // 0x3B8 where the pitch is aimed, 1 being the edge of the strike zone
    COORD3 mPitchTarget;    // 0x3C0 the same point over the plate
    float mPlateSpeed;      // 0x3CC miles an hour as the pitch reaches the plate
    COORD3 mThrowTarget;    // 0x3D0 where the ball was thrown to
    COORD3 mThrowStart;     // 0x3DC and where from
    float mTimeScale;       // 0x3E8 how fast the ball's time runs
    float mUnk3EC;          // 0x3EC cleared by Init
    float mLandingTime;     // 0x3F0 when the ball comes down or arrives, along the prediction
    float mFlightTime;      // 0x3F4 time along the current prediction
    float mReleaseSpeed;    // 0x3F8 speed of the pitch or the throw, inches a second
    float mLaunchAzimuth;   // 0x3FC launch direction in the horizontal plane
    float mLaunchElevation; // 0x400 launch angle above the horizontal plane
    float mLaunchSpeed;     // 0x404 launch speed
    COORD3 mContactPoint;   // 0x408 where the bat met the ball
    float mContactOffset;   // 0x414 how far into its frame that was, in seconds
    float mReleaseTime;     // 0x418 scene time at which the pitch was released
    float mPlateTime;       // 0x41C seconds the pitch takes to reach the plate
    COORD3 mZoneBottom;     // 0x420 both start out as the middle of an average strike zone
    COORD3 mZoneCenter;     // 0x42C
    float mZoneHalfWidth;   // 0x438 half the strike zone, in inches
    float mZoneHalfHeight;  // 0x43C
    float mWideZoneHalfWidth;  // 0x440 the same for the wider area that is shown around it
    float mWideZoneHalfHeight; // 0x444
    cBallFlight* mFlight;   // 0x448 the actor's flight model
    cTPScene* mScene;       // 0x44C the containing scene
    char mPad450[0x10];     // 0x450 layout unknown
    EAGL::Transform mShownTransform; // 0x460 where the ball was last drawn
    unsigned int mLastBodyHitFrame; // 0x4A0 scene frame at which it last hit somebody
    union {
        unsigned int mFlags; // 0x4A4 packed state flags
        struct {
            unsigned int mHitSomebody : 1;    // since it was hit
            unsigned int mHitBatter : 1;      // which makes it foul
            unsigned int mUnk4A4_2 : 1;
            unsigned int mUnk4A4_3 : 1;
            unsigned int mMoneyBall : 1;      // the pitch counts twice in the home run showdown
            unsigned int mMeasured : 1;       // a hit ball whose distance is not counted yet
            unsigned int mHomeRunCounted : 1;
            unsigned int mHasMoved : 1;       // it may meet something this frame
            unsigned int mHasSwingRange : 1;  // mSwingRange is set
            unsigned int mIsHomeRun : 1;
            unsigned int mIsFoul : 1;
            unsigned int : 21;
        } mFlagBits;
    };
    int mHitBatterCheck;    // 0x4A8 will the pitch hit the batter: 0 not known yet, 1 yes, 2 no
    int mHitBatterRegion;   // 0x4AC eBodyRegion: where
    float mTrailStrength;   // 0x4B0 how strongly the trail shows
    int mTrailLength;       // 0x4B4 how many points of the path the trail covers
    COORD3 mSwingRange;     // 0x4B8 where a swing meets the pitch: from x to z, and best at y
    int mPlayable;          // 0x4C4 0 not worked out, 1 the hit ball can be played, 2 it cannot
    int mHitTargets[3];     // 0x4C8 the batting mini game's moving targets it has hit
    cPlayer* mBareHandPlayer; // 0x4D4 who has the ball in the bare hand, or 0
    cPlayer* mShownBareHandPlayer; // 0x4D8 the same for the pose that is drawn
    int mHitDistance;       // 0x4DC feet from home plate once the ball is hit, 0 before that
    int mUnk4E0;            // 0x4E0 cleared on prediction reset
    int mOwnerSlot;         // 0x4E4 0 for the ball of the first scene, else 5
    float mLooseInHandUntil; // 0x4E8 scene time
    int mSmoothing;         // 0x4EC in a hand it is shown between there and where it last was
    cBallPlaybackSample mPlaybackSamples[50]; // 0x4F0 the ball on tape, sorted by time
    int mPlaybackSampleCount; // 0xBF8 how many of them are in use
    cPitchPathPoint* mPitchPath; // 0xBFC the path of the last pitch, or 0
    int mUnkC00;            // 0xC00 cleared by Init
    COORD3 mPathOffset;     // 0xC04 moves the shown path
    float mPathOffsetUntil; // 0xC10 scene time until which it does
    char mPadC14[0xC];      // 0xC14 unknown through the end of the retail allocation
};

#endif
