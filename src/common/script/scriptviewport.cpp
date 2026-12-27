#include "common/script/scriptviewport.h"

#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"

// The viewport is hidden until the script selects and shows it.
cScriptViewport::cScriptViewport() : cScriptCommand(0x96C2CBDD), mVisible(false), mViewport(0)
{
}

// Registers the viewport's visibility and name.
void cScriptViewport::Register()
{
    AddBool("Visible", &mVisible, 0, 0);
    AddHash("Viewport", &mViewport, "cViewport");
}

// Shows the selected viewport or hides the view without changing its configuration.
void cScriptViewport::Begin(cScriptCommandContext* context, int, float, float, float)
{
    int visible = mVisible;
    cTPScene* scene = context->mScene;
    if (visible) {
        scene->GetLayer(cSceneBase::kMainLayer)->mVisible = 1;
        scene->GetLayer(cSceneBase::kMainLayer)->SetViewport(mViewport);
    } else {
        scene->GetLayer(cSceneBase::kMainLayer)->mVisible = visible;
    }
}

// No further updates are needed after a viewport change begins.
int cScriptViewport::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}

// Allocates a viewport command from the game heap.
cTunables* cScriptViewport::Create()
{
    return new (cMemHeap::sMain) cScriptViewport;
}
