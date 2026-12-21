#ifndef SCENEPRIVATE_H
#define SCENEPRIVATE_H

#include "realcore/realmath.h"

class cScene;
class cSceneObject;

// A scene actor and the art asset key used to order it.
struct cSceneSortEntry {
    cSceneObject* mObject;
    char mKey[16];
};

// The scene-owned replay state. In progress: only the fields used here are described.
class cSceneReplay {
public:
    cSceneReplay(cScene* scene);
    virtual ~cSceneReplay();

    void Reset();
    void Stop();
    void CheckQuickReplayRequest();
    bool NextController(int& controller);
    void ClearCameraRequest();
    void NextCamera();
    // A replay is being shown.
    int IsActive() const { return mActive; }

private:
    void SetActive(int active);
    void StartQuickReplay(int controller);
    void UpdateCameraControls(int controller);
    void UpdateManualCameraPosition(int controller);
    void StartCameraTransition();

    cScene* mScene;        // 0x00 owns this replay state
    COORD3 mPosition;      // 0x04 replay position
    int mUnk10;            // 0x10 written by the camera update
    int mUnk14;            // 0x14 read by the camera update
    int mManual;           // 0x18 selects which camera modes to skip
    int mCameraRequest;    // 0x1C cleared when a camera request is consumed
    int mActive;           // 0x20 replay activation state
    float mUnk24;          // 0x24 clock value in replay setup
    void* mCameraResource; // 0x28 loaded replay camera resource
    int mUnk2C;            // 0x2C still unresolved
    int mCameraTransitionDeadline; // 0x30 timer tick when the transition expires
    int mCameraTransitionPending;  // 0x34 remains set until the transition expires
    int mCamera;           // 0x38 selected replay-camera index
};

// Map a tuning weight to a value between the two endpoints.
inline float InterpolateSceneValue(float low, float weight, float high)
{
    return low + weight * (high - low);
}

// Keep a scene value between the supplied endpoints.
#define CLAMP(value, low, high) \
    ((value) > (high) ? (high) : (value) < (low) ? (low) : (value))

inline float ClampSceneValue(float low, float value, float high)
{
    return CLAMP(value, low, high);
}

#endif
