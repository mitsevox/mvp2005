// gamestates.cpp: the steps of a ball game, from the opening scripts through every pitch of each
// half-inning to the end of the game. The file name is ours: no path names the file, and only the
// order of its functions and tables marks where it starts and ends.
#include "common/ai/scenes/scenestates.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireai.h"
#include "common/camera/presentationcamera.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/ingame/feeventhandler.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"

// The step the registry holds before the game starts.
class cInitialState : public cSceneState {
public:
    cInitialState(cTPScene* scene);
    virtual void Enter() {}
    virtual void Update();
    virtual void Leave() {}
};

cInitialState::cInitialState(cTPScene* scene)
    : cSceneState(kStateInitial, scene)
{
}

void cInitialState::Update()
{
    Select(kStateStartOfGame);
}

// Runs the scripts that introduce the game.
class cStartOfGameState : public cSceneState {
public:
    cStartOfGameState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mUpdates; // 0x1C updates since the step began
};

cStartOfGameState::cStartOfGameState(cTPScene* scene)
    : cSceneState(kStateStartOfGame, scene)
{
}

void cStartOfGameState::Enter()
{
    if (GetSceneType() != kSceneTypePreviewStadium) {
        mScene->mUnk700->EnterGame();
        mScene->mUnk700->SetUpHalfInning();
        mUpdates = 0;
    }
}

// The scripts start on the third update. The first play is set up when they are done.
void cStartOfGameState::Update()
{
    if (mUpdates == 2)
        mScene->mScriptManager->StartGameIntro();
    else if (mUpdates > 2) {
        if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
            Select(kStateSetUpPlay);
    }
    ++mUpdates;
}

void cStartOfGameState::Leave()
{
    mScene->mUnk700->ResetPlayEvents();
}

// The teams have changed sides.
class cStartOfHalfInningState : public cSceneState {
public:
    cStartOfHalfInningState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cStartOfHalfInningState::cStartOfHalfInningState(cTPScene* scene)
    : cSceneState(kStateStartOfHalfInning, scene)
{
}

void cStartOfHalfInningState::Enter()
{
    mScene->mUnk700->SetUpHalfInning();
    cStartOfHalfInningEvent event(&mScene->mSceneEventNode);
    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_PRE_SETUP_INNING, 0, 0, 0);
}

void cStartOfHalfInningState::Update()
{
    Select(kStateHalfInningIntro);
}

void cStartOfHalfInningState::Leave()
{
    mScene->mUnk700->SetUpBullpenFieldPair();
}

// Runs the scripts between two half-innings.
class cHalfInningIntroState : public cSceneState {
public:
    cHalfInningIntroState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cHalfInningIntroState::cHalfInningIntroState(cTPScene* scene)
    : cSceneState(kStateHalfInningIntro, scene)
{
}

void cHalfInningIntroState::Enter()
{
    mScene->mScriptManager->StartHalfInningIntro();
}

void cHalfInningIntroState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
        Select(kStateSetUpPlay);
}

void cHalfInningIntroState::Leave()
{
    mScene->mUnk700->ClearBullpenFieldPair();
}

// Puts the players in place for the next pitch and runs the scripts that lead up to it.
class cSetUpPlayState : public cSceneState {
public:
    cSetUpPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cSetUpPlayState::cSetUpPlayState(cTPScene* scene)
    : cSceneState(kStateSetUpPlay, scene)
{
}

void cSetUpPlayState::Enter()
{
    mScene->mUnk700->SetUpPlay();
    mScene->mScriptManager->StopScenePlayback();
    mScene->mScriptManager->StartPrePitchScripts();
}

void cSetUpPlayState::Update()
{
    if (mScene->mScriptManager->AreScenePlaybackLayersIdle())
        Select(kStateStartOfPlay);
}

void cSetUpPlayState::Leave()
{
    mScene->mScriptManager->StartJumbotron();
}

// Waits for the pitcher to choose a pitch.
class cStartOfPlayState : public cSceneState {
public:
    cStartOfPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cStartOfPlayState::cStartOfPlayState(cTPScene* scene)
    : cSceneState(kStateStartOfPlay, scene)
{
}

void cStartOfPlayState::Enter()
{
    mScene->mUnk700->StartPlay();
}

// An event, such as a pickoff throw, starts the play without a pitch.
void cStartOfPlayState::Update()
{
    bool pitchStarted = false;
    cPitcherAI* pitcher = mScene->mUnk700->mPitcherAI;
    cPitcherAI::DeliveryInput* delivery = pitcher->GetDelivery();
    if (pitcher->GetPhase() == 2 || (delivery->mUnk0 && delivery->mPitch) || delivery->mThrowAtBatter)
        pitchStarted = true;
    int event = mScene->mUnk700->GetEventCode();
    if (pitchStarted || event)
        Select(kStatePitch);
}

void cStartOfPlayState::Leave()
{
}

// The pitch is on its way: waits for something to come of it.
class cPitchState : public cSceneState {
public:
    cPitchState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPitchState::cPitchState(cTPScene* scene)
    : cSceneState(kStatePitch, scene)
{
}

void cPitchState::Enter()
{
}

void cPitchState::Update()
{
    if (mScene->mUnk700->GetEventCode())
        Select(kStateLivePlay);
}

void cPitchState::Leave()
{
}

// The play goes on until the umpire has had time to make the call.
class cLivePlayState : public cSceneState {
public:
    cLivePlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cLivePlayState::cLivePlayState(cTPScene* scene)
    : cSceneState(kStateLivePlay, scene)
{
}

void cLivePlayState::Enter()
{
}

void cLivePlayState::Update()
{
    if (mScene->mUnk700->mUmpireAI->IsBallCallTimerExpired()) {
        mScene->mUnk700->mRunnerAI->EndPlay();
        Select(kStateEndOfPlay);
    }
}

void cLivePlayState::Leave()
{
}

// Records the play and runs the scripts that follow it.
class cEndOfPlayState : public cSceneState {
public:
    cEndOfPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cEndOfPlayState::cEndOfPlayState(cTPScene* scene)
    : cSceneState(kStateEndOfPlay, scene)
{
}

void cEndOfPlayState::Enter()
{
    cSafeBaseDeterminedEvent event(mScene->mPlayers[9]);
    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    mScene->mUnk700->FinishPlay();
    if (!gFastForward)
        mScene->mScriptManager->StartPostPlayScripts();
    if (!mScene->GetLayerCamera(cSceneBase::kMainLayer)->IsBattingView() &&
        !mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
        gFirstGameLoop->mBlankFrames = 4;
}

void cEndOfPlayState::Update()
{
    if (mScene->mScriptManager->AreScenePlaybackLayersIdleForCue8())
        Select(kStateCleanUpPlay);
}

void cEndOfPlayState::Leave()
{
}

// Clears the play away and chooses what comes next.
class cCleanUpPlayState : public cSceneState {
public:
    cCleanUpPlayState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cCleanUpPlayState::cCleanUpPlayState(cTPScene* scene)
    : cSceneState(kStateCleanUpPlay, scene)
{
}

void cCleanUpPlayState::Enter()
{
    mScene->mUnk700->CleanUpPlay();
}

// The end of the game also ends its half-inning, so that step is passed through first.
void cCleanUpPlayState::Update()
{
    if (mScene->mBackend->IsGameOver() == 1) {
        Select(kStateEndOfHalfInning);
        Select(kStateEndOfGame);
    } else if (mScene->mBackend->IsHalfInningOver() == 1) {
        Select(kStateEndOfHalfInning);
    } else {
        Select(kStateSetUpPlay);
    }
}

void cCleanUpPlayState::Leave()
{
}

// Runs the scripts that close a half-inning, then has the teams change sides.
class cEndOfHalfInningState : public cSceneState {
public:
    cEndOfHalfInningState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cEndOfHalfInningState::cEndOfHalfInningState(cTPScene* scene)
    : cSceneState(kStateEndOfHalfInning, scene)
{
}

void cEndOfHalfInningState::Enter()
{
    if (!mScene->mBackend->IsGameOver())
        mScene->mScriptManager->StartHalfInningEnding();
}

void cEndOfHalfInningState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
        Select(kStateStartOfHalfInning);
}

void cEndOfHalfInningState::Leave()
{
    if (mScene->mBackend->IsHalfInningOver() == 1) {
        mScene->mUnk700->EndHalfInning();
        if (!mScene->mBackend->IsGameOver())
            mScene->mUnk700->RefreshRosterAssignments();
    }
}

// The game is over: runs the closing scripts, then shows the result screens.
class cEndOfGameState : public cSceneState {
public:
    cEndOfGameState(cTPScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    cTPScene* mGame; // 0x1C the same scene as the base's
};

cEndOfGameState::cEndOfGameState(cTPScene* scene)
    : cSceneState(kStateEndOfGame, scene), mGame(scene)
{
}

// A game that ends while it is fast-forwarding first catches the clock up with the last frame.
void cEndOfGameState::Enter()
{
    if (gFastForward) {
        gFastForward = 0;
        mGame->SetTime(mGame->mFrameCount * (1.0f / 60.0f));
    }
    mGame->mUnk700->EndGame();
    mScene->mScriptManager->StopScenePlayback();
    RaiseEvent(&mGame->mSceneEventNode, BASEBALLEVENT_END_OF_GAME, 0, 0, 0);
    cOverlayManager::sManager->Finish(0);
    mGame->mScriptManager->StartGameEnding();
}

void cEndOfGameState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
        gFirstGameLoop->mExitCode != 2)
        cOverlayManager::sManager->Show(FEHANDLER_VIEW_GAME_OVER);
}

void cEndOfGameState::Leave()
{
}

void AddGameStates(cTPScene* scene)
{
    scene->Append(new ((cMemHeap*)0) cInitialState(scene));
    scene->Append(new ((cMemHeap*)0) cStartOfGameState(scene));
    scene->Append(new ((cMemHeap*)0) cStartOfHalfInningState(scene));
    scene->Append(new ((cMemHeap*)0) cHalfInningIntroState(scene));
    scene->Append(new ((cMemHeap*)0) cSetUpPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cStartOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cPitchState(scene));
    scene->Append(new ((cMemHeap*)0) cLivePlayState(scene));
    scene->Append(new ((cMemHeap*)0) cEndOfPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cCleanUpPlayState(scene));
    scene->Append(new ((cMemHeap*)0) cEndOfHalfInningState(scene));
    scene->Append(new ((cMemHeap*)0) cEndOfGameState(scene));
}

void ResetGameStates(cTPScene* scene)
{
    scene->Select(kStateStartOfGame);
}
