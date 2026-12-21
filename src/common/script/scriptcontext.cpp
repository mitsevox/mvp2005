// Playing the scripts: the playback that a view owns, and the contexts that run its commands.
#include "scriptcommandcontext.h"
#include "scriptcommand.h"
#include "scriptevent.h"
#include "scriptflow.h"
#include "scriptpresentation.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/animationevent.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/developmentswitches.h"
#include "unk/native_render_api.h"
#include <stdio.h>
#include <string.h>

// The menus and overlays drawn over the game. In progress: only what the scripts use is declared.
class cOverlayManager {
public:
    char mPad00[0x18];
    virtual ~cOverlayManager();
    virtual void OverlaySlot2();
    virtual void OverlaySlot3();
    virtual void OverlaySlot4();
    virtual void OverlaySlot5();
    virtual void OverlaySlot6();
    virtual void OverlaySlot7();
    virtual void OverlaySlot8();
    virtual void OverlaySlot9();
    virtual void OverlaySlot10();
    virtual void OverlaySlot11();
    virtual void OverlaySlot12();
    virtual void OverlaySlot13();
    virtual void OverlaySlot14();
    virtual void OverlaySlot15();
    virtual void OverlaySlot16();
    virtual void OverlaySlot17();
    virtual void OverlaySlot18();
    virtual void OverlaySlot19();
    virtual void OverlaySlot20();
    virtual void OverlaySlot21();
    virtual void OverlaySlot22();
    virtual void OverlaySlot23(int message);
};

// The game being played. In progress: only its setup data is declared.
struct cGameSession {
    int mUnk0;
    cSceneUnk6F8* mSetup;
};

// Counts down the frames before the main view may change. In progress.
struct cViewChangeDelay {
    char mPad00[0x2C];
    int mFrames;
};

extern cOverlayManager* lbl_80619D10;
extern cGameSession* lbl_806192E0;
extern cViewChangeDelay* lbl_8068B618;
extern const char* lbl_80620150;              // Name of the viewport that fills the screen.
extern int lbl_80621518;                      // A manager is arguing with the umpire.

class cSpeechManager;

extern "C" cSpeechManager* fn_80030938();
extern "C" void fn_80031088(cSpeechManager* speech);
extern "C" int fn_80097190(cSceneTeam* team, int relativeIndex);
extern "C" int fn_80097300(cSceneTeam* team, int lineupIndex);
extern "C" void fn_800AB9A8(cOverlayManager* overlays, int message);
extern "C" int fn_8011AA4C();
extern "C" void fn_8017C75C(cAIManager* manager, cPlayer* player);
extern "C" void fn_80185DE8(cStadiumScoreboard* scoreboard);
extern "C" cPlayer* fn_801A4A94(cScene* scene, int playerID);
extern "C" void fn_801A6820(cScene* scene);
extern "C" void fn_802D7ADC();
extern "C" void fn_80303BC4(float x, float y, const char* format, ...);
extern "C" void fn_80316BC0(cRenderManager* renderer, int);
extern "C" void fn_8031E194(cPresentationView* view);
extern "C" void fn_803295F0();
extern "C" void fn_803296AC();
extern "C" void fn_8037EBE8(cLibNode* node);
void EnableControllerRumble();

// Starts with nothing to play on the view.
cScriptPlayback::cScriptPlayback(cScene* scene, cPresentationView* view)
    : mScene(scene), mView(view)
{
    mTeam = 1;
    mArguments.Clear();
    mSkipCountdown = 0;
    mTeamCanSkip[0] = 0;
    mTeamCanSkip[1] = 0;
    mAutoSkipTime = -1.0f;
    for (int i = 0; i < 3; ++i)
        mContexts[i].Attach(scene, this, view);
    mDisabled = IsDevelopmentSwitchOn("disable_scripting") ||
                IsDevelopmentSwitchOn("stadium_viewer");
    Reset();
}

// Turns off any depth of field a script has left on.
cScriptPlayback::~cScriptPlayback()
{
    cDepthOfField& depthOfField = lbl_8061FEDC->GetDepthOfField();
    depthOfField.SetFrom(0);
    depthOfField.SetTo(0);
}

// Releases animation bank references retained by this playback context.
cScriptCommandContext::~cScriptCommandContext()
{
    ClearAnimationBanks();
}

// Releases the actors and bank names and initializes the context for the next script.
void cScriptCommandContext::CleanupPlayback()
{
    for (int actor = 0; actor < 13; ++actor)
        ReleaseTrackActors(actor + 2);
    mScriptHash = 0;
    ClearAnimationBanks();
    InitializeTracks();
}

// Brings the view back from the replay it was showing to the live play.
void cScriptPlayback::EndReplay()
{
    cPresentationView* view = mView;
    if (view->mReplay) {
        fn_803296AC();
        view->mReplay = 0;
        mView->SetTime(mScene->GetLiveTime());
    }
    mView->SetRate(1.0f / 60.0f);
}

// Queues a list to play after the ones that are waiting.
void cScriptPlayback::Append(const cScriptRequestList& list)
{
    if (!mDisabled) {
        mQueue.Append(list);
        mPlaybackActive = IsActive();
    }
    if (mScene->GetLayer(cScene::kMainLayer) == mView)
        mScene->mUnk700->ClearPitcherFlag();
}

// Queues a list to play before the ones that are waiting.
void cScriptPlayback::Prepend(const cScriptRequestList& list)
{
    if (!mDisabled) {
        mQueue.Prepend(list);
        mPlaybackActive = IsActive();
    }
    if (mScene->GetLayer(cScene::kMainLayer) == mView)
        mScene->mUnk700->ClearPitcherFlag();
}

// Gives the view back to the game after its last script: the camera, the viewport, the clock and
// the players return to normal, and the rest of the game is told.
void cScriptPlayback::Cleanup()
{
    if (mScene->GetLayer(cScene::kMainLayer) == mView)
        EnableControllerRumble();
    EndReplay();
    mTeamCanSkip[0] = 1;
    mTeamCanSkip[1] = 1;
    mTeam = 1;
    mArguments.Clear();
    if (!fn_801A6DB8(mScene)->mSplitScreen && mScene->GetLayer(cScene::kMainLayer) == mView &&
        !fn_801A4F40(mScene)) {
        float shown = mView->GetTime();
        float now = mScene->GetLiveTime();
        if (now > shown)
            mView->SetTime(now);
    }
    fn_8031E194(mView);
    cPresentationCamera* camera = mView->mCamera;
    if (mScene->GetLayer(cScene::kMainLayer) == mView && camera->IsOverridden())
        lbl_8068B618->mFrames = 10;
    fn_802D59C0(camera, 0, 0);
    cCameraHandheldSettings handheld;
    fn_802D5A64(camera, 0, 0, 0, &handheld, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    camera->Snap();
    if (mScene->GetLayer(cScene::kMainLayer) != mView)
        mView->mVisible = 0;
    mScene->GetLayer(cScene::kMainLayer)->SetViewport(lbl_80620150);
    if (mScene->GetLayer(0) == mView)
        fn_80316BC0(lbl_8061FEDC, 1);
    if (mScene->GetLayer(cScene::kMainLayer) == mView) {
        lbl_8061FEDC->GetDepthOfField().SetFrom(0);
        if (fn_8011AA4C() != 10)
            mScene->mUnk700->mBenchAI->ReleaseOnDeckBatter();
    }
    if (mScene->mScoreboard)
        fn_80185DE8(mScene->mScoreboard);
    if (!mQueue.IsTransitionDropped())
        Unk8016B148();
    if (lbl_80621518) {
        lbl_80621518 = 0;
        fn_801A6820(mScene);
    }
    cScriptCleanupEvent event;
    event.mView = mView;
    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Releases the animation banks recorded by this context.
void cScriptCommandContext::ClearAnimationBanks()
{
    for (int bank = 0; bank < 4; ++bank) {
        if (strlen(mAnimationBanks[bank])) {
            lbl_8061E978->ReleaseAnimationBank(mAnimationBanks[bank]);
            mAnimationBanks[bank][0] = 0;
        }
    }
}

// Reports whether one of the camera pans around the ballpark is playing.
int cScriptPlayback::IsPlayingPan()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        unsigned int script = mContexts[i].GetScript();
        if (script == SCRIPTHASH_PAN_01 || script == SCRIPTHASH_PAN_02 ||
            script == SCRIPTHASH_PAN_03 || script == SCRIPTHASH_PAN_04 ||
            script == SCRIPTHASH_PAN_05 || script == SCRIPTHASH_PAN_06 ||
            script == SCRIPTHASH_PAN_07 || script == SCRIPTHASH_PAN_08 ||
            script == SCRIPTHASH_PAN_09 || script == SCRIPTHASH_PAN_10 ||
            script == SCRIPTHASH_PAN_11 || script == SCRIPTHASH_PAN_12 ||
            script == SCRIPTHASH_PAN_13 || script == SCRIPTHASH_PAN_14 ||
            script == SCRIPTHASH_PAN_15)
            playing = 1;
    }
    return playing;
}

// Checks every context for one script whose name is not known.
int cScriptPlayback::Unk8016AD44()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        if (mContexts[i].GetScript() == 0xC9D138D4)
            playing = 1;
    }
    return playing;
}

// Reports whether a side's controller may skip the current script. Indices 3 and 4 stand for the
// side at bat and the side in the field.
int cScriptPlayback::CanControllerSkip(int controllerIndex)
{
    return mTeamCanSkip[mScene->GetSide(controllerIndex)];
}

// Reports whether the view shows a pitcher warming up in one of the bullpens.
int cScriptPlayback::IsPlayingBullpen()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        unsigned int script = mContexts[i].GetScript();
        if (script == SCRIPTHASH_BULLPEN_AWAY_2_PITCHER_01 ||
            script == SCRIPTHASH_BULLPEN_AWAY_1_PITCHER_01 ||
            script == SCRIPTHASH_BULLPEN_HOME_2_PITCHER_01 ||
            script == SCRIPTHASH_BULLPEN_HOME_1_PITCHER_01) {
            playing = 1;
            break;
        }
    }
    return playing;
}

// Reports whether a manager's visit to the mound is playing.
int cScriptPlayback::IsPlayingMoundVisit()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        unsigned int script = mContexts[i].GetScript();
        if (script == SCRIPTHASH_MOUNDVISIT_NEG_REACTION_01 ||
            script == SCRIPTHASH_MOUNDVISIT_POS_REACTION_01 ||
            script == SCRIPTHASH_MOUNDVISIT_NO_REACTION_01) {
            playing = 1;
            break;
        }
    }
    return playing;
}

// Reports whether a batter who was hit by a pitch is charging the mound.
int cScriptPlayback::IsPlayingChargeMound()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        if (mContexts[i].GetScript() == SCRIPTHASH_HBP_CHARGE_MOUND_01) {
            playing = 1;
            break;
        }
    }
    return playing;
}

// Reports whether no script with an outcome of its own is playing: a charged mound, a mound visit
// or a manager's argument.
int cScriptPlayback::Unk8016AEEC()
{
    int allowed = !IsPlayingChargeMound();
    if (IsPlayingMoundVisit())
        allowed = 0;
    if (IsPlayingManagerArgument())
        allowed = 0;
    return allowed;
}

// Reports whether a manager is walking up to an umpire.
int cScriptPlayback::IsPlayingArgumentWalkup()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        unsigned int script = mContexts[i].GetScript();
        if (script == SCRIPTHASH_MGR_ARGUMENT_WALKUP_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_WALKUP_THIRD_01) {
            playing = 1;
            break;
        }
    }
    return playing;
}

// Reports whether a manager is arguing with an umpire, at any of the bases and intensities.
int cScriptPlayback::IsPlayingManagerArgument()
{
    int playing = 0;
    for (int i = 0; i < 3; ++i) {
        unsigned int script = mContexts[i].GetScript();
        if (script == SCRIPTHASH_MGR_ARGUMENT_INT1_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1_THIRD_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1E_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1E_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1E_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT1E_THIRD_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2_THIRD_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2E_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2E_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2E_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT2E_THIRD_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3_THIRD_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3E_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3E_FIRST_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3E_SECOND_01 ||
            script == SCRIPTHASH_MGR_ARGUMENT_INT3E_THIRD_01) {
            playing = 1;
            break;
        }
    }
    return playing;
}

// Sends the overlays a message whose meaning is not known.
void cScriptPlayback::Unk8016B148()
{
    fn_800AB9A8(lbl_80619D10, 4);
}

// Reports whether the current list has played out and the next one opens with a transition.
bool cScriptPlayback::IsTransitionNext()
{
    for (int i = 0; i < 8; ++i) {
        if (strlen(mCurrentList.mRequests[i].mName))
            return false;
    }
    return mQueue.StartsWithTransition();
}

// Advances every context, and moves on to the next script when the main one has ended.
void cScriptPlayback::UpdateContexts()
{
    bool wasActive = mContexts[0].HasActiveControlTracks();
    if (mScene->GetLayerPlayback(cScene::kMainLayer) == this && wasActive) {
        bool transitionNext = IsTransitionNext();
        float remaining = mContexts[0].GetControlTimeRemaining();
        if (transitionNext && remaining > 0.1f && remaining < 0.3f)
            SkipTransition();
    }
    for (int i = 0; i < 3; ++i)
        mContexts[i].Update();
    bool active = mContexts[0].HasActiveControlTracks();
    if (wasActive && !active)
        StartNextRequest();
}

// Advances playback and refreshes the activity used by the scene's cue checks.
void cScriptPlayback::UpdatePlayback()
{
    Update();
    mPlaybackActive = IsActive();
}

// Carries out a skip once its countdown ends, then plays on and takes the next list when the
// current one is over.
void cScriptPlayback::Update()
{
    if (mDisabled)
        return;
    if (mSkipCountdown > 0) {
        if (--mSkipCountdown > 0)
            return;
        SkipToNextList();
        fn_80031088(fn_80030938());
    }
    bool wasActive = HasActiveControlTracks();
    UpdateContexts();
    if (!HasActiveControlTracks()) {
        if (!mQueue.IsEmpty())
            StartList(mQueue.RemoveFirst());
        else if (wasActive)
            Cleanup();
    }
}

// Runs every track for one frame. A script that ends returns to its caller within the same frame,
// and a goto or gosub starts its script right away.
void cScriptCommandContext::Update()
{
    if (mTracks[0].GetActive() || mTracks[1].GetActive()) {
        int track;
        bool scriptChanged;
        do {
            scriptChanged = false;
            for (track = 0; track < 15; ++track) {
                if (mTracks[track].GetActive()) {
                    if (track == 0)
                        UpdateControlTrack(track, 1.0f / 60.0f);
                    else
                        UpdateActorTrack(track, 1.0f / 60.0f);
                }
            }
            if (!mTracks[0].GetActive() && !mTracks[1].GetActive()) {
                PopScript();
                scriptChanged = true;
            }
            if (mPendingReturn) {
                PopScript();
                scriptChanged = true;
            } else {
                if (mPendingGoto) {
                    EnterScript(mPendingGoto, false);
                    scriptChanged = true;
                }
                if (mPendingGosub) {
                    PushScript(mPendingGosub);
                    scriptChanged = true;
                }
            }
            mPendingGoto = 0;
            mPendingGosub = 0;
            mPendingReturn = 0;
            if (!mTracks[0].GetActive() && !mTracks[1].GetActive()) {
                for (track = 0; track < 15; ++track)
                    StopTrack(track);
                scriptChanged = false;
                CleanupPlayback();
            }
        } while (scriptChanged);
    }
}

// Runs every command of a control track whose time has come. Its commands overlap: each has its
// own start time and duration.
void cScriptCommandContext::UpdateControlTrack(int track, float timeStep)
{
    cScriptPlaybackTrack& playback = mTracks[track];
    cScriptTrackFrame& frame = playback.mFrames[playback.mTopFrame];
    if (frame.mSequence && playback.GetActive()) {
        float elapsed = frame.mElapsed;
        int count = frame.mSequence->mCommandCount;
        if (count == 0) {
            StopTrack(track);
        } else if (elapsed > frame.mSequence->mEndTime) {
            StopTrack(track);
        } else {
            for (int step = 0; step < count; ++step) {
                float start;
                float duration;
                frame.mSequence->GetCommandTime(step, start, duration);
                float commandElapsed = elapsed - start;
                if (commandElapsed >= 0.0f && commandElapsed <= duration) {
                    if (commandElapsed < 1.0f / 60.0f)
                        frame.mSequence->RunCommand(this, track, elapsed, step, true);
                    else
                        frame.mSequence->RunCommand(this, track, elapsed, step, false);
                }
            }
            frame.mElapsed += timeStep;
        }
    }
}

// Runs an actor track's current command, and goes on with the next ones for as long as they finish
// at once.
void cScriptCommandContext::UpdateActorTrack(int track, float timeStep)
{
    cScriptPlaybackTrack& playback = mTracks[track];
    bool finished = true;
    while (finished && playback.GetActive()) {
        cScriptTrackFrame& frame = playback.mFrames[playback.mTopFrame];
        int step = frame.mStep++;
        float elapsed = frame.mStepElapsed;
        bool entering = frame.mStepElapsed == 0.0f;
        frame.mStepElapsed += timeStep;
        switch (frame.mSequence->RunCommand(this, track, elapsed, step, entering)) {
        case 3:
            frame.mStepElapsed = 0.0f;
            StopTrack(track);
            finished = false;
            break;
        case 0:
            finished = false;
            --frame.mStep;
            break;
        case 1:
            frame.mStepElapsed = 0.0f;
            finished = true;
            break;
        case 2:
            frame.mStepElapsed = 0.0f;
            StopTrack(track);
            finished = false;
            break;
        }
    }
}

// Starts the requested concurrent context when the main track is active and a slot is free.
void cScriptPlayback::StartConcurrentScript(unsigned int scriptHash)
{
    if (mContexts[0].HasActiveControlTracks()) {
        int available = -1;
        for (int i = 1; i < 3; ++i) {
            if (!mContexts[i].HasActiveControlTracks()) {
                available = i;
                break;
            }
        }
        if (available != -1)
            mContexts[available].EnterScript(scriptHash, true);
    }
}

// Goes straight to the scripts after the transition: any script on the inset view stops, the
// overlay is told, and the transition is dropped from the queue.
void cScriptPlayback::SkipTransition()
{
    if (mScene->GetLayerPlayback(cScene::kMainLayer) == this) {
        cPresentationView* view = mScene->GetLayer(5);
        if (view && view->mPlayback && view->mPlayback->mPlaybackActive)
            view->mPlayback->StopAll();
        lbl_80619D10->OverlaySlot23(14);
        mQueue.DropTransition();
    }
}

// Checks the current list and the waiting ones for a script with one of a range of reasons.
bool cScriptPlayback::Unk8016B9F4()
{
    return mCurrentList.Unk80169DC4() || mQueue.Unk8016DBF0();
}

// Starts a script on the primary context.
void cScriptPlayback::StartScript(unsigned int scriptHash, int unk8, int team,
                                  ScriptDispatchArguments arguments, int keepArguments)
{
    if (mDisabled)
        return;
    if (mScene->GetLayer(cScene::kMainLayer) == mView)
        fn_802D7ADC();
    mTeam = team;
    if (!keepArguments)
        mArguments = arguments;
    if (unk8 && mScene->GetLayer(cScene::kMainLayer) == mView)
        lbl_8068B618->mFrames = 10;
    mContexts[0].EnterScript(scriptHash, true);
    mPlaybackActive = IsActive();
}

// Starts a script by its name.
void cScriptPlayback::StartScript(const char* name, int unk8, int team,
                                  ScriptDispatchArguments arguments, int keepArguments)
{
    StartScript(HashString(name, 0), unk8, team, arguments, keepArguments);
}

// Makes a list the current one, loads its scripts' tuning tables and starts the first of them.
void cScriptPlayback::StartList(const cScriptRequestList& list)
{
    mCurrentList = list;
    EndReplay();
    for (int i = 0; i < 8; ++i) {
        if (strlen(mCurrentList.mRequests[i].mName) && mCurrentList.mRequests[i].mLoadResources)
            LoadScriptResourceTable(mCurrentList.mRequests[i].mName);
    }
    StartNextRequest();
}

// Starts the current list's next script and tells the rest of the game about it.
bool cScriptPlayback::StartNextRequest()
{
    bool started = false;
    mTeamCanSkip[0] = 1;
    mTeamCanSkip[1] = 1;
    for (int i = 0; i < 8; ++i) {
        ScriptRequest& request = mCurrentList.mRequests[i];
        if (strlen(request.mName)) {
            StartScript(request.mName, request.mDetails.mUnk8,
                        request.mDetails.mTeam,
                        request.mDetails.mArguments,
                        request.mKeepArguments);
            started = true;
            if (request.mDetails.mReason) {
                cScriptStartEvent event(request.mDetails.mReason, mView,
                                            request.mDetails.mTeam,
                                            request.mScriptId);
                fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            }
            if (request.mDetails.mReason == 5) {
                mTeamCanSkip[!mScene->mUnk6F8->mRoster->GetBattingSide()] = 0;
            }
            if (request.mDetails.mReason == 31) {
                mTeamCanSkip[0] = 0;
                mTeamCanSkip[1] = 0;
            }
            request.Clear();
            break;
        }
    }
    return started;
}

// Loads the named script's resource table through the existing secondary-table loader.
void cScriptPlayback::LoadScriptResourceTable(const char* name)
{
    char path[80];
    strcpy(path, "script_");
    strcat(path, name);
    strcat(path, ".txt");
    cTunablesList::Get()->LoadSecondary(path);
}

// Uses the longer remaining interval from the two control tracks.
float cScriptCommandContext::GetControlTimeRemaining()
{
    float remaining = 0.0f;
    float cameraTime = mTracks[0].GetRemainingTime(1);
    float functionTime = mTracks[1].GetRemainingTime(0);
    remaining = cameraTime >= functionTime ? cameraTime : functionTime;
    return remaining;
}

// Gives the tracks of the script their sequences and actors. A script that does not exist returns
// to its caller.
void cScriptCommandContext::EnterScript(unsigned int scriptHash, bool replace)
{
    cScript* script = cScript::Find(scriptHash);
    if (!script) {
        PopScript();
        return;
    }
    if (replace) {
        for (int track = 0; track < 15; ++track)
            mTracks[track].ResetTopFrame();
    }
    for (int actor = 0; actor < 13; ++actor)
        ReleaseTrackActors(actor + 2);
    fn_803295F0();
    fn_803296AC();
    if (script) {
        mTracks[0].SetTopFrameActive(1);
        StartTrackSequence(0, script->GetCameraList());
        mTracks[1].SetTopFrameActive(1);
        StartTrackSequence(1, script->GetFunctionList());
        for (int actor = 0; actor < 13; ++actor) {
            if (script->GetActorTrackEnabled(actor)) {
                mTracks[actor + 2].SetTopFrameActive(1);
                BindTrackActor(actor + 2, script->GetActorTrackSelector(actor));
                StartTrackSequence(actor + 2, script->GetActorTrackSequence(actor));
            }
        }
    }
    mScriptHash = scriptHash;
    if (IsDevelopmentSwitchOn("demo_mode_button_through_scripts") ||
        lbl_806192E0->mSetup->mGameOptions->mAutoSkipScripts == 1)
        mScene->GetLayerPlayback(cScene::kMainLayer)->mAutoSkipTime = -1.0f;
}

// Returns the active frame's state, or zero if the track has no frame.
int cScriptCommandContext::IsTrackActive(int track)
{
    return mTracks[track].GetActive();
}

// Returns true when either script-level control track has an active frame.
bool cScriptCommandContext::HasActiveControlTracks()
{
    if (!mTracks[0].GetActive() && !mTracks[1].GetActive())
        return false;
    return true;
}

// Counts unfinished playback in the current frame and all of its saved callers.
float cScriptPlaybackTrack::GetRemainingTime(int useScheduledEnd)
{
    float total = 0.0f;
    for (int frame = mTopFrame; frame >= 0; --frame) {
        float remaining = mFrames[frame].GetRemainingTime(useScheduledEnd);
        if (!(remaining < 0.0f))
            total += remaining;
    }
    return total;
}

// Estimates the active frame's remaining time, or reports an inactive frame as -1.
float cScriptTrackFrame::GetRemainingTime(int useScheduledEnd)
{
    float remaining = -1.0f;
    if (mActive && mSequence) {
        if (useScheduledEnd)
            remaining = mSequence->mEndTime - mElapsed;
        else
            remaining = mSequence->GetRemainingTime(mStep, mStepElapsed);
    }
    return remaining;
}

// Tests the primary and concurrent scripts for control-track activity.
bool cScriptPlayback::HasActiveControlTracks()
{
    for (int context = 0; context < 3; ++context) {
        if (mContexts[context].HasActiveControlTracks())
            return true;
    }
    return false;
}

// Reports whether a script is playing or waiting to be played.
bool cScriptPlayback::IsActive()
{
    if (!mQueue.IsEmpty())
        return true;
    if (HasActiveControlTracks())
        return true;
    return !mCurrentList.IsEmpty();
}

// Stops the active frame while keeping the track and its saved frames.
void cScriptCommandContext::StopTrack(int track)
{
    mTracks[track].SetTopFrameActive(0);
}

// Clears the active frames before releasing the rest of the playback state.
void cScriptCommandContext::ResetTrackFrames()
{
    for (int track = 0; track < 15; ++track)
        mTracks[track].ResetTopFrame();
    CleanupPlayback();
}

// Stops the current scripts and forgets the waiting ones.
void cScriptPlayback::StopAll()
{
    for (int i = 0; i < 3; ++i)
        mContexts[i].ResetTrackFrames();
    mQueue.Clear();
    Cleanup();
    Reset();
}

// Drops what is left of the current list and leaves the waiting ones in the queue.
void cScriptPlayback::SkipToNextList()
{
    for (int i = 0; i < 3; ++i)
        mContexts[i].ResetTrackFrames();
    mCurrentList.Clear();
    Cleanup();
}

// Installs a sequence at the active frame and returns its playback position to zero.
void cScriptCommandContext::StartTrackSequence(int track, cScriptTrackSequence* sequence)
{
    int frame = mTracks[track].mTopFrame;
    mTracks[track].mFrames[frame].mSequence = sequence;
    mTracks[track].mFrames[frame].mElapsed = 0.0f;
    mTracks[track].mFrames[frame].mStep = 0;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}

// Starts the current sequence over at its first command.
void cScriptCommandContext::RestartTrackStep(int track)
{
    int frame = mTracks[track].mTopFrame;
    mTracks[track].mFrames[frame].mElapsed = 0.0f;
    mTracks[track].mFrames[frame].mStep = 0;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}

// Gives the called script a frame on every track and enters it without replacing the caller.
void cScriptCommandContext::PushScript(unsigned int scriptHash)
{
    for (int track = 0; track < 15; ++track)
        ++mTracks[track].mTopFrame;
    EnterScript(scriptHash, false);
}

// Returns to the caller's frames and releases actors bound to the completed script.
void cScriptCommandContext::PopScript()
{
    int i;
    for (i = 0; i < 15; ++i) {
        if (mTracks[i].mTopFrame == 0)
            mTracks[i].ResetTopFrame();
        else
            --mTracks[i].mTopFrame;
    }
    for (i = 0; i < 13; ++i)
        ReleaseTrackActors(i + 2);
}

// Gets the actor bound to a track in the primary script context.
cPlayer* cScriptPlayback::GetTrackPlayer(int track)
{
    return mContexts[0].GetTrackPlayer(track);
}

// Supplies the player currently bound to the track.
cPlayer* cScriptCommandContext::GetTrackPlayer(int track)
{
    return mTracks[track].mActor.mPlayer;
}

// Supplies the script's actor or group selector for the track.
int cScriptCommandContext::GetTrackActorSelector(int track)
{
    return mTracks[track].mActor.mSelector;
}

// Finds who fills a field slot: now, or at the moment of the play that a replay shows.
cPlayer* cScriptCommandContext::GetScenePlayer(unsigned int slot)
{
    if (!mPresentationView->mReplay)
        return mScene->GetPlayer(slot);
    return mScene->mSamples.GetCachedPlayer(slot);
}

// Finds the actor for one of the selectors that scripts use. The two benches have no single actor.
cPlayer* cScriptCommandContext::FindActor(int selector)
{
    cScene* scene = mScene;
    cPlayer* actor = 0;
    switch (selector) {
    case SCRIPTACTOR_DEFENSE_PITCHER:
        actor = GetScenePlayer(0);
        break;
    case SCRIPTACTOR_DEFENSE_CATCHER:
        actor = GetScenePlayer(1);
        break;
    case SCRIPTACTOR_DEFENSE_FIRSTBASEMAN:
        actor = GetScenePlayer(2);
        break;
    case SCRIPTACTOR_DEFENSE_SECONDBASEMAN:
        actor = GetScenePlayer(3);
        break;
    case SCRIPTACTOR_DEFENSE_THIRDBASEMAN:
        actor = GetScenePlayer(4);
        break;
    case SCRIPTACTOR_DEFENSE_SHORTSTOP:
        actor = GetScenePlayer(5);
        break;
    case SCRIPTACTOR_DEFENSE_LEFTFIELDER:
        actor = GetScenePlayer(6);
        break;
    case SCRIPTACTOR_DEFENSE_CENTERFIELDER:
        actor = GetScenePlayer(7);
        break;
    case SCRIPTACTOR_DEFENSE_RIGHTFIELDER:
        actor = GetScenePlayer(8);
        break;
    case SCRIPTACTOR_DEFENSE_DH:
        break;
    case SCRIPTACTOR_OFFENSE_BATTER:
        actor = GetScenePlayer(9);
        break;
    case SCRIPTACTOR_OFFENSE_ONDECKBATTER: {
        cSceneTeam* team = &scene->mUnk6F8->mRoster->mTeams[scene->GetSide(3)];
        actor = fn_801A4A94(scene, fn_80097300(team, fn_80097190(team, 1)));
        break;
    }
    case SCRIPTACTOR_OFFENSE_RUNNERONFIRST:
        actor = GetScenePlayer(10);
        break;
    case SCRIPTACTOR_OFFENSE_RUNNERONSECOND:
        actor = GetScenePlayer(11);
        break;
    case SCRIPTACTOR_OFFENSE_RUNNERONTHIRD:
        actor = GetScenePlayer(12);
        break;
    case SCRIPTACTOR_OFFENSE_PITCHER:
        actor = scene->GetLineupPlayer(3, 0);
        break;
    case SCRIPTACTOR_OFFENSE_CATCHER:
        actor = scene->GetLineupPlayer(3, 1);
        break;
    case SCRIPTACTOR_OFFENSE_FIRSTBASEMAN:
        actor = scene->GetLineupPlayer(3, 2);
        break;
    case SCRIPTACTOR_OFFENSE_SECONDBASEMAN:
        actor = scene->GetLineupPlayer(3, 3);
        break;
    case SCRIPTACTOR_OFFENSE_THIRDBASEMAN:
        actor = scene->GetLineupPlayer(3, 4);
        break;
    case SCRIPTACTOR_OFFENSE_SHORTSTOP:
        actor = scene->GetLineupPlayer(3, 5);
        break;
    case SCRIPTACTOR_OFFENSE_LEFTFIELDER:
        actor = scene->GetLineupPlayer(3, 6);
        break;
    case SCRIPTACTOR_OFFENSE_CENTERFIELDER:
        actor = scene->GetLineupPlayer(3, 7);
        break;
    case SCRIPTACTOR_OFFENSE_RIGHTFIELDER:
        actor = scene->GetLineupPlayer(3, 8);
        break;
    case SCRIPTACTOR_OFFENSE_DH:
        actor = scene->GetLineupPlayer(3, 9);
        break;
    case SCRIPTACTOR_UMPIRE_HOME:
        actor = scene->GetUmpire(0);
        break;
    case SCRIPTACTOR_UMPIRE_FIRST:
        actor = scene->GetUmpire(1);
        break;
    case SCRIPTACTOR_UMPIRE_SECOND:
        actor = scene->GetUmpire(2);
        break;
    case SCRIPTACTOR_UMPIRE_THIRD:
        actor = scene->GetUmpire(3);
        break;
    case SCRIPTACTOR_CREATE_A_PLAYER:
        actor = scene->GetSinglePlayer();
        break;
    case SCRIPTACTOR_HOME_PITCHER:
        actor = scene->GetLineupPlayer(0, 0);
        break;
    case SCRIPTACTOR_HOME_CATCHER:
        actor = scene->GetLineupPlayer(0, 1);
        break;
    case SCRIPTACTOR_HOME_FIRSTBASE:
        actor = scene->GetLineupPlayer(0, 2);
        break;
    case SCRIPTACTOR_HOME_SECONDBASE:
        actor = scene->GetLineupPlayer(0, 3);
        break;
    case SCRIPTACTOR_HOME_THIRDBASE:
        actor = scene->GetLineupPlayer(0, 4);
        break;
    case SCRIPTACTOR_HOME_SHORTSTOP:
        actor = scene->GetLineupPlayer(0, 5);
        break;
    case SCRIPTACTOR_HOME_LEFTFIELDER:
        actor = scene->GetLineupPlayer(0, 6);
        break;
    case SCRIPTACTOR_HOME_CENTERFIELDER:
        actor = scene->GetLineupPlayer(0, 7);
        break;
    case SCRIPTACTOR_HOME_RIGHTFIELDER:
        actor = scene->GetLineupPlayer(0, 8);
        break;
    case SCRIPTACTOR_HOME_DH:
        actor = scene->GetLineupPlayer(0, 9);
        break;
    case SCRIPTACTOR_AWAY_PITCHER:
        actor = scene->GetLineupPlayer(1, 0);
        break;
    case SCRIPTACTOR_AWAY_CATCHER:
        actor = scene->GetLineupPlayer(1, 1);
        break;
    case SCRIPTACTOR_AWAY_FIRSTBASE:
        actor = scene->GetLineupPlayer(1, 2);
        break;
    case SCRIPTACTOR_AWAY_SECONDBASE:
        actor = scene->GetLineupPlayer(1, 3);
        break;
    case SCRIPTACTOR_AWAY_THIRDBASE:
        actor = scene->GetLineupPlayer(1, 4);
        break;
    case SCRIPTACTOR_AWAY_SHORTSTOP:
        actor = scene->GetLineupPlayer(1, 5);
        break;
    case SCRIPTACTOR_AWAY_LEFTFIELDER:
        actor = scene->GetLineupPlayer(1, 6);
        break;
    case SCRIPTACTOR_AWAY_CENTERFIELDER:
        actor = scene->GetLineupPlayer(1, 7);
        break;
    case SCRIPTACTOR_AWAY_RIGHTFIELDER:
        actor = scene->GetLineupPlayer(1, 8);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_1:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 1);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_2:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 2);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_3:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 3);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_4:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 4);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_5:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 5);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_6:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 6);
        break;
    case SCRIPTACTOR_DUGOUT_ACTOR_7:
        actor = scene->mUnk700->mBenchAI->GetPlayer(mPlayback->mTeam, 7);
        break;
    case SCRIPTACTOR_DUGOUT_MANAGER:
        actor = scene->GetTeamManager(0, mPlayback->mTeam);
        break;
    }
    return actor;
}

// Lets go of the track's actor, or of everyone on the bench it controlled.
void cScriptCommandContext::ReleaseTrackActors(int track)
{
    if (mTracks[track].mActor.mSelector == SCRIPTACTOR_ENTIRE_HOME_DUGOUT) {
        cBenchAI* bench = mScene->mUnk700->mBenchAI;
        for (int slot = 0; slot < 8; ++slot)
            ReleaseActor(bench->GetPlayer(0, slot));
    } else if (mTracks[track].mActor.mSelector == SCRIPTACTOR_ENTIRE_AWAY_DUGOUT) {
        cBenchAI* bench = mScene->mUnk700->mBenchAI;
        for (int slot = 0; slot < 8; ++slot)
            ReleaseActor(bench->GetPlayer(1, slot));
    } else {
        ReleaseActor(mTracks[track].mActor.mPlayer);
    }
    mTracks[track].mActor.mPlayer = 0;
    mTracks[track].mActor.mSelector = 0;
}

// Ends the scripted action and hands the actor back to the AI for his position.
void cScriptCommandContext::ReleaseActor(cPlayer* actor)
{
    if (actor) {
        actor->SetActions(0, 0);
        fn_8037EBE8(actor->mNodes618[0]);
        actor->mNodes618[0]->Unk803814A4(0.0f, 0, 0);
        actor->mFlag71C_1000 = 0;
        if (mScene->mUnk700)
            fn_8017C75C(actor->mScene->mUnk700, actor);
    }
}

// Enables script control of the actor, clears its actions, and permits a model pose.
void cScriptCommandContext::PrepareActor(cPlayer* actor)
{
    if (actor) {
        actor->mFlag71C_1000 = 1;
        actor->SetActions(0, 1);
        actor->SetModelNoPose(0);
        actor->SetActions(0, 1);
    }
}

// Puts the selected actor, or everyone on the selected bench, under the track's control.
void cScriptCommandContext::BindTrackActor(int track, int selector)
{
    if (selector == SCRIPTACTOR_ENTIRE_HOME_DUGOUT) {
        cBenchAI* bench = mScene->mUnk700->mBenchAI;
        for (int slot = 0; slot < 8; ++slot)
            PrepareActor(bench->GetPlayer(0, slot));
    } else if (selector == SCRIPTACTOR_ENTIRE_AWAY_DUGOUT) {
        cBenchAI* bench = mScene->mUnk700->mBenchAI;
        for (int slot = 0; slot < 8; ++slot)
            PrepareActor(bench->GetPlayer(1, slot));
    } else {
        cPlayer* actor = FindActor(selector);
        if (actor) {
            mTracks[track].mActor.mPlayer = actor;
            PrepareActor(actor);
        }
    }
    mTracks[track].mActor.mSelector = selector;
}

// Forgets the current list and its tracks.
void cScriptPlayback::Reset()
{
    mSkipCountdown = 0;
    for (int i = 0; i < 3; ++i)
        mContexts[i].InitializeTracks();
    mCurrentList.Clear();
    mPlaybackActive = IsActive();
}

// Resets every track to an inactive first frame with no assigned player.
void cScriptCommandContext::InitializeTracks()
{
    for (int track = 0; track < 15; ++track)
        mTracks[track].Reset();
}

// Draws the current scripts for all three contexts on successive lines.
void cScriptPlayback::DrawTrackStates()
{
    float y = 0.05f;
    for (int i = 0; i < 3; ++i)
        mContexts[i].DrawScriptId(&y);
}

// Registers a bank for playback and remembers the name when there is a free slot.
void cScriptCommandContext::QueueAnimationBank(char* name)
{
    for (int bank = 0; bank < 4; ++bank) {
        if (!strlen(mAnimationBanks[bank])) {
            strcpy(mAnimationBanks[bank], name);
            break;
        }
    }
    lbl_8061E978->LoadAnimationBank(name);
}

// Writes the hash of the current script on the screen and moves down a line.
void cScriptCommandContext::DrawScriptId(float* y)
{
    if (mScriptHash) {
        char text[32];
        sprintf(text, "Script ID: %X", mScriptHash);
        fn_80303BC4(0.44f, *y, text);
    }
    *y += 0.04f;
}

// Selects the next command and clears the time carried into it.
void cScriptCommandContext::AdvanceTrackStep(int track)
{
    int frame = mTracks[track].mTopFrame;
    ++mTracks[track].mFrames[frame].mStep;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}
