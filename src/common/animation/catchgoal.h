#ifndef CATCHGOAL_H
#define CATCHGOAL_H

#include "common/animation/animtimecache.h"
#include "common/animation/chooser.h"
#include "common/animation/movementgoal.h"

// What a play at a base hands its catch goal. The name is ours. In progress: the kinds of play and
// the values passed with them are unresolved.
struct cBasePlaySetup {
    int mUnk00;           // 0x00: not set by fielding
    COORD3 mBasePoint;    // 0x04: where the fielder goes
    COORD3 mUnk10;        // 0x10: gNoCoords from fielding
    float mHeading;       // 0x1C: the way the fielder faces, in radians
    int mUnk20;           // 0x20: the kind of play at the base
    int mUnk24;           // 0x24: value supplied by the fielding command
    int mUnk28;           // 0x28: value supplied by the fielding command
    int mUnk2C;           // 0x2C: value supplied by the fielding command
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
    cCatchGoal* Unk8027DE3C(const COORD3& first, const COORD3& second);
    cCatchGoal* Unk8027DE88(const COORD3& first, const COORD3& second);
    cCatchGoal* SelectAnimation8();
    cCatchGoal* EnableFlag18();
    cCatchGoal* Unk8027DF1C(int mode);
    void SetUnk7CTo2();
    cCatchGoal* Unk8027DF88(int index);
    cCatchGoal* Unk8027DFA8(int index);
    void Unk8027DFBC(int index, const COORD3& point);
    cCatchGoal* Unk8027E008(int index);
    void Unk8027E01C(int index, const COORD3& point);
    void SetUnkA0(int index);
    cCatchGoal* SetFlag23(int enabled);
    // Whether the catch is one of those made standing: 9 to 11, and 14.
    int IsStandingCatch() const {
        switch (mAnimation) {
        case 9:
        case 10:
        case 11:
        case 14:
            return 1;
        }
        return 0;
    }
    int GetAnimation() const { return mAnimation; }
    int GetUnk7C() const { return mUnk7C; }
    int GetUnk9C() const { return mUnk9C; }
    int HasFlag13() const { return mFlag13; }
    int HasFlag17() const { return mFlag17; }
    int HasFlag19() const { return mFlag19; }
    int HasFlag20() const { return mFlag20; }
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
    void SetChooserValues(cPlayer* player, cChooseTarget* target);
    // Whether the catch chosen is the one the play at the base throws to.
    int UsesThrowSpot() const {
        int uses = 0;
        switch (mBasePlay.mUnk20) {
        case 1:
            break;
        case 2:
            uses = mAnimation == 1;
            break;
        case 3:
            uses = mAnimation == 1;
            break;
        case 4:
        case 5:
        case 6:
            uses = 1;
            break;
        case 7:
            uses = mAnimation == 11;
            break;
        case 8:
            uses = mAnimation == 12;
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
        if (mAnimation == 1)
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
                  const COORD3& from, const COORD3& to, float heading, int moving, int running);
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

    cBasePlaySetup mBasePlay; // 0x48: the play at a base, copied in by SetBasePlay
    int mAnimation;      // 0x78: requested animation selector
    int mUnk7C;          // 0x7C: request mode written by fielding
    float mTimeLeft;     // 0x80: seconds from now to the catch
    float mTime;         // 0x84: the scene time of the catch, in seconds
    float mUnk88;        // 0x88: cleared by Reset
    float mDriftX;       // 0x8C: how far off a fly ball the fielder first waits, in inches
    float mDriftZ;       // 0x90
    int mUnk94;          // 0x94: 5 at Reset; 10 for a catch without an extra step
    float mStartTime;    // 0x98: the scene time at which the catch has to start playing
    int mUnk9C;          // 0x9C: secondary request mode
    int mUnkA0;          // 0xA0: table index selected by fielding
    COORD3 mTargetPoint; // 0xA4: explicit point to aim toward
    COORD3 mUnkB0;       // 0xB0: first of two supplied vectors
    COORD3 mUnkBC;       // 0xBC: second of two supplied vectors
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
    unsigned int mFlag27 : 1;
    unsigned int mFlag26 : 1;
    unsigned int mUseAnimation : 1;
    unsigned int mFlag24 : 1;
    unsigned int mFlag23 : 1;
    unsigned int mFlag22 : 1;
    unsigned int mFlag21 : 1;
    unsigned int mFlag20 : 1;
    unsigned int mFlag19 : 1;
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
