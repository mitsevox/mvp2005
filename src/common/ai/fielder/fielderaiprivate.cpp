// fielderaiprivate.cpp: the fielders' AI (EA's /mvp2004/source/common/ai/fielder/fielderaiprivate.cpp).
// The state methods here use the private receiver seen in this file's path references from
// 0x801DCEC8 through 0x801E1518. The alignment records and selection helpers follow those
// references. Other private-receiver methods are grouped here while their original file
// boundaries inside fielder_all remain unresolved. This also covers the cLivePlayAI owner and
// selected-task setters, called from the private constructor and the live-play dispatch.
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/animation/userpickupballgoal.h"
#include "gc/exception/positioniterator.h"

extern "C" int fn_8006BDCC(cSceneUnk6F8* setup);
// Whether the game is over with the side now at bat ahead.
extern "C" int fn_8006BE18(cSceneUnk6F8* game);
// Where a team's players leave the field. 0x801837F4 picks between two located objects by side.
extern "C" COORD3 fn_801837F4(cSceneUnk6B8* stadium, int side);
extern "C" void fn_80286FAC(cPlayer* pitcher);
extern "C" void fn_801DF7A0(cFielderAIPrivate* ai, cFielderCommand* command, cPlayer* catcher);
extern "C" void fn_801DFFEC(cFielderAIPrivate* ai, cFielderCommand* command, cPlayer* fielder);
extern "C" void fn_801E0BE0(cFielderAIPrivate* ai);
extern "C" void fn_801E0F00(cFielderAIPrivate* ai, cFielderCommandSet* commands);
extern "C" void fn_801E11C8(cFielderAIPrivate* ai, cFielderCommandSet* commands);
extern "C" void fn_801E9EE8(cFielderAIPrivate* ai, cFielderCommandSet* commands);
extern "C" int fn_801BCA0C(cUmpireAI* umpire, cPlayer* fielder);
extern "C" void fn_8024A678(cPlayer* fielder);
extern "C" void InstallOwnedAction(cPlayerAction* action);
extern "C" void fn_802D7B88(int controller, float strength, int kind, int frames);
// Picks the standing pose for a fielder from their position and the state of the play.
extern "C" int fn_801DCC1C(cPlayer* fielder, const COORD3& point);
// Finds the point the ball will come from for a fielder waiting at a base.
extern "C" int fn_801E1758(cScene* scene, cPlayer* fielder, cFielderCommand* command,
                           COORD3* point);
// Puts a player at a point at once, turned to a heading when one is given.
extern "C" void fn_80299B98(cPlayer* player, const COORD3& point, const float* heading);
extern "C" void fn_801EA390(cFielderAIPrivate* fielder, cPlayer* runner, int mode);
extern "C" void fn_801F0194(cFielderAIPrivate* fielder, int slot, int option);
extern "C" float fn_802855C4(cCatchGoal* goal);
extern "C" int fn_801E8328(cFielderAIPrivate* ai, COORD3* direction, float deadZone);
extern "C" int fn_801EC5F8(cFielderAIPrivate* ai, int slot);
extern "C" void fn_801EDEF4(cFielderAIPrivate* ai, int base, int option);
extern "C" void fn_80206B08(FieldingPredictor* predictor);
extern "C" void fn_80207B00(FieldingPredictor* predictor);
extern "C" void fn_80208060(FieldingPredictor* predictor);
extern "C" void fn_8020883C(FieldingPredictor* predictor);
extern "C" void fn_80208C84(FieldingPredictor* predictor, int sliding, int option);
extern "C" void fn_801F803C(FieldingAssignmentOptions* options, int slot);
extern "C" void fn_801F8D34(FieldingAssignmentOptions* options);
extern "C" void fn_801F83F0(FieldingAssignmentOptions* options, int index);
extern "C" void fn_801F8530(FieldingAssignmentOptions* options, int index);
extern "C" void fn_8021B6EC(cFielderAIPrivate* ai, int mode, int option);
extern "C" void fn_80214F1C(cFielderAIPrivate* fielder, int taskMode, int taskOption, float time);
extern "C" void fn_801F86B0(FieldingAssignmentOptions* options, int slot);
extern "C" void fn_8021A4A0(cFielderAIPrivate* ai, int base);
extern "C" void fn_802195D4(cFielderAIPrivate* ai, int base);
extern "C" void fn_802197A0(cFielderAIPrivate* ai, int base);
extern "C" void fn_80214CE8(cFielderAIPrivate* ai, int mode, const COORD3* point, int first, int second,
                             float duration);
extern "C" void fn_8021354C(cFielderAIPrivate* ai, int mode, int option);
extern "C" bool fn_80219B8C(cFielderAIPrivate* fielder, int base);
extern "C" void fn_8021458C(cFielderAIPrivate* fielder, int base, int fallbackBase);
extern "C" void fn_802124B8(cFielderAIPrivate* fielder);
extern "C" void fn_80219328(cFielderAIPrivate* fielder);
extern "C" void fn_8021D4A4(cFielderAIPrivate* fielder);
extern "C" void fn_80214040(cFielderAIPrivate* fielder);
extern "C" void fn_802138AC(cFielderAIPrivate* fielder, int mode, int option, float distance);

// The distance from home plate to the front of the pitcher's rubber in inches, filled in at startup.
// The name is ours.
extern const float gRubberDistance;

// A point with its height taken off.
static inline COORD3 Flatten(const COORD3& point)
{
    COORD3 r = point;
    r.y = 0.0f;
    return r;
}

// The squared length of a vector's ground part (x and z).
static inline float FlatLengthSquared(const COORD3& v)
{
    return v.x * v.x + v.z * v.z;
}

// The squared distance along the ground between two points.
static inline float FlatDistanceSquared(const COORD3& a, const COORD3& b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

// The goal of a standing player's action, or 0 when the player is doing something else.
static inline cActionGoalUnk2* GetStandGoal(cPlayerAction* action)
{
    if (action != 0)
        return action->mKind == 2 ? (cActionGoalUnk2*)action->mPayload : 0;
    return 0;
}

// The heading of a direction along the ground, in radians.
static inline float GetHeading(const COORD3& direction)
{
    return atan2f(direction.x, direction.z);
}

// Starts a new wait: only the pitcher and the catcher are ready from the beginning.
void FielderReadyStances::Reset()
{
    mFrames = 0.0f;
    mReady[INFIELD_PITCHER] = 1;
    mReady[INFIELD_CATCHER] = 1;
    for (cPositionIterator it(mOwner->mLivePlay->mScene, POSITIONS_BEHIND_BATTERY);
         it.GetPosition() != cPositionIterator::END; ++it)
        SetReady(it.GetPosition(), 0);
}

// Gives a fielder a small chance each frame of crouching for the pitch, and returns whether they
// have. The chance grows as the windup goes on.
int FielderReadyStances::RollReady(int slot, int betweenPitches)
{
    if (betweenPitches == 0)
        mFrames += 1.0f;
    if (mReady[slot] == 0) {
        const float startChance = 1.0f;
        float chance = 100.0f;
        if (betweenPitches == 1) {
            const float waitingChance = 0.04f;
            chance = waitingChance;
        } else {
            const float windupFrames = 210.0f;
            const float chances[6] = {
                windupFrames * 0.5f, startChance,
                windupFrames, 2.0f,
                windupFrames * 2.0f, 40.0f
            };
            for (int i = 0; i < 3; i++) {
                if (chances[i * 2] > mFrames) {
                    chance = chances[i * 2 + 1];
                    break;
                }
            }
        }
#line 476 "/mvp2004/source/common/ai/fielder/fielderaiprivate.cpp"
        float roll = mOwner->mLivePlay->mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        if (roll < chance)
            mReady[slot] = 1;
    }
    return mReady[slot];
}

// Clears the last play's assignments and puts the fielders in place for the next one.
void cFielderAIPrivate::ResetForPlay()
{
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    ClearRecentFielderSlots();
    mReadyStances.Reset();
    fn_80286FAC(mLivePlay->mScene->GetLineupPlayer(4, INFIELD_PITCHER));
    if (mLivePlay->mScene->IsGameCannon() == true)
        mMode = 9;
    else
        mMode = 1;
    Unk801DD98C(1);
}

// Has the fielders settle in for the next pitch.
void cFielderAIPrivate::PreparePitch()
{
    mFieldingState.Reset();
    mReadyStances.Reset();
    mMode = 2;
    Unk801DD98C(1);
    cPlayer* catcher = mLivePlay->mDefenders[INFIELD_CATCHER];
    if (catcher != 0)
        catcher->SetSceneBallTransition(0.2f, 0);
}

// Restarts the catcher's active runner-watch transition before selecting live-play mode 7.
void cFielderAIPrivate::ResetCatcherWatchForLivePlay()
{
    cPlayer* catcher = mLivePlay->mScene->mPlayers[INFIELD_CATCHER];
    if (catcher != 0) {
        cPlayerRunnerWatch* watch = catcher;
        if ((unsigned int)watch->mInt70 - 10u <= 7u)
            watch->mInt70 = 10;
    }
    mMode = 7;
}

// Clears prior assignments and recent fielder slots when the roster changes.
void cFielderAIPrivate::ResetForRosterChange()
{
    cLivePlayAI* play = mLivePlay;
    play->mUnk3A6C = 0;
    play->mUnk3A68 = 0;
    mUnkBC = 1;
    ResetAssignments();
    mRecentFielders.Reset();
}

// Reuses the cached fielding distance only if it is ordered and nonnegative.
float cFielderAIPrivate::GetCachedFieldingDistance()
{
    if (!mFieldingDistanceCached || !(mFieldingDistance >= 0.0f)) {
        float distance = 0.0f;
        if (mLivePlay->mScene->mBall->mAttachedPlayer == 0)
            distance = CalculateFieldingDistance();
        mFieldingDistanceCached = 1;
        mFieldingDistance = distance;
    }
    return mFieldingDistance;
}

// In ball state 1, the runner's timing check accepts an unordered cached distance.
bool cFielderAIPrivate::PassesFieldingDistanceCheck()
{
    bool valid = false;
    if (mLivePlay->mScene->mBall->mUnk38C != 1
        || (mFieldingDistanceCached != 0 && !(mFieldingDistance < 0.0f)))
        valid = true;
    return valid;
}

// Falls back to the live ball's holder when this state has no explicit selection.
int cFielderAIPrivate::GetSelectedFielderSlot()
{
    if (mUnkC0 != 3)
        return -1;
    int slot = mLivePlay->mSelectedFielderSlot;
    if (slot == -1) {
        cPlayer* holder = mLivePlay->mBall->mAttachedPlayer;
        if (holder != 0)
            slot = holder->mInt460;
    }
    return slot;
}

// Clears the state word this callback owns.
void cFielderAIPrivate::ClearUnk120()
{
    mFieldingState.mUnk4 = 0;
}

// Refreshes a defensive assignment with the default option.
void cFielderAIPrivate::RefreshDefaultDefensiveAssignments()
{
    Unk801DD98C(0);
}

// Reassigns fielders after removing a runner and selects mode 8 when three outs end the half-inning.
void cFielderAIPrivate::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason)
{
    Unk801EA03C(runner, fielder, reason);
    if (mLivePlay->GetOutCount() > 2)
        mMode = 8;
}

// Applies the live-play mode-7 test when the public AI requests it.
bool cFielderAIPrivate::PassesMode7Check()
{
    return CheckMode7LivePlayState();
}

// Applies the private live-play flag query used by the runner.
bool cFielderAIPrivate::PassesRunnerLivePlayCheck()
{
    return Unk801EA458();
}

// Selects the live-play dispatch for mode 7.
void cFielderAIPrivate::EnterMode7()
{
    mMode = 7;
}

// Selects the live-play dispatch for mode 5.
void cFielderAIPrivate::EnterMode5()
{
    mMode = 5;
}

// Keeps an active mode 8 in effect when asked to switch to mode 7.
void cFielderAIPrivate::EnterMode7Unless8()
{
    if (mMode != 8)
        mMode = 7;
}

// Selects mode 8 when the handler forwards the manager's event.
void cFielderAIPrivate::EnterMode8(int)
{
    mMode = 8;
}

// Selects mode 8 when either request has value 1.
void cFielderAIPrivate::EnterMode8IfRequested(int first, int second)
{
    if (first == 1 || second == 1)
        mMode = 8;
}

// One of the event callbacks that selects mode 7.
void cFielderAIPrivate::Unk801DDDF8()
{
    mMode = 7;
}

// A second event callback that selects mode 7.
void cFielderAIPrivate::Unk801DDE04()
{
    mMode = 7;
}

// Starts mode 4 and resets its countdown.
void cFielderAIPrivate::BeginMode4()
{
    const float initialTime = 15.0f;
    mMode = 4;
    mMode4Countdown = initialTime;
}

// Restores the flag that also starts a new recent-fielder history.
void cFielderAIPrivate::RestoreRecentFielderFlag()
{
    SetUnkBC();
}

// Updates the runner checks and enables the live-play flag for this transition.
void cFielderAIPrivate::UpdateRunnerChecksForTransition()
{
    Unk801F5E18();
    Unk801F5EF0();
    mLivePlay->mUnk44 = 1;
}

// Moves fielding into the cleared-play state and updates the runner checks for the transition.
void cFielderAIPrivate::ClearPlay()
{
    mMode = 8;
    UpdateRunnerChecksForTransition();
    if (fn_8006BDCC(mLivePlay->mScene->mUnk6F8) == 1)
        SendFieldersToDugout();
}

// Passes the runner and event mode to the live-play runner state.
void cFielderAIPrivate::SetRunnerEvent(cPlayer* runner, int mode)
{
    fn_801EA390(this, runner, mode);
}

// Rechecks a fielder's assignments after a live-play change.
void cFielderAIPrivate::RefreshFielderAssignments(int slot, int option)
{
    fn_801F0194(this, slot, option);
}

// Updates the runner checks on the manager's player event.
void cFielderAIPrivate::UpdateRunnerChecks()
{
    Unk801F5E18();
    Unk801F5EF0();
}

// Takes the ball from whoever holds it and, unless the game is over, moves the team that just
// batted to its dugout.
void cFielderAIPrivate::Unk801DDF04()
{
    if (mLivePlay->mBall->mAttachedPlayer != 0)
        mLivePlay->mBall->AttachToPlayer(0);
    if (fn_8006BE18(mLivePlay->mScene->mUnk6F8) == 0) {
        int side = mLivePlay->mScene->mUnk6F8->mRoster->mState.mBattingSide == 0;
        COORD3 dugout = fn_801837F4(mLivePlay->mScene->mUnk6B8, side);
        for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* player = mLivePlay->mScene->GetLineupPlayer(side, it.GetPosition());
            mLivePlay->mScene->AssignPlayerSlot(player, 13);
            player->SetPosition(dugout);
            player->SetModelNoPose(1);
        }
        mMode = 1;
    }
}

// In the throwing game, ends the play and puts all nine fielders back.
void cFielderAIPrivate::Unk801DE028()
{
    if (mLivePlay->mScene->IsGameCannon()) {
        mMode = 8;
        UpdateRunnerChecksForTransition();
        if (mLivePlay->mBall->mAttachedPlayer != 0)
            mLivePlay->mBall->AttachToPlayer(0);
        for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
            Unk801DDADC(fielder, true, 0);
        }
    }
}

// Gives the fielders their commands for this frame, unless the scene is between plays.
void cFielderAIPrivate::UpdateFielders()
{
    if (!mLivePlay->mScene->IsBetweenPlays()) {
        mFieldingDistanceCached = 0;
        ChooseCommands();
        PerformCommands();
    }
}

// Says whether the fielders are standing in place, so that no live ball or steal needs them.
bool cFielderAIPrivate::AreFieldersInPlace()
{
    bool inPlace = true;
    switch (mMode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 9:
        inPlace = true;
        break;
    case 7:
        if (mLivePlay->mAssignmentOptionsActive != 1
            && (mLivePlay->mScene->mUnk700->mRunnerAI->HasStealStarted() != 1
                || mLivePlay->mUnk70 != 0))
            inPlace = false;
        break;
    case 8:
        inPlace = false;
        break;
    }
    return inPlace;
}

// Whether a play at the base is worth making: the fielder is standing on it, or a runner is headed
// there and the fielder is within five feet of it.
bool cFielderAIPrivate::IsRunnerPlayAtBase(cPlayer* fielder, int base)
{
    if (fn_801BCA0C(mLivePlay->mScene->mUnk700->mUmpireAI, fielder) == base)
        return true;
    bool hasRunner = false;
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        BaseTaskRecord2C* runner = mLivePlay->mRunnerSelection.GetRunner(slot);
        if (runner->mUnk4 == base && runner->mPlayer != 0) {
            hasRunner = true;
            break;
        }
    }
    if (hasRunner == true) {
        const float range = 60.0f * 60.0f;
        float distance = FlatDistanceSquared(kBasePositions[base], fielder->mPosition);
        if (distance <= range)
            return true;
    }
    return false;
}

// Picks each fielder's next command for the current mode and keeps the set.
void cFielderAIPrivate::ChooseCommands()
{
    cFielderCommandSet commands;
    ResetCommands(&commands);
    switch (mMode) {
    case 1:
        ChooseBetweenPitchCommands(&commands, 0);
        break;
    case 2:
        ChooseBetweenPitchCommands(&commands, 1);
        break;
    case 9:
        ChooseGameCannonCommands();
        break;
    case 3:
        ChoosePitchReadyCommands(&commands);
        break;
    case 4:
        ChooseMode4Commands(&commands);
        break;
    case 5:
        ChooseWindupCommands(&commands);
        break;
    case 6:
        ChoosePitchCommands(&commands);
        break;
    case 7:
        ChooseLivePlayCommands(&commands);
        break;
    case 8:
        ChooseDeadBallCommands(&commands);
        break;
    }
    mCommands = commands;
}

// Builds the actions for a command and starts the fielder on them.
void cFielderAIPrivate::PerformCommand(cFielderCommand* command, cPlayer* fielder)
{
    cPlayerAction* action = CreateFielderAction(mLivePlay->mScene, fielder, command);
    if (action != 0)
        InstallOwnedAction(action);
}

// Starts every fielder on their chosen command. The pitcher is left alone while the pitcher's AI
// has control of them.
void cFielderAIPrivate::PerformCommands()
{
    ePositionSet set = mLivePlay->mScene->mUnk700->mPitcherAI->GetUnk18() ? POSITIONS_BEHIND_PITCHER
                                                                          : POSITIONS_FIELDERS;
    for (cPositionIterator it(mLivePlay->mScene, set); it.GetPosition() != cPositionIterator::END;
         ++it) {
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            PerformCommand(mCommands.Get(it.GetPosition()), fielder);
    }
}

// Empties the command of every fielder in the lineup.
void cFielderAIPrivate::ResetCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        commands->Get(it.GetPosition())->Reset();
}

// Sends the whole defense off the field at once.
void cFielderAIPrivate::SendFieldersToDugout()
{
    cFielderCommandSet commands;
    ResetCommands(&commands);
    ChooseDugoutCommands(&commands);
    SetCommands(commands);
    PerformCommands();
}

// Has every fielder leave for the dugout.
void cFielderAIPrivate::ChooseDugoutCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            RunToDugout(command, fielder);
    }
}

// Walks the fielders back to their spots. Before a pitch, the pitcher's AI takes over once the
// pitcher is back, and the ready mode starts once everybody is.
void cFielderAIPrivate::ChooseBetweenPitchCommands(cFielderCommandSet* commands, int beforePitch)
{
    ResetAssignments();
    bool inPlace = true;
    bool pitcherInPlace = true;
    mReadyStances.Reset();
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            fielder->cPlayerRunnerWatch::ResetSelection();
            fielder->mPos710 = fielder->mPosition;
            fielder->SetModelNoPose(0);
            bool atSpot = WaitForPitch(command, fielder) == 0;
            inPlace = (inPlace != 0) & (atSpot != 0);
            if (fielder->mInt460 == INFIELD_PITCHER)
                pitcherInPlace = atSpot;
        }
    }
    if (beforePitch == 1) {
        if (pitcherInPlace == true && !mLivePlay->mScene->mUnk700->mPitcherAI->GetUnk18())
            mLivePlay->mScene->mUnk700->mPitcherAI->SetUnk18();
        if (inPlace == true)
            mMode = 3;
    }
}

// Starts a fresh play in the throwing practice and has the cannon shoot when it has taken aim.
void cFielderAIPrivate::ChooseGameCannonCommands()
{
    ResetAssignments();
    mReadyStances.Reset();
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    cFielderGameCannon* cannon = mLivePlay->mScene->mGameCannon;
    if (cannon->IsAimed() == 1)
        cannon->FireIfAimed();
    mMode = 7;
}

// The check also passes for three outs when no live-play transition is active.
bool cFielderAIPrivate::CheckMode7LivePlayState()
{
    cLivePlayAI* play = mLivePlay;
    int code = play->mUnk30;
    if ((code >= 5 && code <= 7) || play->mUnk44 == 1)
        return true;
    return play->GetOutCount() > 2;
}

// Returns the extra value for the tracked slot, or -1 for any other slot.
int cFielderAIPrivate::GetTrackedFielderValue(int slot)
{
    int value = -1;
    if (slot == GetTrackedFielderSlot())
        value = mLivePlay->mUnk1C4;
    return value;
}

// Gives the slot selected by the live-play assignment.
int cFielderAIPrivate::GetTrackedFielderSlot()
{
    return mLivePlay->mTrackedFielderSlot;
}

// Gives the alternate assignment slot.
int cFielderAIPrivate::GetAlternateFielderSlot()
{
    return mLivePlay->mAlternateFielderSlot;
}

// Assigns the live-play tracking slot.
void cFielderAIPrivate::SetTrackedFielderSlot(int slot)
{
    mLivePlay->mTrackedFielderSlot = slot;
}

// Records the alternate live-play assignment.
void cFielderAIPrivate::SetAlternateFielderSlot(int slot)
{
    mLivePlay->mAlternateFielderSlot = slot;
}

// Releases the tracking slot when it still refers to this assignment.
void cFielderAIPrivate::ClearTrackedFielderSlot(int slot)
{
    if (slot == GetTrackedFielderSlot())
        SetTrackedFielderSlot(-1);
}

// Releases the alternate slot when it still refers to this assignment.
void cFielderAIPrivate::ClearAlternateFielderSlot(int slot)
{
    if (slot == GetAlternateFielderSlot())
        SetAlternateFielderSlot(-1);
}

// Reads the separate assignment slot checked by the defensive decision routines.
int cFielderAIPrivate::GetAdditionalFielderSlot()
{
    return mLivePlay->mUnk1CC;
}

// Updates the separate assignment slot.
void cFielderAIPrivate::SetAdditionalFielderSlot(int slot)
{
    mLivePlay->mUnk1CC = slot;
}

// Clears the separate assignment slot if it still matches the one supplied.
void cFielderAIPrivate::ClearAdditionalFielderSlot(int slot)
{
    if (slot == GetAdditionalFielderSlot())
        SetAdditionalFielderSlot(-1);
}

// Writes the value recorded alongside the slot at +0x1CC.
void cFielderAIPrivate::SetAdditionalFielderValue(int value)
{
    mLivePlay->mUnk1D0 = value;
}

// Both live-play flags must have the value 1.
bool cFielderAIPrivate::HasBothLivePlayFlags()
{
    bool ready = false;
    if (mLivePlay->mUnk54 == 1)
        ready = mLivePlay->mUnk5C == 1;
    return ready;
}

// Records the value that the tracked-slot query returns.
void cFielderAIPrivate::SetTrackedFielderValue(int value)
{
    mLivePlay->mUnk1C4 = value;
}

// Records the word supplied by the alternate assignment calculation.
void cFielderAIPrivate::SetAlternateFielderValue(int value)
{
    mLivePlay->mUnk1C0 = value;
}

// Has the fielders wait in place once the pitcher is ready, and gives the pitcher the ball.
void cFielderAIPrivate::ChoosePitchReadyCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            WaitForPitch(command, fielder);
    }
    if (fn_801A6DB8(mLivePlay->mScene)->mUnk4 == 1) {
        cBallActor* ball = mLivePlay->mScene->mBall;
        cPlayer* pitcher = mLivePlay->mScene->GetLineupPlayer(4, INFIELD_PITCHER);
        if (ball->mAttachedPlayer != pitcher) {
            ball->SetPosition(pitcher->mPosition);
            ball->AttachToPlayer(pitcher);
            mLivePlay->mScene->mUnk700->mFielderAI->ForgetRecentFielders();
        }
        fn_801E0BE0(this);
    }
    mLivePlay->mScene->mUnk700->mPitcherAI->SetUnk18();
}

// Has the fielders get set while the pitcher winds up. The release starts the pitch mode.
void cFielderAIPrivate::ChooseWindupCommands(cFielderCommandSet* commands)
{
    bool released = mLivePlay->mScene->mBall->mUnk38C == 2;
    if (released == true) {
        mMode = 6;
        ResetAssignments();
        mPitchPending = released;
        mPitchCatchPoint = gZeroCoord3;
        mPitchCatchTime = -99.0f;
        mUnk78C = 0;
    }
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_BEHIND_PITCHER);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            WaitForRelease(command, fielder);
    }
    fn_801E0F00(this, commands);
    fn_801E11C8(this, commands);
}

// Has the catcher receive the pitch while the other fielders hold their ready stance.
void cFielderAIPrivate::ChoosePitchCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_BEHIND_PITCHER);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            if (it.GetPosition() == INFIELD_CATCHER)
                fn_801DF7A0(this, command, fielder);
            else
                HoldReadyStance(command, fielder);
        }
    }
    fn_801E0F00(this, commands);
    fn_801E11C8(this, commands);
}

// Lets the live play decide what the fielders do, in the modes that play balls out.
void cFielderAIPrivate::ChooseLivePlayCommands(cFielderCommandSet* commands)
{
    if (fn_801A6DB8(mLivePlay->mScene)->mUnk4 == 1) {
        ResetFielderPickups();
        if (mLivePlay->mScene->mUnk700->mUmpireAI->IsBallCallTimerExpired() == 1)
            UpdateRunnerChecksForTransition();
        fn_801E9EE8(this, commands);
    }
}

// Ends the play: the fielders leave after the third out and otherwise go back to their spots.
void cFielderAIPrivate::ChooseDeadBallCommands(cFielderCommandSet* commands)
{
    mReadyStances.Reset();
    ResetFielderPickups();
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            if (mLivePlay->GetOutCount() > 2)
                RunToDugout(command, fielder);
            else
                fn_801DFFEC(this, command, fielder);
        }
    }
}

// Counts down mode 4 while the fielders return to their spots, and starts the ready mode once all
// of them are in place.
void cFielderAIPrivate::ChooseMode4Commands(cFielderCommandSet* commands)
{
    bool inPlace = true;
    mReadyStances.Reset();
    ResetFielderPickups();
    if (mMode4Countdown > 0.0f)
        mMode4Countdown -= 1.0f / 60.0f;
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        fielder->mPos710 = fielder->mPosition;
        int atSpot;
        if (it.GetPosition() == INFIELD_PITCHER)
            atSpot = FaceHome(command, fielder);
        else
            atSpot = ReturnToSpot(command, fielder);
        inPlace = (inPlace != 0) & (atSpot != 0);
    }
    if (inPlace == true)
        mMode = 3;
}

// Sends the fielder to their spot in the current alignment.
void cFielderAIPrivate::MoveToSpot(cFielderCommand* command, cPlayer* fielder, int spotMode)
{
    FielderSpot spot = GetSpot(fielder->mInt460, spotMode);
    COORD3 facing = GetFacing(fielder, spot.Coords, spot.mUnkC);
    command->mCode = 2;
    command->mDestination = spot.Coords;
    command->SetDirection(facing);
}

// Sends the fielder off to the dugout: at a walk after the game, a jog from the infield, and a run
// from more than 140 feet out.
void cFielderAIPrivate::RunToDugout(cFielderCommand* command, cPlayer* fielder)
{
    int pace = 1;
    COORD3 dugout = fn_801837F4(mLivePlay->mScene->mUnk6B8, fielder->mInt708);
    if (fn_8006BE18(mLivePlay->mScene->mUnk6F8) == 1)
        pace = 0;
    else if (FlatLengthSquared(Flatten(fielder->GetPosition())) > 1680.0f * 1680.0f)
        pace = 2;
    else if (fielder->mInt460 == INFIELD_PITCHER
             && FlatLengthSquared(Flatten(fielder->GetPosition())) < gRubberDistance * gRubberDistance)
        pace = 0;
    command->mCode = 38;
    command->mDestination = dugout;
    command->mUnk0C = pace;
}

// Walks the fielder back to their spot between pitches, or keeps the last command while it still
// leads there. Returns the fielder's spot state.
int cFielderAIPrivate::WaitForPitch(cFielderCommand* command, cPlayer* fielder)
{
    FielderSpot spot = GetSpot(fielder->mInt460, 1);
    int state = GetSpotState(fielder, spot.Coords);
    bool keepsCommand = false;
    if (state != 0) {
        cFielderCommand* last = mCommands.Get(fielder->mInt460);
        if (last->mCode == 2) {
            const float tolerance = 6.0f * 6.0f;
            float distance = FlatLengthSquared(Subtract(last->GetDestination(), spot.Coords));
            if (distance < tolerance) {
                COORD3 lastFacing = last->GetDirection();
                COORD3 facing = GetFacing(fielder, spot.Coords, spot.mUnkC);
                float alignment = DotProduct(lastFacing, facing);
                keepsCommand = alignment > 0.99f;
            }
        }
    }
    if (keepsCommand == true || fn_801A6DB8(mLivePlay->mScene)->mUnk80) {
        *command = *mCommands.Get(fielder->mInt460);
    } else if (state == 2) {
        command->mCode = 9;
        command->mDestination = spot.Coords;
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        command->mUnk18 = 11;
        if (fielder->mInt460 == INFIELD_PITCHER) {
            command->mUnk08 = 1;
            command->mUnk0C = 1;
        } else {
            command->mUnk08 = 3;
            command->mUnk0C = 3;
        }
    } else {
        command->mCode = 6;
        command->mUnk0C = 2;
        command->mDestination = spot.Coords;
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        if (fielder->mInt460 != INFIELD_PITCHER && state == 0 && spot.mUnkC == 0)
            mReadyStances.RollReady(fielder->mInt460, 1);
    }
    return state;
}

// Gets the fielder set during the windup: they face home from where they stand once the pitch is on
// its way, and otherwise hurry to their spot.
void cFielderAIPrivate::WaitForRelease(cFielderCommand* command, cPlayer* fielder)
{
    if (mLivePlay->mScene->mUnk700->mPitcherAI->mDelivery.mUnk2C) {
        command->mCode = 4;
        command->mUnk0C = 3;
        command->SetDirection(GetFacing(fielder, Flatten(fielder->GetPosition()), 0));
        mReadyStances.RollReady(fielder->mInt460, 0);
    } else {
        FielderSpot spot = GetSpot(fielder->mInt460, 2);
        if (IsNearSpot(fielder, spot.Coords) == 1) {
            command->mCode = 4;
            command->mUnk0C = 3;
            command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
            if (spot.mUnkC == 0)
                mReadyStances.RollReady(fielder->mInt460, 0);
        } else {
            command->mCode = 8;
            command->mDestination = spot.Coords;
            command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        }
    }
}

// Keeps the fielder where they are, facing home, with a chance of settling into the ready stance.
void cFielderAIPrivate::HoldReadyStance(cFielderCommand* command, cPlayer* fielder)
{
    command->mCode = 4;
    command->mUnk0C = 3;
    command->SetDirection(GetFacing(fielder, fielder->mPosition, 0));
    mReadyStances.RollReady(fielder->mInt460, 0);
}

// Turns the fielder toward home plate. Always reports them in place.
int cFielderAIPrivate::FaceHome(cFielderCommand* command, cPlayer* fielder)
{
    command->mCode = 3;
    command->SetDirection(GetFacing(fielder, fielder->mPosition, 0));
    return 1;
}

// Moves the fielder back to their spot in mode 4, hurrying once its countdown has run out. Returns
// whether they are there.
int cFielderAIPrivate::ReturnToSpot(cFielderCommand* command, cPlayer* fielder)
{
    int atSpot = 1;
    FielderSpot spot = GetSpot(fielder->mInt460, 1);
    if (IsNearSpot(fielder, spot.Coords) == 1) {
        command->mCode = 3;
        command->mUnk0C = 2;
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
    } else {
        atSpot = 0;
        if (mMode4Countdown > 0.0f)
            command->mCode = 7;
        else
            command->mCode = 2;
        command->mDestination = spot.Coords;
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
    }
    return atSpot;
}

// Tells how close the fielder is to being set on a spot: 0 standing there, 1 there but still
// moving, 2 not there yet.
int cFielderAIPrivate::GetSpotState(cPlayer* fielder, const COORD3& spot)
{
    int state = 2;
    if (IsNearSpot(fielder, spot) == 1) {
        state = 1;
        if (IsAnimationCode3_4_7Or16(fielder, 0)) {
            cActionGoalUnk2* goal = GetStandGoal(fielder->GetFirstAction());
            bool settled = false;
            if (goal != 0)
                settled = !goal->IsUnk4CSet();
            if (settled == true)
                state = 0;
        }
    }
    return state;
}

// Whether the fielder is close enough to the spot to stop: a foot for the pitcher, two feet for a
// fielder on the move and four feet for one who is standing.
bool cFielderAIPrivate::IsNearSpot(cPlayer* fielder, const COORD3& spot)
{
    float distance = LengthSquared(Subtract(Flatten(fielder->GetPosition()), spot));
    if (fielder->mInt460 == INFIELD_PITCHER)
        return distance < 12.0f * 12.0f;
    if (!IsAnimationCode3_4_7Or16(fielder, 0))
        return distance < 24.0f * 24.0f;
    if (mLivePlay->mScene->mUnk700->mFielderAI->GetMode() == 2 && distance >= 48.0f * 48.0f) {
        cPlayerAction* first = fielder->GetFirstAction();
        cPlayerAction* actions = fielder->mActions;
        if (first != 0 && actions != 0 && actions->mSkip != 0 && first->mKind == 2)
            return true;
    }
    return distance < 48.0f * 48.0f;
}

// The way a fielder at a point should face: toward home, or toward the rubber for target 1. The
// pitcher faces along the pitch.
COORD3 cFielderAIPrivate::GetFacing(cPlayer* fielder, const COORD3& point, int target)
{
    COORD3 facing = gNoCoords;
    if (fielder->mInt460 == INFIELD_PITCHER) {
        facing = mLivePlay->mScene->mUnk700->mPitcherAI->GetPitchDirection();
    } else {
        switch (target) {
        case 0:
            facing = Subtract(gZeroCoord3, point);
            break;
        case 1:
            facing = Subtract(kMoundPosition, point);
            break;
        }
    }
    return facing;
}

// Clears the pickup each fielder was making.
void cFielderAIPrivate::ResetFielderPickups()
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            fn_8024A678(fielder);
    }
}

// Shakes the controller when a pitch reaches the catcher's glove, harder for a faster pitch.
void cFielderAIPrivate::RumbleForCatch(int controller, float speed)
{
    if (controller != -1) {
        float strength = speed * 0.01f;
        strength = strength > 1.0f ? 1.0f : strength < 0.5f ? 0.5f : strength;
        fn_802D7B88(controller, strength, 1, 8);
    }
}

// Commands 0, 1, 18 and 19 give the fielder nothing to do.
cPlayerAction* NoFielderAction(cScene*, cPlayer*, cFielderCommand*)
{
    return 0;
}

// Command 2: puts the fielder at the destination at once and has them stand there.
cPlayerAction* PlaceFielderAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    if (command->mHasDirection == 1) {
        float heading = GetHeading(command->GetDirection());
        fn_80299B98(fielder, command->GetDestination(), &heading);
    } else {
        fn_80299B98(fielder, command->GetDestination(), 0);
    }

    cPlayerAction* action = fielder->TakePooledActions(1);
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, command->GetDestination()));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return action;
}

// Command 3: the fielder stands where they are.
cPlayerAction* HoldFielderAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action = fielder->TakePooledActions(1);
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return action;
}

// Command 4: the fielder turns on the spot in the command's move mode, or mode 20 without one.
cPlayerAction* TurnFielderAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    int mode = 20;
    if (command->mMoveMode)
        mode = command->mMoveMode;
    move->SetMode(mode);
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Commands 5, 38 and 46: the fielder goes to the destination with movement goal 4, then stands.
cPlayerAction* RunFielderAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMovementGoal4* move = first->StartMovement4();
    move->SetDestination(command->GetDestination());
    if (command->mArrivalTime > 0.0f)
        move->SetUnk4C(command->mArrivalTime);
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 6: the fielder goes to the destination by the arrival time, then stands.
cPlayerAction* MoveFielderAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    if (command->mArrivalTime > 0.0f)
        move->SetUnk70(command->mArrivalTime);
    if (command->mHasDirection == 1)
        fn_8027A898(move, command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 7: as command 9, but the move has its own fixed setup values.
cPlayerAction* MoveFielderAction7(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(2);
    first->SetUnk34(1);
    first->SetUnk40(4);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 8: moves the fielder to the destination in mode 20 with fixed setup values.
cPlayerAction* MoveFielderAction8(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetMode(20);
    fn_8027A898(move, command->GetDirection());
    move->SetFlags13And14();
    first->SetUnk38(2);
    first->SetUnk34(2);
    first->SetUnk40(10);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 9: moves the fielder to the destination facing the command's direction, then stands.
cPlayerAction* MoveFielderAction9(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 10: sends the player back to the pitcher's rubber, facing home.
cPlayerAction* ReturnToRubberAction(cScene*, cPlayer* fielder, cFielderCommand*)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    first->StartMovement4()->SetDestination(kMoundPosition)->SetDirection(kMoundToHome);
    first->SetUnk38(1);
    first->SetUnk34(1);
    first->SetUnk40(10);

    cPlayerAction* action = first->mNext;
    fn_8027A898(fn_80287DB8(action->StartStand(), 8), kMoundToHome);
    action->SetUnk38(1);
    action->SetUnk34(1);
    return first;
}

// Command 11: sends the fielder to cover a base. For plays 2 and 3 they wait there reaching for
// the ball, and the move ends 0.4 seconds before it arrives; for the others, 0.3 seconds before.
cPlayerAction* CoverBaseAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cPlayerAction* action;
    if (command->GetUnk24() == 3 || command->GetUnk24() == 2) {
        cMoveGoal* move = first->StartMove();
        fn_8027A898(move->SetDestination(command->GetDestination())->SetMode3(),
                    command->GetDirection());
        if (command->mTime > 0.0f) {
            float time = command->mTime - 0.4f;
            move->SetUnk70WithFlag19(time);
        }
        first->SetUnk38(command->mUnk0C);
        first->SetUnk34(command->mUnk08);
        first->SetUnk40(command->mUnk18);

        action = first->mNext;
        cActionGoalUnk2* goal = action->StartStand();
        fn_8027A898(fn_80287DB8(goal, 7), command->GetDirection());
        goal->Unk80287E0C(command->mBase, command->GetDestination());
        action->SetUnk38(command->mUnk0C);
        action->SetUnk34(command->mUnk08);
        action->SetUnk40(command->mUnk18);
    } else {
        cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
        if (command->mBase != -1)
            move->SetMode1();
        if (command->mHasDirection == 1)
            fn_8027A898(move, command->GetDirection());
        if (command->mTime > 0.0f) {
            float time = command->mTime - 0.3f;
            move->SetUnk70WithFlag19(time);
        }
        first->SetUnk38(command->mUnk0C);
        first->SetUnk34(command->mUnk08);
        first->SetUnk40(command->mUnk18);

        action = first->mNext;
        cActionGoalUnk2* goal = action->StartStand();
        fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
        if (command->mHasDirection == 1)
            fn_8027A898(goal, command->GetDirection());
        action->SetUnk38(3);
        action->SetUnk34(command->mUnk08);
        action->SetUnk40(command->mUnk18);
    }
    return first;
}

// Command 12: turns the fielder toward the ball and keeps them facing it.
cPlayerAction* FaceBallAction12(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    const COORD3& position = fielder->mPosition;
    COORD3 direction = Subtract(scene->mBall->mPosition, position);
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    fn_8027A898(move, direction);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, 1);
    fn_8027A898(goal, direction);
    action->SetUnk38(4);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 13: turns the fielder toward the ball and keeps them facing it.
cPlayerAction* FaceBallAction13(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    const COORD3& position = fielder->mPosition;
    COORD3 direction = Subtract(scene->mBall->mPosition, position);
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    fn_8027A898(move, direction);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, 1);
    fn_8027A898(goal, direction);
    action->SetUnk38(4);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 14: catches the ball as it is moving at the catch time, with the animation picked by the
// play.
cPlayerAction* CatchBallAction14(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    int flag12 = 0;
    COORD3 velocity =
        scene->mBall->Unk80189618(command->mTime - scene->mFrameCount * (1.0f / 60.0f));
    cCatchGoal* catchGoal = action->StartCatch();
    catchGoal->SetDestination(command->GetCatchPoint());
    fn_8027DD54(catchGoal, command->mTime);
    fn_8027DB38(catchGoal, command->GetDirection(), velocity);
    int animation = 0;
    switch (command->GetUnk24()) {
    case 11:
        animation = 2;
        break;
    case 12:
        animation = 3;
        flag12 = 1;
        break;
    case 13:
        animation = 2;
        flag12 = 1;
        break;
    case 14:
        animation = 4;
        break;
    case 15:
        animation = 5;
        break;
    case 16:
        animation = 7;
        flag12 = 1;
        break;
    case 17:
        animation = 6;
        break;
    }
    catchGoal->SelectAnimation(animation);
    if (flag12)
        catchGoal->EnableFlag12();
    action->SetUnk38(3);
    action->SetUnk34(3);
    action->SetUnk40(9);

    action = action->mNext;
    fn_80287DB8(action->StartStand(), 13);
    return first;
}

// Command 15: catches the ball at the catch point.
cPlayerAction* CatchBallAction15(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    int flag18 = command->GetUnk88() == 7;
    cCatchGoal* catchGoal = fn_8027DD54(first->StartCatch(), command->mTime)->SetDestination(point);
    if (command->mHasDirection == 1)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    if (flag18 == 1)
        catchGoal->EnableFlag18();
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Commands 16 and 17: catches the ball at the catch point with the command's catch options.
cPlayerAction* CatchBallAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal = first->StartCatch();
    fn_8027DD54(catchGoal, command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection == 1)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    if (command->GetUnk88() == 9)
        catchGoal->Unk8027DF1C(command->mUnk94);
    catchGoal->SetFlag23(command->GetUnk24() == 20);
    catchGoal->SetFlag16(command->mUnk8C);
    catchGoal->SetFlag15(command->mUnk90);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(action->mOwner, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 20: catches the ball with the two extra points that set catch flag 19.
cPlayerAction* CatchBallAction20(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 firstPoint = command->GetUnk4C();
    COORD3 secondPoint = command->GetUnk58();
    cCatchGoal* catchGoal = first->StartCatch();
    fn_8027DD54(catchGoal, command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    catchGoal->Unk8027DE88(firstPoint, secondPoint);
    catchGoal->SetFlag23(command->GetUnk24() == 20);
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);
    if (command->mHasDirection)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal =
        fn_80287DB8(action->StartStand(), fn_801DCC1C(action->mOwner, gNoCoords));
    if (command->mHasDirection)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 21: catches the ball with the two extra points that set catch flag 20.
cPlayerAction* CatchBallAction21(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 firstPoint = command->GetUnk4C();
    COORD3 secondPoint = command->GetUnk58();
    cCatchGoal* catchGoal = first->StartCatch();
    fn_8027DD54(catchGoal, command->mTime)->SetDestination(command->GetCatchPoint())
        ->Unk8027DE3C(firstPoint, secondPoint);
    if (command->mHasDirection == 1)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal =
        fn_80287DB8(action->StartStand(), fn_801DCC1C(action->mOwner, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 22: moves the fielder to the destination by the arrival time and leaves the movement
// allowance alone.
cPlayerAction* MoveFielderAction22(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
    if (command->mHasDirection == 1)
        fn_8027A898(move, command->GetDirection());
    if (command->mArrivalTime > 0.0f)
        move->SetUnk70WithFlag19(command->mArrivalTime);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    return first;
}

// Command 23: catches the ball at the catch point with catch flag 12 set.
cPlayerAction* CatchBallAction23(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    COORD3 point = command->GetCatchPoint();
    cPlayerAction* first = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal =
        fn_8027DD54(first->StartCatch(), command->mTime)->SetDestination(point)->EnableFlag12();
    if (command->mHasDirection)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 25: throws to another player, who starts to watch for the ball. For values 1 and 2 the
// throw also knows the runner from first.
cPlayerAction* ThrowToPlayerAction(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    cActionGoalUnk5* throwGoal = action->StartThrow();
    throwGoal->SetDestination(point);
    throwGoal->SelectAnimation(command->mAnimation);
    fn_8027A898(throwGoal, command->GetDirection());
    if (command->GetUnk88() == 1 || command->GetUnk88() == 2)
        throwGoal->SetTargetPlayer(scene->GetPlayer(10));
    if (command->GetUnk88() != 4) {
        cPlayer* target = command->mTargetPlayer;
        fielder->Unk8024D178(target);
        fielder->mInt8F0 = 2;
        target->Unk8024D1A4(point);
    }

    action = action->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    return first;
}

// Command 26: throws to a point on the field.
cPlayerAction* ThrowToPointAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    cActionGoalUnk5* throwGoal = first->StartThrow();
    throwGoal->SetDestination(point);
    throwGoal->SelectAnimation(command->mAnimation);
    fn_8027A898(throwGoal, command->GetDirection());
    fielder->mInt8F0 = 2;
    fielder->mPos91C = point;

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    return first;
}

// Command 27: makes a play at a base. The fielder runs to the base unless the play is 1, 4 or 7,
// then takes the ball. After play 7 they step onto the bag.
cPlayerAction* PlayAtBaseAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    int returnToBase = command->GetUnk24() == 7;
    int inPlace = command->GetUnk24() == 1 || command->GetUnk24() == 4;
    int flag18 = command->GetUnk24() == 8;

    cPlayerAction* action;
    cPlayerAction* first;
    if (inPlace == 1)
        first = action = fielder->TakePooledActions(2);
    else
        first = action = fielder->TakePooledActions(3);
    if (!returnToBase && !inPlace) {
        cMoveGoal* move = action->StartMove();
        move->SetDestination(command->GetDestination());
        fn_8027A898(move, command->GetDirection());
        move->SetUnk38(command->mUnk0C);
        move->SetUnk34(command->mUnk08);
        float lead = 0.0f;
        float extraLead = 0.0f;
        float stretchLead = 0.4f;
        float baseLead = 0.3f;
        float playLead8 = 0.5f;
        float playExtraLead8 = 0.5f;
        if (command->GetUnk24() == 3 || command->GetUnk24() == 2) {
            lead = stretchLead;
            extraLead = 0.4f;
            move->SetMode3();
        } else if (command->GetUnk24() == 8) {
            lead = playLead8;
            extraLead = playExtraLead8;
            move->SetMode1();
        } else {
            lead = baseLead;
            extraLead = 0.3f;
            move->SetMode1();
        }
        move->SetUnk70(command->mTime - (lead + extraLead));
        action = action->mNext;
    }

    cCatchGoal* catchGoal = action->StartCatch();
    cBasePlaySetup setup;
    setup.mUnk20 = command->GetUnk24();
    setup.mUnk28 = command->mUnkA0;
    setup.mUnk2C = command->mUnkA4;
    setup.mUnk24 = command->mUnk9C;
    setup.mHeading = GetHeading(command->GetDirection());
    setup.mBasePoint = command->GetDestination();
    setup.mUnk10 = gNoCoords;
    fn_802859A4(catchGoal, &setup);
    if (command->GetUnk24() == 3 || command->GetUnk24() == 2)
        catchGoal->SetUnkA0(command->mBase);
    else if (flag18 == 1)
        catchGoal->EnableFlag18();
    fn_8027DD54(catchGoal, command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);

    action = action->mNext;
    if (returnToBase == 1) {
        cMoveGoal* move = action->StartMove();
        move->SetDestination(kBasePositions[command->mBase]);
        action = action->mNext;
    }
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 24: stands the fielder in pose 12.
cPlayerAction* PoseFielderAction(cScene*, cPlayer* fielder, cFielderCommand*)
{
    cPlayerAction* action = fielder->TakePooledActions(1);
    fn_80287DB8(action->StartStand(), 12);
    return action;
}

// Command 28: plays a throw animation with no target.
cPlayerAction* ThrowAnimationAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cActionGoalUnk5* throwGoal = first->StartThrow();
    throwGoal->SelectAnimation(command->mAnimation);
    throwGoal->SetUnk60(1);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    return first;
}

// Command 29: sends the fielder to a base, then has them catch the ball there. The play picks how
// the catch uses the base.
cPlayerAction* MoveAndCatchAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(3);
    cMoveGoal* move = action->StartMove()->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    if (command->mTime > 0.0f) {
        float time = command->mTime - 0.4f;
        move->SetUnk70WithFlag19(time);
    }
    if (command->GetUnk24() == 3 || command->GetUnk24() == 2)
        move->SetMode3();
    else
        move->SetMode1();
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(4);

    action = action->mNext;
    cCatchGoal* catchGoal = action->StartCatch();
    fn_8027DD54(catchGoal, command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    fn_8027DB38(catchGoal, command->GetDirection(), gZeroCoord3);
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    int base = command->mBase;
    switch (command->GetUnk24()) {
    case 1:
        break;
    case 4:
    case 5:
        catchGoal->Unk8027DF88(base);
        break;
    case 3:
        catchGoal->Unk8027DFBC(base, command->GetDestination());
        break;
    case 2:
        catchGoal->Unk8027E01C(base, command->GetDestination());
        break;
    }
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);

    action = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 30: moves the fielder toward another player, then keeps pace with that player.
cPlayerAction* MeetPlayerAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(3);
    COORD3 destination = command->GetDestination();
    COORD3 direction = Subtract(command->mTargetPlayer->mPosition, destination);
    fn_8027A898(first->StartMove()
                    ->SetDestination(destination)
                    ->SetUnk78(command->mTargetPlayer)
                    ->SetMode(20),
                direction);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(6);

    cPlayerAction* action = first->mNext;
    fn_80298F30(action->StartPlayerMove(), destination)
        ->SetDirection(direction)
        ->SetAlternatePlayer(command->mTargetPlayer, 0);
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(6);

    cPlayerAction* last = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(last->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    last->SetUnk38(command->mUnk0C);
    last->SetUnk34(command->mUnk08);
    last->SetUnk40(command->mUnk18);
    if (command->mHasDirection)
        fn_8027A898(goal, command->GetDirection());
    return first;
}

// Command 31: the fielder follows another player, then stands.
cPlayerAction* FollowPlayerAction(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cActionGoal13* follow = first->StartPlayerMove();
    follow->SetAlternatePlayer(command->mTargetPlayer, 1);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(6);

    cPlayerAction* action = first->mNext;
    fn_8027A898(fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords)),
                command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 32: runs the fielder to a base. Without a direction they end up facing the rubber.
cPlayerAction* RunToBaseAction32(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    fielder->cPlayerPart58C::mInt30 = command->mBase;
    cMoveGoal* move = action->StartMove();
    move->SetBase(command->mBase)->SetMode2();
    if (command->mHasDirection == 1)
        fn_8027A898(move, command->GetDirection());
    if (command->mMoveMode == 23)
        move->SetMode23();
    else if (command->mMoveMode == 22)
        move->SetMode22();
    else
        move->SetMode2();
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(6);

    action = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1) {
        fn_8027A898(goal, command->GetDirection());
    } else {
        COORD3 direction = Subtract(kMoundPosition, GetBasePosition(command->mBase));
        fn_8027A898(goal, direction);
    }
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 33: sends the fielder to a spot to wait for the ball, facing where it will come from.
cPlayerAction* AwaitBallAction(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    COORD3 direction = command->GetDirection();
    COORD3 ballPoint = gZeroCoord3;
    if (fn_801E1758(scene, fielder, command, &ballPoint) == 1)
        direction = Subtract(ballPoint, command->GetDestination());

    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    int hasPoint = 0;
    int stretch;
    int key;
    if (command->GetUnk24() == 2 || command->GetUnk24() == 3) {
        stretch = 1;
        key = 7;
        hasPoint = 1;
    } else {
        stretch = 0;
        key = fn_801DCC1C(fielder, gNoCoords);
    }
    cMoveGoal* move = action->StartMove();
    move->SetDestination(command->GetDestination());
    if (stretch == 1)
        move->SetMode3();
    else
        move->SetMode1();
    fn_8027A898(move, direction);
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(11);

    action = action->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, key);
    if (hasPoint == 1)
        goal->Unk80287E0C(command->mBase, command->GetDestination());
    else
        goal->SetUnk50(command->mBase);
    fn_8027A898(goal, direction);
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 34: as command 6, with the direction set before the arrival time.
cPlayerAction* MoveFielderAction34(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
    if (command->mHasDirection == 1)
        fn_8027A898(move, command->GetDirection());
    if (command->mArrivalTime > 0.0f)
        move->SetUnk70(command->mArrivalTime);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 35: moves the fielder to the destination and leaves them in pose 1.
cPlayerAction* MoveFielderAction35(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, 1);
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 36: moves the fielder to the destination and leaves them in pose 1.
cPlayerAction* MoveFielderAction36(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, 1);
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 37: moves the fielder to the destination with fixed setup values.
cPlayerAction* MoveFielderAction37(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    fn_8027A898(move, command->GetDirection());
    first->SetUnk38(2);
    first->SetUnk34(2);
    first->SetUnk40(10);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 39: a controlled fielder goes for the ball, by a point for setup value 6 and by a
// direction for the others.
cPlayerAction* PickUpBallAction39(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    COORD3 position = fielder->mPosition;
    if (command->mUnk18 == 6) {
        cUserPickupBallGoal* pickup = action->StartPickup()->SetRunSpeedScale(command->mRunSpeed);
        pickup->StoreDestination(command->GetDestination());
    } else {
        COORD3 direction = Subtract(command->GetDestination(), position);
        action->StartPickup()->SetHeading(direction)->SetRunSpeedScale(command->mRunSpeed);
    }
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);

    action = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 40: moves the fielder to a spot and records the base it belongs to.
cPlayerAction* MoveToBaseAction40(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    fielder->cPlayerPart58C::mInt30 = command->mBase;
    first->StartMove()->SetDestination(command->GetDestination());
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(6);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 41: catches the ball at the catch point. A faster fielder gets a different setup value.
cPlayerAction* CatchBallAction41(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal =
        fn_8027DD54(action->StartCatch(), command->mTime)->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    if (command->mRunSpeed > 0.5f)
        action->SetUnk38(4);
    else
        action->SetUnk38(3);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);

    action = action->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(action->mOwner, gNoCoords));
    return first;
}

// Command 42: a controlled fielder goes for the ball. The pickup flag is passed on only while
// nobody holds the ball.
cPlayerAction* PickUpBallAction42(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cBallActor* ball = scene->mBall;
    COORD3 position = fielder->mPosition;
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cUserPickupBallGoal* pickup = action->StartPickup();
    pickup->SetHeading(Subtract(command->GetDestination(), position));
    pickup->SetRunSpeedScale(command->mRunSpeed);
    if (!ball->mAttachedPlayer)
        pickup->SetFlag23(command->mUnk84);
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);

    action = action->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    return first;
}

// Command 43: plays catch animation 14, at the catch point when there is a catch time.
cPlayerAction* CatchBallAction43(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal = action->StartCatch()->SelectAnimation(14);
    if (command->mTime > 0.0f)
        fn_8027DD54(catchGoal, command->mTime)->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection == 1)
        fn_8027DB38(catchGoal, command->GetDirection(), command->GetVelocity());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);

    action = action->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(action->mOwner, gNoCoords));
    return first;
}

// Command 44: runs the fielder to a base in the command's move mode.
cPlayerAction* RunToBaseAction44(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    fielder->cPlayerPart58C::mInt30 = command->mBase;
    cMoveGoal* move = action->StartMove();
    move->SetBase(command->mBase);
    move->SetMode2();
    move->SetUnk38(command->mUnk0C);
    move->SetUnk34(command->mUnk08);
    move->SetUnk40(6);
    if (command->mHasDirection == 1)
        fn_8027A898(move, command->GetDirection());
    if (command->mMoveMode == 22)
        move->SetMode22();
    else if (command->mMoveMode == 23)
        move->SetMode23();

    action = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), fn_801DCC1C(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        fn_8027A898(goal, command->GetDirection());
    action->SetUnk38(command->mUnk0C);
    action->SetUnk34(command->mUnk08);
    action->SetUnk40(command->mUnk18);
    return first;
}

// Command 45: a controlled fielder goes for the ball in the command's pickup mode.
cPlayerAction* PickUpBallAction45(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 position = fielder->mPosition;
    COORD3 destination = command->GetDestination();
    float runSpeed = command->mRunSpeed;
    COORD3 direction = Subtract(destination, position);
    first->StartPickup()
        ->SetHeading(direction)
        ->SetRunSpeedScale(runSpeed)
        ->SetUnk60(command->mPickupMode);
    first->SetUnk38(command->mUnk0C);
    first->SetUnk34(command->mUnk08);
    first->SetUnk40(command->mUnk18);

    cPlayerAction* action = first->mNext;
    cActionGoalUnk2* goal = action->StartStand();
    fn_80287DB8(goal, fn_801DCC1C(fielder, gNoCoords));
    return first;
}

// Command 47: starts animation goal 16, then stands.
cPlayerAction* StartGoal16Action(cScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cActionGoal16* goal = action->StartGoal16();
    if (command->mUnkA8 == 1)
        goal->SetUnk48(8);
    else
        goal->SetUnk48(9);

    action = action->mNext;
    action->StartStand();
    return first;
}

// Builds the actions for one command code.
typedef cPlayerAction* (*FielderActionCreator)(cScene* scene, cPlayer* fielder,
                                               cFielderCommand* command);

// The creators by command code.
static FielderActionCreator sFielderActionCreators[] = {
    NoFielderAction,      // 0
    NoFielderAction,      // 1
    PlaceFielderAction,   // 2
    HoldFielderAction,    // 3
    TurnFielderAction,    // 4
    RunFielderAction,     // 5
    MoveFielderAction,    // 6
    MoveFielderAction7,   // 7
    MoveFielderAction8,   // 8
    MoveFielderAction9,   // 9
    ReturnToRubberAction, // 10
    CoverBaseAction,      // 11
    FaceBallAction12,     // 12
    FaceBallAction13,     // 13
    CatchBallAction14,    // 14
    CatchBallAction15,    // 15
    CatchBallAction,      // 16
    CatchBallAction,      // 17
    NoFielderAction,      // 18
    NoFielderAction,      // 19
    CatchBallAction20,    // 20
    CatchBallAction21,    // 21
    MoveFielderAction22,  // 22
    CatchBallAction23,    // 23
    PoseFielderAction,    // 24
    ThrowToPlayerAction,  // 25
    ThrowToPointAction,   // 26
    PlayAtBaseAction,     // 27
    ThrowAnimationAction, // 28
    MoveAndCatchAction,   // 29
    MeetPlayerAction,     // 30
    FollowPlayerAction,   // 31
    RunToBaseAction32,    // 32
    AwaitBallAction,      // 33
    MoveFielderAction34,  // 34
    MoveFielderAction35,  // 35
    MoveFielderAction36,  // 36
    MoveFielderAction37,  // 37
    RunFielderAction,     // 38
    PickUpBallAction39,   // 39
    MoveToBaseAction40,   // 40
    CatchBallAction41,    // 41
    PickUpBallAction42,   // 42
    CatchBallAction43,    // 43
    RunToBaseAction44,    // 44
    PickUpBallAction45,   // 45
    RunFielderAction,     // 46
    StartGoal16Action,    // 47
};

// Turns a fielder's command into animation actions, unless it already carries some.
cPlayerAction* CreateFielderAction(cScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    if (command->mAction)
        return command->mAction;
    return sFielderActionCreators[command->mCode](scene, fielder, command);
}

cInfieldStrategyCoords::cInfieldStrategyCoords() : cTunables(0xDA07F2A0)
{
    for (int i = 0; i < NUM_INFIELDERS; i++) {
        Coords[i].x = 0.0f;
        Coords[i].y = 0.0f;
        Coords[i].z = 0.0f;
    }
}

cInfieldStrategyCoords::~cInfieldStrategyCoords() {}

cTunables* cInfieldStrategyCoords::Create()
{
    return new (gMainHeap) cInfieldStrategyCoords;
}

void cInfieldStrategyCoords::Register()
{
    RegisterCoords();
}

cInfieldStrategyCoords* cInfieldStrategyCoords::Find(const char* name)
{
    return (cInfieldStrategyCoords*)cTunablesList::Get()->Find(0xDA07F2A0, name);
}

void cInfieldStrategyCoords::RegisterCoords()
{
    SetTag("isc");
    BeginGroup("Pitcher");
    AddFloat("PitcherXfeet", &Coords[INFIELD_PITCHER].x, "-20,140,0.1", "43.5417");
    AddFloat("PitcherZfeet", &Coords[INFIELD_PITCHER].z, "-20,140,0.1", "43.5417");
    EndGroup("Pitcher");
    BeginGroup("Catcher");
    AddFloat("CatcherXfeet", &Coords[INFIELD_CATCHER].x, "-20,140,0.1", "-6.0");
    AddFloat("CatcherZfeet", &Coords[INFIELD_CATCHER].z, "-20,140,0.1", "-6.0");
    EndGroup("Catcher");
    BeginGroup("FirstBase");
    AddFloat("FirstBaseXfeet", &Coords[INFIELD_FIRSTBASE].x, "-20,140,0.1", "15.0");
    AddFloat("FirstBaseZfeet", &Coords[INFIELD_FIRSTBASE].z, "-20,140,0.1", "105.0");
    EndGroup("FirstBase");
    BeginGroup("SecondBase");
    AddFloat("SecondBaseXfeet", &Coords[INFIELD_SECONDBASE].x, "-20,140,0.1", "55.0");
    AddFloat("SecondBaseZfeet", &Coords[INFIELD_SECONDBASE].z, "-20,140,0.1", "115.0");
    EndGroup("SecondBase");
    BeginGroup("ThirdBase");
    AddFloat("ThirdBaseXfeet", &Coords[INFIELD_THIRDBASE].x, "-20,140,0.1", "105.0");
    AddFloat("ThirdBaseZfeet", &Coords[INFIELD_THIRDBASE].z, "-20,140,0.1", "15.0");
    EndGroup("ThirdBase");
    BeginGroup("Shortstop");
    AddFloat("ShortstopXfeet", &Coords[INFIELD_SHORTSTOP].x, "-20,140,0.1", "115.0");
    AddFloat("ShortstopZfeet", &Coords[INFIELD_SHORTSTOP].z, "-20,140,0.1", "55.0");
    EndGroup("Shortstop");
}

COORD3 cInfieldStrategyCoords::GetCoords(int position)
{
    COORD3 coords;
    if (position == INFIELD_PITCHER) {
        coords = kMoundPosition;
    } else {
        coords = Coords[Index(position)];
        coords.y = 0.0f;
        coords.x *= 12.0f;
        coords.z *= 12.0f;
    }
    return coords;
}

int cInfieldStrategyCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cInfieldStrategyCoords::sClassName = "cInfieldStrategyCoords";

cInfieldOverrideCoords::cInfieldOverrideCoords() : cTunables(0xEC1BCE8D)
{
    for (int i = 0; i < NUM_INFIELDERS; i++) {
        Coords[i].x = 0.0f;
        Coords[i].y = 0.0f;
        Coords[i].z = 0.0f;
        Valid[i] = true;
    }
}

cInfieldOverrideCoords::~cInfieldOverrideCoords() {}

cTunables* cInfieldOverrideCoords::Create()
{
    return new (gMainHeap) cInfieldOverrideCoords;
}

void cInfieldOverrideCoords::Register()
{
    RegisterCoords();
}

cInfieldOverrideCoords* cInfieldOverrideCoords::Find(const char* name)
{
    return (cInfieldOverrideCoords*)cTunablesList::Get()->Find(0xEC1BCE8D, name);
}

void cInfieldOverrideCoords::RegisterCoords()
{
    SetTag("ioc");
    BeginGroup("Pitcher");
    AddFloat("PitcherXfeet", &Coords[INFIELD_PITCHER].x, "-20,140,0.1", "43.5417");
    AddFloat("PitcherZfeet", &Coords[INFIELD_PITCHER].z, "-20,140,0.1", "43.5417");
    AddBool("PitcherValid", &Valid[INFIELD_PITCHER], "0,1", "0");
    EndGroup("Pitcher");
    BeginGroup("Catcher");
    AddFloat("CatcherXfeet", &Coords[INFIELD_CATCHER].x, "-20,140,0.1", "-6.0");
    AddFloat("CatcherZfeet", &Coords[INFIELD_CATCHER].z, "-20,140,0.1", "-6.0");
    AddBool("CatcherValid", &Valid[INFIELD_CATCHER], "0,1", "0");
    EndGroup("Catcher");
    BeginGroup("FirstBase");
    AddFloat("FirstBaseXfeet", &Coords[INFIELD_FIRSTBASE].x, "-20,140,0.1", "15.0");
    AddFloat("FirstBaseZfeet", &Coords[INFIELD_FIRSTBASE].z, "-20,140,0.1", "105.0");
    AddBool("FirstBaseValid", &Valid[INFIELD_FIRSTBASE], "0,1", "0");
    EndGroup("FirstBase");
    BeginGroup("SecondBase");
    AddFloat("SecondBaseXfeet", &Coords[INFIELD_SECONDBASE].x, "-20,140,0.1", "55.0");
    AddFloat("SecondBaseZfeet", &Coords[INFIELD_SECONDBASE].z, "-20,140,0.1", "115.0");
    AddBool("SecondBaseValid", &Valid[INFIELD_SECONDBASE], "0,1", "0");
    EndGroup("SecondBase");
    BeginGroup("ThirdBase");
    AddFloat("ThirdBaseXfeet", &Coords[INFIELD_THIRDBASE].x, "-20,140,0.1", "105.0");
    AddFloat("ThirdBaseZfeet", &Coords[INFIELD_THIRDBASE].z, "-20,140,0.1", "15.0");
    AddBool("ThirdBaseValid", &Valid[INFIELD_THIRDBASE], "0,1", "0");
    EndGroup("ThirdBase");
    BeginGroup("Shortstop");
    AddFloat("ShortstopXfeet", &Coords[INFIELD_SHORTSTOP].x, "-20,140,0.1", "115.0");
    AddFloat("ShortstopZfeet", &Coords[INFIELD_SHORTSTOP].z, "-20,140,0.1", "55.0");
    AddBool("ShortstopValid", &Valid[INFIELD_SHORTSTOP], "0,1", "0");
    EndGroup("Shortstop");
}

COORD3 cInfieldOverrideCoords::GetCoords(int position)
{
    COORD3 coords;
    if (position == INFIELD_PITCHER) {
        coords = kMoundPosition;
    } else {
        coords = Coords[Index(position)];
        coords.y = 0.0f;
        coords.x *= 12.0f;
        coords.z *= 12.0f;
    }
    return coords;
}

int cInfieldOverrideCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cInfieldOverrideCoords::sClassName = "cInfieldOverrideCoords";

cOutfieldStrategyCoords::cOutfieldStrategyCoords() : cTunables(0xEAB27FC1)
{
    for (int i = 0; i < NUM_OUTFIELDERS; i++) {
        Spots[i].Depth = 0.0f;
        Spots[i].AngleDeg = 0.0f;
        mCache[i].Coords.x = 0.0f;
        mCache[i].Coords.y = 0.0f;
        mCache[i].Coords.z = 0.0f;
        mCache[i].Scene = 0;
        mCache[i].DepthSetting = 2;
    }
}

cOutfieldStrategyCoords::~cOutfieldStrategyCoords() {}

cTunables* cOutfieldStrategyCoords::Create()
{
    return new (gMainHeap) cOutfieldStrategyCoords;
}

void cOutfieldStrategyCoords::Register()
{
    RegisterCoords();
}

void cOutfieldStrategyCoords::Slot8()
{
    for (int i = 0; i < NUM_OUTFIELDERS; i++) {
        mCache[i].Scene = 0;
        mCache[i].DepthSetting = 2;
    }
}

cOutfieldStrategyCoords* cOutfieldStrategyCoords::Find(const char* name)
{
    return (cOutfieldStrategyCoords*)cTunablesList::Get()->Find(0xEAB27FC1, name);
}

void cOutfieldStrategyCoords::RegisterCoords()
{
    SetTag("osc");
    BeginGroup("LeftField");
    AddFloat("LeftDepth%", &Spots[OUTFIELD_LEFT].Depth, "-20,120,0.1", "70");
    AddFloat("LeftAngleDeg", &Spots[OUTFIELD_LEFT].AngleDeg, "-20,120,0.1", "15");
    EndGroup("LeftField");
    BeginGroup("CenterField");
    AddFloat("CenterDepth%", &Spots[OUTFIELD_CENTER].Depth, "-20,120,0.1", "70");
    AddFloat("CenterAngleDeg", &Spots[OUTFIELD_CENTER].AngleDeg, "-20,120,0.1", "45");
    EndGroup("CenterField");
    BeginGroup("RightField");
    AddFloat("RightDepth%", &Spots[OUTFIELD_RIGHT].Depth, "-20,120,0.1", "70");
    AddFloat("RightAngleDeg", &Spots[OUTFIELD_RIGHT].AngleDeg, "-20,120,0.1", "75");
    EndGroup("RightField");
}

COORD3 cOutfieldStrategyCoords::GetCoords(cScene* scene, int position, int depthSetting)
{
    int i = Index(position);
    if (mCache[i].Scene != scene || mCache[i].DepthSetting != depthSetting) {
        mCache[i].Coords = CalcCoords(scene, Spots[i], depthSetting);
        mCache[i].Scene = scene;
        mCache[i].DepthSetting = depthSetting;
    }
    return mCache[i].Coords;
}

int cOutfieldStrategyCoords::Index(int position)
{
    if (position >= NUM_INFIELDERS && position <= NUM_INFIELDERS + OUTFIELD_RIGHT)
        return position - NUM_INFIELDERS;
    return OUTFIELD_CENTER;
}

COORD3 cOutfieldStrategyCoords::CalcCoords(cScene* scene, OutfieldSpot spot, int depthSetting)
{
    const float kRayLength = 6000.0f;
    const float kShallowest = 1800.0f;
    const float kWarningTrack = 144.0f;
    COORD3 from;
    COORD3 to;
    COORD3 hit;
    COORD3 coords;
    COORD3 outVec;
    float sinAngle, cosAngle, fence, range, dist, outA, outC, depth, outB;

    sinAngle = sinf(spot.AngleDeg * (M_PI / 180.0f));
    cosAngle = cosf(spot.AngleDeg * (M_PI / 180.0f));
    from.x = 0.0f;
    from.y = 6.0f;
    from.z = 0.0f;
    to.x = cosAngle * kRayLength;
    to.y = 6.0f;
    to.z = sinAngle * kRayLength;
    scene->mCollider->CastRay(&from, &to, &outA, &hit, &outVec, &outB, &outC, 0.0f);
    fence = hit.x * hit.x + hit.z * hit.z;
    fence = Sqrt(fence);
    depth = spot.Depth;
    range = fence - kWarningTrack - kShallowest;
    if (depthSetting == 3)
        depth += 10.0f;
    else if (depthSetting == 4)
        depth -= 10.0f;
    dist = range * depth * 0.01f + kShallowest;
    coords.x = cosAngle * dist;
    coords.y = 0.0f;
    coords.z = sinAngle * dist;
    return coords;
}

cDefensiveAlignments::cDefensiveAlignments(cScene* scene) : mScene(scene)
{
    int i;
    for (i = 0; i < NUM_INFIELD_ALIGNMENTS; i++)
        mInfield[i] = cInfieldStrategyCoords::Find(gInfieldAlignmentNames[i]);
    for (i = 0; i < NUM_INFIELD_OVERRIDES; i++)
        mOverrides[i] = cInfieldOverrideCoords::Find(gInfieldOverrideNames[i]);
    for (i = 0; i < NUM_OUTFIELD_ALIGNMENTS; i++)
        mOutfield[i] = cOutfieldStrategyCoords::Find(gOutfieldAlignmentNames[i]);
}

cDefensiveAlignments::~cDefensiveAlignments() {}

FielderSpot cDefensiveAlignments::GetSpot(int position, int mode)
{
    cDefStrategyMgr* strategy = mScene->mUnk700->mDefStrategy;
    int infield = strategy->GetInfieldAlignment();
    int override = strategy->GetInfieldOverride();
    int outfield = strategy->GetOutfieldAlignment();
    int depthSetting = strategy->GetOutfieldDepth();

    if (mScene->mMode == 9) {
        COORD3 coords = MakeCoords(800.0f, 0.0f, 800.0f);
        FielderSpot spot;
        spot.Coords = coords;
        spot.mUnkC = 0;
        return spot;
    }
    FielderSpot spot = GetSpot(position, infield, override, outfield, depthSetting, mode);
    return spot;
}

FielderSpot cDefensiveAlignments::GetSpot(int position, int infield, int override, int outfield,
                                          int depthSetting, int mode)
{
    FielderSpot spot;

    switch (position) {
    case INFIELD_PITCHER:
    case INFIELD_CATCHER:
    case INFIELD_FIRSTBASE:
    case INFIELD_SECONDBASE:
    case INFIELD_THIRDBASE:
    case INFIELD_SHORTSTOP: {
        cDefStrategyMgr* strategy = mScene->mUnk700->mDefStrategy;
        int job;
        if (mode != 0)
            job = strategy->GetFielderJob(position);
        else
            job = 1;
        if (mode == 2 && UsesFixedSpot(position, job, infield, override) == true) {
            spot.Coords = GetFixedSpot(position, job, infield, override);
        } else if (IsSpecialJob(job) == true && mode == 1) {
            spot.Coords = GetJobSpot(position, job);
            if (job == 3)
                spot.mUnkC = mode;
        } else if (mOverrides[override]->Valid[cInfieldOverrideCoords::Index(position)] == true) {
            spot.Coords = mOverrides[override]->GetCoords(position);
        } else {
            spot.Coords = mInfield[infield]->GetCoords(position);
        }
        break;
    }
    case NUM_INFIELDERS + OUTFIELD_LEFT:
    case NUM_INFIELDERS + OUTFIELD_CENTER:
    case NUM_INFIELDERS + OUTFIELD_RIGHT:
        spot.Coords = mOutfield[outfield]->GetCoords(mScene, position, depthSetting);
        break;
    }
    return spot;
}

// The base at the corner of the diamond, in inches. Bases start with first at 0.
COORD3 cDefensiveAlignments::GetBaseCoords(int base)
{
    static const COORD3 kBaseCoords[] = {
        {    0.0f, 0.0f, 1080.0f },
        { 1080.0f, 0.0f, 1080.0f },
        { 1080.0f, 0.0f,    0.0f },
        {    0.0f, 0.0f,    0.0f }
    };
    return kBaseCoords[base];
}

// Two feet toward the preceding or following base. First and home are the ends of the path.
COORD3 cDefensiveAlignments::GetOffsetBaseCoords(int base, bool towardPrevious)
{
    static const COORD3 kTowardPrevious[] = {
        {    0.0f, 0.0f, 1080.0f },
        { 1056.0f, 0.0f, 1080.0f },
        { 1080.0f, 0.0f,   24.0f },
        {   24.0f, 0.0f,    0.0f }
    };
    static const COORD3 kTowardNext[] = {
        {   24.0f, 0.0f, 1080.0f },
        { 1080.0f, 0.0f, 1056.0f },
        { 1056.0f, 0.0f,    0.0f },
        {    0.0f, 0.0f,    0.0f }
    };
    if (towardPrevious == true)
        return kTowardPrevious[base];
    return kTowardNext[base];
}

// One foot inward along both axes for first through third. Home stays at the origin.
COORD3 cDefensiveAlignments::GetInsideBaseCoords(int base)
{
    static const COORD3 kInsideBaseCoords[] = {
        {   12.0f, 0.0f, 1068.0f },
        { 1068.0f, 0.0f, 1068.0f },
        { 1068.0f, 0.0f,   12.0f },
        {    0.0f, 0.0f,    0.0f }
    };
    return kInsideBaseCoords[base];
}

COORD3 cDefensiveAlignments::GetFixedSpot(int position, int job, int infield, int override)
{
    static const COORD3 kFixedSpots[] = {
        {  132.0f, 0.0f, 1044.0f },  // first base
        {  900.0f, 0.0f, 1200.0f },  // second base
        { 1140.0f, 0.0f,  192.0f },  // third base
        { 1260.0f, 0.0f, 1140.0f }   // shortstop
    };
    return kFixedSpots[position - INFIELD_FIRSTBASE];
}

bool cDefensiveAlignments::UsesFixedSpot(int position, int job, int infield, int override)
{
    bool fixed = false;
    switch (position) {
    case INFIELD_FIRSTBASE:
        if (job == 3) {
            fixed = true;
            switch (override) {
            case 4:
            case 5:
                fixed = false;
                break;
            }
        }
        break;
    case INFIELD_THIRDBASE:
        if (IsSpecialJob(job) == true) {
            fixed = true;
            switch (infield) {
            case 9:
            case 12:
            case 13:
            case 14:
                fixed = false;
                break;
            }
            switch (override) {
            case 3:
            case 4:
            case 5:
                fixed = false;
                break;
            }
        }
        break;
    }
    return fixed;
}

const char* cOutfieldStrategyCoords::sClassName = "cOutfieldStrategyCoords";

// The fielder slot at index on the list checked first when choosing a fielder.
int cFielderAIPrivate::GetPrimaryFielderSlot(int index)
{
    return mPrimaryFielderSlots[index];
}

// The fielder slot at index on the second list.
int cFielderAIPrivate::GetSecondaryFielderSlot(int index)
{
    return mSecondaryFielderSlots[index];
}

// Empties the primary list and takes the mark for it off all nine fielders.
void cFielderAIPrivate::ClearPrimaryFielderSlots()
{
    mPrimaryFielderCount = 0;
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder)
            fielder->mFlag71C_4000 = 0;
    }
}

// Empties the secondary list and takes the mark for it off all nine fielders.
void cFielderAIPrivate::ClearSecondaryFielderSlots()
{
    mSecondaryFielderCount = 0;
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mLivePlay->mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder)
            fielder->mFlag71C_2000 = 0;
    }
}

// Whether this fielder already has an entry on the primary list.
bool cFielderAIPrivate::HasPrimaryFielderSlot(int slot)
{
    for (int i = 0; i < mPrimaryFielderCount; i++) {
        if (slot == mPrimaryFielderSlots[i])
            return true;
    }
    return false;
}

// Whether this fielder already has an entry on the second list.
bool cFielderAIPrivate::HasSecondaryFielderSlot(int slot)
{
    for (int i = 0; i < mSecondaryFielderCount; i++) {
        if (slot == mSecondaryFielderSlots[i])
            return true;
    }
    return false;
}

// Saves the fielding controller reading for the live-play task.
void cFielderAIPrivate::SetControlInput(float value)
{
    mControlInput = value;
}

// Supplies the saved controller reading to the task that checks its threshold.
float cFielderAIPrivate::GetControlInput()
{
    return mControlInput;
}

// Starts the recent-fielder history with no slots selected.
void cFielderAIPrivate::ClearRecentFielderSlots()
{
    mRecentFielders.Reset();
    mUnkBC = 1;
}

// Sets the same state flag restored when the recent-fielder slots are cleared.
void cFielderAIPrivate::SetUnkBC()
{
    mUnkBC = 1;
}

// Tests the primary list when the live-play scene has an active fielding slot.
bool cFielderAIPrivate::HasActivePrimaryFielderSlot(int slot)
{
    if (!mLivePlay->IsUserFielding())
        return false;
    return HasPrimaryFielderSlot(slot);
}

// Adds an unlisted defensive slot and marks its player for the primary assignment.
void cFielderAIPrivate::AddPrimaryFielderSlot(int slot)
{
    if (mPrimaryFielderCount < 3 && !HasPrimaryFielderSlot(slot)) {
        mPrimaryFielderSlots[mPrimaryFielderCount++] = slot;
        mLivePlay->mScene->GetLineupPlayer(4, slot)->mFlag71C_4000 = 1;
    }
}

// Adds an unlisted defensive slot and marks its player for the secondary assignment.
void cFielderAIPrivate::AddSecondaryFielderSlot(int slot)
{
    if (mSecondaryFielderCount < 3 && !HasSecondaryFielderSlot(slot)) {
        mSecondaryFielderSlots[mSecondaryFielderCount++] = slot;
        mLivePlay->mScene->GetLineupPlayer(4, slot)->mFlag71C_2000 = 1;
    }
}

// Tests the secondary list when the live-play scene has an active fielding slot.
bool cFielderAIPrivate::HasActiveSecondaryFielderSlot(int slot)
{
    if (!mLivePlay->IsUserFielding())
        return false;
    return HasSecondaryFielderSlot(slot);
}

// Shares the fielding AI's defensive positioning and alignment tables with live play.
void cLivePlayAI::SetFielderAI(cFielderAIPrivate* ai)
{
    mFielderAI = ai;
}

// Stores the defensive input and checks whether it crosses the fielding threshold.
bool cFielderAIPrivate::IsFieldingControl189Active()
{
    int controller = mLivePlay->mScene->GetControllerSlot(4);
    float input = ReadControllerValue(controller, 189);
    SetControlInput(input);
    return input > 0.2f;
}

// Whether control 190 is active on the defending side's controller.
bool cFielderAIPrivate::IsFieldingControl190Active()
{
    return IsControllerControlActive(mLivePlay->mScene->GetControllerSlot(4), 190) == 1;
}

// Accepts the defending side's control 196 only while live play permits it.
bool cFielderAIPrivate::IsLivePlayControl196Active()
{
    if (mLivePlay->IsUserFielding()) {
        int controller = mLivePlay->mScene->GetControllerSlot(4);
        if (mLivePlay->mScene->GetLatchedControl(controller, 196) == 1)
            return true;
    }
    return false;
}

// Reads the defensive input that can substitute for the tracked fielder's watch condition.
bool cFielderAIPrivate::IsFieldingControl197Active()
{
    int controller = mLivePlay->mScene->GetControllerSlot(4);
    return mLivePlay->mScene->GetLatchedControl(controller, 197) == 1;
}

// The selected-fielder task transition checks the defending side's latched control 197.
bool cFielderAIPrivate::Unk801E914C()
{
    int controller = mLivePlay->mScene->GetControllerSlot(4);
    return mLivePlay->mScene->GetLatchedControl(controller, 197) == 1;
}

// A latched control 199 enables a separate animation check in the active fielding task.
bool cFielderAIPrivate::IsFieldingControl199Active()
{
    int controller = mLivePlay->mScene->GetControllerSlot(4);
    return mLivePlay->mScene->GetLatchedControl(controller, 199) == 1;
}

// Reads which way the controlled fielder is pushed, past a small dead zone.
int cFielderAIPrivate::ReadFieldingDirection(COORD3* direction)
{
    const float deadZone = 0.2f;
    return fn_801E8328(this, direction, deadZone);
}

// Starts defensive input tracking with no active fielder or base control.
cFielderAIUnkC4::cFielderAIUnkC4(cScene* scene)
{
    Reset(scene);
}

// Clears the defending side's previous input before processing the next assignment.
void cFielderAIUnkC4::Reset(cScene* scene)
{
    mScene = scene;
    mUnk4 = 0;
    mUnk8 = 0.0f;
    mUnkC = 0.0f;
    mUnk10 = 0.0f;
    mUnk14 = 0.0f;
    mUnk18 = 0.0f;
    mControlledFielder = 0;
    mLastBaseControl = -1;
}

// Releases the previous base selection once all four defending controls are inactive.
void cFielderAIUnkC4::ClearReleasedBaseControl()
{
    bool held = false;
    int controller = mScene->GetControllerSlot(4);
    if (IsControllerControlActive(controller, 192))
        held = true;
    else if (IsControllerControlActive(controller, 193))
        held = true;
    else if (IsControllerControlActive(controller, 194))
        held = true;
    else if (IsControllerControlActive(controller, 195))
        held = true;
    if (!held)
        mLastBaseControl = -1;
}

// The coverage override requires the scene clock to pass a positive deadline.
bool FieldingState::HasCoverageOverrideTimeElapsed()
{
    bool active = false;
    if (mSlot != -1 && mUnk10 > 0.0f)
        active = mOwner->mLivePlay->mScene->mFrameCount * (1.0f / 60.0f) > mUnk10;
    return active;
}

// Zero is a valid limit for the separate base-coverage assignment.
bool FieldingState::HasBaseCoverageTimeElapsed()
{
    bool active = false;
    if (mSlot != -1 && mUnk14 >= 0.0f)
        active = mOwner->mLivePlay->mScene->mFrameCount * (1.0f / 60.0f) > mUnk14;
    return active;
}

// Uses the first prediction while its index and time are valid, else uses the fallback.
void cFielderAIPrivate::GetFielderPrediction(int slot, COORD3* position, float* time)
{
    if (mLivePlay->mPredictions.mPositions[slot].mUnk1C >= 0 &&
        !(mLivePlay->mPredictions.mPositions[slot].mUnk18 < 0.0f)) {
        *position = mLivePlay->mPredictions.mPositions[slot].mUnk8;
        *time = mLivePlay->mPredictions.mPositions[slot].mUnk18;
        return;
    }
    *position = mLivePlay->mPredictions.mPositions[slot].mUnk38;
    *time = mLivePlay->mPredictions.mPositions[slot].mUnk44;
}

// These task categories use a separate fielding path when the ball is being chased.
bool cFielderAIPrivate::IsTaskCategory17Through22(int category)
{
    if (category == 17 || category == 19 || category == 18
        || category == 20 || category == 22 || category == 21)
        return true;
    return false;
}

// Releases the last base assigned to the fielder and reports whether an assignment existed.
bool cFielderAIPrivate::ClearFielderBaseAssignment(int slot)
{
    bool cleared = false;
    int base = mLivePlay->mBaseAssignmentsD4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mLivePlay->mBaseAssignmentsD4.Clear(base);
    }
    return cleared;
}

// Releases the fielder's last assignment from either live-play base list.
bool cFielderAIPrivate::ClearBothBaseAssignments(int slot)
{
    bool cleared = false;
    int base = mLivePlay->mBaseAssignmentsC0.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mLivePlay->mBaseAssignmentsC0.Clear(base);
    }
    base = mLivePlay->mBaseAssignmentsD4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mLivePlay->mBaseAssignmentsD4.Clear(base);
    }
    return cleared;
}

// The first queued task can select the shared catch point for this fielder.
bool cFielderAIPrivate::FirstTaskUsesSelectedCatchPoint(int slot)
{
    FielderTaskRecord* records = mLivePlay->mTasks;
    FielderTaskRecord* record = records + slot;
    if (record->mTaskCount != 0 && record->mTasks[0].mUseSelectedCatchPoint == 1)
        return true;
    return false;
}

// With no holder, a ball in state 3 can use the pending throw target.
cPlayer* cFielderAIPrivate::GetBallHolderOrThrowTarget(cBallActor* ball)
{
    cPlayer* player = ball->mAttachedPlayer;
    if (player == 0 && ball->mUnk38C == 3 && ball->mUnk380 == 0)
        player = ball->mUnk378;
    return player;
}

// The three outfield positions occupy slots 6 through 8.
int FielderSlotRules::IsOutfieldSlot(int slot)
{
    return (unsigned int)slot - NUM_INFIELDERS < NUM_OUTFIELDERS;
}

// Includes every slot outside the three outfield positions.
bool FielderSlotRules::IsOutsideOutfield(int slot)
{
    return !IsOutfieldSlot(slot);
}

// Matches a base to its infield coverage slots. The shortstop also covers second.
bool FielderSlotRules::IsInfieldCoverageSlot(int base, int slot)
{
    bool covers = false;
    switch (base) {
    case 0:
        if (slot == INFIELD_FIRSTBASE)
            covers = true;
        break;
    case 1:
        if (slot == INFIELD_SECONDBASE || slot == INFIELD_SHORTSTOP)
            covers = true;
        break;
    case 2:
        if (slot == INFIELD_THIRDBASE)
            covers = true;
        break;
    case 3:
        if (slot == INFIELD_CATCHER)
            covers = true;
        break;
    }
    return covers;
}

// Drops the cached ball and all nine player pointers while rebuilding the defense.
void cLivePlayAI::ResetDefensiveRoster()
{
    mBall = 0;
    for (int slot = 0; slot < 9; ++slot)
        mDefenders[slot] = 0;
}

// Forgets every prediction: who can reach the ball, when, and what they would do with it.
void LivePlayPredictions::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mUnk8 = 0;
    mUnk5B4 = 0.0f;
    for (int slot = 0; slot < 9; slot++) {
        mPositions[slot].Reset();
        mAssignments[slot].Reset();
        mUnk448[slot].Reset();
        mUnk3DC[slot].Reset();
        mUnk4B4[slot].Reset();
    }
    mUnkC = -1.0f;
    mUnk5B8 = -1.0f;
    mUnk5BC = -1.0f;
    mUnk5C4 = -1.0f;
    mBallEventTime = -1.0f;
    mUnk5C8 = -1.0f;
    mUnk5DC = -1.0f;
    mUnk5D4 = -1.0f;
    mUnk5D8 = -1.0f;
    mUnk5B0 = -1.0f;
    mUnk520 = gZeroCoord3;
    mUnk52C = gZeroCoord3;
    mUnk544 = gZeroCoord3;
    mUnk550 = gZeroCoord3;
    mUnk55C = gZeroCoord3;
    mUnk568 = gZeroCoord3;
    mUnk580 = gZeroCoord3;
    mUnk58C = gZeroCoord3;
    mUnk598 = gZeroCoord3;
    mUnk5A4 = gZeroCoord3;
    mAction.Reset();
}

// Invalidates the time and slot values before starting a new fielding prediction.
void FielderPositionRecord::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mUnk8 = gZeroCoord3;
    mUnk14 = -1.0f;
    mUnk18 = -1.0f;
    mUnk1C = -1;
    mArrivalTime = -1.0f;
    mPosition = gZeroCoord3;
    mUnk30 = -1.0f;
    mUnk34 = -1;
    mUnk38 = gZeroCoord3;
    mUnk44 = -1.0f;
    mUnk48 = -1;
    mUnk4C = 0;
    mUnk50 = 0.0f;
    mUnk54 = 0.0f;
    mUnk58 = 3;
}

// Clears both assignment indices and resets the paired flags.
void FielderAssignmentState::Reset()
{
    mUnk0 = -1;
    mUnk4 = -1;
    mFlag = 0;
    mOtherFlag = 0;
}

// Selects the defensive slot whose queued tasks the live-play AI is processing.
void cLivePlayAI::SelectTaskFielder(int slot)
{
    mTaskFielderSlot = slot;
    FielderTaskRecord* tasks = mTasks;
    mTaskFielder = tasks + slot;
}

// Restarts the predictions for each fielder.
void FieldingPredictor::ResetPositions()
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mLivePlay->mPredictions.mPositions[it.GetPosition()].Reset();
}

// Points live play at the ball and at the nine fielders on the field.
void cLivePlayAI::LoadDefensiveRoster()
{
    mBall = mScene->mBall;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        SetDefender(it.GetPosition(), mScene->GetLineupPlayer(4, it.GetPosition()));
}

// Gives the three task handlers the same live-play state transition.
void cFielderAIPrivate::EnterLivePlayState6(int, FielderTaskRecord*)
{
    mLivePlay->mUnk30 = 6;
}

// The two-second fielding display window has ended.
bool cFielderAIPrivate::HasFieldingDisplayTimeExpired()
{
    return mElapsedFieldingTime >= 2.0f;
}

// Elapsed fielding time, in seconds.
float cFielderAIPrivate::GetElapsedFieldingTime()
{
    return mElapsedFieldingTime;
}

// Drops the last play's options and turns the new ones on.
void FieldingAssignmentOptions::Begin()
{
    mLivePlay->mOptions.Clear();
    mLivePlay->mAssignmentOptionsActive = 1;
    mScheduledTime = -1.0f;
}

// Sends a fielder after a loose ball.
void cFielderAIPrivate::Unk801EA36C(cBallActor*, cPlayer* fielder)
{
    fn_801EC5F8(this, fielder->mInt460);
}

// Starts a live play in the way its kind asks for. Returns whether the fielders are to act on it.
bool cFielderAIPrivate::StartLivePlay()
{
    bool act = false;
    switch (mLivePlay->mUnk34) {
    case 0:
        break;
    case 1:
        PredictBattedBall();
        break;
    case 3:
        StartLivePlay3();
        act = true;
        break;
    case 2:
        StartLivePlay2();
        act = true;
        if (mLivePlay->mScene->mUnk700->GetBatterRunning() != 0)
            fn_80208C84(&mPredictor, 0, 1);
        break;
    case 4:
        StartLivePlay4();
        act = true;
        break;
    }
    mUnkC0 = 2;
    return act;
}

// Brings a live play up to date. Returns whether the fielders are to act on it.
bool cFielderAIPrivate::RestartLivePlay()
{
    bool act = false;
    switch (mLivePlay->mUnk34) {
    case 1:
        PredictBallInPlay();
        break;
    case 0:
    case 2:
    case 3:
    case 4:
        act = true;
        break;
    }
    return act;
}

// Works out from scratch who can field a batted ball.
void cFielderAIPrivate::PredictBattedBall()
{
    mLivePlay->ClearTasks();
    mLivePlay->mPredictions.Reset();
    mLivePlay->mUnk30 = 1;
    fn_80206B08(&mPredictor);
    fn_80207B00(&mPredictor);
    fn_80208060(&mPredictor);
    fn_8020883C(&mPredictor);
}

// Looks again at who can field the ball.
void cFielderAIPrivate::PredictBallInPlay()
{
    fn_80208C84(&mPredictor, 0, 0);
}

// Clears the last play before live play of kind 2.
void cFielderAIPrivate::StartLivePlay2()
{
    mLivePlay->ClearTasks();
    mLivePlay->mPredictions.Reset();
    mLivePlay->mUnk30 = 4;
}

// Clears the last play before live play of kind 3, but keeps the play chosen at a base.
void cFielderAIPrivate::StartLivePlay3()
{
    LivePlayAction action = mLivePlay->mPredictions.mAction;
    mLivePlay->ClearTasks();
    mLivePlay->mPredictions.Reset();
    mLivePlay->mUnk30 = 4;
    mLivePlay->mPredictions.mAction = action;
}

// Clears the last play before live play of kind 4 and works out who can reach the ball.
void cFielderAIPrivate::StartLivePlay4()
{
    mLivePlay->ClearTasks();
    mLivePlay->mPredictions.Reset();
    mLivePlay->mUnk30 = 2;
    fn_80208C84(&mPredictor, 0, 1);
}

// Gives out the cover for each base, except in the throwing practice.
void cFielderAIPrivate::AssignBaseCovers(int option)
{
    if (!mLivePlay->mScene->IsGameCannon()) {
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
            fn_801EDEF4(this, base, option);
    }
}

// Whether at most one fielder has something to do.
bool cFielderAIPrivate::IsOneFielderBusyAtMost()
{
    int count = 0;
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (mLivePlay->GetTaskCount(it.GetPosition()) != 0)
            count++;
    }
    bool few = true;
    if (count >= 2)
        few = false;
    return few;
}

// Runs after the fielders' tasks have been updated. The game does nothing here.
void cFielderAIPrivate::Unk801F1CA0()
{
}

// Runs before the fielders' tasks are updated. The game does nothing here.
void cFielderAIPrivate::Unk801F7EA4()
{
}

// The ground distance from the ball to home plate, squared, in inches.
float cFielderAIPrivate::GetBallDistanceFromHome()
{
    return FlatDistanceSquared(Flatten(mLivePlay->mBall->mPosition), kBasePositions[BASE_HOME]);
}

// Tells each fielder's runner watch that a runner is gone.
void cFielderAIPrivate::NotifyRunnerWatches(int reason)
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mLivePlay->GetDefender(it.GetPosition())->cRunnerWatch::Unk8024FC74(reason);
}

// Whether the player catches the ball within a frame.
bool IsCatchDue(cPlayer* player)
{
    cPlayerAction* action = player->mActions;
    while (action != 0 && action->mSkip != 0)
        action = action->mNext;
    if (action != 0) {
        cCatchGoal* goal = action->mKind == 6 ? (cCatchGoal*)action->mPayload : 0;
        if (goal != 0) {
            float time = fn_802855C4(goal);
            if (time < 1.0f / 60.0f)
                return true;
        }
    }
    return false;
}

// Whether a batted ball comes off the bat at 65 miles an hour or more.
bool cFielderAIPrivate::IsHardHitBall(int, COORD3 velocity)
{
    bool hard;
    if (mLivePlay->mBall->mUnk38C == 1) {
        float speed = Length(velocity) * (1.0f / 17.6f);
        const float hardHitSpeed = 65.0f;
        hard = speed >= hardHitSpeed;
    } else {
        hard = false;
    }
    return hard;
}

// Whether a point is on the infield, within 95 feet of the pitcher's rubber.
bool FielderSlotRules::IsInInfield(const COORD3& point)
{
    return FlatLengthSquared(Subtract(point, kMoundPosition)) < 1140.0f * 1140.0f;
}

// Enables the selected live-play assignment options.
void FieldingAssignmentOptions::EnableOptions(int mask)
{
    if (mask & 1)
        mLivePlay->mUnk48 = 1;
    if (mask & 4) {
        mLivePlay->mUnk4C = 1;
        mLivePlay->mUnk60 = 1;
    }
    if (mask & 8)
        mLivePlay->mUnk50 = 1;
    if (mask & 0x10) {
        mLivePlay->mUnk54 = 1;
        mLivePlay->mUnk5C = 1;
    }
    if (mask & 0x20)
        mLivePlay->mUnk58 = 1;
}

// Clears the active flag after working through the options.
void FieldingAssignmentOptions::Disable()
{
    mLivePlay->mAssignmentOptionsActive = 0;
}

// Prepares the fielding drill with the assignment options for fielder slot five.
void cFielderAIPrivate::ResetAssignmentOptions()
{
    mAssignmentOptions.Begin();
    fn_801F803C(&mAssignmentOptions, 5);
    fn_801F8D34(&mAssignmentOptions);
}

// Has the catcher cover home and holds the outfield behind the other bases.
void cFielderAIPrivate::WildPitchCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 1);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 3, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Keeps the catcher at home and gives second base a coverage fallback.
void cFielderAIPrivate::DroppedStrikeAtCatcherCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    options->Disable();
}

// Builds the loose-ball options before assigning the dropped-strike coverage.
void cFielderAIPrivate::LooseDroppedStrikeCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 1);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    options->Disable();
}

// Prepares bunt coverage with a runner on first.
void cFielderAIPrivate::SacrificeBuntFirstCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(8);
    fn_801F803C(options, 0);
    fn_801F803C(options, 1);
    fn_801F803C(options, 2);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    options->Disable();
}

// Prepares a play at first when the sacrifice bunt comes with a runner on second.
void cFielderAIPrivate::SacrificeBuntSecondPlayFirstCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(8);
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F803C(options, 1);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    options->Disable();
}

// Prepares a play at third when the sacrifice bunt comes with a runner on second.
void cFielderAIPrivate::SacrificeBuntSecondPlayThirdCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(8);
    fn_801F803C(options, 0);
    fn_801F803C(options, 1);
    fn_801F8530(options, 2);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    options->Disable();
}

// Prepares the bunt responses with a runner on third.
void cFielderAIPrivate::SacrificeBuntThirdCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(8);
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F83F0(options, 1);
    fn_801F8530(options, 2);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Assigns the catcher to home and covers the bases during the steal.
void cFielderAIPrivate::CoverHomeStealFromCatcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Queues the pitcher's backup and has the catcher cover home after the steal attempt.
void cFielderAIPrivate::CoverSecondStealFromCatcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_8021A4A0(this, 1);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_802195D4(this, 1);
    AssignSelectedFielderToBase(3);

    options->Disable();
}

// Routes the shortstop to third-base backup and has the catcher cover home.
void cFielderAIPrivate::CoverThirdStealFromCatcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_802195D4(this, 2);
    AssignSelectedFielderToBase(3);

    options->Disable();
}

// Covers the bases and puts the pitcher into the second-base running-play setup.
void cFielderAIPrivate::CoverSecondStealFromPitcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 1);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Covers the bases and places the pitcher for the throw to third.
void cFielderAIPrivate::CoverThirdStealFromPitcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Keeps the catcher at home and readies the pitcher and outfield for the steal.
void cFielderAIPrivate::CoverHomeStealFromPitcher()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(4);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 3);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Queues the catcher's timed task and sets the coverage for a pickoff at first.
void cFielderAIPrivate::CoverFirstBasePickoff()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(16);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_80214CE8(this, 1, 0, 2, 3, 1.0f);
    AssignSelectedFielderToCoverBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToCoverBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 0);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Queues the catcher's timed task and prepares a pickoff at second.
void cFielderAIPrivate::CoverSecondBasePickoff()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(16);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_80214CE8(this, 1, 0, 2, 3, 1.0f);
    AssignSelectedFielderToCoverBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 1);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Queues the catcher's timed task and prepares a pickoff at third.
void cFielderAIPrivate::CoverThirdBasePickoff()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(16);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_80214CE8(this, 1, 0, 2, 3, 1.0f);
    AssignSelectedFielderToCoverBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Uses the left-side foul-ball options and keeps a defender at home.
void cFielderAIPrivate::CoverLeftFieldFoulSingle()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(1);
    fn_801F86B0(options, 4);
    fn_801F86B0(options, 1);
    fn_801F86B0(options, 6);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Uses the right-side foul-ball options and keeps a defender at home.
void cFielderAIPrivate::CoverRightFieldFoulSingle()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(1);
    fn_801F86B0(options, 2);
    fn_801F86B0(options, 1);
    fn_801F86B0(options, 8);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Covers all bases and sends the center and right fielders to the right-field play.
void cFielderAIPrivate::CoverRightFieldSingleFirstAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the left-field pop-fly options and covers all four bases.
void cFielderAIPrivate::CoverLeftFieldPopFlyBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Sets the right-field pop-fly options and backs up the infield.
void cFielderAIPrivate::CoverRightFieldPopFlyBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets coverage for the default play, with the catcher at home and the corners at their bases.
void cFielderAIPrivate::DefaultPlayCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 8);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80219B8C(this, 0);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Gives the pitcher and catcher their standard pitch tasks and keeps the other fielders in readiness.
void cFielderAIPrivate::StandardPitchCoverage()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_802124B8(this);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    fn_80219328(this);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Keeps the bases covered on a single to left with nobody on.
void cFielderAIPrivate::CoverLeftFieldSingleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 1, -1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Queues the extra pitcher task and shortstop fallback for a single to left with a runner on first.
void cFielderAIPrivate::CoverLeftFieldSingleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    fn_8021D4A4(this);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 1, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Assigns the shortstop and pitcher for a single to left with a runner on second or the bases loaded.
void cFielderAIPrivate::CoverLeftFieldSingleSecondOrLoaded()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 2, -1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Gives the shortstop a third-base option on a single to left with runners on second and third.
void cFielderAIPrivate::CoverLeftFieldSingleSecondAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 3, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Gives the shortstop third base and uses the right fielder as backup on a double down the left-field line with runners on.
void cFielderAIPrivate::CoverLeftFieldLineDoubleWithRunners()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Enables foul-ball options and keeps the right side ready for a double to left in foul territory.
void cFielderAIPrivate::CoverLeftFieldFoulDouble()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(1);
    fn_801F86B0(options, 4);
    fn_801F86B0(options, 6);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Gives the second baseman third base on a double to right with nobody on.
void cFielderAIPrivate::CoverRightFieldDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sends the second baseman home on a double to right with runners on.
void cFielderAIPrivate::CoverRightFieldDoubleWithRunners()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Uses the left fielder's backup position on a double down the right-field line with nobody on.
void cFielderAIPrivate::CoverRightFieldLineDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the first baseman's coverage and sends the second baseman home on a double down the right-field line with runners on.
void cFielderAIPrivate::CoverRightFieldLineDoubleWithRunners()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Splits second-base coverage between the middle infielders on a single to center with nobody on.
void cFielderAIPrivate::CoverCenterFieldSingleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 5);
    fn_801F803C(options, 3);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214040(this);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214040(this);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Adds a pitcher task and shortstop backup on a single to center with a runner on first.
void cFielderAIPrivate::CoverCenterFieldSingleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 5);
    fn_801F803C(options, 3);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 2, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the pitcher and shortstop options on a single to center with runners at the corners.
void cFielderAIPrivate::CoverCenterFieldSingleFirstAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 5);
    fn_801F803C(options, 3);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 2, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sends the shortstop home with second base as fallback on a single to center with a runner on second or the bases loaded.
void cFielderAIPrivate::CoverCenterFieldSingleSecondOrLoaded()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 5);
    fn_801F803C(options, 3);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021458C(this, 3, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the second baseman's coverage option on a single to right with nobody on.
void cFielderAIPrivate::CoverRightFieldSingleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021458C(this, 1, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Adds the pitcher's task on a single to right with a runner on first.
void cFielderAIPrivate::CoverRightFieldSingleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    fn_8021D4A4(this);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021458C(this, 1, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the pitcher's alternate task on a single to right with a runner on second or the bases loaded.
void cFielderAIPrivate::CoverRightFieldSingleSecondOrLoaded()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021458C(this, 1, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Keeps home covered on a single to right with a runner on third.
void cFielderAIPrivate::CoverRightFieldSingleThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021458C(this, 1, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sends the second baseman home with second base as fallback on a single to right with the bases loaded.
void cFielderAIPrivate::CoverRightFieldSingleBasesLoaded()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 0);
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021458C(this, 3, 1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Gives the shortstop the second-base option on a double to left with nobody on.
void cFielderAIPrivate::CoverLeftFieldDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Sets both the first baseman's backup and the shortstop's home option on a double to left with a runner on first.
void cFielderAIPrivate::CoverLeftFieldDoubleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Sets the first baseman's backup on a double to left with a runner on second.
void cFielderAIPrivate::CoverLeftFieldDoubleSecond()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Keeps home covered and gives the shortstop the third-base option on a double to left with a runner on third.
void cFielderAIPrivate::CoverLeftFieldDoubleThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F803C(options, 3);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Covers the bases and adds the shortstop's third-base option on a double to left with runners on second and third.
void cFielderAIPrivate::CoverLeftFieldDoubleSecondAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F803C(options, 3);
    fn_801F803C(options, 4);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Keeps the outfield behind the base coverage on a double to left with runners on.
void cFielderAIPrivate::CoverLeftFieldDoubleWithRunners()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F803C(options, 3);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(3, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Sets base coverage and the shortstop's second-base option on a double down the left-field line with nobody on.
void cFielderAIPrivate::CoverLeftFieldLineDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 2);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Uses foul-ball options on a double to right and keeps the outfield ready.
void cFielderAIPrivate::CoverRightFieldFoulDouble()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    options->EnableOptions(1);
    fn_801F86B0(options, 2);
    fn_801F86B0(options, 8);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Prepares base coverage and right-field backup on a fly double to left with nobody on.
void cFielderAIPrivate::CoverLeftFieldFlyDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 4);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Gives the shortstop the third-base option on a fly double to left with a runner on first.
void cFielderAIPrivate::CoverLeftFieldFlyDoubleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 4);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Adds a first-base backup on a fly double to left with a runner on second.
void cFielderAIPrivate::CoverLeftFieldFlyDoubleSecond()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 4);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Keeps home and first covered on a fly double to left with a runner on third.
void cFielderAIPrivate::CoverLeftFieldFlyDoubleThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 4);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Adds the pitcher and first-base options on a fly double to left with runners on second and third.
void cFielderAIPrivate::CoverLeftFieldFlyDoubleSecondAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F803C(options, 3);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    options->Disable();
}

// Gives the second baseman the third-base option on a fly double to right with nobody on.
void cFielderAIPrivate::CoverRightFieldFlyDoubleBasesEmpty()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F803C(options, 5);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Queues the left-field backup on a fly double to right with a runner on first.
void cFielderAIPrivate::CoverRightFieldFlyDoubleFirst()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Adds pitcher support on a fly double to right with a runner on second.
void cFielderAIPrivate::CoverRightFieldFlyDoubleSecond()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Adds the first-base backup on a fly double to right with a runner on third.
void cFielderAIPrivate::CoverRightFieldFlyDoubleThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 2);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the second baseman's home option on a fly double to right with runners at the corners.
void cFielderAIPrivate::CoverRightFieldFlyDoubleFirstAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Keeps home covered and adds the pitcher option on a fly double to right with runners on second and third.
void cFielderAIPrivate::CoverRightFieldFlyDoubleSecondAndThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Assigns the shortstop and outfield on a pop fly to left.
void cFielderAIPrivate::CoverLeftFieldPopFly()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Keeps the catcher at home on a pop fly to left with a runner on third.
void cFielderAIPrivate::CoverLeftFieldPopFlyThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 4);
    fn_801F803C(options, 5);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(2, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    options->Disable();
}

// Applies a distance limit to the shortstop's assignment on a pop fly to center.
void cFielderAIPrivate::CoverCenterFieldPopFly()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 5);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_802138AC(this, 3, 4, 480.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Keeps home covered during the alternate pop-fly assignment to center.
void cFielderAIPrivate::CoverCenterFieldPopFlyAlternate()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 5);
    fn_801F803C(options, 7);
    fn_801F803C(options, 6);
    fn_801F803C(options, 8);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_802138AC(this, 3, 4, 480.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Queues a shortstop fallback and left-field backup on a pop fly to right.
void cFielderAIPrivate::CoverRightFieldPopFly()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 3, 1.2f);
    fn_8021D4A4(this);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Sets the second baseman's home option on a pop fly to right with a runner on third.
void cFielderAIPrivate::CoverRightFieldPopFlyThird()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 2);
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 0);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 2, 2, 1.2f);
    QueueAlternateBaseTask(3, 2, 3);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80219B8C(this, 3);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the left-field wall.
void cFielderAIPrivate::CoverOverWallLeft()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 5);
    fn_801F803C(options, 4);
    fn_801F803C(options, 6);
    fn_801F803C(options, 7);
    fn_801F803C(options, 3);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80219B8C(this, 1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    options->Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the right-field wall.
void cFielderAIPrivate::CoverOverWallRight()
{
    FieldingAssignmentOptions* options = &mAssignmentOptions;
    options->Begin();
    fn_801F803C(options, 3);
    fn_801F803C(options, 8);
    fn_801F803C(options, 7);
    fn_801F803C(options, 2);
    fn_801F803C(options, 5);
    fn_801F8D34(options);

    mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    mLivePlay->SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_THIRDBASE);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    fn_80214F1C(this, 1, 2, -1.0f);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021354C(this, 3, 4);

    mLivePlay->SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021354C(this, 3, 4);

    options->Disable();
}
