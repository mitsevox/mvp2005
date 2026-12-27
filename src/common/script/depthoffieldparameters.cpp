#include "common/script/depthoffieldparameters.h"

#include "common/ai/scenes/scene.h"
#include "common/render/native_render_api.h"
#include "common/script/scriptcommandcontext.h"

const char* cDepthOfFieldParameters::sName = "cDepthOfFieldParameters";

// Starts with inactive depth of field and zeroed lens settings.
cDepthOfFieldParameters::cDepthOfFieldParameters() : cTunables(0x37EF0C2A)
{
    Reset();
}

// Disables the effect and clears its focal and blur settings.
void cDepthOfFieldParameters::Reset()
{
    mIsActive = false;
    mFocalLength = 0.0f;
    mAperture = 0.0f;
    mCameraTargetIsFocDist = false;
    mFocusDistance = 0.0f;
    mBlurStrength = 0.0f;
}

// Registers the lens parameters and depth-of-field display labels.
void cDepthOfFieldParameters::Register()
{
    BeginGroup("DOF");
    AddBool("IsActive", &mIsActive, 0, 0);
    AddFloat("FocalLength", &mFocalLength, "0,10000,0.5", 0);
    AddFloat("Aperture", &mAperture, "0,10000,0.5", 0);
    AddBool("CameraTargetIsFocDist", &mCameraTargetIsFocDist, 0, "0");
    AddFloat("FocusDistance", &mFocusDistance, "0,10000,0.5", 0);
    AddFloat("BlurStrength", &mBlurStrength, "0,10000,0.5", 0);
    EndGroup("DOF");
    AddLabel("UseDepthOfField", 0);
    AddLabel("UseDefaultDepthOfField", 0);
    AddLabel("VisualizeDepthOfField", 0);
}

// Allocates a new depth-of-field record from the game heap.
cTunables* cDepthOfFieldParameters::Create()
{
    return new (cMemHeap::sMain) cDepthOfFieldParameters;
}

// Looks up the depth-of-field settings selected by a script command.
cDepthOfFieldParameters* cDepthOfFieldParameters::Find(unsigned int name)
{
    return (cDepthOfFieldParameters*)cTunablesList::Get()->Find(0x37EF0C2A, name, 0);
}
