#include "common/script/gosubrandom.h"

#include "common/animation/chooser.h"
#include "common/script/scriptcommandcontext.h"

extern bool gOverRideCameraSelection;
extern int gCameraSelection;

// Starts with every subroutine choice disabled.
cGosubRandom::cGosubRandom() : cScriptCommand(gGosubRandomType)
{
}

// Gives each possible subroutine its own enable flag and script name.
void cGosubRandom::Register()
{
    char label[64];
    for (int i = 0; i < 8; ++i) {
        int number = i + 1;
        sprintf(label, "Script%d", number);
        BeginGroup(label);
        sprintf(label, "UseScript%d", number);
        AddBool(label, &mOptions[i].mEnabled, 0, "0");
        sprintf(label, "ScriptName%d", number);
        AddHash(label, &mOptions[i].mScript, "cScript");
        sprintf(label, "Script%d", number);
        EndGroup(label);
    }
}

// Queues one enabled subroutine, applying the configured choice override when present.
void cGosubRandom::Begin(cScriptCommandContext* context, int, float, float, float)
{
    int count = 0;
    for (int i = 0; i < 8; ++i) {
        if (mOptions[i].mEnabled)
            ++count;
    }

    if (count > 0) {
        int choice = context->mScene->mRandom->Random(count,
            "/mvp2004/source/common/script/gosubrandom.cpp", 92);
        if (gOverRideCameraSelection) {
            choice = gCameraSelection - 1;
            choice = CLAMP(choice, 0, count - 1);
        }

        int enabled = 0;
        for (int i = 0; i < 8; ++i) {
            if (mOptions[i].mEnabled) {
                if (enabled == choice) {
                    context->mPendingGosub = mOptions[i].mScript;
                    break;
                }
                ++enabled;
            }
        }
    }
}

// Saves the next track step before entering the selected subroutine.
int cGosubRandom::Update(cScriptCommandContext* context, int track, float, float, float)
{
    context->AdvanceTrackStep(track);
    return 0;
}

// Allocates a random subroutine command on the game heap.
cTunables* cGosubRandom::Create()
{
    return new (gMainHeap) cGosubRandom;
}
