// Script selection routines used by the scene's script manager.
#include "common/script/scriptmanager.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptinput.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/bullpen/bullpenai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/animationevent.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/database/ingamedata/pitchlog.h"
#include "gamelib/corelib/libnodelinks.h"
#include "realcore/realmem.h"
#include "common/render/debugtext.h"

#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
int fn_80326C20(cTimelineSamples* samples);
int fn_80324D74(const TimelineEvent* event, int);
// Whether the event is a runner who reaches a base or is put out there, by base: home, third,
// second and first.
int fn_80324BF8(const TimelineEvent* event, int);
int fn_80324BA8(const TimelineEvent* event, int);
int fn_80324B58(const TimelineEvent* event, int);
int fn_80324B0C(const TimelineEvent* event, int);
void fn_80327214(cTimelineSamples* samples);
}

// Set for a script that the demo or the debug menu starts, and for a chosen camera, which is the word
// after it, counted from 1.
extern int lbl_80621518;
extern bool gOverRideCameraSelection;
extern int gCameraSelection;
extern const char* lbl_80620150;
// Whether the script demo runs.
extern bool gScriptDemoLoopOn;
// Whether how big the game's end is comes from the word after it.
extern bool gOverRideGameIntensity;
extern int gGameIntensity;
extern ResourceTagStore* lbl_8061EA68;
// The number an event is recorded with when nothing was measured for it.
extern const float lbl_805EBA00;

// Keeps the big screen from showing scripts when set.
bool gDisableJumbotronContent = true;

// How many cameras the demo shows each script from. It skips a script without one.
int gScriptCameraCounts[SCRIPT_COUNT] = {
    1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 1, 3, 3, 2, 2, // 0
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, // 20
    2, 2, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 6, 1, 1, 1, 1, 1, // 40
    1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, // 60
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 3, 3, 3, 0, 0, 1, 1, 2, 1, // 80
    1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 100
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 120
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 140
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 160
};

// Which scripts have a version for each side.
int gScriptHasSides[SCRIPT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, // 0
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 20
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 40
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 60
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 80
    0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 100
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 120
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 140
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 160
};

// What StopDemo resets with the demo. Nothing reads the first.
int gScriptDemoUnk0 = -1;
int gScriptDemoUnk4 = 0;
// What the demo writes under DMA USAGE. No code adds to it.
int gScriptDemoDmaUsage = 0;

const ScriptDispatchRequest kNoRequest;
const ScriptDispatchArguments kNoArguments;

// Follows the scene's events. No script has weights for its variants until they are loaded.
cScriptManager::cScriptManager(cTPScene* scene) : mScene(scene)
{
    for (int i = 0; i < SCRIPT_COUNT; ++i)
        mVariantWeights[i] = 0;
    Reset();
    ConnectLibNodes(this, &scene->mSceneEventNode);
}

cScriptManager::~cScriptManager()
{
    for (int i = 0; i < SCRIPT_COUNT; ++i) {
        if (mVariantWeights[i]) {
            delete mVariantWeights[i];
            mVariantWeights[i] = 0;
        }
    }
}

// Forgets everything the last play left to show, and which scenes of the batter on deck were shown.
void cScriptManager::Reset()
{
    mNewBatter = 0;
    mOnDeckScene = -1;
    mNewPitcher = 0;
    mManagerChangesPitcher = 0;
    mNewRunner[0] = 0;
    mNewRunner[1] = 0;
    mNewRunner[2] = 0;
    mBullpenStarted[0] = 0;
    mBullpenStarted[1] = 0;
    mMoundVisit = 0;
    mMoundVisitReaction = 2;
    mSkipBatterIntro = 0;
    mArgument = 0;
    mArgumentSide = 5;
    mArgumentBase = -1;
    mReplayShown = 0;
    mWalkTime = -1.0f;
    mFoulReplayTime = -1.0f;
    mHomeRunTime = -1.0f;
    mWalkOffShown = 0;
    ClearOnDeckScenes();
    for (int scene = 0; scene < 7; ++scene) {
        for (unsigned char player = 0; player < 25; ++player)
            *GetOnDeckShown(scene, player) = 0;
    }
}

// Resets the manager before another game is shown.
void cScriptManager::ResetForNewScene()
{
    Reset();
}

// Adds a script to the list in one of its variants, picked by their weights when it has them.
void cScriptManager::StartQueuedScript(ScriptId id, cScriptRequestList* list, int unk8, int reason,
                                       int team, ScriptDispatchArguments arguments)
{
    int count = GetScriptVariantCount(id);
    int variant = -1;
    if (mVariantWeights[id]) {
        if (count <= 0)
            return;
        float pick = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 309);
        float total = 0.0f;
        for (int i = 0; i < count - 1; ++i) {
            if (total < pick) {
                if (mVariantWeights[id]->mWeights[i] + total > pick)
                    variant = i;
                total += mVariantWeights[id]->mWeights[i];
            }
        }
    } else {
        variant = mScene->mRandom->Random(count, "/mvp2004/source/common/script/scriptmanager.cpp", 333);
    }
    if (variant == -1)
        variant = count - 1;
    variant = CLAMP(variant, 0, count - 1);
    list->AddById(id, variant + 1, unk8, reason, team, arguments, 0);
}

// Whether a ballpark sets off fireworks. Four of them have none.
bool cScriptManager::HasFireworks(int ballpark)
{
    if (ballpark == 24 || ballpark == 25 || ballpark == 10 || ballpark == 39)
        return false;
    return true;
}

// Starts the scripts that open a mini-game: a pan over the park and the player's introduction. A
// second player's screen opens with the versions that wait for the first one.
void cScriptManager::StartPracticeIntro()
{
    cScriptRequestList list;
    list.Clear();
    switch (mScene->mMode) {
    case 2:
        if (mScene->mUnk748 == 0) {
            list.Add("minimode_start_pan", 1, 1, 2, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_BATTERINTRO, &list, 1, 0, 0);
            list.Add("minimode_batter_intro_wait", 1, 1, 1, 0, kNoArguments, 0);
        } else {
            list.Add("minimode_start_pan_wait", 1, 1, 2, 0, kNoArguments, 0);
            list.Add("minimode_batter_intro_wait", 1, 1, 1, 0, kNoArguments, 0);
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_BATTERINTRO, &list, 1, 0, 0);
        }
        break;
    case 3:
        if (mScene->mUnk748 == 0) {
            list.Add("minimode_start_pan", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_MINIMODE_PITCHER_INTRO, &list, 1, 0, 0);
            list.Add("minimode_pitcher_intro_wait", 1, 1, 0, 0, kNoArguments, 0);
        } else {
            list.Add("minimode_start_pan_wait", 1, 1, 0, 0, kNoArguments, 0);
            list.Add("minimode_pitcher_intro_wait", 1, 1, 0, 0, kNoArguments, 0);
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_MINIMODE_PITCHER_INTRO, &list, 1, 0, 0);
        }
        break;
    case 6:
    case 7:
        StartQueuedScript(SCRIPT_BATTERINTRO_PRACTICE, &list, 1, 0, 0);
        break;
    case 8:
    case 9:
        break;
    }
    if (!list.IsEmpty())
        mScene->GetLayerPlayback(1)->Append(list);
}

// Starts the scripts that end a mini-game: the winner is happy and the loser upset, one screen after
// the other.
void cScriptManager::StartPracticeEnding()
{
    cScriptRequestList list;
    list.Clear();
    switch (mScene->mMode) {
    case 2:
        if (mScene->mUnk748 == cOverlayManager::sManager->GetResult()) {
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_MINIMODE_HAPPY_BATTER, &list, 1, 0, 0);
            list.Add("minimode_upset_batter_wait", 1, 1, 0, 0, kNoArguments, 0);
        } else {
            list.Add("minimode_happy_batter_wait", 1, 1, 0, 0, kNoArguments, 0);
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_MINIMODE_UPSET_BATTER, &list, 1, 0, 0);
        }
        break;
    case 3:
        if (mScene->mUnk748 == cOverlayManager::sManager->GetResult()) {
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_EOG_PITCHER_HAPPY01, &list, 1, 0, 0);
            list.Add("minimode_pitcher_react_wait", 1, 1, 0, 0, kNoArguments, 0);
        } else {
            list.Add("minimode_pitcher_react_wait", 1, 1, 0, 0, kNoArguments, 0);
            list.Add("minimode_activate_viewport", 1, 1, 0, 0, kNoArguments, 0);
            StartQueuedScript(SCRIPT_EOG_PITCHER_UPSET01, &list, 1, 0, 0);
        }
        break;
    case 8: {
        int result = cOverlayManager::sManager->AsPMG()->GetHandler()->GetMood();
        ScriptId script = SCRIPT_EOG_PITCHER_UPSET01;
        switch (result) {
        case 0:
            break;
        case 1:
            script = SCRIPT_EOG_PITCHER_HAPPY01;
            break;
        case 2:
            script = SCRIPT_EOG_PITCHER_HAPPY02;
            break;
        case 3:
            script = SCRIPT_EOG_PITCHER_HAPPY03;
            break;
        case 4:
        default:
            script = SCRIPT_EOG_WS_PITCHER_HAPPY;
            break;
        }
        StartQueuedScript(script, &list, 1, 0, 0);
        break;
    }
    case 6:
    case 7:
    case 9:
        break;
    default:
        return;
    }
    if (!list.IsEmpty())
        mScene->GetLayerPlayback(1)->Append(list);
}

// Starts the scripts that open a game: both teams take the field and the first players are shown.
void cScriptManager::StartGameIntro()
{
    bool show = gOverrideHead == false;
    if (mScene->mBackend->IsUnderWay() == 1)
        show = false;
    if (show) {
        cScriptRequestList list;
        list.Clear();
        list.Add("start_game_spawn", 1, 1, 2, 0, kNoArguments, 0);
        StartQueuedScript(SCRIPT_START_GAME_PLAYERS, &list, 0, 0, 0);
        mScene->GetLayerPlayback(1)->Append(list);
    }
}

// Starts the scripts that open a half-inning. Only the first inning has them.
void cScriptManager::StartHalfInningIntro()
{
    if (mScene->mBackend->mGame.GetState()->mState.mInning == 0) {
        cScriptRequestList list;
        list.Clear();
        list.Add("startinning_bot1st_spawn", 1, 1, 0, 0, kNoArguments, 0);
        StartQueuedScript(SCRIPT_STARTINNING_BOT1ST_PLAYERS, &list, 0, 0, 0);
        mScene->GetLayerPlayback(1)->Append(list);
    }
    ClearOnDeckScenes();
}

// Starts the scripts that close a half-inning. The top of the first and the seventh-inning stretch
// have their own; the others look at the outfielder who has the ball when they are close enough, or
// pan over the park.
void cScriptManager::StartHalfInningEnding()
{
    cScriptRequestList list;
    if (mScene->mBackend->mGame.GetState()->mState.mInning == 0 &&
        mScene->mBackend->mGame.GetState()->mState.mBattingSide == TEAM_AWAY) {
        list.Add("endinning_top_first", 0, 1, 3, 0, kNoArguments, 0);
    } else if (mScene->mBackend->mGame.GetState()->mState.mInning == 6 &&
               mScene->mBackend->mGame.GetState()->mState.mBattingSide == TEAM_AWAY &&
               mScene->mBackend->mSettings->mInningLimit == 9) {
        list.Add("endinning_seventh_stretch", 0, 1, 3, 0, kNoArguments, 0);
    } else {
        bool started = false;
        cPlayer* holder = mScene->mBall->mAttachedPlayer;
        if (holder &&
            (holder->GetSlot() == POSITION_RIGHT_FIELD || holder->GetSlot() == POSITION_CENTER_FIELD ||
             holder->GetSlot() == POSITION_LEFT_FIELD)) {
            COORD3 position = holder->GetPosition();
            if (position.x > 120.0f && position.z > 120.0f) {
                StartQueuedScript(SCRIPT_ENDINNING_OF_CLOSE, &list, 0, 3, 0);
                started = true;
            }
        }
        if (!started)
            StartQueuedScript(SCRIPT_ENDINNING_PAN, &list, 0, 3, 0);
    }
    mScene->GetLayerPlayback(1)->Append(list);
    StartJumbotronScripts();
}

// Shows the last play on the big screen when a play is set up.
void cScriptManager::StartJumbotron()
{
    StartJumbotronScripts();
}

// Starts the scripts that go before a pitch: an argument, a visit to the mound, a new pitcher or
// runner, the next batter. The last pitch is replayed when there are none.
void cScriptManager::StartPrePitchScripts()
{
    if (gOverrideHead)
        return;
    bool argument = StartArgument();
    bool visit = StartMoundVisit();
    bool pitcher = StartPitcherChange();
    bool runners = StartPinchRunners();
    bool batter = StartBatterIntro();
    bool onDeck = StartOnDeckBatter();
    if (!batter && !onDeck && !visit && !argument && !pitcher && !runners)
        StartPitchReplay();
}

// Replays the last practice pitch in the small view.
void cScriptManager::StartPracticeReplay()
{
    bool missed = false;
    if (!fn_80326C20(&mScene->mSamples))
        return;
    TimelineEvent* events;
    int count;
    cTimelineSamples& samples = mScene->mSamples;
    samples.GetEvents(&events, &count);
    if (!samples.HasEvent(ANIMEVENT_STARTSWING))
        return;
    if (mScene->mUnk700->mUnk3A4->mOffer.GetStyle() == 2)
        return;
    if (samples.HasEvent(BALLEVENT_CHECKSWINGCONTACT))
        return;
    if (samples.HasEvent(PLAYEREVENT_CHECKSWING))
        return;
    if (!samples.HasEvent(BALLEVENT_HIT))
        missed = true;
    mScene->GetLayer(cTPScene::kInsetLayer);
    cPresentationView* view = mScene->GetLayer(cTPScene::kInsetLayer);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        if (missed) {
            int show = 0;
            int fromTop = 0;
            PickPitchReplay(&show, &fromTop);
            if (!show)
                return;
            if (fromTop)
                view->mPlayback->StartScript("batterreplay_top_ball", 0, 0, kNoArguments, 0);
            else
                view->mPlayback->StartScript("batterreplay_side_ball", 0, 0, kNoArguments, 0);
        } else {
            view->mPlayback->StartScript("batterreplay_top_hit", 0, 0, kNoArguments, 0);
        }
        if (batter->SceneSlot4())
            view->SetViewport("batterreplayleft");
        else
            view->SetViewport("batterreplayright");
        view->mVisible = 1;
    }
}

// Replays a foul ball in the small view, when its overlay allows it.
void cScriptManager::StartFoulReplay()
{
    mFoulReplayTime = -1.0f;
    cOverlayManager* overlays = cOverlayManager::sManager;
    if (overlays->AsGame() && !overlays->AsGame()->IsScreenOpen())
        return;
    if (!fn_80326C20(&mScene->mSamples))
        return;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        mReplayShown = 1;
        cPresentationView* view = mScene->GetLayer(cTPScene::kInsetLayer);
        if (batter->SceneSlot4()) {
            view->SetViewport("batterreplayleft");
            view->mPlayback->StartScript("batterreplay_left_foul", 0, 0, kNoArguments, 0);
        } else {
            view->SetViewport("batterreplayright");
            view->mPlayback->StartScript("batterreplay_right_foul", 0, 0, kNoArguments, 0);
        }
        view->mVisible = 1;
        cOverlayManager* shown = cOverlayManager::sManager;
        if (shown->AsGame())
            shown->AsGame()->OnReplayStarted();
    }
}

// Replays a swing and a miss in the small view for a batter with a controller.
bool cScriptManager::StartPitchReplay()
{
    if (mScene->mBackend->mSettings->mUnk144 == 1)
        return false;
    if (mReplayShown)
        return false;
    if (mScene->GetControllerSlot(3) == -1)
        return false;
    if (!fn_80326C20(&mScene->mSamples))
        return false;
    TimelineEvent* events;
    int count;
    cTimelineSamples& samples = mScene->mSamples;
    samples.GetEvents(&events, &count);
    if (mScene->mUnk700->mUnk3A4->mOffer.GetStyle() == 2)
        return false;
    if (!samples.HasEvent(ANIMEVENT_STARTSWING))
        return false;
    if (samples.HasEvent(PLAYEREVENT_CHECKSWING))
        return false;
    if (samples.HasEvent(BALLEVENT_HIT))
        return false;
    if (samples.HasEvent(PLAYEREVENT_STEAL_PLAY_STARTED))
        return false;
    if (samples.HasEvent(BALLEVENT_PITCH_WILD))
        return false;
    if (samples.HasEvent(BALLEVENT_PITCH_PASSEDBALL))
        return false;
    if (samples.HasEvent(BALLEVENT_PITCH_PITCHOUT))
        return false;
    if (samples.HasEvent(BALLEVENT_PITCH_INDIRT))
        return false;
    if (samples.HasEvent(BALLEVENT_PITCH_INDIRT_WILD))
        return false;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return false;
    if (samples.GetCachedPlayer(9) != batter)
        return false;
    cOverlayManager* overlays = cOverlayManager::sManager;
    cPresentationView* view = mScene->GetLayer(cTPScene::kInsetLayer);
    int show = 0;
    int fromTop = 0;
    PickPitchReplay(&show, &fromTop);
    mReplayShown = 1;
    if (overlays->AsGame() && !overlays->AsGame()->IsScreenOpen())
        show = 0;
    if (show) {
        if (fromTop)
            view->mPlayback->StartScript("batterreplay_top_ball", 0, 0, kNoArguments, 0);
        else
            view->mPlayback->StartScript("batterreplay_side_ball", 0, 0, kNoArguments, 0);
        if (batter->SceneSlot4())
            view->SetViewport("batterreplayleft");
        else
            view->SetViewport("batterreplayright");
        view->mVisible = 1;
        if (overlays->AsGame())
            overlays->AsGame()->OnReplayStarted();
        return true;
    }
    return false;
}

// Picks how a missed swing is replayed, from the way the batter missed it: from the top when the
// swing was mistimed or the pitch was off to the side, else from the side.
void cScriptManager::PickPitchReplay(int* show, int* fromTop)
{
    switch (mScene->mUnk700->mUnk3A4->mLastResult) {
    case 0:
    case 3:
        *show = 1;
        *fromTop = 1;
        break;
    case 1: {
        *show = 1;
        COORD2 target = mScene->mUnk700->mPitcherAI->GetTarget();
        if (abs(target.x) > abs(target.y))
            *fromTop = 1;
        else
            *fromTop = 0;
        break;
    }
    case 2:
    case 4:
    case 5:
    case 6:
        *show = 0;
        break;
    }
}

// Has a base umpire rule on a checked swing: the one at first for a right-handed batter, the one at
// third for a left-handed one.
void cScriptManager::StartCheckSwingCall(int swung, int strikeout)
{
    cPlayer* batter = mScene->GetCurrentBatter();
    cOverlayManager* overlays = cOverlayManager::sManager;
    if (overlays->AsGame() && !overlays->AsGame()->IsScreenOpen())
        return;
    if (batter) {
        int first = batter->SceneSlot4() ^ 1;
        cScriptRequestList list;
        ScriptId script;
        if (first) {
            if (swung)
                script = strikeout ? SCRIPT_CHECK_SWING_FIRST_STRIKEOUT : SCRIPT_CHECK_SWING_FIRST_SWUNG;
            else
                script = SCRIPT_CHECK_SWING_FIRST_CHECKED;
        } else {
            if (swung)
                script = strikeout ? SCRIPT_CHECK_SWING_THIRD_STRIKEOUT : SCRIPT_CHECK_SWING_THIRD_SWUNG;
            else
                script = SCRIPT_CHECK_SWING_THIRD_CHECKED;
        }
        StartQueuedScript(script, &list, 0, 27, 0);
        mScene->GetLayerPlayback(1)->Append(list);
        if (overlays->IsGame())
            overlays->AsGame()->OnReplayStarted();
    }
}

// Shows a long replay of the last play on the park's big screen, and then its camera loop.
void cScriptManager::StartJumbotronScripts()
{
    if (gDisableJumbotronContent)
        return;
    cPresentationView* view = mScene->GetLayer(cSceneBase::kJumboLayer);
    view->SetViewport(lbl_80620150);
    view->mVisible = 1;
    lbl_8061FEDC->Unk80316BC0(0);
    ScriptDispatchRequest choice = PickReplay(4);
    if (choice.mReason != REPLAY_NONE) {
        cScriptRequestList list;
        QueueReplay(choice, &list);
        view->mPlayback->Append(list);
    }
    cScriptRequestList list;
    StartQueuedScript(SCRIPT_JUMBOTRON_CAMERA_LOOP, &list, 0, 0, 0);
    view->mPlayback->Append(list);
    lbl_8061E978->GetJumbotronPicture()->Stop();
}

// Starts the scripts that follow a play: a hit batter, a checked swing, celebrations and the play's
// replay. A replay in the small view goes first.
void cScriptManager::StartPostPlayScripts()
{
    if (mFoulReplayTime > 0.0f)
        StartFoulReplay();
    if (!mScene->GetLayerPlayback(cSceneBase::kInsetLayer)->GetPlaybackActive()) {
        if (!StartHitByPitchScripts()) {
            StartSwingAppeal();
            StartPlayReaction();
        }
        StartPlayReplay();
        for (TeamSide side = TEAM_HOME; side <= TEAM_AWAY; ++side) {
            if (mScene->GetControllerSlot(side) == -1) {
                if (mScene->mUnk700->ShouldCPUArgue(side))
                    mScene->mUnk700->StartArgument(side, 0);
            }
        }
        StartPlateCross();
        StartBullpenScripts();
    }
}

// Starts the scripts that follow a pitch that hit the batter: they charge the mound, the pitcher is
// thrown out or both teams are warned.
bool cScriptManager::StartHitByPitchScripts()
{
    cTimelineSamples& samples = mScene->mSamples;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    cScriptRequestList list;
    bool ejected = false;
    bool warned = false;
    bool charged = false;
    if (!samples.HasEvent(PLAYEREVENT_HIT_BY_PITCH))
        return false;
    for (int i = 0; i < count; ++i) {
        if (events[i].mKind == PLAYEREVENT_EJECTION && events[i].mArgument1 == kSlotPitcher)
            ejected = true;
        if (events[i].mKind == PLAYEREVENT_BATTER_CHARGES_MOUND)
            charged = true;
        if (events[i].mKind == UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS)
            warned = true;
    }
    if (warned && ejected)
        warned = false;
    if (charged)
        StartQueuedScript(SCRIPT_HBP_CHARGE_MOUND, &list, 1, 9, 0);
    else if (ejected)
        StartQueuedScript(SCRIPT_HBP_PITCHER_EJECT, &list, 1, 6, 0);
    else if (warned)
        StartQueuedScript(SCRIPT_HBP_UMP_WARNS_TEAMS, &list, 1, 8, 0);
    if (!list.IsEmpty())
        mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Has the base umpire rule on the last pitch's swing when it was appealed.
void cScriptManager::StartSwingAppeal()
{
    cTPScene* scene = mScene;
    cTimelineSamples& samples = scene->mSamples;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    int strikeouts = samples.CountNextEvents(BALLEVENT_STRIKEOUT, -1.0f, 1);
    if (scene->mUnk700->mUmpireAI->GetBlownCall())
        StartCheckSwingCall(scene->mUnk700->mUnk3A4->mOffer.CountsAsSwing(), strikeouts > 0);
}

// Adds a replay the play is worth, unless there are ten already.
void cReplayCandidates::Add(ReplayReason reason, int priority, ScriptDispatchArguments arguments)
{
    if (mCount < 10) {
        mCandidates[mCount].mPriority = priority;
        mCandidates[mCount].mRequest.mReason = reason;
        mCandidates[mCount].mRequest.mArguments = arguments;
        ++mCount;
    }
}

// The first replay of the highest priority, when that is high enough. One that is only just high
// enough is shown half of the time.
ScriptDispatchRequest cReplayCandidates::Pick(int lowestPriority)
{
    ScriptDispatchRequest best = kNoRequest;
    int priority = 0;
    for (int i = 0; i < mCount; ++i) {
        if (mCandidates[i].mPriority >= lowestPriority && mCandidates[i].mPriority > priority) {
            best = mCandidates[i].mRequest;
            priority = mCandidates[i].mPriority;
        }
    }
    if (priority == lowestPriority &&
        mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 1427) >= 0.5f)
        best = kNoRequest;
    return best;
}

// Picks what to replay from the last play. A higher setting shows replays of less important plays.
ScriptDispatchRequest cScriptManager::PickReplay(int setting)
{
    int lowestPriority = 7;
    switch (setting) {
    case 0:
        break;
    case 1:
        lowestPriority = 4;
        break;
    case 2:
        lowestPriority = 3;
        break;
    case 3:
        lowestPriority = 2;
        break;
    case 4:
        lowestPriority = 1;
        break;
    }
    cTimelineSamples& samples = mScene->mSamples;
    cBackend* game = mScene->mBackend;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    TimelineEvent pitch = samples.FindNextEvent(PLAYEREVENT_PITCH_INITIATED, -1.0f, 1);
    TimelineEvent pickOff = samples.FindNextEvent(PLAYEREVENT_PICK_OFF_THROW, -1.0f, 1);
    int outs = samples.CountNextEvents(UMPIREEVENT_RUNNEROUT, -1.0f, 1);
    int basesReached = samples.CountNextEvents(PLAYEREVENT_RUNNER_REACHED_BASE, -1.0f, 1);
    TimelineEvent strikeout = samples.FindNextEvent(BALLEVENT_STRIKEOUT, -1.0f, 1);
    TimelineEvent walk = samples.FindNextEvent(UMPIREEVENT_WALK, -1.0f, 1);
    TimelineEvent homeRun = samples.FindNextEvent(BALLEVENT_HOMERUN, -1.0f, 1);
    int runs = samples.CountNextEvents(PLAYEREVENT_RUNNER_SCORES, -1.0f, 1);
    int excitingPlays = samples.CountNextEvents(PLAYEREVENT_EXCITING_PLAY_AT_BASE, -1.0f, 1);
    int fouls = samples.CountNextEvents(BALLEVENT_FOUL, -1.0f, 1);
    TimelineEvent collision = samples.FindNextEvent(PLAYEREVENT_HOMEPLATECOLLISION, -1.0f, 1);
    int checkedSwings = samples.CountNextEvents(BALLEVENT_CHECKSWINGCONTACT, -1.0f, 1);
    int wildPitches = samples.CountNextEvents(BALLEVENT_PITCH_WILD, -1.0f, 1);
    int passedBalls = samples.CountNextEvents(BALLEVENT_PITCH_PASSEDBALL, -1.0f, 1);
    int pitchesInDirt = samples.CountNextEvents(BALLEVENT_PITCH_INDIRT, -1.0f, 1);
    pitchesInDirt += samples.CountNextEvents(BALLEVENT_PITCH_INDIRT_WILD, -1.0f, 1);
    int ejections = samples.CountNextEvents(PLAYEREVENT_EJECTION, -1.0f, 1);
    int swings = samples.CountNextEvents(ANIMEVENT_STARTSWING, -1.0f, 1);
    TimelineEvent spectacular = samples.FindNextEvent(PLAYEREVENT_SPECTACULAR_CATCH, -1.0f, 1);
    cReplayCandidates candidates(mScene);
    candidates.Clear();
    TimelineEvent hit = samples.FindNextEvent(BALLEVENT_HIT, -1.0f, 1);
    TimelineEvent caught = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
    TimelineEvent missed = samples.FindNextEvent(PLAYEREVENT_MISSED_CATCH, -1.0f, 1);
    TimelineEvent thrown = lbl_805EBA10;
    TimelineEvent secondCatch = lbl_805EBA10;
    TimelineEvent thirdCatch = lbl_805EBA10;
    if (caught.IsSet()) {
        thrown = samples.FindNextEvent(PLAYEREVENT_THROW, caught.mStart, 1);
        secondCatch = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, caught.mStart, 1);
        if (secondCatch.IsSet())
            thirdCatch = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, secondCatch.mStart, 1);
    }
    TimelineEvent firstOut = samples.FindNextEvent(UMPIREEVENT_RUNNEROUT, -1.0f, 1);
    TimelineEvent lastOut = samples.FindPreviousEvent(UMPIREEVENT_RUNNEROUT, 2000000.0f, 1);
    TimelineEvent lastHome = samples.FindPreviousEvent(PLAYEREVENT_RUNNER_ARRIVES_AT_HOME, 2000000.0f, 1);
    TimelineEvent cutoff = lbl_805EBA10;
    if (thrown.HasFlag(0x400))
        cutoff = samples.FindNextEvent(PLAYEREVENT_CATCH_ATTEMPT, caught.mStart, 1);
    TimelineEvent closestPlay = samples.FindNextEvent(PLAYEREVENT_CLOSEST_PLAY_AT_BASE, -1.0f, 1);
    bool longFly = false;
    bool hardHit = false;
    float azimuth;
    float elevation;
    float speed;
    mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    if (elevation > DEG_TO_RAD(40.0f) && speed > 60.0f * 17.6f)
        longFly = true;
    const float hardSpeed = 85.0f * 17.6f;
    if (speed >= hardSpeed)
        hardHit = true;
    if (!pitch.IsSet() && !pickOff.IsSet())
        return kNoRequest;
    float recordingStart = samples.GetFirstFrame(1) * (1.0f / 60.0f);
    if (pitch.IsSet() && pitch.mStart < recordingStart)
        return kNoRequest;
    if (pickOff.IsSet() && pickOff.mStart < recordingStart)
        return kNoRequest;
    if (homeRun.IsSet()) {
        if (samples.HasEvent(ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION) &&
            mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 1593) <= 0.75f)
            candidates.Add(REPLAY_HOMERUN_BATTER, 6);
        else
            candidates.Add(REPLAY_HOMERUN, 4);
    }
    if (samples.HasEvent(PLAYEREVENT_HIT_BY_PITCH)) {
        candidates.Add(REPLAY_HIT_BY_PITCH, 6);
        if (ejections > 0)
            candidates.Add(REPLAY_HIT_BY_PITCH, 1);
    }
    if (collision.IsSet())
        candidates.Add(REPLAY_HOME_PLATE_COLLISION, 6);
    if (checkedSwings > 0 && fouls <= 0)
        candidates.Add(REPLAY_CHECKED_SWING, 6);
    if (wildPitches > 0 || passedBalls > 0 || pitchesInDirt > 0) {
        candidates.Add(REPLAY_WILD_PITCH, 2);
        if (pitchesInDirt > 0)
            candidates.Add(REPLAY_WILD_PITCH, 6);
    }
    TimelineEvent steal = samples.FindNextEvent(PLAYEREVENT_STEAL_PLAY_COMPLETE, -1.0f, 1);
    if (steal.IsSet()) {
        int priority = 4;
        if (steal.mArgument2 == 3)
            priority = 6;
        TimelineEvent start = FindRunStart(steal);
        if (start.IsSet())
            candidates.Add(GetStealReplay(steal), priority, ScriptDispatchArguments(start, steal));
    }
    float closeCall = 0.15f;
    if (strikeout.IsSet() && swings == 0) {
        TimelineEvent strike = samples.FindNextEvent(BALLEVENT_STRIKE, -1.0f, 1);
        if (abs(strike.mEnd) < closeCall) {
            if (strike.HasFlag(0x1000) || strike.HasFlag(0x2000))
                candidates.Add(REPLAY_STRIKE_HIGH_OR_LOW, 4, ScriptDispatchArguments(strike));
            if (strike.HasFlag(0x4000) || strike.HasFlag(0x8000))
                candidates.Add(REPLAY_STRIKE_CORNER, 4, ScriptDispatchArguments(strike));
        }
    }
    if (walk.IsSet() && swings == 0) {
        TimelineEvent ball = samples.FindNextEvent(BALLEVENT_BALL, -1.0f, 1);
        if (abs(ball.mEnd) < closeCall) {
            if (ball.HasFlag(0x1000) || ball.HasFlag(0x2000))
                candidates.Add(REPLAY_BALL_HIGH_OR_LOW, 4, ScriptDispatchArguments(ball));
            if (ball.HasFlag(0x4000) || ball.HasFlag(0x8000))
                candidates.Add(REPLAY_BALL_CORNER, 4, ScriptDispatchArguments(ball));
        }
    }
    if (strikeout.IsSet()) {
        int priority = 3;
        int margin = (int)abs((float)(game->mGame.GetState()->mTeams[0].GetRuns() -
                                      game->mGame.GetState()->mTeams[1].GetRuns()));
        int inning = game->mGame.GetState()->mState.mInning;
        if (inning > 5 && margin <= 1)
            priority = 4;
        float pick = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 1744);
        if (pick < 0.33f)
            candidates.Add(REPLAY_STRIKEOUT, priority);
        else if (pick < 0.66f)
            candidates.Add(REPLAY_STRIKEOUT_BATTER, priority);
        else
            candidates.Add(REPLAY_STRIKEOUT_PITCHER, priority);
        if (samples.HasEvent(PLAYEREVENT_BATTER_MISEXECUTE_SWING))
            candidates.Add(REPLAY_BAD_SWING, 4);
    }
    if (spectacular.IsSet() && spectacular.HasFlag(0x100))
        candidates.Add(REPLAY_SPECTACULAR_CATCH, 4, ScriptDispatchArguments(spectacular));
    TimelineEvent slide = samples.FindNextEvent(PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY, -1.0f, 1);
    if (slide.IsSet()) {
        if (!slide.HasFlag(0x20000)) {
            candidates.Add(REPLAY_SLIDE, 6, ScriptDispatchArguments(slide));
        } else {
            TimelineEvent before = samples.FindPreviousEvent(PLAYEREVENT_SUCCESSFUL_CATCH, slide.mStart, 0);
            TimelineEvent after = samples.FindNextEvent(PLAYEREVENT_CATCH_ATTEMPT, slide.mStart, 1);
            if (before.IsSet() && after.IsSet())
                candidates.Add(REPLAY_DOUBLE_PLAY, 5, ScriptDispatchArguments(before, after));
        }
    } else {
        TimelineEvent throwCaught = samples.FindNextEvent(PLAYEREVENT_THROW_ERROR_CATCH, -1.0f, 1);
        if (throwCaught.IsSet() &&
            (throwCaught.HasFlag(0x20) || throwCaught.HasFlag(0x40) || throwCaught.HasFlag(0x10)) &&
            IsReplayCatch(throwCaught)) {
            if (throwCaught.mStart == secondCatch.mStart)
                candidates.Add(REPLAY_CATCH_AND_THROW, 4, ScriptDispatchArguments(caught, throwCaught));
            else
                candidates.Add(REPLAY_CATCH, 4, ScriptDispatchArguments(throwCaught));
        }
    }
    if (cutoff.IsSet() && cutoff.mKind == PLAYEREVENT_SUCCESSFUL_CATCH) {
        TimelineEvent relay = samples.FindNextEvent(PLAYEREVENT_CATCH_ATTEMPT, cutoff.mStart, 1);
        if (IsFollowedByOut(relay)) {
            candidates.Add(REPLAY_CUTOFF_OUT, 4, ScriptDispatchArguments(cutoff, relay));
        } else {
            TimelineEvent arrival = FindArrivalNear(relay);
            if (arrival.IsSet())
                candidates.Add(REPLAY_CUTOFF_PLAY, 4, ScriptDispatchArguments(cutoff, relay, arrival));
        }
    }
    if (caught.HasFlag(1) && hardHit && caught.HasFlag(0x100)) {
        candidates.Add(REPLAY_HARD_HIT_CAUGHT, 4, ScriptDispatchArguments(caught));
    } else if (missed.HasFlag(1)) {
        TimelineEvent struck = samples.FindNextEvent(PLAYEREVENT_HIT_BY_BALL, -1.0f, 1);
        if (caught.IsSet() && secondCatch.IsSet() && firstOut.IsSet())
            candidates.Add(REPLAY_CATCH_AND_THROW, 4, ScriptDispatchArguments(caught, secondCatch));
        else if (struck.mArgument1 == kSlotPitcher && struck.mStart < caught.mStart)
            candidates.Add(REPLAY_HITS_PITCHER, 4, ScriptDispatchArguments(missed));
        else if (hardHit)
            candidates.Add(REPLAY_HARD_HIT_MISSED, 4, ScriptDispatchArguments(missed));
    }
    if (hit.IsSet() && secondCatch.IsSet() && firstOut.IsSet()) {
        float time = firstOut.mStart - secondCatch.mStart;
        if (secondCatch.mArgument1 == kSlotPitcher && firstOut.mArgument2 == 0 && time >= 0.0f &&
            time < 2.0f)
            candidates.Add(REPLAY_PITCHER_GETS_OUT, 3);
    }
    if (!hit.IsSet() && outs != 0 && closestPlay.IsSet()) {
        ReplayReason reason = GetBaseReplay(closestPlay);
        candidates.Add(reason, 4, ScriptDispatchArguments(closestPlay));
    }
    if (hit.IsSet() && fouls == 0) {
        int priority = 1;
        TimelineEvent last = samples.FindPreviousEvent(PLAYEREVENT_CATCH_ATTEMPT, 2000000.0f, 1);
        while (last.IsSet() && !IsReplayCatch(last))
            last = samples.FindPreviousEvent(PLAYEREVENT_CATCH_ATTEMPT, last.mStart, 1);
        if (!last.IsSet())
            last = caught;
        if (!last.IsSet() || lastOut.mStart > last.mStart)
            last = lastOut;
        TimelineEvent lastBase = samples.FindPreviousEvent(PLAYEREVENT_RUNNER_REACHED_BASE, 2000000.0f, 1);
        if (!last.IsSet() || lastBase.mStart > last.mStart) {
            TimelineEvent overWall = samples.FindNextEvent(BALLEVENT_OVER_WALL, -1.0f, 1);
            if (overWall.IsSet())
                last = overWall;
            else
                last = lastBase;
        }
        if (!caught.HasFlag(0x100) && IsReplayCatch(caught)) {
            float time = caught.mStart - hit.mStart;
            const float quick = 2.5f;
            if (time < quick) {
                if (IsReplayCatch(secondCatch)) {
                    const float together = 1.0f;
                    if (last.mStart - secondCatch.mStart <= together)
                        candidates.Add(REPLAY_CATCH_AND_THROW, 4,
                                       ScriptDispatchArguments(caught, secondCatch));
                    else
                        priority = 4;
                } else {
                    candidates.Add(REPLAY_FIELDS_BALL, 4, ScriptDispatchArguments(caught));
                }
            } else {
                priority = 4;
            }
        }
        TimelineEvent closestMiss =
            samples.FindPreviousEvent(PLAYEREVENT_CLOSEST_MISSED_CATCH, caught.mStart, 1);
        if (closestMiss.IsSet() && fn_80324D74(&closestMiss, 0) && !closestMiss.HasFlag(1))
            candidates.Add(REPLAY_CATCH, 4, ScriptDispatchArguments(closestMiss));
        if (outs == 3)
            priority = 6;
        if (excitingPlays > 1)
            priority = 5;
        if (excitingPlays > 0) {
            TimelineEvent play = samples.FindNextEvent(PLAYEREVENT_EXCITING_PLAY_AT_BASE, -1.0f, 1);
            ReplayReason reason = GetBaseReplay(play);
            candidates.Add(reason, 4, ScriptDispatchArguments(play));
        }
        if (samples.HasEvent(BATEVENT_BROKEN_BAT))
            candidates.Add(REPLAY_HIT, 6);
        if (mScene->mUnk700->mUnk3A4->mOffer.IsBunt()) {
            TimelineEvent play = lbl_805EBA10;
            if (runs > 0) {
                TimelineEvent score = samples.FindPreviousEvent(PLAYEREVENT_RUNNER_SCORES, 2000000.0f, 1);
                play = samples.FindPreviousEvent(PLAYEREVENT_RUNNER_ARRIVES_AT_HOME, score.mStart, 0);
            }
            if (!play.IsSet()) {
                const float close = 0.5f;
                if (closestPlay.mEnd < close)
                    play = closestPlay;
            }
            int playPriority = play.IsSet() ? 4 : 3;
            candidates.Add(REPLAY_HIT_AND_PLAY, playPriority, ScriptDispatchArguments(play));
        }
        if (outs == 2) {
            if (firstOut.mArgument2 == 1 && lastOut.mArgument2 == 0) {
                TimelineEvent first = samples.FindPreviousEvent(PLAYEREVENT_SUCCESSFUL_CATCH, firstOut.mStart, 0);
                TimelineEvent second = samples.FindPreviousEvent(PLAYEREVENT_SUCCESSFUL_CATCH, lastOut.mStart, 0);
                candidates.Add(REPLAY_DOUBLE_PLAY, 5, ScriptDispatchArguments(first, second));
            } else {
                priority = 5;
            }
        }
        if (samples.HasEvent(PLAYEREVENT_SACRIFICEFLY) && lastHome.IsSet())
            candidates.Add(REPLAY_SACRIFICE_FLY, 5, ScriptDispatchArguments(caught, lastHome));
        if (!homeRun.IsSet()) {
            if (!caught.IsSet() && samples.HasEvent(BALLEVENT_OVER_WALL))
                candidates.Add(REPLAY_OVER_WALL, 4);
            if (basesReached > 0 && outs == 0)
                candidates.Add(REPLAY_HIT, 2);
            if (runs > 0) {
                int runPriority = runs > 1 ? 4 : 3;
                candidates.Add(REPLAY_RUN_SCORES, runPriority, ScriptDispatchArguments(lastHome));
            } else {
                if (basesReached > 1)
                    priority = 3;
                if (basesReached > 2)
                    priority = 4;
            }
            if (longFly && caught.IsSet()) {
                const float longPlay = 3.0f;
                if (last.IsSet() && last.mStart - caught.mStart >= longPlay)
                    candidates.Add(REPLAY_PARTIAL_HIT, priority, ScriptDispatchArguments(caught, last));
                else
                    candidates.Add(REPLAY_CATCH, priority, ScriptDispatchArguments(caught));
            } else {
                if (!last.IsSet())
                    last.Set(BASEBALLEVENT_END_OF_PLAY, samples.GetLastFrame(1) * (1.0f / 60.0f), -1, -1,
                             0.0f, 0);
                candidates.Add(REPLAY_FULL_HIT, priority, ScriptDispatchArguments(last));
            }
        }
    }
    return candidates.Pick(lowestPriority);
}

// Whether a runner was put out within 0.6 seconds of the event.
bool cScriptManager::IsFollowedByOut(const TimelineEvent& event)
{
    const float window = 0.6f;
    TimelineEvent out = mScene->mSamples.FindNextEvent(UMPIREEVENT_RUNNEROUT, event.mStart, 0);
    if (out.IsSet() && out.mStart - event.mStart < window)
        return true;
    return false;
}

// Finds a runner's arrival at the base in the event within 0.6 seconds of it, or an empty record.
TimelineEvent cScriptManager::FindArrivalNear(const TimelineEvent& event)
{
    cTimelineSamples& samples = mScene->mSamples;
    const float window = 0.6f;
    int kind;
    switch (event.mArgument2) {
    case 0:
        kind = PLAYEREVENT_RUNNER_ARRIVES_AT_1ST;
        break;
    case 1:
        kind = PLAYEREVENT_RUNNER_ARRIVES_AT_2ND;
        break;
    case 2:
        kind = PLAYEREVENT_RUNNER_ARRIVES_AT_3RD;
        break;
    case 3:
        kind = PLAYEREVENT_RUNNER_ARRIVES_AT_HOME;
        break;
    default:
        return lbl_805EBA10;
    }
    TimelineEvent arrival = samples.FindNextEvent(kind, event.mStart - window, 1);
    if (arrival.IsSet() && arrival.mStart - event.mStart < window)
        return arrival;
    return lbl_805EBA10;
}

// Whether a catch is worth a replay: a hard one, one that puts a runner out, or one the runners
// tag up on.
bool cScriptManager::IsReplayCatch(const TimelineEvent& event)
{
    if (!event.IsSet())
        return false;
    if (event.HasFlag(4) || event.HasFlag(0x200) || event.HasFlag(8) || event.HasFlag(0x10) ||
        event.HasFlag(0x80))
        return true;
    if (FindArrivalNear(event).IsSet() || IsFollowedByOut(event))
        return true;
    if (!fn_80324D74(&event, 0) && !event.HasFlag(0x200))
        return false;
    cTimelineSamples& samples = mScene->mSamples;
    TimelineEvent caught = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
    if (event.mStart < caught.mStart)
        return true;
    if (samples.HasEvent(PLAYEREVENT_RUNNERADVANCE, event.mStart))
        return true;
    return false;
}

// Finds where a runner's run to the base in the event began: the runner's arrival at the base
// before it, or the start of the run.
TimelineEvent cScriptManager::FindRunStart(const TimelineEvent& event)
{
    cTimelineSamples& samples = mScene->mSamples;
    int start = TIMELINE_EVENT_NONE;
    switch ((ePlayerSlot)event.mArgument1) {
    case kSlotBatter:
        start = PLAYEREVENT_BATTER_STARTS_RUNNING;
        break;
    case kSlotRunnerFirst:
        start = PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING;
        break;
    case kSlotRunnerSecond:
        start = PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING;
        break;
    case kSlotRunnerThird:
        start = PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING;
        break;
    }
    int arrival = TIMELINE_EVENT_NONE;
    switch (event.mArgument2) {
    case 0:
        break;
    case 1:
        arrival = PLAYEREVENT_RUNNER_ARRIVES_AT_1ST;
        break;
    case 2:
        arrival = PLAYEREVENT_RUNNER_ARRIVES_AT_2ND;
        break;
    case 3:
        arrival = PLAYEREVENT_RUNNER_ARRIVES_AT_3RD;
        break;
    }
    TimelineEvent found = lbl_805EBA10;
    if (arrival != TIMELINE_EVENT_NONE) {
        found = samples.FindPreviousEvent(arrival, 2000000.0f, 1);
        while (found.IsSet() && found.mArgument1 != event.mArgument1)
            found = samples.FindPreviousEvent(arrival, found.mStart, 1);
    }
    if (found.IsSet())
        return found;
    if (start != TIMELINE_EVENT_NONE)
        return samples.FindNextEvent(start, -1.0f, 1);
    return lbl_805EBA10;
}

// The replay of a runner who reaches a base or is put out there.
ReplayReason cScriptManager::GetBaseReplay(const TimelineEvent& event)
{
    bool out = event.mKind == UMPIREEVENT_RUNNEROUT;
    switch (event.mArgument2) {
    case 3:
        return out ? REPLAY_OUT_AT_HOME : REPLAY_SAFE_AT_HOME;
    case 0:
        return out ? REPLAY_OUT_AT_1ST : REPLAY_SAFE_AT_1ST;
    case 1:
        if (!out)
            return REPLAY_SAFE_AT_2ND;
        // An out at second takes the fallback.
    default:
        return REPLAY_OUT_AT_2ND;
    case 2:
        return out ? REPLAY_OUT_AT_3RD : REPLAY_SAFE_AT_3RD;
    }
}

// The replay of a runner who steals a base or is caught at it.
ReplayReason cScriptManager::GetStealReplay(const TimelineEvent& event)
{
    bool safe = event.mKind == PLAYEREVENT_STOLENBASE;
    switch (event.mArgument2) {
    case 3:
        return safe ? REPLAY_STEALS_HOME : REPLAY_CAUGHT_STEALING_HOME;
    case 1:
        if (!safe)
            return REPLAY_CAUGHT_STEALING_2ND;
        // A steal of second takes the fallback.
    default:
        return REPLAY_STEALS_2ND;
    case 2:
        return safe ? REPLAY_STEALS_3RD : REPLAY_CAUGHT_STEALING_3RD;
    }
}

// Whether the batter bats left-handed.
int cScriptManager::IsBatterLeftHanded()
{
    return mScene->GetCurrentBatter()->SceneSlot4();
}

// Starts the replay of the last play in the first six minutes of recording. The last play of a game
// gets the longest one.
void cScriptManager::StartPlayReplay()
{
    if (mScene->GetLiveTime() <= 21600.0f) {
        int setting = mScene->mBackend->mSettings->mReplaySetting;
        if (mScene->mBackend->IsGameOver() && setting)
            setting = 4;
        StartReplay(setting);
    }
}

// Picks what to replay from the last play and starts its scripts.
void cScriptManager::StartReplay(int setting)
{
    ScriptDispatchRequest choice = PickReplay(setting);
    if (choice.mReason != REPLAY_NONE && !IsHomeRunReplay(choice.mReason)) {
        cScriptRequestList list;
        QueueReplay(choice, &list);
        mScene->GetLayerPlayback(1)->Append(list);
    }
}

// Queues a script of a replay and tells its listeners which replay it is.
void cScriptManager::QueueReplayScript(ScriptId id, cScriptRequestList* list, ScriptDispatchRequest request)
{
    StartQueuedScript(id, list, 0, request.mReason, 0, request.mArguments);
}

// Queues a further script of a replay whose reason the listeners have already.
void cScriptManager::QueueFollowUpScript(ScriptId id, cScriptRequestList* list, ScriptDispatchRequest request)
{
    StartQueuedScript(id, list, 0, 0, 0, request.mArguments);
}

// Queues the scripts of a replay between the wipes that open and close it.
void cScriptManager::QueueReplay(ScriptDispatchRequest choice, cScriptRequestList* list)
{
    list->AddTransitionIn();
    switch (choice.mReason) {
    case REPLAY_HIT_BY_PITCH:
        QueueReplayScript(SCRIPT_AR_HIT_BY_PITCH, list, choice);
        break;
    case REPLAY_HOMERUN:
    case REPLAY_OVER_WALL:
        QueueHomeRunReplay(list, choice);
        break;
    case REPLAY_HOMERUN_BATTER:
        QueueReplayScript(SCRIPT_AR_HOMERUN_BATTER, list, choice);
        break;
    case REPLAY_STRIKEOUT:
        QueueReplayScript(SCRIPT_AR_STRIKEOUT, list, choice);
        break;
    case REPLAY_BAD_SWING:
    case REPLAY_STRIKEOUT_BATTER:
        QueueBatterReplay(list, choice);
        break;
    case REPLAY_STRIKEOUT_PITCHER:
        QueueReplayScript(SCRIPT_AR_STRIKEOUT_PITCHER, list, choice);
        break;
    case REPLAY_STRIKE_HIGH_OR_LOW:
    case REPLAY_BALL_HIGH_OR_LOW:
        QueueHighOrLowReplay(list, choice);
        break;
    case REPLAY_STRIKE_CORNER:
    case REPLAY_BALL_CORNER:
        QueueReplayScript(SCRIPT_AR_END_AB_CORNER, list, choice);
        break;
    case REPLAY_PARTIAL_HIT:
        QueuePartialHitReplay(list, choice);
        break;
    case REPLAY_FULL_HIT:
        QueueFullHitReplay(list, choice);
        break;
    case REPLAY_SAFE_AT_1ST:
    case REPLAY_OUT_AT_1ST:
        QueueReplayScript(SCRIPT_AR_ARRIVE_AT_1ST, list, choice);
        break;
    case REPLAY_SAFE_AT_2ND:
    case REPLAY_OUT_AT_2ND:
        QueueReplayScript(SCRIPT_AR_ARRIVE_AT_2ND, list, choice);
        break;
    case REPLAY_SAFE_AT_3RD:
    case REPLAY_OUT_AT_3RD:
        QueueReplayScript(SCRIPT_AR_ARRIVE_AT_3RD, list, choice);
        break;
    case REPLAY_SAFE_AT_HOME:
    case REPLAY_OUT_AT_HOME:
        QueueReplayScript(SCRIPT_AR_ARRIVE_AT_HOME, list, choice);
        break;
    case REPLAY_HIT:
    case REPLAY_CHECKED_SWING:
        QueueReplayScript(SCRIPT_AR_HIT_ISO, list, choice);
        break;
    case REPLAY_SPECTACULAR_CATCH:
        QueueReplayScript(SCRIPT_AR_OUTFIELDER_BRIEF_SPOT, list, choice);
        break;
    case REPLAY_CATCH:
    case REPLAY_SLIDE:
        QueueCatchReplay(list, choice);
        break;
    case REPLAY_CUTOFF_OUT:
    case REPLAY_CUTOFF_PLAY:
        QueueCutoffReplay(list, choice);
        break;
    case REPLAY_CATCH_AND_THROW:
        QueueCatchAndThrowReplay(list, choice);
        break;
    case REPLAY_HARD_HIT_CAUGHT:
    case REPLAY_HARD_HIT_MISSED:
    case REPLAY_HITS_PITCHER:
    case REPLAY_FIELDS_BALL:
        QueueFieldingReplay(list, choice);
        break;
    case REPLAY_PITCHER_GETS_OUT:
        QueueReplayScript(SCRIPT_AR_P_GETS_BATTER_OUT, list, choice);
        break;
    case REPLAY_STEALS_HOME:
    case REPLAY_CAUGHT_STEALING_HOME:
        QueueReplayScript(SCRIPT_AR_ADVANCE_3RD_TO_HOME, list, choice);
        break;
    case REPLAY_STEALS_3RD:
    case REPLAY_CAUGHT_STEALING_3RD:
        QueueReplayScript(SCRIPT_AR_ADVANCE_2ND_TO_3RD, list, choice);
        break;
    case REPLAY_STEALS_2ND:
    case REPLAY_CAUGHT_STEALING_2ND:
        QueueReplayScript(SCRIPT_AR_ADVANCE_1ST_TO_2ND, list, choice);
        break;
    case REPLAY_HOME_PLATE_COLLISION:
        QueueReplayScript(SCRIPT_AR_HOME_PLATE_COLLISION, list, choice);
        break;
    case REPLAY_WILD_PITCH:
        QueueReplayScript(SCRIPT_AR_WILD_PITCH, list, choice);
        break;
    case REPLAY_SACRIFICE_FLY:
        QueueSacrificeFlyReplay(list, choice);
        break;
    case REPLAY_RUN_SCORES:
    case REPLAY_HIT_AND_PLAY:
        QueueHitAndPlayReplay(list, choice);
        break;
    case REPLAY_DOUBLE_PLAY:
        QueueReplayScript(SCRIPT_AR_DOUBLE_PLAY, list, choice);
        break;
    }
    list->AddTransitionOut();
}

// Ends a game won in its last at-bat: the batter crosses the plate, then both dugouts take it in.
void cScriptManager::StartWalkOff()
{
    if (MEM_largestunused(0) <= 0x1B7FF)
        return;
    int intensity = GetEndingIntensity();
    ShowDebugText(4.0f, 0.4f, 0.4f, "End of game intensity %d", intensity + 1);
    if (intensity == 3)
        return;
    bool first = false;
    switch (intensity) {
    case 0:
    case 1:
        first = true;
        break;
    case 2:
        first = false;
        break;
    case 3:
        break;
    }
    cScriptRequestList list;
    if (first)
        StartQueuedScript(SCRIPT_HOMERUN_WALKOFF_LEVEL1, &list, 1, 4, 0);
    else
        StartQueuedScript(SCRIPT_HOMERUN_WALKOFF_LEVEL2, &list, 1, 4, 0);
    StartQueuedScript(SCRIPT_EOG_DUGOUT_UPSET_INT1, &list, 1, 21, 1);
    StartQueuedScript(SCRIPT_EOG_PITCHER_UPSET01, &list, 1, 4, 1);
    mScene->GetLayerPlayback(1)->Append(list);
    mWalkOffShown = 1;
}

// Shows the batter cross the plate after a home run. Five sluggers have scenes of their own, and so
// have the Red Sox when the home run ties the game or puts them ahead by one; anyone else gets one
// now and then.
void cScriptManager::StartPlateCross()
{
    cTimelineSamples& samples = mScene->mSamples;
    mWalkOffShown = 0;
    if (!fn_80326C20(&samples))
        return;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    TimelineEvent homeRun = samples.FindNextEvent(BALLEVENT_HOMERUN, -1.0f, 1);
    if (!homeRun.IsSet())
        return;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return;
    cBackend* game = mScene->mBackend;
    if (game->IsGameOver() == 1) {
        StartWalkOff();
    } else {
        cScriptRequestList list;
        ScriptId script = SCRIPT_HOMERUN_GENERIC_PLATE_CROSS;
        int side = batter->mInt708;
        cInGameTeam* team = game->GetTeam(side);
        int score = game->mGame.GetState()->GetTeam(side)->GetRuns();
        int otherScore = game->mGame.GetState()->GetTeam(!side)->GetRuns();
        if (team->mRecord.mKey == 0xB87DA69 && (score == otherScore || score == otherScore + 1))
            script = SCRIPT_HOMERUN_REDSOX_PLATE_CROSS;
        switch (batter->cPlayerRatings::Get(PLAYERATTRIB_AUDIOID)) {
        case 0x340:
            script = SCRIPT_HOMERUN_SOSA_PLATE_CROSS;
            break;
        case 0x153:
            script = SCRIPT_HOMERUN_GUERRERO_PLATE_CROSS;
            break;
        case 0x2D4:
            script = SCRIPT_HOMERUN_RAMIREZ_PLATE_CROSS;
            break;
        case 0x294:
            script = SCRIPT_HOMERUN_ORTIZ_PLATE_CROSS;
            break;
        case 0x4D7:
            script = SCRIPT_HOMERUN_PUJOLS_PLATE_CROSS;
            break;
        }
        bool show = true;
        if (script == SCRIPT_HOMERUN_GENERIC_PLATE_CROSS)
            show = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 2760) >= 0.85f;
        if (show) {
            StartQueuedScript(script, &list, 1, 0, 0);
            mScene->GetLayerPlayback(1)->Append(list);
        }
    }
}

// Picks the script of a happy dugout. A close game late on gets a bigger one.
int cScriptManager::SelectHappyDugoutScript()
{
    int tier = GetCloseGameTier();
    if (tier > 2)
        return SCRIPT_EOG_DUGOUT_HAPPY_INT3;
    if (tier == 2)
        return SCRIPT_EOG_DUGOUT_HAPPY_INT2;
    return SCRIPT_EOG_DUGOUT_HAPPY_INT1;
}

// Picks the script of an upset dugout. A close game late on gets a bigger one.
int cScriptManager::SelectUpsetDugoutScript()
{
    int tier = GetCloseGameTier();
    if (tier > 2)
        return SCRIPT_EOG_DUGOUT_UPSET_INT3;
    if (tier == 2)
        return SCRIPT_EOG_DUGOUT_UPSET_INT2;
    return SCRIPT_EOG_DUGOUT_UPSET_INT1;
}

// How close the game is late on: 3 from the ninth inning and 2 from the seventh with the teams a
// run apart, else 1.
int cScriptManager::GetCloseGameTier()
{
    int inning = mScene->mBackend->mGame.GetState()->mState.mInning;
    int lead = abs(mScene->mBackend->mGame.GetState()->mTeams[0].GetRuns() -
                   mScene->mBackend->mGame.GetState()->mTeams[1].GetRuns());
    if (inning > 7 && lead <= 1)
        return 3;
    if (inning > 5 && lead <= 1)
        return 2;
    return 1;
}

// Sorts the moment of the game for the tables of script chances: by thirds of a game, 0 to 2 with
// the teams more than three runs apart and 3 to 5 closer than that.
int cScriptManager::GetGameStage()
{
    int inning = mScene->mBackend->mGame.GetState()->mState.mInning;
    int third = inning / 3;
    int lead = abs(mScene->mBackend->mGame.GetState()->mTeams[0].GetRuns() -
                   mScene->mBackend->mGame.GetState()->mTeams[1].GetRuns());
    if (lead <= 3) {
        switch (third) {
        case 0:
            return 3;
        case 1:
            return 4;
        case 2:
        default:
            return 5;
        }
    }
    switch (third) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
    default:
        return 2;
    }
}

// Shows a dugout take in the play, more often the more the play and the state of the game call for
// it: the happy one, or the upset one or the manager on the other side.
void cScriptManager::StartPlayReaction()
{
    cBackend* game = mScene->mBackend;
    cTimelineSamples& samples = mScene->mSamples;
    if (game->IsGameOver() == 1 || game->IsHalfInningOver() == 1 || !fn_80326C20(&samples))
        return;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    bool homeRun = samples.HasEvent(BALLEVENT_HOMERUN);
    int outs = samples.CountNextEvents(UMPIREEVENT_RUNNEROUT, -1.0f, 1);
    int runs = samples.CountNextEvents(PLAYEREVENT_RUNNER_SCORES, -1.0f, 1);
    bool strikeout = samples.HasEvent(BALLEVENT_STRIKEOUT);
    bool pickedOff = samples.HasEvent(PLAYEREVENT_PICKEDOFFRUNNER);
    bool caughtStealing = samples.HasEvent(PLAYEREVENT_CAUGHTSTEALING);
    bool spectacular = samples.HasEvent(PLAYEREVENT_SPECTACULAR_CATCH);
    if (outs > 0 && runs > 0)
        return;
    int happy = SelectHappyDugoutScript();
    int upset = SelectUpsetDugoutScript();
    int batting = mScene->mBackend->mGame.GetState()->mState.GetBattingSide();
    int fielding = mScene->mBackend->mGame.GetState()->mState.GetFieldingSide();
    float showRoll = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 2933);
    float sideRoll = mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 2934);
    int play = -1;
    if (homeRun)
        play = 0;
    if (runs > 1)
        play = 1;
    if (spectacular)
        play = 2;
    if (strikeout)
        play = 3;
    if (outs > 1)
        play = 4;
    if (outs > 2)
        play = 5;
    if (pickedOff || caughtStealing)
        play = 6;
    if (play != -1) {
        cScriptRequestList list;
        int stage = GetGameStage();
        const float chances[7][6] = {
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.25f, 0.3f },
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.25f, 0.3f },
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.15f, 0.25f },
            { 0.0f, 0.0f, 0.1f, 0.0f, 0.05f, 0.15f },
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.15f, 0.25f },
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.25f, 0.3f },
            { 0.0f, 0.0f, 0.25f, 0.0f, 0.15f, 0.25f }
        };
        float chance = chances[play][stage];
        int side = play <= 1 ? batting : fielding;
        int otherSide = !side;
        if (showRoll < chance) {
            int script;
            int reason;
            if (sideRoll < 0.6f) {
                script = happy;
                reason = 20;
            } else {
                side = otherSide;
                if (side == fielding && sideRoll < 0.8f) {
                    script = SCRIPT_DUGOUT_MANAGER;
                    reason = 26;
                } else {
                    script = upset;
                    reason = 21;
                }
            }
            StartQueuedScript((ScriptId)script, &list, 1, reason, side);
            if (!list.IsEmpty())
                mScene->GetLayerPlayback(1)->Append(list);
        }
    }
}

// Shows the pitchers a side has warming up.
void cScriptManager::StartBullpenScript(int side)
{
    if (side != 0 && side != 1)
        return;
    int pitchers = mScene->mUnk700->mBullpenAI->CountPitchers(side);
    cScriptRequestList list;
    if (side == 1) {
        if (pitchers == 1)
            StartQueuedScript(SCRIPT_BULLPEN_AWAY_1_PITCHER, &list, 1, 11, 0);
        else
            StartQueuedScript(SCRIPT_BULLPEN_AWAY_2_PITCHER, &list, 1, 11, 0);
    } else {
        if (pitchers == 1)
            StartQueuedScript(SCRIPT_BULLPEN_HOME_1_PITCHER, &list, 1, 12, 0);
        else
            StartQueuedScript(SCRIPT_BULLPEN_HOME_2_PITCHER, &list, 1, 12, 0);
    }
    mScene->GetLayerPlayback(1)->Append(list);
}

// Shows a bullpen that has started to warm up, after a ball in play that didn't end the inning.
void cScriptManager::StartBullpenScripts()
{
    if (mScene->mBackend->IsGameOver())
        return;
    TimelineEvent* events;
    int count;
    cTimelineSamples& samples = mScene->mSamples;
    samples.GetEvents(&events, &count);
    if (!samples.HasEvent(BALLEVENT_HIT))
        return;
    if (mScene->mBackend->mGame.GetState()->mState.mOuts == 3)
        return;
    if (mBullpenStarted[1]) {
        mBullpenStarted[1] = 0;
        if (mScene->mUnk700->mBullpenAI->HasPitcher(1))
            StartBullpenScript(1);
    } else if (mBullpenStarted[0]) {
        mBullpenStarted[0] = 0;
        if (mScene->mUnk700->mBullpenAI->HasPitcher(0))
            StartBullpenScript(0);
    }
}

// Forgets which scenes of the batter on deck this half-inning had.
void cScriptManager::ClearOnDeckScenes()
{
    for (int i = 0; i < 7; ++i)
        mOnDeckSceneShown[i] = 0;
    mOnDeckSceneCount = 0;
}

// Whether a player has had a scene of the batter on deck in this game.
int* cScriptManager::GetOnDeckShown(int scene, int rosterIndex)
{
    return &mOnDeckShown[scene][rosterIndex];
}

// Picks what to show of the batter on deck in a close game, two times a half-inning at the most:
// that they bat as the tying or the winning run, or how they have done today.
void cScriptManager::PickOnDeckScene()
{
    mOnDeckScene = -1;
    if (mOnDeckSceneCount > 1)
        return;
    int lead = abs(mScene->mBackend->mGame.GetState()->mTeams[0].GetRuns() -
                   mScene->mBackend->mGame.GetState()->mTeams[1].GetRuns());
    if (lead > 4)
        return;
    cTPScene* scene = mScene;
    cBackend* game = scene->mBackend;
    int batting = game->GetBattingSide();
    int fielding = game->GetFieldingSide();
    int runs = game->mGame.GetState()->GetTeam(batting)->GetRuns() -
               game->mGame.GetState()->GetTeam(fielding)->GetRuns();
    ++runs;
    bool onFirst = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool onSecond = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool onThird = scene->GetPlayer(kSlotRunnerThird) != 0;
    if (onFirst)
        ++runs;
    if (onSecond)
        ++runs;
    if (onThird)
        ++runs;
    ++runs;
    cInGameTeam* team = game->mGame.GetState()->GetTeam(batting);
    int onDeckID = team->GetBatter(team->GetUpcomingBatter(1));
    int onDeck = team->FindRosterIndex(onDeckID, 1);
    int batter = team->mLineup.mOrder.mValues[team->mLineup.mOrder.mPosition];
    int hand = mScene->GetPlayer(kSlotPitcher)->IsRightHanded();
    int onDeckRating = team->GetHandRating(0, onDeck, hand) + team->GetHandRating(1, onDeck, hand);
    int batterRating = team->GetHandRating(0, batter, hand) + team->GetHandRating(1, batter, hand);
    int atBats = (int)team->GetBattingSplitAverage(BATTING_AT_BATS, onDeck, ALL_STAT_SPLITS, STATS_THIS_GAME);
    int hits = (int)team->GetBattingSplitAverage(BATTING_HITS, onDeck, ALL_STAT_SPLITS, STATS_THIS_GAME);
    float average = team->GetBattingSplitAverage(BATTING_AVERAGE, onDeck, ALL_STAT_SPLITS, STATS_THIS_GAME);
    const float hot = 0.75f;
    int fits[7];
    for (int i = 0; i < 7; ++i)
        fits[i] = 0;
    if (runs == 0)
        fits[0] = 1;
    if (runs == 1)
        fits[1] = 1;
    if (onDeckRating > 159 && onDeckRating - batterRating > 19)
        fits[2] = 1;
    if (onDeckRating <= -120)
        fits[2] = 1;
    if (team->IsPlayerPitcher(onDeckID))
        fits[4] = 1;
    if (atBats > 3) {
        if (average >= hot)
            fits[5] = 1;
        if (hits == 0 && atBats > 4)
            fits[6] = 1;
    }
    for (int scene = 0; scene < 7; ++scene) {
        if (mOnDeckSceneShown[scene])
            fits[scene] = 0;
        switch (scene) {
        case 2:
        case 3:
        case 4:
            if (*GetOnDeckShown(scene, onDeck))
                fits[scene] = 0;
            break;
        }
    }
    for (int i = 0; i < 7; ++i) {
        if (fits[i]) {
            mOnDeckScene = i;
            break;
        }
    }
    if (mOnDeckScene != -1) {
        int stage = GetGameStage();
        const float chances[7][6] = {
            { 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.5f },
            { 0.0f, 0.0f, 0.7f, 0.0f, 0.0f, 0.6f },
            { 0.0f, 0.0f, 0.3f, 0.0f, 0.4f, 0.45f },
            { 0.0f, 0.0f, 0.1f, 0.0f, 0.3f, 0.4f },
            { 0.0f, 0.0f, 0.4f, 0.0f, 0.3f, 0.4f },
            { 0.0f, 0.0f, 0.75f, 0.0f, 0.5f, 0.75f },
            { 0.0f, 0.0f, 0.5f, 0.0f, 0.25f, 0.5f }
        };
        float chance = chances[mOnDeckScene][stage];
        if (mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 3358) > chance)
            mOnDeckScene = -1;
    }
}

// Shows the batter on deck after a ball in play, when a scene was picked for them.
bool cScriptManager::StartOnDeckBatter()
{
    if (mNewBatter || mOnDeckScene == -1 || mScene->mBackend->IsGameOver())
        return false;
    TimelineEvent* events;
    int count;
    cTimelineSamples& samples = mScene->mSamples;
    samples.GetEvents(&events, &count);
    if (!samples.HasEvent(BALLEVENT_HIT))
        return false;
    cScriptRequestList list;
    int reasons[7] = { 13, 14, 15, 16, 17, 18, 19 };
    StartQueuedScript(SCRIPT_ON_DECK_BATTER, &list, 0, reasons[mOnDeckScene], 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows the batter's walk to first base.
void cScriptManager::StartWalk()
{
    mWalkTime = -1.0f;
    cScriptRequestList list;
    list.Clear();
    if (mScene->mUnk700->mUmpireAI->GetBlownCall())
        mScene->SimulateToEndOfPlay();
    else
        list.Add("walk_live", 0, 0, 0, 0, kNoArguments, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    if (mScene->GetLayerPlayback(1)->mDisabled)
        mScene->SimulateToEndOfPlay();
}

// Allows a scene cue while neither of the two playback layers is active.
bool cScriptManager::AreScenePlaybackLayersIdle()
{
    if (mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() ||
        mScene->GetLayerPlayback(cSceneBase::kInsetLayer)->GetPlaybackActive())
        return false;
    return true;
}

// Runs the same two-layer gate for the scene's cue 8.
bool cScriptManager::AreScenePlaybackLayersIdleForCue8()
{
    if (mScene->GetLayerPlayback(cSceneBase::kMainLayer)->GetPlaybackActive() ||
        mScene->GetLayerPlayback(cSceneBase::kInsetLayer)->GetPlaybackActive())
        return false;
    return true;
}

// Shows the new runner on each base that has one.
bool cScriptManager::StartPinchRunners()
{
    bool queued = false;
    if (StartPinchRunnerFirst())
        queued = true;
    if (StartPinchRunnerSecond())
        queued = true;
    if (StartPinchRunnerThird())
        queued = true;
    return queued;
}

// Shows a new runner at first base.
bool cScriptManager::StartPinchRunnerFirst()
{
    if (!mNewRunner[0])
        return false;
    cScriptRequestList list;
    StartQueuedScript(SCRIPT_PINCH_RUNNER_FIRST, &list, 1, 38, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows a new runner at second base.
bool cScriptManager::StartPinchRunnerSecond()
{
    if (!mNewRunner[1])
        return false;
    cScriptRequestList list;
    StartQueuedScript(SCRIPT_PINCH_RUNNER_SECOND, &list, 1, 39, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows a new runner at third base.
bool cScriptManager::StartPinchRunnerThird()
{
    if (!mNewRunner[2])
        return false;
    cScriptRequestList list;
    StartQueuedScript(SCRIPT_PINCH_RUNNER_THIRD, &list, 1, 40, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows a new batter's walk to the plate.
bool cScriptManager::StartBatterIntro()
{
    if (!mNewBatter || mSkipBatterIntro)
        return false;
    cScriptRequestList list;
    list.Clear();
    bool practice = false;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->cPlayerRatings::Get(33) &&
        mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 3577) < 0.7f)
        practice = true;
    if (practice)
        StartQueuedScript(SCRIPT_BATTERINTRO_PRACTICE, &list, 1, 1, 0);
    else
        StartQueuedScript(SCRIPT_BATTERINTRO, &list, 1, 1, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows a new pitcher take the mound, with the manager's walk there first when there is time.
bool cScriptManager::StartPitcherChange()
{
    if (!mNewPitcher)
        return false;
    cScriptRequestList list;
    list.Clear();
    bool withManager = mScene->mUnk700->mBenchAI->mEnabled && mManagerChangesPitcher;
    if (withManager) {
        cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
        int side = pitcher->mInt708;
        int leftHanded = pitcher->Unk80256A90();
        ScriptId script;
        if (mScene->mStadium->IsDugoutAtThirdBase(side))
            script = leftHanded ? SCRIPT_PITCHERSUB_MGR_THIRD_LEFT : SCRIPT_PITCHERSUB_MGR_THIRD_RIGHT;
        else
            script = leftHanded ? SCRIPT_PITCHERSUB_MGR_FIRST_LEFT : SCRIPT_PITCHERSUB_MGR_FIRST_RIGHT;
        StartQueuedScript(script, &list, 1, 41, side);
    }
    StartQueuedScript(SCRIPT_PITCHERSUB_PITCHER_TO_MOUND, &list, 1, withManager ? 0 : 41, 0);
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Shows the coach's visit to the mound and how the pitcher takes it.
bool cScriptManager::StartMoundVisit()
{
    if (!mMoundVisit)
        return false;
    cScriptRequestList list;
    list.Clear();
    int side = mScene->mBackend->mGame.GetState()->mState.GetFieldingSide();
    switch (mMoundVisitReaction) {
    case 0:
        StartQueuedScript(SCRIPT_MOUNDVISIT_POS_REACTION, &list, 1, 29, side);
        break;
    case 1:
        StartQueuedScript(SCRIPT_MOUNDVISIT_NEG_REACTION, &list, 1, 30, side);
        break;
    case 2:
        StartQueuedScript(SCRIPT_MOUNDVISIT_NO_REACTION, &list, 1, 28, side);
        break;
    }
    mScene->GetLayerPlayback(1)->Append(list);
    return true;
}

// Brings a manager out to argue with the umpire. The scripts of a side with a controller start at
// once.
bool cScriptManager::StartArgument()
{
    if (!mArgument)
        return false;
    cScriptRequestList list;
    list.Clear();
    if (mScene->mStadium->IsDugoutAtThirdBase(mArgumentSide))
        StartQueuedScript(SCRIPT_MGR_ARGUMENT_WALKUP_THIRD, &list, 1, 31, mArgumentSide);
    else
        StartQueuedScript(SCRIPT_MGR_ARGUMENT_WALKUP_FIRST, &list, 1, 31, mArgumentSide);
    if (mScene->GetControllerSlot(mArgumentSide) == -1)
        mScene->GetLayerPlayback(1)->Append(list);
    else
        mScene->GetLayerPlayback(1)->Prepend(list);
    return true;
}

// Ends the replays and starts recording the next play.
void cScriptManager::StartRecordingPlay()
{
    cTimelineSamples& samples = mScene->mSamples;
    mReplayShown = 0;
    cPresentationView* view = mScene->GetLayer(cSceneBase::kJumboLayer);
    if (view)
        view->mPlayback->StopAll();
    fn_80327214(&samples);
}

// These scene modes don't start a script for this event.
void cScriptManager::IgnoreScriptEvent(int, cGameEvent*)
{
}

// Records what a batting practice raises for its replays and readies the next batter.
void cScriptManager::RouteAlternateScriptEvent(int id, cGameEvent*)
{
    cTPScene* scene = mScene;
    cTimelineSamples& samples = scene->mSamples;
    float now = scene->GetLiveTime();
    switch (id) {
    case ANIMEVENT_STARTSWING:
    case BALLEVENT_PITCH_RELEASED:
    case BALLEVENT_CHECKSWINGCONTACT:
    case PLAYEREVENT_CHECKSWING:
        samples.Append(id, now, -1, -1, 0.0f, 0);
        break;
    case PLAYEREVENT_PITCH_INITIATED:
        StartRecordingPlay();
        samples.Append(id, now, -1, -1, 0.0f, 0);
        break;
    case BASEBALLEVENT_END_OF_PLAY:
        samples.ActivateSecondaryBuffer();
        break;
    case PLAYEREVENT_NEW_BATTER:
        mNewBatter = 1;
        PickOnDeckScene();
        break;
    case BALLEVENT_HIT: {
        float time = scene->mUnk700->mUnk3A4->mSwing.mContactTime - 1.0f / 60.0f;
        samples.Append(id, time, -1, -1, 0.0f, 0);
        break;
    }
    }
}

// Chooses the event route for the scene mode.
void cScriptManager::OnEvent(int event, cGameEvent* payload, int)
{
    switch (mScene->mMode) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
    case 10:
    case 11:
        IgnoreScriptEvent(event, payload);
        break;
    case 6:
    case 7:
        RouteAlternateScriptEvent(event, payload);
        break;
    case 0:
    default:
        RouteDefaultScriptEvent(event, payload);
        break;
    }
}

// Records what a game raises for its replays, and notes what the scripts between pitches are to
// show.
void cScriptManager::RouteDefaultScriptEvent(int id, cGameEvent* event)
{
    cTPScene* scene = mScene;
    cTimelineSamples& samples = scene->mSamples;
    float now = scene->GetLiveTime();
    switch (id) {
    case ANIMEVENT_SWING_SWEETSPOT:
    case ANIMEVENT_SWING_COMPLETE:
    case ANIMEVENT_STARTSWING:
    case ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION:
    case UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS:
    case BALLEVENT_STRIKEOUT:
    case BALLEVENT_CHECKSWINGCONTACT:
    case BALLEVENT_FOUL:
    case BALLEVENT_PITCH_WILD:
    case BALLEVENT_PITCH_PASSEDBALL:
    case BALLEVENT_PITCH_INDIRT:
    case BALLEVENT_PITCH_INDIRT_WILD:
    case BATEVENT_BROKEN_BAT:
    case PLAYEREVENT_CHECKSWING:
    case PLAYEREVENT_RUNNER_SCORES:
    case PLAYEREVENT_STEAL_PLAY_STARTED:
    case PLAYEREVENT_STATISTIC_ERROR:
    case PLAYEREVENT_HIT_BY_PITCH:
    case PLAYEREVENT_HOMEPLATECOLLISION:
        samples.Append(id, now, -1, -1, 0.0f, 0);
        break;
    case BALLEVENT_STRIKE:
    case BALLEVENT_BALL:
        OnPitchCalled(id, now);
        break;
    case PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY:
        OnSlide(GAME_EVENT(cSlideEvent, event, id), now);
        break;
    case PLAYEREVENT_BATTER_MISEXECUTE_SWING:
        OnSwingMisexecuted(GAME_EVENT(cBatterMisexecuteSwingEvent, event, id), now);
        break;
    case PLAYEREVENT_HIT_BY_BALL:
        samples.Append(id, now, GAME_EVENT(cHitByBallEvent, event, id)->mPlayer->mSlot,
                       -1, 0.0f, 0);
        break;
    case BALLEVENT_FOUL_TEXTONLY:
        mFoulReplayTime = scene->GetLiveTime() + 2.0f;
        break;
    case PLAYEREVENT_PITCH_SELECTED: {
        cPresentationView* view = scene->GetLayer(cSceneBase::kJumboLayer);
        if (view)
            view->mPlayback->StopAll();
        break;
    }
    case PLAYEREVENT_BATTER_CHARGES_MOUND:
        samples.Append(id, now, -1, -1, 0.0f, 0);
        StopScenePlayback();
        break;
    case PLAYEREVENT_SACRIFICEHIT:
        OnSacrifice(GAME_EVENT(cSacrificeHitEvent, event, id), now);
        break;
    case SCRIPTEVENT_SCRIPTSTART:
        OnScriptStart(GAME_EVENT(cScriptStartEvent, event, id));
        break;
    case BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY:
        StartRecordingPlay();
        break;
    case PLAYEREVENT_PITCH_INITIATED:
        StartRecordingPlay();
        samples.Append(id, now, -1, -1, 0.0f, 0);
        break;
    case BALLEVENT_PITCH_RELEASED:
        OnPitchReleased(GAME_EVENT(cPitchReleasedEvent, event, id), now);
        break;
    case PLAYEREVENT_EJECTION:
        OnEjection(GAME_EVENT(cEjectionEvent, event, id), now);
        break;
    case PLAYEREVENT_PICK_OFF_THROW:
        StartRecordingPlay();
        samples.Append(id, now, -1, -1, 0.0f, 0);
        break;
    case UMPIREEVENT_WALK:
        samples.Append(id, now, -1, -1, 0.0f, 0);
        OnWalk(GAME_EVENT(cWalkEvent, event, id), now);
        break;
    case PLAYEREVENT_STEAL_THROW:
        OnStealThrow(GAME_EVENT(cStealThrowEvent, event, id), now);
        break;
    case PLAYEREVENT_STOLENBASE:
        OnStolenBase(GAME_EVENT(cStolenBaseEvent, event, id), now);
        break;
    case BALLEVENT_OVER_WALL:
        samples.Append(id, now, -1, -1, 0.0f, 0);
        if (GAME_EVENT(cOverWallEvent, event, id)->mRuling == cOverWallEvent::RULING_HOME_RUN) {
            samples.Append(BALLEVENT_HOMERUN, now, -1, -1, 0.0f, 0);
            lbl_8061E978->GetJumbotronPicture()->Start(0);
            mHomeRunTime = scene->GetLiveTime() + 2.0f;
        }
        break;
    case PLAYEREVENT_RUNNERADVANCE:
        OnRunnerAdvance(GAME_EVENT(cRunnerAdvanceEvent, event, id), now);
        break;
    case BASEBALLEVENT_END_OF_PLAY:
        samples.ActivateSecondaryBuffer();
        break;
    case UMPIREEVENT_RUNNEROUT:
        OnRunnerOut(GAME_EVENT(cRunnerOutEvent, event, id), now);
        break;
    case PLAYEREVENT_NEW_BATTER:
        mNewBatter = 1;
        PickOnDeckScene();
        break;
    case TEAMEVENT_PLAYER_SUBSTITUTION:
        OnSubstitution(GAME_EVENT(cPlayerSubstitutionEvent, event, id));
        break;
    case BALLEVENT_HIT: {
        float time = scene->mUnk700->mUnk3A4->mSwing.mContactTime - 1.0f / 60.0f;
        samples.Append(id, time, -1, -1, 0.0f, 0);
        break;
    }
    case PLAYEREVENT_CAUGHT:
        OnCaught(GAME_EVENT(cCaughtEvent, event, id), now);
        break;
    case PLAYEREVENT_DROPPED_BALL:
        OnDroppedBall(GAME_EVENT(cDroppedBallEvent, event, id), now);
        break;
    case PLAYEREVENT_THROW:
        OnThrow(GAME_EVENT(cThrowEvent, event, id), now);
        break;
    case PLAYEREVENT_RUNNER_REACHED_BASE:
        OnRunnerReachedBase(GAME_EVENT(cRunnerReachedBaseEvent, event, id), now);
        break;
    case TEAMEVENT_BULLPENPLAYERCHANGE: {
        cPlayer* pitcher = GAME_EVENT(cBullpenPlayerChangeEvent, event, id)->mPitcher;
        if (pitcher) {
            int side = pitcher->mInt708;
            if (mScene->IsManagedByCPU(side) && !pitcher->mIntB74) {
                pitcher->mIntB74 = 1;
                if (side == 0)
                    mBullpenStarted[0] = 1;
                else
                    mBullpenStarted[1] = 1;
            }
        }
        break;
    }
    case TEAMEVENT_MOUND_VISIT: {
        cMoundVisitEvent* visit = GAME_EVENT(cMoundVisitEvent, event, TEAMEVENT_MOUND_VISIT);
        mMoundVisit = 1;
        mSkipBatterIntro = visit->mByPlayer;
        mMoundVisitReaction = visit->mResult;
        break;
    }
    case TEAMEVENT_MANAGER_APPROACHES_UMP: {
        cManagerApproachesUmpEvent* approach = GAME_EVENT(cManagerApproachesUmpEvent, event, id);
        mArgument = 1;
        mArgumentSide = approach->mSide;
        mArgumentBase = approach->GetCall().mArgument2;
        if (approach->mByCPU)
            StartArgument();
        break;
    }
    }
}

// Drops what a script that starts was asked to show, so that it isn't shown again.
void cScriptManager::OnScriptStart(cScriptStartEvent* event)
{
    if (!event)
        return;
    int onDeckScene = -1;
    switch (event->mReason) {
    case 38:
        mNewRunner[0] = 0;
        break;
    case 39:
        mNewRunner[1] = 0;
        break;
    case 40:
        mNewRunner[2] = 0;
        break;
    case 1:
        mNewBatter = 0;
        break;
    case 13:
        onDeckScene = 0;
        break;
    case 14:
        onDeckScene = 1;
        break;
    case 15:
        onDeckScene = 2;
        break;
    case 16:
        onDeckScene = 3;
        break;
    case 17:
        onDeckScene = 4;
        break;
    case 18:
        onDeckScene = 5;
        break;
    case 19:
        onDeckScene = 6;
        break;
    case 41:
        mNewPitcher = 0;
        mManagerChangesPitcher = 0;
        break;
    case 28:
    case 29:
    case 30:
        mMoundVisit = 0;
        mSkipBatterIntro = 0;
        break;
    case 31:
        mScene->mUnk700->BeginArguing();
        mArgument = 0;
        break;
    case 35:
    case 36:
    case 37:
        mScene->mUnk700->mBenchAI->ReplaceManager(event->mTeam);
        break;
    }
    if (onDeckScene != -1) {
        cInGameTeam* team = &mScene->mBackend->mGame.GetState()
                                 ->mTeams[mScene->mBackend->mGame.GetState()->mState.GetBattingSide()];
        int onDeck = team->FindRosterIndex(team->GetBatter(team->GetUpcomingBatter(1)), 1);
        *GetOnDeckShown(onDeckScene, onDeck) = 1;
        mOnDeckSceneShown[onDeckScene] = 1;
        mOnDeckScene = -1;
        ++mOnDeckSceneCount;
    }
}

// Stops the script demo and goes back to its first script.
void cScriptManager::StopDemo()
{
    mDemo.Reset();
    gScriptDemoLoopOn = false;
    gScriptDemoUnk0 = -1;
    gScriptDemoUnk4 = 0;
}

// Would log what the script demo plays. The game leaves it empty.
void cScriptManager::LogDemo(const char*)
{
}

// Plays the next script of the demo a second after the last one has ended, and writes a line about
// each to the demo's log. The scripts use the park the game is played in.
void cScriptManager::UpdateDemo()
{
    if (!gScriptDemoLoopOn && mDemo.mActive)
        StopDemo();
    if (!gScriptDemoLoopOn)
        return;
    if (!mDemo.mActive) {
        mDemo.Reset();
        mDemo.mActive = 1;
        char fileName[50];
        sprintf(fileName, "script_demo_loop_stadium_%02d.csv", mScene->mBackend->mConditions->mStadium);
        gScriptDemoUnk4 = 0;
        // EA's buffer is too short: the line needs 62 bytes.
        char header[50];
        strcpy(header, "SCRIPT NAME, SCRIPT NUMBER, LAUNCH NUMBER, DUGOUT, DMA USAGE\n");
        LogDemo(header);
    }
    if (mDemo.mWaiting) {
        if (!mScene->GetLayerPlayback(1)->GetPlaybackActive()) {
            mDemo.mWaiting = 0;
            mDemo.mNextFrame = mScene->mFrameCount + 60;
            char usage[50];
            sprintf(usage, "%d\n", gScriptDemoDmaUsage);
            LogDemo(usage);
            if (mDemo.mScript >= SCRIPT_COUNT)
                StopDemo();
        }
    } else if (mScene->mFrameCount > mDemo.mNextFrame) {
        cScriptRequestList list;
        list.AddById((ScriptId)mDemo.mScript, mDemo.mVariant + 1, 1, 0, mDemo.mSide, kNoArguments, 0);
        mScene->GetLayerPlayback(1)->Append(list);
        ShowDebugText(4.0f, 0.25f, 0.25f, list.mRequests[0].mName);
        ShowDebugText(4.0f, 0.25f, 0.28f, "Cam %d", mDemo.mCamera);
        lbl_80621518 = 1;
        gOverRideCameraSelection = true;
        gCameraSelection = mDemo.mCamera + 1;
        char dugout[50];
        if (mDemo.mSide == 0)
            strcpy(dugout, "home");
        else
            strcpy(dugout, "away");
        char line[300];
        sprintf(line, "%s,%d,%d,%s,", list.mRequests[0].mName, mDemo.mVariant, mDemo.mCamera, dugout);
        LogDemo(line);
        gScriptDemoDmaUsage = 0;
        mDemo.mWaiting = 1;
        AdvanceDemo();
    }
}

// Moves the script demo on to the next camera, and from the last one to the next variant, the other
// side for a script that has one, and the next script.
void cScriptManager::AdvanceDemo()
{
    ++mDemo.mCamera;
    if (mDemo.mCamera < gScriptCameraCounts[mDemo.mScript])
        return;
    mDemo.mCamera = 0;
    ++mDemo.mVariant;
    if (mDemo.mVariant < GetScriptVariantCount(mDemo.mScript))
        return;
    mDemo.mVariant = 0;
    bool next = false;
    if (gScriptHasSides[mDemo.mScript] && mDemo.mSide == 0)
        mDemo.mSide = 1;
    else
        next = true;
    if (next) {
        mDemo.mSide = 0;
        for (int script = mDemo.mScript + 1; script <= SCRIPT_COUNT; ++script) {
            mDemo.mScript = script;
            if (gScriptCameraCounts[script] > 0)
                break;
        }
    }
}

// Starts the scripts that wait for a time after their event: the batter's walk, the replay of a
// foul ball and the home run.
void cScriptManager::Update()
{
    UpdateDemo();
    if (mWalkTime > 0.0f && mScene->GetLiveTime() > mWalkTime)
        StartWalk();
    if (mFoulReplayTime > 0.0f && mScene->GetLiveTime() > mFoulReplayTime)
        StartFoulReplay();
    if (mHomeRunTime > 0.0f && mScene->GetLiveTime() > mHomeRunTime)
        StartHomeRun(mScene->mBackend->mGame.GetState()->GetBattingSide() ^ 1);
}

// Shows the batter's walk to first base in a second, when no runner steals and the catcher caught
// the last pitch, or it got by them with nobody on base and fewer than two strikes.
void cScriptManager::OnWalk(cWalkEvent* event, float now)
{
    if (event->mHitByPitch) {
        StartHitByPitch();
    } else {
        int pitchCatch = mScene->mUnk700->mFielderAI->GetPitchCatch();
        bool ready = false;
        if (pitchCatch == PITCH_CATCH_HELD || pitchCatch == PITCH_CATCH_HARMLESS)
            ready = true;
        if (ready && !mScene->mUnk700->mRunnerAI->HasStealStarted())
            mWalkTime = mScene->GetLiveTime() + 1.0f;
    }
}

// Shows the batter who was just hit by a pitch, with a script of its own when a person bats.
void cScriptManager::StartHitByPitch()
{
    cScriptRequestList list;
    list.Clear();
    if (mScene->GetControllerSlot(3) == -1)
        list.Add("hbp_live_cpu", 0, 0, 5, 0, kNoArguments, 0);
    else
        list.Add("hbp_live_user", 0, 0, 5, 0, kNoArguments, 0);
    mScene->GetLayerPlayback(1)->Append(list);
}

// Records a pitch and when it will cross the plate.
void cScriptManager::OnPitchReleased(cPitchReleasedEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    samples.Append(BALLEVENT_PITCH_RELEASED, now, -1, -1, 0.0f, 0);
    float plateTime = now + event->mFlightTime;
    samples.Append(BALLEVENT_PITCH_CROSSES_PLATE, plateTime, -1, -1, 0.0f, 0);
}

// Records a called pitch with the side of the strike zone it was nearest to and how far outside of
// it the pitch was, or how far inside for a strike.
void cScriptManager::OnPitchCalled(int id, float now)
{
    COORD2 target = mScene->mUnk700->mPitcherAI->GetTarget();
    if (IsBatterLeftHanded())
        target.x = -target.x;
    float distance = lbl_805EBA00;
    int side;
    bool aboveDiagonal = target.x + target.y > 0.0f;
    if (target.x - target.y > 0.0f) {
        if (aboveDiagonal) {
            side = 0x8000;
            distance = target.x - 1.0f;
        } else {
            side = 0x2000;
            distance = -target.y - 1.0f;
        }
    } else {
        if (aboveDiagonal) {
            side = 0x1000;
            distance = target.y - 1.0f;
        } else {
            side = 0x4000;
            distance = -target.x - 1.0f;
        }
    }
    if (id == BALLEVENT_STRIKE)
        distance = -distance;
    mScene->mSamples.Append(id, now, -1, -1, distance, side);
}

// Records a sacrifice as the fly ball or the bunt it was.
void cScriptManager::OnSacrifice(cSacrificeHitEvent* event, float now)
{
    if (event->mKind == SACRIFICE_FLY)
        mScene->mSamples.Append(PLAYEREVENT_SACRIFICEFLY, now, -1, -1, 0.0f, 0);
    else if (event->mKind == SACRIFICE_BUNT)
        mScene->mSamples.Append(PLAYEREVENT_SACRIFICEBUNT, now, -1, -1, 0.0f, 0);
}

// Records that the pitcher was thrown out of the game.
void cScriptManager::OnEjection(cEjectionEvent* event, float now)
{
    cPlayer* player = mScene->GetPlayerByID(event->mSide, event->mPlayerID);
    if (player && player->mSlot == kSlotPitcher)
        mScene->mSamples.Append(PLAYEREVENT_EJECTION, now, kSlotPitcher, -1, 0.0f, 0);
}

// Notes a new pitcher or runner to show, and whether the manager walks out to change the pitcher.
void cScriptManager::OnSubstitution(cPlayerSubstitutionEvent* event)
{
    bool skip = false;
    int state = mScene->GetCurrentId();
    if (state == kStateEndOfHalfInning || mScene->mBackend->IsHalfInningOver())
        skip = true;
    if (state == kStateStartOfHalfInning && mScene->mBackend->mGame.GetState()->mState.mInning == 0)
        skip = true;
    if (!skip) {
        if (event->mIn->mSlot == kSlotPitcher) {
            mNewPitcher = 1;
            mManagerChangesPitcher = 1;
            if (event->mDetail)
                mManagerChangesPitcher = 0;
            if (event->mIn->mFlag44_2)
                mManagerChangesPitcher = 0;
            if (state == kStateStartOfHalfInning)
                mManagerChangesPitcher = 0;
            if (mScene->mBackend->mGame.GetState()->mState.mBalls +
                        mScene->mBackend->mGame.GetState()->mState.mStrikes == 0 &&
                mScene->mUnk700->mDefSubstitution->GetPitchEventCount() <= 1)
                mManagerChangesPitcher = 0;
        }
        if (event->mIn->mSlot == kSlotRunnerFirst)
            mNewRunner[0] = 1;
        if (event->mIn->mSlot == kSlotRunnerSecond)
            mNewRunner[1] = 1;
        if (event->mIn->mSlot == kSlotRunnerThird)
            mNewRunner[2] = 1;
    }
}

// Records a swing the player got wrong.
void cScriptManager::OnSwingMisexecuted(cBatterMisexecuteSwingEvent* event, float now)
{
    mScene->mSamples.Append(PLAYEREVENT_BATTER_MISEXECUTE_SWING, now, -1, -1, lbl_805EBA00,
                            event->mPulled == 1 ? 0x10000 : 0);
}

// Records a slide that breaks up a double play.
void cScriptManager::OnSlide(cSlideEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    int flags = 0;
    if (event->mUnkC)
        flags = 0x20000;
    samples.Append(PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY, now, event->mThrower->mSlot, -1,
                   lbl_805EBA00, flags);
}

// Records the throw to the base a runner steals.
void cScriptManager::OnStealThrow(cStealThrowEvent* event, float now)
{
    mScene->mSamples.Append(PLAYEREVENT_STEAL_THROW, now, -1, event->mBase, 0.0f, 0);
}

// Records a runner who goes on to the next base.
void cScriptManager::OnRunnerAdvance(cRunnerAdvanceEvent* event, float now)
{
    mScene->mSamples.Append(PLAYEREVENT_RUNNERADVANCE, now, event->mRunner->mSlot, event->mBase, 0.0f, 0);
}

// Records a stolen base.
void cScriptManager::OnStolenBase(cStolenBaseEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    int index = event->mRunnerIndex;
    cPlayer* runner = mScene->GetRosterPlayer(mScene->mBackend->mGame.GetState()->mState.GetBattingSide(), index);
    if (runner)
        samples.Append(PLAYEREVENT_STOLENBASE, now, runner->mSlot, event->mBase, 0.0f, 0);
}

// Records a runner who made it to a base and how late the umpire's call on it was.
void cScriptManager::OnRunnerReachedBase(cRunnerReachedBaseEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    float delay = lbl_805EBA00;
    if (event->mCallDelay >= 0.0f)
        delay = -event->mCallDelay;
    samples.Append(PLAYEREVENT_RUNNER_REACHED_BASE, now, event->mRunner->mSlot, event->mBase, delay, 0);
}

// Records a catch or a miss with what is known about it. What the catcher misses within a tenth of a
// second of a hit is left out.
void cScriptManager::OnCaught(cCaughtEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    int slot = event->mPlayer->mSlot;
    float distance = event->mDistance;
    int nearestBase = event->mNearestBase;
    int flags = 0;
    int kind;
    if (slot == 15 || slot == 16)
        return;
    if (event->mCaught) {
        if (event->mIsJuggle)
            flags = 4;
        kind = PLAYEREVENT_SUCCESSFUL_CATCH;
    } else {
        const float window = 0.1f;
        TimelineEvent hit = samples.FindNextEvent(BALLEVENT_HIT, -1.0f, 1);
        if (hit.IsSet() && event->mPlayer->mSlot == POSITION_CATCHER && now - hit.mStart < window)
            return;
        kind = PLAYEREVENT_MISSED_CATCH;
    }
    if (event->mKind == 10)
        flags |= 1;
    if (event->mKind == 6 || event->mKind == 8)
        flags |= 0x10;
    if (event->mKind == 7)
        flags |= 0x80;
    if (event->mKind == 5)
        flags |= 0x40;
    if (event->mKind == 2 || event->mKind == 4)
        flags |= 0x20;
    if (event->mUnk24)
        flags |= 2;
    if (event->mIsOut)
        flags |= 0x100;
    samples.Append(kind, now, slot, nearestBase, distance, flags);
}

// Records a dropped ball: a catch when the fielder held on to it after all, else a miss.
void cScriptManager::OnDroppedBall(cDroppedBallEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    int kind = PLAYEREVENT_SUCCESSFUL_CATCH;
    float effort = lbl_805EBA00;
    if (!event->mCaught) {
        kind = PLAYEREVENT_MISSED_CATCH;
        effort = 0.0f;
    }
    samples.Append(kind, now, event->mPlayer->mSlot, -1, effort, 0x200);
}

// Records a fielder's throw.
void cScriptManager::OnThrow(cThrowEvent* event, float now)
{
    int slot = event->mPlayer->mSlot;
    if (slot == 15 || slot == 16)
        return;
    cTimelineSamples& samples = mScene->mSamples;
    int flags = 0;
    if (event->mIsLow)
        flags = 0x800;
    if (event->mIsTracked)
        flags |= 0x400;
    samples.Append(PLAYEREVENT_THROW, now, slot, -1, lbl_805EBA00, flags);
}

// Records a runner who was put out, by how much, and whether they were stealing.
void cScriptManager::OnRunnerOut(cRunnerOutEvent* event, float now)
{
    cTimelineSamples& samples = mScene->mSamples;
    int index = event->mRunnerIndex;
    cPlayer* runner = mScene->GetRosterPlayer(mScene->mBackend->mGame.GetState()->mState.GetBattingSide(), index);
    int slot = runner->mSlot;
    int base = event->mBase;
    if (event->mKind == OUT_CAUGHT_STEALING && base > RunnerSlotToBase(slot))
        samples.Append(PLAYEREVENT_CAUGHTSTEALING, now, slot, base, 0.0f, 0);
    float margin = lbl_805EBA00;
    if (event->mMargin >= 0.0f)
        margin = -event->mMargin;
    samples.Append(UMPIREEVENT_RUNNEROUT, now, slot, event->mBase, margin, 0);
}

// Whether a replay of the batter uses the camera on the ground. One in five does, in the postseason
// of the major leagues.
bool cScriptManager::ShowsBatterCam()
{
    bool show = false;
    cInGameState* roster = mScene->mBackend->mGame.GetState();
    cInGameTeam* batting = &roster->mTeams[roster->mState.GetBattingSide()];
    if (batting->mGameStakes > 1 && !mScene->mBackend->mConditions->mLevel &&
        mScene->RandomFloat(1.0f, "/mvp2004/source/common/script/scriptmanager.cpp", 4953) >= 0.8f)
        show = true;
    return show;
}

// Queues a strikeout's replay from the batter's side.
void cScriptManager::QueueBatterReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    bool batterCam = ShowsBatterCam();
    if (IsBatterLeftHanded()) {
        if (batterCam)
            QueueReplayScript(SCRIPT_AR_GROUND_BATTER_LEFT_CAM, list, request);
        else
            QueueReplayScript(SCRIPT_AR_STRIKEOUT_BATTER_LEFT, list, request);
    } else {
        if (batterCam)
            QueueReplayScript(SCRIPT_AR_GROUND_BATTER_RIGHT_CAM, list, request);
        else
            QueueReplayScript(SCRIPT_AR_STRIKEOUT_BATTER_RIGHT, list, request);
    }
}

// Queues the replay of a last pitch that was called high or low in the zone.
void cScriptManager::QueueHighOrLowReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    if (IsBatterLeftHanded())
        QueueReplayScript(SCRIPT_AR_END_AB_HIGH_OR_LOW_LEFT, list, request);
    else
        QueueReplayScript(SCRIPT_AR_END_AB_HIGH_OR_LOW_RIGHT, list, request);
}

// Queues the replay of a whole play from the side of the field the ball was hit to.
void cScriptManager::QueueFullHitReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    float azimuth;
    float elevation;
    float speed;
    mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    if (azimuth > DEG_TO_RAD(45.0f))
        QueueReplayScript(SCRIPT_AR_FULL_PLAY_HIT_LEFT, list, request);
    else
        QueueReplayScript(SCRIPT_AR_FULL_PLAY_HIT_RIGHT, list, request);
}

// Queues the replay of the parts of a long play that count, from the side the ball was hit to.
void cScriptManager::QueuePartialHitReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    float azimuth;
    float elevation;
    float speed;
    mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    if (azimuth > DEG_TO_RAD(45.0f))
        QueueReplayScript(SCRIPT_AR_PARTIAL_PLAY_HIT_LEFT, list, request);
    else
        QueueReplayScript(SCRIPT_AR_PARTIAL_PLAY_HIT_RIGHT, list, request);
}

// Queues the replay of a throw through the cutoff man, from the side the ball was hit to.
void cScriptManager::QueueCutoffReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    float azimuth;
    float elevation;
    float speed;
    mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    if (azimuth > DEG_TO_RAD(45.0f))
        QueueReplayScript(SCRIPT_AR_CATCH_AND_THROW_LEFT, list, request);
    else
        QueueReplayScript(SCRIPT_AR_CATCH_AND_THROW_RIGHT, list, request);
}

// Whether a replay shows a home run, which StartHomeRun has shown already.
bool cScriptManager::IsHomeRunReplay(ReplayReason reason)
{
    switch (reason) {
    case REPLAY_HOMERUN:
    case REPLAY_HOMERUN_BATTER:
        return true;
    }
    return false;
}

// Shows a home run: the ball's flight, the park's celebration when the home team hit it, then the
// replay.
void cScriptManager::StartHomeRun(int celebrate)
{
    mHomeRunTime = -1.0f;
    cScriptRequestList list;
    list.Add("homerun_live_cut_01", 0, 1, 50, 0, kNoArguments, 0);
    list.Add("homerun_stop_saving_replay", 0, 1, 0, 0, kNoArguments, 0);
    if (celebrate) {
        if (lbl_8061EA68->mIsOwnerBallpark) {
            int level = lbl_8061EA68->mCelebrationLevel;
            ShowDebugText(2.0f, 0.25f, 0.4f, "HomeRun Celebration level %d\n", level + 1);
            switch (level) {
            case 1:
                StartQueuedScript(SCRIPT_HOMERUN_VENU_LEVEL1, &list, 0, 10, 0);
                break;
            case 2:
                StartQueuedScript(SCRIPT_HOMERUN_VENU_LEVEL2, &list, 0, 10, 0);
                break;
            case 3:
                StartQueuedScript(SCRIPT_HOMERUN_VENU_LEVEL3, &list, 0, 10, 0);
                break;
            case 4:
                StartQueuedScript(SCRIPT_HOMERUN_VENU_LEVEL4, &list, 0, 10, 0);
                break;
            case 5:
                StartQueuedScript(SCRIPT_HOMERUN_VENU_LEVEL5, &list, 0, 10, 0);
                break;
            }
            if (level >= 1 && level <= 5)
                list.Add("homerun_special", 0, 1, 0, 0, kNoArguments, 0);
        } else if (HasFireworks(mScene->mBackend->mConditions->mPark) == 1) {
            StartQueuedScript(SCRIPT_HOMERUN_FIREWORKS, &list, 0, 10, 0);
            list.Add("homerun_special", 0, 1, 10, 0, kNoArguments, 0);
        }
    }
    ScriptDispatchRequest choice = PickReplay(mScene->mBackend->mSettings->mReplaySetting);
    if (choice.mReason != REPLAY_NONE && mScene->GetLiveTime() < 21600.0f)
        QueueReplay(choice, &list);
    mScene->GetLayerPlayback(1)->Append(list);
    if (mScene->GetLayerPlayback(1)->mDisabled)
        mScene->SimulateToEndOfPlay();
}

// How big a celebration ends the game, 0 to 3. A close game, a last at-bat that is a home run and fans
// who care about the home club make it bigger, and a no-hitter always gets 2.
int cScriptManager::GetEndingIntensity()
{
    cBackend* game = mScene->mBackend;
    if (gOverRideGameIntensity)
        return gGameIntensity;
    if (game->mSettings->mIsDemo == 1)
        return mScene->mRandom->Random(4, "/mvp2004/source/common/script/scriptmanager.cpp", 5157);
    int winner;
    if (game->mGame.GetState()->mTeams[0].GetRuns() > game->mGame.GetState()->mTeams[1].GetRuns())
        winner = 0;
    else
        winner = 1;
    int fanInterest = mScene->mBackend->mConditions->mFanInterest;
    cInGameTeam* winningTeam = &game->mGame.GetState()->mTeams[winner];
    int stakes = winningTeam->mGameStakes;
    int size = 0;
    if (fanInterest >= 4)
        size = 1;
    if (fanInterest > 7)
        size = 2;
    bool homeRun = mScene->mBackend->mConditions->mPitchLog->GetLastPlayResult() == PLAY_HOME_RUN;
    int lead = abs(game->mGame.GetState()->mTeams[0].GetRuns() - game->mGame.GetState()->mTeams[1].GetRuns());
    int ending = 0;
    if (lead <= 2) {
        ending = 2;
        if (homeRun)
            ending = 3;
    } else if (homeRun) {
        ending = 1;
    }
    if (stakes == 5)
        return 3;
    cInGameTeam* team = &game->mGame.GetState()->mTeams[winner];
    int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
    if (team->HasNoHitter(pitcher) || team->HasPerfectGame(pitcher))
        return 2;
    const int intensities[5][3][4] = {
        { { 0, 1, 1, 1 }, { 0, 1, 1, 1 }, { 0, 1, 1, 1 } },
        { { 0, 1, 0, 1 }, { 0, 1, 1, 1 }, { 1, 2, 1, 2 } },
        { { 1, 2, 2, 2 }, { 1, 2, 2, 2 }, { 1, 2, 2, 2 } },
        { { 2, 2, 2, 2 }, { 2, 2, 2, 2 }, { 2, 2, 2, 2 } },
        { { 1, 2, 2, 2 }, { 1, 2, 2, 2 }, { 1, 2, 2, 2 } }
    };
    return intensities[stakes][size][ending];
}

// Ends the game: the winners celebrate unless a walk-off home run has shown it already.
void cScriptManager::StartGameEnding()
{
    if (MEM_largestunused(0) <= 0x1B7FF || mWalkOffShown == 1)
        return;
    mScene->mBall->SetModelNoPose(1);
    int intensity = GetEndingIntensity();
    ShowDebugText(4.0f, 0.4f, 0.4f, "End of game intensity %d", intensity + 1);
    cBackend* game = mScene->mBackend;
    bool winner = game->mGame.GetState()->mTeams[0].GetRuns() <= game->mGame.GetState()->mTeams[1].GetRuns();
    bool wonInTop = !winner && game->mGame.GetState()->mState.mBattingSide == TEAM_AWAY;
    QueueGameEnding(intensity, winner, wonInTop, mScene->mStadium->IsDugoutAtThirdBase(winner));
    cScriptStartEvent event;
    event.SetView(0);
    event.SetTeam(2);
    event.SetReason(4);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Ends a game: the pitcher, both dugouts and, in the biggest celebration, everybody on the field
// and the fireworks. The home team can win at bat; the away team cannot.
void cScriptManager::QueueGameEnding(int intensity, int winner, int wonInTop, int thirdBaseDugout)
{
    cScriptRequestList list;
    bool wonAtBat = !wonInTop && winner == TEAM_HOME;
    int loser = winner == TEAM_HOME;
    if (intensity == 3) {
        int ballpark = mScene->mBackend->mConditions->mPark;
        if (wonAtBat) {
            if (thirdBaseDugout)
                list.AddById(SCRIPT_EOG_WS_BAT_HAPPY_THIRD, 1, 1, 4, winner, kNoArguments, 0);
            else
                list.AddById(SCRIPT_EOG_WS_BAT_HAPPY_FIRST, 1, 1, 4, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_PITCHER_UPSET, 1, 1, 4, loser, kNoArguments, 0);
            if (winner == TEAM_HOME && HasFireworks(ballpark))
                list.AddById(SCRIPT_EOG_WS_FIREWORKS, 1, 1, 10, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_FIELD_UPSET, 1, 1, 4, loser, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_BAT_HAPPY, 1, 1, 4, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_BAT_HAPPY, 2, 1, 4, winner, kNoArguments, 0);
            if (winner == TEAM_HOME)
                list.AddById(SCRIPT_EOG_WS_FIREWORKS, 2, 1, 10, winner, kNoArguments, 0);
        } else {
            list.AddById(SCRIPT_EOG_WS_PITCHER_HAPPY, 1, 1, 4, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_FIELD_HAPPY, 1, 1, 4, winner, kNoArguments, 0);
            if (winner == TEAM_HOME && HasFireworks(ballpark))
                list.AddById(SCRIPT_EOG_WS_FIREWORKS, 1, 1, 10, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_DUGOUT_UPSET_INT2, 1, 1, 21, loser, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_FIELD_HAPPY, 2, 1, 4, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_FIELD_HAPPY, 3, 1, 4, winner, kNoArguments, 0);
            list.AddById(SCRIPT_EOG_WS_FIELD_HAPPY, 4, 1, 4, winner, kNoArguments, 0);
            if (winner == TEAM_HOME)
                list.AddById(SCRIPT_EOG_WS_FIREWORKS, 2, 1, 10, winner, kNoArguments, 0);
        }
    } else {
        const ScriptId pitchers[2][3] = {
            { SCRIPT_EOG_PITCHER_HAPPY01, SCRIPT_EOG_PITCHER_HAPPY02, SCRIPT_EOG_PITCHER_HAPPY03 },
            { SCRIPT_EOG_PITCHER_UPSET01, SCRIPT_EOG_PITCHER_UPSET02, SCRIPT_EOG_PITCHER_UPSET03 }
        };
        const ScriptId dugouts[2][3] = {
            { SCRIPT_EOG_DUGOUT_HAPPY_INT1, SCRIPT_EOG_DUGOUT_HAPPY_INT2, SCRIPT_EOG_DUGOUT_HAPPY_INT3 },
            { SCRIPT_EOG_DUGOUT_UPSET_INT1, SCRIPT_EOG_DUGOUT_UPSET_INT2, SCRIPT_EOG_DUGOUT_UPSET_INT3 }
        };
        const ScriptId firstBase[2][3] = {
            { SCRIPT_EOG_FIRSTBASE_HAPPY_INT1, SCRIPT_EOG_FIRSTBASE_HAPPY_INT2,
              SCRIPT_EOG_FIRSTBASE_HAPPY_INT3 },
            { SCRIPT_EOG_FIRSTBASE_UPSET_INT1, SCRIPT_EOG_FIRSTBASE_UPSET_INT2,
              SCRIPT_EOG_FIRSTBASE_UPSET_INT3 }
        };
        const ScriptId thirdBase[2][3] = {
            { SCRIPT_EOG_THIRDBASE_HAPPY_INT1, SCRIPT_EOG_THIRDBASE_HAPPY_INT2,
              SCRIPT_EOG_THIRDBASE_HAPPY_INT3 },
            { SCRIPT_EOG_THIRDBASE_UPSET_INT1, SCRIPT_EOG_THIRDBASE_UPSET_INT2,
              SCRIPT_EOG_THIRDBASE_UPSET_INT3 }
        };
        if (wonAtBat) {
            StartQueuedScript(pitchers[1][intensity], &list, 1, 4, 0);
            StartQueuedScript(dugouts[0][intensity], &list, 1, 4, winner);
            if (!thirdBaseDugout)
                StartQueuedScript(thirdBase[1][intensity], &list, 1, 4, loser);
            else
                StartQueuedScript(firstBase[1][intensity], &list, 1, 4, loser);
        } else {
            StartQueuedScript(pitchers[0][intensity], &list, 1, 4, 0);
            if (thirdBaseDugout)
                StartQueuedScript(thirdBase[0][intensity], &list, 1, 4, winner);
            else
                StartQueuedScript(firstBase[0][intensity], &list, 1, 4, winner);
            StartQueuedScript(dugouts[1][intensity], &list, 1, 4, loser);
        }
    }
    mScene->GetLayerPlayback(1)->Append(list);
}

// Queues the replay of a catch by the position of the fielder who made it.
void cScriptManager::QueueCatchReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    switch (request.mArguments.mEvents[0].mArgument1) {
    case POSITION_FIRST_BASE:
        QueueReplayScript(SCRIPT_AR_1B_CATCHES_BALL, list, request);
        break;
    case POSITION_SECOND_BASE:
        QueueReplayScript(SCRIPT_AR_2B_CATCHES_BALL, list, request);
        break;
    case POSITION_THIRD_BASE:
        QueueReplayScript(SCRIPT_AR_3B_CATCHES_BALL, list, request);
        break;
    case POSITION_SHORTSTOP:
        QueueReplayScript(SCRIPT_AR_SS_CATCHES_BALL, list, request);
        break;
    case POSITION_PITCHER:
        QueueReplayScript(SCRIPT_AR_PITCHER_CATCHES_BALL, list, request);
        break;
    case POSITION_LEFT_FIELD:
        QueueReplayScript(SCRIPT_AR_LF_CATCHES_BALL, list, request);
        break;
    case POSITION_CENTER_FIELD:
        QueueReplayScript(SCRIPT_AR_CF_CATCHES_BALL, list, request);
        break;
    case POSITION_RIGHT_FIELD:
        QueueReplayScript(SCRIPT_AR_RF_CATCHES_BALL, list, request);
        break;
    case POSITION_CATCHER:
        QueueReplayScript(SCRIPT_AR_CATCHER_CATCHES_BALL, list, request);
        break;
    }
}

// Queues the replay of a fielder who gets to a ball, by position.
void cScriptManager::QueueFieldingReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    switch (request.mArguments.mEvents[0].mArgument1) {
    case POSITION_FIRST_BASE:
        QueueReplayScript(SCRIPT_AR_1B_CATCHES_BALL, list, request);
        break;
    case POSITION_SECOND_BASE:
        QueueReplayScript(SCRIPT_AR_2B_CATCHES_BALL, list, request);
        break;
    case POSITION_THIRD_BASE:
        QueueReplayScript(SCRIPT_AR_3B_CATCHES_BALL, list, request);
        break;
    case POSITION_SHORTSTOP:
        QueueReplayScript(SCRIPT_AR_SS_CATCHES_BALL, list, request);
        break;
    case POSITION_CATCHER:
        QueueReplayScript(SCRIPT_AR_CATCHER_CATCHES_BALL, list, request);
        break;
    case POSITION_PITCHER:
        QueueReplayScript(SCRIPT_AR_PITCHER_FIELDS_BALL, list, request);
        break;
    case POSITION_LEFT_FIELD:
        QueueReplayScript(SCRIPT_AR_LF_FIELDS_BALL, list, request);
        break;
    case POSITION_CENTER_FIELD:
        QueueReplayScript(SCRIPT_AR_CF_FIELDS_BALL, list, request);
        break;
    case POSITION_RIGHT_FIELD:
        QueueReplayScript(SCRIPT_AR_RF_FIELDS_BALL, list, request);
        break;
    }
}

// Queues the replay of a catch and the catch of the throw that follows. The two are shown apart when
// there are 3.5 seconds or more between them.
void cScriptManager::QueueCatchAndThrowReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    const TimelineEvent& caught = request.mArguments.mEvents[0];
    const TimelineEvent& throwCaught = request.mArguments.mEvents[1];
    const float longThrow = 3.5f;
    if (throwCaught.mStart - caught.mStart >= longThrow) {
        ScriptDispatchRequest start(REPLAY_THROW_START, ScriptDispatchArguments(caught));
        ScriptDispatchRequest end(REPLAY_THROW_END, ScriptDispatchArguments(throwCaught));
        QueueFieldingReplay(list, start);
        QueueCatchReplay(list, end);
    } else {
        float azimuth;
        float elevation;
        float speed;
        mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
        if (azimuth < DEG_TO_RAD(45.0f))
            QueueReplayScript(SCRIPT_AR_FIELD_THROW_IN_RIGHT, list, request);
        else
            QueueReplayScript(SCRIPT_AR_FIELD_THROW_IN_LEFT, list, request);
    }
}

// Queues the replay of a sacrifice fly: the catch, then the runner's way home from 1.5 seconds into
// it.
void cScriptManager::QueueSacrificeFlyReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    TimelineEvent home = request.mArguments.mEvents[1];
    TimelineEvent start = FindRunStart(home);
    const float delay = 1.5f;
    start.mStart += delay;
    ScriptDispatchRequest run(REPLAY_NONE, ScriptDispatchArguments(start, home));
    QueueCatchReplay(list, request);
    QueueFollowUpScript(SCRIPT_AR_ADVANCE_3RD_TO_HOME, list, run);
}

// Queues the replay of the swing, then of the runner's way to the base of the play it led to. A play
// at second gets the same script as one at third.
void cScriptManager::QueueHitAndPlayReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    QueueReplayScript(SCRIPT_AR_HIT_ISO, list, request);
    const TimelineEvent& play = request.mArguments.mEvents[0];
    if (!play.IsSet())
        return;
    ScriptId script = SCRIPT_COUNT;
    if (fn_80324BF8(&play, 0))
        script = SCRIPT_AR_ADVANCE_3RD_TO_HOME;
    else if (fn_80324BA8(&play, 0))
        script = SCRIPT_AR_ADVANCE_2ND_TO_3RD;
    else if (fn_80324B58(&play, 0))
        script = SCRIPT_AR_ADVANCE_2ND_TO_3RD;
    else if (fn_80324B0C(&play, 0))
        script = SCRIPT_AR_ARRIVE_AT_1ST;
    if (script == SCRIPT_COUNT)
        return;
    ScriptDispatchRequest run;
    if (script == SCRIPT_AR_ARRIVE_AT_1ST) {
        run.mArguments = ScriptDispatchArguments(play);
    } else {
        TimelineEvent start = FindRunStart(play);
        run.mArguments = ScriptDispatchArguments(start, play);
        if (!start.IsSet())
            return;
    }
    QueueFollowUpScript(script, list, run);
}

// Queues the replay of a ball that leaves the park, from the batter's side or from the side it was
// hit to.
void cScriptManager::QueueHomeRunReplay(cScriptRequestList* list, const ScriptDispatchRequest& request)
{
    bool batterCam = ShowsBatterCam();
    float azimuth;
    float elevation;
    float speed;
    mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
    if (batterCam) {
        if (IsBatterLeftHanded())
            QueueReplayScript(SCRIPT_AR_GROUND_BATTER_LEFT_CAM, list, request);
        else
            QueueReplayScript(SCRIPT_AR_GROUND_BATTER_RIGHT_CAM, list, request);
    } else if (azimuth > DEG_TO_RAD(45.0f)) {
        QueueReplayScript(SCRIPT_AR_BALL_HIT_OVER_WALL_LEFT, list, request);
    } else {
        QueueReplayScript(SCRIPT_AR_BALL_HIT_OVER_WALL_RIGHT, list, request);
    }
}

// Ends the scripts on every view of the scene and gives the tuning they changed its old values back.
void cScriptManager::StopScenePlayback()
{
    for (int view = 0; view < 6; ++view) {
        cPresentationView* shown = mScene->GetLayer(view);
        if (shown && shown->mPlayback)
            shown->mPlayback->StopAll();
    }
    cTunablesList::Get()->ResetSecondary();
}
