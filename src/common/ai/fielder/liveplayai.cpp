// liveplayai.cpp: runs the fielders while the ball is in play (EA's
// /mvp2004/source/common/ai/fielder/liveplayai.cpp). The functions from 0x801F1260 through
// 0x801F683C name this file. Its first function here is the class's constructor at 0x801E92C4, and
// the next file is first named at 0x802027B0. The exact edges are not in the binary.
#include "common/ai/fielder/liveplayai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/fielder/liveplaytasks.h"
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
#include "gamelib/corelib/geometry.h"
#include "gc/exception/positioniterator.h"

extern "C" void fn_801EBEE8(cLivePlayAI* ai, cFielderCommandSet* commands);
extern "C" void fn_801EDEF4(cLivePlayAI* ai, int base, int option);
extern "C" void fn_801F0194(cLivePlayAI* fielder, int slot, int option);
extern "C" COORD3 fn_801F4A10(cLivePlayAI* ai, int base, int nextBase, const COORD3* point,
                              const COORD3* from, float distance);
extern "C" void fn_801F803C(FieldingAssignmentOptions* options, int slot);
extern "C" void fn_801F83F0(FieldingAssignmentOptions* options, int index);
extern "C" void fn_801F8530(FieldingAssignmentOptions* options, int index);
extern "C" void fn_801F86B0(FieldingAssignmentOptions* options, int slot);
extern "C" int fn_801EC944(cLivePlayAI* ai, int slot);
extern "C" void fn_801EF59C(cLivePlayAI* ai, int option);
extern "C" void fn_802296D0(cLivePlayAI* ai, int option);
extern "C" bool fn_801F4580(cLivePlayAI* ai, cPlayer* runner, int base);
extern "C" void fn_8021AA44(cLivePlayAI* ai, int base, int slot);
extern "C" void fn_8022C778(cLivePlayAI* ai, int slot, FielderTaskRecord* record);
extern "C" void fn_8022D304(cLivePlayAI* ai, int slot, FielderTaskRecord* record);
extern float lbl_8061D02C;
int CompareAssignmentOptions(const void* left, const void* right);
extern "C" void fn_801F8E50(FieldingAssignmentOptions* options);
extern "C" void fn_801F91AC(FieldingAssignmentOptions* options);
extern "C" void fn_801F9478(FieldingAssignmentOptions* options);
extern "C" AssignmentOption* fn_801FA250(FieldingAssignmentOptions* options);
extern "C" void fn_801FA73C(FieldingAssignmentOptions* options, AssignmentOption* option);
extern "C" void fn_80201864(cLivePlayAI* ai);
extern "C" void fn_80202A24(cLivePlayAI* ai);
extern "C" void fn_80202FF0(cLivePlayAI* ai);
extern "C" void fn_80203288(cLivePlayAI* ai);
extern "C" void fn_80203EA4(cLivePlayAI* ai);
extern "C" void fn_80206B08(FieldingPredictor* predictor);
extern "C" void fn_80207B00(FieldingPredictor* predictor);
extern "C" void fn_80208060(FieldingPredictor* predictor);
extern "C" void fn_8020883C(FieldingPredictor* predictor);
extern "C" void fn_80208C84(FieldingPredictor* predictor, int sliding, int option);
extern "C" CoverageJobSpot fn_8020FF00(cLivePlayAI* ai, cBallActor* ball, cPlayer* target,
                                       cPlayer* player, int job, int team,
                                       const COORD3& position, int context, int);
extern "C" void fn_802126B8(cLivePlayAI* ai, int option);
extern "C" void fn_80214040(cLivePlayAI* fielder);
extern "C" void fn_801EF460(cLivePlayAI* ai, int from, int to);
extern "C" void fn_80219328(cLivePlayAI* fielder);
extern "C" void fn_802195D4(cLivePlayAI* ai, int base);
extern "C" void fn_802197A0(cLivePlayAI* ai, int base);
extern "C" void fn_8021B6EC(cLivePlayAI* ai, int mode, int option);
extern "C" void fn_8021C4E0(cLivePlayAI* ai);

// What the fielders do in each play, and the options that go with it.
extern void (cLivePlayAI::*gPlayCoverage[70])();
extern int gPlayOptions[70];

// Starts with nobody on the ball.
cLivePlayAI::cLivePlayAI(cTPScene* scene) : cDefensiveAlignments(scene), mBaseControls(scene)
{
    Reset();
}

// Forgets the last play and who had the ball in it.
void cLivePlayAI::Reset()
{
    cLivePlayData::Reset();
    mUnkC0 = 0;
    mTimes.Reset();
    mAssistTime = 0.0f;
    mUnkEC = 0.0f;
    mPlayTimeLeft = 0.0f;
    mUnkF0 = 0.0f;
    mRecentFielders.Reset();
    mBaseControls.Reset(mScene);
    mUnkB8 = 0;
    mUnkBC = 1;
}

// Starts defensive input tracking with no active fielder or base control.
cFielderAIUnkC4::cFielderAIUnkC4(cTPScene* scene)
{
    Reset(scene);
}

// Clears the defending side's previous input before processing the next assignment.
void cFielderAIUnkC4::Reset(cTPScene* scene)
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

// Clears prior assignments and recent fielder slots when the roster changes.
void cLivePlayAI::ResetForRosterChange()
{
    ClearUpdateCounts();
    mUnkBC = 1;
    ResetAssignments();
    mRecentFielders.Reset();
}

// Drops the play in progress once the fielders are to be assigned afresh.
void cLivePlayAI::ResetAssignments()
{
    if (mUnkBC == 1) {
        mUnkBC = 0;
        mUnkC0 = 0;
        mTaskFielderSlot = 0;
        mTaskFielder = 0;
        mPlay = 0;
        mPredictions.Reset();
        mPredictions.ClearStealTargets();
        mSituation.Reset();
        ClearUpdateCounts();
        ClearTasks();
        LoadDefensiveRoster();
        mSituation.mUnk5FC.Clear();
        mBaseControls.Reset(mBaseControls.mScene);
    }
}

// Starts the recent-fielder history with no slots selected.
void cLivePlayAI::ClearRecentFielderSlots()
{
    mRecentFielders.Reset();
    mUnkBC = 1;
}

// Sets the same state flag restored when the recent-fielder slots are cleared.
void cLivePlayAI::SetUnkBC()
{
    mUnkBC = 1;
}

// Falls back to the live ball's holder when this state has no explicit selection.
int cLivePlayAI::GetSelectedFielderSlot()
{
    if (mUnkC0 != 3)
        return -1;
    int slot = mSituation.mSelectedFielderSlot;
    if (slot == -1) {
        cPlayer* holder = mBall->mAttachedPlayer;
        if (holder != 0)
            slot = holder->mInt460;
    }
    return slot;
}

// Updates the runner checks and enables the live-play flag for this transition.
void cLivePlayAI::UpdateRunnerChecksForTransition()
{
    UpdateRunnerWatches();
    FinishRunnerWatches();
    mSituation.mUnk14 = 1;
}

// Updates the runner checks on the manager's player event.
void cLivePlayAI::UpdateRunnerChecks()
{
    UpdateRunnerWatches();
    FinishRunnerWatches();
}

// The check also passes for three outs when no live-play transition is active.
bool cLivePlayAI::CheckMode7LivePlayState()
{
    int code = mSituation.mUnk0;
    if ((code >= 5 && code <= 7) || mSituation.mUnk14 == 1)
        return true;
    return GetOutCount() > 2;
}

// Takes a live play through its stages until the fielders have their commands for this frame: it
// waits for the ball, starts the play, hands out the first assignments, then follows the play.
int cLivePlayAI::UpdateLivePlay(cFielderCommandSet* commands)
{
    bool again;
    do {
        again = false;
        switch (mUnkC0) {
        case 0:
            mUnkBC = 1;
            again |= PreparePlay(commands);
            CheckPlayStart();
            break;
        case 1:
            AddPlay();
            again |= StartLivePlay(commands);
            break;
        case 2:
            again |= RestartLivePlay(commands);
            again |= ChoosePlay(commands);
            AssignFirstTasks(commands);
            break;
        case 3:
            UpdateTasks(commands);
            mUnk3A6C++;
            break;
        }
    } while (again == true);
    return 1;
}

// Hands the user's control from a middle infielder to the pitcher, when the pitcher is the fielder
// given. Returns whether it changed.
bool cLivePlayAI::SwitchToPitcher(cBallActor*, cPlayer* fielder)
{
    if (IsUserFielding() && fielder->mInt460 == INFIELD_PITCHER
        && (mSituation.mSelectedFielderSlot == INFIELD_SECONDBASE
            || mSituation.mSelectedFielderSlot == INFIELD_SHORTSTOP)) {
        SelectTaskFielder(mSituation.mSelectedFielderSlot);
        ClearSelectedTasks(0, 0);
        QueueTask41();
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mFielderAI->AddSecondaryFielderSlot(INFIELD_PITCHER);
        mSituation.mSelectedFielderSlot = INFIELD_PITCHER;
        SelectTaskFielder(INFIELD_PITCHER);
        ClearSelectedTasks(0, 0);
        fn_802296D0(this, 0);
        SetAssistTime(0.4f);
        return true;
    }
    return false;
}

// Sends a fielder after a loose ball.
void cLivePlayAI::Unk801EA36C(cBallActor*, cPlayer* fielder)
{
    ChaseLooseBall(fielder->mInt460);
}

// Has somebody else go after the ball once a fielder who was on it is hurt.
void cLivePlayAI::ReplaceHurtFielder(cPlayer* fielder, int kind)
{
    if (mSituation.mHurtFielder == 0) {
        mSituation.mHurtFielder = fielder;
        mSituation.mHurtKind = kind;
        int slot = -1;
        if (mFielderAI->mPrimaryFielderCount > 0)
            slot = mFielderAI->GetPrimaryFielderSlot(0);
        if (slot == mSituation.mHurtFielder->mInt460) {
            int next = gNextUserFielder;
            if (next == -1)
                next = FindNearestFielder(slot, 1, 0);
            SwitchFielder(next, mFielderAI->IsSceneOptionMode1() == 1);
        }
    }
}

// Whether either of the first two marks of the predictions is set, unless a user is in the field and
// the third one is too.
bool cLivePlayAI::Unk801EA458()
{
    bool set = false;
    if (mPredictions.mUnk0 != 0 || mPredictions.mUnk4 != 0)
        set = true;
    if (set == true && IsUserFielding() == 1 && mPredictions.mUnk8 == 1)
        set = false;
    return set;
}

// How long a fielder would take to run to the spot where the ball is expected, turning first.
float cLivePlayAI::EstimateFielderTravelTime(cPlayer* fielder)
{
    COORD3 from = Flatten(fielder->GetPosition());
    float heading = HeadingTo(from, mPredictions.mUnk52C);
    float distance = Sqrt(FlatDistanceSquared(from, mPredictions.mUnk52C));
    distance = distance >= 0.0f ? distance : 0.0f;
    float speed = fielder->GetFastRunSpeed();
    return fielder->GetRunTime(distance, 0, 3, 10, 1, &heading, &speed, 0);
}

// Finds the fielder nearest a point who is not one of the players given, or 0.
cPlayer* cLivePlayAI::FindNearestOtherFielder(const COORD3& point, cPlayer** excluded, int count)
{
    FielderRanking ranking(this);
    cPlayer* result = 0;
    ranking.SortByDistance(point, 1);
    for (int i = 0; i < 9; i++) {
        if (ranking.mRanks[i].mSlot == -1)
            continue;
        bool skip = false;
        for (int j = 0; j < count; j++) {
            if (ranking.mRanks[i].mSlot == excluded[j]->mInt460) {
                skip = true;
                break;
            }
        }
        if (!skip) {
            result = GetDefender(ranking.mRanks[i].mSlot);
            break;
        }
    }
    return result;
}

// Uses the first prediction while its index and time are valid, else uses the fallback.
void cLivePlayAI::GetFielderPrediction(int slot, COORD3* position, float* time)
{
    if (mPredictions.mPositions[slot].mUnk1C >= 0 &&
        !(mPredictions.mPositions[slot].mUnk18 < 0.0f)) {
        *position = mPredictions.mPositions[slot].mUnk8;
        *time = mPredictions.mPositions[slot].mUnk18;
        return;
    }
    *position = mPredictions.mPositions[slot].mUnk38;
    *time = mPredictions.mPositions[slot].mUnk44;
}

// Starts the play once the ball is in the air or loose, going by when the flight model says it
// will next touch something.
void cLivePlayAI::CheckPlayStart()
{
    cBallActor* ball = mBall;
    float remaining = ball->GetRemainingTime();
    float fourth = ball->FindNextEventTime(FLIGHT_CAUGHT_UP, ball->mFlightTime);
    float third = ball->FindNextEventTime(FLIGHT_OVER_WALL, ball->mFlightTime);
    float limit = 12.0f;
    if (!mScene->IsGameCannon() || ball->mAction == 1) {
        if (third != -1.0f && third < limit)
            limit = third + 0.5f;
        if (ball->IsPlayable()) {
            if (ball->mFlight->NeedsShortSteps(ball->mFlight->mPrediction) == 1) {
                mUnkC0 = 1;
            } else {
                if (fourth > 0.0f)
                    remaining = limit;
                if (remaining >= limit) {
                    mUnkC0 = 1;
                } else {
                    float first = ball->FindNextEventTime(FLIGHT_STOPPED, ball->mFlightTime);
                    if (first > 0.0f)
                        mUnkC0 = 1;
                }
            }
        }
        if (mSituation.mUnk4 >= 2 && mSituation.mUnk4 <= 4)
            mUnkC0 = 1;
    }
}

// Clears the last play and settles how the new one starts: with a batted ball, a ball loose from the
// catcher, or a ball in the pitcher's or the catcher's hands. Returns whether the play can start at
// once.
bool cLivePlayAI::PreparePlay(cFielderCommandSet* commands)
{
    mSituation.Reset();
    ClearUpdateCounts();
    mUnkB8 = 0;
    bool start = false;
    cBallActor* ball = mBall;
    cPlayer* holder = ball->mAttachedPlayer;
    cPlayer* pitcher = mDefenders[INFIELD_PITCHER];
    mAssistTime = -1.0f;
    mUnkF0 = -1.0f;
    mUnkEC = -1.0f;
    float limit = pitcher->GetFieldingTuning()->GetPlayTimeLimit();
    mPlayTimeLeft = limit;
    mTimes.Reset();
    mFielderAI->ClearPrimaryFielderSlots();
    mFielderAI->ClearSecondaryFielderSlots();
    int kind;
    if (holder == 0) {
        int catchCode = mScene->mUnk700->mCatchCode;
        if (ball->mAction != 1 && !mScene->IsGameCannon()) {
            if (catchCode == 10) {
                kind = 2;
                start = true;
            } else {
                kind = 4;
                start = true;
            }
        } else {
            kind = 1;
        }
    } else if (holder->mInt460 == INFIELD_PITCHER) {
        kind = 3;
        start = true;
    } else if (holder->mInt460 == INFIELD_CATCHER) {
        kind = 2;
        start = true;
    } else {
        kind = 1;
    }
    mSituation.mUnk4 = kind;
    return start;
}

// Starts a live play in the way its kind asks for. Returns whether the fielders are to act on it.
bool cLivePlayAI::StartLivePlay(cFielderCommandSet*)
{
    bool act = false;
    switch (mSituation.mUnk4) {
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
        if (mScene->mUnk700->GetBatterRunning() != 0)
            fn_80208C84(this, 0, 1);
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
bool cLivePlayAI::RestartLivePlay(cFielderCommandSet*)
{
    bool act = false;
    switch (mSituation.mUnk4) {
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

// Gives the fielders their first tasks for the play. On a batted ball it also sets how long the user
// has before the game helps their fielder.
void cLivePlayAI::AssignFirstTasks(cFielderCommandSet* commands)
{
    switch (mSituation.mUnk4) {
    case 0:
        break;
    case 1:
        if (IsUserFielding() == 1) {
            cPlayer* fielder = 0;
            for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
                 it.GetPosition() != cPositionIterator::END; ++it) {
                fielder = GetDefender(it.GetPosition());
                if (fielder != 0)
                    break;
            }
            float time = -1.0f;
            if (mFielderAI->IsSceneOptionMode1())
                time = fielder->GetFieldingTuning()->GetAssistTimeScale() * fielder->GetUserAssistTime();
            if (IsSceneOptionMode2() == 1)
                time = 90.0f;
            SetAssistTime(time);
        }
        CoverPlay(mPlay);
        break;
    case 2:
    case 3:
    case 4:
        CoverPlay(mPlay);
        break;
    }
    fn_801EBEE8(this, commands);
    mUnkC0 = 3;
    mSituation.mUnk5FC.Clear();
}

// Runs every fielder's first task for one frame. A task that is over makes room for the next one,
// and a fielder with none left gets task 41. A hurt fielder who is over seven feet from the ball,
// or whose injury is of kind 1, drops out of the play.
void cLivePlayAI::UpdateTasks(cFielderCommandSet* commands)
{
    float now = mScene->GetFrameTime();
    Unk801F7EA4();
    UpdatePlayTimeLimit();
    UpdateFielderOnBall();
    const float interval = 29.0f / 60.0f;
    float last = mSituation.mOutCandidates.mUnk0;
    if (last + interval < now && last > 0.0f) {
        UpdateRunnerWatches();
        FinishRunnerWatches();
        mSituation.mOutCandidates.SetUnk0(mScene->GetFrameTime());
    }
    if (IsUserFielding() == 1)
        mBaseControls.ClearReleasedBaseControl();
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        FielderTaskRecord* record = GetTasks(it.GetPosition());
        cFielderAIUnkC4* controls = &mBaseControls;
        if (fielder == controls->mControlledFielder && controls->mUnkC > 0.0f)
            controls->mUnkC -= gFrameStep * (1.0f / 60.0f);
        if (fielder->mFlag71C_1000)
            continue;
        if (mSituation.mHurtFielder == fielder && mSituation.mUnk64 == 0) {
            int base = mSituation.mBaseAssignments90.FindLastAssignedBase(it.GetPosition());
            if (base != -1) {
                mSituation.mBaseAssignments90.Clear(base);
                fn_801EDEF4(this, base, 0);
            }
            int backup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(it.GetPosition());
            if (backup != -1)
                mSituation.mBaseAssignmentsA4.Clear(backup);
            cBallActor* ball = mScene->mBall;
            float distance = FlatDistanceSquared(fielder->mPosition, ball->mPosition);
            const float far = 84.0f * 84.0f;
            if (distance > far || mSituation.mHurtKind == 1) {
                mSituation.mUnk64 = 1;
                if (ball->mAttachedPlayer == 0 && ball->mAction != BALL_THROWN)
                    ChaseLooseBall(it.GetPosition());
                SelectTaskFielder(it.GetPosition());
                ClearBothBaseAssignments(it.GetPosition());
                ClearSelectedTasks(1, 1);
                QueueHurtTask(mSituation.mHurtKind);
            }
        }
        if (record->mList.mCount) {
            FielderTask& task = record->mList.mTasks[0];
            if (task.mUnk9C == 1) {
                switch (task.mCode) {
                case 0:
                    task.mUnk80 = 0.001f;
                    break;
                case 1:
                    break;
                case 2:
                    UpdateTask2(it.GetPosition(), record);
                    break;
                case 3:
                    RebuildBaseTaskWithTargetPlayer(it.GetPosition(), record);
                    break;
                case 7:
                    UpdateTask7(it.GetPosition(), record);
                    break;
                case 12:
                    UpdateTask12(it.GetPosition(), record);
                    break;
                case 8:
                    UpdateTimedFielderTask(it.GetPosition(), record);
                    break;
                case 5:
                    UpdateTask5(it.GetPosition(), record);
                    break;
                case 4:
                    ResetTaskOptionsForOtherHolder(it.GetPosition(), record);
                    break;
                case 13:
                    UpdateTask13(it.GetPosition(), record);
                    break;
                case 14:
                    UpdateTask14(it.GetPosition(), record);
                    break;
                case 15:
                    UpdateTask15(it.GetPosition(), record);
                    break;
                case 6:
                    UpdateTask6(it.GetPosition(), record);
                    break;
                case 9:
                    UpdateTask9(it.GetPosition(), record);
                    break;
                case 10:
                    UpdateTask10(it.GetPosition(), record);
                    break;
                case 11:
                    UpdateTask11(it.GetPosition(), record);
                    break;
                case 16:
                    UpdateTask16(it.GetPosition(), record);
                    break;
                case 17:
                    UpdateTask17(it.GetPosition(), record);
                    break;
                case 18:
                    UpdateTask18(it.GetPosition(), record);
                    break;
                case 19:
                    UpdateTask19(it.GetPosition(), record);
                    break;
                case 20:
                    UpdateTask20(it.GetPosition(), record);
                    break;
                case 21:
                    UpdateTask21(it.GetPosition(), record);
                    break;
                case 23:
                    UpdateTask23(it.GetPosition(), record);
                    break;
                case 24:
                    UpdateTask24(it.GetPosition(), record);
                    break;
                case 25:
                    UpdateTask25(it.GetPosition(), record);
                    break;
                case 26:
                    UpdateTask26(it.GetPosition(), record);
                    break;
                case 27:
                    UpdateTask27(it.GetPosition(), record);
                    break;
                case 28:
                    UpdateTask28(it.GetPosition(), record);
                    break;
                case 29:
                    UpdateTask29(it.GetPosition(), record);
                    break;
                case 30:
                    UpdateTask30(it.GetPosition(), record);
                    break;
                case 31:
                    UpdateTask31(it.GetPosition(), record);
                    break;
                case 32:
                    UpdateTask32(it.GetPosition(), record);
                    break;
                case 33:
                    UpdateTask33(it.GetPosition(), record);
                    break;
                case 34:
                    UpdateTask34(it.GetPosition(), record);
                    break;
                case 35:
                    UpdateTask35(it.GetPosition(), record);
                    break;
                case 36:
                    UpdateTask36(it.GetPosition(), record);
                    break;
                case 37:
                    UpdateTask37(it.GetPosition(), record);
                    break;
                case 38:
                    break;
                case 39:
                    UpdateTask39(it.GetPosition(), record);
                    break;
                case 41:
                    UpdateTask41(it.GetPosition(), record);
                    break;
                case 42:
                    UpdateTask42(it.GetPosition(), record);
                    break;
                case 43:
                    UpdateTask43(it.GetPosition(), record);
                    break;
                case 44:
                    ResetTaskOptionsAndRefreshAssignments(it.GetPosition(), record);
                    break;
                case 45:
                    UpdateTask45(it.GetPosition(), record);
                    break;
                case 46:
                    UpdateTask46(it.GetPosition(), record);
                    break;
                case 47:
                    UpdateTask47(it.GetPosition(), record);
                    break;
                case 48:
                    fn_8022C778(this, it.GetPosition(), record);
                    break;
                case 49:
                    fn_8022D304(this, it.GetPosition(), record);
                    break;
                }
            }
            if (task.mUnk80 >= 0.0f && now > task.mUnk80
                && EndTask(record, it.GetPosition()) == 1)
                record->mList.RemoveFirst();
        } else {
            SelectTaskFielder(it.GetPosition());
            ClearBothBaseAssignments(it.GetPosition());
            QueueTask41();
        }
    }
    fn_801EBEE8(this, commands);
    Unk801F1CA0();
}

// Works out from scratch who can field a batted ball.
void cLivePlayAI::PredictBattedBall()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 1;
    fn_80206B08(this);
    fn_80207B00(this);
    fn_80208060(this);
    fn_8020883C(this);
}

// Looks again at who can field the ball.
void cLivePlayAI::PredictBallInPlay()
{
    fn_80208C84(this, 0, 0);
}

// Clears the last play before live play of kind 2.
void cLivePlayAI::StartLivePlay2()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 4;
}

// Clears the last play before live play of kind 3, but keeps the play chosen at a base.
void cLivePlayAI::StartLivePlay3()
{
    LivePlayAction action = mPredictions.mAction;
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 4;
    mPredictions.mAction = action;
}

// Clears the last play before live play of kind 4 and works out who can reach the ball.
void cLivePlayAI::StartLivePlay4()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 2;
    fn_80208C84(this, 0, 1);
}

// Sends the fielders to their places for a play and gives them its options. Every play but 1
// also clears a mark of the pitcher's AI.
void cLivePlayAI::CoverPlay(int play)
{
    void (cLivePlayAI::*cover)() = gPlayCoverage[play];
    Unk801F7F60(play, gPlayOptions[play]);
    (this->*cover)();
    if (play != 1)
        mScene->mUnk700->mPitcherAI->ClearUnk18();
}

// Called when a fielder's first task has run out of time. Returns whether it comes off their list.
// A catch gets more time while the ball will pass within 30 inches of where it is to be caught, and
// else somebody is sent after the ball. After a chase or a pickup the user's fielders are given out
// again, and the computer's fielder goes after the ball once more. Task 42 goes on.
bool cLivePlayAI::EndTask(FielderTaskRecord* record, int slot)
{
    FielderTask& task = record->mList.mTasks[0];
    if (task.UsesCatchAnimation() == 1) {
        float end = 0.0f;
        bool waiting = false;
        cPlayer* fielder = GetDefender(slot);
        cBallActor* ball = mBall;
        if (fielder->mActions) {
            cCatchGoal* goal = fielder->mActions->GetCatch();
            if (goal && goal->mUnk0C == 4) {
                float left = goal->GetPlayTime();
                if (left > 0.0f) {
                    const float near = 30.0f * 30.0f;
                    COORD3 point = ball->GetPositionAfter(left);
                    COORD3 catchPoint = task.mUnk44;
                    if (LengthSquared(Subtract(point, catchPoint)) < near) {
                        waiting = true;
                        end = task.mUnk84 + left + lbl_8061D02C;
                    }
                }
            }
        }
        if (waiting == 1)
            task.mUnk80 = end;
        else
            ChaseLooseBall(slot);
        return false;
    }
    if (task.mCode == 42)
        return false;
    if (task.mCode == 13 || task.mCode == 10 || task.mCode == 11) {
        if (task.mCode == 13) {
            cBallActor* ball = mBall;
            if (ball->mAttachedPlayer == 0
                && (ball->GetAction() == BALL_LOOSE || ball->GetAction() == BALL_THROWN)) {
                COORD3 position = ball->mPosition;
                COORD3 direction = Normalize(GetGroundPoint(ball->GetVelocityAfter(0.0f)));
                if (IsHeadedFor(position, direction, task.mUnk44, 0, 0) == false)
                    UpdateRunnerWatchForBallState(GetDefender(slot), ball);
            }
        }
        if (IsUserFielding() == 1) {
            fn_801EC944(this, slot);
        } else {
            record->Clear();
            ChaseLooseBall(slot);
        }
        return false;
    }
    if (task.mCode == 43) {
        cPlayer* fielder = GetDefender(slot);
        return true;
    }
    return true;
}

// Sends somebody after a ball that is loose. Slot is the fielder who lost it, or -1 for the one
// nearest to it. Returns the slot of the fielder who goes.
int cLivePlayAI::ChaseLooseBall(int slot)
{
    cBallActor* ball = mBall;
    float left = ball->GetRemainingTime();
    SetScheduledTime(left + mScene->GetFrameTime());
    if (IsUserFielding() == 1 && !IsSceneOptionMode2())
        return fn_801EC944(this, slot);
    if (slot == -1)
        slot = FindNearestDefender(Flatten(ball->mPosition), 0);
    if (ball->mAttachedPlayer) {
        int holder = ball->mAttachedPlayer->mInt460;
        if (holder != slot) {
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(1, 1);
            QueueTask41();
        }
        ClearBothBaseAssignments(holder);
        ClearTrackedFielderSlot(holder);
        RefreshFielderAssignments(holder, 0);
        mSituation.mSelectedFielderSlot = holder;
        return holder;
    }
    mSituation.mUnk5FC.Clear();
    ResetPositions();
    bool near = mSituation.mUnk0 == 1 && GetBallDistanceFromHome() < 1680.0f * 1680.0f;
    mSituation.mUnk0 = 2;
    mPredictions.mUnk0 = 0;
    mPredictions.mUnk4 = 0;
    mSituation.mUnk3C = 1;
    mSituation.mUnk2C = 0;
    mSituation.mUnk50 = 0;
    fn_80206B08(this);
    fn_80207B00(this);
    fn_80208C84(this, near, 0);
    mPredictions.mPositions[slot].mUnk54 = 0.0f;
    int next = -1;
    for (int i = 0; i <= 8; i++) {
        int candidate = mPredictions.mUnk448[i].mSlot;
        if (!FirstTaskUsesSelectedCatchPoint(candidate)) {
            next = candidate;
            break;
        }
    }
    if (next != slot) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask41();
    }
    ClearBothBaseAssignments(next);
    ClearTrackedFielderSlot(next);
    SelectTaskFielder(next);
    ClearSelectedTasks(1, 1);
    fn_80201864(this);
    AssignBaseCovers(0);
    fn_801EF59C(this, 1);
    return next;
}

// The player who holds the ball. With no holder it is the thrower of a thrown ball, until the time
// of the throw is known, or else 0.
cPlayer* cLivePlayAI::GetBallHolderOrThrower(cBallActor* ball)
{
    cPlayer* player = ball->mAttachedPlayer;
    if (player == 0 && ball->mAction == BALL_THROWN && ball->mThrowTimeKnown == 0)
        player = ball->mThrower;
    return player;
}

// Gives out the cover for each base, except in the throwing practice.
void cLivePlayAI::AssignBaseCovers(int option)
{
    if (!mScene->IsGameCannon()) {
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
            fn_801EDEF4(this, base, option);
    }
}

// Releases the fielder's last assignment from either live-play base list.
bool cLivePlayAI::ClearBothBaseAssignments(int slot)
{
    bool cleared = false;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignments90.Clear(base);
    }
    base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignmentsA4.Clear(base);
    }
    return cleared;
}

// Whether a fielder can cover a base. One with no tasks can. One the user controls cannot, nor one
// whose tasks are all of the kind the ball task search skips, and a task that comes first rules it
// out unless it is to go to that base.
bool cLivePlayAI::IsFreeToCover(int slot, int base)
{
    FielderTaskList& tasks = GetTasks(slot)->mList;
    if (tasks.mCount > 0) {
        if (mFielderAI->HasActivePrimaryFielderSlot(slot) == 1
            || mFielderAI->HasActiveSecondaryFielderSlot(slot) == 1)
            return false;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount
            && ((!task->HasPriorityAssignment() && task->mUnk4 != 31)
                || (task->mCode == 16 && task->mTargetBase == base)))
            return true;
    } else {
        return true;
    }
    return false;
}

// Lets the user's fielder with the ball take over a base from the fielder who covers it, once they
// have been within eleven feet of it for 1.5 seconds, or at once with a runner close to it.
bool cLivePlayAI::GiveBaseToBallHolder(int base, int slot)
{
    bool given = false;
    if (IsUserFielding() == 1) {
        cPlayer* holder = mBall->mAttachedPlayer;
        if (holder) {
            int holderSlot = holder->mInt460;
            if (mFielderAI->HasActivePrimaryFielderSlot(holderSlot) == 1 && holderSlot != slot) {
                COORD3 basePoint = kBasePositions[base];
                COORD3 here = GetGroundPoint(holder->GetHipsAtTime(0.2f));
                float distance = FlatLengthSquared(Subtract(basePoint, here));
                if (distance < 360.0f * 360.0f) {
                    int near = -1;
                    if (distance < 132.0f * 132.0f)
                        near = base;
                    cPlayerRunnerWatch* watch = holder;
                    watch->SetUnk9C(near);
                    float wait = 0.0f;
                    if (!mScene->mUnk700->mRunnerAI->FindClosestRunnerToBase(base))
                        wait = 1.5f;
                    if (watch->mInt9C == base
                        && mScene->GetFrameTime() - watch->mFloatA0 >= wait) {
                        mSituation.mBaseAssignments90.Clear(base);
                        mSituation.mBaseAssignments90.SetSlot(base, holderSlot);
                        given = true;
                        SelectTaskFielder(slot);
                        ClearSelectedTasks(1, 0);
                        fn_8021AA44(this, base, holderSlot);
                    }
                }
            }
        }
    }
    return given;
}

// Releases the last base assigned to the fielder and reports whether an assignment existed.
bool cLivePlayAI::ClearFielderBaseAssignment(int slot)
{
    bool cleared = false;
    int base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignmentsA4.Clear(base);
    }
    return cleared;
}

// Whether a fielder may take over a base: when they cover it already, or its coverer is after a ball
// that is to be caught over 12 feet from it.
bool cLivePlayAI::CanTakeBase(int base, int slot)
{
    bool can = false;
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot == slot) {
        can = true;
    } else if (coverSlot != -1) {
        FielderTaskList& tasks = GetTasks(coverSlot)->mList;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount && task->HasBallTarget() == 1) {
            COORD3 point = gNoCoords;
            if (task->mUseSelectedCatchPoint == 1)
                point = mSituation.mUnk7C;
            else
                point = task->mUnk44;
            if (FlatDistanceSquared(point, GetBasePosition(base)) > 144.0f * 144.0f)
                can = true;
        }
    }
    return can;
}

// Notes when and where the fielder the user now controls meets the ball. When somebody has the ball
// it is where that player stands.
void cLivePlayAI::SelectFielderCatchPoint(int slot)
{
    cBallActor* ball = GetBall();
    if (ball->mAttachedPlayer) {
        mSituation.mUnk78 = 0.0f;
        mSituation.mUnk7C = ball->mAttachedPlayer->mPosition;
    } else {
        fn_80206B08(this);
        fn_80208060(this);
        fn_80207B00(this);
        fn_8020883C(this);
        fn_80208C84(this, 0, 0);
        if (mPredictions.mPositions[slot].mUnk0 == 1) {
            mSituation.mUnk78 = mPredictions.mPositions[slot].mUnk18;
            mSituation.mUnk7C = mPredictions.mPositions[slot].mUnk8;
        } else {
            mSituation.mUnk78 = mPredictions.mPositions[slot].mUnk44;
            mSituation.mUnk7C = mPredictions.mPositions[slot].mUnk38;
        }
    }
}

// The first queued task can select the shared catch point for this fielder.
bool cLivePlayAI::FirstTaskUsesSelectedCatchPoint(int slot)
{
    FielderTaskRecord* records = mTasks.mRecords;
    FielderTaskRecord* record = records + slot;
    if (record->mList.mCount != 0 && record->mList.mTasks[0].mUseSelectedCatchPoint == 1)
        return true;
    return false;
}

// Starts a rundown when the fielder with the ball has a runner caught between bases, whom runner
// gets. The fielder has to be within 20 feet of a base, and unless a user is in the field they may
// have only one out to go for. Of the runners who are not safe, forced or done, the leading one who
// left that base for the next or comes back to the one before it is caught, if the out is on them
// and they have covered from 1.6 to 45 of the 90 feet. A runner on move 17 or in animation 14 or 19
// is not.
bool cLivePlayAI::StartRundown(cPlayer** runner)
{
    cPlayer* holder = mBall->mAttachedPlayer;
    if (!holder)
        return false;
    int nearBase = holder->GetNearestBase(0);
    if (!IsUserFielding() && mSituation.mOutCandidates.mCount > 1)
        return false;
    const float reach = 240.0f * 240.0f;
    if (FlatDistanceSquared(holder->mPosition, kBasePositions[nearBase]) > reach)
        return false;
    RunnerForecast* forecast;
    int from = -1;
    int to;
    bool found = false;
    for (ePlayerSlot slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        forecast = mSituation.mEstimates.GetRunner(slot);
        to = forecast->mBase;
        if (forecast->mPlayer && forecast->mForceBase == -1) {
            cPlayerPart58C* movement = forecast->mPlayer;
            if (!movement->IsSafe() && !movement->mFlag04_2) {
                if ((forecast->mAdvancing == 1 && forecast->mLastBase == nearBase) ||
                    (forecast->mAdvancing == 0 && forecast->mLastBase == nearBase - 1))
                    found = true;
                if (found == true) {
                    int last = forecast->mLastBase;
                    from = last == to ? to + 1 : last;
                    break;
                }
            }
        }
    }
    if (!found)
        return false;
    cPlayer* caught = mSituation.mOutCandidates.GetRunner();
    if (caught != forecast->mPlayer)
        return false;
    float nearest = 1.6f / 90.0f;
    const float farthest = 0.5f;
    if (forecast->mProgress < nearest || forecast->mProgress > farthest || caught->mInt5B4 == 17 ||
        IsAnimationCode14Or19(caught, 0) == 1)
        return false;
    mSituation.mInRundown = 1;
    fn_801EF460(this, from, to);
    forecast->mPlayer->SetFlag04_3(1);
    RaiseChaseRunner(holder, forecast->mPlayer);
    *runner = forecast->mPlayer;
    return true;
}

// Whether the fielder with the ball looks the runner on third back before the play on another
// runner. With at most one out they do when that is the batter, forced to first, or a runner who has
// to tag up, and there are 0.6 seconds to spare, or 0.9 seconds in one kind of animation. For the
// batter they look only while the runner is off third. Gives the runner in selected.
bool cLivePlayAI::ShouldLookRunnerBack(cPlayer** selected)
{
    RunnerForecast& record =
        mSituation.mEstimates.mRunners[kSlotRunnerThird - kSlotBatter];
    if (record.mPlayer) {
        if (record.mPlayer == mSituation.mOutCandidates.GetRunner())
            return false;
        if (mScene->mBackend->mGame.mState->GetOuts() <= 1) {
            if (mSituation.mOutCandidates.IsFirstAndBatter() == 1)
                return false;
            if (mSituation.mEstimates.mOutChances[kSlotRunnerThird - kSlotBatter].mNotClose) {
                cPlayer* runner = mSituation.mOutCandidates.GetRunner();
                if (runner) {
                    cPlayerPart58C* state = runner;
                    if (state->GetForceBase(0) == -1)
                        return false;
                    if (runner->mSlot != kSlotBatter && state->mTagUpBase == -1)
                        return false;
                    if (mSituation.mOutCandidates.GetRunner()->mSlot != kSlotBatter
                        || record.mPlayer->mInt3C != 2) {
                        const float usual = 0.6f;
                        const float slow = 0.9f;
                        cPlayer* holder = mScene->mBall->mAttachedPlayer;
                        float needed = usual;
                        if (Unk8026DC5C(holder, 0) == 1)
                            needed = slow;
                        if (mSituation.mOutCandidates.GetMargin() >= needed) {
                            *selected = record.mPlayer;
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Rechecks a fielder's assignments after a live-play change.
void cLivePlayAI::RefreshFielderAssignments(int slot, int option)
{
    fn_801F0194(this, slot, option);
}

// Picks the fielder a throw to a base can go through: the one who is out to relay it. A play at
// first has nobody. Unless they are there for that base, relayBase gets the base they are there for.
int cLivePlayAI::PickRelayMan(int base, int slot, int* relayBase)
{
    if (base == BASE_FIRST)
        return -1;
    float nearest = 12000.0f * 12000.0f;
    int relaySlot = -1;
    if (GetTrackedFielderSlot() == -1)
        return -1;
    TrackedFielderSlots* tracked = &mSituation.mTracked;
    if (tracked->mAlternateValue == base || tracked->mTrackedValue == base) {
        if (relayBase)
            *relayBase = base;
        return tracked->mTrackedSlot;
    }
    float distance =
        FlatLengthSquared(Subtract(GetDefender(tracked->mTrackedSlot)->GetPosition(),
                                   GetDefender(slot)->GetPosition()));
    if (distance < nearest) {
        relaySlot = tracked->mTrackedSlot;
        nearest = distance;
        if (relayBase)
            *relayBase = tracked->mTrackedValue;
    }
    return relaySlot;
}

// Returns the extra value for the tracked slot, or -1 for any other slot.
int cLivePlayAI::GetTrackedFielderValue(int slot)
{
    int value = -1;
    if (slot == GetTrackedFielderSlot())
        value = mSituation.mTracked.mTrackedValue;
    return value;
}

// Gives the slot selected by the live-play assignment.
int cLivePlayAI::GetTrackedFielderSlot()
{
    return mSituation.mTracked.mTrackedSlot;
}

// Gives the alternate assignment slot.
int cLivePlayAI::GetAlternateFielderSlot()
{
    return mSituation.mTracked.mAlternateSlot;
}

// Assigns the live-play tracking slot.
void cLivePlayAI::SetTrackedFielderSlot(int slot)
{
    mSituation.mTracked.mTrackedSlot = slot;
}

// Records the alternate live-play assignment.
void cLivePlayAI::SetAlternateFielderSlot(int slot)
{
    mSituation.mTracked.mAlternateSlot = slot;
}

// Releases the tracking slot when it still refers to this assignment.
void cLivePlayAI::ClearTrackedFielderSlot(int slot)
{
    if (slot == GetTrackedFielderSlot())
        SetTrackedFielderSlot(-1);
}

// Releases the alternate slot when it still refers to this assignment.
void cLivePlayAI::ClearAlternateFielderSlot(int slot)
{
    if (slot == GetAlternateFielderSlot())
        SetAlternateFielderSlot(-1);
}

// Reads the separate assignment slot checked by the defensive decision routines.
int cLivePlayAI::GetAdditionalFielderSlot()
{
    return mSituation.mAdditional.mSlot;
}

// Updates the separate assignment slot.
void cLivePlayAI::SetAdditionalFielderSlot(int slot)
{
    mSituation.mAdditional.mSlot = slot;
}

// Clears the separate assignment slot if it still matches the one supplied.
void cLivePlayAI::ClearAdditionalFielderSlot(int slot)
{
    if (slot == GetAdditionalFielderSlot())
        SetAdditionalFielderSlot(-1);
}

// Writes the value recorded alongside the slot at +0x1CC.
void cLivePlayAI::SetAdditionalFielderValue(int value)
{
    mSituation.mAdditional.mValue = value;
}

// Whether the fielder with the ball should run at a runner bound for a base instead of throwing
// there. They do within 12 feet of the runner, or in a rundown the runner is in. Within 27 feet they
// do if they are less than 8 feet from the runner's path and nearer to the base than the runner. A
// runner forced to the base is not chased.
bool cLivePlayAI::ShouldChaseRunner(cPlayer* holder, cPlayer* runner, int base)
{
    cPlayerPart58C& movement = *runner;
    if (!movement.Unk80254B60())
        return false;
    if (movement.GetForceBase(0) == base)
        return false;
    bool chase = false;
    const float reach = 324.0f * 324.0f;
    float distance = FlatLengthSquared(Subtract(holder->GetPosition(), runner->GetPosition()));
    if (mSituation.mInRundown == 1 && movement.mFlag04_3) {
        chase = true;
    } else if (distance < 144.0f * 144.0f) {
        chase = true;
    } else if (distance < reach) {
        int from = movement.mTargetBase;
        int to = movement.Unk80255028();
        if (from == to)
            from = to + 1;
        if (from == -1)
            from = BASE_HOME;
        COORD3 point = holder->GetPosition();
        COORD3 nearest = gNoCoords;
        float pathDistance = FindNearestBaseLinePoint(from, to, point, &nearest);
        if (pathDistance < 96.0f * 96.0f) {
            float holderDistance =
                FlatLengthSquared(Subtract(holder->GetPosition(), GetBasePosition(base)));
            float runnerDistance =
                FlatLengthSquared(Subtract(runner->GetPosition(), GetBasePosition(base)));
            if (holderDistance < runnerDistance)
                chase = true;
        }
    }
    return chase;
}

// Gives the pitcher their first job of a play in which nobody else has one for them.
void cLivePlayAI::Unk801F174C(int state)
{
    SelectTaskFielder(INFIELD_PITCHER);
    ClearTrackedFielderSlot(INFIELD_PITCHER);
    ClearSelectedTasks(0, 1);
    if (state == 1) {
        QueueTask15();
        mSituation.mUnk0 = 7;
    } else {
        QueueTask37(3.0f);
        fn_8021B6EC(this, 2, 1);
        QueueTask15();
        mSituation.mUnk0 = 5;
    }
}

// Ends the play once the side is out: nobody covers a base any more and every fielder stops.
void cLivePlayAI::EndPlayForThirdOut(int slot)
{
    mSituation.mBaseAssignments90.Reset();
    mSituation.mBaseAssignmentsA4.Reset();
    ClearTrackedFielderSlot(slot);
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        SelectTaskFielder(it.GetPosition());
        ClearSelectedTasks(1, 1);
        fn_8021C4E0(this);
    }
    mSituation.mUnk0 = 6;
}

// Whether at most one fielder has something to do.
bool cLivePlayAI::IsOneFielderBusyAtMost()
{
    int count = 0;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (GetTaskCount(it.GetPosition()) != 0)
            count++;
    }
    bool few = true;
    if (count >= 2)
        few = false;
    return few;
}

// Runs after the fielders' tasks have been updated. The game does nothing here.
void cLivePlayAI::Unk801F1CA0()
{
}

// The base nearest a point, and how far it is, in inches.
int cLivePlayAI::FindNearestBase(const COORD3* point, float* distance)
{
    int nearest = -1;
    float best = 0.0f;
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
        float squared = FlatLengthSquared(Subtract(*point, kBasePositions[base]));
        if (nearest == -1 || squared < best) {
            best = squared;
            nearest = base;
        }
    }
    if (distance)
        *distance = Sqrt(best);
    return nearest;
}

// The fielder nearest to a point along the ground. distance, if given, gets how far away they are.
int cLivePlayAI::FindNearestDefender(const COORD3& point, float* distance)
{
    int nearest = -1;
    float nearestSquared = 0.0f;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        int slot = it.GetPosition();
        float squared = FlatLengthSquared(Subtract(point, GetDefender(slot)->GetPosition()));
        if (nearest == -1 || squared < nearestSquared) {
            nearestSquared = squared;
            nearest = slot;
        }
    }
    if (distance)
        *distance = Sqrt(nearestSquared);
    return nearest;
}

// Estimates when a fielder can control the ball and reports the corresponding field position.
float cLivePlayAI::EstimateBallControlTime(COORD3* position)
{
    cPlayer* player;
    return FindBallHolder(&player, position, -1);
}

// Finds who has the ball or will have it first, where that is, and how many seconds away it is.
// Somebody who holds the ball has it now, and so does its thrower until the time of the throw is
// known. Else it is the fielder chosen to catch it, or the one in slot when that is not -1. A thrown
// ball goes to its receiver. A loose one goes to the first of the primary fielders, else of the
// secondary ones, else to the fielder nearest to it, in about a second. position may be 0.
float cLivePlayAI::FindBallHolder(cPlayer** holder, COORD3* position, int slot)
{
    float time = 0.0f;
    cBallActor* ball = mBall;
    cPlayer* player = GetBallHolderOrThrower(ball);
    if (player) {
        *holder = player;
        if (position)
            *position = player->mPosition;
    } else if (mSituation.mSelectedFielderSlot != -1) {
        int fielder = mSituation.mSelectedFielderSlot;
        COORD3 point = mSituation.mUnk7C;
        float catchTime = mSituation.mUnk78;
        float wait = catchTime - mScene->GetFrameTime();
        if (slot != -1) {
            fielder = slot;
            GetFielderPrediction(fielder, &point, &catchTime);
        }
        *holder = GetDefender(fielder);
        if (position)
            *position = point;
        if (wait > 0.0f) {
            time += wait;
        } else {
            float run = (*holder)->GetFieldingTime(point, &mSituation.mUnk7C, 3, 10, 0, 0);
            time += run;
        }
        time += 0.15f;
    } else if (ball->mAction == BALL_THROWN && ball->mReceiver) {
        float left = MAX(ball->mThrowTime - ball->GetFlightTime(), 0.0f);
        *holder = ball->mReceiver;
        if (position)
            *position = ball->mThrowTarget;
        const float control = 0.1f;
        time += left + control;
    } else {
        const float reach = 1.0f;
        if (mFielderAI->mPrimaryFielderCount > 0)
            *holder = GetDefender(mFielderAI->GetPrimaryFielderSlot(0));
        else if (mFielderAI->mSecondaryFielderCount > 0)
            *holder = GetDefender(mFielderAI->GetSecondaryFielderSlot(0));
        else
            *holder = GetDefender(FindNearestDefender(Flatten(ball->mPosition), 0));
        if (position)
            *position = ball->GetPositionAfter(reach);
        time += reach;
        time += 0.15f;
    }
    return time;
}

// The player the ball is with or on its way to. Never the player who asks: they get the pitcher or
// the thrower instead. A loose ball belongs to the fielder on it.
cPlayer* cLivePlayAI::GetBallPlayerFor(cBallActor* ball, cPlayer* player)
{
    cPlayer* target = GetBallHolderOrThrower(ball);
    if (target) {
        if (target == player)
            target = GetDefender(INFIELD_PITCHER);
    } else if (ball->mAction == 3) {
        cPlayer* receiver = ball->mReceiver;
        target = receiver == player ? ball->mThrower : receiver;
    } else if (mSituation.mSelectedFielderSlot != -1) {
        target = GetDefender(mSituation.mSelectedFielderSlot);
    } else {
        target = GetDefender(INFIELD_PITCHER);
    }
    return target;
}

// Where the player should stand for a job, judged by where the ball is or is going.
COORD3 cLivePlayAI::GetCoverageJobSpot(cBallActor* ball, cPlayer* player, int job, int team,
                                       int context)
{
    cPlayer* target = GetBallPlayerFor(ball, player);
    return fn_8020FF00(this, ball, target, player, job, team, Flatten(player->GetPosition()),
                       context, 0).mPoint;
}

// Supplies the timed fielding point and the seconds left to reach it, until its time has come.
bool cLivePlayAI::GetTimedFieldingPoint(COORD3* point, float* secondsRemaining)
{
    if (mPredictions.mUnk5D8 > mScene->GetFrameTime()) {
        *point = mPredictions.mUnk5A4;
        if (secondsRemaining)
            *secondsRemaining = mPredictions.mUnk5D8 - mScene->GetFrameTime();
        return true;
    }
    return false;
}

// Whether a fielder will have the ball on the infield within a second and a half.
bool cLivePlayAI::IsBallControlImminent()
{
    const float imminent = 1.5f;
    bool result = false;
    COORD3 point = gNoCoords;
    float time = EstimateBallControlTime(&point);
    if (IsInInfield(point) == 1)
        result = time - mScene->GetFrameTime() < imminent;
    return result;
}

// Both live-play flags must have the value 1.
bool cLivePlayAI::HasBothLivePlayFlags()
{
    bool ready = false;
    if (mSituation.mUnk24 == 1)
        ready = mSituation.mUnk2C == 1;
    return ready;
}

// Whether an outfielder's throw to a base, or to home plate for no base, is to go to the relay man,
// whose slot relaySlot gets. A throw to first never does, nor does one by the relay man or one when
// nobody is out to relay. With anyDistance every other throw does. Without it the throw does not when
// it is under the shortest length given, when the relay man is less than 15 feet nearer to the
// thrower than the base is, or, with a shortest length over 50 feet, when they are less than 70 feet
// nearer to the base than the thrower is.
bool cLivePlayAI::FindRelayMan(int base, int slot, float shortest, int* relaySlot, int anyDistance)
{
    if (base != BASE_FIRST) {
        *relaySlot = -1;
        if (IsOutsideOutfield(slot) == true)
            return false;
        if (GetTrackedFielderSlot() == -1)
            return false;
        if (GetTrackedFielderValue(slot) != -1)
            return false;
        int target = base;
        if (target == -1)
            target = BASE_HOME;
        float distance = Length(Subtract(GetDefender(slot)->GetPosition(), kBasePositions[target]));
        int relayMan = PickRelayMan(base, slot, 0);
        if (anyDistance) {
            *relaySlot = relayMan;
            return true;
        }
        COORD3 from = GetDefender(relayMan)->GetPosition();
        float throwLength = Length(Subtract(from, kBasePositions[target]));
        const float nearBase = 840.0f;
        const float longThrow = 600.0f;
        if (throwLength + nearBase > distance && shortest > longThrow)
            return false;
        throwLength = Length(Subtract(from, GetDefender(slot)->GetPosition()));
        const float nearThrower = 180.0f;
        if (throwLength + nearThrower > distance || distance < shortest)
            return false;
        *relaySlot = relayMan;
        return true;
    }
    return false;
}

// Records the value that the tracked-slot query returns.
void cLivePlayAI::SetTrackedFielderValue(int value)
{
    mSituation.mTracked.mTrackedValue = value;
}

// Records the word supplied by the alternate assignment calculation.
void cLivePlayAI::SetAlternateFielderValue(int value)
{
    mSituation.mTracked.mAlternateValue = value;
}

// Chooses the base a cutoff man throws to, or -1 when the play needs none: while the ball is nearer
// to home plate than second base is or on its way to somebody, after end codes 0 to 2, and while
// the runner AI's mUnkC is set. A runner from third who can be put out at home comes first. A
// runner from second, and then one from first, draws the throw to their next base if they can be
// put out there, and else to the base after it. With no runners it is second base.
int cLivePlayAI::ChooseCutoffBase()
{
    if (mScene->mUnk700->mRunnerAI->mUnkC != 0)
        return -1;
    if ((unsigned int)mScene->mUnk700->mUmpireAI->GetPlayEndCode() <= 2)
        return -1;
    cBallActor* ball = mScene->mBall;
    COORD3 spot = gZeroCoord3;
    if (!GetLiveBallCatchPoint(&spot)) {
        if (mSituation.mUnk3C == 0)
            spot = ball->GetPositionAfter(ball->GetRemainingTime());
        else
            spot = ball->mPosition;
    }
    float ballDistance = FlatLengthSquared(Subtract(spot, GetBasePosition(BASE_HOME)));
    float secondDistance = FlatLengthSquared(
        Subtract(GetBasePosition(BASE_SECOND), GetBasePosition(BASE_HOME)));
    if (ballDistance < secondDistance || ball->mReceiver)
        return -1;
    cPlayer* first = 0;
    cPlayer* second = 0;
    cPlayer* third = 0;
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer** players = mScene->mPlayers;
    cPlayer* runnerFirst = players[kSlotRunnerFirst];
    cPlayer* runnerSecond = players[kSlotRunnerSecond];
    cPlayer* runnerThird = players[kSlotRunnerThird];
    if (runnerFirst) {
        if (runnerFirst->mTargetBase == BASE_FIRST)
            first = runnerFirst;
        else if (runnerFirst->mTargetBase == BASE_SECOND)
            second = runnerFirst;
        else if (runnerFirst->mTargetBase == BASE_THIRD)
            third = runnerFirst;
    }
    if (runnerSecond) {
        if (runnerSecond->mTargetBase == BASE_SECOND)
            second = runnerSecond;
        else if (runnerSecond->mTargetBase == BASE_THIRD)
            third = runnerSecond;
    }
    if (runnerThird) {
        if (runnerThird->mTargetBase == BASE_THIRD)
            third = runnerThird;
    }
    if (batter) {
        if (batter->mTargetBase == BASE_FIRST)
            first = batter;
        else if (batter->mTargetBase == BASE_SECOND)
            second = batter;
        else if (batter->mTargetBase == BASE_THIRD)
            third = batter;
    }
    if (mPredictions.mUnk5CC > 1.0f && ball && ball->mPoseState == 3 && ball->mAction == 1) {
        int tracked = GetTrackedFielderValue(GetTrackedFielderSlot());
        if (tracked != -1)
            return tracked;
    }
    int base = -1;
    if (third && fn_801F4580(this, third, BASE_HOME))
        base = BASE_HOME;
    if (base == -1 && second) {
        if (fn_801F4580(this, second, BASE_THIRD))
            base = BASE_THIRD;
        else
            base = BASE_HOME;
    }
    if (base == -1 && first) {
        if (fn_801F4580(this, first, BASE_SECOND))
            base = BASE_SECOND;
        else
            base = BASE_THIRD;
    }
    if (base == -1) {
        base = BASE_SECOND;
        if (second)
            base = BASE_HOME;
    }
    return base;
}

// Finds the point nearest to another on the line between two bases. Returns the square of how far
// away it is.
float cLivePlayAI::FindNearestBaseLinePoint(int base, int nextBase, COORD3 point,
                                            COORD3* nearest)
{
    COORD3 from = GetBasePosition(base);
    COORD3 to = GetBasePosition(nextBase);
    *nearest = NearestPointOnSegment(from, to, point, 0.0f, 0.0f, 0);
    return LengthSquared(Subtract(*nearest, point));
}

// Moves a point away from each of the four base lines in turn.
COORD3 cLivePlayAI::Unk801F492C(const COORD3& point, const COORD3* from, float distance)
{
    COORD3 result = point;
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
        int next = base == 3 ? 0 : base + 1;
        result = fn_801F4A10(this, base, next, &result, from, distance);
    }
    return result;
}

// The ground distance from the ball to home plate, squared, in inches.
float cLivePlayAI::GetBallDistanceFromHome()
{
    return FlatDistanceSquared(Flatten(mBall->mPosition), kBasePositions[BASE_HOME]);
}

// Whether a throw to a base may put a runner out. The throw from the fielder to the one who covers
// the base does not count.
int cLivePlayAI::Unk801F4EF4(int base, int slot)
{
    cBallActor* ball = GetScene()->mBall;
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot != -1 && ball->mThrower == GetDefender(slot) &&
        ball->mReceiver == GetDefender(coverSlot))
        return 0;
    if (base == 3 && slot != INFIELD_CATCHER)
        return CountRunnersForTest(3) > 1;
    return HasRunnerForTest(1);
}

// The angle-sort callback reports whether the first angle is greater.
int CompareLivePlayAngles(const void* left, const void* right)
{
    return *(const float*)left > *(const float*)right;
}

// These task categories use a separate fielding path when the ball is being chased.
bool cLivePlayAI::IsTaskCategory17Through22(int category)
{
    if (category == 17 || category == 19 || category == 18
        || category == 20 || category == 22 || category == 21)
        return true;
    return false;
}

// Has every fielder's runner watch follow the runners. They count as stopped while the player with
// the ball is within 95 feet of the mound.
void cLivePlayAI::UpdateRunnerWatches()
{
    bool stopped = false;
    cPlayer* holder = mBall->mAttachedPlayer;
    if (holder) {
        float distance = FlatDistanceSquared(holder->mPosition, kMoundPosition);
        stopped = distance < 1140.0f * 1140.0f;
    }
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        if (fielder)
            fielder->cRunnerWatch::Unk8024FBEC(stopped);
    }
}

// Charges the misplays the fielders' runner watches have seen, once no runner is forced.
void cLivePlayAI::FinishRunnerWatches()
{
    bool forced = false;
    int slot = kSlotBatter;
    do {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner && runner->GetForceBase(0) != -1) {
            forced = true;
            break;
        }
        slot++;
    } while (slot <= kSlotRunnerThird);
    if (!forced) {
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* fielder = GetDefender(it.GetPosition());
            if (fielder)
                fielder->cRunnerWatch::Unk8024FC94();
        }
    }
}

// Tells each fielder's runner watch that a runner is gone.
void cLivePlayAI::NotifyRunnerWatches(int reason)
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        GetDefender(it.GetPosition())->cRunnerWatch::Unk8024FC74(reason);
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
            float time = goal->GetTimeToSpare();
            if (time < 1.0f / 60.0f)
                return true;
        }
    }
    return false;
}

// Whether an infielder should call off a throw. With a throw of kind 5 they do when a runner is on
// the way home, or none is on the way to the base they throw to. In animation 33 they do when the
// runner they play for cannot be chased and some other base is nearest to that runner.
bool cLivePlayAI::ShouldCancelThrow(cPlayer* fielder, FielderTask* task)
{
    if (IsTaskCategory17Through22(task->mUnk14) == 1)
        return false;
    if (fielder->IsInfieldSlot()) {
        if (task->mUnk20 == 5 && HasRunnerForBaseTest(2, BASE_HOME, 0) == 1)
            return true;
        if (task->mUnk20 == 5 && !HasRunnerForBaseTest(2, task->mTargetBase, 0))
            return true;
        if (IsAnimationCode33(fielder, 0) == 1
            && !MatchesRunnerTest(4, mSituation.mOutCandidates.GetRunner())
            && mSituation.mOutCandidates.GetRunner()->GetNearestBase(0) != task->mTargetBase)
            return true;
    }
    return false;
}

// Empties the last list of the situation.
void cLivePlayAI::Unk801F67E0()
{
    mSituation.mUnk5FC.Clear();
}

// Checks a fielder's catch once, when the ball will fly as far as the point they are to catch it
// at. If it passes more than a foot and a half from that point and the fielder is not in animations
// 20 to 27, they catch it where it comes closest instead.
void cLivePlayAI::AdjustCatchPoint(cPlayer* fielder)
{
    cBallActor* ball = mBall;
    if (fielder == 0)
        return;
    FielderTask& task = GetTasks(fielder->mInt460)->mList.mTasks[0];
    if (task.mUnkC4 == 1)
        return;
    float passTime = 0.0f;
    float distance = 0.0f;
    float left = ball->GetRemainingTime();
    float start = 0.0f;
    float end = left;
    COORD3 now = ball->mPosition;
    COORD3 then = ball->GetPositionAfter(left);
    float moved = FlatDistanceSquared(now, then);
    float away = FlatDistanceSquared(now, task.mUnk44);
    if (moved < away)
        return;
    COORD3 nearest = gZeroCoord3;
    passTime = ball->FindNearestTime(task.mUnk44, start, end, &nearest, &distance);
    task.mUnkC4 = 1;
    const float reach = 18.0f;
    if (distance > reach && !IsAnimationCode20To27(fielder, 0)) {
        if (task.mUnk24 == 8) {
            float off = FlatDistanceSquared(nearest, task.mUnk44);
            const float near = 12.0f * 12.0f;
            if (off > near)
                task.mUnk24 = 1;
        }
        task.mUnk44 = nearest;
        task.mUnkC8 |= 0x20;
    }
    task.mUnk84 = passTime + mScene->GetFrameTime();
    mSituation.SelectFielder(fielder->mInt460, task.mUnk84, task.mUnk44);
}

// Counts down the time the user has to move their fielder. When it runs out, the game moves the
// fielder for them.
void cLivePlayAI::UpdateAssistTime()
{
    if (mAssistTime > 0.0f) {
        mAssistTime -= gFrameStep * (1.0f / 60.0f);
        if (mAssistTime <= 0.0f) {
            mAssistTime = 0.0f;
            int slot = -1;
            if (mFielderAI->mPrimaryFielderCount > 0)
                slot = mFielderAI->GetPrimaryFielderSlot(0);
            else if (mFielderAI->mSecondaryFielderCount > 0)
                slot = mFielderAI->GetSecondaryFielderSlot(0);
            if (slot != -1)
                SwitchFielder(slot, 0);
        }
    }
}

// Runs before the fielders' tasks are updated. The game does nothing here.
void cLivePlayAI::Unk801F7EA4()
{
}

// Counts down the longest a play may last. When it runs out with nobody running and the CPU in the
// field, the play is over.
void cLivePlayAI::UpdatePlayTimeLimit()
{
    if (mPlayTimeLeft > 0.0f) {
        mPlayTimeLeft -= 1.0f / 60.0f;
        if (mPlayTimeLeft <= 0.0f) {
            bool over = false;
            if (mSituation.mUnk0 != 6)
                over = HasRunnerForTest(0) == 0;
            if (IsUserFielding() == 1)
                over = false;
            if (over == true)
                mSituation.mUnk14 = 1;
            else
                mPlayTimeLeft = 1.0f / 60.0f;
        }
    }
}

// Takes the play's assignment options. The game does nothing here.
void FieldingAssignmentOptions::Unk801F7F60(int, int)
{
}

// Drops the last play's options and turns the new ones on.
void FieldingAssignmentOptions::Begin()
{
    mSituation.mOptions.Clear();
    mSituation.mAssignmentOptionsActive = 1;
    mScheduledTime = -1.0f;
}

// Enables the selected live-play assignment options.
void FieldingAssignmentOptions::EnableOptions(int mask)
{
    if (mask & 1)
        mSituation.mUnk18 = 1;
    if (mask & 4) {
        mSituation.mUnk1C = 1;
        mSituation.mUnk30 = 1;
    }
    if (mask & 8)
        mSituation.mUnk20 = 1;
    if (mask & 0x10) {
        mSituation.mUnk24 = 1;
        mSituation.mUnk2C = 1;
    }
    if (mask & 0x20)
        mSituation.mUnk28 = 1;
}

// Gives each fielder a place in the play from the options collected for it, the best ones first,
// and notes when the ball comes down.
void FieldingAssignmentOptions::StartOptions()
{
    int count = mSituation.mOptions.mCount;
    if (mSituation.mUnk18 == 1)
        mSituation.mUnk3C = 1;
    fn_801F8E50(this);
    if (count > 1)
        qsort(mSituation.mOptions.mOptions, count, sizeof(AssignmentOption),
              CompareAssignmentOptions);
    Unk801FB084();
    fn_801F91AC(this);
    fn_801F9478(this);
    AssignmentOption* option = fn_801FA250(this);
    AssignOption(option);
    fn_801FA73C(this, option);
    AssignWaits();
    float left = mScene->mBall->GetRemainingTime();
    SetScheduledTime(left + mScene->GetFrameTime());
}

// Clears the active flag after working through the options.
void FieldingAssignmentOptions::Disable()
{
    mSituation.mAssignmentOptionsActive = 0;
}

// Gives the fielder of an assignment option the task the option stands for.
void FieldingAssignmentOptions::AssignOption(AssignmentOption* option)
{
    SelectTaskFielder(option->mUnk0);
    switch (option->mUnk4) {
    case 1:
        fn_80202A24(mFielderAI);
        break;
    case 2:
        fn_80201864(mFielderAI);
        break;
    case 4:
        fn_80203EA4(mFielderAI);
        break;
    case 6:
        fn_802126B8(mFielderAI, 4);
        break;
    case 3:
        fn_80203288(mFielderAI);
        break;
    case 7:
        fn_80202FF0(mFielderAI);
        break;
    }
}

// Has every fielder with time to wait face the ball for that long.
void FieldingAssignmentOptions::AssignWaits()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
        if (record.mUnk50 > 0.0f) {
            SelectTaskFielder(it.GetPosition());
            mFielderAI->QueueFacingTaskIfReady(record.mUnk50, 1, 0, 2, 3);
        }
        record.mUnk50 = 0.0f;
    }
}

// Does nothing in this build.
void FieldingAssignmentOptions::Unk801FB084()
{
}

// Sets coverage for the default play, with the catcher at home and the corners at their bases.
void cLivePlayAI::DefaultPlayCoverage()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 8);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueTask18(0);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Gives the pitcher and catcher their standard pitch tasks and keeps the other fielders in readiness.
void cLivePlayAI::StandardPitchCoverage()
{
    Begin();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueTask1();

    SelectTaskFielder(INFIELD_CATCHER);
    fn_80219328(this);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps the bases covered on a single to left with nobody on.
void cLivePlayAI::CoverLeftFieldSingleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(1, -1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Queues the extra pitcher task and shortstop fallback for a single to left with a runner on first.
void cLivePlayAI::CoverLeftFieldSingleFirst()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Assigns the shortstop and pitcher for a single to left with a runner on second or the bases loaded.
void cLivePlayAI::CoverLeftFieldSingleSecondOrLoaded()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, -1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the shortstop a third-base option on a single to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldSingleSecondAndThird()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(3, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Uses the left-side foul-ball options and keeps a defender at home.
void cLivePlayAI::CoverLeftFieldFoulSingle()
{
    Begin();
    EnableOptions(1);
    fn_801F86B0(this, 4);
    fn_801F86B0(this, 1);
    fn_801F86B0(this, 6);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Splits second-base coverage between the middle infielders on a single to center with nobody on.
void cLivePlayAI::CoverCenterFieldSingleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 5);
    fn_801F803C(this, 3);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    fn_80214040(this);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    fn_80214040(this);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds a pitcher task and shortstop backup on a single to center with a runner on first.
void cLivePlayAI::CoverCenterFieldSingleFirst()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 5);
    fn_801F803C(this, 3);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the pitcher and shortstop options on a single to center with runners at the corners.
void cLivePlayAI::CoverCenterFieldSingleFirstAndThird()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 5);
    fn_801F803C(this, 3);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the shortstop home with second base as fallback on a single to center with a runner on second or the bases loaded.
void cLivePlayAI::CoverCenterFieldSingleSecondOrLoaded()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 5);
    fn_801F803C(this, 3);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(3, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's coverage option on a single to right with nobody on.
void cLivePlayAI::CoverRightFieldSingleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds the pitcher's task on a single to right with a runner on first.
void cLivePlayAI::CoverRightFieldSingleFirst()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the pitcher's alternate task on a single to right with a runner on second or the bases loaded.
void cLivePlayAI::CoverRightFieldSingleSecondOrLoaded()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered on a single to right with a runner on third.
void cLivePlayAI::CoverRightFieldSingleThird()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Covers all bases and sends the center and right fielders to the right-field play.
void cLivePlayAI::CoverRightFieldSingleFirstAndThird()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the second baseman home with second base as fallback on a single to right with the bases loaded.
void cLivePlayAI::CoverRightFieldSingleBasesLoaded()
{
    Begin();
    fn_801F803C(this, 0);
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(3, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses the right-side foul-ball options and keeps a defender at home.
void cLivePlayAI::CoverRightFieldFoulSingle()
{
    Begin();
    EnableOptions(1);
    fn_801F86B0(this, 2);
    fn_801F86B0(this, 1);
    fn_801F86B0(this, 8);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Gives the shortstop the second-base option on a double to left with nobody on.
void cLivePlayAI::CoverLeftFieldDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets both the first baseman's backup and the shortstop's home option on a double to left with a runner on first.
void cLivePlayAI::CoverLeftFieldDoubleFirst()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets the first baseman's backup on a double to left with a runner on second.
void cLivePlayAI::CoverLeftFieldDoubleSecond()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Keeps home covered and gives the shortstop the third-base option on a double to left with a runner on third.
void cLivePlayAI::CoverLeftFieldDoubleThird()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    fn_801F803C(this, 3);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Covers the bases and adds the shortstop's third-base option on a double to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldDoubleSecondAndThird()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    fn_801F803C(this, 3);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Keeps the outfield behind the base coverage on a double to left with runners on.
void cLivePlayAI::CoverLeftFieldDoubleWithRunners()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    fn_801F803C(this, 3);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets base coverage and the shortstop's second-base option on a double down the left-field line with nobody on.
void cLivePlayAI::CoverLeftFieldLineDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the shortstop third base and uses the right fielder as backup on a double down the left-field line with runners on.
void cLivePlayAI::CoverLeftFieldLineDoubleWithRunners()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Enables foul-ball options and keeps the right side ready for a double to left in foul territory.
void cLivePlayAI::CoverLeftFieldFoulDouble()
{
    Begin();
    EnableOptions(1);
    fn_801F86B0(this, 4);
    fn_801F86B0(this, 6);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Gives the second baseman third base on a double to right with nobody on.
void cLivePlayAI::CoverRightFieldDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the second baseman home on a double to right with runners on.
void cLivePlayAI::CoverRightFieldDoubleWithRunners()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses the left fielder's backup position on a double down the right-field line with nobody on.
void cLivePlayAI::CoverRightFieldLineDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the first baseman's coverage and sends the second baseman home on a double down the right-field line with runners on.
void cLivePlayAI::CoverRightFieldLineDoubleWithRunners()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses foul-ball options on a double to right and keeps the outfield ready.
void cLivePlayAI::CoverRightFieldFoulDouble()
{
    Begin();
    EnableOptions(1);
    fn_801F86B0(this, 2);
    fn_801F86B0(this, 8);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Prepares base coverage and right-field backup on a fly double to left with nobody on.
void cLivePlayAI::CoverLeftFieldFlyDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 4);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Gives the shortstop the third-base option on a fly double to left with a runner on first.
void cLivePlayAI::CoverLeftFieldFlyDoubleFirst()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 4);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Adds a first-base backup on a fly double to left with a runner on second.
void cLivePlayAI::CoverLeftFieldFlyDoubleSecond()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 4);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps home and first covered on a fly double to left with a runner on third.
void cLivePlayAI::CoverLeftFieldFlyDoubleThird()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 4);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Adds the pitcher and first-base options on a fly double to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldFlyDoubleSecondAndThird()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    fn_801F803C(this, 3);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the second baseman the third-base option on a fly double to right with nobody on.
void cLivePlayAI::CoverRightFieldFlyDoubleBasesEmpty()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    fn_801F803C(this, 5);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Queues the left-field backup on a fly double to right with a runner on first.
void cLivePlayAI::CoverRightFieldFlyDoubleFirst()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds pitcher support on a fly double to right with a runner on second.
void cLivePlayAI::CoverRightFieldFlyDoubleSecond()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds the first-base backup on a fly double to right with a runner on third.
void cLivePlayAI::CoverRightFieldFlyDoubleThird()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's home option on a fly double to right with runners at the corners.
void cLivePlayAI::CoverRightFieldFlyDoubleFirstAndThird()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered and adds the pitcher option on a fly double to right with runners on second and third.
void cLivePlayAI::CoverRightFieldFlyDoubleSecondAndThird()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the left-field pop-fly options and covers all four bases.
void cLivePlayAI::CoverLeftFieldPopFlyBasesEmpty()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps the catcher at home on a pop fly to left with a runner on third.
void cLivePlayAI::CoverLeftFieldPopFlyThird()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Assigns the shortstop and outfield on a pop fly to left.
void cLivePlayAI::CoverLeftFieldPopFly()
{
    Begin();
    fn_801F803C(this, 4);
    fn_801F803C(this, 5);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Applies a distance limit to the shortstop's assignment on a pop fly to center.
void cLivePlayAI::CoverCenterFieldPopFly()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 5);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    Unk802138AC(480.0f, 3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered during the alternate pop-fly assignment to center.
void cLivePlayAI::CoverCenterFieldPopFlyAlternate()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 5);
    fn_801F803C(this, 7);
    fn_801F803C(this, 6);
    fn_801F803C(this, 8);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    Unk802138AC(480.0f, 3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the right-field pop-fly options and backs up the infield.
void cLivePlayAI::CoverRightFieldPopFlyBasesEmpty()
{
    Begin();
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Queues a shortstop fallback and left-field backup on a pop fly to right.
void cLivePlayAI::CoverRightFieldPopFly()
{
    Begin();
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's home option on a pop fly to right with a runner on third.
void cLivePlayAI::CoverRightFieldPopFlyThird()
{
    Begin();
    fn_801F803C(this, 2);
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 0);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the left-field wall.
void cLivePlayAI::CoverOverWallLeft()
{
    Begin();
    fn_801F803C(this, 5);
    fn_801F803C(this, 4);
    fn_801F803C(this, 6);
    fn_801F803C(this, 7);
    fn_801F803C(this, 3);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the right-field wall.
void cLivePlayAI::CoverOverWallRight()
{
    Begin();
    fn_801F803C(this, 3);
    fn_801F803C(this, 8);
    fn_801F803C(this, 7);
    fn_801F803C(this, 2);
    fn_801F803C(this, 5);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Prepares bunt coverage with a runner on first.
void cLivePlayAI::SacrificeBuntFirstCoverage()
{
    Begin();
    EnableOptions(8);
    fn_801F803C(this, 0);
    fn_801F803C(this, 1);
    fn_801F803C(this, 2);
    fn_801F803C(this, 4);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares a play at first when the sacrifice bunt comes with a runner on second.
void cLivePlayAI::SacrificeBuntSecondPlayFirstCoverage()
{
    Begin();
    EnableOptions(8);
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    fn_801F803C(this, 1);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares a play at third when the sacrifice bunt comes with a runner on second.
void cLivePlayAI::SacrificeBuntSecondPlayThirdCoverage()
{
    Begin();
    EnableOptions(8);
    fn_801F803C(this, 0);
    fn_801F803C(this, 1);
    fn_801F8530(this, 2);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares the bunt responses with a runner on third.
void cLivePlayAI::SacrificeBuntThirdCoverage()
{
    Begin();
    EnableOptions(8);
    fn_801F803C(this, 0);
    fn_801F803C(this, 4);
    fn_801F83F0(this, 1);
    fn_801F8530(this, 2);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Queues the pitcher's backup and has the catcher cover home after the steal attempt.
void cLivePlayAI::CoverSecondStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    Unk8021A4A0(1);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    fn_802195D4(this, 1);
    AssignSelectedFielderToBase(3);

    Disable();
}

// Routes the shortstop to third-base backup and has the catcher cover home.
void cLivePlayAI::CoverThirdStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    fn_802195D4(this, 2);
    AssignSelectedFielderToBase(3);

    Disable();
}

// Assigns the catcher to home and covers the bases during the steal.
void cLivePlayAI::CoverHomeStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Covers the bases and puts the pitcher into the second-base running-play setup.
void cLivePlayAI::CoverSecondStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 1);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Covers the bases and places the pitcher for the throw to third.
void cLivePlayAI::CoverThirdStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps the catcher at home and readies the pitcher and outfield for the steal.
void cLivePlayAI::CoverHomeStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    fn_8021B6EC(this, 2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 3);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and sets the coverage for a pickoff at first.
void cLivePlayAI::CoverFirstBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToCoverBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 0);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and prepares a pickoff at second.
void cLivePlayAI::CoverSecondBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 1);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and prepares a pickoff at third.
void cLivePlayAI::CoverThirdBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    fn_802197A0(this, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Has the catcher cover home and holds the outfield behind the other bases.
void cLivePlayAI::WildPitchCoverage()
{
    Begin();
    fn_801F803C(this, 1);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 3, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps the catcher at home and gives second base a coverage fallback.
void cLivePlayAI::DroppedStrikeAtCatcherCoverage()
{
    Begin();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Builds the loose-ball options before assigning the dropped-strike coverage.
void cLivePlayAI::LooseDroppedStrikeCoverage()
{
    Begin();
    fn_801F803C(this, 1);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares the fielding drill with the assignment options for fielder slot five.
void cLivePlayAI::ResetAssignmentOptions()
{
    Begin();
    fn_801F803C(this, 5);
    StartOptions();
}

// Drops the cached ball and all nine player pointers while rebuilding the defense.
void cDefensiveLineup::ResetDefensiveRoster()
{
    mBall = 0;
    for (int slot = 0; slot < 9; ++slot)
        mDefenders[slot] = 0;
}

// Points live play at the ball and at the nine fielders on the field.
void cDefensiveLineup::LoadDefensiveRoster()
{
    mBall = mScene->mBall;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        SetDefender(it.GetPosition(), mScene->GetLineupPlayer(4, it.GetPosition()));
}

// Whether a batted ball comes off the bat at 65 miles an hour or more.
bool cLivePlayAI::IsHardHitBall(int, COORD3 velocity)
{
    bool hard;
    if (mBall->mAction == 1) {
        float speed = Length(velocity) * (1.0f / 17.6f);
        const float hardHitSpeed = 65.0f;
        hard = speed >= hardHitSpeed;
    } else {
        hard = false;
    }
    return hard;
}
