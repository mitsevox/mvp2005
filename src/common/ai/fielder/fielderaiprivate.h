// fielderaiprivate.h: the fielders' AI as a whole, and the commands it gives each of them. The header
// name is ours.
#ifndef FIELDERAIPRIVATE_H
#define FIELDERAIPRIVATE_H

#include <math.h>

#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/liveplayai.h"
#include "common/ai/general/fieldpoints.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/defstrategymgr.h"

class cFielderAIPrivate;

// The pickoff throw a CPU defense plans while the pitcher waits. The name is ours.
struct PickoffPlan {
    PickoffPlan(cFielderAIPrivate* owner) : mOwner(owner) { Clear(); }
    void Clear()
    {
        Reset();
        ClearThrows();
    }
    void Reset()
    {
        mChosen = 0;
        mBase = -1;
        mCoverTime = 0.0f;
        mThrowTime = 0.0f;
    }
    void ClearThrows() { mThrows = 0; }
    bool RollSafe(int base);
    int ChooseBase();
    bool IsCoverTime();
    bool IsThrowTime();
    void AddThrow() { mThrows++; }

    cFielderAIPrivate* mOwner;   // 0x00 the AI the plan belongs to
    int mThrows;                 // 0x04 pickoff throws made since the last pitch
    int mChosen;                 // 0x08 the plan has been made for this wait
    int mBase;                   // 0x0C the base to throw to, or -1 for no pickoff
    float mCoverTime;            // 0x10 scene time in seconds for a fielder to cover the base, or 0
    float mThrowTime;            // 0x14 scene time in seconds for the throw
};

// Which fielders have settled into the ready stance for the pitch. The names are ours.
struct FielderReadyStances {
    FielderReadyStances(cFielderAIPrivate* owner) : mOwner(owner) { Clear(); }
    void Clear() { Reset(); }
    void Reset();
    void SetReady(int slot, int ready) { *(mReady + slot) = ready; }
    int RollReady(int slot, int betweenPitches);

    cFielderAIPrivate* mOwner;  // 0x00 assigned by the fielding AI constructor
    float mFrames;               // 0x04 frames spent waiting, counted once per fielder
    int mReady[9];               // 0x08 by defensive slot; picks the standing pose
};

// What one fielder is to do next, turned into animation actions by CreateFielderAction. The name
// is ours. In progress: the members no reconstructed code tells apart keep their offsets.
struct cFielderCommand {
    cFielderCommand() { Reset(); }
    void Reset();

    void SetDestination(const COORD3& destination) { mDestination = destination; }
    void SetDirection(const COORD3& direction)
    {
        mDirection = direction;
        SetHasDirection(1);
    }
    void SetHasDirection(int hasDirection) { mHasDirection = hasDirection; }
    void SetCatchPoint(const COORD3& point) { mCatchPoint = point; }
    void SetVelocity(const COORD3& velocity) { mVelocity = velocity; }
    void SetWallPoint(const COORD3& point) { mWallPoint = point; }
    void SetOtherWallPoint(const COORD3& point) { mOtherWallPoint = point; }
    void SetTime(float time) { mTime = time; }
    void SetArrivalTime(float time) { mArrivalTime = time; }
    void SetRunSpeed(float speed) { mRunSpeed = speed; }

    COORD3 GetDestination() { return mDestination; }
    COORD3 GetCatchPoint() { return mCatchPoint; }
    COORD3 GetVelocity() { return mVelocity; }
    COORD3 GetWallPoint() { return mWallPoint; }
    COORD3 GetOtherWallPoint() { return mOtherWallPoint; }
    COORD3 GetDirection() { return mDirection; }
    int GetPlayKind() { return mPlayKind; }
    int GetTaskKind() { return mTaskKind; }

    cPlayerAction* mAction;  // 0x00 actions already built for the command, or 0
    int mCode;               // 0x04 index into the action creators
    int mStartPace;          // 0x08 the ePace that the actions start and stop with
    int mPace;               // 0x0C the ePace of the actions
    int mBase;               // 0x10 the base the fielder goes to, or -1
    cPlayer* mTargetPlayer;  // 0x14 the other player in the command
    int mAllowance;          // 0x18 how near to the point is near enough
    int mAnimation;          // 0x1C the throw's animation selector
    int mMoveMode;           // 0x20 a cMoveGoal mode, or 0
    int mPlayKind;           // 0x24 the kind of play at the base
    COORD3 mDestination;     // 0x28 where the fielder goes
    COORD3 mCatchPoint;      // 0x34 where the ball is caught or thrown
    COORD3 mVelocity;        // 0x40 the velocity carried into a catch
    COORD3 mWallPoint;       // 0x4C the first point of the wall for a catch at it
    COORD3 mOtherWallPoint;  // 0x58 the second
    COORD3 mDirection;       // 0x64 the way the fielder faces, if mHasDirection
    float mTime;             // 0x70 scene time in seconds of the catch
    float mArrivalTime;      // 0x74 scene time in seconds to arrive by, or -1
    float mRunSpeed;         // 0x78 speed scale of a controlled fielder
    int mHasDirection;       // 0x7C mDirection is set
    int mUnk80;              // 0x80 role unknown
    bool mStickPickup;       // 0x84 a pickup is to be the leap or the dive the right stick asks for
    int mTaskKind;           // 0x88 the kind that the task gives for its catch or throw
    int mUnk8C;              // 0x8C passed to a catch goal's flag 16
    int mUnk90;              // 0x90 passed to a catch goal's flag 15
    int mUnk94;              // 0x94 passed to the catch goal
    int mUnk98;              // 0x98 role unknown
    int mUnk9C;              // 0x9C passed to a base play
    int mUnkA0;              // 0xA0 passed to a base play
    int mUnkA4;              // 0xA4 passed to a base play
    int mUnkA8;              // 0xA8 role unknown
};

// Puts every value back to that of a command with nothing to do.
inline void cFielderCommand::Reset()
{
    mCode = 0;
    mStartPace = 2;
    mPace = 2;
    mAnimation = 0;
    mMoveMode = 0;
    mBase = -1;
    mDestination = gZeroCoord3;
    mAllowance = 5;
    mTargetPlayer = 0;
    mAction = 0;
    mTime = 0.0f;
    mCatchPoint = gZeroCoord3;
    mVelocity = gZeroCoord3;
    mDirection = gZeroCoord3;
    mWallPoint = gZeroCoord3;
    mOtherWallPoint = gZeroCoord3;
    mHasDirection = 0;
    mArrivalTime = -1.0f;
    mRunSpeed = 0.0f;
    mUnk9C = 17;
    mUnkA0 = -1;
    mUnk80 = 0;
    mStickPickup = false;
    mTaskKind = 0;
    mPlayKind = 0;
    mUnk8C = 0;
    mUnk90 = 0;
    mUnk94 = 0;
    mUnk98 = 0;
    mUnkA4 = 0;
    mUnkA8 = 0;
}

// Builds the actions for a command, from the table of creators by command code.
cPlayerAction* CreateFielderAction(cTPScene* scene, cPlayer* fielder, cFielderCommand* command);

// Whether the player catches the ball within a frame.
bool IsCatchDue(cPlayer* player);

// The nine fielders' commands. The name is ours.
struct cFielderCommandSet {
    cFielderCommandSet& operator=(const cFielderCommandSet& other)
    {
        if (this != &other)
            MEM_copy(this, &other, sizeof(*this));
        return *this;
    }

    void Reset()
    {
        for (int slot = 0; slot < 9; slot++)
            mCommands[slot].Reset();
    }
    cFielderCommand* Get(int slot) { return &mCommands[slot]; }

    cFielderCommand mCommands[9];  // by defensive slot
};

// The fielders' AI between plays and during them. The name follows EA's source path. In progress:
// parts of the selection lists are unmodeled.
class cFielderAIPrivate : public cLivePlayAI, public PickoffPlan, public FielderReadyStances {
public:
    cFielderAIPrivate(cTPScene* scene, cFielderAI* owner);

    void Reset();
    void ResetForPlay();
    void PreparePitch();
    void PlaceFielders(int spotMode);
    void PlaceFielder(cPlayer* player, bool move, int spotMode);
    void RefreshDefaultDefensiveAssignments();
    void ResetCatcherWatchForLivePlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void ClearPlay();
    void EndHalfInning();
    void EndGame();
    bool AreFieldersInPlace();
    bool IsRunnerPlayAtBase(cPlayer* fielder, int base);
    void ChooseCommands();
    void PerformCommand(cFielderCommand* command, cPlayer* fielder);
    void PerformCommands();
    // Replaces the commands the fielders act on.
    void SetCommands(const cFielderCommandSet& commands) { mCommands = commands; }
    void ResetCommands(cFielderCommandSet* commands);
    void SendFieldersToDugout();
    void ChooseDugoutCommands(cFielderCommandSet* commands);
    void ChooseBetweenPitchCommands(cFielderCommandSet* commands, int beforePitch);
    void ChoosePitchReadyCommands(cFielderCommandSet* commands);
    void ChooseWindupCommands(cFielderCommandSet* commands);
    void ChoosePitchCommands(cFielderCommandSet* commands);
    void ChooseLivePlayCommands(cFielderCommandSet* commands);
    void ChooseDeadBallCommands(cFielderCommandSet* commands);
    void ChooseMode4Commands(cFielderCommandSet* commands);
    void MoveToSpot(cFielderCommand* command, cPlayer* fielder, int spotMode);
    void RunToDugout(cFielderCommand* command, cPlayer* fielder);
    int WaitForPitch(cFielderCommand* command, cPlayer* fielder);
    void WaitForRelease(cFielderCommand* command, cPlayer* fielder);
    void ReceivePitch(cFielderCommand* command, cPlayer* catcher);
    void HoldReadyStance(cFielderCommand* command, cPlayer* fielder);
    void LeaveDeadBall(cFielderCommand* command, cPlayer* fielder);
    int FaceHome(cFielderCommand* command, cPlayer* fielder);
    int ReturnToSpot(cFielderCommand* command, cPlayer* fielder);
    int GetSpotState(cPlayer* fielder, const COORD3& spot);
    bool IsNearSpot(cPlayer* fielder, const COORD3& spot);
    COORD3 GetFacing(cPlayer* fielder, const COORD3& point, int target);
    int ChooseCatch(float distance, cPlayer* catcher, int runnerOn, int inDirt);
    bool RollCatch(float distance, cPlayer* catcher, int inDirt);
    void RumbleForCatch(int controller, float speed);
    void KeepFieldersOffWalls();
    void RestoreRecentFielderFlag();
    void ForgetFielderTime()
    {
        mFielderTimeKnown = 0;
        mFielderTimeLeft = 0.0f;
    }
    float GetFielderTimeLeft();
    bool PassesMode7Check();
    bool KnowsFielderTime();
    bool PassesRunnerLivePlayCheck();
    void OnFielderHurt(cPlayer* fielder, int kind);
    bool IsLivePlayControl196Active();
    bool IsFieldingControl197Active();
    bool IsCutoffPressed();
    bool IsFieldingControl199Active();
    bool IsFieldingControl189Active(int, COORD3*, float*);
    bool IsFieldingControl190Active();
    int GetPrimaryFielderSlot(int index);
    int GetSecondaryFielderSlot(int index);
    bool HasPrimaryFielderSlot(int slot);
    void AddPrimaryFielderSlot(int slot);
    void AddSecondaryFielderSlot(int slot);
    bool HasActivePrimaryFielderSlot(int slot);
    bool HasActiveSecondaryFielderSlot(int slot);
    bool HasSecondaryFielderSlot(int slot);
    void ClearPrimaryFielderSlots();
    void ClearSecondaryFielderSlots();
    void ClearWindupState();
    void EnterMode7();
    void UpdatePickoff();
    void SetPickoff(int base, int stealing, int safe)
    {
        mPredictions.mAction.mBase = base;
        mPredictions.mAction.mStealing = stealing;
        mPredictions.mAction.mSafe = safe;
    }
    void CoverSteals(cFielderCommandSet* commands);
    void ChargeForBunt(cFielderCommandSet* commands);
    void ChargeCorner(cFielderCommandSet* commands, int slot);
    int ReadStickPoint(int slot, COORD3* point, float* push);
    int CanCatchAt(int, COORD3, COORD3*, float*, int*);
    bool ReadThrowBase(int slot, int* base, float* unused);
    int ReadPickoffInput(int, int* base, float*, int* safe);
    bool UpdateThrowMeter(float time, int slot, int base, float* push);
    int WatchBaseControl(int slot, int ignoredBase);
    bool ReadBaseRun(int slot, int* base, cPlayer** runner);
    bool FindRunnerToChase(int slot, cPlayer** runner);
    void EnterMode5();
    void EnterMode7Unless8();
    void EnterMode8(int);
    void EnterMode8IfRequested(int first, int second);
    void StartBallInPlay();
    void OnBatterStartsRunning();
    void BeginMode4();
    void SetControlInput(float value);
    float GetControlInput();

private:
    void UpdateFielders();
    void ChooseGameCannonCommands();
    int ReadStickDirection(COORD3* direction, float deadZone);
    int ReadFieldingDirection(COORD3* direction);

    friend int ChooseStandPose(cPlayer* fielder, const COORD3&);
    friend class cFielderAI;
    friend class cLivePlayAI;
    friend struct PickoffPlan;
    friend struct FielderReadyStances;

    float mControlInput;          // 0x160 last reading from the fielding controller
    cFielderAI* mOwner;           // 0x164 the public AI that made it
    int mMode;                    // 0x168 controls the mode dispatch
    cFielderCommandSet mCommands; // 0x16C the commands last given to the fielders
    float mMode4Countdown;        // 0x778 time remaining in mode 4
    COORD3 mPitchCatchPoint;      // 0x77C where the pitch reaches the catcher, in inches
    int mPitchPending;            // 0x788 set at the release until the catcher has reacted
    int mPitchCatch;              // 0x78C what becomes of the pitch, an ePitchCatch, or 0
    float mPitchCatchTime;        // 0x790 scene time in seconds of the catch, or -99
    int mSecondaryFielderCount;    // 0x794
    int mPrimaryFielderCount;      // 0x798
    int mSecondaryFielderSlots[3]; // 0x79C
    int mPrimaryFielderSlots[3];   // 0x7A8
    int mFielderTimeKnown;         // 0x7B4 whether the next is worked out for this frame
    float mFielderTimeLeft;        // 0x7B8 seconds until the selected fielder has the ball
};

// Which side of a line from home plate a point is on, by the sign. Points to the left, looking out
// from there, are below zero.
static inline float GetSide(COORD3 line, COORD3 point)
{
    return line.x * point.z - line.z * point.x;
}

// An angle in degrees, brought into -180 to 180.
static inline float WrapDegrees(float angle)
{
    float wrapped = angle;
    if (wrapped <= -180.0f)
        wrapped += 360.0f;
    else if (wrapped > 180.0f)
        wrapped -= 360.0f;
    return wrapped;
}

inline void cFielderAI::ForgetRecentFielders()
{
    mPrivate->mRecentFielders.Reset();
}

// The goal of a standing player's action, or 0 when the player is doing something else.
static inline cStandGoal* GetStandGoal(cPlayerAction* action)
{
    if (action != 0)
        return action->mKind == 2 ? (cStandGoal*)action->mPayload : 0;
    return 0;
}

#endif
