#include "scriptflow.h"
#include "scriptcommandcontext.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/movementgoal.h"
#include "gamelib/gamelib.h"
#include <string.h>

extern const char* lbl_8061BE0C;
extern unsigned int lbl_8061BE20;
extern unsigned int lbl_8068B7D0;
extern unsigned int lbl_8068B7D8;
extern "C" int fn_801A4F40(cScene* scene);
extern "C" void fn_8016B8CC(cScriptPlayback* playback, unsigned int script);

// Retires a lone skippable action before appending the scripted action.
void SubmitScriptAction(cPlayer* player, cPlayerAction* action)
{
    cPlayerAction* active = player->mActions;
    if (active && CountLinkedActions(active) == 1 && fn_8027D670(active, player, 0))
        player->SetActions(0, 0);

    player->AppendActions(action, 1);
}

// Leaves the name of the script to start unset.
cSpawnProcess::cSpawnProcess() : cScriptCommand(lbl_8068B7D8), mScript(0)
{
}

// Releases the command's tuning record.
cSpawnProcess::~cSpawnProcess()
{
}

// Registers the script name and displays it in the command summary.
void cSpawnProcess::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Names the command that starts another script.
const char* cSpawnProcess::GetName()
{
    return "cSpawnProcess";
}

// Uses the script registry's cached command id.
unsigned int cSpawnProcess::GetTypeId()
{
    return lbl_8068B7D8;
}

// Allocates a script-start command on the main heap.
cTunables* cSpawnProcess::Create()
{
    return new (gMainHeap) cSpawnProcess;
}

// The registered script name requires no adjustment after loading.
void cSpawnProcess::Slot8()
{
}

// Starts the configured script in an available concurrent playback context.
void cSpawnProcess::Begin(cScriptCommandContext* context, int, float, float, float)
{
    fn_8016B8CC(context->mPlayback, mScript);
}

// Initializes the end-of-play command's tuning record.
cSimToEndOfPlay::cSimToEndOfPlay() : cScriptCommand(lbl_8068B7D0)
{
}

// Releases the command's tuning record.
cSimToEndOfPlay::~cSimToEndOfPlay()
{
}

// End-of-play simulation uses the current scene state and has no settings.
void cSimToEndOfPlay::Register()
{
}

// Names the end-of-play simulation command.
const char* cSimToEndOfPlay::GetName()
{
    return "cSimToEndOfPlay";
}

// Uses the script registry's cached command id.
unsigned int cSimToEndOfPlay::GetTypeId()
{
    return lbl_8068B7D0;
}

// Allocates an end-of-play command on the main heap.
cTunables* cSimToEndOfPlay::Create()
{
    return new (gMainHeap) cSimToEndOfPlay;
}

// The command has no loaded values to adjust.
void cSimToEndOfPlay::Slot8()
{
}

// Requests end-of-play simulation through the scene's current state.
void cSimToEndOfPlay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    fn_801A4F40(context->mScene);
}

// Holds the script until the scene clears the simulation flag.
int cSimToEndOfPlay::Update(cScriptCommandContext* context, int, float, float, float)
{
    return !context->mScene->mSimulateToEndOfPlay;
}

// Shares the argument script type hash across instances.
cPlayManagerArgumentScript::cPlayManagerArgumentScript()
    : cScriptCommand("cPlayManagerArgumentScript")
{
    if (!lbl_8061BE20)
        lbl_8061BE20 = HashString("cPlayManagerArgumentScript", 0);
}

// Releases the command's tuning record.
cPlayManagerArgumentScript::~cPlayManagerArgumentScript()
{
}

// The play manager supplies the arguments at execution.
void cPlayManagerArgumentScript::Register()
{
}

// Names the play manager argument command.
const char* cPlayManagerArgumentScript::GetName()
{
    return "cPlayManagerArgumentScript";
}

// Reports the cached argument command id.
unsigned int cPlayManagerArgumentScript::GetTypeId()
{
    return lbl_8061BE20;
}

// Allocates an argument command on the main heap.
cTunables* cPlayManagerArgumentScript::Create()
{
    return new (gMainHeap) cPlayManagerArgumentScript;
}

// Advances after the play manager handles the argument command.
int cPlayManagerArgumentScript::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}

// Gives the script record its registered tuning name.
const char* cScript::GetName()
{
    return "cScript";
}

// Tags the script record for tuning-list lookup.
unsigned int cScript::GetTypeId()
{
    return 0x916112DD;
}

// A script record has no extra action for this tuning hook.
void cScript::Slot8()
{
}

// Creates an empty script record on the main heap.
cTunables* cScript::Create()
{
    return new (gMainHeap) cScript;
}

// Finds a named script in the tuning registry.
cScript* cScript::Find(unsigned int name)
{
    return (cScript*)cTunablesList::Get()->Find(0x916112DD, name, 0);
}

// Provides the commands assigned to an actor track.
cScriptTrackSequence* cScript::GetActorTrackSequence(int track)
{
    return &mActorTracks[track].mSequence;
}

// Provides the activation setting for an actor track.
bool cScript::GetActorTrackEnabled(int track)
{
    return mActorTracks[track].mEnabled;
}

// Provides the configured actor selection for the track.
int cScript::GetActorTrackSelector(int track)
{
    return mActorTracks[track].mActorSelector;
}

// Starts with no subroutine queued by this command.
cGosub::cGosub() : cScriptCommand(0xF4115D88)
{
    mScript = 0;
}

// Cleans up the shared command state.
cGosub::~cGosub()
{
}

// Registers the subroutine to call and shows its name in the script summary.
void cGosub::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Gives the subroutine command its registered name.
const char* cGosub::GetName()
{
    return "cGosub";
}

// Identifies the subroutine command in the tuning list.
unsigned int cGosub::GetTypeId()
{
    return 0xF4115D88;
}

// Allocates a new subroutine command on the game heap.
cTunables* cGosub::Create()
{
    return new (gMainHeap) cGosub;
}

// Queues the configured subroutine for the executor.
void cGosub::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mPendingGosub = mScript;
}

// Advances the caller's track step before control transfers.
int cGosub::Update(cScriptCommandContext* context, int track, float, float, float)
{
    context->AdvanceTrackStep(track);
    return 0;
}

// Starts with no destination script set.
cGoto::cGoto() : cScriptCommand(0x0F275081)
{
    mScript = 0;
}

// Cleans up the shared command state.
cGoto::~cGoto()
{
}

// Registers the destination script and shows its name in the script summary.
void cGoto::Register()
{
    AddHash("Script", &mScript, "cScript");
    AddString("ScriptInfo", 0, 0, "Script");
}

// Gives the transfer command its registered name.
const char* cGoto::GetName()
{
    return "cGoto";
}

// Identifies the transfer command in the tuning list.
unsigned int cGoto::GetTypeId()
{
    return 0x0F275081;
}

// Allocates a new transfer command on the game heap.
cTunables* cGoto::Create()
{
    return new (gMainHeap) cGoto;
}

// Queues the configured script as the next destination.
void cGoto::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mPendingGoto = mScript;
}

// Holds before advancing while the direct transfer is pending.
int cGoto::Update(cScriptCommandContext*, int, float, float, float)
{
    return 0;
}

// Registers the loop command's tuning kind.
cLoop::cLoop() : cScriptCommand(0x0F2A0DC2)
{
}

// Cleans up the shared command state.
cLoop::~cLoop()
{
}

// A loop has no per-command settings.
void cLoop::Register()
{
}

// Gives the loop command its registered name.
const char* cLoop::GetName()
{
    return "cLoop";
}

// Identifies the loop command in the tuning list.
unsigned int cLoop::GetTypeId()
{
    return 0x0F2A0DC2;
}

// Allocates a new loop command on the game heap.
cTunables* cLoop::Create()
{
    return new (gMainHeap) cLoop;
}

// Clears the active step's counters and timing to restart it.
void cLoop::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    context->RestartTrackStep(track);
}

// Starts with no minimum wait or single-tick restriction.
cPause::cPause() : cScriptCommand(0xF4AC9506)
{
    mMinSeconds = 0.0f;
    mOnlyOneTick = false;
}

// Cleans up the shared command state.
cPause::~cPause()
{
}

// Registers the pause mode and minimum duration.
void cPause::Register()
{
    AddBool("OnlyOneTick", &mOnlyOneTick, "", "0");
    AddFloat("MinSeconds", &mMinSeconds, "0,600,.01", 0);
    AddString("ScriptInfo", 0, 0, "OnlyOneTick,MinSeconds");
}

// Gives the pause command its registered name.
const char* cPause::GetName()
{
    return "cPause";
}

// Identifies the pause command in the tuning list.
unsigned int cPause::GetTypeId()
{
    return 0xF4AC9506;
}

// Allocates a new pause command on the game heap.
cTunables* cPause::Create()
{
    return new (gMainHeap) cPause;
}

// Entering the pause does not change the executor before it is polled.
void cPause::Begin(cScriptCommandContext*, int, float, float, float)
{
}

// Reports one tick or the remaining minimum interval in seconds.
float cPause::GetRemainingTime(float elapsed)
{
    if (mOnlyOneTick)
        return 1.0f / 60.0f;

    float remaining = mMinSeconds - elapsed;
    if (!(remaining >= 0.0f))
        remaining = 0.0f;
    return remaining;
}

// Starts with no event, time offset, or break requirement.
cWait::cWait() : cScriptCommand(0x0F2FD99D)
{
    mTimeOffset = 0.0f;
    mWaitForSuitableBreak = false;
    mEvent = 0;
}

// Cleans up the shared command state.
cWait::~cWait()
{
}

// Exposes the event, timing offset, and suitable-break requirement.
void cWait::Register()
{
    AddEnum("Event", &mEvent, lbl_8061BE0C);
    AddBool("WaitForSuitableBreakInTheAction", &mWaitForSuitableBreak, 0, "0");
    AddFloat("TimeOffset", &mTimeOffset, "-10,10,.01", 0);
    AddString("ScriptInfo", 0, 0, "WaitForSuitableBreakInTheAction,Event,TimeOffset");
}

// Gives the event wait its registered name.
const char* cWait::GetName()
{
    return "cWait";
}

// Identifies the event wait in the tuning list.
unsigned int cWait::GetTypeId()
{
    return 0x0F2FD99D;
}

// Allocates a new event wait on the game heap.
cTunables* cWait::Create()
{
    return new (gMainHeap) cWait;
}

// Event waiting starts without changing the executor.
void cWait::Begin(cScriptCommandContext*, int, float, float, float)
{
}

// Registers the animation wait's tuning kind.
cWaitForAnimation::cWaitForAnimation() : cScriptCommand(0x3C5D0164)
{
}

// Cleans up the shared command state.
cWaitForAnimation::~cWaitForAnimation()
{
}

// The command uses the track's current actor with no settings of its own.
void cWaitForAnimation::Register()
{
}

// Gives the animation wait its registered name.
const char* cWaitForAnimation::GetName()
{
    return "cWaitForAnimation";
}

// Identifies the animation wait in the tuning list.
unsigned int cWaitForAnimation::GetTypeId()
{
    return 0x3C5D0164;
}

// Allocates a new animation wait on the game heap.
cTunables* cWaitForAnimation::Create()
{
    return new (gMainHeap) cWaitForAnimation;
}

// Holds this track while its actor has an outstanding action that cannot be skipped.
int cWaitForAnimation::Update(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (player) {
        cPlayerAction* action = player->mActions;
        if (action && (CountLinkedActions(action) != 1 || !fn_8027D670(action, player, 0)))
            return 0;
    }
    return 1;
}
// Starts with three empty animation bank names.
cScriptLoadAnimations::cScriptLoadAnimations() : cScriptCommand(0x339C4BD0)
{
    mBankToLoad[0][0] = 0;
    mBankToLoad[1][0] = 0;
    mBankToLoad[2][0] = 0;
}

// Cleans up the shared command state.
cScriptLoadAnimations::~cScriptLoadAnimations()
{
}

// Accepts up to three animation bank names.
void cScriptLoadAnimations::Register()
{
    AddString("BankToLoad1", mBankToLoad[0], 9, 0);
    AddString("BankToLoad2", mBankToLoad[1], 9, 0);
    AddString("BankToLoad3", mBankToLoad[2], 9, 0);
    AddString("ScriptInfo", 0, 0, "BankToLoad1,BankToLoad2,BankToLoad3");
}

// Gives the animation-bank command its registered name.
const char* cScriptLoadAnimations::GetName()
{
    return "cScriptLoadAnimations";
}

// Identifies the animation-bank command in the tuning list.
unsigned int cScriptLoadAnimations::GetTypeId()
{
    return 0x339C4BD0;
}

// Allocates a new animation-bank command on the game heap.
cTunables* cScriptLoadAnimations::Create()
{
    return new (gMainHeap) cScriptLoadAnimations;
}

// Loads each configured bank, leaving empty slots alone.
void cScriptLoadAnimations::Begin(cScriptCommandContext* context, int, float, float, float)
{
    if (strlen(mBankToLoad[0]))
        context->QueueAnimationBank(mBankToLoad[0]);
    if (strlen(mBankToLoad[1]))
        context->QueueAnimationBank(mBankToLoad[1]);
    if (strlen(mBankToLoad[2]))
        context->QueueAnimationBank(mBankToLoad[2]);
}

// The executor can advance after the command issues its load requests.
int cScriptLoadAnimations::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}
