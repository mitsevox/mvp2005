// liveplaycatchball.cpp: predicts who catches the ball, and keeps what the live-play AI shares (EA's
// /mvp2004/source/common/ai/fielder/liveplaycatchball.cpp, first named at 0x802027B0). The edge
// with liveplayenum.cpp, first named at 0x80207B00, is not in the binary.
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"

// Finds somebody to cover the base of a fielder who goes for the batted ball, when it is some
// runner's next base. When Unk801EA458 passes, a runner who has reached it counts too.
void cLivePlayAI::CoverBaseLeftForBall(int slot, float, const COORD3* point)
{
    if (mSituation.mUnk0 != 1)
        return;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base == -1 || mSituation.mBaseAssignmentsA4.GetSlot(base) != -1)
        return;
    int unk = Unk801EA458();
    bool needed = false;
    if (HasRunnerForBaseTest(3, base, 0) == 1
        || (unk == 1 && HasRunnerForBaseTest(6, base, 0) == 1))
        needed = true;
    if (needed == 1) {
        int cover = 0;
        if (base == BASE_FIRST) {
            if (!unk) {
                const float near = 600.0f * 600.0f;
                float distance = GroundLengthSquared(*point);
                if (distance < near
                    && mSituation.mBaseAssignments90.FindLastAssignedBase(INFIELD_SECONDBASE) == -1)
                    cover = INFIELD_SECONDBASE;
            }
        } else if (base == BASE_SECOND) {
            if (slot == INFIELD_SECONDBASE)
                cover = INFIELD_SHORTSTOP;
            else
                cover = INFIELD_SECONDBASE;
        } else if (base == BASE_THIRD) {
            cover = INFIELD_SHORTSTOP;
        }
        HaveFielderCoverFor(cover, base, slot, point);
    }
}

// Has a fielder cover a base in place of the one who leaves it, unless they are on the ball or the
// user controls them.
void cLivePlayAI::HaveFielderCoverFor(int slot, int base, int leavingSlot, const COORD3*)
{
    int secondary = mFielderAI->mSecondaryFielderCount > 0 ? mFielderAI->GetSecondaryFielderSlot(0)
                                                           : -1;
    int primary = mFielderAI->mPrimaryFielderCount > 0 ? mFielderAI->GetPrimaryFielderSlot(0) : -1;
    if (mSituation.mSelectedFielderSlot != slot && secondary != slot && primary != slot) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(1, 1);
        mSituation.mBaseAssignments90.Clear(base);
        mSituation.mBaseAssignmentsA4.SetSlot(base, leavingSlot);
        QueueBaseCoverTask(base, 1);
    }
}

// Goes through the runners who are in play, the leading one first. A runner is bound for the base
// they are forced to, else the one they can advance to, else the one they head for. In mode 0 that
// base needs a cover, and so does the one they come from, or the one after it when they are not
// past their last base yet. In mode 1 it needs one only for a runner who has yet to get half way
// there, with the ball fielded over 30 feet from the base, and the base after it may need one
// until the ball is all but fielded.
void BaseCoverNeeds::Find()
{
    bool imminent = mFielderAI->IsBallControlImminent();
    COORD3 point = gNoCoords;
    mFielderAI->EstimateBallControlTime(&point);
    for (cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot(); runner;
         runner = mRunnerAI->GetRunnerBehind(runner, 0)) {
        cPlayerPart58C& movement = *runner;
        if (movement.IsLiveRunner() == 1) {
            int next = BASE_FIRST;
            int reached = movement.mTargetBase;
            if (movement.mInt30 != -1)
                next = movement.mInt30;
            int base;
            if (movement.GetForceBase(0) != -1)
                base = movement.GetForceBase(0);
            else if (movement.Unk80255028() != -1)
                base = movement.Unk80255028();
            else
                base = next;
            bool ahead = base > reached;
            if (ahead == true) {
                switch (mMode) {
                case 0:
                    if (reached != -1) {
                        SetNeeded(reached, 1);
                        if (mBases[reached].mRunner == 0)
                            mBases[reached].mRunner = runner;
                    }
                    SetNeeded(base, 1);
                    mBases[base].mRunner = runner;
                    break;
                case 1: {
                    float progress = 0.0f;
                    int from = -1;
                    int to = -1;
                    mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &from, &to);
                    if (to < base || progress < 0.5f) {
                        if (FlatDistanceSquared(point, GetBasePosition(base))
                            > FEET_SQUARED(30.0f)) {
                            SetNeeded(base, 1);
                            mBases[base].mRunner = runner;
                        }
                    }
                    if (!imminent && base <= BASE_THIRD) {
                        mBases[base + 1].mMayBeNeeded = 1;
                        if (mBases[base + 1].mRunner == 0)
                            mBases[base + 1].mRunner = runner;
                    }
                    break;
                }
                }
            } else {
                switch (mMode) {
                case 0:
                    SetNeeded(base, 1);
                    mBases[base].mRunner = runner;
                    SetNeeded(base + 1, 1);
                    if (mBases[base + 1].mRunner == 0)
                        mBases[base + 1].mRunner = runner;
                    break;
                case 1:
                    if (!imminent) {
                        mBases[base + 1].mMayBeNeeded = 1;
                        if (mBases[base + 1].mRunner == 0)
                            mBases[base + 1].mRunner = runner;
                    }
                    break;
                }
            }
        }
    }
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
    mOverWallTime = -1.0f;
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
    mOverWallPoint = gZeroCoord3;
    mUnk5A4 = gZeroCoord3;
    mAction.Reset();
}

// Goes back to a task with no target.
void FielderTask::Reset()
{
    mCode = 0;
    mUnk80 = -1.0f;
    mUnk84 = 0.0f;
    mUnk4 = 0;
    mUnk8 = 2;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnkC = 2;
    mTargetBase = -1;
    mUnk20 = 0;
    mUnk24 = 0;
    mUnkC0 = 0;
    mUnkC4 = 0;
    mUnkB4 = 0;
    mUnkB8 = 0;
    mUnkBC = 0;
    mUnk9C = 0;
    mUnk94 = 0;
    mUnk98 = 0;
    mUseSelectedCatchPoint = 0;
    mUnkAC = 0;
    mUnkA0 = 0;
    mUnk10 = 10;
    mUnkA4 = 1;
    mUnkB0 = 0;
    mTargetPlayer = 0;
    mUnk88 = 0.0f;
    mUnkC8 = THROW_ZONE_CENTER;
    mRemainingTime = 0.0f;
    mUnk8C = 0.0f;
    mUnkCC = -1;
    mUnkD0 = 0;
    mUnk2C = gNoCoords;
    mUnk44 = gNoCoords;
    mUnk50 = gNoCoords;
    mUnk38 = gNoCoords;
    mUnk5C = gNoCoords;
    mUnk68 = gNoCoords;
    mUnk74 = gNoCoords;
    mUnkD4 = 0;
}

// Whether the active task takes precedence when the AI considers another assignment.
bool FielderTask::HasPriorityAssignment()
{
    if (mUseSelectedCatchPoint == 1)
        return true;
    switch (mCode) {
    case 2:
    case 4:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 13:
    case 16:
    case 18:
    case 24:
    case 25:
    case 26:
    case 28:
    case 32:
    case 35:
    case 36:
        return true;
    }
    return false;
}

// Identifies the task codes for which the fielding AI checks a catch animation.
bool FielderTask::UsesCatchAnimation()
{
    switch (mCode) {
    case 9:
    case 10:
    case 11:
    case 49:
        return true;
    default:
        return false;
    }
}

// Identifies tasks that supply a target for the live ball.
bool FielderTask::HasBallTarget()
{
    switch (mCode) {
    case 9:
    case 10:
    case 11:
    case 28:
    case 29:
    case 42:
    case 44:
    case 45:
    case 49:
        return true;
    default:
        return false;
    }
}

// Identifies the entries skipped before the AI examines the next ball task.
bool FielderTask::IsSkippedInBallTaskSearch()
{
    switch (mCode) {
    case 0:
    case 1:
    case 23:
    case 37:
    case 38:
    case 41:
        return true;
    default:
        return false;
    }
}

// Starts with no play in progress.
cLivePlayData::cLivePlayData(cTPScene* scene) : cDefensiveLineup(scene)
{
    Reset();
}

// Ends the play: the lineup, the situation, the predictions and every task.
void cLivePlayData::Reset()
{
    ResetDefensiveRoster();
    mPlay = 0;
    mUnk3A68 = 0;
    mUnk3A6C = 0;
    mTaskFielderSlot = -1;
    mTaskFielder = 0;
    mSituation.Reset();
    mPredictions.Reset();
    ClearTasks();
}

// Shares the fielding AI's defensive positioning and alignment tables with live play.
void cLivePlayData::SetFielderAI(cFielderAIPrivate* ai)
{
    mFielderAI = ai;
}

// Supplies the outs in the current half-inning to the live-play decisions.
int cLivePlayData::GetOutCount()
{
    return mScene->mBackend->mGame.mState->mState.mOuts;
}

// Selects the defensive slot whose queued tasks the live-play AI is processing.
void cLivePlayData::SelectTaskFielder(int slot)
{
    mTaskFielderSlot = slot;
    FielderTaskRecord* tasks = mTasks.mRecords;
    mTaskFielder = tasks + slot;
}

// The ball is already held or the selected fielder's catch time is less than one second away.
bool cLivePlayData::IsBallHeldOrCatchImminent()
{
    if (mBall->mAttachedPlayer != 0 || mSituation.mUnk78 - mScene->mFrameCount * (1.0f / 60.0f) < 1.0f)
        return true;
    return false;
}

// Whether the whole window fits before the ball event or the earlier recorded prediction.
bool cLivePlayData::HasTimeBeforeBallEvent(float window)
{
    cBallActor* ball = mBall;
    float eventTime = ball->FindNextEventTime(FLIGHT_GROUND, ball->mFlightTime);
    if (eventTime > 0.0f) {
        eventTime -= ball->mFlightTime;
        eventTime += mScene->mFrameCount * (1.0f / 60.0f);
        if (mPredictions.mBallEventTime > 0.0f && eventTime > mPredictions.mBallEventTime)
            eventTime = mPredictions.mBallEventTime;
        if (mScene->mFrameCount * (1.0f / 60.0f) + window < eventTime)
            return true;
    }
    return false;
}

// Whether a user controls the team in the field.
bool cLivePlayData::IsUserFielding()
{
    cGameSettings* options = mScene->mBackend->mSettings;
    if (options->mMode == 3)
        return false;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    bool user = false;
    if (options->mControllerSlots[side] != -1)
        user = true;
    return user;
}

// Whether the scene's options select mode 1 for the live-play checks.
bool cLivePlayData::IsSceneOptionMode1()
{
    return mScene->mBackend->mSettings->mMode == 1;
}

// Whether the scene's options select mode 2 for the live-play checks.
bool cLivePlayData::IsSceneOptionMode2()
{
    return mScene->mBackend->mSettings->mMode == 2;
}

// Called when a throw's length can't be worked out. The game does nothing here.
void cLivePlayData::Unk80205684()
{
}

// What matters most to the club in the field, from the inning before the last scheduled one on. It
// is the next run when they are level or one ahead, and the outs when they are three or more ahead.
int FieldingPredictor::GetPlayPriority()
{
    cBackend* backend = mScene->mBackend;
    if (!backend)
        return PRIORITY_NORMAL;
    cInGameState* game = backend->mGame.mState;
    int innings = backend->mSettings->mInningLimit;
    int inning = game->GetInning() + 1;
    int fielding = game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int batting = game->GetTeam(game->GetBattingSide())->GetRuns();
    if (inning >= innings - 1 && (fielding == batting || fielding == batting + 1))
        return PRIORITY_STOP_RUN;
    if (inning > innings - 2 && fielding >= batting + 3)
        return PRIORITY_OUTS;
    return PRIORITY_NORMAL;
}

// Chooses the runner whose fly ball or force the fielders play for. It is chosen once an update
// unless again is set.
void FieldingPredictor::ChooseOut(int, int again)
{
    if (mSituation.mOutCandidates.mUnkC4.GetUpdate() == mUnk3A6C && !again)
        return;
    mSituation.mOutCandidates.mUnkC4.SetUpdate(mUnk3A6C);
    mSituation.mOutCandidates.mUnkC0 = again;
    if (mSituation.mOutCandidates.GetNextBase() != -1) {
        if (again == 1)
            mSituation.mOutCandidates.mCurrent++;
        return;
    }
    mSituation.mOutCandidates.ClearFirstAndBatter();
    mSituation.mOutCandidates.ResetSelection();
    mSituation.mPlayPriority = GetPlayPriority();
    switch (GetOutCount()) {
    case 0:
        EvaluateNoOutsPlay(mSituation.mPlayPriority);
        break;
    case 1:
        ChooseOutOrDoublePlay(mSituation.mPlayPriority);
        break;
    case 2:
        ChooseLastOut(mSituation.mPlayPriority);
        break;
    default:
        mSituation.mOutCandidates.mNoOut = 1;
        break;
    }
    for (int i = 0; i < mSituation.mOutCandidates.mCount; i++) {
        if (mSituation.mOutCandidates.mEntries[i].mKind == OUT_BY_RUN) {
            RunnerOutChance* saved = mSituation.mEstimates.GetOutChance(
                mSituation.mOutCandidates.mEntries[i].mRunner->mSlot);
            mSituation.mOutCandidates.mEntries[i].mPoint = saved->mPoint;
        }
    }
}

// Whether the runner in a slot wins the game by scoring: the home club bats in the last scheduled
// inning or later, and the score is level.
bool FieldingPredictor::IsWinningRun(int slot)
{
    if (slot == -1)
        return false;
    cTPScene* scene = mScene;
    int innings = scene->mBackend->mSettings->mInningLimit;
    int inning = scene->GetRoster()->GetInning() + 1;
    bool home = scene->GetPlayer(slot)->mInt708 == TEAM_HOME;
    cInGameState* game = scene->GetRoster();
    int fielding = game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int batting = game->GetTeam(game->GetBattingSide())->GetRuns();
    if (inning >= innings && home == true && fielding == batting)
        return true;
    return false;
}
