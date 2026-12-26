#ifndef CAMERASETTINGS_H
#define CAMERASETTINGS_H

#include "common/camera/handheldcamera.h"
#include "common/spline.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// The key of the basic camera's records in the tuning list.
static const unsigned int kCameraBasicTypeId = 0xB38E54D3;

// What a camera can look at or stand by, as the tuning list names them.
enum eCameraObject {
    kCameraNothing = 0,
    kCameraMarker = 1,
    kCameraBall = 2,
    kCameraBallShadow = 3,
    kCameraBallShadowOld = 4,
    kCameraInterceptFielder = 5,
    kCameraUserFielder = 6,
    kCameraThrowTarget = 7,
    kCameraPitcher = 8,
    kCameraPitcherMound = 9,
    kCameraCatcher = 10,
    kCameraFirstBaseman = 11,
    kCameraSecondBaseman = 12,
    kCameraThirdBaseman = 13,
    kCameraShortStop = 14,
    kCameraLeftFielder = 15,
    kCameraCenterFielder = 16,
    kCameraRightFielder = 17,
    kCameraBatter = 18,
    kCameraHomePlate = 19,
    kCameraViewportTarget = 20,
    kCameraHitVector = 21,
    kCameraDebugPlayer = 22,
    kCameraActor1 = 23,
    kCameraActor13 = 35,
    kCameraCreatePlayer = 36,
    kCameraNatureBall = 37,
    kCameraNatureBallShadow = 38,
    kCameraLastHitBall = 39,
    kCameraCenterLine = 40,
    kCameraManualHilite = 41,
    kCameraManualHiliteShadow = 42,
    kCameraSpectacularCatcher = 43,
    kCameraFielderOfBall = 44,
    kCameraBaseStealer = 45,
    kCameraAwayPitcher = 46,
    kCameraDugoutCorner = 47,
    kCameraAwayBullpenPitcher = 48,
    kCameraHomeBullpenPitcher = 49,
    kCameraRundownTarget = 50,
    kCameraFocusBase = 51,
    kCameraManagerAway = 52,
    kCameraManagerHome = 53,
    kCameraOnDeckBatter = 54,
    kCameraPreviewPlayer = 55,
    kCameraFieldingGameWall = 56,
    kCameraRunnerOnFirst = 57,
    kCameraRunnerOnSecond = 58,
    kCameraRunnerOnThird = 59,
    kCameraFirstEventPlayer = 60,
    kCameraSecondEventPlayer = 61,
    kCameraThirdEventPlayer = 62,
    kCameraFirstEventBase = 63,
    kCameraSecondEventBase = 64,
    kCameraThirdEventBase = 65
};

// The part of a player that a camera looks at, as the tuning list names them.
enum eCameraBodyPart {
    kBodyFeet = 0,
    kBodyWaist = 1,
    kBodyHead = 2
};

class cCameraView;

// What the settings of every kind of camera have (table 0x806646F0).
class cCameraTunables : public cTunables {
public:
    explicit cCameraTunables(const char* name)
        : cTunables(name),
          mCatcherPosOride(false),
          mHideCatcher(false),
          mHideCatcherLegs(false),
          mHideNet(false),
          mSnapOnFocus(true),
          mUpdateOnlyOnce(false),
          mFog(true) {}
    virtual ~cCameraTunables() {}
    virtual void Register();
    // Meant to draw the camera's settings for a programmer; this build draws nothing.
    virtual void DrawDebug(cCameraView* view) {}
    // Where the camera goes for what it follows on a track, and that place held back towards where
    // the camera was.
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap) = 0;
    virtual void DampPosition(const COORD3& last, COORD3* position, float time) = 0;
    // The same for how the camera is turned and how wide it sees.
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view,
                            bool snap) = 0;
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time) = 0;
    // What the camera is about, a place in the list of objects: what it looks at, or what its pole
    // stands at.
    virtual int GetTargetObject() = 0;
    // Places a view by these settings.
    virtual void PlaceView(int track, cCameraView* view, float time, bool snap, bool isNew);

    bool HasFog() const { return mFog; }
    bool IsUpdatedOnlyOnce() const { return mUpdateOnlyOnce; }
    // The catcher is drawn further back.
    bool IsCatcherMoved() const { return mCatcherPosOride; }
    bool IsCatcherHidden() const { return mHideCatcher; }
    bool AreCatcherLegsHidden() const { return mHideCatcherLegs; }
    bool IsNetHidden() const { return mHideNet; }

private:
    // EA's names, from Register.
    bool mCatcherPosOride; // 0x04
    bool mHideCatcher;     // 0x08
    bool mHideCatcherLegs; // 0x0C
    bool mHideNet;         // 0x10
    bool mSnapOnFocus;     // 0x14
    bool mUpdateOnlyOnce;  // 0x18
    bool mFog;             // 0x1C
};

// Camera offsets and damping relative to a location object or marker.
class cCameraLocationSettings {
public:
    cCameraLocationSettings();

    // Adds the location settings to the record that holds them.
    void Register(cTunables* tunables);
    // These do the work of the camera's own (cCameraTunables).
    void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    void DampPosition(const COORD3& last, COORD3* position, float time);

private:
    int mLocationObject;         // 0x00 a place in the list of objects
    unsigned int mLocMarkerName; // 0x04
    bool mRelativeRotation;      // 0x08
    COORD3 mOffset;              // 0x0C
    float mDampingXYZ;           // 0x18
};

// What a camera looks at, how it frames it and how fast it follows.
class cCameraTargetSettings {
public:
    cCameraTargetSettings();
    // Adds the target settings to the record that holds them.
    void Register(cTunables* tunables);
    // These do the work of the camera's own (cCameraTunables).
    void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale, float time);

    int GetTargetObject() const { return mTargetObject; }
    float GetSourceLocDampen() const { return mSourceLocDampen; }

private:
    // EA's names, from Register.
    COORD3 mOffsetAngles;       // 0x00 Pitch, Heading and Roll
    bool mDistanceRelAngles;    // 0x0C
    float mFOV;                 // 0x10 degrees
    bool mLimitFOV;             // 0x14
    float mMinimumFOV;          // 0x18
    float mMaximumFOV;          // 0x1C
    bool mDistanceRelativeFOV;  // 0x20
    float mPitchDamp;           // 0x24
    float mHeadDamp;            // 0x28
    float mRollDamp;            // 0x2C
    float mFOVDamp;             // 0x30
    int mTargetObject;          // 0x34 a place in the list of objects
    int mBodyPart1;             // 0x38
    unsigned int mTgtMarkerName; // 0x3C
    float mTargetParm1;         // 0x40
    float mTargetParm2;         // 0x44
    float mTargetParm3;         // 0x48
    int mTargetObject2;         // 0x4C a second object, for a target between two
    int mBodyPart2;             // 0x50
    float mWeight;              // 0x54 how much of the second object
    bool mRel2UseLimits;        // 0x58
    float mRel2MaxY;            // 0x5C
    float mRel2MaxAffectY;      // 0x60
    float mLateralDrift;        // 0x64
    float mSourceLocDampen;     // 0x68
    bool mFOVOverrideActive;    // 0x6C
    int mOverrideTarget;        // 0x70
    float mOverrideMinDist;     // 0x74
    float mOverrideMaxDist;     // 0x78
    float mOverrideMinFOV;      // 0x7C
    float mOverrideMaxFOV;      // 0x80
    bool mMinDistRelOverrideFOV; // 0x84
    bool mMaxDistRelOverrideFOV; // 0x88
    bool mRevFOVDampOn;         // 0x8C other dampings hold while the picture widens
    float mRevFOVDamp;          // 0x90
    float mRevPitchDamp;        // 0x94
    cCameraHandheldSettings mHandheld; // 0x98
};

// A camera that stands by an object and looks at another (table 0x80664658).
class cCameraBasic : public cCameraTunables {
public:
    cCameraBasic();
    virtual ~cCameraBasic();
    virtual void Register();
    // The basic camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the basic camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return kCameraBasicTypeId; }
    // The name used when registering the basic camera's settings.
    static const char* GetClassName() { return "cCameraBasic"; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    virtual int GetTargetObject() { return mTarget.GetTargetObject(); }

    // Finds a camera's settings by name. The list looks at the name only, so what is found can be a
    // camera of any kind: the free camera of the replay is on a pole.
    static cCameraTunables* Find(const char* name);
    static cCameraTunables* Find(unsigned int nameHash);

private:
    cCameraTargetSettings mTarget;     // 0x20
    cCameraLocationSettings mLocation; // 0xD4
};

// The camera that a programmer flies with a controller (table 0x806645C0).
class cDebugCameraManual : public cCameraTunables {
public:
    cDebugCameraManual();
    virtual ~cDebugCameraManual() {}
    virtual void Register();
    // The debug camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the debug camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return sTypeId; }
    // Works out the class's key in the tuning list, once.
    static void HashClassName() {
        if (sTypeId == 0)
            sTypeId = HashString(GetClassName(), 0);
    }
    // The name used when registering the debug camera's settings.
    static const char* GetClassName() { return "cDebugCameraManual"; }
    virtual cTunables* Create();
    virtual void CopyOwnedDataTo(cTunables* destination);
    virtual void DrawDebug(cCameraView* view);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    virtual int GetTargetObject() { return 0; }
    virtual void PlaceView(int track, cCameraView* view, float time, bool snap, bool isNew);

private:
    COORD3 Move(COORD3 position, cCameraView* view);
    COORD3 Turn(COORD3 angles, cCameraView* view);
    float Zoom(cCameraView* view);

    static unsigned int sTypeId;

    COORD3 mPosition;      // 0x20
    COORD3 mAngles;        // 0x2C
    float mCircleDistance; // 0x38 from the camera to the point that it circles
    int mCircleSwitch;     // 0x3C an eSwitchState: the camera circles a point in front of it
    int mBatterSwitch;     // 0x40 an eSwitchState: the controller moves the batter on deck
};

// A camera at the end of a pole that stands at an object and can turn with it (table 0x80664528).
class cCameraPole : public cCameraTunables {
public:
    cCameraPole();
    virtual ~cCameraPole() {}
    virtual void Register();
    // The pole camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the pole camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return 0xB7E56E61; }
    // The name used when registering the pole camera's settings.
    static const char* GetClassName() { return "cCameraPole"; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void DrawDebug(cCameraView* view);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    // The object the pole stands at.
    virtual int GetTargetObject() { return mRelativeObject; }

    float GetPoleLength() const { return mPoleLength; }
    float GetPoleHeading() const { return mPoleHeading; }
    float GetPolePitch() const { return mPolePitch; }
    void SetPoleLength(float length) { mPoleLength = length; }
    void SetPoleHeading(float heading) { mPoleHeading = heading; }
    void SetPolePitch(float pitch) { mPolePitch = pitch; }

private:
    // EA's names, from Register.
    int mRelativeObject;     // 0x20 a place in the list of objects
    bool mRelativeRotation;  // 0x24
    float mRotateParm1;      // 0x28
    cSpline mPoleDampening;  // 0x2C
    COORD3 mOffset;          // 0x38
    float mOffsetParm1;      // 0x44
    float mOffsetParm2;      // 0x48
    float mOffsetParm3;      // 0x4C
    float mOffsetParm4;      // 0x50
    float mOffsetParm5;      // 0x54
    float mPosDamp;          // 0x58
    float mPoleLength;       // 0x5C
    bool mMangleLength;      // 0x60
    float mMinLength;        // 0x64
    float mMaxLength;        // 0x68
    float mRelativeDomain;   // 0x6C
    float mPoleHeading;      // 0x70 in radians
    float mPolePitch;        // 0x74 in radians
    cCameraTargetSettings mTarget; // 0x78
    bool mTestWallCollisions; // 0x12C
    bool mFunkyGameCamLogic; // 0x130
};

// A camera that keeps its place by a runner (table 0x80664490).
class cRunnerCam : public cCameraTunables {
public:
    cRunnerCam();
    virtual ~cRunnerCam() {}
    virtual void Register();
    // The runner camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the runner camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return 0x2B376453; }
    // The name used when registering the runner camera's settings.
    static const char* GetClassName() { return "cRunnerCam"; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void DrawDebug(cCameraView* view);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    // The runner is not in the list of objects.
    virtual int GetTargetObject() { return 0; }

private:
    COORD3 mOffsetPos;
    float mPosDamp;
    COORD3 mRotation;
    float mFOV;
};

// Registers the kinds of camera with the tuning list.
void RegisterCameras();

#endif
