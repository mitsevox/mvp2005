// The states of the gameplay camera that a blend can start from or end at.
const char* gGameplayCameraNames = "InPlay,BatterPitcher,Bunt,IntentionalWalk,";

#include "common/script/blendcameras.h"

#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/render/native_render_api.h"
#include "common/script/scriptcommandcontext.h"

// Starts without selected cameras, damping, a duration override or a blend curve.
cBlendCameras::cBlendCameras() : cScriptCommand(0xFFA19369)
{
    mCam1Name = 0;
    mCam2Name = 0;
    mUseGameplayCamera1 = false;
    mUseGameplayCamera2 = false;
    mUseSplineBlend = false;
    mSetDuration = false;
    mSnapOnStart = false;
    mDuration = 0.0f;
    mPosDamp = 0.0f;
    mPitchDamp = 0.0f;
    mHeadDamp = 0.0f;
    mRollDamp = 0.0f;
    mFOVDamp = 0.0f;
}

// Registers damping, duration, handheld settings and the two camera choices.
void cBlendCameras::Register()
{
    AddBool("SnapOnStart", &mSnapOnStart, "", "1");
    BeginGroup("Dampening");
    AddFloat("PosDamp", &mPosDamp, "0,1,0.001", "0");
    AddFloat("PitchDamp", &mPitchDamp, "0,1,0.001", "0");
    AddFloat("HeadDamp", &mHeadDamp, "0,1,0.001", "0");
    AddFloat("RollDamp", &mRollDamp, "0,1,0.001", "0");
    AddFloat("FOVDamp", &mFOVDamp, "0,1,0.001", "0");
    EndGroup("Dampening");
    BeginGroup("DurationOverride");
    AddBool("SetDuration", &mSetDuration, "", "0");
    AddFloat("Duration", &mDuration, "0,20,.001", "1");
    EndGroup("DurationOverride");
    mHandheld.Register(this);
    BeginGroup("StartCamera");
    AddHash("Cam1Name", &mCam1Name, "cCameraBasic,cCameraPole");
    BeginGroup("GameplayCamera");
    AddBool("UseGameplayCamera1", &mUseGameplayCamera1, "", "0");
    AddEnum("StartState", &mStartState, gGameplayCameraNames, 0);
    EndGroup("GameplayCamera");
    EndGroup("StartCamera");
    BeginGroup("EndCamera");
    AddHash("Cam2Name", &mCam2Name, "cCameraBasic,cCameraPole");
    BeginGroup("GameplayCamera");
    AddBool("UseGameplayCamera2", &mUseGameplayCamera2, "", "0");
    AddEnum("EndState", &mEndState, gGameplayCameraNames, 0);
    EndGroup("GameplayCamera");
    EndGroup("EndCamera");
    BeginGroup("SplineBlend");
    AddBool("UseSplineBlend", &mUseSplineBlend, "", "0");
    AddParsable("splinedata", "BlendSpline", &mBlendSpline, "Time,0,1,Percent,0,1");
    EndGroup("SplineBlend");
}

// Converts the configured state choices and drops the curve when blending is disabled.
void cBlendCameras::Slot8()
{
    ++mStartState;
    ++mEndState;
    if (!mUseSplineBlend)
        mBlendSpline.Clear();
}

// Takes the events of the script and applies the blend's handheld settings.
void cBlendCameras::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mPresentationView->mCamera;
    camera->TakeScriptArguments();
    camera->SetScriptMovement(0, 0, 0, &mHandheld, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1);
}

// Reports how much of the configured camera transition is left.
float cBlendCameras::GetRemainingTime(float elapsed)
{
    return mDuration - elapsed;
}

// Moves the camera along the transition, and ends early when a replay runs out of recording.
int cBlendCameras::Update(cScriptCommandContext* context, int, float start, float duration, float time)
{
    if (context->mPresentationView->mReplay) {
        int lastFrame = context->mScene->mSamples.GetLastFrame(0);
        float now = context->mPresentationView->GetTime();
        if ((int)(now * 60.0f) > lastFrame - 30)
            return 1;
    }
    if (mSetDuration)
        duration = mDuration;

    cPresentationCamera* camera = context->mPresentationView->mCamera;
    float elapsed = (time - start) / duration;
    elapsed = CLAMP(elapsed, 0.0f, 1.0f);
    float blend;
    if (mUseSplineBlend) {
        blend = mBlendSpline.Evaluate(elapsed);
        blend = CLAMP(blend, 0.0f, 1.0f);
    } else {
        blend = elapsed;
    }

    unsigned int startCamera = mCam1Name;
    unsigned int endCamera = mCam2Name;
    if (mUseGameplayCamera1)
        startCamera = HashString(camera->GetStateCameraName(mStartState), 0);
    if (mUseGameplayCamera2)
        endCamera = HashString(camera->GetStateCameraName(mEndState), 0);
    camera->SetScriptMovement(1, startCamera, endCamera, &mHandheld, blend, mPosDamp, mPitchDamp,
                              mHeadDamp, mRollDamp, mFOVDamp, mSnapOnStart);
    return time >= start + duration;
}

// Allocates a camera transition command from the game heap.
cTunables* cBlendCameras::Create()
{
    return new (gMainHeap) cBlendCameras;
}
