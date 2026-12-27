#include "common/script/playerattributes.h"

#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"

// Leaves the three changes disabled until the script requests them.
cPlayerAttributes::cPlayerAttributes()
    : cScriptCommand(TYPE_ID), mNoDirt(false), mAttachBall(false), mDetachBall(false)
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

// The three flags require no sanitizing after their settings are loaded.
void cPlayerAttributes::OnLoaded(unsigned int nameHash)
{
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

// Creates a player-attribute command on the main heap.
cTunables* cPlayerAttributes::Create()
{
    return new (cMemHeap::sMain) cPlayerAttributes;
}
