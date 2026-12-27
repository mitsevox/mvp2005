#include "common/script/scriptpip.h"

#include "common/ai/scenes/scene.h"
#include "common/camera/presentationcamera.h"
#include "common/script/scriptcommandcontext.h"

// Hides picture-in-picture until the script supplies viewport and script names.
cScriptPIP::cScriptPIP() : cScriptCommand(0x2C1A5FC6)
{
    mVisible = false;
    mMainViewport = 0;
    mPIPScriptName = 0;
    mPIPViewport = 0;
}

// Registers visibility, the two viewports and the nested script.
void cScriptPIP::Register()
{
    AddBool("Visible", &mVisible, 0, 0);
    BeginGroup("Viewports");
    AddHash("MainViewport", &mMainViewport, "cViewport");
    AddHash("PIPViewport", &mPIPViewport, "cViewport");
    EndGroup("Viewports");
    BeginGroup("Script");
    AddHash("PIPScriptName", &mPIPScriptName, "cScript");
    EndGroup("Script");
}

// Applies the picture-in-picture settings to the scene's primary camera.
void cScriptPIP::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mScene->GetLayerCamera(cSceneBase::kMainLayer);
    camera->SetPictureInPicture(mVisible, mMainViewport, mPIPViewport, mPIPScriptName);
}

// The dispatcher waits until the end of this command's interval.
int cScriptPIP::Update(cScriptCommandContext*, int, float start, float duration, float time)
{
    return time >= start + duration;
}

// Allocates a picture-in-picture command from the game heap.
cTunables* cScriptPIP::Create()
{
    return new (cMemHeap::sMain) cScriptPIP;
}
