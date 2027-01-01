#ifndef GC_NATIVEPAD_H
#define GC_NATIVEPAD_H

#include "common/input/padinput.h"
#include <dolphin/pad.h>

// The places of the samples in PadState.
enum ePadAxis {
    AXIS_ANY = 0, // set once any of the others was in use, never cleared
    AXIS_RIGHT = 1,
    AXIS_LEFT = 2,
    AXIS_DOWN = 3,
    AXIS_UP = 4,
    AXIS_Z = 5,
    AXIS_A = 6,
    AXIS_B = 7,
    AXIS_X = 8,
    AXIS_Y = 9,
    AXIS_START = 10,
    AXIS_L = 11,
    AXIS_R = 12,
    AXIS_STICK_RIGHT = 13,
    AXIS_STICK_LEFT = 14,
    AXIS_STICK_UP = 15,
    AXIS_STICK_DOWN = 16,
    AXIS_CSTICK_RIGHT = 17,
    AXIS_CSTICK_LEFT = 18,
    AXIS_CSTICK_UP = 19,
    AXIS_CSTICK_DOWN = 20,
    NUM_AXES = 21
};

// One sample of a pad. An axis goes from 0 to 1. A full push of a stick gives a little more when each axis
// has a dead zone of its own.
struct PadState {
    int mConnected;
    float mAxes[NUM_AXES];
    float mViewHeading;
};

// What GetBackendName answers.
extern const char* gPadBackendName;

// A pad that holds the state it was sampled in. The class name is ours.
class cSampledPad : public cPadInput {
public:
    cSampledPad();
    virtual ~cSampledPad() {}
    virtual int IsConnected();
    virtual int GetAxisCount();
    virtual float GetAxis(int axis);
    virtual void SetAxis(int axis, float value);
    virtual const char* GetBackendName() { return gPadBackendName; }
    virtual int UnusedQuery1() { return 0; }
    virtual float GetViewHeading() { return mState.mViewHeading; }
    virtual void SetViewHeading(float heading) { mState.mViewHeading = heading; }
    virtual int GetButtonAxis(int button);
    virtual int GetStateSize();
    virtual void SetState(const void* state);

protected:
    PadState mState;
};

// The GameCube's pad, with its rumble motor.
class cNativePad : public cSampledPad {
public:
    cNativePad(int port);
    virtual ~cNativePad() {}
    virtual int HasRumble() { return 1; }
    virtual void StartStrongRumble(float strength, int frames);
    virtual void StartLightRumble(float strength, int frames);
    virtual void EnableRumble(int enabled);
    virtual void SetConsoleMappings();
    virtual void SampleState(void* state);

private:
    void UpdateRumble();

    // For each port: the last good status, or an empty one once the controller stops answering, and the
    // newest status.
    static PADStatus sLastStatus[PAD_MAX_CONTROLLERS];
    static PADStatus sStatus[PAD_MAX_CONTROLLERS];

    int mPort;
    int mRumbleChanged;
    int mRumbleEnabled;
    int mStrongFrames;    // frames left, -1 for no end
    float mStrongRumble;
    int mLightFrames;
    float mLightRumble;
    int mMotorFrames;     // frames since the motor started, 0 while it rests
    int mMotor;           // what the motor was last told, 0 for a stop
    int mMotorRest;       // frames before it may start again
};

// Make the pads of the first ports, and let go of them.
extern "C" int InitializeNativePadBackend(cPadInput** pads, int count);
extern "C" void ShutdownNativePadBackend();

#endif
