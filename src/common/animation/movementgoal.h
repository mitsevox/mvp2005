#ifndef MOVEMENTGOAL_H
#define MOVEMENTGOAL_H

#include "common/hermitecurve.h"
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

// How hard a player goes, from GetRunRate's four speeds up. The last runs at the sprint too, but
// is planned for as the most the player can do.
enum ePace {
    kPaceWalk,
    kPaceJog,
    kPaceRun,
    kPaceSprint,
    kPaceAllOut
};

// The common movement request fields set by the action initializer. In progress.
class cMovementRequest {
public:
    void Reset(cPlayerAction* action);
    void SetDirection(COORD3 direction);
    cPlayerAction* GetNextAction();
    float GetPaceFraction();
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
    // Records which way to face, from a heading in radians.
    void StoreHeading(float heading);
    // Records a point to move to, brought down to the ground.
    void SetGroundDestination(COORD3 destination) {
        mDestination.x = destination.x;
        mDestination.y = 0.0f;
        mDestination.z = destination.z;
        mHasDestination = 1;
    }
    COORD3 GetDestination() const { return mDestination; }
    COORD3 GetDirection() const { return mDirection; }
    void PassStartPace(int value);
    void PassPace(int value);
    void PassAllowance(int value);
    void PassFlag12(int value);
    void PassFlag13(int value);
    void PassUseTopSpeed(int value);
    void PassTopSpeed(float value);
    void SetStartPace(int value) { mStartPace = value; }
    // The setup value for this goal: the override when there is one.
    int GetPace() const {
        int value = mPace;
        if (mChosenPace != -1)
            value = mChosenPace;
        return value;
    }
    void SetPace(int value) { mPace = value; }
    void SetAllowance(int value) { mAllowance = value; }
    // Records how far the goal has come; it never goes back.
    void RaiseStage(int stage) {
        if (stage > mStage)
            mStage = stage;
    }

    int mEvent;             // 0x00: the animation event the goal works towards, by number
    cGoalMovement* mMovement; // 0x04: movement request embedded in the action
    cAnimationTimeCache* mTimeCache; // 0x08: the action's
    int mStage;             // 0x0C: how far the goal has come, 0 to 5. RaiseStage never lowers it
    COORD3 mDestination;    // 0x10: requested movement point on the field
    COORD3 mDirection;      // 0x1C: direction vector handled by the shared goal code
    int mHasDestination;   // 0x28: whether the movement point was supplied
    int mHasDirection;     // 0x2C: whether the direction was supplied
    int mUnk30;            // 0x30: cleared by Reset, not read here
    int mStartPace;         // 0x34: the ePace for starts and stops; default kPaceRun
    int mPace;              // 0x38: the ePace asked for; default kPaceRun
    int mChosenPace;        // 0x3C: the ePace the goal chose instead, or -1
    int mAllowance;         // 0x40: which of the player's movement ranges is near enough
    cPlayerAction* mAction; // 0x44: action that owns this goal
};

extern "C" COORD3 GetMovementBasePoint(cMovementRequest* request, int base);

// How a movement goes. The values are bits: the choice of a mode starts from all those that suit
// the distance.
enum eMovementMode {
    kModeStand = 1,
    kModeTurn = 2,     // turn, with a step or two to the point
    kModeStep = 4,     // a short step
    kModeJog = 8,
    kModeRun = 16,
    kModeBaseRun = 32, // a run along a curve, for the runners
    kModeFacing = 64,  // a run facing another way
    kModeNone = 128    // no move: the player is there at once
};

// What a movement plays before the move itself.
enum eStartKind {
    kStartNone,
    kStartTurn,        // the turn to set off by
    kStartShortTurn,   // the same with a short step
    kStartFace,        // a turn on the spot
    kStartStop,        // a stop, before a turn that would be too close or in no hurry
    kStartRunOn,       // the run, for a fielder who no longer has the ball after a throw
    kStartStopAtBase
};

// The inner movement request prepared in every animation action. In progress.
class cGoalMovement : public cMovementRequest {
public:
    void Reset();
    void ClearResult();
    cGoalMovement* SetDestination(COORD3 destination);
    cGoalMovement* SetBase(int base);
    cGoalMovement* SetDirection(COORD3 direction);
    cGoalMovement* SetTimeToArrive(float value);
    void SetLowestSpeed(float value) { mLowestSpeed = value; }
    // The scene time to set off at: 0 for at once, -1 for when the movement works it out.
    void SetSetOffTime(float time) { mSetOffTime = time; }
    void SetFinalDirection(COORD3 direction) {
        mFinalDirection = direction;
        mUnkFlag11 = 1;
    }
    // What was asked for, or -1 when nothing was.
    float GetTimeToArrive() const { return mHasTimeToArrive ? mTimeToArrive : -1.0f; }
    cGoalMovement* SetSpeedScale(float value);
    float GetSpeedScale() const { return mHasSpeedScale ? mSpeedScale : -1.0f; }
    void SetFlag13(int value) { mFlag13 = value; }
    cGoalMovement* SetTimeLimit(float value);
    bool IsFinished(cPlayer* player, cChooseTarget* target);
    bool IsTurning();
    bool HasSameMovement(cGoalMovement* other, cPlayer* player, cChooseTarget* target);
    int Update(cPlayer* player);
    int UpdateMode64(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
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
    float CalculateMovementSpeed(cPlayer* player, cChooseTarget* target, int setup,
                                 float* measurement);

    // The speeds of the run list's animations, a row for each set, slowest first.
    static float sRunSpeeds[2][5];

    cMovementRequest* mGoal; // 0x48: the goal that asked for the movement
    int mMode;           // 0x4C: an eMovementMode, or 0 until one is chosen
    int mStartKind;      // 0x50: an eStartKind, -1 in a new request
    int mExtraModes;     // 0x54: modes to choose from as well
    int mBarredModes;    // 0x58: modes not to choose
    int mBase;           // 0x5C: destination base, -1 when absent
    char mPad60[0xC];    // 0x60: remaining movement state
    float mStartTime;    // 0x6C: when the movement started, in seconds
    float mSetOffTime;   // 0x70: when to set off to be there on time, -1 when not asked for
    float mTimeToArrive; // 0x74: the scene time to be there, used while mHasTimeToArrive is set
    float mLowestSpeed;  // 0x78: the slowest it may be when above 0
    float mTopSpeed;     // 0x7C: the fastest it may be when above 0; initially -1
    float mSpeedScale;   // 0x80: what the running speed is multiplied by, with mHasSpeedScale
    float mTimeLimit;    // 0x84: the seconds the movement may take, -1 for no limit
    float mAnimationSpeed; // 0x88: how fast the mode's animation moves by itself, in inches a second
    COORD3 mFinalDirection; // 0x8C: the way to face at the end, used while mUnkFlag11 is set
    cPlayer* mRunnerToTag; // 0x98: the runner a fielder tags on the way, or 0
    VectorHermiteCurve mCurve; // 0x9C: a runner's path
    float mPathPlace;    // 0x158: how far along the path the runner is, by the curve's parameter
    float mLean;         // 0x15C: how far the runner leans into the turn
    int mAlternateCount; // 0x160: how many detours have been made
    // The point, direction, allowance and setup of a detour, used while mAlternateMovement is set.
    COORD3 mAlternatePoint;     // 0x164
    COORD3 mAlternateDirection; // 0x170
    int mAlternateAllowance;    // 0x17C
    int mAlternateSetup;        // 0x180
    float mStrideLength; // 0x184: the length of the runner's stride, in inches
    float mStrideStretch; // 0x188: what the strides are stretched by to fit the path
    // 0x18C: movement choices and overrides, observed in retail's bit loads and stores.
    signed int mIsLanding : 8; // whether a runner's foot is about to come down, -1 at first
    unsigned int mAlternateMovement : 1;
    unsigned int mSuppressAlternateMovement : 1;
    unsigned int mHasAlternateDirection : 1;
    unsigned int mUnkFlag11 : 1;
    unsigned int mHasTimeToArrive : 1;
    unsigned int mHasSpeedScale : 1;
    unsigned int mUnkFlag14 : 1;
    unsigned int mUnkFlag15 : 1;
    unsigned int mUnkFlag17 : 1;
    unsigned int mUseTopSpeed : 1;
    unsigned int mFlag13 : 1; // a runner leaves the field: go round the infield
    unsigned int mFlag12 : 1;
    unsigned int : 12;

private:
    COORD3 GetStartTangent(cPlayer* player, cChooseTarget* target, float speed);
    COORD3 GetEndTangent(cPlayer* player, cChooseTarget* target, float speed);
    float GetEndHeading(cPlayer* player, cChooseTarget* target);
    COORD3 MakeTangent(float heading, float speed, float distance);
    int ChooseMode(cPlayer* player, cChooseTarget* target);
    int GetStartKind(int mode, cPlayer* player, cChooseTarget* target);
    int PlanMode(cPlayer* player);
    int StopWrongStart(cPlayer* player);
    int StopNearEnd(cPlayer* player);
    float GetTurnLimit(cPlayer* player);
    void SetStartTime(cPlayer* player);
    int GetGait(cPlayer* player, float speed);
    float SetRunValues(cPlayer* player, float heading, float startHeading, float finalHeading,
                       float wayHeading, float speed, float);
    float GetHeadingToDestination(cPlayer* player, cChooseTarget* target);
    float GetFinalHeading(cPlayer* player, cChooseTarget* target, float heading);
    float GetHeadingAfterStep(COORD3 from, COORD3 to, float heading, float step);
    float GetTurnForCurvature(float curvature);
    int SelectMovementForPlayer(cPlayer* player);
    int UpdateTurn(cPlayer* player);
    int UpdateStep(cPlayer* player);
    int UpdateJog(cPlayer* player);
    int UpdateRun(cPlayer* player);
    int UpdateBaseRun(cPlayer* player);
    void TurnToFace(cPlayer* player);
    int PlayStart(cPlayer* player);
    void AvoidTeammate(cPlayer* player, cTPScene* scene);
    int EvaluateMode64(cPlayer* player);
    int SelectMovementForCurrentAnimation(cPlayer* player);
    int TurnAtEnd(cPlayer* player);
    void SetFallbackMovementAnimation(cPlayer* player);
    float GetMovementSpeed(cPlayer* player, cChooseTarget* target);
};

// These hand the goal's own setup on to its movement.
inline void cMovementRequest::PassStartPace(int value) { mMovement->mStartPace = value; }
inline void cMovementRequest::PassPace(int value) { mMovement->mPace = value; }
inline void cMovementRequest::PassAllowance(int value) { mMovement->mAllowance = value; }
inline void cMovementRequest::PassFlag12(int value) { mMovement->mFlag12 = value; }
inline void cMovementRequest::PassFlag13(int value) { mMovement->mFlag13 = value; }
inline void cMovementRequest::PassUseTopSpeed(int value) { mMovement->mUseTopSpeed = value; }
inline void cMovementRequest::PassTopSpeed(float value) { mMovement->mTopSpeed = value; }

// Action kind 0: the batter swings the bat or checks the swing. In progress.
class cSwingGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetSwingKind(int value) { mSwingKind = value; }

private:
    unsigned int GetEventKey(int event, int* blended);

    int mSwingKind;        // 0x48: 0 swings, 1 checks the swing, 2 only brings the bat back
    int mUnk4C;            // 0x4C: stage of the selected animation
};

// Action kind 1: the pitcher's windup and pitch. In progress.
class cDeliveryGoal : public cMovementRequest {
public:
    void Reset() {
        mEvent = 3;
        mDelivery = 0;
    }
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    int GetReleaseTime(float* time);
    void SetDelivery(int value) { mDelivery = value; }

private:
    int mDelivery;         // 0x48: 1 or 2 for the two deliveries, 3 to wait; cleared at reset
};

// Action kind 3: the player is taken out of sight. In progress.
class cHideGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetWaitsForAnimation(int value) { mWaitsForAnimation = value; }

private:
    int mWaitsForAnimation; // 0x48: 1 to stay until the animation has played to its end
};

// Action kind 11: the player does one given animation. In progress.
class cAnimationGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    void SetActionKey(unsigned int key);
    bool HasSameActionKey(const cAnimationGoal& other);

private:
    unsigned int mAnimation; // 0x48: selector read by the goal update
    int mStarted;            // 0x4C: latch set when the animation is applied
};

// Action kind 12: a runner leads off the base and gets back to it. In progress.
class cLeadOffGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cLeadOffGoal* other, cPlayer* player);
    int IsFinished(cPlayer*) { return 0; }
    int IsSliding() const { return mReturnKind > 3; }

    // How fast the move plays, from 0.1 to 10 times its own speed.
    void SetPlayRate(float rate);
    // Each sends the runner somewhere in one way and returns the goal. time is how many seconds
    // the move is to take, -1 for as long as its animation does.
    cLeadOffGoal* ReturnToBase(const int& base, int kind, float time);
    cLeadOffGoal* StepOff(const COORD3& destination, float time);
    cLeadOffGoal* TakeSecondaryLead(const COORD3& destination, float time);
    cLeadOffGoal* StepBack(const COORD3& destination, float time);
    cLeadOffGoal* WalkBack(const COORD3& destination, float time);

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

// Action kind 8, for the debug menu's preview of an animation. It does nothing. In progress.
class cPreviewGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SetPreview(const void* preview);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
};

// Action kind 9: the player waits a number of seconds. In progress.
class cWaitGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cWaitGoal* other);
    cWaitGoal* SetLength(float seconds);

private:
    float mUnk48;          // 0x48: seconds the goal adds to the time it takes
    float mUnk4C;          // 0x4C: set with mUnk48 at reset
};

// Action kind 15: an umpire gives a signal. In progress.
class cUmpireSignalGoal : public cMovementRequest {
public:
    void Reset() { mSignal = 0; }
    int Update(cPlayer* player);
    void SetSignal(int signal) { mSignal = signal; }
    // Nothing to work out for this goal.
    void SelectMovement(cPlayer*, cChooseTarget*, int, float, COORD3*, int*, int) {}

private:
    int mSignal;           // 0x48: an UmpireSignal, 0 once it is given
};

// Action kind 17: a batter's step in the box. In progress.
class cBatterStepGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SetStep(int value) { mStep = value; }
    int GetStep() const { return mStep; }
    int IsStepping() const { return mIsStepping; }

private:
    int FitStep(cPlayer* player);
    void Finish();

    int mStep;             // 0x48: 1, 2 or 3, supplied by the batter's AI; cleared at reset
    int mIsStepping;       // 0x4C: 1 once the step's animation plays
    int mUnk50;            // 0x50: cleared at reset
};

// Action kind 13: the player goes where another player goes. In progress.
class cFollowGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    cFollowGoal* SetAlternatePlayer(cPlayer* player, int enabled);
    cFollowGoal* SetDestination(COORD3 destination);
    int FollowsPlayer() const { return mFollowsPlayer; }
    COORD3 GetAlternateDestination() const { return mUnk50; }
    cFollowGoal* SetDirection(COORD3 direction);
    int UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer);
    bool HasSameAlternateMovement(const cFollowGoal* other) const;
    void SelectMovement(cPlayer*, cChooseTarget* target, int, float, COORD3* points, int* selection,
                        int pointCount);

private:
    int UpdateAtBase(cPlayer* player, cPlayer* otherPlayer);
    int EvaluateAlternateMovement(cPlayer* player, cPlayer* otherPlayer);

    int mFollowsPlayer;    // 0x48: set while the goal goes by where the other player goes
    cPlayer* mOtherPlayer; // 0x4C: player supplying movement to compare
    COORD3 mUnk50;        // 0x50: saved alternate player destination
    char mPad5C[4];       // 0x5C: remaining payload state
    int mUnk60;            // 0x60: state checked before alternate movement
    int mUnk64;            // 0x64: updated by the alternate movement path
    int mUnk68;            // 0x68: cleared at reset
    int mUnk6C;            // 0x6C: cleared at reset
};

// Action kind 16: the player does one of nine short animations, chosen by its number. In progress.
class cGestureGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    bool HasSameGoal(const cGestureGoal* other);
    void SetGesture(int value) { mGesture = value; }

private:
    int mGesture;          // 0x48: 8 or 9, supplied by fielding
};

// Action kind 7: the player is at the destination at once, with no way to go. In progress.
class cPlaceGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameGoal(const cPlaceGoal& other);
};

// Action kind 4: the player runs to a point. In progress.
class cRunGoal : public cMovementRequest {
public:
    void Reset();
    cRunGoal* SetDestination(COORD3 destination);
    cRunGoal* SetBase(int base);
    cRunGoal* SetDugoutDestination(int side, const COORD3* point);
    cRunGoal* EnableFlag13();
    cRunGoal* SetDirection(COORD3 direction);
    cRunGoal* SetTimeToArrive(float value);
    cRunGoal* SetSpeedScale(float value);
    cRunGoal* SetTimeLimit(float value);
    bool IsFinished(cPlayer* player, cChooseTarget* target);
    bool IsTurning();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, float time,
                        COORD3* points, int* selection, int pointCount);
    bool HasSameMovement(const cRunGoal& other, cPlayer* player, cChooseTarget* target);

private:
    int mBase;            // 0x48: requested base, -1 when absent
    float mTimeToArrive; // 0x4C: the scene time to be there
    int mHasTimeToArrive; // 0x50: whether one was given
    float mSpeedScale;   // 0x54: what the running speed is multiplied by
    int mHasSpeedScale;  // 0x58: whether that was given
    float mTimeLimit;    // 0x5C: the seconds the run may take, -1 for no limit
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
