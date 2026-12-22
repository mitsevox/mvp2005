// Camera support in the retail unity object, from the static initializer before 0x802CB808
// to this object's initializer ending at 0x802D73E8. The original path is unknown.
#include "common/main/tp.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/handheldcamera.h"
#include "common/camera/presentationcamera.h"
#include "common/animation/animactor.h"
#include "gamelib/gamelib.h"
#include "gc/exception/floatcolor.h"
#include "common/render/native_render_api.h"
#include <stdio.h>
#include <string.h>

extern const char* lbl_8061ECA8; // the range of an angle, "-3.1415,3.1415,.001"

// Combines the camera's projection multiplier and adjustment into the effective scale.
float cCameraView::GetProjectionScale() const {
    return (mProjectionScale / (1.0f - mLetterbox)) * mProjectionRatio;
}

// Supplies the actor currently tracked by this view.
cAnimActor* cCameraView::GetTrackedActor() const {
    return mTrackedActor;
}

// Stores the chosen tune and sets its snap and refresh flags.
void cCameraView::SetTunables(cCameraTunables* tunables, bool snap, int updateMode) {
    mTunables = tunables;
    switch (updateMode) {
    case 1:
        mSnapOnUpdate = true;
        mForceUpdate = true;
        break;
    case 2:
        mSnapOnUpdate = false;
        mForceUpdate = false;
        break;
    case 0:
    default:
        mSnapOnUpdate = snap;
        mForceUpdate = true;
        break;
    }
}

// Puts the view where its settings want it. Settings that place a camera only once leave it alone
// after that, until the view is given new ones.
void cCameraView::Place(int track) {
    if (mTunables) {
        if (mForceUpdate || mSnapOnUpdate || !mTunables->IsUpdatedOnlyOnce())
            mTunables->PlaceView(track, this, 1.0f / 60.0f, mSnapOnUpdate, mForceUpdate);
        mSnapOnUpdate = false;
        mForceUpdate = false;
    }
}

// Builds the camera frame by applying pitch, yaw and roll to the cardinal axes.
void cCameraView::BuildViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) {
    const COORD3 angles = mAngles;
    const COORD3 forward = {0.0f, 0.0f, 1.0f};
    const COORD3 up = {0.0f, 1.0f, 0.0f};
    const COORD3 left = {-1.0f, 0.0f, 0.0f};
    *axisZ = forward;
    *axisY = up;
    *axisNegativeX = left;

    static const float degreesPerRadian = 57.295773f;
    EAGL::Transform yaw;
    EAGL::Transform pitch;
    EAGL::Transform roll;

    pitch.BuildRotate(angles.x * degreesPerRadian, left.x, left.y, left.z);
    pitch.TransformVector(*axisZ, *axisZ);
    pitch.TransformVector(*axisY, *axisY);

    yaw.BuildRotate(angles.y * degreesPerRadian, up.x, up.y, up.z);
    yaw.TransformVector(*axisZ, *axisZ);
    yaw.TransformVector(*axisY, *axisY);
    yaw.TransformVector(*axisNegativeX, *axisNegativeX);

    roll.BuildRotate(angles.z * degreesPerRadian, axisZ->x, axisZ->y, axisZ->z);
    roll.TransformVector(*axisY, *axisY);
    roll.TransformVector(*axisNegativeX, *axisNegativeX);
}

// Supplies the three cached camera-space axes in world space.
void cCameraView::CopyViewAxes(COORD3* axisZ, COORD3* axisY, COORD3* axisNegativeX) const {
    *axisZ = mViewAxisZ;
    *axisY = mViewAxisY;
    *axisNegativeX = mViewAxisNegativeX;
}

// Rebuilds the axes after the view orientation changes.
void cCameraView::RefreshViewAxes() {
    BuildViewAxes(&mViewAxisZ, &mViewAxisY, &mViewAxisNegativeX);
}

// Gets the up axis and a unit normal perpendicular to the camera-to-point direction and up.
void cCameraView::BuildHeadingPlane(COORD3* axisY, COORD3* normal, const COORD3* point) const {
    COORD3 direction;
    COORD3 axisZ;
    COORD3 axisNegativeX;
    COORD3 origin = mPosition;
    CopyViewAxes(&axisZ, axisY, &axisNegativeX);
    v3sub(1, point, &origin, &direction);
    v3unitcrossprod(&direction, axisY, normal);
}

// Supplies the view's transform, rebuilding the cached matrix after movement.
void cCameraView::CopyViewTransform(EAGL::Transform* transform) {
    if (!mMatrixValid)
        RefreshViewTransform();
    mMatrixValid = 1;
    *transform = mTransform;
}

// Lets the view's settings draw what a programmer wants to see of them.
void cCameraView::DrawDebug() {
    if (mTunables)
        mTunables->DrawDebug(this);
}

// The field slot of each object a camera can look at or stand by, or -1.
extern int lbl_8061ECAC[];

// The slot of the player that the view's settings are about, or -1.
int cCameraView::GetTargetSlot() {
    int slot = -1;
    if (mTunables) {
        int object = mTunables->GetTargetObject();
        slot = lbl_8061ECAC[object];
    }
    return slot;
}

// Saves a transposed copy alongside the row-vector view matrix.
void cCameraView::CacheTransposedViewTransform() {
    mTransposedViewTransform = mTransform;
    mTransposedViewTransform.Transpose();
}

// Finds where the camera goes and how it is turned, and holds both back towards where the view was,
// unless it is to jump there.
void cCameraTunables::PlaceView(int track, cCameraView* view, float time, bool snap, bool isNew) {
    COORD3 position;
    COORD3 angles;
    float scale;

    if (isNew && mSnapOnFocus)
        snap = true;
    FindPosition(track, &position, view, snap);
    if (!snap)
        DampPosition(view->GetPosition(), &position, time);
    view->SetPosition(position);
    FindAngles(track, &angles, &scale, view, snap);
    if (!snap)
        DampAngles(view->GetAngles(), &angles, &scale, view->GetProjectionScale(), time);
    view->SetAngles(angles);
    view->SetProjectionScale(scale);
}

// Registers which parts of the picture this camera leaves out and how it follows its target.
void cCameraTunables::Register() {
    AddBool("HideCatcher", &mHideCatcher, "", "0");
    AddBool("HideCatcherLegs", &mHideCatcherLegs, "", "0");
    AddBool("CatcherPosOride", &mCatcherPosOride, "", "0");
    AddBool("HideNet", &mHideNet, "", "0");
    AddBool("SnapOnFocus", &mSnapOnFocus, "", "1");
    AddBool("UpdateOnlyOnce", &mUpdateOnlyOnce, "", "0");
    AddBool("Fog", &mFog, "", "1");
    AddLabel("UseCamera", 0);
    AddLabel("UseDefaultCamera", 0);
}

// Finds a basic camera record by its text name.
cCameraBasic* cCameraBasic::Find(const char* name) {
    return (cCameraBasic*)cTunablesList::Get()->Find(kCameraBasicTypeId, name);
}

// Finds a basic camera record by its already hashed name.
cCameraBasic* cCameraBasic::Find(unsigned int nameHash) {
    return (cCameraBasic*)cTunablesList::Get()->Find(kCameraBasicTypeId, nameHash, 0);
}

// New handheld settings start with no jitter in pitch or heading.
cCameraHandheldSettings::cCameraHandheldSettings()
    : mHandheldJitter(false),
      mJitterPitchRand(0.0f),
      mJitterPitchAmplitude(0.0f),
      mJitterPitchFrequency(0.0f),
      mJitterHeadingRand(0.0f),
      mJitterHeadingAmplitude(0.0f),
      mJitterHeadingFrequency(0.0f) {}

// Adds the handheld settings to the owning tuning record's registration group.
void cCameraHandheldSettings::Register(cTunables* tunables) {
    tunables->BeginGroup("Handheld");
    tunables->AddBool("HandheldJitter", &mHandheldJitter, "0", "0");
    tunables->AddFloat("JitterPitchRand", &mJitterPitchRand, "0,5,0.00001", 0);
    tunables->AddFloat("JitterPitchAmplitude", &mJitterPitchAmplitude, "0,5,0.00001", 0);
    tunables->AddFloat("JitterPitchFrequency", &mJitterPitchFrequency, "0,15,0.00001", 0);
    tunables->AddFloat("JitterHeadingRand", &mJitterHeadingRand, "0,5,0.00001", 0);
    tunables->AddFloat("JitterHeadingAmplitude", &mJitterHeadingAmplitude, "0,5,0.00001", 0);
    tunables->AddFloat("JitterHeadingFrequency", &mJitterHeadingFrequency, "0,15,0.00001", 0);
    tunables->EndGroup("Handheld");
}

// Starts with a zero offset, no relative rotation, and the maximum damping setting.
cCameraLocationSettings::cCameraLocationSettings() {
    mOffset = gZeroCoord3;
    mDampingXYZ = 1.0f;
    mLocationObject = 0;
    mLocMarkerName = 0;
    mRelativeRotation = false;
}

// Takes the camera a part of the way to the place it goes to: all of it but the damping.
void cCameraLocationSettings::DampPosition(const COORD3& last, COORD3* position, float) {
    *position = Add(last, Scale(Subtract(*position, last), CLAMP(1.0f - mDampingXYZ, 0.0f, 1.0f)));
}

// The basic camera's settings are filed under "cam".
cCameraBasic::cCameraBasic() : cCameraTunables(GetClassName()) {
    SetTag("cam");
}

// Registers the settings shared by all cameras, then where the camera stands and what it looks at.
void cCameraBasic::Register() {
    cCameraTunables::Register();
    mLocation.Register(this);
    mTarget.Register(this);
}

// Holds nothing of its own to give back.
cCameraBasic::~cCameraBasic() {}

// The basic camera's settings need no conversion.
void cCameraBasic::Slot8() {}

// Allocates a new basic camera tuning record from the game heap.
cTunables* cCameraBasic::Create() {
    return new (gMainHeap) cCameraBasic;
}

// The location settings find the camera's place, and the target settings find its angles.
void cCameraBasic::FindPosition(int track, COORD3* position, cCameraView* view, bool snap) {
    mLocation.FindPosition(track, position, view, snap);
}

void cCameraBasic::DampPosition(const COORD3& last, COORD3* position, float time) {
    mLocation.DampPosition(last, position, time);
}

void cCameraBasic::FindAngles(int track, COORD3* angles, float* scale, cCameraView* view,
                              bool snap) {
    mTarget.FindAngles(track, angles, scale, view, snap);
}

void cCameraBasic::DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                              float time) {
    mTarget.DampAngles(last, angles, scale, lastScale, time);
}

// Works out the class's key in the tuning list when the first record is made.
cDebugCameraManual::cDebugCameraManual() : cCameraTunables(GetClassName()) {
    HashClassName();
    mUnk20 = mUnk2C = gZeroCoord3;
    mUnk38 = 600.0f;
    mUnk3C = 0;
    mUnk40 = 0;
}

// This manual record has no fields to expose through the tuning list.
void cDebugCameraManual::Register() {}

// Copies the two places as well, to a record of the same class.
void cDebugCameraManual::CopyOwnedDataTo(cTunables* destination) {
    if (destination && GetTypeId() == destination->GetTypeId()) {
        cDebugCameraManual* camera = (cDebugCameraManual*)destination;
        camera->mUnk20 = mUnk20;
        camera->mUnk2C = mUnk2C;
    }
}

// The debug camera is moved by hand, so there is nothing to find or to hold back.
void cDebugCameraManual::FindPosition(int, COORD3*, cCameraView*, bool) {}

void cDebugCameraManual::DampPosition(const COORD3&, COORD3*, float) {}

void cDebugCameraManual::FindAngles(int, COORD3*, float*, cCameraView*, bool) {}

void cDebugCameraManual::DampAngles(const COORD3&, COORD3*, float*, float, float) {}

// The colour of what it drew is all that is left.
void cDebugCameraManual::DrawDebug(cCameraView*) {
    if (mUnk3C) {
        cFloatColor colour(1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

// Allocates a new manual camera tuning record from the game heap.
cTunables* cDebugCameraManual::Create() {
    return new (gMainHeap) cDebugCameraManual;
}

// A pole 10 feet long that may grow to 20, with no offsets.
cCameraPole::cCameraPole() : cCameraTunables(GetClassName()) {
    mRelativeObject = 0;
    mRelativeRotation = false;
    mOffset = gZeroCoord3;
    mPosDamp = 0.0f;
    mPoleLength = 10.0f;
    mMangleLength = false;
    mMinLength = 10.0f;
    mMaxLength = 20.0f;
    mRelativeDomain = 10.0f;
    mPoleHeading = 0.0f;
    mPolePitch = 0.0f;
    mRotateParm1 = 1.0f;
    mOffsetParm1 = 0.0f;
    mOffsetParm2 = 0.0f;
    mOffsetParm3 = 0.0f;
    mOffsetParm4 = 0.0f;
    mOffsetParm5 = 0.0f;
    mTestWallCollisions = false;
    mFunkyGameCamLogic = true;
}

// The objects a camera can stand by or look at.
#define CAMERA_OBJECTS                                                                    \
    "None,Marker,Ball,Ball Shadow,Ball Shadow Old,Intercept Fielder,"                     \
    "User-ctrld Fielder,Throw Target,Pitcher,Pitcher Mound,Catcher,First,Second,"         \
    "Third,ShortStop,LeftField,CenterField,RightField,Batter,Home Plate,"                 \
    "Viewport Target,Hit Vector,Debug Player,Actor1,Actor2,Actor3,Actor4,Actor5,"         \
    "Actor6,Actor7,Actor8,Actor9,Actor10,Actor11,Actor12,Actor13,CreatePlayer,"           \
    "NatureBall,NatureBallShadow,LastHitBall,CenterLine,ManualCamHilite,"                 \
    "ManualCamHiliteShadow,SpectacularCatchPlayer,PlayerWhoFieldedBall,"                  \
    "PlayerWhoStoleBase,AwayPitcher,DugoutBackLeftCorner,AwayBullpenPitcher,"             \
    "HomeBullpenPitcher,RundownTarget,FocusBase,DugoutManagerAway,"                       \
    "DugoutManagerHome,OnDeckBatter,Preview Player,FieldingGameWall,"                     \
    "RunnerOn1stAtStart,RunnerOn2ndAtStart,RunnerOn3rdAtStart,"                           \
    "Player of <1st event>,Player of <2nd event>,Player of <3rd event>,"                  \
    "Base of <1st event>,Base of <2nd event>,Base of <3rd event>,"

// Registers where the pole stands, how it is turned, its length and what the camera looks at.
void cCameraPole::Register() {
    SetTag("cap");
    cCameraTunables::Register();

    BeginGroup("Location");
    AddBool("TestWallCollisions", &mTestWallCollisions, "", "0");
    AddBool("FunkyGameCamLogic", &mFunkyGameCamLogic, "", "1");

    BeginGroup("PoleRelativeTo");
    AddEnum("RelativeObject", &mRelativeObject, CAMERA_OBJECTS, 0);
    AddBool("RelativeRotation", &mRelativeRotation, "", "0");
    AddFloat("RotateParm1", &mRotateParm1, "-100,100,0.001", "1.0");
    AddFloat("OffsetParm1", &mOffsetParm1, "-1000,1000,0.001", "0.0");
    AddFloat("OffsetParm2", &mOffsetParm2, "-1000,1000,0.001", "0.0");
    AddFloat("OffsetParm3", &mOffsetParm3, "-1000,1000,0.001", "0.0");
    AddFloat("OffsetParm4", &mOffsetParm4, "-1000,1000,0.001", "0.0");
    AddFloat("OffsetParm5", &mOffsetParm5, "-1000,1000,0.001", "0.0");
    EndGroup("PoleRelativeTo");

    AddFloat("OffsetX", &mOffset.x, "-100,100,.01", 0);
    AddFloat("OffsetY", &mOffset.y, "-100,100,.01", 0);
    AddFloat("OffsetZ", &mOffset.z, "-100,100,.01", 0);
    AddLabel("GetXYZFromCameraFeet", "OffsetX#OffsetY#OffsetZ");
    AddLabel("SetCameraXYZFeet", "OffsetX#OffsetY#OffsetZ");
    AddFloat("PosDamp", &mPosDamp, "0,1,0.001", "0");
    AddParsable("splinedata", "PoleDampening", &mPoleDampening,
                "Delta Radians,0,3.1415927,Damp Percent,0,1");

    BeginGroup("Length");
    AddFloat("PoleLength", &mPoleLength, "0,400,.01", 0);
    AddBool("MangleLength", &mMangleLength, "", "0");
    AddFloat("MinLength", &mMinLength, "-1000,1000,0.001", "0.0");
    AddFloat("MaxLength", &mMaxLength, "-1000,1000,0.001", "0.0");
    AddFloat("RelativeDomain", &mRelativeDomain, "-1000,1000,0.001", "10");
    EndGroup("Length");

    AddFloat("PoleHeading", &mPoleHeading, lbl_8061ECA8, 0);
    AddFloat("PolePitch", &mPolePitch, lbl_8061ECA8, 0);
    EndGroup("Location");

    mTarget.Register(this);
}

// Allocates a new pole camera tuning record from the game heap.
cTunables* cCameraPole::Create() {
    return new (gMainHeap) cCameraPole;
}

// Turns the lengths, which are set in feet, into inches.
void cCameraPole::Slot8() {
    mPoleLength *= 12.0f;
    ScaleBy(mOffset, 12.0f);
    mMinLength *= 12.0f;
    mMaxLength *= 12.0f;
    mRelativeDomain *= 12.0f;
}

// The pole draws nothing for a programmer.
void cCameraPole::DrawDebug(cCameraView*) {}

extern float lbl_8061EDBC; // the pole's damping: 0, and nothing sets it

// Takes the camera a part of the way to the place it goes to: all of it but the damping.
void cCameraPole::DampPosition(const COORD3& last, COORD3* position, float) {
    float share = 1.0f - lbl_8061EDBC;
    *position = Add(last, Scale(Subtract(*position, last), CLAMP(share, 0.0f, 1.0f)));
}

// The target settings find the angles.
void cCameraPole::FindAngles(int track, COORD3* angles, float* scale, cCameraView* view,
                             bool snap) {
    mTarget.FindAngles(track, angles, scale, view, snap);
}

void cCameraPole::DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                             float time) {
    mTarget.DampAngles(last, angles, scale, lastScale, time);
}

// Stands at the runner and looks straight ahead, 30 degrees wide.
cRunnerCam::cRunnerCam() : cCameraTunables(GetClassName()) {
    mOffsetPos = gZeroCoord3;
    mRotation = gZeroCoord3;
    mFOV = 30.0f;
}

// The runner camera draws nothing for a programmer.
void cRunnerCam::DrawDebug(cCameraView*) {}

// Turns the offset, which is set in feet, into inches.
void cRunnerCam::Slot8() {
    ScaleBy(mOffsetPos, 12.0f);
}

// Registers this record's position, damping, rotation, and field of view.
void cRunnerCam::Register() {
    SetTag("crp");
    cCameraTunables::Register();

    BeginGroup("Location");
    AddFloat("OffsetPosX", &mOffsetPos.x, "-100,100,.01", 0);
    AddFloat("OffsetPosY", &mOffsetPos.y, "-100,100,.01", 0);
    AddFloat("OffsetPosZ", &mOffsetPos.z, "-100,100,.01", 0);
    AddFloat("PosDamp", &mPosDamp, "0,1,0.001", "0");
    EndGroup("Location");

    BeginGroup("Target");
    AddFloat("RotX", &mRotation.x, "-100,100,.01", 0);
    AddFloat("RotY", &mRotation.y, "-100,100,.01", 0);
    AddFloat("RotZ", &mRotation.z, "-100,100,.01", 0);
    char fovRange[64];
    sprintf(fovRange, "%f, %f, 2", 0.1f, 72.0f);
    AddFloat("FOV", &mFOV, fovRange, "30.0");
    EndGroup("Target");
}

// Allocates a new runner camera tuning record from the game heap.
cTunables* cRunnerCam::Create() {
    return new (gMainHeap) cRunnerCam;
}

// Stands at the runner the view tracks, moved over by the offset.
void cRunnerCam::FindPosition(int, COORD3* position, cCameraView* view, bool) {
    cAnimActor* runner = view->GetTrackedActor();
    COORD3 place = gZeroCoord3;
    if (runner)
        place = runner->GetTrackPosition(1);
    *position = Add(place, mOffsetPos);
}

// Takes the camera past the place it goes to, by a part of the way there.
void cRunnerCam::DampPosition(const COORD3& last, COORD3* position, float) {
    COORD3 move = Subtract(*position, last);
    AddTo(*position, Scale(move, mPosDamp));
}

// The camera looks the way the settings say.
void cRunnerCam::FindAngles(int, COORD3* angles, float* scale, cCameraView*, bool) {
    *scale = mFOV;
    *angles = mRotation;
}

// The angles come straight from the settings, so there is nothing to hold back.
void cRunnerCam::DampAngles(const COORD3&, COORD3*, float*, float, float) {}

// Multiplies a standard-width projection by the relative width of the selected aspect.
extern "C" float GetRenderAspectScale()
{
    if (lbl_8061FEDC->GetWideAspectMode() || lbl_8061FEDC->GetWideAspectOverride())
        return 4.0f / 3.0f;
    return 1.0f;
}

// The width of the whole picture for its height.
extern "C" float GetRenderAspect()
{
    if (lbl_8061FEDC->GetWideAspectMode() || lbl_8061FEDC->GetWideAspectOverride())
        return 16.0f / 9.0f;
    return 4.0f / 3.0f;
}

// Keeps a bounded name and hashes the full name for the next camera lookup.
void cPresentationCamera::RequestNamedCamera(int useName, const char* name)
{
    mUseNamedCamera = useName;
    if (useName) {
        strncpy(mCameraName, name, sizeof(mCameraName) - 1);
        mCameraName[sizeof(mCameraName) - 1] = 0;
        if (name) {
            mCameraKey = HashString(name, 0);
            mShowName = 1;
        }
    }
}
