// Lets the controllers skip the scripts shown on the scene's main view.
#include "scriptinput.h"
#include "scriptcommandcontext.h"
#include "scriptpresentation.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "gc/exception/gameloop.h"

// The controls read while a script plays.
enum {
    CONTROL_SKIP = 0x5A,
    CONTROL_ARGUE = 0x5B,
    CONTROL_SWING = 0xB8
};

class cPresentationTransition;

extern "C" cPresentationTransition* fn_8031C6A8();
extern "C" void fn_8031C6C0(cPresentationTransition*, int, int, int);
void AdvanceControllerSamplesWithoutInput();

// Lets the controllers skip the scripts of one scene.
cScriptInput::cScriptInput(cTPScene* scene) : cAnimClient(0)
{
    mScene = scene;
}

// Skips the scripts when a player asks for it. A player whose side was just called out can also
// send the manager to argue, which skips them too.
void cScriptInput::ClientSlot5()
{
    bool allowed = !mScene->mReplay->IsActive() && !gFirstGameLoop->IsPaused() &&
                   gFirstGameLoop->GetExitCode() != 1;
    int playing = mScene->GetLayerPlayback(cTPScene::kMainLayer)->GetPlaybackActive();
    if (allowed && playing) {
        bool skip = IsSkipRequested();
        TeamSide side = GetManagerRequest();
        if (skip || side != NUM_TEAM_SIDES) {
            AdvanceControllerSamplesWithoutInput();
            SkipScripts();
        }
        if (skip && mScene->GetLayerPlayback(cTPScene::kMainLayer)->GetPlaybackActive() &&
            !mScene->GetLayerPlayback(cTPScene::kMainLayer)->mQueue.HasLists())
            fn_8031C6C0(fn_8031C6A8(), 1, 12, 0);
        if (side != NUM_TEAM_SIDES)
            mScene->mUnk700->StartArgument(side, 0);
    }
}

// Finds whether the scripts on the main view should end now: their time ran out, or a player who
// may skip them pressed a button. With nobody playing any controller may skip.
bool cScriptInput::IsSkipRequested()
{
    if (mScene->GetLayerPlayback(cTPScene::kMainLayer)->IsPlayingArgumentWalkup())
        return false;
    bool skip = false;
    int fielding = mScene->GetControllerSlot(4);
    int batting = mScene->GetControllerSlot(3);
    if (lbl_806192E0->mGames[0]->mSettings->mIsDemo == 1 &&
        mScene->GetLayerPlayback(cTPScene::kMainLayer)->mAutoSkipTime != -1.0f) {
        mScene->GetLayerPlayback(cTPScene::kMainLayer)->mAutoSkipTime -= 1.0f;
        skip = mScene->GetLayerPlayback(cTPScene::kMainLayer)->mAutoSkipTime < 0.0f;
    }
    if (fielding == -1 && batting == -1) {
        for (int slot = 0; slot < 4; ++slot) {
            if (IsControllerControlActive(slot, CONTROL_SKIP) ||
                IsControllerControlActive(slot, CONTROL_SWING)) {
                skip = true;
                break;
            }
        }
    } else {
        bool fieldingCanSkip = false;
        bool battingCanSkip = false;
        if (fielding != -1 && mScene->GetLayerPlayback(cTPScene::kMainLayer)->CanControllerSkip(4))
            fieldingCanSkip = true;
        if (batting != -1 && mScene->GetLayerPlayback(cTPScene::kMainLayer)->CanControllerSkip(3))
            battingCanSkip = true;
        if (fieldingCanSkip && (IsControllerControlActive(fielding, CONTROL_SKIP) ||
                                IsControllerControlActive(fielding, CONTROL_SWING)))
            skip = true;
        if (battingCanSkip && (IsControllerControlActive(batting, CONTROL_SKIP) ||
                               IsControllerControlActive(batting, CONTROL_SWING)))
            skip = true;
    }
    return skip;
}

// Finds the side whose player sends the manager out during a replay, or NUM_TEAM_SIDES when neither
// does.
TeamSide cScriptInput::GetManagerRequest()
{
    if (mScene->GetLayer(cTPScene::kMainLayer)->mReplay) {
        int controllers[2];
        controllers[TEAM_AWAY] = mScene->GetControllerSlot(1);
        controllers[TEAM_HOME] = mScene->GetControllerSlot(0);
        for (TeamSide side = TEAM_HOME; side < NUM_TEAM_SIDES; ++side) {
            if (mScene->mUnk700->CanArgue(side) && controllers[side] != -1 &&
                IsControllerControlActive(controllers[side], CONTROL_ARGUE))
                return side;
        }
    }
    return NUM_TEAM_SIDES;
}

// Skips what is on the main view and on its inset. Two scenes that play together are skipped
// together.
void cScriptInput::SkipScripts()
{
    if (mScene->GetRules()->mSplitScreen) {
        cTPScene* first = gFirstGameLoop->GetScene(0);
        cTPScene* second = gFirstGameLoop->GetScene(1);
        if (first)
            SkipPlayback(first->GetLayerPlayback(cTPScene::kMainLayer));
        if (second)
            SkipPlayback(second->GetLayerPlayback(cTPScene::kMainLayer));
    } else {
        SkipPlayback(mScene->GetLayerPlayback(cTPScene::kMainLayer));
        if (mScene->GetLayerPlayback(5)->GetPlaybackActive())
            SkipPlayback(mScene->GetLayerPlayback(5));
    }
}

// Starts the countdown to the skip. A replay that is about to open with a wipe gets the wipe now,
// and the time it needs to cover the screen.
void cScriptInput::SkipPlayback(cScriptPlayback* playback)
{
    if (!playback->IsSkipPending()) {
        int delay = 4;
        if (playback == playback->mScene->GetLayerPlayback(cTPScene::kMainLayer) && playback->IsTransitionNext()) {
            playback->SkipTransition();
            delay = 27;
        }
        playback->mSkipCountdown = delay;
    }
}
