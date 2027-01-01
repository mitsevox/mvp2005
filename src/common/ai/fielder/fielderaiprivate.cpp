// fielderaiprivate.cpp: the fielders' AI (EA's /mvp2004/source/common/ai/fielder/fielderaiprivate.cpp).
// The last function that names this file is at 0x801E1518, and the constructor at 0x801E92C4 starts
// the live-play AI. The file edge between them is not in the binary.
#include "common/camera/camerasettings.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/fielder/fieldersettings.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/collider.h"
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
#include "common/database/ingamedata/backend.h"
#include "common/input/controllers.h"
#include "common/interface/pitchmeter.h"
#include "gc/exception/gameglobals.h"
#include "gc/exception/positioniterator.h"

extern "C" void InstallOwnedAction(cPlayerAction* action);
extern "C" void ReturnOwnedActionChain(cPlayerAction* first);

// The debug menu's setting "Always Pickoff": every leading runner draws a pickoff.
bool gAlwaysPickoff = false;

// The base whose throw control is held, or -1.
static inline int ReadBaseControl(int controller)
{
    if (IsControllerControlActive(controller, 192))
        return BASE_FIRST;
    if (IsControllerControlActive(controller, 193))
        return BASE_SECOND;
    if (IsControllerControlActive(controller, 194))
        return BASE_THIRD;
    if (IsControllerControlActive(controller, 195))
        return BASE_HOME;
    return -1;
}

// How far from home plate a pitcher may stand and still be near the mound, in inches: eight feet
// behind the middle of the mound.
static const float kNearMoundDistance = Length(kMoundPosition) + 96.0f;

// Picks the standing pose for a fielder from their slot and the state of the play. The point is
// not used.
int ChooseStandPose(cPlayer* fielder, const COORD3&)
{
    int pose = kPoseStand;
    cAIManager* manager = fielder->mScene->mUnk700;
    cFielderAIPrivate* ai = manager->mFielderAI->mPrivate;
    if (ai->mMode == 7 || ai->mMode == 8) {
        cUmpireAI* umpire = manager->mUmpireAI;
        bool playOver = umpire->IsBallCallTimerRunning() || umpire->IsBallCallTimerExpired()
            || !umpire->GetPlayEndCode();
        switch (fielder->mSlot) {
        case INFIELD_PITCHER:
            if (IsAnimationCode7(fielder, 0))
                pose = kPoseMound;
            else
                pose = playOver ? kPoseRest : kPoseStand;
            break;
        case INFIELD_CATCHER:
            if (fielder->mScene->mUnk700->mFielderAI->mPrivate->mSituation.mUnk38 == 1
                || fielder->mScene->GetRules()->mUnk4 == 0)
                pose = kPoseCatcherStand;
            else
                pose = playOver ? kPoseRest : kPoseStand;
            break;
        case INFIELD_FIRSTBASE:
        case INFIELD_SECONDBASE:
        case INFIELD_THIRDBASE:
        case INFIELD_SHORTSTOP:
        case NUM_INFIELDERS + OUTFIELD_LEFT:
        case NUM_INFIELDERS + OUTFIELD_CENTER:
        case NUM_INFIELDERS + OUTFIELD_RIGHT:
        default:
            pose = playOver ? kPoseRest : kPoseStand;
            break;
        }
    } else {
        int ready = ai->mReady[fielder->mInt460];
        switch (fielder->mSlot) {
        case INFIELD_PITCHER:
            pose = kPoseMound;
            break;
        case INFIELD_CATCHER:
            switch (ai->mMode) {
            case 1:
            case 2:
            case 3:
            case 4:
                pose = kPoseCatcherStand;
                break;
            case 5:
            case 6:
            case 9:
                pose = kPoseCatcherCrouch;
                break;
            case 7:
            case 8:
                break;
            default:
                pose = kPoseStand;
                break;
            }
            break;
        case NUM_INFIELDERS + OUTFIELD_LEFT:
        case NUM_INFIELDERS + OUTFIELD_CENTER:
        case NUM_INFIELDERS + OUTFIELD_RIGHT:
            pose = kPoseStandOutfield;
            if (ready == 1)
                pose = kPoseReadyOutfield;
            break;
        case INFIELD_FIRSTBASE:
        case INFIELD_SECONDBASE:
        case INFIELD_THIRDBASE:
        case INFIELD_SHORTSTOP:
        default:
            pose = kPoseStand;
            if (ready == 1)
                pose = kPoseReady;
            break;
        }
    }
    return pose;
}

// Whether it is time for a fielder to break for the base.
bool PickoffPlan::IsCoverTime()
{
    bool active = false;
    if (mBase != -1 && mCoverTime > 0.0f)
        active = mOwner->mScene->mFrameCount * (1.0f / 60.0f) > mCoverTime;
    return active;
}

// Whether it is time for the throw.
bool PickoffPlan::IsThrowTime()
{
    bool active = false;
    if (mBase != -1 && mThrowTime >= 0.0f)
        active = mOwner->mScene->mFrameCount * (1.0f / 60.0f) > mThrowTime;
    return active;
}

// The slot of the runner who starts a play on a base, or -1 for home.
static inline int GetRunnerSlot(int base)
{
    int slot = -1;
    switch (base) {
    case BASE_FIRST:
        slot = kSlotRunnerFirst;
        break;
    case BASE_SECOND:
        slot = kSlotRunnerSecond;
        break;
    case BASE_THIRD:
        slot = kSlotRunnerThird;
        break;
    }
    return slot;
}

// Rolls whether the runner on a base beats the pickoff throw back. A longer lead makes it less
// likely.
bool PickoffPlan::RollSafe(int base)
{
    bool safe = false;
    int slot = GetRunnerSlot(base);
    cPlayer* runner = mOwner->mScene->GetPlayer(slot);
    if (runner != 0) {
        int steps = mOwner->mScene->mUnk700->mRunnerAI->GetLeadSteps(runner);
        float chances[3] = { 0.8f, 0.4f, 0.1f };
#line 157 "/mvp2004/source/common/ai/fielder/fielderaiprivate.cpp"
        float roll = mOwner->mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        safe = roll < chances[steps];
    }
    return safe;
}

// Decides once for each wait whether the pitcher throws to a base, and when. The leading runner
// draws a throw by the size of their lead and the pitcher's pickoff rating, less so after each
// throw; the runners behind draw one only rarely.
int PickoffPlan::ChooseBase()
{
    if (mChosen == 0) {
        int chosen = -1;
        cPlayer* pitcher = mOwner->mScene->GetLineupPlayer(4, INFIELD_PITCHER);
        cRunnerAI* runners = mOwner->mScene->mUnk700->mRunnerAI;
        mBase = chosen;
        mCoverTime = 0.0f;
        mThrowTime = 0.0f;
        cPlayer* runner = runners->GetLeadingRunnerBySlot();
        cPlayer* leader = runner;
        while (runner != 0) {
            int base = runner->mTargetBase;
            if (base != BASE_HOME && base != -1) {
                int steps = runners->GetLeadSteps(runner);
                int throws = mThrows;
                const float coverScale = 1.2f;
                float chance = 0.0f;
                if (leader == runner) {
                    float chances[3] = { 0.0f, 0.05f, 0.2f };
                    chance = chances[steps];
                    const float throwStep = -0.02f;
                    const float ratingStep = 0.025f;
                    chance = chance + throws * throwStep;
                    chance = chance + pitcher->RollPickoff(-1) * ratingStep;
                } else {
                    const float trailingChance = 0.005f;
                    if (steps > 0)
                        chance = trailingChance;
                }
                if (gAlwaysPickoff == true)
                    chance = 1.0f;
#line 222
                float roll = mOwner->mScene->RandomFloat(1.0f, __FILE__, __LINE__);
                if (roll < chance * coverScale) {
                    mBase = base;
#line 230
                    float coverDelay = mOwner->mScene->RandomFloat(0.7f, __FILE__, __LINE__) + 0.3f;
                    mCoverTime = mOwner->mScene->mFrameCount * (1.0f / 60.0f) + coverDelay;
                    if (roll < chance) {
                        float runDelay = mOwner->mScene->mUnk700->mDefStrategy
                                                 ->GetCoverageFielder(mBase) == INFIELD_SHORTSTOP
                            ? 0.4f : 0.2f;
#line 238
                        float throwDelay = mOwner->mScene->RandomFloat(0.4f, __FILE__, __LINE__)
                            + (coverDelay + runDelay);
                        mThrowTime = mOwner->mScene->mFrameCount * (1.0f / 60.0f) + throwDelay;
                    }
                    break;
                }
            }
            runner = runners->GetRunnerBehind(runner, 0);
        }
        mChosen = 1;
    }
    return mBase;
}

// Starts a new wait: only the pitcher and the catcher are ready from the beginning.
void FielderReadyStances::Reset()
{
    mFrames = 0.0f;
    mReady[INFIELD_PITCHER] = 1;
    mReady[INFIELD_CATCHER] = 1;
    for (cPositionIterator it(mOwner->mScene, POSITIONS_BEHIND_BATTERY);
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
        float roll = mOwner->mScene->RandomFloat(100.0f, __FILE__, __LINE__);
        if (roll < chance)
            mReady[slot] = 1;
    }
    return mReady[slot];
}

// Starts with every fielder idle and nobody on the ball.
cFielderAIPrivate::cFielderAIPrivate(cTPScene* scene, cFielderAI* owner)
    : cLivePlayData(scene), cLivePlayAI(scene), PickoffPlan(this),
      FielderReadyStances(this), mOwner(owner)
{
    SetFielderAI(this);
    Reset();
}

// Forgets the last play and gives every fielder an empty command.
void cFielderAIPrivate::Reset()
{
    cLivePlayData::Reset();
    cLivePlayAI::Reset();
    PickoffPlan::Clear();
    FielderReadyStances::Clear();
    mMode = 0;
    mPitchCatch = PITCH_CATCH_HELD;
    mMode4Countdown = -1.0f;
    mPitchPending = 0;
    mSecondaryFielderCount = 0;
    mPrimaryFielderCount = 0;
    mPitchCatchTime = -1.0f;
    mPitchCatchPoint = gZeroCoord3;
    ForgetFielderTime();
    mCommands.Reset();
    ResetForRosterChange();
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    mMode = 8;
}

// Gets the fielders ready for the next play, each in their own slot. In the throwing game that is
// the shortstop alone. Elsewhere it is all nine, the pitcher and the catcher, or the pitcher
// alone, as the scene's rules say.
void cFielderAIPrivate::PlaceFielders(int spotMode)
{
    if (mScene->IsGameCannon()) {
        cPlayer* player = mScene->GetLineupPlayer(4, INFIELD_SHORTSTOP);
        if (player) {
            bool moved = player->mSlot != INFIELD_SHORTSTOP;
            mScene->AssignPlayerSlot(player, INFIELD_SHORTSTOP);
            PlaceFielder(player, moved, spotMode);
        }
        return;
    }
    for (int slot = INFIELD_PITCHER; slot <= kSlotRightFielder; ++slot) {
        bool used = true;
        if (!mScene->GetRules()->mUnkC)
            used = slot == INFIELD_PITCHER;
        else if (!mScene->GetRules()->mUnk4) {
            if (slot != INFIELD_PITCHER && slot != INFIELD_CATCHER)
                used = false;
        }
        if (used) {
            cPlayer* player = mScene->GetLineupPlayer(4, slot);
            if (player) {
                bool moved = player->mSlot != slot;
                mScene->AssignPlayerSlot(player, slot);
                PlaceFielder(player, moved, spotMode);
            }
        }
    }
}

// Clears what the fielder was watching and about to throw, and gives them a new command where one
// is needed: to go to their spot, or to the dugout once the game is over. The pitcher needs one
// unless they are in animation 6, the catcher unless they are in one of their three resting
// animations, and anybody when move is set or the play is over.
void cFielderAIPrivate::PlaceFielder(cPlayer* player, bool move, int spotMode)
{
    player->SetModelNoPose(0);
    player->mWatchedBall = 0;
    player->SetThrowReceiver(0);
    player->mThrowKind = 0;
    bool needsCommand = false;
    if (move)
        needsCommand = true;
    if (mScene->mUnk700->mUnk418)
        needsCommand = true;
    if (player->mSlot == INFIELD_PITCHER) {
        if (!IsAnimationCode6(player, 0))
            needsCommand = true;
    } else if (player->mSlot == INFIELD_CATCHER) {
        int animation = player->mNodes618[0]->mKindId;
        if (animation != 0x0AA2B889 && animation != 0xB3991323 && animation != 0xC3FB7E21)
            needsCommand = true;
    }
    if (needsCommand) {
        if (mScene->mBackend->IsGameOver() == 1) {
            cFielderCommand* command = mCommands.Get(player->mInt460);
            RunToDugout(command, player);
            PerformCommand(command, player);
        } else {
            cFielderCommand* command = mCommands.Get(player->mInt460);
            MoveToSpot(command, player, spotMode);
            PerformCommand(command, player);
        }
    }
}

// Refreshes a defensive assignment with the default option.
void cFielderAIPrivate::RefreshDefaultDefensiveAssignments()
{
    PlaceFielders(0);
}

// Clears the last play's assignments and puts the fielders in place for the next one.
void cFielderAIPrivate::ResetForPlay()
{
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    ClearRecentFielderSlots();
    FielderReadyStances::Reset();
    cCatchGoal::LoadCatchPoints(mScene->GetLineupPlayer(4, INFIELD_PITCHER));
    if (mScene->IsGameCannon() == true)
        mMode = 9;
    else
        mMode = 1;
    PlaceFielders(1);
}

// Clears the state word this callback owns.
void cFielderAIPrivate::ClearWindupState()
{
    ClearThrows();
}

// Has the fielders settle in for the next pitch.
void cFielderAIPrivate::PreparePitch()
{
    PickoffPlan::Reset();
    FielderReadyStances::Reset();
    mMode = 2;
    PlaceFielders(1);
    cPlayer* catcher = mDefenders[INFIELD_CATCHER];
    if (catcher != 0)
        catcher->LookAtBall(0.2f, 0);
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
void cFielderAIPrivate::StartBallInPlay()
{
    mMode = 7;
}

// A second event callback that selects mode 7.
void cFielderAIPrivate::OnBatterStartsRunning()
{
    mMode = 7;
}

// Restarts the catcher's active runner-watch transition before selecting live-play mode 7.
void cFielderAIPrivate::ResetCatcherWatchForLivePlay()
{
    cPlayer* catcher = mScene->mPlayers[INFIELD_CATCHER];
    if (catcher != 0) {
        cPlayerRunnerWatch* watch = catcher;
        if ((unsigned int)watch->mInt70 - 10u <= 7u)
            watch->mInt70 = 10;
    }
    mMode = 7;
}

// Reassigns fielders after removing a runner and selects mode 8 when three outs end the half-inning.
void cFielderAIPrivate::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason)
{
    CreditOut(runner, fielder, reason);
    if (GetOutCount() > 2)
        mMode = 8;
}

// Moves fielding into the cleared-play state and updates the runner checks for the transition.
void cFielderAIPrivate::ClearPlay()
{
    mMode = 8;
    UpdateRunnerChecksForTransition();
    if (mScene->mBackend->IsHalfInningOver() == 1)
        SendFieldersToDugout();
}

// Restores the flag that also starts a new recent-fielder history.
void cFielderAIPrivate::RestoreRecentFielderFlag()
{
    RequestAssignmentReset();
}

// Takes the ball from whoever holds it and, unless the game is over, moves the team that just
// batted to its dugout.
void cFielderAIPrivate::EndHalfInning()
{
    if (mBall->mAttachedPlayer != 0)
        mBall->AttachToPlayer(0);
    if (mScene->mBackend->IsGameOver() == 0) {
        int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
        COORD3 dugout = mScene->mStadium->GetDugoutEntrance(side);
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* player = mScene->GetLineupPlayer(side, it.GetPosition());
            mScene->AssignPlayerSlot(player, 13);
            player->SetPosition(dugout);
            player->SetModelNoPose(1);
        }
        mMode = 1;
    }
}

// In the throwing game, ends the play and puts all nine fielders back.
void cFielderAIPrivate::EndGame()
{
    if (mScene->IsGameCannon()) {
        mMode = 8;
        UpdateRunnerChecksForTransition();
        if (mBall->mAttachedPlayer != 0)
            mBall->AttachToPlayer(0);
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
            PlaceFielder(fielder, true, 0);
        }
    }
}

// Gives the fielders their commands for this frame, unless the scene is between plays.
void cFielderAIPrivate::UpdateFielders()
{
    if (!mScene->IsBetweenPlays()) {
        mFielderTimeKnown = 0;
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
        if (mSituation.mAssignmentOptionsActive != 1
            && (mScene->mUnk700->mRunnerAI->HasStealStarted() != 1
                || mSituation.mInRundown != 0))
            inPlace = false;
        break;
    case 8:
        inPlace = false;
        break;
    }
    return inPlace;
}

// Applies the live-play mode-7 test when the public AI requests it.
bool cFielderAIPrivate::PassesMode7Check()
{
    return CheckMode7LivePlayState();
}

// Starts mode 4 and resets its countdown.
void cFielderAIPrivate::BeginMode4()
{
    const float initialTime = 15.0f;
    mMode = 4;
    mMode4Countdown = initialTime;
}

// How many seconds are left until the selected fielder has the ball, or 0 when a player holds it.
// It is worked out once a frame, and again as long as it is below 0.
float cFielderAIPrivate::GetFielderTimeLeft()
{
    if (!mFielderTimeKnown || !(mFielderTimeLeft >= 0.0f)) {
        float time = 0.0f;
        if (mScene->mBall->mAttachedPlayer == 0)
            time = GetSelectedFielderTimeLeft();
        mFielderTimeKnown = 1;
        mFielderTimeLeft = time;
    }
    return mFielderTimeLeft;
}

// Whether it is known when the selected fielder has the ball: always when the ball is not a hit
// one, and else once the time is worked out and not below 0.
bool cFielderAIPrivate::KnowsFielderTime()
{
    bool known = false;
    if (mScene->mBall->mAction != BALL_HIT
        || (mFielderTimeKnown != 0 && !(mFielderTimeLeft < 0.0f)))
        known = true;
    return known;
}

// Applies the private live-play flag query used by the runner.
bool cFielderAIPrivate::PassesRunnerLivePlayCheck()
{
    return HasPredictionMark();
}

// Whether a play at the base is worth making: the fielder is standing on it, or a runner is headed
// there and the fielder is within five feet of it.
bool cFielderAIPrivate::IsRunnerPlayAtBase(cPlayer* fielder, int base)
{
    if (mScene->mUnk700->mUmpireAI->GetTouchedBase(fielder) == base)
        return true;
    bool hasRunner = false;
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        RunnerForecast* runner = mSituation.mEstimates.GetRunner(slot);
        if (runner->mLastBase == base && runner->mPlayer != 0) {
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
    cPlayerAction* action = CreateFielderAction(mScene, fielder, command);
    if (action != 0)
        InstallOwnedAction(action);
}

// Starts every fielder on their chosen command. The pitcher is left alone while the pitcher's AI
// has control of them.
void cFielderAIPrivate::PerformCommands()
{
    ePositionSet set = mScene->mUnk700->mPitcherAI->HasPitcherControl() ? POSITIONS_BEHIND_PITCHER
                                                                          : POSITIONS_FIELDERS;
    for (cPositionIterator it(mScene, set); it.GetPosition() != cPositionIterator::END;
         ++it) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            PerformCommand(mCommands.Get(it.GetPosition()), fielder);
    }
}

// Empties the command of every fielder in the lineup.
void cFielderAIPrivate::ResetCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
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
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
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
    FielderReadyStances::Reset();
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            fielder->cPlayerRunnerWatch::ResetSelection();
            fielder->mWallCheckPosition = fielder->mPosition;
            fielder->SetModelNoPose(0);
            bool atSpot = WaitForPitch(command, fielder) == 0;
            inPlace = (inPlace != 0) & (atSpot != 0);
            if (fielder->mInt460 == INFIELD_PITCHER)
                pitcherInPlace = atSpot;
        }
    }
    if (beforePitch == 1) {
        if (pitcherInPlace == true && !mScene->mUnk700->mPitcherAI->HasPitcherControl())
            mScene->mUnk700->mPitcherAI->TakePitcherControl();
        if (inPlace == true)
            mMode = 3;
    }
}

// Starts a fresh play in the throwing practice and has the cannon shoot when it has taken aim.
void cFielderAIPrivate::ChooseGameCannonCommands()
{
    ResetAssignments();
    FielderReadyStances::Reset();
    ClearPrimaryFielderSlots();
    ClearSecondaryFielderSlots();
    cFielderGameCannon* cannon = mScene->mGameCannon;
    if (cannon->IsAimed() == 1)
        cannon->FireIfAimed();
    mMode = 7;
}

// Has the fielders wait in place once the pitcher is ready, and gives the pitcher the ball.
void cFielderAIPrivate::ChoosePitchReadyCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            WaitForPitch(command, fielder);
    }
    if (mScene->GetRules()->mUnk4 == 1) {
        cBallActor* ball = mScene->mBall;
        cPlayer* pitcher = mScene->GetLineupPlayer(4, INFIELD_PITCHER);
        if (ball->mAttachedPlayer != pitcher) {
            ball->SetPosition(pitcher->mPosition);
            ball->AttachToPlayer(pitcher);
            mScene->mUnk700->mFielderAI->ForgetRecentFielders();
        }
        UpdatePickoff();
    }
    mScene->mUnk700->mPitcherAI->TakePitcherControl();
}

// Has the fielders get set while the pitcher winds up. The release starts the pitch mode.
void cFielderAIPrivate::ChooseWindupCommands(cFielderCommandSet* commands)
{
    bool released = mScene->mBall->mAction == 2;
    if (released == true) {
        mMode = 6;
        ResetAssignments();
        mPitchPending = released;
        mPitchCatchPoint = gZeroCoord3;
        mPitchCatchTime = -99.0f;
        mPitchCatch = 0;
    }
    for (cPositionIterator it(mScene, POSITIONS_BEHIND_PITCHER);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            WaitForRelease(command, fielder);
    }
    CoverSteals(commands);
    ChargeForBunt(commands);
}

// Has the catcher receive the pitch while the other fielders hold their ready stance.
void cFielderAIPrivate::ChoosePitchCommands(cFielderCommandSet* commands)
{
    for (cPositionIterator it(mScene, POSITIONS_BEHIND_PITCHER);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            if (it.GetPosition() == INFIELD_CATCHER)
                ReceivePitch(command, fielder);
            else
                HoldReadyStance(command, fielder);
        }
    }
    CoverSteals(commands);
    ChargeForBunt(commands);
}

// Lets the live play decide what the fielders do, in the modes that play balls out.
void cFielderAIPrivate::ChooseLivePlayCommands(cFielderCommandSet* commands)
{
    if (mScene->GetRules()->mUnk4 == 1) {
        KeepFieldersOffWalls();
        if (mScene->mUnk700->mUmpireAI->IsBallCallTimerExpired() == 1)
            UpdateRunnerChecksForTransition();
        UpdateLivePlay(commands);
    }
}

// Ends the play: the fielders leave after the third out and otherwise go back to their spots.
void cFielderAIPrivate::ChooseDeadBallCommands(cFielderCommandSet* commands)
{
    FielderReadyStances::Reset();
    KeepFieldersOffWalls();
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0) {
            if (GetOutCount() > 2)
                RunToDugout(command, fielder);
            else
                LeaveDeadBall(command, fielder);
        }
    }
}

// Counts down mode 4 while the fielders return to their spots, and starts the ready mode once all
// of them are in place.
void cFielderAIPrivate::ChooseMode4Commands(cFielderCommandSet* commands)
{
    bool inPlace = true;
    FielderReadyStances::Reset();
    KeepFieldersOffWalls();
    if (mMode4Countdown > 0.0f)
        mMode4Countdown -= 1.0f / 60.0f;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cFielderCommand* command = commands->Get(it.GetPosition());
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        fielder->mWallCheckPosition = fielder->mPosition;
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
    command->SetDestination(spot.Coords);
    command->SetDirection(facing);
}

// Sends the fielder off to the dugout: at a walk after the game, a jog from the infield, and a run
// from more than 140 feet out.
void cFielderAIPrivate::RunToDugout(cFielderCommand* command, cPlayer* fielder)
{
    int pace = 1;
    COORD3 dugout = mScene->mStadium->GetDugoutEntrance(fielder->mInt708);
    if (mScene->mBackend->IsGameOver() == 1)
        pace = 0;
    else if (GroundLengthSquared(Flatten(fielder->GetPosition())) > 1680.0f * 1680.0f)
        pace = 2;
    else if (fielder->mInt460 == INFIELD_PITCHER
             && GroundLengthSquared(Flatten(fielder->GetPosition()))
                    < kNearMoundDistance * kNearMoundDistance)
        pace = 0;
    command->mCode = 38;
    command->SetDestination(dugout);
    command->mPace = pace;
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
            float distance = GroundLengthSquared(Subtract(last->GetDestination(), spot.Coords));
            if (distance < tolerance) {
                COORD3 lastFacing = last->GetDirection();
                COORD3 facing = GetFacing(fielder, spot.Coords, spot.mUnkC);
                float alignment = DotProduct(lastFacing, facing);
                keepsCommand = alignment > 0.99f;
            }
        }
    }
    if (keepsCommand == true || mScene->GetRules()->mUnk80) {
        *command = *mCommands.Get(fielder->mInt460);
    } else if (state == 2) {
        command->mCode = 9;
        command->SetDestination(spot.Coords);
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        command->mAllowance = 11;
        if (fielder->mInt460 == INFIELD_PITCHER) {
            command->mStartPace = 1;
            command->mPace = 1;
        } else {
            command->mStartPace = 3;
            command->mPace = 3;
        }
    } else {
        command->mCode = 6;
        command->mPace = 2;
        command->SetDestination(spot.Coords);
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        if (fielder->mInt460 != INFIELD_PITCHER && state == 0 && spot.mUnkC == 0)
            RollReady(fielder->mInt460, 1);
    }
    return state;
}

// Gets the fielder set during the windup: on a pitchout they face home from where they
// stand, and otherwise they hurry to their spot.
void cFielderAIPrivate::WaitForRelease(cFielderCommand* command, cPlayer* fielder)
{
    if (mScene->mUnk700->mPitcherAI->mDelivery.mPitchout) {
        command->mCode = 4;
        command->mPace = 3;
        command->SetDirection(GetFacing(fielder, Flatten(fielder->GetPosition()), 0));
        RollReady(fielder->mInt460, 0);
    } else {
        FielderSpot spot = GetSpot(fielder->mInt460, 2);
        if (IsNearSpot(fielder, spot.Coords) == 1) {
            command->mCode = 4;
            command->mPace = 3;
            command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
            if (spot.mUnkC == 0)
                RollReady(fielder->mInt460, 0);
        } else {
            command->mCode = 8;
            command->SetDestination(spot.Coords);
            command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
        }
    }
}

// The catcher's part of a pitch. When the pitch is let go, they plan to reach for it 3 feet toward
// the mound and 2 feet up. Where the hand gets in the catching animation decides at which point of
// its flight, from 0.4 to 1.4 seconds on, the ball is met, and ChooseCatch says what becomes of it.
// A ball they block is met a foot in front of them, and the point of a miss that does no harm is up
// to a foot off to each side and in depth. Until then they catch the pitch (command 14), or once it
// is hit get ready for the play (command 3). It is over when they have the ball, or a twelfth of a
// second after its time. Then the controller shakes for a caught ball, and an event tells whether a
// steal has started. The umpire hears of any pitch that was not held, unless it was a pitchout or
// did no harm. A held pitch stays with the catcher. Any other puts the ball in play, unless it did
// no harm.
void cFielderAIPrivate::ReceivePitch(cFielderCommand* command, cPlayer* catcher)
{
    float now = mScene->GetFrameTime();
    cBallActor* ball = mScene->mBall;
    if (mPitchPending == 1) {
        mPitchPending = 0;
        float time = 0.0f;
        const float from = 0.4f;
        const float to = 1.4f;
        COORD3 direction = Negate(kHomeToMound);
        float reach = 36.0f;
        COORD3 target = Subtract(catcher->GetPosition(), Scale(direction, reach));
        float height = 24.0f;
        target.y = height;
        COORD3 glove;
        ball->FindNearestTime(target, from, to, &glove, 0);
        cPlayerAction* action = catcher->TakePooledActions(1);
        cCatchGoal* goal = action->StartCatch();
        goal->SetTimeLeft(0.0f);
        goal->SetDestination(glove);
        goal->SetFacing(direction, gZeroCoord3);
        goal->SelectAnimation(kCatchPitch);
        goal->SetPace(kPaceSprint);
        goal->SetStartPace(kPaceSprint);
        goal->SetAllowance(9);
        COORD3 hand;
        float eventTime;
        if (!action->PredictEvent(4, &eventTime, &hand, 0, 0))
            hand = glove;
        ReturnOwnedActionChain(action);
        time = ball->FindNearestTime(hand, from, to, &mPitchCatchPoint, 0);
        float bounce = ball->FindNextEventTime(FLIGHT_GROUND, from);
        bool inDirt = bounce != -1.0f && bounce < time + 1.0f / 60.0f;
        bool runnerOn = false;
        for (int base = BASE_THIRD; base >= BASE_FIRST; base--) {
            if (mScene->GetBaseRunner(base))
                runnerOn = true;
        }
        float distance = DistanceSquared(target, mPitchCatchPoint);
        mPitchCatch = ChooseCatch(distance, catcher, runnerOn, inDirt);
        if (mPitchCatch == PITCH_CATCH_BLOCKED) {
            reach = 12.0f;
            COORD3 point = Subtract(catcher->GetPosition(), Scale(direction, reach));
            time = ball->FindNearestTime(point, from, to, &mPitchCatchPoint, 0);
        } else if (mPitchCatch == PITCH_CATCH_HARMLESS) {
            COORD3 miss = gZeroCoord3;
#line 1884 "/mvp2004/source/common/ai/fielder/fielderaiprivate.cpp"
            miss.x = mScene->RandomFloat(24.0f, __FILE__, __LINE__) + -12.0f;
            miss.z = mScene->RandomFloat(24.0f, __FILE__, __LINE__) + -12.0f;
            AddTo(mPitchCatchPoint, miss);
        }
        mPitchCatchTime = now + time;
    }
    bool caught = ball->mAttachedPlayer == catcher;
    if (caught || now > mPitchCatchTime + 5.0f / 60.0f) {
        if (caught)
            RumbleForCatch(mScene->GetControllerSlot(4), ball->mReleaseSpeed * (1.0f / 17.6f));
        if (mPitchCatch != PITCH_CATCH_HELD && mPitchCatch != PITCH_CATCH_PITCHOUT
            && mPitchCatch != PITCH_CATCH_HARMLESS)
            mScene->mUnk700->mUmpireAI->OnCatcherMissedPitch();
        int stealing = mScene->mUnk700->mRunnerAI->HasStealStarted();
        mScene->mUnk700->OnEvent8017B5F4(stealing);
        if (mPitchCatch != PITCH_CATCH_HELD) {
            if (mPitchCatch != PITCH_CATCH_HARMLESS)
                mScene->mUnk700->StartBallInPlay(mPitchCatch);
        } else {
            ball->AttachToPlayer(catcher);
        }
    } else {
        FielderSpot spot = GetSpot(catcher->mInt460, 2);
        if (ball->mAction == BALL_HIT) {
            command->mCode = 3;
            command->mPace = kPaceSprint;
            command->SetDirection(GetFacing(catcher, spot.Coords, spot.mUnkC));
        } else {
            command->mCode = 14;
            command->SetDestination(spot.Coords);
            command->SetDirection(GetFacing(catcher, spot.Coords, spot.mUnkC));
            command->mPace = kPaceSprint;
            command->SetCatchPoint(mPitchCatchPoint);
            command->SetTime(mPitchCatchTime);
            command->mPlayKind = mPitchCatch;
        }
    }
}

// Keeps the fielder where they are, facing home, with a chance of settling into the ready stance.
void cFielderAIPrivate::HoldReadyStance(cFielderCommand* command, cPlayer* fielder)
{
    command->mCode = 4;
    command->mPace = 3;
    command->SetDirection(GetFacing(fielder, fielder->mPosition, 0));
    RollReady(fielder->mInt460, 0);
}

// What a fielder does once a play is over. The fielder the user has, and the one the game moves,
// run the way the stick is pushed, or stand and face the ball. After a foul ball that has not been
// caught up or stopped, the others keep what they do while the ball is on its way over the wall.
// When it does not go over the wall, those within 30 feet of the rest of its path do so, except the
// catcher. After that they jog to their spot. After any other play they walk to their standard
// spot. The catcher waits while the ball cannot be played, and gets another word in the command
// when the batter was hit. With the rules' mUnk80 set the pitcher keeps the last command, and the
// others get command 4 in place of 9.
void cFielderAIPrivate::LeaveDeadBall(cFielderCommand* command, cPlayer* fielder)
{
    if (mScene->GetRules()->mUnk80 && fielder && fielder->mSlot == kSlotPitcher)
        return;
    if (fielder->IsPrimaryFielder() || fielder->IsSecondaryFielder()) {
        COORD3 point = gNoCoords;
        float push = 0.0f;
        COORD3 pickupPoint = gNoCoords;
        float pickupPush = 0.0f;
        int moves = ReadStickPoint(fielder->mInt460, &point, &push);
        bool picksUp = IsFieldingControl189Active(fielder->mInt460, &pickupPoint, &pickupPush);
        command->mCode = 42;
        command->mPace = kPaceRun;
        command->mStartPace = 2;
        command->mAllowance = 5;
        if (moves == 1) {
            command->SetDestination(point);
            command->SetRunSpeed(push);
            command->SetDirection(Subtract(point, Flatten(fielder->GetPosition())));
        } else {
            command->SetDestination(Flatten(fielder->GetPosition()));
            command->SetRunSpeed(0.0f);
            command->SetDirection(Subtract(Flatten(mScene->mBall->mPosition),
                                           Flatten(fielder->GetPosition())));
        }
        command->mStickPickup = picksUp;
        command->SetHasDirection(1);
        return;
    }
    int end = mScene->mUnk700->mUmpireAI->GetPlayEndCode();
    FielderSpot spot;
    cBallActor* ball = mScene->mBall;
    int pose = ball->mPoseState;
    float overWall = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
    int pace;
    if (end == PLAY_END_FOUL) {
        if (pose != BALL_CAUGHT_UP && pose != BALL_STOPPED) {
            if (overWall != -1.0f) {
                if (ball->mFlightTime < overWall)
                    return;
            } else if (fielder->mSlot != kSlotCatcher) {
                FielderSlotRules rules;
                cBallActor* ball = mScene->mBall;
                COORD3 from = ball->GetPositionAfter(0.0f);
                COORD3 to = ball->GetPositionAfter(ball->GetRemainingTime());
                if (from != to) {
                    COORD3 nearest = rules.FindNearestPointOnPath(fielder, from, to);
                    const float reach = FEET_SQUARED(30.0f);
                    if (GroundLengthSquared(Subtract(Flatten(fielder->GetPosition()), nearest))
                        < reach)
                        return;
                }
            }
        }
        spot = GetSpot(fielder->mInt460, 1);
        pace = kPaceJog;
    } else {
        spot = GetStandardSpot(fielder->mInt460, 0);
        pace = kPaceWalk;
    }
    if (fielder->mInt460 == INFIELD_CATCHER && !fielder->mScene->mBall->IsPlayable())
        return;
    if (!mScene->GetRules()->mUnk80)
        command->mCode = 9;
    else
        command->mCode = 4;
    command->mStartPace = 1;
    command->mAllowance = 5;
    command->mPace = pace;
    command->SetDestination(spot.Coords);
    command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
    if (fielder->mInt460 == INFIELD_CATCHER && end == PLAY_END_HIT_BATTER)
        command->mStartPace = 3;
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
        command->mPace = 2;
        command->SetDirection(GetFacing(fielder, spot.Coords, spot.mUnkC));
    } else {
        atSpot = 0;
        if (mMode4Countdown > 0.0f)
            command->mCode = 7;
        else
            command->mCode = 2;
        command->SetDestination(spot.Coords);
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
            cStandGoal* goal = GetStandGoal(fielder->GetFirstAction());
            bool settled = false;
            if (goal != 0)
                settled = !goal->IsTurning();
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
    if (mScene->mUnk700->mFielderAI->GetMode() == 2 && distance >= 48.0f * 48.0f) {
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
        facing = mScene->mUnk700->mPitcherAI->GetPitchDirection();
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

// Has the pitcher throw to a base when the user asks for it, when a runner is caught between bases
// on a steal, or when the CPU's pickoff plan comes due.
void cFielderAIPrivate::UpdatePickoff()
{
    mScene->mUnk700->mDefStrategy->SetCoverageOverride(0, -1);
    cPlayer* holder = mScene->mBall->mAttachedPlayer;
    if (mScene->IsPlayHeld() == 0 && holder != 0 && holder->mInt460 == INFIELD_PITCHER
        && GetOutCount() <= 2 && mScene->mUnk700->mUmpireAI->GetDecisionPhase() != 2) {
        bool throwing = false;
        int base = -1;
        int stealing = mScene->mUnk700->mRunnerAI->HasStealStarted();
        if (mScene->GetControllerSlot(4) != -1) {
            int asked = -1;
            float unused = 0.0f;
            int safe = 0;
            if (ReadPickoffInput(-1, &asked, &unused, &safe) == 1) {
                if (asked == BASE_HOME && !stealing)
                    asked = -1;
                if (asked != -1) {
                    throwing = true;
                    SetPickoff(asked, stealing, safe);
                }
            }
        } else {
            if (stealing == 1) {
                int targets[NUM_BASES];
                FieldBase i;
                for (i = BASE_FIRST; i < NUM_BASES; ++i)
                    targets[i] = 0;
                for (int slot = kSlotRunnerThird; slot >= kSlotBatter; slot--) {
                    cPlayer* runner = mScene->GetPlayer(slot);
                    if (runner != 0) {
                        int next = runner->cPlayerRunner::GetAdvanceBase();
                        if (runner->GetTargetBase() != next && next != -1)
                            targets[next] = 1;
                    }
                }
                for (i = BASE_HOME; i >= BASE_FIRST; --i) {
                    if (targets[i] == 1) {
                        throwing = true;
                        SetPickoff(i, 1, 0);
                        break;
                    }
                }
            }
            if (throwing == false) {
                base = ChooseBase();
                if (base != -1) {
                    if (IsCoverTime() == 1)
                        mScene->mUnk700->mDefStrategy->SetCoverageOverride(1, base);
                    if (IsThrowTime() == 1) {
                        int safe = RollSafe(base);
                        throwing = true;
                        SetPickoff(base, 0, safe);
                    }
                }
            }
        }
        if (throwing == true) {
            mScene->mUnk700->SetFieldingMode7(mPredictions.mAction.mBase);
            AddThrow();
        }
    }
}

// Sends a fielder to each base a runner is stealing, except when the runners go with a full count
// and two out.
void cFielderAIPrivate::CoverSteals(cFielderCommandSet* commands)
{
    if (mScene->mUnk700->mRunnerAI->HasStealStarted() == 1) {
        int stealing[NUM_BASES];
        FieldBase base;
        for (base = BASE_FIRST; base < NUM_BASES; ++base)
            stealing[base] = 0;
        for (base = BASE_HOME; base > BASE_FIRST; --base) {
            if (mScene->mUnk700->mRunnerAI->GetRunnerStealingTo(base) != 0) {
                stealing[base] = 1;
                mPredictions.mStealTargets[base] = 1;
            }
        }
        cInGameState* game = mScene->mBackend->mGame.mState;
        if (game->GetBalls() > 2 && game->GetStrikes() >= *gStrikesForOut - 1 && game->GetOuts() > 1)
            return;
        for (base = BASE_FIRST; base < NUM_BASES; ++base) {
            if (stealing[base] == 1) {
                int slot = mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);
                if (slot != INFIELD_CATCHER) {
                    cFielderCommand* command = commands->Get(slot);
                    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
                    COORD3 spot = GetBaseCoverSpot(base, mScene->mBall, fielder, 0);
                    command->mCode = 33;
                    command->mStartPace = 3;
                    command->mAllowance = 10;
                    command->mPace = 4;
                    command->SetDestination(spot);
                    command->SetDirection(GetFacing(fielder, spot, 0));
                    command->mBase = base;
                    command->mPlayKind = 4;
                    mSituation.mBaseAssignments90.SetSlot(base, slot);
                }
            }
        }
    } else {
        for (FieldBase base = BASE_HOME; base >= BASE_FIRST; --base)
            mPredictions.mStealTargets[base] = 0;
    }
}

// Brings a corner infielder in when the batter may bunt: the first baseman under the two bunt
// alignments, otherwise the third baseman unless a runner on second holds them.
void cFielderAIPrivate::ChargeForBunt(cFielderCommandSet* commands)
{
    if (mScene->mMode == 0 && mScene->mUnk700->mUnk3A4->IsBatterKind() == 1) {
        int alignment = mScene->mUnk700->mDefStrategy->GetInfieldAlignment();
        if (alignment == 12 || alignment == 13)
            ChargeCorner(commands, INFIELD_FIRSTBASE);
        else if (mScene->mPlayers[kSlotRunnerSecond] == 0)
            ChargeCorner(commands, INFIELD_THIRDBASE);
    }
}

// Sends the first or third baseman toward the plate.
void cFielderAIPrivate::ChargeCorner(cFielderCommandSet* commands, int slot)
{
    cFielderCommand* command = commands->Get(slot);
    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
    COORD3 spots[2] = {
        { 120.0f, 0.0f, 360.0f },
        { 360.0f, 0.0f, 60.0f },
    };
    COORD3 spot = gZeroCoord3;
    if (slot == INFIELD_FIRSTBASE)
        spot = spots[0];
    else if (slot == INFIELD_THIRDBASE)
        spot = spots[1];
    command->mCode = 5;
    command->mPace = 2;
    command->mStartPace = 2;
    command->mAllowance = 5;
    command->SetDestination(spot);
    command->SetDirection(GetFacing(fielder, spot, 0));
    command->mBase = BASE_HOME;
    command->mPlayKind = 0;
}

// What becomes of a pitch the batter lets by, for the squared distance between it and the point
// the catcher reaches for. A ball within 3 feet that is not in the dirt is always caught, and one
// 3.5 feet away or more never is. In between, and in the dirt, they roll for it. With no runner on
// and not two strikes it does not matter where the ball goes: one in the dirt counts as any other,
// and a miss is harmless. A pitchout is always just that.
int cFielderAIPrivate::ChooseCatch(float distance, cPlayer* catcher, int runnerOn, int inDirt)
{
    bool twoStrikes = mScene->mBackend->mGame.mState->GetStrikes() == 2;
    if (!runnerOn && !twoStrikes)
        inDirt = 0;
    int kind;
    if (mScene->mUnk700->mPitcherAI->IsPitchout() == 1) {
        kind = PITCH_CATCH_PITCHOUT;
    } else if (distance < FEET_SQUARED(3.0f) && !inDirt) {
        kind = PITCH_CATCH_HELD;
    } else if (distance < FEET_SQUARED(3.5f)) {
        if (!RollCatch(distance, catcher, inDirt)) {
            if (!runnerOn && !twoStrikes)
                kind = PITCH_CATCH_HARMLESS;
            else
                kind = inDirt == 1 ? PITCH_CATCH_NOT_BLOCKED : PITCH_CATCH_MISSED;
        } else {
            kind = inDirt == 1 ? PITCH_CATCH_BLOCKED : PITCH_CATCH_HELD;
        }
    } else {
        if (!runnerOn && !twoStrikes)
            kind = PITCH_CATCH_HARMLESS;
        else
            kind = PITCH_CATCH_OUT_OF_REACH;
    }
    return kind;
}

// Rolls whether the catcher stops a pitch that is hard to catch. The better they field the better
// the odds: 20 to 60 percent for a ball in the dirt within 3 feet, 10 to 40 percent for one
// further off, and 30 to 60 percent for one that is not in the dirt.
bool cFielderAIPrivate::RollCatch(float distance, cPlayer* catcher, int inDirt)
{
    const float nearMost = 60.0f;
    const float nearLeast = 20.0f;
    const float farMost = 40.0f;
    const float farLeast = 10.0f;
    const float airMost = 60.0f;
    const float airLeast = 30.0f;
    float chance = 0.0f;
    if (inDirt) {
        if (distance < FEET_SQUARED(3.0f))
            chance = nearLeast + (nearMost - nearLeast) * catcher->GetFielding();
        else
            chance = farLeast + (farMost - farLeast) * catcher->GetFielding();
    } else {
        chance = airLeast + (airMost - airLeast) * catcher->GetFielding();
    }
#line 2702 "/mvp2004/source/common/ai/fielder/fielderaiprivate.cpp"
    return catcher->mScene->RandomFloat(100.0f, __FILE__, __LINE__) < chance;
}

// Holds every fielder off the walls and fences.
void cFielderAIPrivate::KeepFieldersOffWalls()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder != 0)
            fielder->KeepOffWalls();
    }
}

// Has the other fielders cover for one the batted ball hurt.
void cFielderAIPrivate::OnFielderHurt(cPlayer* fielder, int kind)
{
    ReplaceHurtFielder(fielder, kind);
}

// Shakes the controller when a pitch reaches the catcher's glove, harder for a faster pitch.
void cFielderAIPrivate::RumbleForCatch(int controller, float speed)
{
    if (controller != -1) {
        float strength = speed * 0.01f;
        strength = strength > 1.0f ? 1.0f : strength < 0.5f ? 0.5f : strength;
        StartControllerRumble(controller, RUMBLE_GAME, 8, strength);
    }
}

// Works out where a fielder who waits for the ball should look: at home plate for a pitch, and at
// the ball itself on commands 35 and 36. A hit ball is looked for where it will be once it can be
// fielded. A ball that nobody fields by hand and that drops from above ten feet or stays under 12
// is taken at the time worked out for the fielder; for a user it is taken as it falls below ten
// feet, or where it is now when it stays low. Any other hit ball is taken where it stops. A throw
// counts only above 7,744 inches a second: then it is its target, or the ball when the target is
// within 14,400 inches of the fielder. Returns whether there is such a point.
static bool FindBallWaitPoint(cTPScene* scene, cPlayer* fielder, cFielderCommand* command,
                              COORD3* point)
{
    if (!scene || !fielder)
        return false;
    cBallActor* ball = scene->mBall;
    if (!ball)
        return false;
    bool found = false;
    if (ball->mAction == BALL_PITCHED) {
        found = true;
        *point = gZeroCoord3;
    } else if (command->mCode == 35) {
        found = true;
        *point = ball->mPosition;
    } else if (command->mCode == 36) {
        found = true;
        *point = ball->mPosition;
    } else if (ball->mAction == BALL_HIT) {
        float fallTime = ball->GetFallBelowTenFeetTime();
        float peak = ball->GetPeakHeight();
        if (scene->GetControllerSlot(4) == -1) {
            if (fallTime > 0.0f || peak < 12.0f * 12.0f) {
                found = true;
                float time = scene->mUnk700->mFielderAI->GetFielderTimeLeft();
                *point = ball->GetPositionAfter(time);
            } else {
                found = true;
                *point = ball->GetPositionAfter(ball->GetRemainingTime());
            }
        } else {
            if (fallTime > 0.0f) {
                found = true;
                float time = fallTime - ball->mFlightTime;
                *point = ball->GetPositionAfter(time);
            } else if (peak < 12.0f * 12.0f) {
                found = true;
                *point = ball->mPosition;
            } else {
                found = true;
                *point = ball->GetPositionAfter(ball->GetRemainingTime());
            }
        }
    } else if (ball->mAction == BALL_THROWN) {
        COORD3 target = ball->mThrowTarget;
        if (FlatLength(ball->GetVelocityAfter(0.0f)) > 88.0f * 88.0f) {
            if (Sqrt(FlatDistanceSquared(target, fielder->mPosition)) > 120.0f * 120.0f)
                *point = target;
            else
                *point = ball->mPosition;
            found = true;
        }
    }
    return found;
}

// Commands 0, 1, 18 and 19 give the fielder nothing to do.
cPlayerAction* NoFielderAction(cTPScene*, cPlayer*, cFielderCommand*)
{
    return 0;
}

// Command 2: puts the fielder at the destination at once and has them stand there.
cPlayerAction* PlaceFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    if (command->mHasDirection == 1) {
        float heading = GetHeading(command->GetDirection());
        PlacePlayer(fielder, command->GetDestination(), &heading);
    } else {
        PlacePlayer(fielder, command->GetDestination(), 0);
    }

    cPlayerAction* action = fielder->TakePooledActions(1);
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, command->GetDestination()));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return action;
}

// Command 3: the fielder stands where they are.
cPlayerAction* HoldFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action = fielder->TakePooledActions(1);
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return action;
}

// Command 4: the fielder turns on the spot in the command's move mode, or mode 20 without one.
cPlayerAction* TurnFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    int mode = 20;
    if (command->mMoveMode)
        mode = command->mMoveMode;
    move->SetMode(mode);
    move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Commands 5, 38 and 46: the fielder runs to the destination, then stands.
cPlayerAction* RunFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cRunGoal* move = first->StartMovement4();
    move->SetDestination(command->GetDestination());
    if (command->mArrivalTime > 0.0f)
        move->SetTimeToArrive(command->mArrivalTime);
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 6: the fielder goes to the destination by the arrival time, then stands.
cPlayerAction* MoveFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    if (command->mArrivalTime > 0.0f)
        move->SetArrivalTime(command->mArrivalTime);
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 7: as command 9, but the move has its own fixed setup values.
cPlayerAction* MoveFielderAction7(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    first->SetPace(2);
    first->SetStartPace(1);
    first->SetAllowance(4);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 8: moves the fielder to the destination in mode 20 with fixed setup values.
cPlayerAction* MoveFielderAction8(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetMode(20);
    move->SetDirection(command->GetDirection());
    move->SetFlags13And14();
    first->SetPace(2);
    first->SetStartPace(2);
    first->SetAllowance(10);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 9: moves the fielder to the destination facing the command's direction, then stands.
cPlayerAction* MoveFielderAction9(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 10: sends the player back to the pitcher's rubber, facing home.
cPlayerAction* ReturnToRubberAction(cTPScene*, cPlayer* fielder, cFielderCommand*)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    first->StartMovement4()->SetDestination(kMoundPosition)->SetDirection(kMoundToHome);
    first->SetPace(1);
    first->SetStartPace(1);
    first->SetAllowance(10);

    cPlayerAction* action = first->GetNext();
    action->StartStand()->SetPose(kPoseMound)->SetDirection(kMoundToHome);
    action->SetPace(1);
    action->SetStartPace(1);
    return first;
}

// Command 11: sends the fielder to cover a base. For plays 2 and 3 they wait there reaching for
// the ball, and the move ends 0.4 seconds before it arrives; for the others, 0.3 seconds before.
cPlayerAction* CoverBaseAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cPlayerAction* action;
    if (command->GetPlayKind() == 3 || command->GetPlayKind() == 2) {
        cMoveGoal* move = first->StartMove();
        move->SetDestination(command->GetDestination())->SetMode3()
            ->SetDirection(command->GetDirection());
        if (command->mTime > 0.0f) {
            float time = command->mTime - 0.4f;
            move->SetArrivalTimeAtRunRate(time);
        }
        first->SetPace(command->mPace);
        first->SetStartPace(command->mStartPace);
        first->SetAllowance(command->mAllowance);

        action = first->GetNext();
        cStandGoal* goal = action->StartStand();
        goal->SetPose(kPoseHoldGlove)->SetDirection(command->GetDirection());
        goal->SetBasePoint(command->mBase, command->GetDestination());
        action->SetPace(command->mPace);
        action->SetStartPace(command->mStartPace);
        action->SetAllowance(command->mAllowance);
    } else {
        cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
        if (command->mBase != -1)
            move->SetMode1();
        if (command->mHasDirection == 1)
            move->SetDirection(command->GetDirection());
        if (command->mTime > 0.0f) {
            float time = command->mTime - 0.3f;
            move->SetArrivalTimeAtRunRate(time);
        }
        first->SetPace(command->mPace);
        first->SetStartPace(command->mStartPace);
        first->SetAllowance(command->mAllowance);

        action = first->GetNext();
        cStandGoal* goal = action->StartStand();
        goal->SetPose(ChooseStandPose(fielder, gNoCoords));
        if (command->mHasDirection == 1)
            goal->SetDirection(command->GetDirection());
        action->SetPace(3);
        action->SetStartPace(command->mStartPace);
        action->SetAllowance(command->mAllowance);
    }
    return first;
}

// Command 12: turns the fielder toward the ball and keeps them facing it.
cPlayerAction* FaceBallAction12(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    const COORD3& position = fielder->mPosition;
    COORD3 direction = Subtract(scene->mBall->mPosition, position);
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDirection(direction);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(kPoseStand);
    goal->SetDirection(direction);
    action->SetPace(4);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 13: turns the fielder toward the ball and keeps them facing it.
cPlayerAction* FaceBallAction13(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    const COORD3& position = fielder->mPosition;
    COORD3 direction = Subtract(scene->mBall->mPosition, position);
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDirection(direction);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(kPoseStand);
    goal->SetDirection(direction);
    action->SetPace(4);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 14: catches the ball as it is moving at the catch time, with the animation picked by the
// play.
cPlayerAction* CatchBallAction14(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    int flag12 = 0;
    COORD3 velocity =
        scene->mBall->GetVelocityAfter(command->mTime - scene->mFrameCount * (1.0f / 60.0f));
    cCatchGoal* catchGoal = action->StartCatch();
    catchGoal->SetDestination(command->GetCatchPoint());
    catchGoal->SetTime(command->mTime);
    catchGoal->SetFacing(command->GetDirection(), velocity);
    int animation = kCatchUnset;
    switch (command->GetPlayKind()) {
    case 11:
        animation = kCatchPitch;
        break;
    case 12:
        animation = kCatchPitch3;
        flag12 = 1;
        break;
    case 13:
        animation = kCatchPitch;
        flag12 = 1;
        break;
    case 14:
        animation = kCatchPitch4;
        break;
    case 15:
        animation = kCatchPitchBlock;
        break;
    case 16:
        animation = kCatchPitch7;
        flag12 = 1;
        break;
    case 17:
        animation = kCatchPitch6;
        break;
    }
    catchGoal->SelectAnimation(animation);
    if (flag12)
        catchGoal->EnableFlag12();
    action->SetPace(3);
    action->SetStartPace(3);
    action->SetAllowance(9);

    action = action->GetNext();
    action->StartStand()->SetPose(kPoseCatcherCrouch);
    return first;
}

// Command 15: catches the ball at the catch point.
cPlayerAction* CatchBallAction15(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    int flag18 = command->GetTaskKind() == 7;
    cCatchGoal* catchGoal = first->StartCatch()->SetTime(command->mTime)->SetDestination(point);
    if (command->mHasDirection == 1)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    if (flag18 == 1)
        catchGoal->EnableFlag18();
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Commands 16 and 17: catches the ball at the catch point with the command's catch options.
cPlayerAction* CatchBallAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal = first->StartCatch();
    catchGoal->SetTime(command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection == 1)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    if (command->GetTaskKind() == 9)
        catchGoal->SelectCatch26(command->mUnk94);
    catchGoal->SetFlag23(command->GetPlayKind() == 20);
    catchGoal->SetFlag16(command->mUnk8C);
    catchGoal->SetFlag15(command->mUnk90);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(action->mOwner, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 20: catches the ball at a wall, given by the way out of it and a point on it.
cPlayerAction* CatchBallAction20(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 firstPoint = command->GetWallPoint();
    COORD3 secondPoint = command->GetOtherWallPoint();
    cCatchGoal* catchGoal = first->StartCatch();
    catchGoal->SetTime(command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    catchGoal->SetWall(firstPoint, secondPoint);
    catchGoal->SetFlag23(command->GetPlayKind() == 20);
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);
    if (command->mHasDirection)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal =
        action->StartStand()->SetPose(ChooseStandPose(action->mOwner, gNoCoords));
    if (command->mHasDirection)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 21: leaps at a wall, given as for command 20, to catch the ball.
cPlayerAction* CatchBallAction21(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 firstPoint = command->GetWallPoint();
    COORD3 secondPoint = command->GetOtherWallPoint();
    cCatchGoal* catchGoal = first->StartCatch();
    catchGoal->SetTime(command->mTime)->SetDestination(command->GetCatchPoint())
        ->SetWallLeap(firstPoint, secondPoint);
    if (command->mHasDirection == 1)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal =
        action->StartStand()->SetPose(ChooseStandPose(action->mOwner, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 22: moves the fielder to the destination by the arrival time and leaves the movement
// allowance alone.
cPlayerAction* MoveFielderAction22(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    if (command->mArrivalTime > 0.0f)
        move->SetArrivalTimeAtRunRate(command->mArrivalTime);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    return first;
}

// Command 23: goes for the ball at the catch point and fails to catch it.
cPlayerAction* CatchBallAction23(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    COORD3 point = command->GetCatchPoint();
    cPlayerAction* first = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal =
        first->StartCatch()->SetTime(command->mTime)->SetDestination(point)->EnableFlag12();
    if (command->mHasDirection)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 25: throws to another player, who starts to watch for the ball. For values 1 and 2 the
// throw also knows the runner from first.
cPlayerAction* ThrowToPlayerAction(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    cThrowGoal* throwGoal = action->StartThrow();
    throwGoal->SetDestination(point);
    throwGoal->SelectAnimation(command->mAnimation);
    throwGoal->SetDirection(command->GetDirection());
    if (command->GetTaskKind() == 1 || command->GetTaskKind() == 2)
        throwGoal->SetTargetPlayer(scene->GetPlayer(10));
    if (command->GetTaskKind() != 4) {
        cPlayer* target = command->mTargetPlayer;
        fielder->SetThrowReceiver(target);
        fielder->mThrowKind = kThrowFielder;
        target->SetThrowAimPoint(point);
    }

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    return first;
}

// Command 26: throws to a point on the field.
cPlayerAction* ThrowToPointAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    COORD3 point = command->GetCatchPoint();
    cThrowGoal* throwGoal = action->StartThrow();
    throwGoal->SetDestination(point);
    throwGoal->SelectAnimation(command->mAnimation);
    throwGoal->SetDirection(command->GetDirection());
    fielder->mThrowKind = kThrowFielder;
    fielder->mPos91C = point;

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    return first;
}

// Command 27: makes a play at a base. The fielder runs to the base unless the play is 1, 4 or 7,
// then takes the ball. After play 7 they step onto the bag.
cPlayerAction* PlayAtBaseAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    int returnToBase = command->GetPlayKind() == 7;
    int inPlace = command->GetPlayKind() == 1 || command->GetPlayKind() == 4;
    int flag18 = command->GetPlayKind() == 8;

    cPlayerAction* action;
    cPlayerAction* first;
    if (inPlace == 1)
        first = action = fielder->TakePooledActions(2);
    else
        first = action = fielder->TakePooledActions(3);
    if (!returnToBase && !inPlace) {
        cMoveGoal* move = action->StartMove();
        move->SetDestination(command->GetDestination());
        move->SetDirection(command->GetDirection());
        move->SetPace(command->mPace);
        move->SetStartPace(command->mStartPace);
        float lead = 0.0f;
        float extraLead = 0.0f;
        float stretchLead = 0.4f;
        float baseLead = 0.3f;
        float playLead8 = 0.5f;
        float playExtraLead8 = 0.5f;
        if (command->GetPlayKind() == 3 || command->GetPlayKind() == 2) {
            lead = stretchLead;
            extraLead = 0.4f;
            move->SetMode3();
        } else if (command->GetPlayKind() == 8) {
            lead = playLead8;
            extraLead = playExtraLead8;
            move->SetMode1();
        } else {
            lead = baseLead;
            extraLead = 0.3f;
            move->SetMode1();
        }
        move->SetArrivalTime(command->mTime - (lead + extraLead));
        action = action->GetNext();
    }

    cCatchGoal* catchGoal = action->StartCatch();
    cBasePlaySetup setup;
    setup.mUnk20 = command->GetPlayKind();
    setup.mUnk28 = command->mUnkA0;
    setup.mUnk2C = command->mUnkA4;
    setup.mUnk24 = command->mUnk9C;
    setup.mHeading = GetHeading(command->GetDirection());
    setup.mBasePoint = command->GetDestination();
    setup.mUnk10 = gNoCoords;
    catchGoal->SetBasePlay(setup);
    if (command->GetPlayKind() == 3 || command->GetPlayKind() == 2)
        catchGoal->SetBase(command->mBase);
    else if (flag18 == 1)
        catchGoal->EnableFlag18();
    catchGoal->SetTime(command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);

    action = action->GetNext();
    if (returnToBase == 1) {
        cMoveGoal* move = action->StartMove();
        move->SetDestination(kBasePositions[command->mBase]);
        action = action->GetNext();
    }
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 24: stands the fielder in pose 12.
cPlayerAction* PoseFielderAction(cTPScene*, cPlayer* fielder, cFielderCommand*)
{
    cPlayerAction* action = fielder->TakePooledActions(1);
    action->StartStand()->SetPose(kPoseCatcherStand);
    return action;
}

// Command 28: plays a throw animation with no target.
cPlayerAction* ThrowAnimationAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cThrowGoal* throwGoal = first->StartThrow();
    throwGoal->SelectAnimation(command->mAnimation);
    throwGoal->SetPlaysOnlyAnimation(1);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    return first;
}

// Command 29: sends the fielder to a base, then has them catch the ball there. The play picks how
// the catch uses the base.
cPlayerAction* MoveAndCatchAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(3);
    cMoveGoal* move = action->StartMove()->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    if (command->mTime > 0.0f) {
        float time = command->mTime - 0.4f;
        move->SetArrivalTimeAtRunRate(time);
    }
    if (command->GetPlayKind() == 3 || command->GetPlayKind() == 2)
        move->SetMode3();
    else
        move->SetMode1();
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(4);

    action = action->GetNext();
    cCatchGoal* catchGoal = action->StartCatch();
    catchGoal->SetTime(command->mTime);
    catchGoal->SetDestination(command->GetCatchPoint());
    catchGoal->SetFacing(command->GetDirection(), gZeroCoord3);
    if (command->mUnk94)
        catchGoal->EnableFlag12();
    int base = command->mBase;
    switch (command->GetPlayKind()) {
    case 1:
        break;
    case 4:
    case 5:
        catchGoal->CatchForBase(base);
        break;
    case 3:
        catchGoal->CatchForBaseMode0At(base, command->GetDestination());
        break;
    case 2:
        catchGoal->CatchForBaseMode1At(base, command->GetDestination());
        break;
    }
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 30: moves the fielder toward another player, then keeps pace with that player.
cPlayerAction* MeetPlayerAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(3);
    COORD3 destination = command->GetDestination();
    COORD3 direction = Subtract(command->mTargetPlayer->mPosition, destination);
    first->StartMove()
        ->SetDestination(destination)
        ->SetRunnerToTag(command->mTargetPlayer)
        ->SetMode(20)
        ->SetDirection(direction);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(6);

    cPlayerAction* action = first->GetNext();
    action->StartPlayerMove()->SetDestination(destination)
        ->SetDirection(direction)
        ->SetAlternatePlayer(command->mTargetPlayer, 0);
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(6);

    cPlayerAction* last = action->GetNext();
    cStandGoal* goal = last->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    last->SetPace(command->mPace);
    last->SetStartPace(command->mStartPace);
    last->SetAllowance(command->mAllowance);
    if (command->mHasDirection)
        goal->SetDirection(command->GetDirection());
    return first;
}

// Command 31: the fielder follows another player, then stands.
cPlayerAction* FollowPlayerAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cFollowGoal* follow = first->StartPlayerMove();
    follow->SetAlternatePlayer(command->mTargetPlayer, 1);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(6);

    cPlayerAction* action = first->GetNext();
    action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords))
        ->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 32: runs the fielder to a base. Without a direction they end up facing the rubber.
cPlayerAction* RunToBaseAction32(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    fielder->cPlayerRunner::mInt30 = command->mBase;
    cMoveGoal* move = action->StartMove();
    move->SetBase(command->mBase)->SetMode2();
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    if (command->mMoveMode == 23)
        move->SetMode23();
    else if (command->mMoveMode == 22)
        move->SetMode22();
    else
        move->SetMode2();
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(6);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1) {
        goal->SetDirection(command->GetDirection());
    } else {
        COORD3 direction = Subtract(kMoundPosition, GetBasePosition(command->mBase));
        goal->SetDirection(direction);
    }
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 33: sends the fielder to a spot to wait for the ball, facing where it will come from.
cPlayerAction* AwaitBallAction(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    COORD3 direction = command->GetDirection();
    COORD3 ballPoint = gZeroCoord3;
    if (FindBallWaitPoint(scene, fielder, command, &ballPoint) == 1)
        direction = Subtract(ballPoint, command->GetDestination());

    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    int hasPoint = 0;
    int stretch;
    int key;
    if (command->GetPlayKind() == 2 || command->GetPlayKind() == 3) {
        stretch = 1;
        key = kPoseHoldGlove;
        hasPoint = 1;
    } else {
        stretch = 0;
        key = ChooseStandPose(fielder, gNoCoords);
    }
    cMoveGoal* move = action->StartMove();
    move->SetDestination(command->GetDestination());
    if (stretch == 1)
        move->SetMode3();
    else
        move->SetMode1();
    move->SetDirection(direction);
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(11);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(key);
    if (hasPoint == 1)
        goal->SetBasePoint(command->mBase, command->GetDestination());
    else
        goal->SetBase(command->mBase);
    goal->SetDirection(direction);
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 34: as command 6, with the direction set before the arrival time.
cPlayerAction* MoveFielderAction34(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove()->SetDestination(command->GetDestination());
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    if (command->mArrivalTime > 0.0f)
        move->SetArrivalTime(command->mArrivalTime);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 35: moves the fielder to the destination and leaves them in pose 1.
cPlayerAction* MoveFielderAction35(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(kPoseStand);
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 36: moves the fielder to the destination and leaves them in pose 1.
cPlayerAction* MoveFielderAction36(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(kPoseStand);
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 37: moves the fielder to the destination with fixed setup values.
cPlayerAction* MoveFielderAction37(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    cMoveGoal* move = first->StartMove();
    move->SetDestination(command->GetDestination());
    move->SetDirection(command->GetDirection());
    first->SetPace(2);
    first->SetStartPace(2);
    first->SetAllowance(10);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 39: a controlled fielder goes for the ball, by a point for setup value 6 and by a
// direction for the others.
cPlayerAction* PickUpBallAction39(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    COORD3 position = fielder->mPosition;
    if (command->mAllowance == 6) {
        cUserPickupBallGoal* pickup = action->StartPickup()->SetRunSpeedScale(command->mRunSpeed);
        pickup->StoreDestination(command->GetDestination());
    } else {
        COORD3 direction = Subtract(command->GetDestination(), position);
        action->StartPickup()->SetHeading(direction)->SetRunSpeedScale(command->mRunSpeed);
    }
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 40: moves the fielder to a spot and records the base it belongs to.
cPlayerAction* MoveToBaseAction40(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    fielder->cPlayerRunner::mInt30 = command->mBase;
    first->StartMove()->SetDestination(command->GetDestination());
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(6);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 41: catches the ball at the catch point. A faster fielder gets a different setup value.
cPlayerAction* CatchBallAction41(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal =
        action->StartCatch()->SetTime(command->mTime)->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    if (command->mRunSpeed > 0.5f)
        action->SetPace(4);
    else
        action->SetPace(3);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(action->mOwner, gNoCoords));
    return first;
}

// Command 42: a controlled fielder goes for the ball. The pickup flag is passed on only while
// nobody holds the ball.
cPlayerAction* PickUpBallAction42(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    cBallActor* ball = scene->mBall;
    COORD3 position = fielder->mPosition;
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cUserPickupBallGoal* pickup = action->StartPickup();
    pickup->SetHeading(Subtract(command->GetDestination(), position));
    pickup->SetRunSpeedScale(command->mRunSpeed);
    if (!ball->mAttachedPlayer)
        pickup->SetStickPickup(command->mStickPickup);
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    return first;
}

// Command 43: plays catch animation 14, at the catch point when there is a catch time.
cPlayerAction* CatchBallAction43(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cCatchGoal* catchGoal = action->StartCatch()->SelectAnimation(kCatchRunningFast);
    if (command->mTime > 0.0f)
        catchGoal->SetTime(command->mTime)->SetDestination(command->GetCatchPoint());
    if (command->mHasDirection == 1)
        catchGoal->SetFacing(command->GetDirection(), command->GetVelocity());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);

    action = action->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(action->mOwner, gNoCoords));
    return first;
}

// Command 44: runs the fielder to a base in the command's move mode.
cPlayerAction* RunToBaseAction44(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    fielder->cPlayerRunner::mInt30 = command->mBase;
    cMoveGoal* move = action->StartMove();
    move->SetBase(command->mBase);
    move->SetMode2();
    move->SetPace(command->mPace);
    move->SetStartPace(command->mStartPace);
    move->SetAllowance(6);
    if (command->mHasDirection == 1)
        move->SetDirection(command->GetDirection());
    if (command->mMoveMode == 22)
        move->SetMode22();
    else if (command->mMoveMode == 23)
        move->SetMode23();

    action = action->GetNext();
    cStandGoal* goal = action->StartStand()->SetPose(ChooseStandPose(fielder, gNoCoords));
    if (command->mHasDirection == 1)
        goal->SetDirection(command->GetDirection());
    action->SetPace(command->mPace);
    action->SetStartPace(command->mStartPace);
    action->SetAllowance(command->mAllowance);
    return first;
}

// Command 45: a controlled fielder goes for the ball in the command's pickup mode.
cPlayerAction* PickUpBallAction45(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* first = fielder->TakePooledActions(2);
    COORD3 position = fielder->mPosition;
    COORD3 destination = command->GetDestination();
    float runSpeed = command->mRunSpeed;
    COORD3 direction = Subtract(destination, position);
    first->StartPickup()
        ->SetHeading(direction)
        ->SetRunSpeedScale(runSpeed)
        ->SetRunner(command->mTargetPlayer);
    first->SetPace(command->mPace);
    first->SetStartPace(command->mStartPace);
    first->SetAllowance(command->mAllowance);

    cPlayerAction* action = first->GetNext();
    cStandGoal* goal = action->StartStand();
    goal->SetPose(ChooseStandPose(fielder, gNoCoords));
    return first;
}

// Command 47: the fielder does one short animation, then stands.
cPlayerAction* StartGestureAction(cTPScene*, cPlayer* fielder, cFielderCommand* command)
{
    cPlayerAction* action;
    cPlayerAction* first = action = fielder->TakePooledActions(2);
    cGestureGoal* goal = action->StartGesture();
    if (command->mUnkA8 == 1)
        goal->SetGesture(8);
    else
        goal->SetGesture(9);

    action = action->GetNext();
    action->StartStand();
    return first;
}

// Builds the actions for one command code.
typedef cPlayerAction* (*FielderActionCreator)(cTPScene* scene, cPlayer* fielder,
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
    StartGestureAction,    // 47
};

// Turns a fielder's command into animation actions, unless it already carries some.
cPlayerAction* CreateFielderAction(cTPScene* scene, cPlayer* fielder, cFielderCommand* command)
{
    if (command->mAction)
        return command->mAction;
    return sFielderActionCreators[command->mCode](scene, fielder, command);
}

const char* cInfieldStrategyCoords::sClassName = "cInfieldStrategyCoords";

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
    return new (cMemHeap::sMain) cInfieldStrategyCoords;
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
        coords.x *= 12.0f;
        coords.z *= 12.0f;
        coords.y = 0.0f;
    }
    return coords;
}

int cInfieldStrategyCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cInfieldOverrideCoords::sClassName = "cInfieldOverrideCoords";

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
    return new (cMemHeap::sMain) cInfieldOverrideCoords;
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
        coords.x *= 12.0f;
        coords.z *= 12.0f;
        coords.y = 0.0f;
    }
    return coords;
}

int cInfieldOverrideCoords::Index(int position)
{
    if (position >= INFIELD_PITCHER && position <= INFIELD_SHORTSTOP)
        return position;
    return INFIELD_PITCHER;
}

const char* cOutfieldStrategyCoords::sClassName = "cOutfieldStrategyCoords";

const char* gOutfieldDepthNames[5] = { "Uncalculated", "Auto", "None", "Play Deep",
                                       "Play Shallow" };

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
    return new (cMemHeap::sMain) cOutfieldStrategyCoords;
}

void cOutfieldStrategyCoords::Register()
{
    RegisterCoords();
}

void cOutfieldStrategyCoords::OnLoaded(unsigned int nameHash)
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

COORD3 cOutfieldStrategyCoords::GetCoords(cTPScene* scene, int position, int depthSetting)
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

COORD3 cOutfieldStrategyCoords::CalcCoords(cTPScene* scene, OutfieldSpot spot, int depthSetting)
{
    const float kRayLength = 6000.0f;
    const float kShallowest = 1800.0f;
    const float kWarningTrack = 144.0f;
    COORD3 from;
    COORD3 to;
    COORD3 hit;
    COORD3 coords;
    COORD3 outVec;
    float sinAngle, cosAngle, fence, range, dist, outA, outC, depth;
    int outB;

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

cDefensiveAlignments::cDefensiveAlignments(cTPScene* scene) : mAlignmentScene(scene)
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
    cDefStrategyMgr* strategy = mAlignmentScene->mUnk700->mDefStrategy;
    int infield = strategy->GetInfieldAlignment();
    int override = strategy->GetInfieldOverride();
    int outfield = strategy->GetOutfieldAlignment();
    int depthSetting = strategy->GetOutfieldDepth();

    if (mAlignmentScene->mMode == 9) {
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
        cDefStrategyMgr* strategy = mAlignmentScene->mUnk700->mDefStrategy;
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
        spot.Coords = mOutfield[outfield]->GetCoords(mAlignmentScene, position, depthSetting);
        break;
    }
    return spot;
}

// Where each infielder plays to take a throw at the base next to them (kDutyCoverBase), in inches.
const COORD3 cDefensiveAlignments::sCoverBaseSpots[] = {
    {  120.0f, 0.0f, 1140.0f },  // first base
    {  900.0f, 0.0f, 1200.0f },  // second base
    { 1140.0f, 0.0f,  120.0f },  // third base
    { 1200.0f, 0.0f,  900.0f }   // shortstop
};

// Where an infielder stands when UsesFixedSpot says so. The first baseman holds a runner on here.
const COORD3 cDefensiveAlignments::sFixedSpots[] = {
    {  132.0f, 0.0f, 1044.0f },  // first base
    {  900.0f, 0.0f, 1200.0f },  // second base
    { 1140.0f, 0.0f,  192.0f },  // third base
    { 1260.0f, 0.0f, 1140.0f }   // shortstop
};

// The two sides of each base that a fielder covers it from, inside and outside the diamond.
const COORD3 cDefensiveAlignments::sCoverSpots[NUM_BASES][2] = {
    { {   36.0f, 0.0f, 1044.0f }, {  -36.0f, 0.0f, 1080.0f } },
    { { 1056.0f, 0.0f, 1044.0f }, { 1116.0f, 0.0f, 1104.0f } },
    { { 1044.0f, 0.0f,   36.0f }, { 1116.0f, 0.0f,    0.0f } },
    { {   24.0f, 0.0f,   36.0f }, {  -36.0f, 0.0f,  -24.0f } },
};

// The bases at the corners of the diamond, first to home, in inches.
const COORD3 cDefensiveAlignments::sBaseCoords[] = {
    {    0.0f, 0.0f, 1080.0f },
    { 1080.0f, 0.0f, 1080.0f },
    { 1080.0f, 0.0f,    0.0f },
    {    0.0f, 0.0f,    0.0f }
};

// Two feet from each base toward the one before it. First is the start of the path.
const COORD3 cDefensiveAlignments::sTowardPrevious[] = {
    {    0.0f, 0.0f, 1080.0f },
    { 1056.0f, 0.0f, 1080.0f },
    { 1080.0f, 0.0f,   24.0f },
    {   24.0f, 0.0f,    0.0f }
};

// Two feet from each base toward the one after it. Home is the end of the path.
const COORD3 cDefensiveAlignments::sTowardNext[] = {
    {   24.0f, 0.0f, 1080.0f },
    { 1080.0f, 0.0f, 1056.0f },
    { 1056.0f, 0.0f,    0.0f },
    {    0.0f, 0.0f,    0.0f }
};

// A foot inside each base along both axes. Home stays at the origin.
const COORD3 cDefensiveAlignments::sInsideBaseCoords[] = {
    {   12.0f, 0.0f, 1068.0f },
    { 1068.0f, 0.0f, 1068.0f },
    { 1068.0f, 0.0f,   12.0f },
    {    0.0f, 0.0f,    0.0f }
};

// Where a fielder stands to cover a base for a throw: the side the ball comes from, or the side
// position is already on.
COORD3 cDefensiveAlignments::GetBaseCoverSpot(int base, cBallActor* ball, cPlayer* fielder,
                                              const COORD3* position)
{
    COORD3 from = mAlignmentScene->mUnk700->mFielderAI->GetLivePlayCoveragePoint(ball, fielder, base);
    int side = 0;
    int onSide = 0;
    if (position != 0) {
        if (LengthSquared(Subtract(*position, sCoverSpots[base][0])) < 6.0f * 6.0f) {
            side = 0;
            onSide = 1;
        }
        if (LengthSquared(Subtract(*position, sCoverSpots[base][1])) < 6.0f * 6.0f) {
            side = 1;
            onSide = 1;
        }
    }
    return sCoverSpots[base][PickCoverSide(base, from, side, onSide)];
}

// The base at the corner of the diamond, in inches. Bases start with first at 0.
COORD3 cDefensiveAlignments::GetBaseCoords(int base)
{
    return sBaseCoords[base];
}

// Two feet toward the preceding or following base. First and home are the ends of the path.
COORD3 cDefensiveAlignments::GetOffsetBaseCoords(int base, bool towardPrevious)
{
    if (towardPrevious == true)
        return sTowardPrevious[base];
    return sTowardNext[base];
}

// One foot inward along both axes for first through third. Home stays at the origin.
COORD3 cDefensiveAlignments::GetInsideBaseCoords(int base)
{
    return sInsideBaseCoords[base];
}

// Where a fielder stands to relay a throw to a base: on the line between the base and the ball, 155
// feet from the ball, or as near to that as the limits for the base and that part of the outfield
// allow.
COORD3 cDefensiveAlignments::GetCutoffSpot(int base, int slot, const COORD3 point)
{
    cPlayer* fielder = mAlignmentScene->GetLineupPlayer(4, slot);
    float nearest = 0.0f;
    float farthest = 0.0f;
    {
        const float limits[4][3][2] = {
            { { 1440.0f, 1500.0f }, { 1020.0f, 1440.0f }, { 540.0f, 1080.0f } },
            { { 600.0f, 900.0f }, { 600.0f, 840.0f }, { 600.0f, 900.0f } },
            { { 540.0f, 1080.0f }, { 1140.0f, 1440.0f }, { 1140.0f, 1500.0f } },
            { { 1380.0f, 1500.0f }, { 1800.0f, 2100.0f }, { 1380.0f, 1500.0f } }
        };
        COORD3 first = { 90.0f, 1.0f, 65.0f };
        COORD3 second = { 65.0f, 1.0f, 90.0f };
        int third;
        if (GetSide(first, point) < 0.0f)
            third = 0;
        else if (GetSide(second, point) < 0.0f)
            third = 1;
        else
            third = 2;
        nearest = limits[base][third][0];
        farthest = limits[base][third][1];
    }
    COORD3 way = Subtract(point, kBasePositions[base]);
    float distance = Length(way);
    float reach = 0.0f;
    float throwDistance = fielder->GetFieldingTuning()->GetRelayFeet() * 12.0f;
    const float margin = 300.0f;
    throwDistance += margin;
    if (distance - throwDistance < nearest)
        reach = nearest;
    else if (distance - throwDistance > farthest)
        reach = farthest;
    else
        reach = distance - throwDistance;
    way = Normalize(way);
    COORD3 spot = Add(kBasePositions[base], Scale(way, reach));
    return spot;
}

// Where a second fielder stands in line with the one who relays a throw to a base: 130 feet from the
// ball, within limits of its own.
COORD3 cDefensiveAlignments::GetTrailSpot(int base, int slot, const COORD3 point)
{
    cPlayer* fielder = mAlignmentScene->GetLineupPlayer(4, slot);
    float nearest = 0.0f;
    float farthest = 0.0f;
    {
        const float limits[4][3][2] = {
            { { 1440.0f, 1500.0f }, { 1020.0f, 1440.0f }, { 540.0f, 1080.0f } },
            { { 600.0f, 900.0f }, { 600.0f, 840.0f }, { 600.0f, 900.0f } },
            { { 540.0f, 1080.0f }, { 1140.0f, 1440.0f }, { 1440.0f, 1500.0f } },
            { { 480.0f, 720.0f }, { 720.0f, 840.0f }, { 480.0f, 720.0f } }
        };
        COORD3 first = { 90.0f, 1.0f, 65.0f };
        COORD3 second = { 65.0f, 1.0f, 90.0f };
        int third;
        if (GetSide(first, point) < 0.0f)
            third = 0;
        else if (GetSide(second, point) < 0.0f)
            third = 1;
        else
            third = 2;
        nearest = limits[base][third][0];
        farthest = limits[base][third][1];
    }
    COORD3 way = Subtract(point, kBasePositions[base]);
    float distance = Length(way);
    float reach = 0.0f;
    if (distance - fielder->GetFieldingTuning()->GetRelayFeet() * 12.0f < nearest)
        reach = nearest;
    else if (distance - fielder->GetFieldingTuning()->GetRelayFeet() * 12.0f > farthest)
        reach = farthest;
    else
        reach = distance - fielder->GetFieldingTuning()->GetRelayFeet() * 12.0f;
    way = Normalize(way);
    COORD3 spot = Add(kBasePositions[base], Scale(way, reach));
    return spot;
}

COORD3 cDefensiveAlignments::GetJobSpot(int position, int job)
{
    if (job == kDutyCoverBase)
        return sCoverBaseSpots[position - INFIELD_FIRSTBASE];
    cAIManager* ai = mAlignmentScene->mUnk700;
    cBallActor* ball = mAlignmentScene->mBall;
    cFielderAI* fielders = ai->mFielderAI;
    cPlayer* fielder = mAlignmentScene->GetLineupPlayer(4, position);
    int coverage = ai->mDefStrategy->GetCoverageJobIndex(position);
    return fielders->GetCoverageJobSpot(ball, fielder, coverage, 4, 10);
}

COORD3 cDefensiveAlignments::GetFixedSpot(int position, int job, int infield, int override)
{
    return sFixedSpots[position - INFIELD_FIRSTBASE];
}

// Which side of a base to cover for a throw from a point: 1, outside the diamond, when the throw
// comes from beyond the base, and 0 when it comes from inside. A fielder already on one side stays
// there while the throw comes from within four feet of the line between the two.
int cDefensiveAlignments::PickCoverSide(int base, const COORD3& from, int side, int onSide)
{
    float margin = 0.0f;
    int picked = 0;
    switch (base) {
    case BASE_FIRST:
    case BASE_THIRD: {
        const float x = base == BASE_FIRST ? -36.0f : 1116.0f;
        const float z = base == BASE_FIRST ? 1116.0f : -36.0f;
        const float alongX = base == BASE_FIRST ? x - from.x : from.x - x;
        const float alongZ = base == BASE_FIRST ? from.z - z : z - from.z;
        if (alongX > 0.0f && alongZ > 0.0f) {
            picked = 1;
            margin = alongZ > alongX ? alongX : alongZ;
        } else {
            picked = 0;
            margin = alongX < alongZ ? -alongX : -alongZ;
        }
        break;
    }
    case BASE_SECOND:
    case BASE_HOME: {
        const float baseDepth = kBasePositions[base].x + kBasePositions[base].z;
        const float depth = from.x + from.z;
        const float past = base == BASE_SECOND ? depth - baseDepth : baseDepth - depth;
        if (past > 0.0f) {
            margin = past;
            picked = 1;
        } else {
            margin = -past;
            picked = 0;
        }
        break;
    }
    }
    if (onSide == 1 && picked != side) {
        const float keep = 48.0f;
        if (margin < keep)
            picked = side;
    }
    return picked;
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

// Empties the primary list and takes the mark for it off all nine fielders.
void cFielderAIPrivate::ClearPrimaryFielderSlots()
{
    mPrimaryFielderCount = 0;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder)
            fielder->mFlag71C_4000 = 0;
    }
}

// Adds an unlisted defensive slot and marks its player for the primary assignment.
void cFielderAIPrivate::AddPrimaryFielderSlot(int slot)
{
    if (mPrimaryFielderCount < 3 && !HasPrimaryFielderSlot(slot)) {
        mPrimaryFielderSlots[mPrimaryFielderCount++] = slot;
        mScene->GetLineupPlayer(4, slot)->mFlag71C_4000 = 1;
    }
}

// The fielder slot at index on the list checked first when choosing a fielder.
int cFielderAIPrivate::GetPrimaryFielderSlot(int index)
{
    return mPrimaryFielderSlots[index];
}

// Tests the primary list when the live-play scene has an active fielding slot.
bool cFielderAIPrivate::HasActivePrimaryFielderSlot(int slot)
{
    if (!IsUserFielding())
        return false;
    return HasPrimaryFielderSlot(slot);
}

// Empties the secondary list and takes the mark for it off all nine fielders.
void cFielderAIPrivate::ClearSecondaryFielderSlots()
{
    mSecondaryFielderCount = 0;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, it.GetPosition());
        if (fielder)
            fielder->mFlag71C_2000 = 0;
    }
}

// Adds an unlisted defensive slot and marks its player for the secondary assignment.
void cFielderAIPrivate::AddSecondaryFielderSlot(int slot)
{
    if (mSecondaryFielderCount < 3 && !HasSecondaryFielderSlot(slot)) {
        mSecondaryFielderSlots[mSecondaryFielderCount++] = slot;
        mScene->GetLineupPlayer(4, slot)->mFlag71C_2000 = 1;
    }
}

// The fielder slot at index on the second list.
int cFielderAIPrivate::GetSecondaryFielderSlot(int index)
{
    return mSecondaryFielderSlots[index];
}

// Tests the secondary list when the live-play scene has an active fielding slot.
bool cFielderAIPrivate::HasActiveSecondaryFielderSlot(int slot)
{
    if (!IsUserFielding())
        return false;
    return HasSecondaryFielderSlot(slot);
}

// Turns the stick into a direction on the field as the user sees it, or zero inside the dead zone.
// Returns whether the stick is pushed.
int cFielderAIPrivate::ReadStickDirection(COORD3* direction, float deadZone)
{
    int pushed = 0;
    int controller = mScene->GetControllerSlot(4);
    float heading = GetSampledViewHeading(controller);
    float angle = ReadControllerAngle(controller, CONTROL_FIELDER_MOVE);
    float push = ReadControllerValue(controller, CONTROL_FIELDER_MOVE);
    if (push > deadZone) {
        pushed = 1;
        heading = -heading;
        angle = angle - 3.14159265358979323846f;
        direction->x = cosf(heading + angle);
        direction->y = 0.0f;
        direction->z = sinf(heading + angle);
    } else {
        *direction = gZeroCoord3;
    }
    return pushed;
}

// Reads the point 20 feet from the fielder the way the stick is pushed, and how far it is pushed.
// With the stick at rest the point is where the fielder stands. Returns whether it is pushed.
int cFielderAIPrivate::ReadStickPoint(int slot, COORD3* point, float* push)
{
    int pushed = 0;
    int controller = mScene->GetControllerSlot(4);
    *push = 3.0f;
    float value = ReadControllerValue(controller, CONTROL_FIELDER_MOVE);
    if (value > 1.0f)
        value = 1.0f;
    float heading = GetSampledViewHeading(controller);
    float angle = ReadControllerAngle(controller, CONTROL_FIELDER_MOVE);
    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
    const float deadZone = 0.04f;
    if (value > deadZone) {
        pushed = 1;
        heading = -heading;
        angle = angle - 3.14159265358979323846f;
        *push = value;
        point->x = cosf(heading + angle) * 240.0f;
        point->y = 0.0f;
        point->z = sinf(heading + angle) * 240.0f;
        AddTo(*point, fielder->mPosition);
    } else {
        *push = 0.0f;
        *point = fielder->mPosition;
    }
    return pushed;
}

// Always says yes. Nothing it is given is used in this build.
int cFielderAIPrivate::CanCatchAt(int, COORD3, COORD3*, float*, int*)
{
    return 1;
}

// Stores the defensive input and checks whether it crosses the fielding threshold.
bool cFielderAIPrivate::IsFieldingControl189Active(int, COORD3*, float*)
{
    int controller = mScene->GetControllerSlot(4);
    float input = ReadControllerValue(controller, CONTROL_FIELDER_RIGHT_STICK);
    SetControlInput(input);
    return input > 0.2f;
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

// Reads the base the user asks for a throw to. Returns whether it is a new choice, which leaves out
// the last one and a base the fielder can already make the play at.
bool cFielderAIPrivate::ReadThrowBase(int slot, int* base, float* unused)
{
    int controller = mScene->GetControllerSlot(4);
    *base = ReadBaseControl(controller);
    if (mScene->mBall->IsLooseInHand() == 1)
        *base = -1;
    cThrowControls& controls = mBaseControls;
    if (controls.mLastBaseControl == *base)
        return false;
    if (*base != -1) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
        if (fielder != 0 && IsRunnerPlayAtBase(fielder, *base) == 1)
            *base = -1;
    }
    *unused = 0.0f;
    if (*base != -1)
        controls.mLastBaseControl = *base;
    return *base != -1;
}

// Reads the pickoff the user asked the pitcher for. Returns whether there is one.
int cFielderAIPrivate::ReadPickoffInput(int, int* base, float*, int* safe)
{
    cPitcherAI::DeliveryInput* input = mScene->mUnk700->mPitcherAI->GetDelivery();
    *base = input->mUnk28;
    if (input->mUnk20 == 1) {
        *safe = input->mUnk24 == 1;
        return true;
    }
    return false;
}

// Fills the throw meter while the user holds the button of the base they throw to, or for no base
// one of the two cutoff buttons. A throw that has time left keeps the time the meter takes to fill
// in step with it. A pickoff counts as held until the pitcher is ready, and then takes its push
// from the pitch meter. Gives how far the meter has filled, and returns whether the button is
// still held and the meter not yet full.
bool cFielderAIPrivate::UpdateThrowMeter(float time, int slot, int base, float* push)
{
    int controller = mScene->GetControllerSlot(4);
    cPitcherAI::DeliveryInput* input = mScene->mUnk700->mPitcherAI->GetDelivery();
    bool held = false;
    if (input->mUnk20 == 1)
        held = !input->mDeliveryReady;
    if (base == -1) {
        if (IsControllerControlActive(controller, 197) == 1
            || IsControllerControlActive(controller, 198) == 1)
            held = true;
    } else if (base == BASE_FIRST) {
        if (IsControllerControlActive(controller, 192) == 1)
            held = true;
    } else if (base == BASE_SECOND) {
        if (IsControllerControlActive(controller, 193) == 1)
            held = true;
    } else if (base == BASE_THIRD) {
        if (IsControllerControlActive(controller, 194) == 1)
            held = true;
    } else if (base == BASE_HOME) {
        if (IsControllerControlActive(controller, 195) == 1)
            held = true;
    }
    cThrowControls& controls = mBaseControls;
    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
    float full = -1.0f;
    if (held == true) {
        if (time < 0.0f)
            full = controls.mFullTime;
        else
            full = controls.mHeldTime + time;
        controls.SetFullTime(full);
        controls.SetHeldTime(fielder, controls.mHeldTime + gFrameStep * (1.0f / 60.0f));
        if (controls.mHeldTime > full) {
            controls.SetHeldTime(fielder, full);
            held = false;
        }
    }
    if (input->mUnk20 == 1 && !input->mDeliveryReady) {
        mScene->mPitchMeter->UpdateDelivery(controller, input);
        *push = input->mEffectiveness;
    } else {
        *push = controls.mHeldTime / controls.mFullTime;
    }
    controls.SetPower(*push);
    return held;
}

// Has a fielder watch for a throw to the base whose control is held, unless it is ignoredBase, or
// for no base on the cancel control. Returns whether a control was held.
int cFielderAIPrivate::WatchBaseControl(int slot, int ignoredBase)
{
    int held = 0;
    int chosen = -1;
    int controller = mScene->GetControllerSlot(4);
    int controls[NUM_BASES] = { 192, 193, 194, 195 };
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
        if (IsControllerControlActive(controller, controls[base]) == 1 && ignoredBase != base) {
            chosen = base;
            held = 1;
            break;
        }
    }
    if (mBaseControls.mLastBaseControl == chosen)
        return 0;
    if (held == 0 && IsFieldingControl197Active() == 1) {
        held = 1;
        chosen = -1;
    }
    if (held == 1) {
        cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
        if (chosen == -1)
            fielder->cPlayerRunnerWatch::StartEmptySlotWindow();
        else
            fielder->cPlayerRunnerWatch::SetTimedSlot(chosen);
    }
    return held;
}

// Accepts the defending side's control 196 only while live play permits it.
bool cFielderAIPrivate::IsLivePlayControl196Active()
{
    if (IsUserFielding()) {
        int controller = mScene->GetControllerSlot(4);
        if (mScene->GetLatchedControl(controller, 196) == 1)
            return true;
    }
    return false;
}

// Reads which way the controlled fielder is pushed, past a small dead zone.
int cFielderAIPrivate::ReadFieldingDirection(COORD3* direction)
{
    const float deadZone = 0.2f;
    return ReadStickDirection(direction, deadZone);
}

// Whether the user is running the fielder to a base for the out: the fielder is within
// sRunToBaseFeet of it, the stick is pushed within 45 degrees of the way there, and a runner is on
// their way to it and still in play. Gives the base and that runner.
bool cFielderAIPrivate::ReadBaseRun(int slot, int* base, cPlayer** runner)
{
    bool running = false;
    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
    COORD3 position = fielder->mPosition;
    COORD3 way = gZeroCoord3;
    int near = -1;
    for (FieldBase i = BASE_FIRST; i < NUM_BASES; ++i) {
        way = Subtract(GetBasePosition(i), position);
        float distance = GroundLengthSquared(way);
        if (distance <= fielder->GetFieldingTuning()->GetRunToBaseDistanceSquared()) {
            near = i;
            break;
        }
    }
    if (near != -1) {
        COORD3 stick;
        const float deadZone = 0.1f;
        if (ReadStickDirection(&stick, deadZone) == 1) {
            COORD3 toBase = Normalize(way);
            float along = DotProduct(stick, toBase);
            if (along > fielder->GetFieldingTuning()->GetStickAimCosine()) {
                cPlayer* found = mScene->mUnk700->mRunnerAI->FindRunnerForMovementBase(near);
                if (found && found->CanBePutOut() == 1) {
                    running = true;
                    *base = near;
                    *runner = found;
                }
            }
        }
    }
    return running;
}

// Picks the runner for a fielder with the ball to chase: the one caught between bases if there is
// one, or else the nearest within 50 feet who can still be put out. Returns whether there is one.
bool cFielderAIPrivate::FindRunnerToChase(int slot, cPlayer** runner)
{
    bool found = false;
    const float farthest = 600.0f * 600.0f;
    COORD3 position = mScene->GetLineupPlayer(4, slot)->mPosition;
    cPlayer* nearest = 0;
    float nearestDistance = farthest;
    cPlayer* caught = 0;
    if (StartRundown(&caught) == 1) {
        nearest = caught;
        nearestDistance = FlatLengthSquared(Subtract(nearest->mPosition, position));
    } else {
        for (ePlayerSlot i = kSlotRunnerThird; i > kSlotRightFielder; --i) {
            cPlayer* player = mScene->GetPlayer((int)i);
            if (player && player->CanStillBeOut() == 1) {
                float distance = FlatLengthSquared(Subtract(player->mPosition, position));
                if (distance < nearestDistance) {
                    nearestDistance = distance;
                    nearest = player;
                }
            }
        }
    }
    if (nearest) {
        *runner = nearest;
        found = true;
    }
    return found;
}

// Reads the defensive input that can substitute for the tracked fielder's watch condition.
bool cFielderAIPrivate::IsFieldingControl197Active()
{
    int controller = mScene->GetControllerSlot(4);
    return mScene->GetLatchedControl(controller, 197) == 1;
}

// Whether the user has pressed the button to cut off a throw, the same control 197.
bool cFielderAIPrivate::IsCutoffPressed()
{
    int controller = mScene->GetControllerSlot(4);
    return mScene->GetLatchedControl(controller, 197) == 1;
}

// A latched control 199 enables a separate animation check in the active fielding task.
bool cFielderAIPrivate::IsFieldingControl199Active()
{
    int controller = mScene->GetControllerSlot(4);
    return mScene->GetLatchedControl(controller, 199) == 1;
}

// Whether control 190 is active on the defending side's controller.
bool cFielderAIPrivate::IsFieldingControl190Active()
{
    return IsControllerControlActive(mScene->GetControllerSlot(4), 190) == 1;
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
