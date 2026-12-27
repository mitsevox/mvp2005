#include "common/script/scriptcrowdcameraflash.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/script/scriptcommandcontext.h"

// Registers the crowd flash command with the script tuning system.
cScriptCrowdCameraFlash::cScriptCrowdCameraFlash() : cScriptCommand(0x55486B13)
{
}

// Has the crowd take pictures of a home run or a strikeout.
void cScriptCrowdCameraFlash::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cTimelineSamples& samples = context->mScene->mSamples;
        if (samples.HasEvent(BALLEVENT_HOMERUN) || samples.HasEvent(BALLEVENT_STRIKEOUT))
            gCameraFlashes->Start(2, 300.0f);
    }
}

// Allocates a new crowd flash command from the game heap.
cTunables* cScriptCrowdCameraFlash::Create()
{
    return new (cMemHeap::sMain) cScriptCrowdCameraFlash;
}
