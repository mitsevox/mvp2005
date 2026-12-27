#include "common/script/pause.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Starts with no minimum wait or single-tick restriction.
cPause::cPause() : cScriptCommand(0xF4AC9506)
{
    mMinSeconds = 0.0f;
    mOnlyOneTick = false;
}

// Registers the pause mode and minimum duration.
void cPause::Register()
{
    AddBool("OnlyOneTick", &mOnlyOneTick, "", "0");
    AddFloat("MinSeconds", &mMinSeconds, "0,600,.01", 0);
    AddString("ScriptInfo", 0, 0, "OnlyOneTick,MinSeconds");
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

// Lets the script go on after one tick, after the shortest wait, or when a replay runs out of
// recording.
int cPause::Update(cScriptCommandContext* context, int, float start, float, float time)
{
    if (mOnlyOneTick)
        return start != time;

    cPresentationView* view = context->mPresentationView;
    if (view->mReplay) {
        float now = view->mTime;
        int lastFrame = context->mScene->mSamples.GetLastFrame(0);
        if (view != context->mScene->GetLayer(cTPScene::kInsetLayer))
            lastFrame -= 30;
        if ((int)(now * 60.0f) > lastFrame)
            return 1;
    }
    return start + mMinSeconds < time;
}

// Allocates a new pause command on the game heap.
cTunables* cPause::Create()
{
    return new (cMemHeap::sMain) cPause;
}
