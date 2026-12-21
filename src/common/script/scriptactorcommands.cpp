// These actor commands share the script object. Their original inner file edges are open.
#include "common/script/scriptactorcommands.h"
#include "common/ai/bench/benchai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptflow.h"

extern const char* lbl_8061BD80;
extern const char* lbl_8061BD84;

extern "C" int fn_80097190(cSceneTeam* team, int relativeIndex);
extern "C" int fn_80097300(cSceneTeam* team, int lineupIndex);
// Builds the action that makes an umpire turn to a point and give a signal.
extern "C" cPlayerAction* fn_801B9438(cPlayer* umpire, int signal, COORD3 facing);

// Registers the on-deck assignment with the tuning system.
cAssignOnDeckBatter::cAssignOnDeckBatter() : cScriptCommand(TYPE_ID)
{
}

// Creates an on-deck assignment on the main heap.
cTunables* cAssignOnDeckBatter::Create()
{
    return new (gMainHeap) cAssignOnDeckBatter;
}

// Sends the next batter in the line-up to the on-deck circle.
void cAssignOnDeckBatter::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cScene* scene = context->mScene;
    cSceneRoster* roster = scene->mUnk6F8->mRoster;
    int side = roster->GetBattingSide();
    cSceneTeam* team = &roster->mTeams[side];
    cPlayer* batter = scene->GetPlayerByID(side, fn_80097300(team, fn_80097190(team, 1)));
    context->mScene->mUnk700->mBenchAI->AssignOnDeckBatter(batter);
}

// Starts with an empty string for the text command.
cDebugPrint::cDebugPrint() : cScriptCommand(TYPE_ID)
{
    mText[0] = '\0';
}

// Exposes the bounded text and uses its key as the script summary.
void cDebugPrint::Register()
{
    AddString("Text", mText, sizeof(mText) - 1, 0);
    AddString("ScriptInfo", 0, 0, "Text");
}

// The runtime command advances without emitting its authored diagnostic.
void cDebugPrint::Begin(cScriptCommandContext*, int, float, float, float)
{
}

// Keeps the text terminated after loading its authored value.
void cDebugPrint::Slot8()
{
    mText[sizeof(mText) - 1] = '\0';
}

// Creates a text command on the main heap.
cTunables* cDebugPrint::Create()
{
    return new (gMainHeap) cDebugPrint;
}

// Leaves the animation unspecified until the script supplies a key.
cPlayAnimation::cPlayAnimation() : cScriptCommand(TYPE_ID), mAnimationState(0)
{
}

// Releases the inherited script command.
cPlayAnimation::~cPlayAnimation()
{
}

// Registers the named animation state to play.
void cPlayAnimation::Register()
{
    AddHash("AnimationState", &mAnimationState, "cState");
    AddString("ScriptInfo", 0, 0, "AnimationState");
}

// Gives the animation command its registered name.
const char* cPlayAnimation::GetName()
{
    return "cPlayAnimation";
}

// Identifies the animation command in the tuning registry.
unsigned int cPlayAnimation::GetTypeId()
{
    return TYPE_ID;
}

// Makes the player on this track play the named animation.
void cPlayAnimation::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mAnimationState) {
        cPlayer* player = context->GetTrackPlayer(track);
        if (player) {
            cPlayerAction* action = player->TakePooledActions(1);
            action->StartAnimation(mAnimationState);
            SubmitScriptAction(player, action);
        }
    }
}

// Creates an animation command on the main heap.
cTunables* cPlayAnimation::Create()
{
    return new (gMainHeap) cPlayAnimation;
}

// Leaves the three changes disabled until the script requests them.
cPlayerAttributes::cPlayerAttributes()
    : cScriptCommand(TYPE_ID), mNoDirt(false), mAttachBall(false), mDetachBall(false)
{
}

// Releases the inherited script command.
cPlayerAttributes::~cPlayerAttributes()
{
}

// Registers the script's dirt and ball handling options.
void cPlayerAttributes::Register()
{
    AddBool("NoDirt", &mNoDirt, "", "0");
    AddBool("AttachBall", &mAttachBall, "", "0");
    AddBool("DetatchBall", &mDetachBall, "", "0");
    AddString("ScriptInfo", 0, 0, "NoDirt, AttachBall, DetachBall");
}

// Gives the player-attribute command its registered name.
const char* cPlayerAttributes::GetName()
{
    return "cPlayerAttributes";
}

// Identifies the player-attribute command in the tuning registry.
unsigned int cPlayerAttributes::GetTypeId()
{
    return TYPE_ID;
}

// Applies the selected dirt and ball handling changes to the player on this track.
void cPlayerAttributes::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    cPlayer* player = context->GetTrackPlayer(track);
    if (mNoDirt) {
        player->mAppearance.ClearDirt();
    }
    if (mAttachBall) {
        cBallActor* ball = context->mScene->mBall;
        ball->AttachToPlayer(player);
        ball->SetModelNoPose(0);
    }
    if (mDetachBall)
        context->mScene->mBall->AttachToPlayer(0);
}

// The three flags require no sanitizing after their settings are loaded.
void cPlayerAttributes::Slot8()
{
}

// Creates a player-attribute command on the main heap.
cTunables* cPlayerAttributes::Create()
{
    return new (gMainHeap) cPlayerAttributes;
}

// Leaves the umpire signal unspecified until the script selects one.
cScriptUmpireSignal::cScriptUmpireSignal() : cScriptCommand(TYPE_ID), mUmpireSignal(0)
{
}

// Exposes the existing umpire signal choices by name.
void cScriptUmpireSignal::Register()
{
    AddEnum("UmpireSignal", &mUmpireSignal, lbl_8061BD84);
}

// Has the umpire on this track turn to home plate and give the selected signal.
void cScriptUmpireSignal::Begin(cScriptCommandContext* context, int track, float, float, float)
{
    if (mUmpireSignal) {
        cPlayer* umpire = context->GetTrackPlayer(track);
        if (umpire)
            SubmitScriptAction(umpire, fn_801B9438(umpire, mUmpireSignal, GetBasePosition(3)));
    }
}

// Creates an umpire command on the main heap.
cTunables* cScriptUmpireSignal::Create()
{
    return new (gMainHeap) cScriptUmpireSignal;
}

// Waits on the active actor set until the script requests one actor.
cWaitForActiveActors::cWaitForActiveActors()
    : cScriptCommand(TYPE_ID), mWaitForSpecificActor(false), mWaitActor(0)
{
}

// Releases the inherited script command.
cWaitForActiveActors::~cWaitForActiveActors()
{
}

// Registers the optional actor that must finish before the script continues.
void cWaitForActiveActors::Register()
{
    AddBool("WaitForSpecificActor", &mWaitForSpecificActor, "", "0");
    AddEnum("WaitActor", &mWaitActor, lbl_8061BD80);
}

// Gives the actor-wait command its registered name.
const char* cWaitForActiveActors::GetName()
{
    return "cWaitForActiveActors";
}

// Identifies the actor-wait command in the tuning registry.
unsigned int cWaitForActiveActors::GetTypeId()
{
    return TYPE_ID;
}

// The actor selection requires no sanitizing after its settings are loaded.
void cWaitForActiveActors::Slot8()
{
}

// Holds the script until every actor, or the one the script names, has run out of commands and
// finished its last animation.
int cWaitForActiveActors::Update(cScriptCommandContext* context, int, float, float, float)
{
    if (!mWaitForSpecificActor) {
        for (int i = 0; i < 13; ++i) {
            int track = i + 2;
            if (context->IsTrackActive(track))
                return 0;
            cPlayer* player = context->GetTrackPlayer(track);
            if (player && (player->mActions
                    || ((cPlayerNode618*)player->mNodes618[0])->GetAnimationTime(0) < 1.0f))
                return 0;
        }
        return 1;
    }
    for (int i = 0; i < 13; ++i) {
        int track = i + 2;
        if (context->GetTrackActorSelector(track) == mWaitActor) {
            if (!context->IsTrackActive(track)) {
                cPlayer* player = context->GetTrackPlayer(track);
                if (player && !player->mActions && ((cPlayerNode618*)player->mNodes618[0])->GetAnimationTime(0) >= 1.0f)
                    return 1;
            }
            break;
        }
    }
    return 0;
}

// Creates an actor wait command on the main heap.
cTunables* cWaitForActiveActors::Create()
{
    return new (gMainHeap) cWaitForActiveActors;
}
