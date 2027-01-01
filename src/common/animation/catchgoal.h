#ifndef CATCHGOAL_H
#define CATCHGOAL_H

#include "common/animation/animtimecache.h"
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"

// Which part of the zone in front of the fielder a throw is meant for, as bits: a height with a
// side. The names are ours.
enum eThrowZone {
    THROW_ZONE_CHEST = 1,   // the middle height
    THROW_ZONE_LOW = 2,     // a quarter of the zone lower
    THROW_ZONE_LEFT = 4,    // a quarter of the zone towards its left edge
    THROW_ZONE_RIGHT = 8,   // a quarter of the zone towards its right edge
    THROW_ZONE_MIDDLE = 16, // neither side
    THROW_ZONE_NONE = 32,   // the throw goes to a point, or comes too far from the fielder
    THROW_ZONE_CENTER = THROW_ZONE_MIDDLE | THROW_ZONE_CHEST
};

struct cCatchPointList;

// What a play at a base hands its catch goal. The name is ours. In progress: the kinds of play and
// the values passed with them are unresolved.
struct cBasePlaySetup {
    cPlayer* mThrower;    // 0x00: who makes the throw; only set when a catch is worked out ahead
    COORD3 mBasePoint;    // 0x04: where the fielder goes
    COORD3 mUnk10;        // 0x10: gNoCoords from fielding
    float mHeading;       // 0x1C: the way the fielder faces, in radians
    int mUnk20;           // 0x20: the kind of play at the base
    int mUnk24;           // 0x24: the part of the zone the throw is meant for, eThrowZone bits
    int mUnk28;           // 0x28: value supplied by the fielding command
    int mUnk2C;           // 0x2C: value supplied by the fielding command
};

// How the fielder gets to a catch.
enum eCatchMode {
    kCatchModeUnset,
    kCatchModeRun,          // catches the ball on the run
    kCatchModeStand,        // is there in time and catches it standing
    kCatchModeRunIn,        // runs until just before the catch
    kCatchModeWait          // runs there and waits for the ball
};

// The kinds of catch. Those with a number for a name are not worked out.
enum eCatchKind {
    kCatchUnset,
    kCatchAtBase,           // a throw, with a foot on the base
    kCatchPitch,            // 2 to 7: the catcher's catches of a pitch
    kCatchPitch3,
    kCatchPitch4,
    kCatchPitchBlock,
    kCatchPitch6,
    kCatchPitch7,
    kCatchReturnedBall,     // the pitcher's, of the ball thrown back to the mound
    kCatchStanding,
    kCatchStandingFast,     // the same at kPaceAllOut
    kCatchRunning,
    kCatch12,               // for EnableFlag18
    kCatch13,
    kCatchRunningFast,      // the same as kCatchRunning at kPaceAllOut
    kCatchWallLowBall,      // 15 to 23: at the wall. This one is of a ball below 2 feet.
    kCatchWallBehind,       // the wall is near behind the catch
    kCatchWallLeft,         // 17 to 22: up the wall, for a ball from the left or the right
    kCatchWallRight,
    kCatchWallHighLeft,     // above 9 feet 3 inches
    kCatchWallHighRight,
    kCatchWallFastLeft,     // with a fast run to it
    kCatchWallFastRight,
    kCatchWallLow,          // below 5 feet 6 inches
    kCatchGiveUpRunning,    // lets the ball go
    kCatchGiveUpStanding,
    kCatch26,
    kCatch26Missed
};

// Where the glove catches a throw, from the player, and how many seconds after the animation starts.
struct cCatchSpot {
    COORD3 mPoint;        // 0x00
    float mTime;          // 0x0C
};

// The fielding catch goal built inside an animation action. Its name follows the
// catchgoal.cpp path in retail. In progress: only the fields used here are modeled.
class cCatchGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cCatchGoal* other);
    cCatchGoal* SetDestination(const COORD3& destination);
    cCatchGoal* SetFacing(const COORD3& direction, const COORD3& ballVelocity);
    cCatchGoal* SetTimeLeft(float seconds);
    cCatchGoal* SetTime(float time);
    cCatchGoal* SelectAnimation(int animation);
    cCatchGoal* SetFlag16(int enabled);
    cCatchGoal* SetFlag15(int enabled);
    cCatchGoal* EnableFlag12();
    cCatchGoal* SetWallLeap(const COORD3& normal, const COORD3& point);
    cCatchGoal* SetWall(const COORD3& normal, const COORD3& point);
    cCatchGoal* SelectAnimation8();
    cCatchGoal* EnableFlag18();
    cCatchGoal* SelectCatch26(int mode);
    void SetStanding();
    cCatchGoal* CatchForBase(int index);
    cCatchGoal* CatchForBaseMode0(int index);
    void CatchForBaseMode0At(int index, const COORD3& point);
    cCatchGoal* CatchForBaseMode1(int index);
    void CatchForBaseMode1At(int index, const COORD3& point);
    void SetBase(int index);
    cCatchGoal* SetFlag23(int enabled);
    // Whether the catch is one of those made standing: 9 to 11, and 14.
    int IsStandingCatch() const {
        switch (mAnimation) {
        case kCatchStanding:
        case kCatchStandingFast:
        case kCatchRunning:
        case kCatchRunningFast:
            return 1;
        }
        return 0;
    }
    int GetAnimation() const { return mAnimation; }
    int GetCatchMode() const { return mCatchMode; }
    int GetBaseMode() const { return mBaseMode; }
    COORD3 GetWallNormal() const { return mWallNormal; }
    int HasFlag13() const { return mFlag13; }
    int HasFlag17() const { return mFlag17; }
    int IsAtWall() const { return mAtWall; }
    int LeapsAtWall() const { return mLeapsAtWall; }
    bool HasFlag12();
    int GetFlag12() const { return mFlag12; }
    COORD3 GetCatchTargetPoint();
    float GetCombinedTime() const;
    void SetBasePlay(const cBasePlaySetup& setup);
    // Where the fielder catches the ball: the destination and its correction.
    COORD3 GetCatchPoint() const;
    COORD3 GetCatchPointOnGround();
    float GetTimeToSpare();
    float GetPlayTime();
    int IsWaitOver();
    int GetCatchAtBase(float* time, COORD3* glove, int quick, COORD3* stand, int unused);
    static void LoadCatchPoints(cPlayer* player);
    static void RepositionCatches(cPlayer* player, unsigned int state);

private:
    // The groups of catch animations whose glove positions are kept (LoadCatchPoints).
    enum {
        kCatchPointGroups = 6
    };

    int UpdateMovement(cPlayer* player);
    void SetReachPoints(int animation, cPlayer* player);
    void PlayWaiting(cPlayer* player, unsigned int kind);
    int FinishStep(cPlayer* player, unsigned int kind);
    float GetRateNeeded(cPlayer* player, float now);
    float LimitPlayRate(cPlayer* player, float rate);
    float ChangeCatch(cPlayer* player, float rate);
    void PlayAtBase(cPlayer* player, int kind, float left);
    unsigned int GetEventKey(int event);
    int IsCatchBehind(cPlayer* player);
    int IsLowCatchAhead(cPlayer* player);
    unsigned int GetState(int animation, cPlayer* player, cChooseTarget* target,
                          unsigned int* first, unsigned int* second, unsigned int* before);
    float GetTimeToEvent(cPlayer* player, unsigned int state);
    void Plan(cPlayer* player, cChooseTarget* target, cChooseTarget* start);
    void ChooseCatch(cPlayer* player, cChooseTarget* target);
    void PlanCatch(cPlayer* player, cChooseTarget* target);
    bool PlanRun(cPlayer* player, cChooseTarget* target);
    int PickAnimation(int mode, cPlayer* player, cChooseTarget* target);
    // Picks the kind of catch for a start and plans it. Returns whether there is room for it.
    bool PlanFrom(cPlayer* player, cChooseTarget* target, cChooseTarget* start) {
        mAnimation = PickAnimation(mCatchMode, player, start);
        Plan(player, target, start);
        return PlanRun(player, target);
    }
    void SetChooserValues(cPlayer* player, cChooseTarget* target);
    // Whether the catch chosen is the one the play at the base throws to.
    int UsesThrowSpot() const {
        int uses = 0;
        switch (mBasePlay.mUnk20) {
        case 1:
            break;
        case 2:
            uses = mAnimation == kCatchAtBase;
            break;
        case 3:
            uses = mAnimation == kCatchAtBase;
            break;
        case 4:
        case 5:
        case 6:
            uses = 1;
            break;
        case 7:
            uses = mAnimation == kCatchRunning;
            break;
        case 8:
            uses = mAnimation == kCatch12;
            break;
        }
        return uses;
    }
    // Asks the time cache about the animation of the catch, after the one the plan starts from.
    void SetCacheAnimation(cPlayer* player, cChooseTarget* target) {
        unsigned int from = 0;
        if (target)
            from = target->mKindId;
        unsigned int state = GetState(mAnimation, player, target, 0, 0, 0);
        unsigned int key = GetEventKey(mEvent);
        if (mAnimation == kCatchAtBase)
            mTimeCache->SetAnimation(from, state, key, 0xFA52B1B5);
        else
            mTimeCache->SetAnimation(from, state, key, 0);
    }
    float GetSideStep(cPlayer* player, cChooseTarget* target);
    void SetHoldRunner(cPlayer* player);
    float RollDrift(cTPScene* scene);
    void CheckNear(cPlayer* player, float distanceSquared);
    void GetStartKinds(unsigned int* standing, unsigned int* running);
    void ChooseHighCatch(cPlayer* player);
    int HasBallEventBeforeCatch(cPlayer* player);
    int IsTooSlow(cPlayer* player, float speed, float distance, cChooseTarget* target,
                  COORD3 from, COORD3 to, float heading, int moving, int running);
    int IsTooFast(cPlayer* player, float speed, float distance, cChooseTarget* target,
                  int running);
    void SetStart(cChooseTarget* start, cPlayer* player, cChooseTarget* target,
                  unsigned int kind, const COORD3* position, const float* heading,
                  const float* speed);
    int MeetBall(cPlayer* player, cChooseTarget* target);
    int CheckFacing(cPlayer* player);
    float GetTimeToReach(cPlayer* player, cChooseTarget* target, COORD3 point, int play, int quick,
                         int);
    int IsBobbled();
    int IsDropped();
    int IsAtChest();
    static unsigned int GetCatchState(int group);
    static unsigned int GetPlayCatchState(int play);
    static int GetCatchGroup(int play);
    static COORD2 GetThrowSpot(int play, unsigned int sides, int spot, int miss);
    static COORD2 GetSpot(int group, unsigned int sides, int spot, int miss);
    static cCatchSpot GetCatchSpot(cPlayer* player, int play, unsigned int sides, int spot,
                                   int miss, const float* heading, int);
    static void MirrorPoint(cPlayer* player, COORD3* point);

    static cCatchPointList sCatchPoints[kCatchPointGroups];

    cBasePlaySetup mBasePlay; // 0x48: the play at a base, copied in by SetBasePlay
    int mAnimation;      // 0x78: the kind of catch, an eCatchKind
    int mCatchMode;      // 0x7C: an eCatchMode
    float mTimeLeft;     // 0x80: seconds from now to the catch
    float mTime;         // 0x84: the scene time of the catch, in seconds
    float mUnk88;        // 0x88: cleared by Reset
    float mDriftX;       // 0x8C: how far off a fly ball the fielder first waits, in inches
    float mDriftZ;       // 0x90
    int mUnk94;          // 0x94: 5 at Reset; 10 for a catch without an extra step
    float mStartTime;    // 0x98: the scene time at which the catch has to start playing
    int mBaseMode;       // 0x9C: how a play at the base is caught: -1, 0 or 1
    int mBase;           // 0xA0: the base of the play, an index into kBasePositions
    COORD3 mTargetPoint; // 0xA4: explicit point to aim toward
    COORD3 mWallNormal;  // 0xB0: the way out of the wall beside the catch
    COORD3 mWallPoint;   // 0xBC: a point on the wall
    float mTimeToCatch;  // 0xC8: seconds the catch plays before it has the ball; -1 at Reset
    float mUnkCC;        // 0xCC: 1000 at Reset
    float mBallSpeed;    // 0xD0: over the ground, in inches a second; -1 at Reset
    float mTimeOffset;   // 0xD4: correction to the time of the catch
    COORD3 mOffset;      // 0xD8: correction to the point of the catch
    int mRollingSpeedKind; // 0xE4: from GetRollingSpeedKind; 1 picks its own animation for 11
    // 0xE8: request flags. Unnamed bits are unused by these routines.
    unsigned int mUseTargetPoint : 1;
    unsigned int mHasBasePlay : 1;
    unsigned int mHasTime : 1;
    unsigned int mFlag28 : 1;
    unsigned int mIsNear : 1;        // CheckNear's answer
    unsigned int mJogs : 1;          // the plan starts from a jog, not a run
    unsigned int mUseAnimation : 1;
    unsigned int mFlag24 : 1;
    unsigned int mFlag23 : 1;
    unsigned int mFlag22 : 1;
    unsigned int mFlag21 : 1;
    unsigned int mLeapsAtWall : 1;   // SetWallLeap gave the wall
    unsigned int mAtWall : 1;        // SetWall gave the wall
    unsigned int mFlag18 : 1;
    unsigned int mFlag17 : 1;
    unsigned int mFlag16 : 1;
    unsigned int mFlag15 : 1;
    unsigned int mFlag14 : 1;
    unsigned int mFlag13 : 1;
    unsigned int mFlag12 : 1;
    unsigned int mFlag11 : 1;
    unsigned int mFlag10 : 1;
    unsigned int mFlag9 : 1;
    unsigned int mFlag8 : 1;
    unsigned int : 8;
};

#endif
