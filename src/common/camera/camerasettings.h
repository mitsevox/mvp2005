#ifndef CAMERASETTINGS_H
#define CAMERASETTINGS_H

#include "gamelib/tunables.h"
#include "realcore/realmath.h"

// Common camera tuning record. In progress: the base table is at 0x806646F0.
class cCameraTunables : public cTunables {
public:
    explicit cCameraTunables(const char* name);
    virtual ~cCameraTunables() {}
    virtual void Register();

    bool HasFog() const { return mFog; }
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

private:
    int mLocationObject;
    unsigned int mLocMarkerName;
    bool mRelativeRotation;
    COORD3 mOffset;
    float mDampingXYZ;
};

// Basic camera's named tuning record. In progress: table 0x80664658 and factory size 0xF0.
class cCameraBasic : public cCameraTunables {
public:
    cCameraBasic();
    virtual ~cCameraBasic();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static const char* GetClassName();
    static cCameraBasic* Find(const char* name);
    static cCameraBasic* Find(unsigned int nameHash);

private:
    char mPad20[0xB4];  // Other basic camera tuning state before the location settings.
    cCameraLocationSettings mLocation;
};

// Debug camera's named tuning record. In progress: table 0x806645C0 and factory size 0x44.
class cDebugCameraManual : public cCameraTunables {
public:
    cDebugCameraManual();
    virtual ~cDebugCameraManual() {}
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static const char* GetClassName();

private:
    char mPad20[0x24];  // Manual camera's tuning members.
};

// Pole camera's named tuning record. In progress: table 0x80664528 and factory size 0x134.
class cCameraPole : public cCameraTunables {
public:
    cCameraPole();
    virtual ~cCameraPole();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static const char* GetClassName();

private:
    char mPad20[0x114];  // Pole camera's tuning members, including its spline.
};

// Runner camera's named tuning record. In progress: table 0x80664490 and factory size 0x40.
class cRunnerCam : public cCameraTunables {
public:
    cRunnerCam();
    virtual ~cRunnerCam();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();

    static const char* GetClassName();

private:
    COORD3 mOffsetPos;
    float mPosDamp;
    COORD3 mRotation;
    float mFOV;
};

#endif
