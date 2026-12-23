// camerasettings.cpp: the settings that cameras are placed by: what a camera stands by and looks
// at, how it follows, and the debug camera that is flown by hand. The path and the names are ours.
#include "common/camera/camerasettings.h"
#include "common/camera/cameraprivate.h"
#include "common/camera/cameraview.h"
#include "common/camera/handheldcamera.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/collider.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/animactor.h"
#include "common/animation/chooser.h"
#include "common/clamp.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/gamelib.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/gameloop.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

extern "C" void MATRIX4_vect3mult(const COORD3* point, const MATRIX4* matrix, COORD4* result);
cQuat QuatBetween(const COORD3& from, const COORD3& to);
extern bool gOrbitCamera;
extern int lbl_80620418; // the controller that flies the debug camera, or -1
extern int lbl_806EEADC; // how often the timer ticks in a second

// What the controls of the controller do for the debug camera and for a pole that is turned by
// hand.
enum eCameraControl {
    kControlMove = 0x41, // the right stick: ahead, back and to the sides
    kControlTurn = 0x42, // the left stick
    kControlRise = 0x43, // up and down; for a pole, how wide the picture is
    kControlCircleDistance = 0x45,
    kControlNarrower = 0x46,
    kControlWider = 0x47,
    kControlCircle = 0x48,
    kControlSlower = 0x49,
    kControlBatter = 0x4A,
    kControlTurnBatter = 0x4B
};

// The four ways a stick is pushed.
extern const float lbl_805E50AC; // right
extern const float lbl_805E50B4; // up
extern const float lbl_805E50BC; // left
extern const float lbl_805E50C4; // down
bool IsPadAngleWithinEighthTurn(float from, float to);

// Finds a camera's settings by their text name.
cCameraTunables* cCameraBasic::Find(const char* name) {
    return (cCameraTunables*)cTunablesList::Get()->Find(kCameraBasicTypeId, name);
}

// Finds a camera's settings by their already hashed name.
cCameraTunables* cCameraBasic::Find(unsigned int nameHash) {
    return (cCameraTunables*)cTunablesList::Get()->Find(kCameraBasicTypeId, nameHash, 0);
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

// How much a view shakes at the time that its layer shows: a wave, and a random part.
static float GetJitter(cCameraView* view, int track, float amplitude, float frequency,
                       float random) {
    float time = view->GetScene()->GetLayer(track)->GetTime();
    float angle = time - (float)floor(time * 0.15915494f) * 6.2831855f;
    float jitter = amplitude * sinf(frequency * angle);
    jitter += random * Interpolate(-1.0f, (rand() % 10000) * 0.0001f, 1.0f);
    return jitter;
}

// The view does not shake while the game is paused.
void cCameraHandheldSettings::AddJitter(COORD3* angles, cCameraView* view, int track) {
    if (mHandheldJitter && !gFirstGameLoop->IsPaused()) {
        angles->x += GetJitter(view, track, mJitterPitchAmplitude, mJitterPitchFrequency,
                               mJitterPitchRand);
        angles->y += GetJitter(view, track, mJitterHeadingAmplitude, mJitterHeadingFrequency,
                               mJitterHeadingRand);
    }
}

// Looks straight ahead, and neither holds anything back nor limits anything.
cCameraTargetSettings::cCameraTargetSettings() {
    mTargetObject = 0;
    mBodyPart1 = 0;
    mTargetObject2 = 0;
    mBodyPart2 = 0;
    mWeight = 0.0f;
    mOffsetAngles.x = 0.0f;
    mOffsetAngles.y = 0.0f;
    mOffsetAngles.z = 0.0f;
    mFOV = 0.0f;
    mLimitFOV = false;
    mMinimumFOV = 1.0f;
    mMaximumFOV = 88.0f;
    mHeadDamp = 0.0f;
    mRollDamp = 0.0f;
    mPitchDamp = 0.0f;
    mFOVDamp = 0.0f;
    mTgtMarkerName = 0;
    mDistanceRelAngles = false;
    mDistanceRelativeFOV = false;
    mRel2UseLimits = false;
    mRel2MaxY = 0.0f;
    mRel2MaxAffectY = 0.0f;
    mLateralDrift = 0.0f;
    mSourceLocDampen = 0.5f;
    mFOVOverrideActive = false;
    mOverrideTarget = 0;
    mOverrideMinDist = 0.0f;
    mOverrideMaxDist = 0.0f;
    mOverrideMinFOV = 20.0f;
    mOverrideMaxFOV = 20.0f;
    mMinDistRelOverrideFOV = false;
    mMaxDistRelOverrideFOV = false;
    mRevFOVDamp = 0.5f;
    mRevFOVDampOn = false;
    mRevPitchDamp = 0.5f;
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

// The parts of a player that a camera can look at.
#define CAMERA_BODY_PARTS "Feet,Waist,Head,"

// Registers what the camera looks at, how it follows it and how wide it sees.
void cCameraTargetSettings::Register(cTunables* tunables) {
    char range[100];
    tunables->AddFloat("SourceLocDampen", &mSourceLocDampen, "0,1,0.001", "0.5");
    tunables->BeginGroup("Target");
    tunables->BeginGroup("RelativeTo1");
    tunables->AddEnum("TargetObject", &mTargetObject, CAMERA_OBJECTS, 0);
    tunables->AddEnum("BodyPart1", &mBodyPart1, CAMERA_BODY_PARTS, 0);
    tunables->BeginGroup("TargetMarker");
    tunables->AddHash("TgtMarkerName", &mTgtMarkerName, "cLocationObject");
    tunables->EndGroup("TargetMarker");
    tunables->AddFloat("TargetParm1", &mTargetParm1, "-1000,1000,0.001", "0");
    tunables->AddFloat("TargetParm2", &mTargetParm2, "-1000,1000,0.001", "0");
    tunables->AddFloat("TargetParm3", &mTargetParm3, "-1000,1000,0.001", "0");
    tunables->EndGroup("RelativeTo1");
    tunables->BeginGroup("RelativeTo2");
    tunables->AddEnum("TargetObject2", &mTargetObject2, CAMERA_OBJECTS, 0);
    tunables->AddEnum("BodyPart2", &mBodyPart2, CAMERA_BODY_PARTS, 0);
    tunables->AddFloat("Weight", &mWeight, "0,1,0.01", 0);
    tunables->BeginGroup("RelativeTo2Limits");
    tunables->AddBool("Rel2UseLimits", &mRel2UseLimits, "", "0");
    tunables->AddFloat("Rel2MaxY", &mRel2MaxY, "0,200,0.01", 0);
    tunables->AddFloat("Rel2MaxAffectY", &mRel2MaxAffectY, "0,2000,0.01", 0);
    tunables->EndGroup("RelativeTo2Limits");
    tunables->EndGroup("RelativeTo2");
    tunables->BeginGroup("OffsetAngle");
    tunables->AddFloat("Pitch", &mOffsetAngles.x, sAngleRange, 0);
    tunables->AddFloat("Heading", &mOffsetAngles.y, sAngleRange, 0);
    tunables->AddFloat("Roll", &mOffsetAngles.z, sAngleRange, 0);
    tunables->AddBool("DistanceRelAngles", &mDistanceRelAngles, "", "0");
    tunables->AddLabel("GetRotFromCamera", "Pitch#Heading#Roll");
    tunables->AddLabel("SetCameraRot", "Pitch#Heading#Roll");
    tunables->EndGroup("OffsetAngle");
    tunables->BeginGroup("Damping");
    tunables->AddFloat("PitchDamp", &mPitchDamp, "0,1,0.001", 0);
    tunables->AddFloat("HeadDamp", &mHeadDamp, "0,1,0.001", 0);
    tunables->AddFloat("RollDamp", &mRollDamp, "0,1,0.001", 0);
    tunables->AddFloat("FOVDamp", &mFOVDamp, "0,1,0.001", "0");
    tunables->EndGroup("Damping");
    mHandheld.Register(tunables);
    tunables->BeginGroup("ZOOM");
    sprintf(range, "%f, %f, 2", 0.1f, 72.0f);
    tunables->AddFloat("FOV", &mFOV, range, "30.0");
    tunables->AddBool("DistanceRelativeFOV", &mDistanceRelativeFOV, "", "0");
    tunables->AddBool("LimitFOV", &mLimitFOV, "", "0");
    tunables->AddFloat("MinimumFOV", &mMinimumFOV, range, "1.0");
    tunables->AddFloat("MaximumFOV", &mMaximumFOV, range, "72.0");
    tunables->EndGroup("ZOOM");
    tunables->AddFloat("LateralDrift", &mLateralDrift, "-1,1,.001", 0);
    tunables->AddLabel("GetFOVFromCamera", "FOV");
    tunables->AddLabel("SetCameraFOV", "FOV");
    tunables->BeginGroup("FOVOverride");
    tunables->AddBool("FOVOverrideActive", &mFOVOverrideActive, "", "0");
    tunables->AddEnum("OverrideTarget", &mOverrideTarget, CAMERA_OBJECTS, 0);
    tunables->AddFloat("OverrideMinDist", &mOverrideMinDist, "0,1000,1", "0");
    tunables->AddFloat("OverrideMinFOV", &mOverrideMinFOV, "1,90,0.001", "0");
    tunables->AddBool("MinDistRelOverrideFOV", &mMinDistRelOverrideFOV, "", "0");
    tunables->AddFloat("OverrideMaxDist", &mOverrideMaxDist, "0,1000,1", "0");
    tunables->AddFloat("OverrideMaxFOV", &mOverrideMaxFOV, "1,90,0.001", "0");
    tunables->AddBool("MaxDistRelOverrideFOV", &mMaxDistRelOverrideFOV, "", "0");
    tunables->EndGroup("FOVOverride");
    tunables->BeginGroup("ComplexFOVDamp");
    tunables->AddBool("RevFOVDampOn", &mRevFOVDampOn, "", "0");
    tunables->AddFloat("mRevFOVDamp", &mRevFOVDamp, "0,1,0.001", "0.5");
    tunables->AddFloat("mRevPitchDamp", &mRevPitchDamp, "0,1,0.001", "0.5");
    tunables->EndGroup("FOVLimits");
    tunables->EndGroup("ComplexFOVDamp");
}

// Looks at a point between the two objects. The picture can narrow as the first object goes away,
// so that it stays as large as it is at 100 feet, and it can follow how far a third object is from
// it.
void cCameraTargetSettings::FindAngles(int track, COORD3* angles, float* scale, cCameraView* view,
                                       bool snap) {
    *angles = gZeroCoord3;
    if (!view)
        return;

    COORD3 first;
    COORD3 second;
    COORD3 target;
    int foundFirst = view->FindObject(track, mTargetObject, mBodyPart1, mTgtMarkerName, &first,
                                      mTargetParm1, mTargetParm2, mTargetParm3, 0.0f, 0.0f);
    int foundSecond = view->FindObject(track, mTargetObject2, mBodyPart2, mTgtMarkerName, &second,
                                       0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    if (mRel2UseLimits && mRel2MaxY != 0.0f) {
        float highest = mRel2MaxY * 12.0f;
        float share = MIN(second.y, highest) / highest;
        float most = mRel2MaxAffectY * 12.0f;
        second.y = InterpolateCubicHermite(0.0f, most, most, 0.0f, share);
    }
    if (foundFirst && foundSecond)
        target = Add(Scale(first, 1.0f - mWeight), Scale(second, mWeight));
    else
        target = foundFirst ? first : second;
    if (!snap) {
        COORD3 step = Scale(Subtract(target, view->GetTarget()), mSourceLocDampen);
        target = Add(view->GetTarget(), step);
    }
    view->SetTarget(target);
    if (foundFirst || foundSecond)
        *angles = GetLookAngles(view->GetPosition(), target);
    angles->y += AngleBetween(0.7853982f, angles->y) * mLateralDrift;

    if (gOrbitCamera) {
        int controller = lbl_80620418;
        float zoom = 24.0f * (3.141593f / 180.0f);
        zoom *= 1.0f - ReadControllerValue(controller, kControlSlower);
        float change = ReadControllerValue(controller, kControlRise) * zoom * zoom;
        mFOV += change;
        mFOV = CLAMP(mFOV, 1.0f, 72.0f);
    }
    *scale = mFOV;
    if (mFOVOverrideActive) {
        COORD3 other = gZeroCoord3;
        if (view->FindObject(track, mOverrideTarget, 0, 0, &other, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f)) {
            float distance = Length(Subtract(other, target));
            distance = CLAMP(distance, mOverrideMinDist, mOverrideMaxDist);
            float range = mOverrideMaxDist - mOverrideMinDist;
            if (range > 0.0f) {
                float share = (distance - mOverrideMinDist) / range;
                share = CLAMP(share, 0.0f, 1.0f);
                float minFOV = mOverrideMinFOV;
                float maxFOV = mOverrideMaxFOV;
                if (mMinDistRelOverrideFOV || mMaxDistRelOverrideFOV) {
                    float reach = Length(Subtract(target, view->GetPosition()));
                    if (mMinDistRelOverrideFOV) {
                        float angle = minFOV * (3.141593f / 180.0f);
                        angle = atanf(1200.0f / reach * tanf(angle));
                        minFOV = angle * (180.0f / 3.141593f);
                    }
                    if (mMaxDistRelOverrideFOV) {
                        float angle = maxFOV * (3.141593f / 180.0f);
                        angle = atanf(1200.0f / reach * tanf(angle));
                        maxFOV = angle * (180.0f / 3.141593f);
                    }
                }
                if (minFOV > maxFOV)
                    minFOV = maxFOV;
                *scale = Interpolate(minFOV, share, maxFOV);
            }
        }
    } else if (mDistanceRelativeFOV || mDistanceRelAngles) {
        float angle = *scale * (3.141593f / 180.0f);
        angle = atanf(1200.0f / Length(Subtract(target, view->GetPosition())) * tanf(angle));
        if (mDistanceRelativeFOV)
            *scale = angle * (180.0f / 3.141593f);
    }
    if (mLimitFOV && mMinimumFOV <= mMaximumFOV) {
        *scale = CLAMP(*scale, mMinimumFOV, mMaximumFOV);
        if (view->GetScene()->mMode == 12)
            *scale = mMaximumFOV;
    }

    float heading = mOffsetAngles.y;
    if (!mDistanceRelAngles) {
        angles->x += mOffsetAngles.x;
        angles->y += heading;
    } else {
        float share = *scale / mFOV;
        angles->x += mOffsetAngles.x * share;
        angles->y += heading * share;
    }
    angles->z += mOffsetAngles.z;
    mHandheld.AddJitter(angles, view, track);
    angles->x = WrapAngle(angles->x);
    angles->y = WrapAngle(angles->y);
    angles->z = WrapAngle(angles->z);
}

// Holds the angles and the picture's width back towards what they were. While the picture widens
// other dampings can hold.
void cCameraTargetSettings::DampAngles(const COORD3& last, COORD3* angles, float* scale,
                                       float lastScale, float) {
    COORD3 change;
    float fovDamp = mFOVDamp;
    float pitchDamp = mPitchDamp;
    if (mRevFOVDampOn && *scale > lastScale) {
        fovDamp = mRevFOVDamp;
        pitchDamp = mRevPitchDamp;
    }
    change.x = AngleBetween(angles->x, last.x);
    change.y = AngleBetween(angles->y, last.y);
    change.z = AngleBetween(angles->z, last.z);
    angles->x = last.x + change.x * (1.0f - pitchDamp);
    angles->y = last.y + change.y * (1.0f - mHeadDamp);
    angles->z = last.z + change.z * (1.0f - mRollDamp);
    *scale = lastScale + (*scale - lastScale) * (1.0f - fovDamp);
}

// Starts with a zero offset, no relative rotation, and the maximum damping setting.
cCameraLocationSettings::cCameraLocationSettings() {
    mOffset = gZeroCoord3;
    mDampingXYZ = 1.0f;
    mLocationObject = 0;
    mLocMarkerName = 0;
    mRelativeRotation = false;
}

// Registers what the camera stands by, how far from it, and how it follows.
void cCameraLocationSettings::Register(cTunables* tunables) {
    tunables->BeginGroup("Location");
    tunables->BeginGroup("RelativeTo");
    tunables->AddEnum("LocationObject", &mLocationObject, CAMERA_OBJECTS, 0);
    tunables->BeginGroup("LocationMarker");
    tunables->AddHash("LocMarkerName", &mLocMarkerName, "cLocationObject");
    tunables->EndGroup("LocationMarker");
    tunables->AddBool("RelativeRotation", &mRelativeRotation, 0, "0");
    tunables->EndGroup("RelativeTo");
    tunables->AddFloat("X", &mOffset.x, "-12000,12000,.001", 0);
    tunables->AddFloat("Y", &mOffset.y, "0,12000,.001", 0);
    tunables->AddFloat("Z", &mOffset.z, "-12000,12000,.001", 0);
    tunables->AddLabel("GetXYZFromCamera", "X#Y#Z");
    tunables->AddLabel("SetCameraXYZ", "X#Y#Z");
    tunables->AddLabel("GetDugoutRelativeXYZFromCamera", "X#Y#Z");
    tunables->AddFloat("DampingXYZ", &mDampingXYZ, "0,1,.001", "1.0");
    tunables->EndGroup("Location");
}

// Stands by the object, moved over by the offset. The offset can turn with the object.
void cCameraLocationSettings::FindPosition(int track, COORD3* position, cCameraView* view, bool) {
    COORD3 base = gZeroCoord3;
    *position = gZeroCoord3;
    if (view) {
        view->FindObject(track, mLocationObject, 0, mLocMarkerName, &base, 0.0f, 0.0f, 0.0f, 0.0f,
                         0.0f);
        if (mRelativeRotation) {
            COORD3 offset = mOffset;
            COORD4 turned;
            COORD3 direction;
            view->FindObjectDirection(track, mLocationObject, &direction);
            if (direction.z > 0.94f)
                direction = gUnitZ;
            cQuat turn = QuatBetween(gUnitZ, direction);
            EAGL::Transform transform;
            transform.BuildQuatTrans(&turn, &gZeroCoord4);
            MATRIX4_vect3mult(&offset, &transform.m, &turned);
            *position = Add(base, DropW(turned));
        } else {
            *position = Add(base, mOffset);
        }
    }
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

// The key of the debug camera's records in the tuning list.
unsigned int cDebugCameraManual::sTypeId = 0;

// A switch that a control turns on when it is pressed and off when it is pressed again.
enum eSwitchState {
    kSwitchOff = 0,
    kSwitchTurningOn = 1, // The control is still held.
    kSwitchOn = 2,
    kSwitchTurningOff = 3 // The same.
};

// Works out the class's key in the tuning list when the first record is made.
cDebugCameraManual::cDebugCameraManual() : cCameraTunables(GetClassName()) {
    HashClassName();
    mPosition = mAngles = gZeroCoord3;
    mCircleDistance = 600.0f;
    mCircleSwitch = kSwitchOff;
    mBatterSwitch = kSwitchOff;
}

// This manual record has no fields to expose through the tuning list.
void cDebugCameraManual::Register() {}

// Copies the two places as well, to a record of the same class.
void cDebugCameraManual::CopyOwnedDataTo(cTunables* destination) {
    if (destination && GetTypeId() == destination->GetTypeId()) {
        cDebugCameraManual* camera = (cDebugCameraManual*)destination;
        camera->mPosition = mPosition;
        camera->mAngles = mAngles;
    }
}

// Moves the camera with the right stick, and up or down. The more a control is pushed, the slower
// everything goes.
COORD3 cDebugCameraManual::Move(COORD3 position, cCameraView* view) {
    COORD3 axisZ;
    COORD3 axisY;
    COORD3 axisX;
    view->CopyViewAxes(&axisZ, &axisY, &axisX);
    int controller = lbl_80620418;
    float speed = 200.0f / lbl_806EEADC;
    speed *= 1.0f - ReadControllerValue(controller, kControlSlower);
    float forward = 0.0f;
    float sideways = 0.0f;
    float up = 0.0f;
    float angle = ReadControllerAngle(controller, kControlMove);
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50B4))
        forward = 1.0f;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50C4))
        forward = -1.0f;
    forward *= Abs(ReadControllerValue(controller, kControlMove)) * speed;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50AC))
        sideways = 1.0f;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50BC))
        sideways = -1.0f;
    sideways *= Abs(ReadControllerValue(controller, kControlMove)) * speed;
    up = ReadControllerValue(controller, kControlRise) * -speed;
    position.x += (forward * axisZ.x + sideways * axisX.x + up * axisY.x) * speed;
    position.y += (forward * axisZ.y + sideways * axisX.y + up * axisY.y) * speed;
    position.z += (forward * axisZ.z + sideways * axisX.z + up * axisY.z) * speed;
    return position;
}

// Turns the camera with the left stick.
COORD3 cDebugCameraManual::Turn(COORD3 angles, cCameraView*) {
    int controller = lbl_80620418;
    float push;
    float angle;
    float speed = 1.5f * (3.141593f / 180.0f);
    speed *= 1.0f - ReadControllerValue(controller, kControlSlower);
    push = ReadControllerValue(controller, kControlTurn);
    angle = ReadControllerAngle(controller, kControlTurn);
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50AC))
        angles.y -= push * speed;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50BC))
        angles.y += push * speed;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50B4))
        angles.x -= push * speed;
    if (IsPadAngleWithinEighthTurn(angle, lbl_805E50C4))
        angles.x += push * speed;
    angles.x = CLAMP(angles.x, -1.5707964f, 1.5707964f);
    angles.z = CLAMP(angles.z, -3.1415927f, 3.1415927f);
    angles.x = WrapAngle(angles.x);
    angles.y = WrapAngle(angles.y);
    angles.z = WrapAngle(angles.z);
    return angles;
}

// Makes the picture wider or narrower.
float cDebugCameraManual::Zoom(cCameraView* view) {
    float speed = 0.33333334f;
    int controller = lbl_80620418;
    if (controller == -1)
        return view->GetProjectionScale();
    speed *= 1.0f - ReadControllerValue(controller, kControlSlower);
    float wider = speed * ReadControllerValue(controller, kControlWider);
    float narrower = speed * ReadControllerValue(controller, kControlNarrower);
    float scale = view->GetProjectionScale() + wider - narrower;
    return CLAMP(scale, 0.1f, 72.0f);
}

// Turns a switch on when its control is pressed, and off when it is pressed again.
static void UpdateSwitch(int* state, int control) {
    if (ReadControllerValue(lbl_80620418, control) != 0.0f) {
        if (*state <= kSwitchTurningOn)
            *state = kSwitchTurningOn;
        else
            *state = kSwitchTurningOff;
    } else if (*state & 1) {
        *state = (*state + 1) & 3;
    }
}

static int IsSwitchOn(int state) {
    return state == kSwitchOn;
}

// The debug camera is moved by hand, so there is nothing to find or to hold back.
void cDebugCameraManual::FindPosition(int, COORD3*, cCameraView*, bool) {}

void cDebugCameraManual::DampPosition(const COORD3&, COORD3*, float) {}

void cDebugCameraManual::FindAngles(int, COORD3*, float*, cCameraView*, bool) {}

void cDebugCameraManual::DampAngles(const COORD3&, COORD3*, float*, float, float) {}

// Flies the camera by the pad while the scenes move. One switch has it circle a point in front of
// it, and with that on another one has the pad move and turn the batter on deck.
void cDebugCameraManual::PlaceView(int, cCameraView* view, float, bool, bool) {
    if (gFirstGameLoop->mPaused)
        return;

    view->SetProjectionScale(Zoom(view));
    mAngles = Turn(mAngles, view);
    view->SetAngles(mAngles);
    mPosition = Move(mPosition, view);
    COORD3 position = mPosition;
    UpdateSwitch(&mCircleSwitch, kControlCircle);
    if (IsSwitchOn(mCircleSwitch)) {
        UpdateSwitch(&mBatterSwitch, kControlBatter);
        if (IsSwitchOn(mBatterSwitch)) {
            cPlayer* batter = view->GetScene()->GetOnDeckBatter();
            cStadium* stadium = view->GetScene()->mStadium;
            mPosition.y = stadium->GetHeight(mPosition);
            batter->SetPosition(mPosition);
            float speed = 3.0f * (3.141593f / 180.0f);
            speed *= 1.0f - ReadControllerValue(lbl_80620418, kControlSlower);
            float turn = speed * ReadControllerValue(lbl_80620418, kControlTurnBatter);
            turn = batter->mNodes618[0]->GetHeading() - turn;
            batter->Unk80244858(turn);
        }
        float speed = 2.0f;
        speed *= 1.0f - ReadControllerValue(lbl_80620418, kControlSlower);
        float change = (4.0f * speed) * ReadControllerValue(lbl_80620418, kControlCircleDistance);
        mCircleDistance = change + mCircleDistance;
        mCircleDistance = CLAMP(mCircleDistance, 60.0f, 2400.0f);
        COORD3 axisZ;
        COORD3 axisY;
        COORD3 axisX;
        view->CopyViewAxes(&axisZ, &axisY, &axisX);
        position = Subtract(mPosition, Scale(axisZ, mCircleDistance));
    } else {
        mBatterSwitch = kSwitchOff;
    }
    view->SetPosition(position);
}

// The colour of what it drew is all that is left.
void cDebugCameraManual::DrawDebug(cCameraView*) {
    if (mCircleSwitch) {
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

    AddFloat("PoleHeading", &mPoleHeading, sAngleRange, 0);
    AddFloat("PolePitch", &mPolePitch, sAngleRange, 0);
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

// Finds the foot of the pole and then the camera at its end. The foot and the turn of the pole
// follow the object at the speed that the settings allow. Told to jump while the ball gives no
// angle, the pole turns to the runner who is stealing or who is furthest ahead. The camera stays
// inside the ballpark's walls.
void cCameraPole::FindPosition(int track, COORD3* position, cCameraView* view, bool snap) {
    if (gOrbitCamera) {
        int controller = lbl_80620418;
        float angle = ReadControllerAngle(controller, kControlTurn);
        float speed = 12.0f * (3.141593f / 180.0f);
        speed *= 1.0f - ReadControllerValue(controller, kControlSlower);
        float pitch = 0.0f;
        if (IsPadAngleWithinEighthTurn(angle, lbl_805E50B4))
            pitch = 1.0f;
        if (IsPadAngleWithinEighthTurn(angle, lbl_805E50C4))
            pitch = -1.0f;
        pitch *= Abs(ReadControllerValue(controller, kControlTurn)) * speed * speed;
        const float margin = 0.4f;
        mPolePitch += pitch;
        mPolePitch = CLAMP(mPolePitch, -(1.5707964f - margin), 1.5707964f - margin);
        float heading = 0.0f;
        if (IsPadAngleWithinEighthTurn(angle, lbl_805E50AC))
            heading = 1.0f;
        if (IsPadAngleWithinEighthTurn(angle, lbl_805E50BC))
            heading = -1.0f;
        heading *= Abs(ReadControllerValue(controller, kControlTurn)) * speed * speed;
        mPoleHeading += heading;
    }

    COORD3 base;
    COORD3 angles = gZeroCoord3;
    COORD3 place;
    view->FindObject(track, mRelativeObject, 0, 0, &place, mOffsetParm1, mOffsetParm2,
                     mOffsetParm3, mOffsetParm4, mOffsetParm5);
    base = Add(place, mOffset);
    if (mFunkyGameCamLogic) {
        base.x = base.x < 0.0f ? 0.0f : base.x;
        base.z = base.z < 0.0f ? 0.0f : base.z;
    }
    if (!snap) {
        COORD3 last = view->GetPoleBase();
        COORD3 step = Scale(Subtract(base, last), mTarget.GetSourceLocDampen());
        base = Add(last, step);
    }
    view->SetPoleBase(base);

    if (mRelativeRotation) {
        float share = view->FindObjectAngles(track, mRelativeObject, &angles, mRotateParm1);
        if (share != 1.0f) {
            if (snap) {
                cPlayer* target = 0;
                cRunnerAI* runners = view->GetScene()->mUnk700->mRunnerAI;
                if (runners->HasStealStarted()) {
                    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner;
                         runner = runners->GetRunnerBehind(runner, 0)) {
                        if (runners->IsStealInProgress(runner)) {
                            target = runner;
                            break;
                        }
                    }
                } else {
                    target = view->GetScene()->mUnk700->mRunnerAI->GetLeadingRunnerBySlot();
                }
                if (target && target->mSlot != kSlotBatter) {
                    COORD3 spot = target->GetPosition();
                    angles.y = atan2f(spot.x, spot.z) + 0.087266475f;
                } else {
                    angles.y = 1.5707964f;
                }
            } else {
                COORD3 last = view->GetPoleAngles();
                last.x -= mPolePitch;
                last.y -= mPoleHeading;
                angles.x = last.x + AngleBetween(angles.x, last.x) * share;
                angles.y = last.y + AngleBetween(angles.y, last.y) * share;
            }
        }
    }
    angles.x += mPolePitch;
    angles.y += mPoleHeading;
    position->x = position->y = 0.0f;
    if (mMangleLength) {
        float domain = mRelativeDomain < 1.0f ? 1.0f : mRelativeDomain;
        float distance = Length(place);
        distance = CLAMP(distance, 0.0f, domain);
        position->z = mMinLength + (mMaxLength - mMinLength) * distance / domain;
    } else {
        position->z = mPoleLength;
    }

    if (!snap) {
        COORD3 last = view->GetPoleAngles();
        float change = AngleBetween(angles.x, last.x);
        float size = Abs(change);
        float share = 1.0f - mPoleDampening.Evaluate(CLAMP(size, 0.0f, 3.1415927f));
        angles.x = last.x + change * share;
        change = AngleBetween(angles.y, last.y);
        size = Abs(change);
        share = 1.0f - mPoleDampening.Evaluate(CLAMP(size, 0.0f, 3.1415927f));
        angles.y = last.y + change * share;
    }
    view->SetPoleAngles(angles);

    if (angles.x != 0.0f) {
        float cosine = cosf(angles.x);
        float sine = sinf(angles.x);
        position->y = position->z * sine;
        position->z = position->z * cosine;
    }
    if (angles.y != 0.0f) {
        float cosine = cosf(angles.y);
        float sine = sinf(angles.y);
        position->x = position->z * sine;
        position->z = position->z * cosine;
    }
    position->x += base.x;
    position->y += base.y;
    position->z += base.z;

    if (mTestWallCollisions) {
        const float margin = 60.0f;
        COORD3 from = base;
        COORD3 to = Add(*position, Scale(Normalize(Subtract(*position, base)), margin));
        from.y = 12.0f;
        to.y = 12.0f;
        float share;
        COORD3 hit;
        COORD3 normal;
        int surface;
        float height;
        if (view->GetScene()->mCollider->CastRay(&from, &to, &share, &hit, &normal, &surface,
                                                 &height, 0.0f) != -1) {
            AddTo(hit, Scale(Normalize(normal), margin));
            hit.y = position->y;
            *position = hit;
        }
    }
}

// How much of its move the end of the pole is held back by: nothing.
static float sPoleDamping = 0.0f;

// Takes the camera a part of the way to the place it goes to: all of it but the damping.
void cCameraPole::DampPosition(const COORD3& last, COORD3* position, float) {
    float share = 1.0f - sPoleDamping;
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

// Makes one record of each class of camera, so that the tuning list can make others like it.
void RegisterCameras() {
    static cCameraBasic basic;
    static cCameraPole pole;
    static cRunnerCam runner;
    static cDebugCameraManual manual;
}

