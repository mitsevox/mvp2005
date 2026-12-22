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
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"

extern "C" {
int fn_8011AA4C();
void fn_80158994(cScriptManager* scripts);
void fn_80158CB8(cScriptManager* scripts);
void fn_80158FCC(cScriptManager* scripts);
void fn_801593F8(cScriptManager* scripts);
void fn_8015A5A4(cScriptManager* scripts);
void fn_80166E40(cScriptManager* scripts);
void fn_8017AFA0(cAIManager* manager);
void fn_8017B0D8(cAIManager* manager);
void fn_8017B238(cAIManager* manager);
void fn_8017BB60(cAIManager* manager);
void fn_8017BBF4(cAIManager* manager);
void fn_8017BCB4(cAIManager* manager);
void fn_8017BE28(cAIManager* manager);
}

// The step the registry holds before the game starts.
class cInitialState : public cSceneState {
public:
    cInitialState(cScene* scene);
    virtual void Enter() {}
    virtual void Update();
    virtual void Leave() {}
};

cInitialState::cInitialState(cScene* scene)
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
    cStartOfGameState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    int mUpdates; // 0x1C updates since the step began
};

cStartOfGameState::cStartOfGameState(cScene* scene)
    : cSceneState(kStateStartOfGame, scene)
{
}

void cStartOfGameState::Enter()
{
    if (fn_8011AA4C() != 10) {
        mScene->mUnk700->Update();
        fn_8017AFA0(mScene->mUnk700);
        mUpdates = 0;
    }
}

// The scripts start on the third update. The first play is set up when they are done.
void cStartOfGameState::Update()
{
    if (mUpdates == 2)
        fn_80158994(mScene->mScriptManager);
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
    cStartOfHalfInningState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cStartOfHalfInningState::cStartOfHalfInningState(cScene* scene)
    : cSceneState(kStateStartOfHalfInning, scene)
{
}

void cStartOfHalfInningState::Enter()
{
    fn_8017AFA0(mScene->mUnk700);
    cStartOfHalfInningEvent event(&mScene->mSceneEventNode);
    fn_8037893C(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    fn_8037893C(&mScene->mSceneEventNode, BASEBALLEVENT_PRE_SETUP_INNING, 0, 0, 0);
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
    cHalfInningIntroState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cHalfInningIntroState::cHalfInningIntroState(cScene* scene)
    : cSceneState(kStateHalfInningIntro, scene)
{
}

void cHalfInningIntroState::Enter()
{
    fn_80158CB8(mScene->mScriptManager);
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
    cSetUpPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cSetUpPlayState::cSetUpPlayState(cScene* scene)
    : cSceneState(kStateSetUpPlay, scene)
{
}

void cSetUpPlayState::Enter()
{
    fn_8017B0D8(mScene->mUnk700);
    mScene->mScriptManager->StopScenePlayback();
    fn_801593F8(mScene->mScriptManager);
}

void cSetUpPlayState::Update()
{
    if (mScene->mScriptManager->AreScenePlaybackLayersIdle())
        Select(kStateStartOfPlay);
}

void cSetUpPlayState::Leave()
{
    mScene->mScriptManager->CollectCurrentSceneScripts();
}

// Waits for the pitcher to choose a pitch.
class cStartOfPlayState : public cSceneState {
public:
    cStartOfPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cStartOfPlayState::cStartOfPlayState(cScene* scene)
    : cSceneState(kStateStartOfPlay, scene)
{
}

void cStartOfPlayState::Enter()
{
    fn_8017B238(mScene->mUnk700);
}

// An event, such as a pickoff throw, starts the play without a pitch.
void cStartOfPlayState::Update()
{
    bool pitchStarted = false;
    cPitcherAI* pitcher = mScene->mUnk700->mPitcherAI;
    cPitcherAI::DeliveryInput* delivery = pitcher->GetDelivery();
    if (pitcher->GetUnk8() == 2 || (delivery->mUnk0 && delivery->mPitch) || delivery->mThrowAtBatter)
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
    cPitchState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cPitchState::cPitchState(cScene* scene)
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
    cLivePlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cLivePlayState::cLivePlayState(cScene* scene)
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
    cEndOfPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cEndOfPlayState::cEndOfPlayState(cScene* scene)
    : cSceneState(kStateEndOfPlay, scene)
{
}

void cEndOfPlayState::Enter()
{
    cSafeBaseDeterminedEvent event(mScene->mPlayers[9]);
    fn_8037893C(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    fn_8017BB60(mScene->mUnk700);
    if (!lbl_80620860)
        fn_8015A5A4(mScene->mScriptManager);
    if (!mScene->GetLayerCamera(cSceneBase::kMainLayer)->Slot9() &&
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
    cCleanUpPlayState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cCleanUpPlayState::cCleanUpPlayState(cScene* scene)
    : cSceneState(kStateCleanUpPlay, scene)
{
}

void cCleanUpPlayState::Enter()
{
    fn_8017BBF4(mScene->mUnk700);
}

// The end of the game also ends its half-inning, so that step is passed through first.
void cCleanUpPlayState::Update()
{
    if (mScene->GetBackend()->IsGameOver() == 1) {
        Select(kStateEndOfHalfInning);
        Select(kStateEndOfGame);
    } else if (mScene->GetBackend()->IsHalfInningOver() == 1) {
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
    cEndOfHalfInningState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();
};

cEndOfHalfInningState::cEndOfHalfInningState(cScene* scene)
    : cSceneState(kStateEndOfHalfInning, scene)
{
}

void cEndOfHalfInningState::Enter()
{
    if (!mScene->GetBackend()->IsGameOver())
        fn_80158FCC(mScene->mScriptManager);
}

void cEndOfHalfInningState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive())
        Select(kStateStartOfHalfInning);
}

void cEndOfHalfInningState::Leave()
{
    if (mScene->GetBackend()->IsHalfInningOver() == 1) {
        fn_8017BCB4(mScene->mUnk700);
        if (!mScene->GetBackend()->IsGameOver())
            mScene->mUnk700->RefreshRosterAssignments();
    }
}

// The game is over: runs the closing scripts, then shows the result screens.
class cEndOfGameState : public cSceneState {
public:
    cEndOfGameState(cScene* scene);
    virtual void Enter();
    virtual void Update();
    virtual void Leave();

private:
    cScene* mGame; // 0x1C the same scene as the base's
};

cEndOfGameState::cEndOfGameState(cScene* scene)
    : cSceneState(kStateEndOfGame, scene), mGame(scene)
{
}

// A game that stops during its recording first catches the clock up with the last frame.
void cEndOfGameState::Enter()
{
    if (lbl_80620860) {
        lbl_80620860 = 0;
        mGame->SetTime(mGame->mFrameCount * (1.0f / 60.0f));
    }
    fn_8017BE28(mGame->mUnk700);
    mScene->mScriptManager->StopScenePlayback();
    fn_8037893C(&mGame->mSceneEventNode, BASEBALLEVENT_END_OF_GAME, 0, 0, 0);
    lbl_80619D10->Finish(0);
    fn_80166E40(mGame->mScriptManager);
}

void cEndOfGameState::Update()
{
    if (!mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() &&
        gFirstGameLoop->mExitCode != 2)
        fn_800AB9A8(lbl_80619D10, 1);
}

void cEndOfGameState::Leave()
{
}

void AddGameStates(cScene* scene)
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

void ResetGameStates(cScene* scene)
{
    scene->Select(kStateStartOfGame);
}
