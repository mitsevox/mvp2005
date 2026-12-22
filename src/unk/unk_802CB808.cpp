// Camera support in the retail unity object, from the static initializer before 0x802CB808
// to this object's initializer ending at 0x802D73E8. The original path is unknown.
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/handheldcamera.h"
#include "common/camera/presentationcamera.h"
#include "gamelib/gamelib.h"
#include "unk/native_render_api.h"
#include <stdio.h>
#include <string.h>

extern unsigned int lbl_8061EDB8;

static const unsigned int kCameraBasicTypeId = 0xB38E54D3;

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

// Saves a transposed copy alongside the row-vector view matrix.
void cCameraView::CacheTransposedViewTransform() {
    mTransposedViewTransform = mTransform;
    mTransposedViewTransform.Transpose();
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

// Allocates a new basic camera tuning record from the game heap.
cTunables* cCameraBasic::Create() {
    return new (gMainHeap) cCameraBasic;
}

// Allocates a new manual camera tuning record from the game heap.
cTunables* cDebugCameraManual::Create() {
    return new (gMainHeap) cDebugCameraManual;
}

// Allocates a new pole camera tuning record from the game heap.
cTunables* cCameraPole::Create() {
    return new (gMainHeap) cCameraPole;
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

// Supplies the basic camera's name when accessed through the tuning interface.
const char* cCameraBasic::GetName() {
    return GetClassName();
}

// Identifies the basic camera record to the tuning list.
unsigned int cCameraBasic::GetTypeId() {
    return kCameraBasicTypeId;
}

// The name used when registering and finding basic camera records.
const char* cCameraBasic::GetClassName() {
    return "cCameraBasic";
}

// Supplies the debug camera's name when accessed through the tuning interface.
const char* cDebugCameraManual::GetName() {
    return GetClassName();
}

// Uses the name hash already cached when the debug camera was first constructed.
unsigned int cDebugCameraManual::GetTypeId() {
    return lbl_8061EDB8;
}

// This manual record has no fields to expose through the tuning list.
void cDebugCameraManual::Register() {}

// The name used when registering the manual camera's debug settings.
const char* cDebugCameraManual::GetClassName() {
    return "cDebugCameraManual";
}

// Supplies the pole camera's name when accessed through the tuning interface.
const char* cCameraPole::GetName() {
    return GetClassName();
}

// Identifies the pole camera record to the tuning list.
unsigned int cCameraPole::GetTypeId() {
    return 0xB7E56E61;
}

// The name used when registering pole camera settings.
const char* cCameraPole::GetClassName() {
    return "cCameraPole";
}

// Supplies the runner camera's name when accessed through the tuning interface.
const char* cRunnerCam::GetName() {
    return GetClassName();
}

// Identifies the runner camera record to the tuning list.
unsigned int cRunnerCam::GetTypeId() {
    return 0x2B376453;
}

// The name used when registering runner camera settings.
const char* cRunnerCam::GetClassName() {
    static const char name[] = "cRunnerCam";
    return name;
}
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
            mRequestPending = 1;
        }
    }
}
