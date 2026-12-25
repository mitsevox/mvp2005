// The AI manager coordinates the role AIs and holds the shared state for play events.
// Retail calls to Random at 0x8017CDB4 and 0x8017D444 carry the aimanager.cpp path.
// The event helpers' placement in the original source is provisional.
#include "common/ai/scenes/scene.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/general/emotionmixer.h"
#include "common/ai/general/skilltunables.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/team/offsubstitutionmgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/animation/animationevent.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/frontend/fesettings.h"
#include "common/interface/animationpreview.h"
#include "common/interface/pitchmeter.h"
#include "common/main/processorclock.h"
#include "common/script/scriptcommandcontext.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"
#include "common/animation/animclientregistry.h"
#include "common/debug/debugpages.h"
#include "common/render/debugtext.h"
#include <stdlib.h>


extern const float lbl_805EBA04;          // the margin of a call that anyone could see, for a pitch
extern const float lbl_805EBA08;          // and for a play at a base
extern bool gReloadCurrentPlayOnRestart;  // debug menu: a restart goes back to the last play
extern bool gDifferentRandomWhenReloading; // debug menu: the play goes another way each time

// What became of the catches that the fielders have tried, and how hard those catches were.
extern int gBobbledCatches;
extern int gDroppedCatches;
extern int gIntentionalTips;
extern int gIntentionalMisses;
extern int gUnintentionalMisses;
extern int gRoutineCatches;
extern int gEasyCatches;
extern int gMediumCatches;
extern int gHardCatches;
extern int gExtremeCatches;

// Debug menu: the numbers of the catches are shown over the game.
bool gShowCatchStats = false;

// The situation at the start of the last play.
cLineupSnapshot gLastPlaySnapshot(0);

// While the game runs ahead of what is shown, writes on the screen where it has got to: the inning,
// the runs, hits and errors, and when it stops after every play, who is at bat and on the bases.
static void DrawGameStateText(cTPScene* scene)
{
    if (gFastForward) {
        float x = 0.1f;
        float y = 0.25f;
        const float step = 0.05f;

        int inning = scene->mBackend->mGame.GetState()->mState.mInning;
        char half[16];
        half[0] = '\0';
        if (scene->mBackend->mGame.GetState()->mState.mBattingSide)
            sprintf(half, "top");
        else
            sprintf(half, "bottom");
        DrawDebugText(x, y, "Inning=%d, %s", inning + 1, half);
        y += step;

        if (gFastForwardGranularity == kFastForwardToEndOfPlay) {
            cPlayer** players = scene->mPlayers;
            cPlayer* batter = players[kSlotBatter];
            cPlayer* first = players[kSlotRunnerFirst];
            cPlayer* second = players[kSlotRunnerSecond];
            cPlayer* third = players[kSlotRunnerThird];
            char batterName[64];
            char firstName[64];
            char secondName[64];
            char thirdName[64];
            batterName[0] = '\0';
            firstName[0] = '\0';
            secondName[0] = '\0';
            thirdName[0] = '\0';
            if (batter)
                sprintf(batterName, batter->mAppearance.mLastName);
            if (first)
                sprintf(firstName, first->mAppearance.mLastName);
            if (second)
                sprintf(secondName, second->mAppearance.mLastName);
            if (third)
                sprintf(thirdName, third->mAppearance.mLastName);

            DrawDebugText(x, y, "Batter=%s", batterName);
            y += step;
            DrawDebugText(x, y, "R. on 1st=%s", firstName);
            y += step;
            DrawDebugText(x, y, "R. on 2nd=%s", secondName);
            y += step;
            DrawDebugText(x, y, "R. on 3rd=%s", thirdName);
            y += step;
            cInGameState* state = scene->mBackend->mGame.GetState();
            DrawDebugText(x, y, "B=%d S=%d O=%d", state->mState.mBalls, state->mState.mStrikes,
                          state->mState.mOuts);
            y += step;
        }

        int homeRuns = scene->mBackend->mGame.GetState()->mTeams[TEAM_HOME].GetRuns();
        int homeHits = scene->mBackend->mGame.GetState()->mTeams[TEAM_HOME].GetHits();
        int homeErrors = scene->mBackend->mGame.GetState()->mTeams[TEAM_HOME].GetErrors();
        DrawDebugText(x, y, "Home R=%d H=%d E=%d", homeRuns, homeHits, homeErrors);
        y += step;
        int awayRuns = scene->mBackend->mGame.GetState()->mTeams[TEAM_AWAY].GetRuns();
        int awayHits = scene->mBackend->mGame.GetState()->mTeams[TEAM_AWAY].GetHits();
        int awayErrors = scene->mBackend->mGame.GetState()->mTeams[TEAM_AWAY].GetErrors();
        DrawDebugText(x, y, "Away R=%d H=%d E=%d", awayRuns, awayHits, awayErrors);
        y += step;
    }
}

// Writes the numbers of the catches on the screen, when the debug menu asks for them.
static void DrawCatchStatsText(cTPScene* scene)
{
    static bool isStarted = false;
    if (!isStarted)
        isStarted = true;

    if (gShowCatchStats == true) {
        float x = 0.75f;
        float y = 0.3f;
        const float step = 0.05f;
        DrawDebugText(x, y, "Bobbled = %d\n", gBobbledCatches);
        y += step;
        DrawDebugText(x, y, "Dropped = %d\n", gDroppedCatches);
        y += step;
        DrawDebugText(x, y, "Intent. Tip = %d\n", gIntentionalTips);
        y += step;
        DrawDebugText(x, y, "Intent. Miss = %d\n", gIntentionalMisses);
        y += step;
        DrawDebugText(x, y, "Unintent. M. = %d\n", gUnintentionalMisses);

        y = 0.3f;
        x = 0.58f;
        DrawDebugText(x, y, "Rout. = %d\n", gRoutineCatches);
        y += step;
        DrawDebugText(x, y, "Easy = %d\n", gEasyCatches);
        y += step;
        DrawDebugText(x, y, "Med. = %d\n", gMediumCatches);
        y += step;
        DrawDebugText(x, y, "Hard = %d\n", gHardCatches);
        y += step;
        DrawDebugText(x, y, "Extr. = %d\n", gExtremeCatches);
        y += step;
    }
}

// Builds every part of the AI for a scene.
cAIManager::cAIManager(cTPScene* scene)
    : mScene(scene), mUnk8(scene, this), mEmotions(scene)
{
    mUnk3A4 = 0;
    mBullpenAI = 0;
    mBenchAI = 0;
    mPitcherAI = 0;
    mRunnerAI = 0;
    mFielderAI = 0;
    mUmpireAI = 0;
    mOffStrategy = 0;
    Clear();
    mUnk3A4 = new ((cMemHeap*)0x400) cBatterAI(this, scene);
    mBullpenAI = new ((cMemHeap*)0x400) cBullpenAI(this, scene);
    mBenchAI = new ((cMemHeap*)0x400) cBenchAI(this, scene);
    mPitcherAI = new ((cMemHeap*)0x400) cPitcherAI(this, scene);
    mRunnerAI = new ((cMemHeap*)0x400) cRunnerAI(this, scene);
    mFielderAI = new ((cMemHeap*)0x400) cFielderAI(this, scene);
    mUmpireAI = new ((cMemHeap*)0x400) cUmpireAI(this, scene);
    mOffStrategy = new ((cMemHeap*)0x400) cOffStrategyMgr(this, scene);
    mDefStrategy = new ((cMemHeap*)0x400) cDefStrategyMgr(this, scene);
    mDefSubstitution = new ((cMemHeap*)0x400) cDefSubstitutionMgr(this, scene);
    mOffSubstitution = new ((cMemHeap*)0x400) cOffSubstitutionMgr(this, scene);
    mArgumentTunables = cManagerArgumentTunables::Get();
}

// Takes the parts down in the order they were built.
cAIManager::~cAIManager()
{
    Clear();
    mInjuryState.Shutdown(mScene);
    if (mUnk3A4) {
        delete mUnk3A4;
        mUnk3A4 = 0;
    }
    if (mBullpenAI) {
        delete mBullpenAI;
        mBullpenAI = 0;
    }
    if (mBenchAI) {
        delete mBenchAI;
        mBenchAI = 0;
    }
    if (mPitcherAI) {
        delete mPitcherAI;
        mPitcherAI = 0;
    }
    if (mRunnerAI) {
        delete mRunnerAI;
        mRunnerAI = 0;
    }
    if (mFielderAI) {
        delete mFielderAI;
        mFielderAI = 0;
    }
    if (mUmpireAI) {
        delete mUmpireAI;
        mUmpireAI = 0;
    }
    if (mOffStrategy) {
        delete mOffStrategy;
        mOffStrategy = 0;
    }
    if (mDefStrategy) {
        delete mDefStrategy;
        mDefStrategy = 0;
    }
    if (mDefSubstitution) {
        delete mDefSubstitution;
        mDefSubstitution = 0;
    }
    if (mOffSubstitution) {
        delete mOffSubstitution;
        mOffSubstitution = 0;
    }
}

// Puts the manager's own state back to its start.
void cAIManager::Clear()
{
    mVisitPitcher = 0;
    mVisitBatter = 0;
    mVisitInning = -1;
    mArgumentSide = 2;
    mArguingSide = 2;
    mArgumentHeat = 0.0f;
    mCPUArgumentHeat = 0.0f;
    mDisputedCall = lbl_805EBA10;
    mEnterGameTime = 0;
    mLineupRestored = 0;
    mUnk410 = 0;
    mBatterRunning = 0;
    mUnk418 = 1;
    mCatchCode = PITCH_CATCH_NONE;
    mControllers[0] = 4;
    mControllers[1] = 4;
    mUnk428 = 0;
}

// Runs each part of the AI for a frame. Once three are out the runners who are left leave the
// play. A side without a controller argues on until it has made its point.
void cAIManager::Update()
{
    if (gAnimationPreviewOn)
        return;
    if (gFastForward) {
        float time = mScene->mFrameCount / 60.0f;
        const float hold = 0.8f;
        if (time > gFastForwardTime + hold) {
            gFastForward = 0;
            gFastForwardTime = mScene->mFrameCount / 60.0f + 4500.0f;
            mScene->SetTime(gFastForwardTime);
            gFastForward = 1;
        }
    }

    cGameSettings* options = mScene->mBackend->mSettings;
    if (mControllers[0] != options->GetController(0) ||
        mControllers[1] != options->GetController(1)) {
        RefreshRunRates();
        mControllers[0] = options->GetController(0);
        mControllers[1] = options->GetController(1);
    }

    if (!mLineupRestored) {
        if (options->mGameMode == GAMEMODE_SCENARIOMODE) {
            SetUpScenario();
            SetUpScenarioStats(0);
        } else if (gReloadCurrentPlayOnRestart) {
            gLastPlaySnapshot.Restore();
        } else {
            gScenarioPage->ResetSituation();
        }
        mLineupRestored = 1;
    }

    if (mScene->mMode == 0)
        mBullpenAI->Update();
    if (!mScene->IsBetweenPlays()) {
        if (mScene->mMode == 0)
            mRunnerAI->RefreshLeadTuning();
        mUmpireAI->Update();
        mBenchAI->UpdateFrame();
        if (mScene->mMode == 0) {
            if (mScene->mBackend->mGame.mState->mState.GetOuts() <= 2) {
                mOffStrategy->UpdateStrategy();
                mDefStrategy->UpdateForPlay();
                mRunnerAI->UpdateRunners();
            } else {
                for (cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot(); runner;
                     runner = mRunnerAI->GetRunnerBehind(runner, 0)) {
                    bool remove = true;
                    if (runner->mSlot == 9 && mScene->mBat->mPlayer == runner)
                        remove = false;
                    if (remove)
                        mRunnerAI->RemoveRunnerFromPlay(runner, 0);
                }
            }
        }
        mFielderAI->UpdateFielders();
        mDefSubstitution->UpdateForPlay();
        mOffSubstitution->UpdateForPlay();
    }

    int side = mArguingSide;
    if (side != 2) {
        CoolArgument();
        if (mScene->mBackend->mSettings->GetController(side) == -1 &&
            mArgumentHeat < mCPUArgumentHeat)
            RaiseCPUArgument();
    }
}

// Draws what each part of the AI has to say on the screen.
void cAIManager::DrawDebugText()
{
    mPitcherAI->UpdateSecondary();
    mUnk3A4->DrawSwingRecordText();
    if (mScene->mMode == 0)
        mBullpenAI->UpdateSecondary();
    mBenchAI->DrawDebugText();
    mRunnerAI->Unk802570E0();
    DrawGameStateText(mScene);
    DrawCatchStatsText(mScene);
}

// Starts every part of the AI again. The game's random draws get a seed from the clock.
void cAIManager::Restart()
{
    Clear();
    gLastPlaySnapshot.Init(mScene);
    cBackend* setup = mScene->mBackend;
    setup->SetRandomSeed(GetProcessorClock());
    mScene->mStadium->InitWind();
    RestoreLineup();
    mUnk8.Init();
    mEmotions.Restart();
    mInjuryState.Init();
    mOffStrategy->Init();
    mDefStrategy->Restart();
    mDefSubstitution->Restart();
    mOffSubstitution->Restart();
    mFielderAI->Restart();
    mRunnerAI->Restart();
    mPitcherAI->Restart();
    mUnk3A4->Reset();
    if (mScene->mMode == 0)
        mBullpenAI->SetUp();
    mBenchAI->Restart();
    mUmpireAI->ResetForGame();
    if (mScene->mBackend->mSettings->mGameMode == GAMEMODE_SCENARIOMODE)
        mLineupRestored = 0;
}

// Tells every part of the AI that the game has been entered.
void cAIManager::EnterGame()
{
    mUnk428 = 0;
    mScene->RefreshLineups();
    mOffStrategy->EnterGame();
    mDefStrategy->EnterGame();
    mDefSubstitution->EnterGame();
    mOffSubstitution->EnterGame();
    mUmpireAI->EnterGame();
    mFielderAI->EnterGame();
    mRunnerAI->EnterGame();
    mPitcherAI->EnterGame();
    mUnk3A4->EnterGame();
    if (mScene->mMode == 0)
        mBullpenAI->EnterGame();
    mBenchAI->EnterGame();
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_ENTER_GAME, 0, 0, 0);
    mEnterGameTime = GetProcessorClock();
}

// Resets the pending play state and clears the field's bullpen pair during regular play.
void cAIManager::ResetPlayEvents()
{
    RestoreLineup();
    mUnk8.Reset();
    if (mScene->mMode == 0)
        mBullpenAI->ClearFieldPairForPlay();
}

// Assign the live pitcher and catcher to the bullpen's field pair when eligible.
void cAIManager::SetUpBullpenFieldPair()
{
    mBullpenAI->SetUpFieldPair();
}

// Gets both teams ready for the side at bat.
void cAIManager::SetUpHalfInning()
{
    if (gFastForward && gFastForwardGranularity == kFastForwardToEndOfInning) {
        gFastForward = 0;
        gFastForwardTime = mScene->mFrameCount / 60.0f - 2.0f / 60.0f;
        mScene->SetTime(gFastForwardTime);
        gFastForward = 1;
    }
    mUnk8.OnPreparePitch();
    mDefStrategy->ResetForPlay();
    mDefSubstitution->PreparePitchSubstitutions();
    mFielderAI->Unk801DBB08();
    mPitcherAI->ResetPitchList();
    mUnk3A4->SetUpHalfInning();
    if (mScene->mMode == 0)
        mBullpenAI->SetUpHomeFieldPair();
    mBenchAI->RefreshBench();
    mVisitInning = -1;
    RefreshRunRates();
    RefreshAnimClients();
}

// Clears the pair on the field during a regular scene reset.
void cAIManager::ClearBullpenFieldPair()
{
    if (mScene->mMode == 0)
        mBullpenAI->ClearFieldPair();
}

// Puts the players in place for the next pitch.
void cAIManager::SetUpPlay()
{
    mScene->mScoreboard->RefreshInningDisplay();
    mScene->ReleaseAnimations();
    if (mScene->mMode != 9) {
        mUnk3A4->SetUpCurrentBatter();
        mPitcherAI->OnSetupPlay();
    }
    if (mScene->mMode == 0) {
        mDefSubstitution->ResetForPlay();
        mOffSubstitution->ResetForPlay();
        mDefStrategy->SetUpForPlay();
    }
    mFielderAI->ResetForPlay();
    mRunnerAI->ResetRunnersOnBase();
    mBullpenAI->ResetForPlay();
    mBenchAI->ResetForPlay();
    mUnk418 = 0;
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_SETUP_PLAY, 0, 0, 0);
    RefreshAnimClients();
}

// Another batter has come up.
void cAIManager::OnBatterChange()
{
    mUnk3A4->OnNewBatter();
    mPitcherAI->Unk8023533C();
    mDefStrategy->RefreshDefaultAlignments();
    if (mScene->mMode == 0) {
        mDefSubstitution->CheckPitcherSubstitutions();
        mOffSubstitution->CheckBattingOrderChange();
    }
    mUmpireAI->OnBatterChange();
    mFielderAI->ClearWindupState();
    mRunnerAI->ClearWindupAssignment();
    mBenchAI->OnBatterChange();
    mVisitBatter = 0;
    RefreshRunRates();
    RefreshAnimClients();
}

// The players are ready and the pitcher may throw. In a full game the situation is saved here.
void cAIManager::StartPlay()
{
    if (gFastForward && gFastForwardGranularity == kFastForwardToEndOfPlay) {
        gFastForward = 0;
        gFastForwardTime = mScene->mFrameCount / 60.0f - 2.0f / 60.0f;
        mScene->SetTime(gFastForwardTime);
        gFastForward = 1;
    }
    mScene->mPitchMeter->mPlayStarted = 1;
    if (gFastForward && gFastForwardInning > 0 &&
        gFastForwardInning <= mScene->mBackend->mGame.mState->mState.mInning) {
        gFastForward = 0;
        mScene->SetTime(mScene->mFrameCount / 60.0f);
    }
    mUnk8.SnapshotStrikeCount();
    mScene->ResetRosterPlayerScale();
    mScene->mSimulateToEndOfPlay = 0;
    mPitcherAI->StartPitchCountdown();
    mUnk3A4->OnPitchCountdownStarted();
    if (mScene->mMode == 0) {
        mOffStrategy->OnNextPitch();
        mDefSubstitution->ApplyPendingPitcherChanges();
        mOffSubstitution->PrepareForNextPitch();
    }
    mUmpireAI->StartPlay();
    mFielderAI->PreparePitch();
    mRunnerAI->StartOfPlay();
    mBenchAI->RefreshForPitch();
    mCatchCode = PITCH_CATCH_NONE;
    mBatterRunning = 0;
    mUnk418 = 0;
    mInjuryState.ResetForPitch();
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_START_OF_PLAY, 0, 0, 0);
    mScene->ReleaseAnimations();
    if (mScene->mMode == 0)
        SaveLineup(&gLastPlaySnapshot);
    RefreshAnimClients();
}

// Refreshes defensive positioning, starts fielding mode four, and clears the pitcher state.
void cAIManager::PrepareFieldingForPlay()
{
    mDefStrategy->CheckFielderSpots();
    mFielderAI->BeginMode4();
    mRunnerAI->Unk80258E64();
    mPitcherAI->ClearUnk8();
}

// Selects the fielding AI's mode seven.
void cAIManager::SetFieldingMode7(int)
{
    mFielderAI->EnterMode7();
}

// The pitcher has thrown to a base.
void cAIManager::OnPickoffThrow(const cPickoffThrowEvent* event)
{
    mUmpireAI->OnPickoffThrow();
    mRunnerAI->OnPickoffThrow(event);
    mPitcherAI->OnPickoffThrow(event);
    mUnk3A4->OnPickoffThrow(event);
}

// Clears coverage overrides before notifying each role that the pitcher has started the windup.
void cAIManager::StartWindup()
{
    mUnk8.mUnk10 = 1;
    mDefStrategy->ClearCoverageOverrideForPlay();
    mUmpireAI->StartWindup();
    mFielderAI->StartWindup();
    mRunnerAI->StartWindup();
    mUnk3A4->StartWindup();
    mScene->ReleaseAnimations();
}

// Starts the pitch-in-air phase using the same release point for each role.
void cAIManager::OnPitchReleased(const COORD3& position)
{
    mPitcherAI->OnReleasePitch(position);
    mRunnerAI->StartPitchInAir(position);
    mUnk3A4->OnPitchReleased(position);
}

// Sends the bounce of a pitch to the role AIs unless the catcher catches it all the same.
void cAIManager::OnPitchBounce()
{
    if (mFielderAI->GetPitchCatch() != PITCH_CATCH_HELD) {
        mUmpireAI->OnPitchBounce();
        mRunnerAI->OnPitchBounce();
        mUnk3A4->OnPitchBounce();
    }
}

// Tells every part of the AI of a moment the fielders report. In progress: which moment it is.
void cAIManager::OnEvent8017B5F4(int stealing)
{
    mUmpireAI->JudgePitch(stealing);
    mFielderAI->EnterMode7Unless8(stealing);
    mRunnerAI->OnEvent8017B5F4(stealing);
    mPitcherAI->OnEvent8017B5F4(stealing);
    mUnk3A4->OnEvent8017B5F4(stealing);
}

// Tells the role AIs why the play ended and latches the code-zero ending.
void cAIManager::EndPlay(int code)
{
    mUmpireAI->SetPlayEndCode(code);
    mFielderAI->EnterMode8UnlessRestricted(code);
    mRunnerAI->EndPlay(code);
    mUnk3A4->EndPlay(code);
    if (code == 0)
        mUnk410 = 1;
}

// Gives the batter first base without a play.
void cAIManager::WalkBatter(int hitByPitch, int intentional)
{
    if (intentional == 1)
        RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY, 0, 0, 0);
    mUmpireAI->WalkBatter(hitByPitch, intentional);
    mFielderAI->EnterMode8IfRequested(hitByPitch, intentional);
    mRunnerAI->OnBatterRunDecision(hitByPitch, intentional);
    mPitcherAI->OnEvent8017B6C0(hitByPitch, intentional);
    mUnk3A4->OnWalk(hitByPitch, intentional);
    if (intentional == 1)
        mUmpireAI->StopPlateUmpireTracking();

    cWalkEvent event;
    int pitcherWalks = mPitcherAI->mDelivery.mPitchout || intentional;
    cPlayer* batter = mScene->mPlayers[9];
    cPlayer* pitcher = mScene->mPlayers[0];
    COORD2 target = mPitcherAI->GetTarget();
    event.Set(batter->mInt704, pitcher->mInt704, pitcherWalks, hitByPitch, target, mUmpireAI->GetBlownCall());
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Puts the ball in play after a pitch. The code says how the catcher took it.
void cAIManager::StartBallInPlay(int code)
{
    mUnk8.OnBallInPlay();
    mCatchCode = code;
    mRunnerAI->StartBallInPlay();
    mFielderAI->StartBallInPlay(code);
    mUnk3A4->StartBallInPlay(code);
    switch (code) {
    case 12:
        mScene->mPlayers[1]->WatchRunners(3, 0);
        break;
    case 15:
    case 16:
        mScene->GetPlayer(kSlotPitcher)->WatchRunners(2, 0);
        break;
    }
    switch (code) {
    case 12:
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_PASSEDBALL, 0, 0, 0);
        break;
    case 15:
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_INDIRT_WILD, 0, 0, 0);
        break;
    case 16:
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_WILD, 0, 0, 0);
        break;
    case 14:
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_INDIRT, 0, 0, 0);
        break;
    case 17:
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_PITCH_PITCHOUT, 0, 0, 0);
        break;
    }
}

// Starts the batter down the line and signals the scene after the role AIs are notified.
void cAIManager::StartBatterRunning()
{
    mBatterRunning = 1;
    mUmpireAI->OnBatterStartsRunning();
    mFielderAI->Unk801DBC48();
    mRunnerAI->StartBatterRunning();
    RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE, 0, 0, 0);
}

// Changes the role AIs from handling a pitch to handling a ball in play.
void cAIManager::OnBallPutInPlay()
{
    mOffStrategy->OnBallPutInPlay();
    mUmpireAI->OnBallPutInPlay();
    mFielderAI->Unk801DBC6C();
    mRunnerAI->OnBallPutInPlay();
    mPitcherAI->Unk8023590C();
    mUnk3A4->OnBallPutInPlay();
}

// Tells the runners and the fielders that a runner has a new base to run to.
void cAIManager::OnRunnerBaseEvent(cPlayer* runner, int base, int event)
{
    mRunnerAI->OnRunnerAtBase(runner, base, event);
    mFielderAI->RefreshRunnerChecksForPlayerEvent(runner, base, event);
}

// Keeps the fielding, running, batting and offensive strategy in step when a runner is removed.
void cAIManager::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason)
{
    mFielderAI->OnRunnerRemoved(runner, fielder, reason);
    mRunnerAI->RemoveRunner(runner, fielder, reason);
    mUnk3A4->OnRunnerRemoved(runner, fielder, reason);
    mOffStrategy->OnRunnerRemoved(runner, fielder, reason);
}

// Gives the umpire the ball event and the player involved in it.
void cAIManager::OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail)
{
    mUmpireAI->OnBallPlayEvent(event, ball, player, detail);
}

// Tells the fielders that the ball was knocked off its path or dropped, and by which player if one
// did.
void cAIManager::OnBallDeflected(int event, cBallActor* ball, cPlayer* player)
{
    mFielderAI->OnBallDeflected(event, ball, player);
}

// The umpire has made the last call of the play.
void cAIManager::FinishPlay()
{
    mUnk8.ClearEventCode();
    mFielderAI->Unk801DBD14();
    mUnk3A4->OnEndOfPlay();
    mRunnerAI->ClearPlay();
    mPitcherAI->OnEndOfPlay();
    mUmpireAI->FinishPlay();
    mUnk410 = 0;
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_END_OF_PLAY, 0, 0, 0);
    mInjuryState.OnPlayCleared(mScene);
    mScene->ReleaseAnimations();
    RefreshAnimClients();
}

// Settles the runners and the batting order before the next play is set up.
void cAIManager::CleanUpPlay()
{
    mUmpireAI->ClearBlownCall();
    mFielderAI->RestoreRecentFielderFlag();
    mRunnerAI->FinishPlay();
    if (mScene->mMode != 9) {
        SettleRunners();
        if (gReloadCurrentPlayOnRestart)
            gFirstGameLoop->mExitCode = 2;
    }
    if (mScene->mMode == 0) {
        mDefSubstitution->FinishPlay();
        mOffSubstitution->FinishPlay();
    }
    RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_CLEANUP_PLAY, 0, 0, 0);
    mScene->ReleaseAnimations();
    RefreshAnimClients();
}

// The side is out. The bat and the ball are put away while the teams change places.
void cAIManager::EndHalfInning()
{
    mUmpireAI->EndHalfInning();
    mPitcherAI->ClearUnkCAndUnk18();
    mFielderAI->Unk801DBD5C();
    mRunnerAI->RemoveRunnersFromPlay();
    mDefStrategy->ResetForDefensivePlay();
    mOffSubstitution->ApplyBattingSideLineupChanges();
    if (mScene->GetRules()->mUnk1C) {
        mScene->mBat->AttachToPlayer(0);
        mScene->mBat->SetModelNoPose(1);
        mScene->mBall->AttachToPlayer(0);
        mScene->mBall->SetModelNoPose(1);
    }
    cEndOfHalfInningEvent event(&mScene->mSceneEventNode);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    RefreshAnimClients();
}

// Updates pitcher tracking and clears runner assignments when the roster is refreshed.
void cAIManager::RefreshRosterAssignments()
{
    if (mScene->mMode == 0)
        mDefSubstitution->NotifyRosterPitchers();
    mRunnerAI->ClearAssignments();
    mBullpenAI->AdvancePitcherCounters();
    RefreshAnimClients();
}

// The game is over: takes the ball away and the players off the field.
void cAIManager::EndGame()
{
    mScene->mBall->SetModelNoPose(1);
    if (mScene->mMode == 0)
        mOffStrategy->ResetForPlay();
    mBullpenAI->Reset();
    mUnk3A4->DisableBatterModelPoseInMode3();
    mPitcherAI->DisablePitcherModelPoseInMode2();
    mFielderAI->Unk801DBD80();
}

// Saves the situation, so that the scene can come back to it.
void cAIManager::SaveLineup(cLineupSnapshot* snapshot)
{
    snapshot->mOuts = mScene->mBackend->mGame.mState->mState.mOuts;
    snapshot->mInning = mScene->mBackend->mGame.mState->mState.mInning;
    for (int side = 0; side < 2; ++side) {
        for (int inning = 0; inning < 10; ++inning) {
            int slot = inning > 10 ? 10 : inning;
            snapshot->mRunsByInning[side][slot] =
                mScene->mBackend->mGame.mState->GetTeam(side)->GetInningRuns(side);
        }
    }
    snapshot->mStrikes = mScene->mBackend->mGame.mState->mState.mStrikes;
    snapshot->mBalls = mScene->mBackend->mGame.mState->mState.mBalls;
    snapshot->mHalfInning = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
    snapshot->mRunnerIDs[0] = GetLineupPlayerID(mScene->GetCurrentBatter());
    snapshot->mRunnerIDs[1] = GetLineupPlayerID(mScene->GetPlayer(10));
    snapshot->mRunnerIDs[2] = GetLineupPlayerID(mScene->GetPlayer(11));
    snapshot->mRunnerIDs[3] = GetLineupPlayerID(mScene->GetPlayer(12));

    cInGameTeam* home = &mScene->mBackend->mGame.mState->mTeams[0];
    cInGameTeam* away = &mScene->mBackend->mGame.mState->mTeams[1];
    snapshot->mPitchers[0].mRosterID = home->GetPlayerAtPosition(POSITION_PITCHER);
    snapshot->mPitchers[0].mStaminaPercent = int(home->GetPitcherEnergy() * 100.0f);
    snapshot->mPitchers[1].mRosterID = away->GetPlayerAtPosition(POSITION_PITCHER);
    snapshot->mPitchers[1].mStaminaPercent = int(away->GetPitcherEnergy() * 100.0f);
}

// Puts the scenario's situation in place. Each side's score is dealt out over the innings played.
void cAIManager::SetUpScenario()
{
    cBackend* setup = mScene->mBackend;
    cGameSettings* options = setup->mSettings;
    cLineupSnapshot snapshot(mScene);
    snapshot.mBalls = options->GetScenarioBalls();
    snapshot.mStrikes = options->GetScenarioStrikes();
    snapshot.mOuts = options->GetScenarioOuts();
    snapshot.mInning = options->GetScenarioInning() - 1;
    snapshot.mHalfInning = options->mScenarioBottom ? 1 : 0;

    int sides[2] = { 0, 1 };
    for (int which = 0; which < 2; ++which) {
        int side = sides[which];
        int i;
        for (i = 0; i < 10; ++i)
            snapshot.mRunsByInning[side][i] = 0;
        int runs = options->GetScenarioRuns(side);
        int innings;
        if (!snapshot.mHalfInning && side == 0)
            innings = snapshot.mInning;
        else
            innings = snapshot.mInning + 1;
        for (i = 0; i < runs; ++i) {
            int inning = innings > 0 ? rand() % innings : 0;
            if (inning > 9)
                inning = 9;
            ++snapshot.mRunsByInning[side][inning];
        }
    }

    snapshot.mRunnerIDs[0] = options->GetScenarioPlayer(kScenarioBatter);
    snapshot.mRunnerIDs[1] = options->GetScenarioPlayer(kScenarioRunnerFirst);
    snapshot.mRunnerIDs[2] = options->GetScenarioPlayer(kScenarioRunnerSecond);
    snapshot.mRunnerIDs[3] = options->GetScenarioPlayer(kScenarioRunnerThird);
    snapshot.mNextBatterID = options->GetScenarioPlayer(kScenarioNextBatter);
    snapshot.mPitchers[0].mRosterID = options->GetScenarioPlayer(kScenarioFirstPitcher);
    int side = TEAM_HOME;
    snapshot.mPitchers[0].mStaminaPercent = options->GetScenarioPitcherStamina(side);
    ++side;
    snapshot.mPitchers[1].mRosterID = options->GetScenarioPlayer(kScenarioSecondPitcher);
    snapshot.mPitchers[1].mStaminaPercent = options->GetScenarioPitcherStamina(side);
    setup->mConditions->mShortGame = 1;
    snapshot.Restore();
}

// Gives a pitcher who starts partway through a game the statistics that the score so far implies.
void cAIManager::SetUpPitcherStats(int side, unsigned int runsAllowed, unsigned int runs)
{
    cPlayer* pitcher = mScene->GetLineupPlayer(side, 0);
    cBackend* setup = mScene->mBackend;
    cInGameTeam* team = &setup->mGame.mState->mTeams[side];
    int other = side == 0;
    cInGameTeam* opponent = &setup->mGame.mState->mTeams[other];
    unsigned int i;
    if (runsAllowed > opponent->GetRuns()) {
        for (i = opponent->GetRuns(); i < runsAllowed; ++i)
            opponent->AddRun(0);
    }

    unsigned int counted = pitcher->Unk80253DF4(5, 0);
    if (counted < runsAllowed) {
        for (i = counted; i < runsAllowed; ++i) {
            team->AddPitchingSplitStat(7, pitcher->mByte70C, 1, 1, STATS_THIS_GAME);
            team->AddPitchingStat(PITCHING_EARNED_RUNS, pitcher->mByte70C, 1, STATS_THIS_GAME);
            team->AddPitchingStat(5, pitcher->mByte70C, 1, STATS_THIS_GAME);
        }
    }
    unsigned int innings = pitcher->Unk80253DF4(1, 0);
    if (innings < setup->mGame.mState->mState.mInning) {
        for (i = innings; i < setup->mGame.mState->mState.mInning; ++i)
            team->AddPitchingStat(PITCHING_INNINGS, pitcher->mByte70C, 1, STATS_THIS_GAME);
    }

    unsigned int outs = 0;
    unsigned int out = pitcher->Unk80253DF4(2, 0);
    if (side == 1 && setup->mGame.mState->mState.mBattingSide == 1) {
    } else if (side == 0 && setup->mGame.mState->mState.mBattingSide == 0) {
        team->AddPitchingStat(PITCHING_INNINGS, pitcher->mByte70C, 1, STATS_THIS_GAME);
    } else {
        outs = setup->mGame.mState->mState.mOuts;
    }
    for (i = out; i < outs; ++i)
        team->AddPitchingStat(PITCHING_OUTS, pitcher->mByte70C, 1, STATS_THIS_GAME);

    unsigned int hits = 0;
    for (unsigned char player = 0; player < opponent->mRosterCount; ++player)
        hits += int(opponent->GetBattingSplitAverage(BATTING_HITS, player, ALL_STAT_SPLITS, STATS_THIS_GAME));
    if (hits < runsAllowed) {
        for (i = hits; i < runsAllowed; ++i)
            team->AddPitchingSplitStat(4, pitcher->mByte70C, 1, 1, STATS_THIS_GAME);
    }

    if (pitcher) {
        if (runs > runsAllowed)
            setup->mGame.mWinningPitcherID = pitcher->mInt704;
        else
            setup->mGame.mLosingPitcherID = pitcher->mInt704;
    }
}

// Gives both pitchers their statistics, from the score or from nothing.
void cAIManager::SetUpScenarioStats(int fromStart)
{
    cBackend* setup = mScene->mBackend;
    unsigned int firstRuns;
    unsigned int secondRuns;
    if (fromStart) {
        firstRuns = 0;
        secondRuns = 0;
    } else {
        firstRuns = setup->mGame.mState->mTeams[0].GetRuns();
        secondRuns = setup->mGame.mState->mTeams[1].GetRuns();
    }
    SetUpPitcherStats(1, firstRuns, secondRuns);
    SetUpPitcherStats(0, secondRuns, firstRuns);
}

// Brings back the saved situation when the scene is played from one. Returns whether it did.
int cAIManager::RestoreLineup()
{
    int restored;
    if (gReloadCurrentPlayOnRestart) {
        restored = gLastPlaySnapshot.Restore();
    } else if (mScene->UsesDebugScenario()) {
        SetUpScenarioStats(1);
        restored = 1;
    } else {
        restored = 0;
    }
    return restored;
}

// Records that the manager has called for the pitcher's flag to be cleared.
void cAIManager::ClearPitcherFlag()
{
    mUnk418 = 1;
    mPitcherAI->ClearUnk18();
}

// A player who has moved to another slot takes up the job that goes with it.
void cAIManager::RefreshPlayer(cPlayer* player)
{
    if (!player)
        return;
    switch (player->mSlot) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        mFielderAI->RefreshFielder(player);
        break;
    case 9:
        mUnk3A4->SetUpBatter(player);
        break;
    case 10:
    case 11:
    case 12:
        mRunnerAI->ResetRunnerOnBase(player);
        break;
    case 13:
    case 17:
        mBenchAI->PlacePlayer(player);
        break;
    case 15:
    case 16:
        mBullpenAI->RefreshPitchers();
        break;
    }
}

// Lets the bullpen react when a ball it tracks changes state.
void cAIManager::NotifyBullpenBallEvent(cBallActor* ball)
{
    mBullpenAI->OnBallEvent(ball);
}

// Clears assignments without a controller and rearms the pitch countdown.
void cAIManager::ResetFieldingAndPitchCountdown()
{
    mFielderAI->ClearAssignmentsWithoutController();
    mPitcherAI->RearmPitchCountdown();
}

// The batter goes for the pitcher: both may be hurt, and the umpire breaks it up.
void cAIManager::OnBatterChargesMound()
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter)
        batter->RollBrawlInjury();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (pitcher)
        pitcher->RollBrawlInjury();
    mUmpireAI->OnBatterChargesMound();
}

// The event value read by the scene and stadium before proceeding with updates.
int cAIManager::GetEventCode()
{
    return mUnk8.mUnkC;
}

// The separate event word set as the windup starts.
int cAIManager::GetWindupEvent()
{
    return mUnk8.mUnk10;
}

// Time can be called between plays, while nobody is replaying one and the game is still on.
int cAIManager::CanCallTime()
{
    int state = mScene->GetCurrentID();
    return IsBetweenPlays() == 1 && !mScene->GetLayerPlayback(1)->GetPlaybackActive()
        && state != 8 && state != 10 && state != 9;
}

// Whether the manager has sent the instruction to start the batter running.
int cAIManager::GetBatterRunning()
{
    return mBatterRunning;
}

// Converts the plate-appearance count to a pitch-selection table index.
int cAIManager::GetPitchCountIndex()
{
    const cInGameState& roster = *mScene->mBackend->mGame.mState;
    return roster.mState.mBalls + roster.mState.mStrikes * 4;
}

// A pitcher is visited once an inning and once a batter.
bool cAIManager::CanVisitMound()
{
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    cPlayer* batter = mScene->GetCurrentBatter();
    int inning = mScene->mBackend->mGame.mState->mState.mInning;
    if (!GetLineupProblem(mScene->mBackend->mGame.mState->mState.GetFieldingSide(), 0)
        && (pitcher != mVisitPitcher || mVisitInning != inning) && mVisitBatter != batter)
        return true;
    return false;
}

// A manager can argue once a pitch, about a play that had a batter, while nobody else is.
bool cAIManager::CanArgue(int side)
{
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    if (!team->mManagerEjected && !team->mArguedPitch && mArgumentSide == 2) {
        if (!mScene->mSamples.GetCachedPlayer(kSlotBatter))
            return false;
        return true;
    }
    return false;
}

// The last call against a side: an out or a strike if it is at bat, a ball or a runner called safe
// if it is in the field.
TimelineEvent cAIManager::FindDisputedCall(int side)
{
    TimelineEvent call = lbl_805EBA10;
    const cTimelineSamples& samples = mScene->mSamples;
    if (samples.GetCachedPlayer(kSlotBatter)->mInt708 == side) {
        TimelineEvent out = samples.FindEarliestEndingEvent(UMPIREEVENT_RUNNEROUT, -1.0f, 1);
        if (out.IsSet()) {
            call = out;
        } else {
            TimelineEvent strike = samples.FindNextEvent(BALLEVENT_STRIKE, -1.0f, 1);
            if (!mUnk3A4->mOffer.CountsAsSwing() && strike.IsSet())
                call = strike;
        }
    } else {
        TimelineEvent safe = samples.FindEarliestEndingEvent(PLAYEREVENT_RUNNER_REACHED_BASE, -1.0f, 1);
        if (safe.IsSet()) {
            call = safe;
        } else {
            TimelineEvent ball = samples.FindNextEvent(BALLEVENT_BALL, -1.0f, 1);
            if (ball.IsSet())
                call = ball;
        }
    }
    if (call.mArgument2 == -1)
        call.mArgument2 = 3;
    return call;
}

// Half for a call that could have gone either way, less for one that was plain to see.
float cAIManager::GetCallCloseness(int side, TimelineEvent* call)
{
    float margin = call->mEnd;
    float widest = 0.0f;
    if (call->mKind == BALLEVENT_BALL || call->mKind == BALLEVENT_STRIKE)
        widest = lbl_805EBA04;
    else
        widest = lbl_805EBA08;
    float closeness = (widest - margin) / widest;
    closeness *= 0.5f;
    if (closeness > 1.0f)
        closeness = 1.0f;
    return closeness;
}

// The manager walks out. One without a controller decides on the way how far to take it.
void cAIManager::StartArgument(int side, int byPlayer)
{
    cTPScene* scene = mScene;
    mArgumentSide = side;
    mArgumentHeat = 0.0f;
    mDisputedCall = FindDisputedCall(side);
    if (scene->IsManagedByCPU(side))
#line 1948 "C:/mvp2004/source/common/ai/general/aimanager.cpp"
        mCPUArgumentHeat = scene->RandomFloat(1.0f, __FILE__, __LINE__);
    cManagerApproachesUmpEvent event;
    event.Set(side, mDisputedCall, byPlayer ^ 1);
    RaiseEvent(&scene->mSceneEventNode, event.mCode, &event, 0, 0);
    if (byPlayer)
        mScene->SetUpPlayAgain();
}

// The manager has reached the umpire.
void cAIManager::BeginArguing()
{
    mArguingSide = mArgumentSide;
    mArgumentSide = 2;
}

// Whether a manager without a controller argues. They stay in the dugout in the postseason and when
// well ahead, and never argue balls and strikes.
bool cAIManager::ShouldCPUArgue(int side)
{
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    cInGameTeam* other = mScene->mBackend->mGame.mState->GetTeam(side == 0);
    if (!CanArgue(side) || mArgumentSide != 2 || team->mGameStakes > 1
        || team->GetRuns() - other->GetRuns() > 3)
        return false;
    if (team->mArguedInning)
        return false;
    TimelineEvent call = FindDisputedCall(side);
    if (!call.IsSet() || call.mKind == BALLEVENT_BALL || call.mKind == BALLEVENT_STRIKE)
        return false;
    float chance = -1.0f;
    if (IsBlownCall(&call, 0))
        chance = mArgumentTunables->mProbabilityOnBlownCalls;
    else if (call.mEnd <= mArgumentTunables->mMinimumCloseCallTimeDelta)
        chance = mArgumentTunables->mProbabilityOnCloseCalls;
#line 2038
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) <= chance;
}

// The player pushes the argument along.
void cAIManager::RaiseArgument()
{
    const float amount = 0.01f;
    mArgumentHeat += amount;
    mArgumentHeat = ClampSceneValue(0.0f, mArgumentHeat, 1.0f);
    RaiseEvent(&mScene->mSceneEventNode, TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH, 0, 0, 0);
}

// A manager without a controller pushes harder.
void cAIManager::RaiseCPUArgument()
{
    const float amount = 0.07f;
    mArgumentHeat += amount;
    mArgumentHeat = ClampSceneValue(0.0f, mArgumentHeat, 1.0f);
    RaiseEvent(&mScene->mSceneEventNode, TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH, 0, 0, 0);
}

// The argument dies down when nobody pushes it.
void cAIManager::CoolArgument()
{
    const float amount = 0.006f;
    mArgumentHeat -= amount;
    mArgumentHeat = ClampSceneValue(0.0f, mArgumentHeat, 1.0f);
}

// The umpire decides whether to throw the manager out, and the team takes something from it.
void cAIManager::FinishArgument(float heat, int* umpireResult, int* playerResult)
{
    cTPScene* scene = mScene;
    cManagerArguesCallEvent event;
    event.Set(mArguingSide, heat);
    RaiseEvent(&scene->mSceneEventNode, event.mCode, &event, 0, 0);
    *umpireResult = mUmpireAI->EndArgument(mArguingSide, heat, &mDisputedCall);
    *playerResult = mBenchAI->ApplyArgumentRatingAdjustment(mArguingSide, heat, &mDisputedCall);
    mArguingSide = 2;
    mArgumentHeat = 0.0f;
}

// The coach's visit helps the pitcher, hurts them or does nothing. In the first three innings it
// is too soon and always hurts.
void cAIManager::VisitMound(int byPlayer)
{
    int inning = mScene->mBackend->mGame.mState->mState.mInning;
    int result = kMoundVisitNoChange;
    float chances[4][3] = {
        { 0.3f, 0.9f, 1.0f }, { 0.4f, 0.9f, 1.0f }, { 0.5f, 0.9f, 1.0f }, { 0.6f, 0.9f, 1.0f }
    };
    const float small = 0.05f;
    const float large = 0.1f;
    float boost = small;
    cTPScene* scene = mScene;
    if (inning <= 2) {
        boost = large;
        result = kMoundVisitHurt;
    } else {
#line 2123
        int row = scene->Random(4, __FILE__, __LINE__);
#line 2125
        float roll = scene->RandomFloat(1.0f, __FILE__, __LINE__);
        for (int i = 0; i < 3; ++i) {
            if (roll <= chances[row][i]) {
                result = i;
                break;
            }
        }
#line 2138
        unsigned int percent = scene->Random(100, __FILE__, __LINE__);
        if (percent < 25)
            boost = large;
    }
    switch (result) {
    case kMoundVisitHelped:
        break;
    case kMoundVisitHurt:
        boost = -boost;
        break;
    case kMoundVisitNoChange:
        boost = 0.0f;
        break;
    }
    scene->GetPlayer(kSlotPitcher)->SetMoundVisitBoost(boost);
    cMoundVisitEvent event;
    event.Set(result, byPlayer);
    RaiseEvent(&scene->mSceneEventNode, event.mCode, &event, 0, 0);
    scene->SetUpPlayAgain();
    mVisitPitcher = scene->GetPlayer(kSlotPitcher);
    mVisitBatter = scene->GetCurrentBatter();
    mVisitInning = inning;
    mPitcherAI->Unk80235F7C();
}

// The steps from the windup to the end of the play leave the managers no room.
bool cAIManager::IsBetweenPlays()
{
    switch (mScene->GetCurrentID()) {
    case 1:
    case 2:
    case 5:
    case 6:
    case 7:
    case 11:
        return false;
    }
    return true;
}

// One player comes in for another, whose fielding position they take. A change made with the game
// stopped also clears the pitcher's mark and puts a new pitcher's form in place.
int cAIManager::SubstitutePlayer(int side, cPlayer* incoming, cPlayer* outgoing, int eventDetail)
{
    ClearPitcherFlag();
    int changed = ReplacePlayer(side, incoming, outgoing, outgoing, eventDetail);
    if (changed == 1) {
        incoming->RefreshEntryLead();
        mScene->SetUpPlayAgain();
    }
    return changed;
}

// Two changes in one stop: each new player takes over the other's fielding position and place in
// the batting order. Returns 0, or 1 when the order could not be swapped and 2 when a change failed.
int cAIManager::MakeDoubleSwitch(int side, cPlayer* firstIn, cPlayer* firstOut, cPlayer* secondIn,
                                 cPlayer* secondOut)
{
    int status;
    int firstPlace = NO_ROSTER_INDEX;
    int secondPlace = NO_ROSTER_INDEX;
    int firstChanged = ReplacePlayer(side, firstIn, firstOut, secondOut, 0);
    int secondChanged = ReplacePlayer(side, secondIn, secondOut, firstOut, 0);
    if (firstChanged == 1 && secondChanged == 1) {
        firstIn->StartEntry();
        int changedSide = firstOut->mInt708;
        cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(changedSide);
        firstPlace = (unsigned char)team->FindLineupSpot(team->FindRosterIndex(firstIn->mInt704, 1));
        secondPlace = (unsigned char)team->FindLineupSpot(team->FindRosterIndex(secondIn->mInt704, 1));
        if (firstPlace < team->mLineup.mOrder.GetCount() && secondPlace < team->mLineup.mOrder.GetCount()) {
            status = 0;
            team->SwapLineupSpots(firstPlace, secondPlace);
            int place = firstPlace;
            firstPlace = secondPlace;
            secondPlace = place;
            if (firstIn && secondIn) {
                cPlayer* batter = mScene->GetCurrentBatter();
                if (firstIn == batter || secondIn == batter)
                    mScene->mBackend->mConditions->mPitchLog->OnNewBatter(batter->mInt704);
            }
        } else {
            status = 1;
        }
    } else {
        status = 2;
    }

    if (status == 0) {
        cDoubleSwitchEvent event(firstOut, firstIn, secondOut, secondIn, firstPlace, secondPlace);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mScene->SetUpPlayAgain();
    } else {
        if (firstChanged == 1) {
            firstIn->StartEntry();
            cPlayerSubstitutionEvent event(firstOut, firstIn, 0);
            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            mScene->SetUpPlayAgain();
        }
        if (secondChanged == 1) {
            cPlayerSubstitutionEvent event(secondOut, secondIn, 0);
            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            mScene->SetUpPlayAgain();
        }
    }
    return status;
}

// Two fielders trade positions. If their side is in the field, they trade places at once.
int cAIManager::SwitchFielders(int side, cPlayer* first, cPlayer* second)
{
    int firstPosition = first->mInt460;
    int secondPosition = second->mInt460;
    if (firstPosition >= 0 && firstPosition <= 8 && secondPosition >= 0 && secondPosition <= 8) {
        cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
        team->mLineup.mPositions[firstPosition] = second->mByte70C;
        team->mLineup.mPositions[secondPosition] = first->mByte70C;
        first->mInt460 = secondPosition;
        second->mInt460 = firstPosition;
        if (side == mScene->mBackend->mGame.mState->mState.GetFieldingSide()) {
            int firstSlot = first->mSlot;
            int secondSlot = second->mSlot;
            COORD3 firstPoint = first->GetPosition();
            COORD3 secondPoint = second->GetPosition();
            COORD3 firstVec320 = first->GetVec320();
            COORD3 secondVec320 = second->GetVec320();
            COORD3 firstVec32C = first->GetVec32C();
            COORD3 secondVec32C = second->GetVec32C();
            mScene->AssignPlayerSlot(first, 13);
            mScene->AssignPlayerSlot(second, 13);
            mScene->AssignPlayerSlot(first, secondSlot);
            first->SetPosition(secondPoint);
            first->SetVec320(secondVec320);
            first->SetVec32C(secondVec32C);
            first->SetModelNoPose(0);
            mScene->AssignPlayerSlot(second, firstSlot);
            second->SetPosition(firstPoint);
            second->SetVec320(firstVec320);
            second->SetVec32C(firstVec32C);
            second->SetModelNoPose(0);
        }
        cFielderSwitchEvent event(first, second, secondPosition, firstPosition);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mScene->SetUpPlayAgain();
        return 1;
    }
    return 0;
}

// Whether the pitcher is one of the two throwing in the bullpen.
bool cAIManager::IsWarmingUp(cPlayer* pitcher)
{
    bool warming = false;
    if (pitcher) {
        cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(pitcher->mInt708);
        int count = team->mBullpen.mPitchers.GetCount();
        if (count > 0 && pitcher->GetRosterID() == team->GetBullpenPlayer(0))
            warming = true;
        if (count > 1 && pitcher->GetRosterID() == team->GetBullpenPlayer(1))
            warming = true;
    }
    return warming;
}

// Returns how many pitchers are assigned to warm up for the selected side.
int cAIManager::GetBullpenPitcherCount(int side)
{
    const cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[side];
    return team.mBullpen.mPitchers.GetCount();
}

// Supplies the live actors for the first two assigned bullpen pitchers, when present.
void cAIManager::GetBullpenPitchers(int side, cPlayer** first, cPlayer** second)
{
    *first = 0;
    *second = 0;
    cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[side];
    int count = team.mBullpen.mPitchers.GetCount();
    if (count > 0) {
        int playerID = team.GetBullpenPlayer(0);
        *first = mScene->GetPlayerByID(side, playerID);
    }
    if (count > 1) {
        int playerID = team.GetBullpenPlayer(1);
        *second = mScene->GetPlayerByID(side, playerID);
    }
}

// Sends a pitcher to the bullpen mound if one of the two is free.
void cAIManager::StartWarmingUp(cPlayer* pitcher)
{
    if (pitcher) {
        mDefSubstitution->OnWarmUp(pitcher->mInt708);
        cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(pitcher->mInt708);
        int count = team->mBullpen.mPitchers.GetCount();
        if (!IsWarmingUp(pitcher) && count <= 1) {
            team->AddBullpenPlayer(pitcher->mInt704);
            pitcher->SetReferencePlayer(0);
            pitcher->StartEntry();
            cBullpenPlayerChangeEvent event(1, pitcher);
            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            mPitcherAI->RefreshBullpenPitchers(pitcher->mInt708);
        }
    }
    mScene->SetUpPlayAgain();
}

// Sits a bullpen pitcher down again.
void cAIManager::StopWarmingUp(cPlayer* pitcher)
{
    if (pitcher) {
        cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(pitcher->mInt708);
        int count = team->mBullpen.mPitchers.GetCount();
        if (count > 0) {
            if (pitcher->GetRosterID() == team->GetBullpenPlayer(0))
                team->mBullpen.mPitchers.RemoveAt(0);
            else if (count > 1 && pitcher->GetRosterID() == team->GetBullpenPlayer(1))
                team->mBullpen.mPitchers.RemoveAt(1);
        }
    }
    mScene->SetUpPlayAgain();
}

// What the club must fix in its lineup before play goes on, as a LineupProblem. The club at bat can
// wait with a hitter in the pitcher's place, and with a hurt pitcher until its half-inning ends.
int cAIManager::GetLineupProblem(int side, int* playerID)
{
    if (mScene->mBackend->IsGameOver() == 1)
        return LINEUP_OK;
    int designatedHitter = mScene->mBackend->mGame.mState->mTeams[TEAM_HOME].UsesDesignatedHitter();
    int problem = mScene->mBackend->mGame.mState->mTeams[side].GetLineupProblem(designatedHitter, playerID);
    if (mScene->mBackend->mGame.mState->GetBattingSide() == side && problem == LINEUP_HITTER_PITCHING)
        return LINEUP_OK;
    if (mScene->mBackend->mGame.mState->GetBattingSide() == side && problem == LINEUP_PITCHER_INJURED
        && mScene->mBackend->mGame.mState->mState.mOuts == 3)
        return LINEUP_OK;
    return problem;
}

// Whether the batter has let go of the bat and left the box but is still near the plate, so a
// throw or the ball can still hit them there.
bool cAIManager::IsBatterLeavingBox(cBallActor* ball, cPlayer* batter)
{
    bool leaving = false;
    if (batter->mSlot == kSlotBatter && batter->mTargetBase == -1) {
        COORD3 box;
        COORD3 position = batter->GetPosition();
        COORD3 other;
        mUnk3A4->GetBoxPlaceAndFacing(&box, &other);
        if ((position.x - box.x) * (position.x - box.x) + (position.z - box.z) * (position.z - box.z)
            >= 1296.0f)
            leaving = position.x * position.x + position.z * position.z < 9216.0f;
    }
    return leaving;
}

// Whether the batter is well clear of where they stood at the plate.
bool cAIManager::IsBatterAwayFromBox(cBallActor* ball, cPlayer* batter)
{
    COORD3 box;
    COORD3 position = batter->GetPosition();
    COORD3 other;
    mUnk3A4->GetBoxPlaceAndFacing(&box, &other);
    return (position.x - box.x) * (position.x - box.x) + (position.z - box.z) * (position.z - box.z)
        >= 1296.0f;
}

// Every player in place gets the results of their hot and cold streaks again.
void cAIManager::RefreshRunRates()
{
    for (ePlayerSlot slot = kSlotPitcher; slot <= kSlotRunnerThird; ++slot) {
        cPlayer* player = mScene->GetPlayer((int)slot);
        if (player)
            player->RefreshRunRates();
    }
}

// Passes the scene's events on to the parts of the AI that follow them.
void cAIManager::OnEvent(int event, cGameEvent* payload, int value)
{
    mPitcherAI->HandleEvent(event, payload, value);
    mFielderAI->OnGameEvent(event, payload, value);
    mEmotions.OnEvent(event, payload, value);
    switch (event) {
    case BASEBALLEVENT_START_OF_HALF_INNING:
    case BASEBALLEVENT_SETUP_PLAY:
    case FE_EVENT_RETURNING_TO_INGAME:
        mDefSubstitution->ReplaceNonPitcher();
        break;
    }
}

// Sends a player into the game: the statistics, the lineup, the field and every role of the AI
// follow. fielder is the player whose position is taken and batter the one whose turn at bat is,
// which differ in a double switch; whoever of the two is out there now leaves. Returns whether the
// change was allowed.
int cAIManager::ReplacePlayer(int side, cPlayer* incoming, cPlayer* fielder, cPlayer* batter,
                              int eventDetail)
{
    if (incoming)
        incoming->RefreshRunRates();
    if (fielder->mInt460 != -1 && incoming->mInt460 == -1
        && mScene->mBackend->mGame.mState->GetTeam(side)->GetPlayerStatus(incoming->mByte70C) == ROSTER_AVAILABLE
        && !mOffSubstitution->IsPending(incoming) && !mDefSubstitution->IsPending(incoming)) {
        int position = fielder->mInt460;
        cInGameState* roster = mScene->mBackend->mGame.mState;
        cInGameTeam* team = roster->GetTeam(side);
        cPlayer* leaving = side == roster->mState.GetFieldingSide() ? fielder : batter;
        if (position == POSITION_PITCHER) {
            int opponent = GetOpponent(side);
            int runs = mScene->mBackend->mGame.mState->GetTeam(side)->GetRuns();
            int opponentRuns = mScene->mBackend->mGame.mState->GetTeam(opponent)->GetRuns();
            int runners = mScene->mBackend->mGame.mState->CountBaseRunners();
            team->ChangePitcher(incoming->mInt704, runs, opponentRuns,
                                mScene->mBackend->mGame.mState->mState.mInning, runners);
        } else {
            team->Substitute(incoming->mByte70C, position);
        }

        int noPose = leaving->mModelNoPose;
        int slot = leaving->mSlot;
        COORD3 point = leaving->GetPosition();
        COORD3 heading = leaving->GetHeadingAngles();
        COORD3 vec320 = leaving->GetVec320();
        COORD3 vec32C = leaving->GetVec32C();
        mScene->GetLayerPlayback(1)->StopAll();
        if (mScene->GetLayer(cSceneBase::kJumboLayer))
            mScene->GetLayer(cSceneBase::kJumboLayer)->mPlayback->StopAll();
        mScene->mSamples.ActivateSecondaryBuffer();
        mScene->mSamples.ResetAfterBufferSwitch();
        mScene->SetTime(mScene->GetTime() + 3 * (1.0f / 60.0f));

        fielder->mInt460 = -1;
        mScene->AssignPlayerSlot(leaving, 13);
        leaving->SetPosition(mScene->mStadium->GetDugoutEntrance(side));
        leaving->SetModelNoPose(1);
        leaving->mNoPose = 1;
        incoming->mInt460 = position;
        mScene->AssignPlayerSlot(incoming, slot);
        incoming->SetPosition(point);
        incoming->SetHeadingAngles(heading);
        incoming->SetVec320(vec320);
        incoming->SetVec32C(vec32C);
        incoming->SetModelNoPose(noPose);

        cPlayerGamesEvent games;
        games.mPlayerID = incoming->mInt704;
        games.mPosition = position;
        games.mSide = side;
        RaiseEvent(&mScene->mSceneEventNode, games.mCode, &games, 0, 0);
        if (position == POSITION_PITCHER)
            mPitcherAI->RefreshPitcher(side);
        mDefSubstitution->RemoveBullpenReference(incoming, leaving);

        switch (incoming->mSlot) {
        case 9:
            OnBatterChange();
            break;
        case 10:
        case 11:
        case 12: {
            int base = RunnerSlotToBase(incoming->mSlot);
            bool running = leaving->mFlag04_0;
            cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
            bool earned = running == 1;
            int pitcherIndex = pitcher ? pitcher->mByte70C : 0;
            mRunnerAI->RestoreRunnerToBase(incoming);
            incoming->SetRunningFlag(running);
            roster->SetBaseRunner((FieldBase)base, incoming->mByte70C, pitcherIndex, earned);
            break;
        }
        case 0:
            mPitcherAI->OnRosterChange(side, incoming, fielder);
            mUnk3A4->OnPitcherChange();
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            mFielderAI->OnFielderRosterChange(incoming, leaving);
            break;
        }

        cPlayerSubstitutionEvent event;
        event.mOut = leaving;
        event.mIn = incoming;
        event.mPosition = position;
        event.mDetail = eventDetail;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        RefreshAnimClients();
        return 1;
    }
    RefreshAnimClients();
    return 0;
}

// Writes down which base a runner now holds.
void cAIManager::RecordRunnerBase(cPlayer* runner, FieldBase base)
{
    cInGameState* roster = mScene->mBackend->mGame.mState;
    if (!runner || !roster)
        return;
    if (runner->mSlot == kSlotBatter) {
        int earned = 1;
        if (!runner->mFlag04_0)
            earned = 0;
        roster->SetBaseRunner(base, runner->mByte70C, mScene->GetPlayer(kSlotPitcher)->mByte70C, earned);
    } else if (base <= BASE_THIRD) {
        roster->MoveBaseRunner((FieldBase)RunnerSlotToBase(runner->mSlot), base);
    }
}

// Once the play is over, every runner takes the slot of the base they reached or leaves the field,
// and the batting order moves on if the batter's turn is over.
void cAIManager::SettleRunners()
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && !batter->mFlag04_2 && mUmpireAI->GetPlayEndCode() == 5) {
        for (int slot = 12; slot > 9; --slot) {
            cPlayer* runner = mScene->GetPlayer(slot);
            if (runner) {
                cPlayerPart58C& movement = *runner;
                movement.SetTargetBase(movement.Unk8035E318(), 0);
                movement.mInt30 = movement.Unk8035E318();
                runner->SetModelNoPose(0);
                movement.mInt44 = 0;
            }
        }
        return;
    }

    cUmpireAI* umpire = mUmpireAI;
    if (batter) {
        cPlayerPart58C& movement = *batter;
        bool turnOver = false;
        int slot = movement.mTargetBase != -1 ? BaseToRunnerSlot(movement.mTargetBase) : 9;
        if (movement.mFlag04_2)
            turnOver = true;
        else if (umpire->GetPlayEndCode() == 5)
            turnOver = false;
        else if (movement.mInt44 == 2)
            turnOver = true;
        else if ((umpire->GetBallPutInPlay() == 1 || GetBatterRunning()) && umpire->GetPlayEndCode() != 5)
            turnOver = true;
        else if (umpire->GetBatterAwardedFirst() == 1 && umpire->GetPlayEndCode() != 5)
            turnOver = true;
        else if (slot != batter->mSlot)
            turnOver = true;
        if (turnOver && mScene->GetRules()->mEnableBatterProgression == 1) {
            mScene->AdvanceBattingOrder();
            if (mScene->mMode == 0) {
                gFirstGameLoop->mBlankFrames = 10;
                ClearPitcherFlag();
            }
            if (mScene->mMode == 3 || (mScene->mMode == 4 || mScene->mMode == 6)) {
                mScene->AssignPlayerSlot(mScene->mPlayers[9], 13);
                if (mScene->mMode == 4) {
                    cPlayer* next = mScene->GetCurrentBatter();
                    mScene->AssignPlayerSlot(next, 13);
                }
                return;
            }
        }
    }

    for (int slot = 12; slot > 8; --slot) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            int base = movement.mTargetBase;
            if (movement.mInt44 == 2 || movement.mFlag04_2
                || mScene->mBackend->mGame.mState->mState.mOuts == 3) {
                if (runner->mSlot != kSlotBatter)
                    mScene->mBackend->mGame.mState->ClearBaseRunner((FieldBase)RunnerSlotToBase(runner->mSlot));
                mScene->AssignPlayerSlot(runner, 13);
            } else {
                int newSlot = BaseToRunnerSlot(base);
                if (newSlot != runner->mSlot) {
                    RecordRunnerBase(runner, (FieldBase)base);
                    mScene->AssignPlayerSlot(runner, newSlot);
                }
            }
        }
    }
}

// Returns the player ID saved in the lineup, or zero for an empty slot.
int GetLineupPlayerID(cPlayer* player)
{
    if (player)
        return player->mInt704;
    return 0;
}

// Belongs to one scene and its manager.
cAIManagerUnk8::cAIManagerUnk8(cTPScene* scene, cAIManager* manager)
    : mScene(scene), mManager(manager)
{
    Reset();
}

// Holds nothing that needs freeing.
cAIManagerUnk8::~cAIManagerUnk8()
{
}

// Starts with neither event word set.
void cAIManagerUnk8::Reset()
{
    mUnkC = 0;
    mUnk10 = 0;
}

// An initialization entry point used when the manager resets the play.
void cAIManagerUnk8::Init()
{
    Reset();
}

// This event hook leaves the shared words intact as the next pitch is prepared.
void cAIManagerUnk8::OnPreparePitch()
{
}

// Keeps the strike count that was in effect before the next pitch.
void cAIManagerUnk8::SnapshotStrikeCount()
{
    mStrikesBeforePitch = mScene->mBackend->mGame.mState->mState.mStrikes;
}

// Acknowledges the event while keeping the separate windup word.
void cAIManagerUnk8::ClearEventCode()
{
    mUnkC = 0;
}

// Begin the game with empty injury records and counts.
cAIInjuryState::cAIInjuryState()
{
    Reset();
}

// Clearing the play leaves injury counts in place.
void cAIInjuryState::OnPlayCleared(cTPScene*)
{
}

// In this build player and event selection do not disable the injury check here.
int cAIInjuryState::IsEventEnabled(int, int)
{
    return 1;
}

// Count the event selected by the player injury handler.
void cAIInjuryState::RecordInjury(int event)
{
    ++mInjuryCounts[event];
}

// Clear the per-pitch entries before the next pitch begins.
void cAIInjuryState::ResetForPitch()
{
    for (int i = 0; i < 20; ++i) {
        mUnk0[i] = -1;
        mUnk50[i] = 0;
    }
    mUnkA0 = 0;
}

// Start a new game with no carried injury counts.
void cAIInjuryState::Reset()
{
    for (int i = 0; i < 20; ++i) {
        mUnk0[i] = -1;
        mUnk50[i] = 0;
    }
    mUnkA0 = 0;
    for (int i = 0; i < 27; ++i) {
        mUnkA4[i] = 0;
        mInjuryCounts[i] = 0;
    }
}

// The manager reinitializes injury records along with the other role state.
void cAIInjuryState::Init()
{
    Reset();
}

// All injury storage belongs to the enclosing manager.
void cAIInjuryState::Shutdown(cTPScene*)
{
}

// The game events that change the intensity.
cAIEmotionState::EventHandler cAIEmotionState::sEventHandlers[10] = {
    { BALLEVENT_BALL, &cAIEmotionState::OnCalledBall },
    { BALLEVENT_STRIKE, &cAIEmotionState::OnStrike },
    { BALLEVENT_FOUL, &cAIEmotionState::OnFoul },
    { UMPIREEVENT_WALK, &cAIEmotionState::OnWalk },
    { BALLEVENT_HIT, &cAIEmotionState::OnBallHit },
    { UMPIREEVENT_RUNNEROUT, &cAIEmotionState::OnRunnerOut },
    { PLAYEREVENT_RUNNER_SCORES, &cAIEmotionState::OnRunnerScores },
    { BASEBALLEVENT_END_OF_INNING, &cAIEmotionState::OnEndOfInning },
    { PLAYEREVENT_PITCH_INITIATED, &cAIEmotionState::OnPitcherWindup },
    { BASEBALLEVENT_END_OF_HALF_INNING, &cAIEmotionState::OnEndOfHalfInning }
};

// The mixer tag used to file its registered knobs.
static const char* gEmotionMixerTag = "emo";

// The name the mixer in use is filed under.
static unsigned int gEmotionMixerName = HashString("emotion", 0);

// Enrolls the record under the emotion mixer's tuning type.
cEmotionMixer::cEmotionMixer() : cTunables(0xEF8A9748)
{
}

// Intensity and momentum weights, grouped by the situations that use them.
void cEmotionMixer::Register()
{
    SetTag(gEmotionMixerTag);

    BeginGroup("BaseIntensity");
    AddFloat("PlayOffsBase", &BaseIntensity.PlayOffsBase, "-0.5, 0.9, 2", 0);
    AddFloat("WorldSeriesBase", &BaseIntensity.WorldSeriesBase, "-0.5, 0.9, 2", 0);
    AddFloat("AllStarGameBase", &BaseIntensity.AllStarGameBase, "-0.5, 0.9, 2", 0);
    AddFloat("RegularGameBase", &BaseIntensity.RegularGameBase, "-0.5, 0.9, 2", 0);
    AddFloat("StadiumIntensity", &BaseIntensity.StadiumIntensity, "-0.5, 0.9, 2", 0);
    AddFloat("TeamMatchup", &BaseIntensity.TeamMatchup, "-0.5, 0.9, 2", 0);
    EndGroup("BaseIntensity");

    BeginGroup("IntensityAdditives");
    AddFloat("StarBatter", &IntensityAdditives.StarBatter, "-0.5, 0.5, 2", 0);
    AddFloat("StarPitcher", &IntensityAdditives.StarPitcher, "-0.5, 0.5, 2", 0);
    AddFloat("OutsInInning", &IntensityAdditives.OutsInInning, "-0.5, 0.5, 2", 0);
    AddFloat("BallsInCount", &IntensityAdditives.BallsInCount, "-0.5, 0.5, 2", 0);
    AddFloat("StrikesInCount", &IntensityAdditives.StrikesInCount, "-0.5, 0.5, 2", 0);
    AddFloat("MenOnBase", &IntensityAdditives.MenOnBase, "-0.5, 0.5, 2", 0);
    AddFloat("TyingRunPresent", &IntensityAdditives.TyingRunPresent, "-0.5, 0.5, 2", 0);
    AddFloat("GoAheadRunPresent", &IntensityAdditives.GoAheadRunPresent, "-0.5, 0.5, 2", 0);
    AddFloat("HomeTeamMomentum", &IntensityAdditives.HomeTeamMomentum, "-0.5, 0.5, 2", 0);
    EndGroup("IntensityAdditives");

    BeginGroup("IntensityMultipliers");
    AddFloat("PlayOffs", &IntensityMultipliers.PlayOffs, "0.0, 5.0, 2", 0);
    AddFloat("WorldSeries", &IntensityMultipliers.WorldSeries, "0.0, 5.0, 2", 0);
    AddFloat("AllStarGame", &IntensityMultipliers.AllStarGame, "0.0, 5.0, 2", 0);
    AddFloat("RegularGame", &IntensityMultipliers.RegularGame, "0.0, 5.0, 2", 0);
    AddFloat("MaxInningInGame", &IntensityMultipliers.MaxInningInGame, "0.0, 5.0, 2", 0);
    AddFloat("CloseScore", &IntensityMultipliers.CloseScore, "0.0, 5.0, 2", 0);
    AddFloat("MediumScoreDiff", &IntensityMultipliers.MediumScoreDiff, "0.0, 5.0, 2", 0);
    AddFloat("LargeScoreDiff", &IntensityMultipliers.LargeScoreDiff, "0.0, 5.0, 2", 0);
    EndGroup("IntensityMultipliers");

    BeginGroup("Responsiveness");
    AddInt("#GameSamples", &GameSamples, 0, 0);
    AddInt("#TransientSamples", &TransientSamples, 0, 0);
    EndGroup("Responsiveness");

    BeginGroup("TeamMomentumFactors");
    AddFloat("Hits", &TeamMomentumFactors.Hits, "-1.0, 1.0, 2", 0);
    AddFloat("Scores", &TeamMomentumFactors.Scores, "-1.0, 1.0, 2", 0);
    EndGroup("TeamMomentumFactors");
}

// The base handles destruction through the tuning interface.
cEmotionMixer::~cEmotionMixer()
{
}

// Looks up the selected mixer by the hash of its tuning record name.
cEmotionMixer* cEmotionMixer::Find(unsigned int nameHash)
{
    return (cEmotionMixer*)cTunablesList::Get()->Find(0xEF8A9748, nameHash, 0);
}

// Supplies a mixer record to the tuning system from the main game heap.
cTunables* cEmotionMixer::Create()
{
    return new (gMainHeap) cEmotionMixer;
}

// This tuning record needs no work in the inherited callback.
void cEmotionMixer::Slot8()
{
}

// Works out what kind of game this is, and how much the park and the opponent mean to the home team.
cAIEmotionState::cAIEmotionState(cTPScene* scene)
    : mScene(scene), mManager(0), mBackend(0), mMixer(0), mSounds(scene), mBaseIntensity(0.0f),
      mGameIntensity(0.0f), mWindupIntensity(0.0f), mPeakTransientIntensity(0.0f),
      mTransientIntensity(0.0f), mUnk34(0.0f), mUnk38(0.0f), mUnk3C(0.0f), mUnk40(0.0f),
      mUnk44(0.0f), mUnk48(0), mLastSample(-1), mUnk1E0(0), mStadiumIntensity(0), mTeamMatchup(0),
      mAllStarGame(0), mRegularGame(0), mPlayOffs(0), mWorldSeries(0), mUnk1FC(0)
{
    mMixer = cEmotionMixer::Find(gEmotionMixerName);

    cBackend* setup = mScene->mBackend;
    cInGameTeam& home = setup->mGame.mState->mTeams[TEAM_HOME];
    cInGameTeam& away = setup->mGame.mState->mTeams[TEAM_AWAY];
    int matchup = away.mTeamInfo.ReadInt(2, 0) + 21;
    mStadiumIntensity = home.mTeamInfo.ReadInt(3, 0);
    mTeamMatchup = 0;
    if (matchup <= 53)
        mTeamMatchup = home.mTeamInfo.ReadInt(matchup, 0);

    if (cFESettings::Get()->IsFranchise() == 1 || cFESettings::Get()->IsTournament() == 1) {
        cFESeries series = cFESettings::Get()->mSeries;
        switch (series.mRound) {
        case -1:
            mAllStarGame = setup->IsSeasonAllStarGame();
            mRegularGame = mAllStarGame ^ 1;
            break;
        case 0:
            mPlayOffs = 1;
            break;
        case 1:
            mPlayOffs = 1;
            break;
        case 2:
            mWorldSeries = 1;
            break;
        }
    } else if (cFESettings::Get()->IsPlayNow()) {
        mRegularGame = 1;
    }
    if (cFESettings::Get()->IsHomeRunDerby())
        mUnk1FC = 1;
    mBaseIntensity = CalculateBaseIntensity();
}

// Ends the audio cue with it.
cAIEmotionState::~cAIEmotionState()
{
}

// Passes an event on to the audio cue, and takes a new sample if the event is one that matters.
void cAIEmotionState::OnEvent(int event, cGameEvent* payload, int value)
{
    mSounds.OnEvent(event, payload, value);
    for (int i = 0; i < 10; ++i) {
        if (sEventHandlers[i].mEvent == event) {
            (this->*sEventHandlers[i].mHandler)();
            break;
        }
    }
}

// Starts a new game at the base intensity.
void cAIEmotionState::Restart()
{
    mManager = mScene->mUnk700;
    mBackend = mScene->mBackend;
    mSounds.Start();
    mUnk48 = 0;
    mLastSample = -1;
    mGameIntensity = mBaseIntensity;
    mWindupIntensity = mBaseIntensity;
    mPeakTransientIntensity = mBaseIntensity;
    mTransientIntensity = mBaseIntensity;
    mUnk34 = 0.0f;
    mUnk38 = 0.0f;
    mUnk3C = 0.0f;
    mUnk40 = 0.0f;
    mUnk44 = 0.0f;
    for (int i = 0; i < 100; ++i)
        mSamples[i] = mBaseIntensity;
    mUnk1E0 = 1;
}

// The average of the latest count samples.
float cAIEmotionState::AverageSamples(unsigned int count)
{
    unsigned int samples = CLAMP(count, 1, 100);
    int sample = mLastSample;
    float sum = 0.0f;
    float average = 0.0f;
    for (; samples != 0; --samples) {
        sum += mSamples[sample];
        if (--sample < 0)
            sample = 99;
    }
    if (count)
        average = sum / count;
    return average;
}

// Preserve the highest short-window intensity reached since the windup.
void cAIEmotionState::UpdatePeakTransientIntensity()
{
    if (mTransientIntensity > mPeakTransientIntensity)
        mPeakTransientIntensity = mTransientIntensity;
}

// A pitch called a ball contributes a fresh intensity sample.
void cAIEmotionState::OnCalledBall()
{
    UpdateIntensity();
}

// A strike changes the count, and with it the intensity.
void cAIEmotionState::OnStrike()
{
    UpdateIntensity();
}

// So does a foul.
void cAIEmotionState::OnFoul()
{
    UpdateIntensity();
}

// Resample intensity after the umpire awards a walk.
void cAIEmotionState::OnWalk()
{
    UpdateIntensity();
}

// A runner out clears the latched event before the next intensity sample.
void cAIEmotionState::OnRunnerOut()
{
    mUnk48 = 0;
    UpdateIntensity();
}

// Putting the ball in play clears the same latch before sampling intensity.
void cAIEmotionState::OnBallHit()
{
    mUnk48 = 0;
    UpdateIntensity();
}

// A run scored changes the situation used for the next intensity sample.
void cAIEmotionState::OnRunnerScores()
{
    UpdateIntensity();
}

// Latch the end of the half-inning before sampling the new situation.
void cAIEmotionState::OnEndOfHalfInning()
{
    mUnk48 = 1;
    UpdateIntensity();
}

// Sample intensity as the inning ends and the sides change.
void cAIEmotionState::OnEndOfInning()
{
    UpdateIntensity();
}

// Start the windup with a fresh transient-intensity baseline.
void cAIEmotionState::OnPitcherWindup()
{
    mWindupIntensity = mTransientIntensity;
    mPeakTransientIntensity = mWindupIntensity;
}

// The intensity that the kind of game, the park and the opponent give before a pitch is thrown.
float cAIEmotionState::CalculateBaseIntensity()
{
    float intensity = 0.0f;
    if (mUnk1FC) {
        intensity = 0.25f;
    } else {
        if (mWorldSeries)
            intensity = mMixer->GetBase().WorldSeriesBase;
        else if (mPlayOffs)
            intensity = mMixer->GetBase().PlayOffsBase;
        else if (mAllStarGame)
            intensity = mMixer->GetBase().AllStarGameBase;
        else if (mRegularGame)
            intensity = mMixer->GetBase().RegularGameBase;
        intensity += mStadiumIntensity * mMixer->GetBase().StadiumIntensity;
        intensity += mTeamMatchup * mMixer->GetBase().TeamMatchup;
    }
    return intensity;
}

// How much the inning, the score and the kind of game magnify the situation.
float cAIEmotionState::CalculateMultiplier()
{
    float multiplier = 1.0f;
    if (!mUnk1FC) {
        int battingRuns = mBackend->mGame.mState->GetTeam(mBackend->mGame.mState->GetBattingSide())->GetRuns();
        int fieldingRuns = mBackend->mGame.mState->GetTeam(mBackend->mGame.mState->mState.GetFieldingSide())->GetRuns();
        int lead = battingRuns - fieldingRuns;
        unsigned int margin = lead < 0 ? -lead : lead;
        float progress = (mBackend->mGame.mState->mState.mInning + 1) / mBackend->mSettings->mInningLimit;
        if (progress > 1.0f)
            progress = 1.0f;
        multiplier = progress * mMixer->GetMultipliers().MaxInningInGame + 1.0f;
        if (margin <= 3)
            multiplier *= mMixer->GetMultipliers().CloseScore;
        else if (margin <= 5)
            multiplier *= mMixer->GetMultipliers().MediumScoreDiff;
        else
            multiplier *= mMixer->GetMultipliers().LargeScoreDiff;

        if (mWorldSeries)
            multiplier *= mMixer->GetMultipliers().WorldSeries;
        else if (mPlayOffs)
            multiplier *= mMixer->GetMultipliers().PlayOffs;
        else if (mAllStarGame)
            multiplier *= mMixer->GetMultipliers().AllStarGame;
        else if (mRegularGame)
            multiplier *= mMixer->GetMultipliers().RegularGame;
    }
    return multiplier;
}

// What the players at the plate and on the mound, the count, the outs and the runners add.
float cAIEmotionState::CalculateSituationIntensity()
{
    float intensity = 0.0f;
    if (!mUnk1FC) {
        cPlayerRatings& batter = *mScene->GetCurrentBatter();
        if (batter.Get(22) == 4)
            intensity += mMixer->GetAdditives().StarBatter;
        cPlayerRatings& pitcher =
            *mScene->GetLineupPlayer(mScene->mBackend->mGame.mState->mState.GetFieldingSide(), 0);
        if (pitcher.Get(22) == 4)
            intensity += mMixer->GetAdditives().StarPitcher;

        cInGameState* roster = mBackend->mGame.mState;
        intensity += roster->mState.mOuts * mMixer->GetAdditives().OutsInInning;
        intensity += roster->mState.mBalls * mMixer->GetAdditives().BallsInCount;
        intensity += roster->mState.mStrikes * mMixer->GetAdditives().StrikesInCount;

        int runners = 0;
        if (mScene->GetPlayer(10))
            ++runners;
        if (mScene->GetPlayer(11))
            ++runners;
        if (mScene->GetPlayer(12))
            ++runners;
        intensity += runners * mMixer->GetAdditives().MenOnBase;

        int battingRuns = roster->GetTeam(roster->GetBattingSide())->GetRuns();
        int fieldingRuns = mBackend->mGame.mState->GetTeam(mBackend->mGame.mState->mState.GetFieldingSide())->GetRuns();
        if (battingRuns < fieldingRuns) {
            int reachable = battingRuns + runners + 1;
            if (reachable == fieldingRuns)
                intensity += mMixer->GetAdditives().TyingRunPresent;
            else if (reachable > fieldingRuns)
                intensity += mMixer->GetAdditives().GoAheadRunPresent;
        }
    }
    return intensity;
}

// Takes a sample of the intensity and refreshes the averages over the last few and the last many.
void cAIEmotionState::UpdateIntensity()
{
    if (++mLastSample >= 100)
        mLastSample = 0;
    float& sample = mSamples[mLastSample];
    sample = mBaseIntensity + CalculateSituationIntensity() * CalculateMultiplier();
    mGameIntensity = AverageSamples(mMixer->GameSamples);
    mGameIntensity = CLAMP(mGameIntensity, 0.0f, 1.0f);
    mTransientIntensity = AverageSamples(mMixer->TransientSamples);
    mTransientIntensity = CLAMP(mTransientIntensity, 0.0f, 1.0f);
    UpdatePeakTransientIntensity();
    mSounds.SetIntensity(mTransientIntensity);
}

// Starts a saved lineup for the scene.
cLineupSnapshot::cLineupSnapshot(cTPScene* scene)
{
    Init(scene);
}

// Sets the scene for restoration and clears the saved inning scores and batter selection.
void cLineupSnapshot::Init(cTPScene* scene)
{
    mScene = scene;
    for (int side = 0; side < 2; ++side) {
        for (int inning = 0; inning < 10; ++inning)
            mRunsByInning[side][inning] = 0;
    }
    mNextBatterID = 0;
}

// Discards the inline snapshot without additional cleanup.
cLineupSnapshot::~cLineupSnapshot()
{
}

// Clears the saved players and count and resets the first inning's score.
void cLineupSnapshot::Clear()
{
    mRunnerIDs[0] = 0;
    mRunnerIDs[1] = 0;
    mRunnerIDs[2] = 0;
    mRunnerIDs[3] = 0;
    mPitchers[0].mRosterID = 0;
    mPitchers[0].mStaminaPercent = 0;
    mPitchers[1].mRosterID = 0;
    mPitchers[1].mStaminaPercent = 0;
    mRunsByInning[0][0] = 0;
    mRunsByInning[1][0] = 0;
    mInning = 0;
    mHalfInning = 0;
    mOuts = 0;
    mBalls = 0;
    mStrikes = 0;
}

// Totals the saved runs for one side.
int cLineupSnapshot::CountRuns(int side)
{
    int runs = 0;
    for (int inning = 0; inning < 10; ++inning)
        runs += mRunsByInning[side][inning];
    return runs;
}

// Puts the scene back to the saved situation: the count and the outs, both pitchers and how tired
// they are, the score, the runners and the batting order.
int cLineupSnapshot::Restore()
{
    cInGameState* roster = mScene->mBackend->mGame.mState;
    int battingSide = mHalfInning == 0;
    int fieldingSide = battingSide == 0;
    cInGameTeam* batting = roster->GetTeam(battingSide);
    cInGameTeam* fielding = roster->GetTeam(fieldingSide);
    roster->mState.mOuts = mOuts;
    roster->mState.mBalls = mBalls;
    roster->mState.mStrikes = mStrikes;
    if (mHalfInning)
        roster->mState.mBattingSide = TEAM_HOME;
    else
        roster->mState.mBattingSide = TEAM_AWAY;

    int playerID = fieldingSide == TEAM_HOME ? mPitchers[0].mRosterID : mPitchers[1].mRosterID;
    if (playerID) {
        int stamina = fieldingSide == TEAM_HOME ? mPitchers[0].mStaminaPercent : mPitchers[1].mStaminaPercent;
        if (fielding->GetPlayerAtPosition(POSITION_PITCHER) != playerID)
            fielding->ChangePitcher(playerID, 0, 0, mInning, 0);
        cPlayer* pitcher = mScene->GetPlayerByID(fieldingSide, playerID);
        if (pitcher) {
            pitcher->SetFieldSlot(13);
            pitcher->mInt460 = 0;
            mScene->AssignPlayerSlot(pitcher, 0);
            pitcher->SetStaminaFraction(stamina * 0.01f);
        }
    }

    playerID = battingSide == TEAM_AWAY ? mPitchers[1].mRosterID : mPitchers[0].mRosterID;
    if (playerID) {
        int stamina = battingSide == TEAM_AWAY ? mPitchers[1].mStaminaPercent : mPitchers[0].mStaminaPercent;
        if (batting->GetPlayerAtPosition(POSITION_PITCHER) != playerID)
            batting->ChangePitcher(playerID, 0, 0, mInning, 0);
        cPlayer* pitcher = mScene->GetPlayerByID(battingSide, playerID);
        if (pitcher) {
            pitcher->SetStaminaFraction(stamina * 0.01f);
            pitcher->mInt460 = 0;
        }
    }

    int i;
    for (i = 0; i < 10; ++i) {
        int run;
        for (run = 0; run < mRunsByInning[battingSide][i]; ++run)
            batting->AddRun(i);
        for (run = 0; run < mRunsByInning[fieldingSide][i]; ++run)
            fielding->AddRun(i);
    }

    for (i = 9; i <= 12; ++i) {
        if (mRunnerIDs[i - 9])
            RestoreLineupPlayer(mScene, i - 10, i, mRunnerIDs[i - 9]);
        else if (i > 9)
            roster->ClearBaseRunner((FieldBase)(i - 10));
    }

    if (mNextBatterID) {
        while (fielding->mPlayers.mEntries[fielding->mLineup.mOrder.Get()].mPlayerID != mNextBatterID)
            fielding->mLineup.mOrder.Step();
    }

    RestoreSituation(mScene, this);
    if (!gDebugHitVariance && !gDifferentRandomWhenReloading)
        mScene->mRandom->SetSeedWords(mRandomState);
    return 1;
}

// Searches backward in the batting order for a player without an active slot.
cPlayer* FindUnassignedLineupPlayer(cTPScene* scene)
{
    cInGameState* roster = scene->mBackend->mGame.mState;
    int side = 0;
    if (roster->mState.mBattingSide != 0)
        side = 1;
    cInGameTeam* team = &roster->mTeams[side];
    int count = team->mLineup.mOrder.GetCount();
    cPlayer* player = 0;
    for (int offset = 1; offset < count - 3; ++offset) {
        int playerID = team->GetBatter(team->GetUpcomingBatter(-offset));
        player = scene->GetPlayerByID(side, playerID);
        if (player && player->mSlot == 13)
            break;
        player = 0;
    }
    return player;
}

// Restores the batter or the runner assigned to the supplied slot.
cPlayer* RestoreLineupPlayer(cTPScene* scene, int base, int slot, int playerID)
{
    if (slot != 9)
        return RestoreBaseRunner(scene, base, slot, playerID);
    return RestoreBatter(scene, playerID);
}

// Frees the runner's previous base, suppresses the model pose, and clears their actions.
bool ReleaseRestoredRunner(cPlayer* runner)
{
    if (!runner)
        return false;
    cPlayerPart58C& movement = *runner;
    int base = movement.Unk8035E318();
    if (unsigned(base) <= 2)
        runner->mScene->mBackend->mGame.mState->ClearBaseRunner((FieldBase)base);
    runner->mScene->AssignPlayerSlot(runner, 13);
    movement.SaveCurrentBase(true);
    runner->SetModelNoPose(1);
    runner->SetActions(0, 0);
    return true;
}

// Puts a saved runner on a base, in place of whoever is there. Without a saved player the base goes
// to a player of the club who is not in play. Returns the runner if one was moved.
cPlayer* RestoreBaseRunner(cTPScene* scene, int base, int slot, int playerID)
{
    if (!scene || scene->mMode != 0)
        return 0;
    cInGameState* roster = scene->mBackend->mGame.mState;
    int side = roster->GetBattingSide();
    cPlayer* runner = 0;
    if (playerID)
        runner = scene->GetPlayerByID(side, playerID);
    if (!runner)
        runner = FindUnassignedLineupPlayer(scene);
    cPlayer* current = scene->GetPlayer(slot);
    cPlayer* pitcher = scene->GetPlayer(0);
    cPlayerPart58C& movement = *runner;
    int earned = 0;
    if (movement.mFlag04_0)
        earned = 1;
    if (current == runner) {
        roster->SetBaseRunner((FieldBase)base, runner->mByte70C, pitcher->mByte70C, earned);
        return 0;
    }
    if (!runner) {
        ReleaseRestoredRunner(current);
        return 0;
    }
    if (current || runner->mSlot != 13)
        ReleaseRestoredRunner(current);
    runner->ResetRunningState();
    scene->AssignPlayerSlot(runner, slot);
    runner->SetModelNoPose(0);
    runner->SetPosition(GetBasePosition(base));
    movement.mInt30 = base;
    SetRunnerTargetBaseAndNotify(&movement, base, 0);
    movement.SetRunningFlag(pitcher != 0);
    scene->mUnk700->mRunnerAI->RemoveRunnerFromPlay(current, 0);
    roster->SetBaseRunner((FieldBase)base, runner->mByte70C, pitcher->mByte70C, earned);
    return runner;
}

// Copies the saved score, count and inning into the scene. Returns whether anything was different.
bool RestoreSituation(cTPScene* scene, cLineupSnapshot* snapshot)
{
    cBackend* setup = scene->mBackend;
    bool changed = false;
    cInGameTeam* teams[2] = { &setup->mGame.mState->mTeams[TEAM_HOME], &setup->mGame.mState->mTeams[TEAM_AWAY] };
    for (int side = 0; side < 2; ++side) {
        if (snapshot->CountRuns(side) != teams[side]->GetRuns()) {
            for (unsigned char inning = 0; inning < 10; ++inning) {
                if (snapshot->mRunsByInning[side][inning] != teams[side]->GetInningRuns(inning)) {
                    teams[side]->SetInningRuns(inning, snapshot->mRunsByInning[side][inning]);
                    changed = true;
                }
            }
        }
    }
    if (snapshot->mOuts != setup->mGame.mState->mState.mOuts) {
        setup->mGame.mState->mState.mOuts = snapshot->mOuts;
        changed = true;
    }
    if (snapshot->mBalls != setup->mGame.mState->mState.mBalls) {
        setup->mGame.mState->mState.mBalls = snapshot->mBalls;
        changed = true;
    }
    if (snapshot->mStrikes != setup->mGame.mState->mState.mStrikes) {
        setup->mGame.mState->mState.mStrikes = snapshot->mStrikes;
        changed = true;
    }
    if (snapshot->mInning != setup->mGame.mState->mState.mInning) {
        setup->mGame.mState->mState.mInning = snapshot->mInning;
        changed = true;
    }
    int battingSide = snapshot->mHalfInning == 0;
    if (battingSide != setup->mGame.mState->mState.mBattingSide) {
        setup->mGame.mState->mState.mBattingSide = battingSide == 1 ? TEAM_HOME : TEAM_AWAY;
        changed = true;
    }
    return changed;
}

// Moves the batting order on until the saved batter is up, and puts everyone it passes away.
cPlayer* RestoreBatter(cTPScene* scene, int playerID)
{
    cInGameState* roster = scene->mBackend->mGame.mState;
    cPlayer* batter = 0;
    int side = 0;
    if (roster->mState.mBattingSide != 0)
        side = 1;
    if (playerID)
        batter = scene->GetPlayerByID(side, playerID);
    cPlayer* current = scene->GetCurrentBatter();
    if (batter == current)
        return 0;
    if (!batter)
        return 0;
    ReleaseRestoredRunner(current);
    int passed = 0;
    int count = scene->mBackend->mGame.mState->GetTeam(side)->mLineup.mOrder.GetCount();
    while (current != batter && passed < count) {
        current->SetModelNoPose(1);
        ++passed;
        scene->AdvanceBattingOrder();
        current = scene->GetCurrentBatter();
    }
    cPlayerPart58C& movement = *batter;
    movement.SaveCurrentBase(false);
    batter->SetModelNoPose(0);
    return batter;
}

// Difficulty modifiers and the switches that control each modifier.
void cSkillTunables::Register()
{
    SetTag("skt");
    AddFloat("PitchSpeedApplyMin", &PitchSpeedApplyMin, "0, 150, 1", "80");
    AddBool("UsePitchSpeedApplyMin", &UsePitchSpeedApplyMin, "0,1", "0");
    AddFloat("PitchSpeedFactorMin", &PitchSpeedFactorMin, "0, 2, 0.01", "0.6");
    AddBool("UsePitchSpeedFactorMin", &UsePitchSpeedFactorMin, "0,1", "0");
    AddFloat("PitchSpeedApplyMax", &PitchSpeedApplyMax, "0, 150, 1", "100");
    AddBool("UsePitchSpeedApplyMax", &UsePitchSpeedApplyMax, "0,1", "0");
    AddFloat("PitchSpeedFactorMax", &PitchSpeedFactorMax, "0, 2, 0.01", "0.75");
    AddBool("UsePitchSpeedFactorMax", &UsePitchSpeedFactorMax, "0,1", "0");

    BeginGroup("Fielders");
    AddFloat("WildThrow", &WildThrow, "0, 5, 0.0001", "1");
    AddBool("UseWildThrow", &UseWildThrow, "0,1", "0");
    AddFloat("UserAssistTime", &UserAssistTime, "0, 2, 0.0001", "1");
    AddBool("UseUserAssistTime", &UseUserAssistTime, "0,1", "0");
    AddFloat("UserCatchAssist", &UserCatchAssist, "0, 2, 0.0001", "1");
    AddBool("UseUserCatchAssist", &UseUserCatchAssist, "0,1", "0");
    AddFloat("CPUFielderThrowAccuracy", &CPUFielderThrowAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowAccuracy", &UseCPUFielderThrowAccuracy, "0,1", "0");
    AddFloat("CPUFielderThrowPower", &CPUFielderThrowPower, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderThrowPower", &UseCPUFielderThrowPower, "0,1", "0");
    AddFloat("CPUFielderCatchAccuracy", &CPUFielderCatchAccuracy, "0, 5, 0.0001", "1");
    AddBool("UseCPUFielderCatchAccuracy", &UseCPUFielderCatchAccuracy, "0,1", "0");
    EndGroup("Fielders");

    BeginGroup("Batter");
    AddFloat("PowerRandomness", &PowerRandomness, "0, 2, 0.01", "0.3");
    AddBool("UsePowerRandomness", &UsePowerRandomness, "0,1", "0");
    AddFloat("VertContactZone", &VertContactZone, "1, 80, 0.1", "4");
    AddBool("UseVertContactZone", &UseVertContactZone, "0,1", "0");
    AddFloat("VertBuntContactZone", &VertBuntContactZone, "1, 80, 0.1", "6");
    AddBool("UseVertBuntContactZone", &UseVertBuntContactZone, "0,1", "0");
    AddFloat("HorzContactZone", &HorzContactZone, "1, 80, 0.1", "34");
    AddBool("UseHorzContactZone", &UseHorzContactZone, "0,1", "0");
    AddFloat("HorzBuntContactZone", &HorzBuntContactZone, "1, 80, 0.1", "30");
    AddBool("UseHorzBuntContactZone", &UseHorzBuntContactZone, "0,1", "0");

    BeginGroup("Timing");
    AddFloat("BallTimeWindowMin", &BallTimeWindowMin, "0.01, 3.0, 0.001", "0.04");
    AddBool("UseBallTimeWindowMin", &UseBallTimeWindowMin, "0,1", "0");
    AddFloat("BallTimeWindowMax", &BallTimeWindowMax, "0.01, 3.0, 0.001", "0.12");
    AddBool("UseBallTimeWindowMax", &UseBallTimeWindowMax, "0,1", "0");
    EndGroup("Timing");
    EndGroup("Batter");
}

// Enrolls the record under the skill tuning type.
cSkillTunables::cSkillTunables() : cTunables(0x6F618F85)
{
}

// The base handles destruction through the tuning interface.
cSkillTunables::~cSkillTunables()
{
}

// Looks up the skill settings registered for the given name.
cSkillTunables* cSkillTunables::Find(const char* name)
{
    return (cSkillTunables*)cTunablesList::Get()->Find(0x6F618F85, name);
}

// Supplies a skill record to the tuning system from the main game heap.
cTunables* cSkillTunables::Create()
{
    return new (gMainHeap) cSkillTunables;
}

static const char* gSkillProfileNames[4] = { "rookie", "pro", "allstar", "mvp" };
static const char* gBaseSkillProfileName = "skillbase";
static cSkillTunables* gCachedSkillProfiles[5];

// Keeps the four difficulty profiles and the base settings available to the players' AI.
void cSkillTunables::CacheProfiles()
{
    for (int i = 0; i < 4; ++i)
        gCachedSkillProfiles[i] = Find(gSkillProfileNames[i]);
    gCachedSkillProfiles[4] = Find(gBaseSkillProfileName);
}

// Selects the already resolved difficulty profile, with index 4 selecting the base settings.
cSkillTunables* cSkillTunables::GetProfile(int profile)
{
    return gCachedSkillProfiles[profile];
}
