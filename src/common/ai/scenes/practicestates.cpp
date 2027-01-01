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
#include "common/frontend/ingame/feeventhandler.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"

#include <stdlib.h>

// Lets the practice of mode 8 end its play without waiting for the pitcher's animation.
static int gPracticeEndsEarly = 1;

// A state with a scene, like cSceneState. Only the start of a practice uses this one.
class cPracticeOpeningState : public cRegistryState {
public:
    cPracticeOpeningState(int id, cTPScene* scene) : cRegistryState(id), mScene(scene) {}

protected:
    cTPScene* mScene; // 0x18
};

// Starts the practice's scripts and, with two players side by side, splits the screen for them.
class cPracticeStartState : public cPracticeOpeningState {
public:
    cPracticeStartState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    float mUnk1C; // 0x1C cleared on entry
};

cPracticeStartState::cPracticeStartState(cTPScene* scene)
    : cPracticeOpeningState(kStatePracticeStart, scene)
{
}

void cPracticeStartState::Enter()
{
    mUnk1C = 0.0f;
    mScene->mUnk700->EnterGame();
    mScene->mUnk700->SetUpHalfInning();
    mScene->mUnk700->SetUpPlay();
    mScene->mScriptManager->StartPracticeIntro();
}

// Goes to the first play once the opening script is over. In the home run contest each player's
// scene moves to its own half of the screen.
void cPracticeStartState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive()) {
        if (mScene->GetRules()->mSplitScreen) {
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
    cPracticeSetUpPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPracticeSetUpPlayState::cPracticeSetUpPlayState(cTPScene* scene)
    : cSceneState(kStatePracticeSetUpPlay, scene)
{
}

void cPracticeSetUpPlayState::Enter()
{
    mScene->mUnk700->SetUpPlay();
    if (mScene->GetMode() == 6)
        mScene->mScriptManager->StartPracticeReplay();
}

// Mode 9 has no pitch, so it goes straight to the live play.
void cPracticeSetUpPlayState::Update()
{
    if (mScene->mScriptManager->AreScenePlaybackLayersIdle()) {
        if (cOverlayManager::sManager->IsFinished())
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
    cPracticeStartOfPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mPitchDone;      // 0x1C the pitch has ended without a play
    int mFramesLeft;     // 0x20 frames until the play is ended
    int mPitchDelay;     // 0x24 frames until the pitcher may throw
    int mResultSettled;  // 0x28 the frames of the pause are being counted
};

cPracticeStartOfPlayState::cPracticeStartOfPlayState(cTPScene* scene)
    : cSceneState(kStatePracticeStartOfPlay, scene)
{
}

// In the home run contest a pitcher without a controller waits a second before the pitch.
void cPracticeStartOfPlayState::Enter()
{
    mScene->mUnk700->StartPlay();
    mPitchDone = 0;
    mFramesLeft = 0;
    mPitchDelay = 0;
    mResultSettled = 0;
    if (mScene->GetMode() == 3 &&
        mScene->GetControllerSlot(!mScene->mBackend->mGame.mState->mState.mBattingSide) == -1)
        mPitchDelay = 60;
    mScene->mUnk700->mPitcherAI->mPitchAllowed = 0;
}

void cPracticeStartOfPlayState::Update()
{
    static int sFramesToNextPitch; // from one practice pitch's result to the next pitch

    if (cOverlayManager::sManager->IsFinished())
        Select(kStatePracticeOver);
    if (mScene->mUnk700->GetEventCode())
        Select(kStatePracticeLivePlay);
    if (mPitchDelay > 0)
        mPitchDelay -= gFrameStep;
    if (mPitchDelay <= 0)
        mScene->mUnk700->mPitcherAI->mPitchAllowed = 1;

    cBallActor* ball = mScene->mBall;
    switch (mScene->GetMode()) {
    case 3:
        if (mScene->GetControllerSlot(!mScene->mBackend->mGame.mState->mState.mBattingSide) == -1)
            sFramesToNextPitch = 135;
        else
            sFramesToNextPitch = 135;
        break;
    case 8:
        sFramesToNextPitch = 10;
        break;
    case 6:
        sFramesToNextPitch = 10;
        break;
    case 2:
        sFramesToNextPitch = 135;
        break;
    case 4:
        sFramesToNextPitch = 135;
        break;
    case 5:
        sFramesToNextPitch = 135;
        break;
    case 7:
        sFramesToNextPitch = 135;
        break;
    case 9:
        sFramesToNextPitch = 135;
        break;
    }

    if (mScene->GetMode() == 6) {
        if (!mPitchDone) {
            if (ball->mAction == 2)
                mPitchDone = 1;
        } else if (mResultSettled) {
            if (--mFramesLeft <= 0)
                Select(kStatePracticeEndOfPlay);
        } else {
            float time = 0.0f;
            bool settled = false;
            time = ball->GetFirstGroundTime();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            time = ball->GetFirstWallTime();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            time = ball->GetOverWallTime();
            if (time > 0.0f && time < ball->mFlightTime)
                settled = true;
            if (ball->mAction != 2 || settled) {
                mFramesLeft = sFramesToNextPitch;
                mResultSettled = 1;
            }
        }
    } else if (mScene->GetMode() == 8) {
        if ((ball->mAttachedPlayer && ball->mAttachedPlayer->mSlot == 1) ||
            ball->mFlightTime > 2.0f) {
            if (!gPracticeEndsEarly) {
                cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
                if (!IsAnimationCode6(pitcher, 0) && !IsAnimationCode5(pitcher, 0))
                    Select(kStatePracticeEndOfPlay);
            } else {
                Select(kStatePracticeEndOfPlay);
            }
        }
    } else if (!mPitchDone) {
        if (ball->mAction == 2) {
            mPitchDone = 1;
            mFramesLeft = sFramesToNextPitch + rand() % 20;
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
    cPracticeLivePlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mFramesLeft; // 0x1C frames until the play is checked for its end
};

cPracticeLivePlayState::cPracticeLivePlayState(cTPScene* scene)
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
    if (mScene->GetMode() != 7 && cOverlayManager::sManager->IsFinished())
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
            if (Length(ball->GetVelocityAfter(0.0f)) < 400.0f) {
                if (state == 5)
                    over = true;
            }
            float overWallTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
            if (overWallTime > 0.0f && ball->mFlightTime > overWallTime + 3.0f)
                over = true;
            if (ball->mFlightTime > 28.0f)
                over = true;
            if (umpire->HasDeadBallRuling())
                over = true;
            if (over)
                Select(kStatePracticeEndOfPlay);
        } else if (mScene->GetMode() == 9) {
            float timeSinceThrow = ball->GetFlightTime() - ball->GetFirstGroundTime();
            float flightTime = ball->GetFlightTime();
            float overWallTime = ball->GetOverWallTime();
            int dead = 0;
            if (ball->mPoseState == 2 || ball->mPoseState == 6)
                dead = 1;
            const float overWallLimit = 1.0f;
            const float throwLimit = 3.0f;
            float distanceSquared =
                (mScene->mPlayers[5]->mPosition.x - ball->mPosition.x) *
                    (mScene->mPlayers[5]->mPosition.x - ball->mPosition.x) +
                (mScene->mPlayers[5]->mPosition.z - ball->mPosition.z) *
                    (mScene->mPlayers[5]->mPosition.z - ball->mPosition.z);
            const float distanceLimit = 1440000.0f;
            int over = 0;
            if (overWallTime > 0.0f && (flightTime > overWallTime + overWallLimit || dead == 1))
                over = 1;
            else if (mScene->mThrowTargets->HasTargetDown() == 1)
                over = 1;
            else if (distanceSquared > distanceLimit && timeSinceThrow > throwLimit)
                over = 1;
            if (over == 1) {
                Select(kStatePracticeEndOfPlay);
                mScene->mGameCannon->PickShot();
            }
        } else if (ball->mLandingTime - ball->mFlightTime > 0.5f) {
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
    cPracticeEndOfPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPracticeEndOfPlayState::cPracticeEndOfPlayState(cTPScene* scene)
    : cSceneState(kStatePracticeEndOfPlay, scene)
{
}

// Takes the next ball from the pool. When the pool hands back the same ball, asks once more.
void cPracticeEndOfPlayState::Enter()
{
    if (mScene->GetMode() != 7 && mScene->GetMode() != 9) {
        cBallActor* ball = mScene->mBall;
        mScene->BringInNextBall();
        if (mScene->mBall == ball)
            mScene->BringInNextBall();
    }
    if (mScene->GetMode() != 9)
        mScene->mUnk700->FinishPlay();
}

void cPracticeEndOfPlayState::Update()
{
    if (cOverlayManager::sManager->IsFinished())
        Select(kStatePracticeOver);
    if (mScene->GetMode() == 9) {
        if (mScene->mGameCannon->IsAimed() == 0)
            return;
        mScene->mUnk700->FinishPlay();
    }
    Select(kStatePracticeSetUpPlay);
}

void cPracticeEndOfPlayState::Leave()
{
    mScene->mUnk700->CleanUpPlay();
}

// The practice is over: after two seconds its closing script runs, and the result screens follow.
class cPracticeOverState : public cSceneState {
public:
    cPracticeOverState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mUpdates;      // 0x1C updates since the practice ended
    int mScreensShown; // 0x20 the result screens are up
};

cPracticeOverState::cPracticeOverState(cTPScene* scene)
    : cSceneState(kStatePracticeOver, scene)
{
    mScreensShown = 0;
    mUpdates = 0;
}

void cPracticeOverState::Enter()
{
    mScreensShown = 0;
    mUpdates = 0;
    cOverlayManager::sManager->Show(FEHANDLER_VIEW_RESULT);
}

void cPracticeOverState::Update()
{
    int wait = 120 / gFrameStep;
    ++mUpdates;
    if (mUpdates == wait) {
        mScene->mUnk700->EndGame();
        mScene->mScriptManager->StartPracticeEnding();
    } else if (mUpdates > wait) {
        if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
            !mScreensShown) {
            cOverlayManager::sManager->Show(FEHANDLER_VIEW_GAME_OVER);
            mScreensShown = 1;
        }
    }
}

void cPracticeOverState::Leave()
{
}

void AddPracticeStates(cTPScene* scene)
{
    scene->Append(new ((cMemHeap*)0) cPracticeStartState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeSetUpPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeStartOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeLivePlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeEndOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPracticeOverState(scene));
}

// Leaves whatever step the practice was in without running its exit, and starts over.
void ResetPracticeStates(cTPScene* scene)
{
    scene->SetCurrent(0);
    scene->Select(kStatePracticeStart);
}
