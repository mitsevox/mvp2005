#include "common/script/setcamera.h"

#include "common/camera/presentationcamera.h"
#include "common/script/scriptcommandcontext.h"

// The camera is selected by name when this command is configured.
cSetCamera::cSetCamera() : cScriptCommand(0x44DB939D), mCamName(0)
{
}

// Registers the camera selector and its allowed class names.
void cSetCamera::Register()
{
    AddHash("CamName", &mCamName, "cCameraBasic,cCameraPosition,cCameraPole,cCameraManual");
    AddString("ScriptInfo", 0, 0, "CamName");
}

// Leaves the configured camera name in place.
void cSetCamera::OnLoaded(unsigned int nameHash)
{
}

// Takes the events of the script before selecting the named camera.
void cSetCamera::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mPresentationView->mCamera;
    camera->TakeScriptArguments();
    camera->SetScriptCamera(1, mCamName);
}

// Allocates a new camera selection command from the game heap.
cTunables* cSetCamera::Create()
{
    return new (cMemHeap::sMain) cSetCamera;
}
