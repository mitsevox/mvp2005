#include "common/script/blenddepthoffield.h"

#include "common/ai/scenes/scene.h"
#include "common/render/native_render_api.h"
#include "common/script/depthoffieldparameters.h"
#include "common/script/scriptcommandcontext.h"

// Clears the two depth-of-field selectors and disables the blend curve.
cBlendDepthOfField::cBlendDepthOfField() : cScriptCommand(0x3003FE5B)
{
    mStart = 0;
    mEnd = 0;
    mUseSplineBlend = false;
}

// Registers the blend endpoints and the optional interpolation curve.
void cBlendDepthOfField::Register()
{
    AddHash("Start", &mStart, "cDepthOfFieldParameters");
    AddHash("End", &mEnd, "cDepthOfFieldParameters");
    BeginGroup("SplineBlend");
    AddBool("UseSplineBlend", &mUseSplineBlend, "", "0");
    AddParsable("splinedata", "BlendSpline", &mBlendSpline, "Time,0,1,Percent,0,1");
    EndGroup("SplineBlend");
    AddString("ScriptInfo", 0, 0, "DepthOfFieldParamName");
}

// Keeps the configured endpoints and blend curve between uses.
void cBlendDepthOfField::OnLoaded(unsigned int nameHash)
{
}

// Puts the main view between the two lens settings, still fully at the first.
void cBlendDepthOfField::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cDepthOfFieldParameters* from = cDepthOfFieldParameters::Find(mStart);
        cDepthOfField& depthOfField = gRenderManager->GetDepthOfField();
        depthOfField.SetFrom(from);
        depthOfField.SetTo(cDepthOfFieldParameters::Find(mEnd));
        depthOfField.SetBlend(0.0f);
    }
}

// Moves the main view's lens from the first setting to the second.
int cBlendDepthOfField::Update(cScriptCommandContext*, int, float start, float duration, float time)
{
    float elapsed = (time - start) / duration;
    elapsed = CLAMP(elapsed, 0.0f, 1.0f);
    float blend;
    if (mUseSplineBlend) {
        blend = mBlendSpline.Evaluate(elapsed);
        blend = CLAMP(blend, 0.0f, 1.0f);
    } else {
        blend = elapsed;
    }
    gRenderManager->GetDepthOfField().SetBlend(blend);
    return time >= start + duration;
}

// Allocates a depth-of-field blend command from the game heap.
cTunables* cBlendDepthOfField::Create()
{
    return new (cMemHeap::sMain) cBlendDepthOfField;
}
