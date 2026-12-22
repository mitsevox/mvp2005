#ifndef CAMERASETTINGS_H
#define CAMERASETTINGS_H

#include "common/spline.h"
#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// The keys of the basic and the debug camera's records in the tuning list. The debug camera's is
// worked out from its name when the first one is made.
static const unsigned int kCameraBasicTypeId = 0xB38E54D3;
extern unsigned int lbl_8061EDB8;

inline COORD3& operator*=(COORD3& v, float s) {
    v.x *= s;
    v.y *= s;
    v.z *= s;
    return v;
}

class cCameraView;

// Common camera tuning record. In progress: the base table is at 0x806646F0.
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
    // What the camera looks at, a place in the list of objects.
    virtual int GetTargetObject() = 0;
    // Places a view by these settings.
    virtual void PlaceView(int track, cCameraView* view, float time, bool snap, bool isNew);

    bool HasFog() const { return mFog; }
    bool IsUpdatedOnlyOnce() const { return mUpdateOnlyOnce; }
    // The catcher is drawn further back.
    bool IsCatcherMoved() const { return mCatcherPosOride; }
    bool IsCatcherHidden() const { return mHideCatcher; }
    bool AreCatcherLegsHidden() const { return mHideCatcherLegs; }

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
    int mLocationObject;
    unsigned int mLocMarkerName;
    bool mRelativeRotation;
    COORD3 mOffset;
    float mDampingXYZ;
};

// What a camera looks at, how it frames it and how fast it follows. In progress: only the object is
// known.
class cCameraTargetSettings {
public:
    cCameraTargetSettings();
    // Adds the target settings to the record that holds them.
    void Register(cTunables* tunables);
    // These do the work of the camera's own (cCameraTunables).
    void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale, float time);

    int GetTargetObject() const { return mTargetObject; }

private:
    char mPad0[0x34];
    int mTargetObject; // 0x34 a place in the list of objects
    char mPad38[0x7C];
};

// Basic camera's named tuning record. In progress: table 0x80664658 and factory size 0xF0.
class cCameraBasic : public cCameraTunables {
public:
    cCameraBasic();
    virtual ~cCameraBasic();
    virtual void Register();
    // The basic camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the basic camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return kCameraBasicTypeId; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    virtual int GetTargetObject() { return mTarget.GetTargetObject(); }

    // The name used when registering the basic camera's settings.
    static const char* GetClassName() { return "cCameraBasic"; }
    static cCameraBasic* Find(const char* name);
    static cCameraBasic* Find(unsigned int nameHash);

private:
    cCameraTargetSettings mTarget;     // 0x20
    cCameraLocationSettings mLocation; // 0xD4
};

// Debug camera's named tuning record. In progress: table 0x806645C0 and factory size 0x44.
class cDebugCameraManual : public cCameraTunables {
public:
    cDebugCameraManual();
    virtual ~cDebugCameraManual() {}
    virtual void Register();
    // The debug camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the debug camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return lbl_8061EDB8; }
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

    // Works out the class's key in the tuning list, once.
    static void HashClassName() {
        if (lbl_8061EDB8 == 0)
            lbl_8061EDB8 = HashString(GetClassName(), 0);
    }
    // The name used when registering the debug camera's settings.
    static const char* GetClassName() { return "cDebugCameraManual"; }

private:
    // What the members are for is unknown, but for the places the constructor gives them.
    COORD3 mUnk20; // 0x20
    COORD3 mUnk2C; // 0x2C
    float mUnk38;  // 0x38
    int mUnk3C;    // 0x3C
    int mUnk40;    // 0x40
};

// Pole camera's named tuning record. In progress: table 0x80664528 and factory size 0x134.
class cCameraPole : public cCameraTunables {
public:
    cCameraPole();
    virtual ~cCameraPole() {}
    virtual void Register();
    // The pole camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the pole camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return 0xB7E56E61; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void DrawDebug(cCameraView* view);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    // The object the pole stands at.
    virtual int GetTargetObject() { return mRelativeObject; }

    // The name used when registering the pole camera's settings.
    static const char* GetClassName() { return "cCameraPole"; }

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

// Runner camera's named tuning record. In progress: table 0x80664490 and factory size 0x40.
class cRunnerCam : public cCameraTunables {
public:
    cRunnerCam();
    virtual ~cRunnerCam() {}
    virtual void Register();
    // The runner camera's name in the tuning interface.
    virtual const char* GetName() { return GetClassName(); }
    // The key of the runner camera's records in the tuning list.
    virtual unsigned int GetTypeId() { return 0x2B376453; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void DrawDebug(cCameraView* view);
    virtual void FindPosition(int track, COORD3* position, cCameraView* view, bool snap);
    virtual void DampPosition(const COORD3& last, COORD3* position, float time);
    virtual void FindAngles(int track, COORD3* angles, float* scale, cCameraView* view, bool snap);
    virtual void DampAngles(const COORD3& last, COORD3* angles, float* scale, float lastScale,
                            float time);
    // The runner is not in the list of objects.
    virtual int GetTargetObject() { return 0; }

    // The name used when registering the runner camera's settings.
    static const char* GetClassName() { return "cRunnerCam"; }

private:
    COORD3 mOffsetPos;
    float mPosDamp;
    COORD3 mRotation;
    float mFOV;
};

#endif
