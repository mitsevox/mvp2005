// Lets the controllers skip the scripts shown on the scene's main view.
#include "scriptinput.h"
#include "scriptcommandcontext.h"
#include "scriptpresentation.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/animation/animclientpool.h"

// The controls read while a script plays.
enum {
    CONTROL_SKIP = 0x5A,
    CONTROL_ARGUE = 0x5B,
    CONTROL_SWING = 0xB8
};

class cPresentationTransition;

extern "C" bool fn_8017CA14(cAIManager* manager, int side);
extern "C" void fn_8017CD04(cAIManager* manager, int side, int);
extern "C" cPresentationView* fn_801A04A8(cScene* scene, int view);
extern "C" cPresentationTransition* fn_8031C6A8();
extern "C" void fn_8031C6C0(cPresentationTransition*, int, int, int);
void AdvanceControllerSamplesWithoutInput();

cScriptInput::cScriptInput(cScene* scene) : cAnimClient(0)
{
    mScene = scene;
}

// Skips the scripts when a player asks for it. A player whose side was just called out can also
// send the manager to argue, which skips them too.
void cScriptInput::ClientSlot5()
{
    bool allowed = !mScene->mReplay->IsActive() && !lbl_8061B8C0->IsPaused() &&
                   lbl_8061B8C0->GetUnk20() != 1;
    int playing = fn_801A6D84(mScene, 1)->GetPlaybackActive();
    if (allowed && playing) {
        bool skip = IsSkipRequested();
        ScriptSide side = GetManagerRequest();
        if (skip || side != SCRIPTSIDE_NONE) {
            AdvanceControllerSamplesWithoutInput();
            SkipScripts();
        }
        if (skip && fn_801A6D84(mScene, 1)->GetPlaybackActive() &&
            !fn_801A6D84(mScene, 1)->mQueue.HasLists())
            fn_8031C6C0(fn_8031C6A8(), 1, 12, 0);
        if (side != SCRIPTSIDE_NONE)
            fn_8017CD04(mScene->mUnk700, side, 0);
    }
}

// Finds whether the scripts on the main view should end now: their time ran out, or a player who
// may skip them pressed a button. With nobody playing any controller may skip.
bool cScriptInput::IsSkipRequested()
{
    if (fn_801A6D84(mScene, 1)->IsPlayingArgumentWalkup())
        return false;
    bool skip = false;
    int fielding = mScene->GetControllerSlot(4);
    int batting = mScene->GetControllerSlot(3);
    if (lbl_806192E0->mSetup->mGameOptions->mAutoSkipScripts == 1 &&
        fn_801A6D84(mScene, 1)->mAutoSkipTime != -1.0f) {
        fn_801A6D84(mScene, 1)->mAutoSkipTime -= 1.0f;
        skip = fn_801A6D84(mScene, 1)->mAutoSkipTime < 0.0f;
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
        if (fielding != -1 && fn_801A6D84(mScene, 1)->CanControllerSkip(4))
            fieldingCanSkip = true;
        if (batting != -1 && fn_801A6D84(mScene, 1)->CanControllerSkip(3))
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

// Finds the side whose player sends the manager out during a replay.
ScriptSide cScriptInput::GetManagerRequest()
{
    if (fn_801A04A8(mScene, 1)->mReplaying) {
        int controllers[2];
        controllers[SCRIPTSIDE_HOME] = mScene->GetControllerSlot(1);
        controllers[SCRIPTSIDE_AWAY] = mScene->GetControllerSlot(0);
        for (ScriptSide side = SCRIPTSIDE_AWAY; side < SCRIPTSIDE_NONE; ++side) {
            if (fn_8017CA14(mScene->mUnk700, side) && controllers[side] != -1 &&
                IsControllerControlActive(controllers[side], CONTROL_ARGUE))
                return side;
        }
    }
    return SCRIPTSIDE_NONE;
}

// Skips what is on the main view and on its inset. Two scenes that play together are skipped
// together.
void cScriptInput::SkipScripts()
{
    if (fn_801A6DB8(mScene)->mUnk6C) {
        cScene* first = lbl_8061B8C0->GetScene(0);
        cScene* second = lbl_8061B8C0->GetScene(1);
        if (first)
            SkipPlayback(fn_801A6D84(first, 1));
        if (second)
            SkipPlayback(fn_801A6D84(second, 1));
    } else {
        SkipPlayback(fn_801A6D84(mScene, 1));
        if (fn_801A6D84(mScene, 5)->GetPlaybackActive())
            SkipPlayback(fn_801A6D84(mScene, 5));
    }
}

// Starts the countdown to the skip. A replay that is about to open with a wipe gets the wipe now,
// and the time it needs to cover the screen.
void cScriptInput::SkipPlayback(cScriptPlayback* playback)
{
    if (!playback->IsSkipPending()) {
        int delay = 4;
        if (playback == fn_801A6D84(playback->mScene, 1) && playback->IsTransitionNext()) {
            playback->SkipTransition();
            delay = 27;
        }
        playback->mSkipCountdown = delay;
    }
}
