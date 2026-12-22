#ifndef MOVEMENTGOAL_H
#define MOVEMENTGOAL_H

#include "realcore/realmath.h"

class cPlayer;
class cPlayerAction;
class cPlayerActionLink;
class cGoalMovement;
class cChooseTarget;
class cSceneObject;
class cBallActor;
class cTPScene;
class cAnimationTimeCache;

// The common movement request fields set by the action initializer. In progress.
class cMovementRequest {
public:
    void Reset(cPlayerAction* action);
    void SetDirection(COORD3 direction);
    cPlayerAction* GetNextAction();
    float GetUnk38Fraction();
    int MeasureFromStart(cPlayer* player, unsigned int animation, unsigned int event, float* time,
                         COORD3* position, COORD3* angles, int option);
    int MeasureFromPlayer(cPlayer* player, unsigned int animation, unsigned int event, float* time,
                          COORD3* position, float* heading, int option);
    void FillPoints(cChooseTarget* target, int count, int* selection, COORD3* points);
    void GetStart(cPlayer* player, cChooseTarget* target, COORD3* position, float* heading,
                  float* speed, int* animationCode, unsigned int* kind,
                  unsigned int* previousKind);
    void WatchBall(cTPScene* scene, cPlayer* player, int options);
    int IsTeammateNear(cPlayer* player, const COORD3& point);
    bool IsRunner(const cPlayer* player);
    bool IsRunnerSlot(int slot);
    cSceneObject* GetWatchedObject(cPlayer* player);
    int ShouldFinishTurn(cPlayer* player, cChooseTarget* target, const COORD3& from,
                         const COORD3& to, float* direction, float* turn, int* shortStep,
                         float limit, int* isClose);
    int GetRollingSpeedKind(cPlayer* player, cBallActor* ball, float time);
    bool IsBehind(float heading, float other, float third);
    unsigned int TryTag(cPlayer* player, cPlayer* runner, int catchTag, int tag, int reach);
    unsigned int PlayTag(cPlayer* player, cPlayer* runner, int catchTag, int tag, int reach);
    bool TagRunner(cPlayer* player, cPlayer* runner);
    int IsChasingRunner(cPlayer* fielder, cPlayer* runner);
    // Gives the points of the move being made. The goals that choose a move have their own.
    void SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points, int* selection,
                        int pointCount) {
        FillPoints(target, pointCount, selection, points);
    }
    void GetStepTurn(int slot, const COORD3& from, float heading, const COORD3& to, int shortStep,
                     float* direction, float* turn, COORD3* point);
    // Records a point to move to as given, without putting it on the field plane.
    void StoreDestination(COORD3 destination) {
        mDestination = destination;
        mHasDestination = 1;
    }
    // Records a point to move to, brought down to the ground.
    void SetGroundDestination(COORD3 destination) {
        mDestination.x = destination.x;
        mDestination.y = 0.0f;
        mDestination.z = destination.z;
        mHasDestination = 1;
    }
    COORD3 GetDestination() const { return mDestination; }
    COORD3 GetDirection() const { return mDirection; }
    void PassUnk34(int value);
    void PassUnk38(int value);
    void PassUnk40(int value);
    void PassUnk54(int value);
    void PassUnk98(cPlayer* player);
    void PassFlag12(int value);
    void PassFlag13(int value);
    void PassUseUnk7C(int value);
    void PassUnk7C(float value);
    void SetUnk34(int value) { mUnk34 = value; }
    // The setup value for this goal: the override when there is one.
    int GetUnk38() const {
        int value = mUnk38;
        if (mUnk3C != -1)
            value = mUnk3C;
        return value;
    }
    void SetUnk38(int value) { mUnk38 = value; }
    void SetUnk40(int value) { mUnk40 = value; }
    // Records how far the goal has come; it never goes back.
    void RaiseUnk0C(int stage) {
        if (stage > mUnk0C)
            mUnk0C = stage;
    }

    int mEvent;             // 0x00: the animation event the goal works towards, by number
    cGoalMovement* mMovement; // 0x04: movement request embedded in the action
    cAnimationTimeCache* mTimeCache; // 0x08: the action's
    int mUnk0C;             // 0x0C: result propagated from the embedded movement request
    COORD3 mDestination;    // 0x10: requested movement point on the field
    COORD3 mDirection;      // 0x1C: direction vector handled by the shared goal code
    int mHasDestination;   // 0x28: whether the movement point was supplied
    int mHasDirection;     // 0x2C: whether the direction was supplied
    int mUnk30;            // 0x30: cleared by Reset, not read here
    int mUnk34;             // 0x34: shared setup value, default 2
    int mUnk38;             // 0x38: shared setup value compared between actions
    int mUnk3C;             // 0x3C: shared setup value, default -1
    int mUnk40;             // 0x40: value used to look up the player's movement allowance
    cPlayerAction* mAction; // 0x44: action that owns this goal
};

extern "C" COORD3 GetMovementBasePoint(cMovementRequest* request, int base);

// The inner movement request prepared in every animation action. In progress.
class cGoalMovement : public cMovementRequest {
public:
    void Reset();
    void ClearResult();
    cGoalMovement* SetDestination(COORD3 destination);
    cGoalMovement* SetBase(int base);
    cGoalMovement* SetDirection(COORD3 direction);
    cGoalMovement* SetUnk74(float value);
    void SetUnk78(float value) { mUnk78 = value; }
    // The value given, or -1 without one.
    float GetUnk74() const { return mUseUnk74 ? mUnk74 : -1.0f; }
    cGoalMovement* SetUnk80(float value);
    void SetFlag13(int value) { mFlag13 = value; }
    cGoalMovement* SetUnk84(float value);
    bool HasUnkNodeKind();
    int Update(cPlayer* player);
    int UpdateMode64(cPlayer* player);
    int GetCandidateAnimationIds(int mode, unsigned int* animationIds);
    void AddCandidateAnimationId(unsigned int* animationIds, unsigned int animationId, int* count);
    COORD3 GetMovementDestination();
    int HasMovementDirection();
    COORD3 GetMovementDirection();
    int GetMovementAllowance();
    int GetMovementSetup();
    int ClearAlternateMovement();
    int ClearAlternateMovementForSelection();
    float LimitSpeed(cPlayer* player, float speed, cChooseTarget* target);
    unsigned int GetAnimationForMode(int mode, unsigned int kind);

    cMovementRequest* mGoal; // 0x48: the goal that asked for the movement
    int mUnk4C;          // 0x4C: movement selection result
    int mUnk50;          // 0x50: cleared before selecting a movement
    int mUnk54;          // 0x54: cleared before selecting a movement
    int mUnk58;          // 0x58: cleared before selecting a movement
    int mBase;           // 0x5C: destination base, -1 when absent
    char mPad60[0x10];   // 0x60: remaining movement state
    float mUnk70;        // 0x70: initially -1
    float mUnk74;        // 0x74: positive override used in request comparison
    float mUnk78;        // 0x78: movement measure copied from the owning player
    float mUnk7C;        // 0x7C: initially -1
    float mUnk80;        // 0x80: value propagated from a goal that supplies the override
    float mUnk84;        // 0x84: movement measure used in request comparison
    float mUnk88;        // 0x88: initially 0
    char mPad8C[0xC];   // 0x8C: remaining movement state
    cPlayer* mUnk98;     // 0x98: the player a fielder moves with, 0 at first
    char mPad9C[0xBC];  // 0x9C: remaining movement state
    float mUnk158;       // 0x158: initially 0
    float mUnk15C;       // 0x15C: initially 0
    int mUnk160;         // 0x160: initially 0
    COORD3 mUnk164;     // 0x164: vector cleared before use
    COORD3 mUnk170;     // 0x170: second vector cleared before use
    int mUnk17C;         // 0x17C: initially 5
    int mUnk180;         // 0x180: initially 2
    float mUnk184;       // 0x184: initially 0
    float mUnk188;       // 0x188: initially 1
    // 0x18C: movement choices and overrides, observed in retail's bit loads and stores.
    signed int mUnkMode : 8;
    unsigned int mAlternateMovement : 1;
    unsigned int mSuppressAlternateMovement : 1;
    unsigned int mHasAlternateDirection : 1;
    unsigned int mUnkFlag11 : 1;
    unsigned int mUseUnk74 : 1;
    unsigned int mUseUnk80 : 1;
    unsigned int mUnkFlags15 : 2;
    unsigned int mUnkFlag17 : 1;
    unsigned int mUseUnk7C : 1;
    unsigned int mFlag13 : 1;
    unsigned int mFlag12 : 1;
    unsigned int : 12;

private:
    COORD3 GetStartTangent(cPlayer* player, cChooseTarget* target, float speed);
    COORD3 GetEndTangent(cPlayer* player, cChooseTarget* target, float speed);
    COORD3 MakeTangent(float heading, float speed, float distance);
    void SetStartTime(cPlayer* player);
    int GetGait(cPlayer* player, float speed);
    float GetHeadingToDestination(cPlayer* player, cChooseTarget* target);
    float GetFinalHeading(cPlayer* player, cChooseTarget* target, float heading);
    float GetHeadingAfterStep(COORD3 from, COORD3 to, float heading, float step);
    float GetTurnForCurvature(float curvature);
    int SelectMovementForPlayer(cPlayer* player);
    int EvaluateMode64(cPlayer* player);
    int SelectMovementForCurrentAnimation(cPlayer* player);
    int SelectSpecialMovement(cPlayer* player);
    void SetFallbackMovementAnimation(cPlayer* player);
    float GetMovementSpeed(cPlayer* player, cChooseTarget* target);
    float CalculateMovementSpeed(cPlayer* player, cChooseTarget* target, int setup, float* measurement);
};

// These hand the goal's own setup on to its movement.
inline void cMovementRequest::PassUnk34(int value) { mMovement->mUnk34 = value; }
inline void cMovementRequest::PassUnk38(int value) { mMovement->mUnk38 = value; }
inline void cMovementRequest::PassUnk40(int value) { mMovement->mUnk40 = value; }
inline void cMovementRequest::PassUnk54(int value) { mMovement->mUnk54 = value; }
inline void cMovementRequest::PassUnk98(cPlayer* player) { mMovement->mUnk98 = player; }
inline void cMovementRequest::PassFlag12(int value) { mMovement->mFlag12 = value; }
inline void cMovementRequest::PassFlag13(int value) { mMovement->mFlag13 = value; }
inline void cMovementRequest::PassUseUnk7C(int value) { mMovement->mUseUnk7C = value; }
inline void cMovementRequest::PassUnk7C(float value) { mMovement->mUnk7C = value; }

// The payload initialized by animation action kind 0. In progress.
class cActionGoal0 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetUnk48(int value) { mUnk48 = value; }

private:
    unsigned int GetEventKey(int event, int* blended);

    int mUnk48;            // 0x48: choice inspected by the update
    int mUnk4C;            // 0x4C: stage of the selected animation
};

// The payload initialized by animation action kind 1. In progress.
class cActionGoal1 : public cMovementRequest {
public:
    void Reset() {
        mEvent = 3;
        mUnk48 = 0;
    }
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    int GetReleaseTime(float* time);

private:
    int mUnk48;            // 0x48: cleared at reset
};

// The payload initialized by animation action kind 3. In progress.
class cActionGoal3 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: reset to zero and tested by the goal update
};

// The payload initialized by animation action kind 11. In progress.
class cActionGoal11 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetActionKey(unsigned int key);
    bool HasSameActionKey(const cActionGoal11& other);

private:
    unsigned int mAnimation; // 0x48: selector read by the goal update
    int mStarted;            // 0x4C: latch set when the animation is applied
};

// The payload initialized by animation action kind 12. In progress.
class cActionGoal12 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoal12* other, cPlayer* player);
    int IsFinished(cPlayer*) { return 0; }
    int IsSliding() const { return mReturnKind > 3; }

    // How fast the move plays, from 0.1 to 10 times its own speed.
    void SetPlayRate(float rate);
    // Each sends the runner somewhere in one way and returns the goal. time is how many seconds
    // the move is to take, -1 for as long as its animation does.
    cActionGoal12* ReturnToBase(const int& base, int kind, float time);
    cActionGoal12* StepOff(const COORD3& destination, float time);
    cActionGoal12* TakeSecondaryLead(const COORD3& destination, float time);
    cActionGoal12* StepBack(const COORD3& destination, float time);
    cActionGoal12* WalkBack(const COORD3& destination, float time);

private:
    // How the runner moves about the base (mMove).
    enum {
        kMoveTurn = 1,          // turns on the spot
        kMoveReturn,            // goes back to the base, in the way mReturnKind gives
        kMoveStepOff,           // a step further off
        kMoveSecondaryLead,     // a few steps more as the pitch is thrown
        kMoveStepBack,          // a step back towards the base
        kMoveWalkBack           // back to the lead after a pitch
    };

    bool IsDivingBack() const;
    void UpdateTurn(cPlayer* player);
    void UpdateLead(cPlayer* player);
    void UpdateStepBack(cPlayer* player);
    void UpdateReturn(cPlayer* player);
    void SetChooserValues(cPlayer* player);
    unsigned int GetAnimation(cPlayer*, cChooseTarget*);
    unsigned int GetEventKey(int event);
    float PlanMove(cPlayer* player, cChooseTarget* target, int event, float time, COORD3* points,
                   int* selection, int pointCount);

    int mMove;             // 0x48: how the runner moves; 0 at reset
    int mReturnKind;       // 0x4C: how they return to the base: 1 to 3 on their feet, 4 to 6 diving
    float mStartTime;      // 0x50: when the move started, in seconds; -1 at reset
    COORD3 mStart;         // 0x54: where it started, on the ground
    float mStartHeading;   // 0x60: which way the runner faced then
    float mPlayRate;       // 0x64: how fast the move plays, -1 for its own speed
    float mLengthSquared;  // 0x68: how far the move goes, squared
    float mTime;           // 0x6C: the seconds the move is to take, -1 when none were given
    int mUnk70;            // 0x70: 1 once the animation 0x7873C72B has played
};

// The payload initialized by animation action kind 8, which does nothing. In progress.
class cActionGoal8 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
};

// The payload initialized by animation action kind 9, a wait. In progress.
class cActionGoal9 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoal9* other);
    cActionGoal9* SetLength(float seconds);

private:
    float mUnk48;          // 0x48: seconds the goal adds to the time it takes
    float mUnk4C;          // 0x4C: set with mUnk48 at reset
};

// The payload initialized by animation action kind 15. In progress.
class cActionGoal15 : public cMovementRequest {
public:
    void Reset() { mUnk48 = 0; }
    int Update(cPlayer* player);
    // Nothing to work out for this goal.
    void SelectMovement(cPlayer*, cChooseTarget*, int, float, COORD3*, int*, int) {}

private:
    int mUnk48;            // 0x48: cleared at reset
};

// The payload initialized by animation action kind 17, a batter's step in the box. In progress.
class cActionGoal17 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SetUnk48(int value) { mUnk48 = value; }
    int GetUnk48() const { return mUnk48; }
    int GetUnk4C() const { return mUnk4C; }

private:
    int FitStep(cPlayer* player);
    void Finish();

    int mUnk48;            // 0x48: 1, 2 or 3, supplied by the batter's AI; cleared at reset
    int mUnk4C;            // 0x4C: cleared at reset
    int mUnk50;            // 0x50: cleared at reset
};

// The payload initialized by animation action kind 13. In progress.
class cActionGoal13 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    cActionGoal13* SetAlternatePlayer(cPlayer* player, int enabled);
    cActionGoal13* SetDestination(COORD3 destination);
    int GetUnk48() const { return mUnk48; }
    COORD3 GetAlternateDestination() const { return mUnk50; }
    cActionGoal13* SetDirection(COORD3 direction);
    int UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer);
    bool HasSameAlternateMovement(const cActionGoal13* other) const;
    void SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points, int* selection,
                        int pointCount);

private:
    int EvaluateAlternateMovement(cPlayer* player, cPlayer* otherPlayer);

    int mUnk48;            // 0x48: enables the alternate movement path
    cPlayer* mOtherPlayer; // 0x4C: player supplying movement to compare
    COORD3 mUnk50;        // 0x50: saved alternate player destination
    char mPad5C[4];       // 0x5C: remaining payload state
    int mUnk60;            // 0x60: state checked before alternate movement
    int mUnk64;            // 0x64: updated by the alternate movement path
    int mUnk68;            // 0x68: cleared at reset
    int mUnk6C;            // 0x6C: cleared at reset
};

// The payload initialized by animation action kind 16. In progress.
class cActionGoal16 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    bool HasSameGoal(const cActionGoal16* other);
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: 8 or 9, supplied by fielding
};

// The payload initialized by animation action kind 7. In progress.
class cActionGoal7 : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cActionGoal7& other);
};

// The movement payload for animation action kind 4. In progress.
class cMovementGoal4 : public cMovementRequest {
public:
    void Reset();
    cMovementGoal4* SetDestination(COORD3 destination);
    cMovementGoal4* SetBase(int base);
    cMovementGoal4* SetDugoutDestination(int side, const COORD3* point);
    cMovementGoal4* EnableFlag13();
    cMovementGoal4* SetDirection(COORD3 direction);
    cMovementGoal4* SetUnk4C(float value);
    cMovementGoal4* SetUnk54(float value);
    cMovementGoal4* SetUnk5C(float value);
    bool IsEligible(cPlayer* player);
    bool HasUnkNodeKind();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameMovement(const cMovementGoal4& other, cPlayer* player, cChooseTarget* target);

private:
    int mBase;            // 0x48: requested base, -1 when absent
    float mUnk4C;        // 0x4C: positive motion override
    int mUseUnk4C;       // 0x50: whether the override is active
    float mUnk54;        // 0x54: movement value forwarded to the inner request
    int mHasUnk54;       // 0x58: whether that value was supplied
    float mUnk5C;        // 0x5C: movement value forwarded to the inner request, default -1
    int mFlag13;          // 0x60: 1 when inner movement flag 13 is set
};

int CountLinkedActions(cPlayerAction* action);
extern "C" cPlayerActionLink* FindActionChainFirst(cPlayerActionLink* link, int);
extern "C" cPlayerActionLink* FindActionChainLast(cPlayerActionLink* link);
// Puts the player at a point at once, standing as their place on the field has them stand, and
// turned to a heading when one is given.
void PlacePlayer(cPlayer* player, const COORD3& position, const float* heading);
// The animation a player stands in, by their place on the field.
unsigned int GetStandAnimation(cPlayer* player);

#endif
