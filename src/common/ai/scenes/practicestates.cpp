// practicestates.cpp: the steps of the practice and mini-game modes, where one pitch or hit is
// played after another with no innings between them. The file name is ours: no path names the file,
// and only the order of its functions and tables marks where it starts and ends.
#include "common/ai/scenes/scenestates.h"
#include "common/ai/fielder/fieldergamecannon.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"

#include <stdlib.h>

extern "C" {
void fn_80157734(cScriptManager* scripts);
void fn_801580A0(cScriptManager* scripts);
void fn_801594A8(cScriptManager* scripts);
void fn_8017AFA0(cAIManager* manager);
void fn_8017B0D8(cAIManager* manager);
void fn_8017B238(cAIManager* manager);
void fn_8017BB60(cAIManager* manager);
void fn_8017BBF4(cAIManager* manager);
void fn_8017BE28(cAIManager* manager);
void fn_801A505C(cScene* scene);
}

// Frames from one practice pitch's result to the next pitch.
extern int lbl_8068BD78;
// Lets fielding practice go on without waiting for the catcher's animation.
extern int lbl_8061CA18;

// Starts the practice's scripts and, with two players side by side, splits the screen for them.
class cPracticeStartState : public cSceneState {
public:
    cPracticeStartState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    float mUnk1C; // 0x1C cleared on entry
};

cPracticeStartState::cPracticeStartState(cScene* scene)
    : cSceneState(kStatePracticeStart, scene)
{
}

void cPracticeStartState::Enter()
{
    mUnk1C = 0.0f;
    mScene->mUnk700->Update();
    fn_8017AFA0(mScene->mUnk700);
    fn_8017B0D8(mScene->mUnk700);
    fn_80157734(mScene->mScriptManager);
}

// Goes to the first play once the opening script is over. In the home run contest each player's
// scene moves to its own half of the screen.
void cPracticeStartState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()) {
        if (fn_801A6DB8(mScene)->mSplitScreen) {
            gFirstGameLoop->GetScene(0)->GetLayer(cSceneBase::kMainLayer)->mVisible = 1;
            gFirstGameLoop->GetScene(0)->GetLayer(cSceneBase::kMainLayer)->SetViewport("hrdsplit1");
            gFirstGameLoop->GetScene(1)->GetLayer(cSceneBase::kMainLayer)->mVisible = 1;
            gFirstGameLoop->GetScene(1)->GetLayer(cSceneBase::kMainLayer)->SetViewport("hrdsplit2");
        }
        Select(kStatePracticeSetUpPlay);
    }
}

void cPracticeStartState::Leave()
{
}

// Puts the players in place for the next pitch.
class cPracticeSetUpPlayState : public cSceneState {
public:
    cPracticeSetUpPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPracticeSetUpPlayState::cPracticeSetUpPlayState(cScene* scene)
    : cSceneState(kStatePracticeSetUpPlay, scene)
{
}

void cPracticeSetUpPlayState::Enter()
{
    fn_8017B0D8(mScene->mUnk700);
    if (mScene->GetMode() == 6)
        fn_801594A8(mScene->mScriptManager);
}

// Mode 9 has no pitch, so it goes straight to the live play.
void cPracticeSetUpPlayState::Update()
{
    if (mScene->mScriptManager->AreScenePlaybackLayersIdle()) {
        if (lbl_80619D10->IsPracticeOver())
            Select(kStatePracticeOver);
        else if (mScene->GetMode() == 9)
            Select(kStatePracticeLivePlay);
        else
            Select(kStatePracticeStartOfPlay);
    }
}

void cPracticeSetUpPlayState::Leave()
{
}

// Waits for the pitch and for its result. A ball put in play leads to the live play. A ball that is
// not leads to the next pitch after a pause.
class cPracticeStartOfPlayState : public cSceneState {
public:
    cPracticeStartOfPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mPitchDone;      // 0x1C the pitch has ended without a play
    int mFramesLeft;     // 0x20 frames until the play is ended
    int mPitchDelay;     // 0x24 frames until the pitcher may throw
    int mResultSettled;  // 0x28 the frames of the pause are being counted
};

cPracticeStartOfPlayState::cPracticeStartOfPlayState(cScene* scene)
    : cSceneState(kStatePracticeStartOfPlay, scene)
{
}

// In the home run contest a pitcher without a controller waits a second before the pitch.
void cPracticeStartOfPlayState::Enter()
{
    fn_8017B238(mScene->mUnk700);
    mPitchDone = 0;
    mFramesLeft = 0;
    mPitchDelay = 0;
    mResultSettled = 0;
    if (mScene->GetMode() == 3 &&
        mScene->GetControllerSlot(!mScene->mBackend->mGame.mState->mState.mBattingSide) == -1)
        mPitchDelay = 60;
    mScene->mUnk700->mPitcherAI->mUnk7C = 0;
}

void cPracticeStartOfPlayState::Update()
{
    if (lbl_80619D10->IsPracticeOver())
        Select(kStatePracticeOver);
    if (mScene->mUnk700->GetEventCode())
        Select(kStatePracticeLivePlay);
    if (mPitchDelay > 0)
        mPitchDelay -= gFrameStep;
    if (mPitchDelay <= 0)
        mScene->mUnk700->mPitcherAI->mUnk7C = 1;

    cBallActor* ball = mScene->mBall;
    switch (mScene->GetMode()) {
    case 3:
        if (mScene->GetControllerSlot(!mScene->mBackend->mGame.mState->mState.mBattingSide) == -1)
            lbl_8068BD78 = 135;
        else
            lbl_8068BD78 = 135;
        break;
    case 8:
        lbl_8068BD78 = 10;
        break;
    case 6:
        lbl_8068BD78 = 10;
        break;
    case 2:
        lbl_8068BD78 = 135;
        break;
    case 4:
        lbl_8068BD78 = 135;
        break;
    case 5:
        lbl_8068BD78 = 135;
        break;
    case 7:
        lbl_8068BD78 = 135;
        break;
    case 9:
        lbl_8068BD78 = 135;
        break;
    }

    if (mScene->GetMode() == 6) {
        if (!mPitchDone) {
            if (ball->mUnk38C == 2)
                mPitchDone = 1;
        } else if (mResultSettled) {
            if (--mFramesLeft <= 0)
                Select(kStatePracticeEndOfPlay);
        } else {
            float time = 0.0f;
            bool settled = false;
            time = ball->GetFirstEvent11Time();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            time = ball->GetFirstEvent10Time();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            time = ball->GetFirstEvent3Time();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            if (ball->mUnk38C != 2 || settled) {
                mFramesLeft = lbl_8068BD78;
                mResultSettled = 1;
            }
        }
    } else if (mScene->GetMode() == 8) {
        if ((ball->mAttachedPlayer && ball->mAttachedPlayer->mSlot == 1) ||
            ball->mFlightTime > 2.0f) {
            if (!lbl_8061CA18) {
                cPlayer* batter = mScene->GetLineupPlayer(4, 0);
                if (!IsAnimationCode6(batter, 0) && !IsAnimationCode5(batter, 0))
                    Select(kStatePracticeEndOfPlay);
            } else {
                Select(kStatePracticeEndOfPlay);
            }
        }
    } else if (!mPitchDone) {
        if (ball->mUnk38C == 2) {
            mPitchDone = 1;
            mFramesLeft = lbl_8068BD78 + rand() % 20;
        }
    } else if (--mFramesLeft <= 0) {
        Select(kStatePracticeEndOfPlay);
    }
}

void cPracticeStartOfPlayState::Leave()
{
}

// Lets a play run until its result is clear, then ends it.
class cPracticeLivePlayState : public cSceneState {
public:
    cPracticeLivePlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mFramesLeft; // 0x1C frames until the play is checked for its end
};

cPracticeLivePlayState::cPracticeLivePlayState(cScene* scene)
    : cSceneState(kStatePracticeLivePlay, scene)
{
}

void cPracticeLivePlayState::Enter()
{
    if (mScene->GetMode() == 6 || mScene->GetMode() == 7 || mScene->GetMode() == 9)
        mFramesLeft = 60;
    else
        mFramesLeft = rand() % 20 + 145;
}

void cPracticeLivePlayState::Update()
{
    if (mScene->GetMode() != 7 && lbl_80619D10->IsPracticeOver())
        Select(kStatePracticeOver);

    cUmpireAI* umpire = mScene->mUnk700->mUmpireAI;
    --mFramesLeft;
    if (mScene->GetMode() == 7 && mFramesLeft < 20 && !umpire->HasBallRuling())
        mFramesLeft = 20;

    if (mFramesLeft <= 0) {
        cBallActor* ball = mScene->mBall;
        if (mScene->GetMode() == 7) {
            int state = ball->mPoseState;
            bool over = false;
            if (state == 2 || state == 6)
                over = true;
            if (Length(ball->Unk80189618(0.0f)) < 400.0f) {
                if (state == 5)
                    over = true;
            }
            float bounceTime = ball->FindNextEventTime(0.0f, 3);
            if (bounceTime > 0.0f && ball->mFlightTime > bounceTime + 3.0f)
                over = true;
            if (ball->mFlightTime > 28.0f)
                over = true;
            if (umpire->HasDeadBallRuling())
                over = true;
            if (over)
                Select(kStatePracticeEndOfPlay);
        } else if (mScene->GetMode() == 9) {
            float timeSinceThrow = ball->GetFlightTime() - ball->GetFirstEvent11Time();
            float flightTime = ball->GetFlightTime();
            float bounceTime = ball->GetFirstEvent3Time();
            int dead = 0;
            if (ball->mPoseState == 2 || ball->mPoseState == 6)
                dead = 1;
            const float bounceLimit = 1.0f;
            const float throwLimit = 3.0f;
            float distanceSquared =
                (mScene->mPlayers[5]->mPosition.x - ball->mPosition.x) *
                    (mScene->mPlayers[5]->mPosition.x - ball->mPosition.x) +
                (mScene->mPlayers[5]->mPosition.z - ball->mPosition.z) *
                    (mScene->mPlayers[5]->mPosition.z - ball->mPosition.z);
            const float distanceLimit = 1440000.0f;
            int over = 0;
            if (bounceTime > 0.0f && (flightTime > bounceTime + bounceLimit || dead == 1))
                over = 1;
            else if (mScene->mThrowTargets->HasTargetDown() == 1)
                over = 1;
            else if (distanceSquared > distanceLimit && timeSinceThrow > throwLimit)
                over = 1;
            if (over == 1) {
                Select(kStatePracticeEndOfPlay);
                mScene->mGameCannon->PickShot();
            }
        } else if (ball->mUnk3F0 - ball->mFlightTime > 0.5f) {
            mFramesLeft = 40;
        } else if (mScene->GetMode() != 3 && !umpire->HasBallRuling()) {
            mFramesLeft = 20;
        } else {
            Select(kStatePracticeEndOfPlay);
        }
    }
}

void cPracticeLivePlayState::Leave()
{
}

// Puts the ball away and clears the play for the next one.
class cPracticeEndOfPlayState : public cSceneState {
public:
    cPracticeEndOfPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPracticeEndOfPlayState::cPracticeEndOfPlayState(cScene* scene)
    : cSceneState(kStatePracticeEndOfPlay, scene)
{
}

// Takes the next ball from the pool. When the pool hands back the same ball, asks once more.
void cPracticeEndOfPlayState::Enter()
{
    if (mScene->GetMode() != 7 && mScene->GetMode() != 9) {
        cBallActor* ball = mScene->mBall;
        fn_801A505C(mScene);
        if (mScene->mBall == ball)
            fn_801A505C(mScene);
    }
    if (mScene->GetMode() != 9)
        fn_8017BB60(mScene->mUnk700);
}

void cPracticeEndOfPlayState::Update()
{
    if (lbl_80619D10->IsPracticeOver())
        Select(kStatePracticeOver);
    if (mScene->GetMode() == 9) {
        if (mScene->mGameCannon->IsAimed() == 0)
            return;
        fn_8017BB60(mScene->mUnk700);
    }
    Select(kStatePracticeSetUpPlay);
}

void cPracticeEndOfPlayState::Leave()
{
    fn_8017BBF4(mScene->mUnk700);
}

// The practice is over: after two seconds its closing script runs, and the result screens follow.
class cPracticeOverState : public cSceneState {
public:
    cPracticeOverState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mUpdates;      // 0x1C updates since the practice ended
    int mScreensShown; // 0x20 the result screens are up
};

cPracticeOverState::cPracticeOverState(cScene* scene)
    : cSceneState(kStatePracticeOver, scene)
{
    mScreensShown = 0;
    mUpdates = 0;
}

void cPracticeOverState::Enter()
{
    mScreensShown = 0;
    mUpdates = 0;
    fn_800AB9A8(lbl_80619D10, 0);
}

void cPracticeOverState::Update()
{
    int wait = 120 / gFrameStep;
    ++mUpdates;
    if (mUpdates == wait) {
        fn_8017BE28(mScene->mUnk700);
        fn_801580A0(mScene->mScriptManager);
    } else if (mUpdates > wait) {
        if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
            !mScreensShown) {
            fn_800AB9A8(lbl_80619D10, 1);
            mScreensShown = 1;
        }
    }
}

void cPracticeOverState::Leave()
{
}

void AddPracticeStates(cScene* scene)
{
    scene->Append(new ((cMemHeap*)0) cPracticeStartState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeSetUpPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeStartOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeLivePlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeEndOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeOverState(scene));
}

// Leaves whatever step the practice was in without running its exit, and starts over.
void ResetPracticeStates(cScene* scene)
{
    scene->SetCurrent(0);
    scene->Select(kStatePracticeStart);
}
