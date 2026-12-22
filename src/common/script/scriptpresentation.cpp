#include "scriptpresentation.h"
#include "scriptcommandcontext.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/camera/presentationcamera.h"
#include "unk/native_render_api.h"

class cPresentationTransition;

extern const char* lbl_8061BE14;
extern "C" void fn_802D5618(cPresentationCamera*);
extern "C" void fn_802D57E4(cPresentationCamera*, int, unsigned int, unsigned int, unsigned int);
extern "C" void fn_802D59C0(cPresentationCamera*, int, unsigned int);
extern "C" void fn_802D5A64(cPresentationCamera*, int, unsigned int, unsigned int,
                           const cCameraHandheldSettings*, float, float, float,
                           float, float, float, int);
extern "C" cPresentationTransition* fn_8031C6A8();
extern "C" void fn_8031C6C0(cPresentationTransition*, int, int, int);
extern "C" void fn_8031E1A0(cPresentationView*, unsigned int);
extern "C" void fn_80185D80(cStadiumScoreboard*);
extern "C" int GetRegisteredAnimOwnerIndex(cAnimClient* client);
extern "C" void fn_80328E50(int owner, int, int);
// Starts one of the ballpark's particle effects.
extern "C" void fn_8030D28C(cParticleManager* particles, int effect);
// Sets off the crowd's camera flashes.
extern "C" void fn_802B2518(void* crowd, int, float);
extern void* lbl_8061EA74;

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

// Converts the configured state choices and drops the curve when blending is disabled.
void cBlendCameras::Slot8()
{
    ++mStartState;
    ++mEndState;
    if (!mUseSplineBlend)
        mBlendSpline.Clear();
}

// Releases the camera blend's embedded spline.
cBlendCameras::~cBlendCameras()
{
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
    AddEnum("StartState", &mStartState, lbl_8061BE14, 0);
    EndGroup("GameplayCamera");
    EndGroup("StartCamera");
    BeginGroup("EndCamera");
    AddHash("Cam2Name", &mCam2Name, "cCameraBasic,cCameraPole");
    BeginGroup("GameplayCamera");
    AddBool("UseGameplayCamera2", &mUseGameplayCamera2, "", "0");
    AddEnum("EndState", &mEndState, lbl_8061BE14, 0);
    EndGroup("GameplayCamera");
    EndGroup("EndCamera");
    BeginGroup("SplineBlend");
    AddBool("UseSplineBlend", &mUseSplineBlend, "", "0");
    AddParsable("splinedata", "BlendSpline", &mBlendSpline, "Time,0,1,Percent,0,1");
    EndGroup("SplineBlend");
}

// Captures the current camera state and applies the blend's handheld settings.
void cBlendCameras::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mPresentationView->mCamera;
    fn_802D5618(camera);
    fn_802D5A64(camera, 0, 0, 0, &mHandheld, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1);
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
    fn_802D5A64(camera, 1, startCamera, endCamera, &mHandheld, blend, mPosDamp, mPitchDamp,
                mHeadDamp, mRollDamp, mFOVDamp, mSnapOnStart);
    return time >= start + duration;
}

// Reports how much of the configured camera transition is left.
float cBlendCameras::GetRemainingTime(float elapsed)
{
    return mDuration - elapsed;
}

// Allocates a camera transition command from the game heap.
cTunables* cBlendCameras::Create()
{
    return new (gMainHeap) cBlendCameras;
}

// Names the camera transition for the tuning system.
const char* cBlendCameras::GetName()
{
    return "cBlendCameras";
}

// Identifies camera transition commands in the tuning list.
unsigned int cBlendCameras::GetTypeId()
{
    return 0xFFA19369;
}

// Registers the stop-saving command with the script tuning system.
cScriptStopSavingReplay::cScriptStopSavingReplay() : cScriptCommand(0xF5F663D8)
{
}

// The stop-saving command has no tunable fields.
void cScriptStopSavingReplay::Register()
{
}

// Supplies the name used by script authors.
const char* cScriptStopSavingReplay::GetName()
{
    return "cScriptStopSavingReplay";
}

// Identifies the stop-saving command in the tuning list.
unsigned int cScriptStopSavingReplay::GetTypeId()
{
    return 0xF5F663D8;
}

// Keeps what has been recorded so far: from here on a second, short recording runs beside it.
void cScriptStopSavingReplay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    context->mScene->mSamples.ActivateSecondaryBuffer();
}

// Allocates a new stop-saving command from the game heap.
cTunables* cScriptStopSavingReplay::Create()
{
    return new (gMainHeap) cScriptStopSavingReplay;
}

// There is no command state to reset.
void cScriptStopSavingReplay::Slot8()
{
}

// Registers the crowd flash command with the script tuning system.
cScriptCrowdCameraFlash::cScriptCrowdCameraFlash() : cScriptCommand(0x55486B13)
{
}

// The crowd flash command has no tunable fields.
void cScriptCrowdCameraFlash::Register()
{
}

// Supplies the name used by script authors.
const char* cScriptCrowdCameraFlash::GetName()
{
    return "cScriptCrowdCameraFlash";
}

// Identifies the crowd flash command in the tuning list.
unsigned int cScriptCrowdCameraFlash::GetTypeId()
{
    return 0x55486B13;
}

// Has the crowd take pictures of a home run or a strikeout.
void cScriptCrowdCameraFlash::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cTimelineSamples& samples = context->mScene->mSamples;
        if (samples.HasEvent(BALLEVENT_HOMERUN) || samples.HasEvent(BALLEVENT_STRIKEOUT))
            fn_802B2518(lbl_8061EA74, 2, 300.0f);
    }
}

// Allocates a new crowd flash command from the game heap.
cTunables* cScriptCrowdCameraFlash::Create()
{
    return new (gMainHeap) cScriptCrowdCameraFlash;
}

// There is no command state to reset.
void cScriptCrowdCameraFlash::Slot8()
{
}

// Registers the home run celebration command with the script tuning system.
cHomerunCelebration::cHomerunCelebration() : cScriptCommand(0xECDFF60E)
{
}

// Gives the celebration command its registered name.
const char* cHomerunCelebration::GetName()
{
    return "cHomerunCelebration";
}

// The celebration command has no tunable fields.
void cHomerunCelebration::Register()
{
}

// Identifies the celebration command in the tuning list.
unsigned int cHomerunCelebration::GetTypeId()
{
    return 0xECDFF60E;
}

// Allocates a new celebration command from the game heap.
cTunables* cHomerunCelebration::Create()
{
    return new (gMainHeap) cHomerunCelebration;
}

// There is no command state to reset.
void cHomerunCelebration::Slot8()
{
}

// Cues the stadium scoreboard to start its celebration display.
void cHomerunCelebration::Begin(cScriptCommandContext* context, int, float, float, float)
{
    fn_80185D80(context->mScene->mScoreboard);
}

// Starts with the first home run fireworks effect.
cScriptParticleEffect::cScriptParticleEffect() : cScriptCommand(0x1A5105BE), mEffectType(1)
{
}

// Lists the particle effects that a script can invoke.
void cScriptParticleEffect::Register()
{
    BeginGroup("ParticleEffectName");
    AddEnum("ParticleEffectType", &mEffectType,
            "fx_persistent,fx_homerun_fireworks_01,fx_homerun_fireworks_02,fx_homerun_fireworks_03,"
            "fx_eog_fireworks_01,fx_eog_ws_fireworks_01,fx_eog_ws_fireworks_02,fx_eog_ws_fireworks_03,"
            "fx_eog_ws_fireworks_04,fx_fireworks_05,fx_fireworks_06,fx_dustslide,fx_dustslide2,"
            "fx_dustslide3,fx_explode,fx_hit,fx_test_system,", 0);
    EndGroup("ParticleEffectName");
}

// Supplies the name used by script authors.
const char* cScriptParticleEffect::GetName()
{
    return "cScriptParticleEffect";
}

// Identifies the particle effect command in the tuning list.
unsigned int cScriptParticleEffect::GetTypeId()
{
    return 0x1A5105BE;
}

// Starts the selected effect in the ballpark.
void cScriptParticleEffect::Begin(cScriptCommandContext* context, int, float, float, float)
{
    fn_8030D28C(context->mScene->mParticles, mEffectType);
}

// Allocates a new particle effect command from the game heap.
cTunables* cScriptParticleEffect::Create()
{
    return new (gMainHeap) cScriptParticleEffect;
}

// Leaves the configured particle effect selected.
void cScriptParticleEffect::Slot8()
{
}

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

// Supplies the name used by script authors.
const char* cSetCamera::GetName()
{
    return "cSetCamera";
}

// Identifies the camera selection command in the tuning list.
unsigned int cSetCamera::GetTypeId()
{
    return 0x44DB939D;
}

// Allocates a new camera selection command from the game heap.
cTunables* cSetCamera::Create()
{
    return new (gMainHeap) cSetCamera;
}

// Leaves the configured camera name in place.
void cSetCamera::Slot8()
{
}

// Captures the current camera state before selecting the named camera.
void cSetCamera::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mPresentationView->mCamera;
    fn_802D5618(camera);
    fn_802D59C0(camera, 1, mCamName);
}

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

// Supplies the name used by script authors.
const char* cSetDepthOfField::GetName()
{
    return "cSetDepthOfField";
}

// Identifies the depth-of-field selection command in the tuning list.
unsigned int cSetDepthOfField::GetTypeId()
{
    return 0x98373702;
}

// Gives the main view the named lens settings at once.
void cSetDepthOfField::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cDepthOfFieldParameters* from = cDepthOfFieldParameters::Find(mDepthOfFieldParamName);
        lbl_8061FEDC->GetDepthOfField().SetFrom(from);
    }
}

// Allocates a new depth-of-field command from the game heap.
cTunables* cSetDepthOfField::Create()
{
    return new (gMainHeap) cSetDepthOfField;
}

// Leaves the configured depth-of-field record name in place.
void cSetDepthOfField::Slot8()
{
}

// Named depth-of-field settings selected by scripted camera commands.
extern const char* lbl_8061BE18;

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

// Returns the depth-of-field record name held by the tuning system.
const char* cDepthOfFieldParameters::GetName()
{
    return lbl_8061BE18;
}

// Identifies depth-of-field records in the tuning list.
unsigned int cDepthOfFieldParameters::GetTypeId()
{
    return 0x37EF0C2A;
}

// Allocates a new depth-of-field record from the game heap.
cTunables* cDepthOfFieldParameters::Create()
{
    return new (gMainHeap) cDepthOfFieldParameters;
}

// Looks up the depth-of-field settings selected by a script command.
cDepthOfFieldParameters* cDepthOfFieldParameters::Find(unsigned int name)
{
    return (cDepthOfFieldParameters*)cTunablesList::Get()->Find(0x37EF0C2A, name, 0);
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

// Hides picture-in-picture until the script supplies viewport and script names.
cScriptPIP::cScriptPIP() : cScriptCommand(0x2C1A5FC6)
{
    mVisible = false;
    mMainViewport = 0;
    mPIPScriptName = 0;
    mPIPViewport = 0;
}

// Releases the shared script tuning record.
cScriptPIP::~cScriptPIP()
{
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

// Names the picture-in-picture script command.
const char* cScriptPIP::GetName()
{
    return "cScriptPIP";
}

// Identifies picture-in-picture commands in the tuning list.
unsigned int cScriptPIP::GetTypeId()
{
    return 0x2C1A5FC6;
}

// Allocates a picture-in-picture command from the game heap.
cTunables* cScriptPIP::Create()
{
    return new (gMainHeap) cScriptPIP;
}

// Applies the picture-in-picture settings to the scene's primary camera.
void cScriptPIP::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationCamera* camera = context->mScene->GetLayerCamera(cSceneBase::kMainLayer);
    fn_802D57E4(camera, mVisible, mMainViewport, mPIPViewport, mPIPScriptName);
}

// The dispatcher waits until the end of this command's interval.
int cScriptPIP::Update(cScriptCommandContext*, int, float start, float duration, float time)
{
    return time >= start + duration;
}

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

// Names the viewport script command.
const char* cScriptViewport::GetName()
{
    return "cScriptViewport";
}

// Identifies the viewport command in the tuning list.
unsigned int cScriptViewport::GetTypeId()
{
    return 0x96C2CBDD;
}

// Allocates a viewport command from the game heap.
cTunables* cScriptViewport::Create()
{
    return new (gMainHeap) cScriptViewport;
}

// Shows the selected viewport or hides the view without changing its configuration.
void cScriptViewport::Begin(cScriptCommandContext* context, int, float, float, float)
{
    int visible = mVisible;
    cTPScene* scene = context->mScene;
    if (visible) {
        scene->GetLayer(cSceneBase::kMainLayer)->mVisible = 1;
        fn_8031E1A0(scene->GetLayer(cSceneBase::kMainLayer), mViewport);
    } else {
        scene->GetLayer(cSceneBase::kMainLayer)->mVisible = visible;
    }
}

// No further updates are needed after a viewport change begins.
int cScriptViewport::Update(cScriptCommandContext*, int, float, float, float)
{
    return 1;
}

// The first overlay choice represents no overlay.
cSetOverlay::cSetOverlay() : cScriptCommand(0xAC7B7956), mOverlay(0)
{
}

extern const char* lbl_8061BE28;

// Registers the overlay selector and the text used to label it.
void cSetOverlay::Register()
{
    AddEnum("Overlay", &mOverlay, lbl_8061BE28, 0);
    AddString("ScriptInfo", 0, 0, "Overlay");
}

// Names the overlay script command.
const char* cSetOverlay::GetName()
{
    return "cSetOverlay";
}

// Identifies overlay commands in the tuning list.
unsigned int cSetOverlay::GetTypeId()
{
    return 0xAC7B7956;
}

// Shows the selected overlay, unless the script plays on the scene's back layer.
void cSetOverlay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cScriptPlayback* playback = context->mPlayback;
    if (playback != context->mScene->GetLayerPlayback(0))
        lbl_80619D10->ShowOverlay(mOverlay);
}

// Allocates an overlay command from the game heap.
cTunables* cSetOverlay::Create()
{
    return new (gMainHeap) cSetOverlay;
}

extern const char* lbl_8061BE2C;

// Starts at the first wipe type. Registration supplies the duration default.
cTransitionWipe::cTransitionWipe() : cScriptCommand(HashString("cTransitionWipe", 0)), mTransitionType(0)
{
}

// Releases the shared command tuning record.
cTransitionWipe::~cTransitionWipe()
{
}

// Registers the wipe style and duration in seconds.
void cTransitionWipe::Register()
{
    AddEnum("TransitionType", &mTransitionType, lbl_8061BE2C, 0);
    AddFloat("Duration", &mDuration, 0, "0.5");
}

// Supplies the name used by the tuning system.
const char* cTransitionWipe::GetName()
{
    return "cTransitionWipe";
}

// Hashes the wipe command's tuning name.
unsigned int cTransitionWipe::GetTypeId()
{
    return HashString("cTransitionWipe", 0);
}

// Creates a wipe command on the game heap.
cTunables* cTransitionWipe::Create()
{
    return new (gMainHeap) cTransitionWipe;
}

// Starts the requested wipe with its duration in frames.
void cTransitionWipe::Begin(cScriptCommandContext*, int, float, float, float)
{
    cPresentationTransition* transition = fn_8031C6A8();
    fn_8031C6C0(transition, mTransitionType + 1, (int)(mDuration * 60.0f), 0);
}

// Clears the two depth-of-field selectors and disables the blend curve.
cBlendDepthOfField::cBlendDepthOfField() : cScriptCommand(0x3003FE5B)
{
    mStart = 0;
    mEnd = 0;
    mUseSplineBlend = false;
}

// Releases the curve used to interpolate the lens settings.
cBlendDepthOfField::~cBlendDepthOfField()
{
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

// Names the depth-of-field blend command.
const char* cBlendDepthOfField::GetName()
{
    return "cBlendDepthOfField";
}

// Identifies depth-of-field blend commands in the tuning list.
unsigned int cBlendDepthOfField::GetTypeId()
{
    return 0x3003FE5B;
}

// Puts the main view between the two lens settings, still fully at the first.
void cBlendDepthOfField::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cPresentationView* view = context->mPresentationView;
    if (view == context->mScene->GetLayer(cSceneBase::kMainLayer)) {
        const cDepthOfFieldParameters* from = cDepthOfFieldParameters::Find(mStart);
        cDepthOfField& depthOfField = lbl_8061FEDC->GetDepthOfField();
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
    lbl_8061FEDC->GetDepthOfField().SetBlend(blend);
    return time >= start + duration;
}

// Allocates a depth-of-field blend command from the game heap.
cTunables* cBlendDepthOfField::Create()
{
    return new (gMainHeap) cBlendDepthOfField;
}

// Keeps the configured endpoints and blend curve between uses.
void cBlendDepthOfField::Slot8()
{
}

// Starts without a seek, an event offset, or a playback-speed curve.
cScriptReplay::cScriptReplay() : cScriptCommand(0x2916F5EA)
{
    mSeek = false;
    mUseSplineSpeed = false;
    mUseEvent = false;
    mEvent = 0;
    mDeltaTime = 0.0f;
}

// Releases the replay speed curve and command tuning record.
cScriptReplay::~cScriptReplay()
{
}


// Registers the seek target, replay speed and optional speed curve.
void cScriptReplay::Register()
{
    BeginGroup("SeekToTime");
    AddBool("Seek", &mSeek, "", "1");
    BeginGroup("EventRelative");
    AddBool("UseEvent", &mUseEvent, "", "0");
    AddEnum("Event", &mEvent, lbl_8061BE0C);
    EndGroup("EventRelative");
    AddFloat("DeltaTime", &mDeltaTime, "-5,5,.001", "0");
    EndGroup("SeekToTime");
    AddFloat("PlaybackSpeed", &mPlaybackSpeed, "-2,2,.001", "1");
    BeginGroup("SplineSpeed");
    AddBool("UseSplineSpeed", &mUseSplineSpeed, "", "0");
    AddParsable("splinedata", "SpeedSpline", &mSpeedSpline, "Time,0,1,Speed,0,1");
    EndGroup("SplineSpeed");
    AddString("ScriptInfo", 0, 0, "Seek,UseEvent,Event");
}

// Names the replay script command.
const char* cScriptReplay::GetName()
{
    return "cScriptReplay";
}

// Identifies replay commands in the tuning list.
unsigned int cScriptReplay::GetTypeId()
{
    return 0x2916F5EA;
}

// Turns the view into a replay and moves it to an event or by a number of seconds. Without a seek
// the view goes back to the live game.
void cScriptReplay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cTPScene* scene = context->mScene;
    cPresentationView* view = context->mPresentationView;
    const cTimelineSamples& samples = scene->mSamples;
    if (mSeek) {
        float time = scene->GetLiveTime();
        if (mUseEvent) {
            view->SetReplay(1);
            TimelineEvent event = lbl_805EBA10;
            const ScriptDispatchArguments& arguments = view->mPlayback->mArguments;
            int kind = lbl_8061BD88[mEvent];
            switch (kind) {
            case DEBUGEVENT_SELECTED_EVENT:
                event = *fn_8033ACE8();
                break;
            case SCRIPTEVENT_FIRST_EVENT_PARAMETER:
                event = arguments.mEvents[0];
                break;
            case SCRIPTEVENT_SECOND_EVENT_PARAMETER:
                event = arguments.mEvents[1];
                break;
            case SCRIPTEVENT_THIRD_EVENT_PARAMETER:
                event = arguments.mEvents[2];
                break;
            default:
                event = samples.FindNextEvent(kind, -1.0f, 1);
                break;
            }
            if (event.IsSet())
                time = event.mStart;
        }
        time += mDeltaTime;
        float first = samples.GetFirstFrame(0) * (1.0f / 60.0f);
        float last = samples.GetLastFrame(0) * (1.0f / 60.0f);
        if (time < first)
            time = first;
        if (time >= last)
            time = last;
        view->SetTime(time);
        fn_80328E50(GetRegisteredAnimOwnerIndex(scene), -1, 0);
    } else {
        view->SetReplay(0);
        view->SetTime(scene->GetLiveTime() + 0.5f);
        view->SetRate(1.0f / 60.0f);
    }
}

// Runs the replay at its fixed speed or along its speed curve.
int cScriptReplay::Update(cScriptCommandContext* context, int, float start, float duration, float time)
{
    cPresentationView* view = context->mPresentationView;
    float rate = mPlaybackSpeed;
    if (mUseSplineSpeed) {
        float elapsed = (time - start) / duration;
        elapsed = CLAMP(elapsed, 0.0f, 1.0f);
        rate = mSpeedSpline.Evaluate(elapsed) * (1.0f / 60.0f);
    }
    view->SetRate(rate);
    return 1;
}

// Allocates a replay command from the game heap.
cTunables* cScriptReplay::Create()
{
    return new (gMainHeap) cScriptReplay;
}

// Converts the configured replay speed to a per-frame step and drops an unused curve.
void cScriptReplay::Slot8()
{
    mPlaybackSpeed *= 1.0f / 60.0f;
    if (!mUseSplineSpeed)
        mSpeedSpline.Clear();
}
