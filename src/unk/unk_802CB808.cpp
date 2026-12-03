// Camera support in the retail unity object, from the static initializer before 0x802CB808
// to this object's initializer ending at 0x802D73E8. The original path is unknown.
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/handheldcamera.h"

extern unsigned int lbl_8061EDB8;

static const unsigned int kCameraBasicTypeId = 0xB38E54D3;

// Combines the camera's projection multiplier and adjustment into the effective scale.
float cCameraView::GetProjectionScale() const {
    return (mProjectionScale / (1.0f - mProjectionOffset)) * mProjectionRatio;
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

// Supplies the view's transform, rebuilding the cached matrix after movement.
void cCameraView::CopyViewTransform(EAGL::Transform* transform) {
    if (!mMatrixValid)
        RefreshViewTransform();
    mMatrixValid = 1;
    *transform = mTransform;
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
    return "cRunnerCam";
}
