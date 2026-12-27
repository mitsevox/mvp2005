#include "common/script/setdepthoffield.h"

#include "common/ai/scenes/scene.h"
#include "common/render/native_render_api.h"
#include "common/script/depthoffieldparameters.h"
#include "common/script/scriptcommandcontext.h"

// The depth-of-field record is selected by name when this command is configured.
cSetDepthOfField::cSetDepthOfField() : cScriptCommand(0x98373702), mDepthOfFieldParamName(0)
{
}

// Registers the name of the depth-of-field record a script can select.
void cSetDepthOfField::Register()
{
    AddHash("DepthOfFieldParamName", &mDepthOfFieldParamName, "cDepthOfFieldParameters");
    AddString("ScriptInfo", 0, 0, "DepthOfFieldParamName");
}

// Leaves the configured depth-of-field record name in place.
void cSetDepthOfField::OnLoaded(unsigned int nameHash)
{
}

// Gives the main view the named lens settings at once.
void cSetDepthOfField::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cDepthOfFieldParameters* from = cDepthOfFieldParameters::Find(mDepthOfFieldParamName);
        gRenderManager->GetDepthOfField().SetFrom(from);
    }
}

// Allocates a new depth-of-field command from the game heap.
cTunables* cSetDepthOfField::Create()
{
    return new (cMemHeap::sMain) cSetDepthOfField;
}
