#ifndef PRESENTATION_CAMERA_H
#define PRESENTATION_CAMERA_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/camera/cameraview.h"
#include "common/camera/handheldcamera.h"
#include "gamelib/corelib/libnode.h"

class cCameraPole;
class cDebugCameraManual;
class cTPScene;

// What the camera of a game shows. The debug camera and the scripts leave the state alone.
enum eCameraState {
    kCameraNone = 0,
    kCameraFielding = 1,
    kCameraBatting = 2,
    kCameraLooseBall = 3,    // a pitch got away, or a bunt: seen as fielding is
    kCameraPlayStarting = 4  // a play starts without a pitch: seen as batting is
};

// The view behind the pitcher, in the player's choice of views.
static const int kPitcherView = 5;

// The camera of one of a scene's layers (constructor 0x802D39EC, table 0x80664430). It chooses the
// settings that the layer is seen by from what happens in the game, unless a script, the replay or
// a programmer has the camera.
class cPresentationCamera : public cLibNodeUser {
public:
    // With the last argument set the camera has one view only, and none for the replay, a runner
    // or the programmer.
    cPresentationCamera(cTPScene* scene, cPresentationView* view, int mainViewOnly);
    virtual ~cPresentationCamera();
    // Goes to another state when the game reaches a point that is seen by another camera.
    virtual void OnEvent(int event, cGameEvent* payload, int value);
    // Chooses the settings and puts the views in their places.
    virtual void Update(int track);
    // Writes where the debug camera is, and the name of the camera, on the screen.
    virtual void DrawDebug();
    virtual void Restart();
    virtual void Reset();
    // The name of the gameplay camera that shows a camera state.
    virtual const char* GetStateCameraName(int state);
    // Whether the player sees the batter from the camera that the game gives them.
    virtual bool IsBattingView();
    // Whether that camera is the one behind the pitcher.
    virtual bool IsPitcherView();

    void RequestNamedCamera(int useName, const char* name);
    // Gives the main view the replay events that the layer's script works from.
    void TakeScriptArguments();
    // Opens or closes the small second picture. A script plays in it.
    void SetPictureInPicture(int visible, unsigned int mainViewport, unsigned int insetViewport,
                             unsigned int script);
    // Goes to another state at the next update.
    void ChangeState(int state);
    // Has a script's camera replace the gameplay camera, or gives it back.
    void SetScriptCamera(int on, unsigned int camera);
    // Has the camera move from one of a script's cameras to another. blend is how far it has gone,
    // from 0 to 1.
    void SetScriptMovement(int on, unsigned int startCamera, unsigned int endCamera,
                           const cCameraHandheldSettings* handheld, const float blend,
                           float posDamp, float pitchDamp, float headDamp, float rollDamp,
                           float fovDamp, int snap);
    // Has the layer follow a runner, or hides it without one.
    void ShowRunner(cPlayer* runner);
    // A point above the pitcher, where the screen puts the meter of the throw.
    COORD3 GetPitcherMeterPoint();
    // Starts the replay's free camera from its settings.
    void ResetReplayCamera();
    // Chooses the cameras behind the plate by the player's choice of view and the batter's height
    // in inches. A preview shows a view while the menu asks about it.
    void SetBattingView(int view, int height, int preview);
    void SetBattingView(int view, int preview);

    // A script has replaced the gameplay camera, with its own camera or its own movement.
    bool IsOverridden() const { return mMovementOverridden || mCameraOverridden; }

    // The settings of the camera that the layer is seen from.
    cCameraTunables* GetTunables() const { return mView->mCameraView->GetTunables(); }

    // Whether the ball is seen from behind home plate.
    int IsSeenFromBehindHome() const { return mBehindHome; }

    // The name of the camera that shows the fielders.
    const char* GetFieldingCamera() const { return mFieldingCamera; }

    // Moves straight to the next camera instead of blending to it.
    void Snap() { mSnap = true; }

    int mDebugCameraOn; // Someone flies the camera by hand.
    int mAssignmentsCameraOn; // The menu's line AssignmentsCamera is on.

protected:
    // For the camera of a base, which has a view of its own.
    cPresentationCamera() {}

    void OnBaseballEvent(int event, cGameEvent* payload, int value);
    void OnPracticeEvent(int event, cGameEvent* payload, int value);
    void OnGameCannonEvent(int event, cGameEvent* payload, int value);
    void OnDuelEvent(int event, cGameEvent* payload, int value);
    void OnPitcherShowdownEvent(int event, cGameEvent* payload, int value);
    // The names of the cameras that show a state in each kind of game.
    const char* GetBaseballCameraName(int state);
    const char* GetHomeRunDerbyCameraName(int state);
    const char* GetGameCannonCameraName(int state);
    const char* GetDuelCameraName(int state);
    const char* GetPitcherShowdownCameraName(int state);
    // Goes to the state that waits, once its time has come.
    void UpdateDelayedState();
    // Gives the replay's view the camera chosen for it. Returns whether that is another one.
    int UpdateReplayCamera();
    // Tells the AI that the main layer no longer shows the pitcher.
    void ClearPitcherFlag();
    // Turns the player's choice of view into the one that the game can show now.
    void ResolveBattingView(int* view);

    // Whether the fielding is seen from one of the two cameras behind home plate.
    bool IsBehindHome() const;
    void SetBattingCameras(const char* left, const char* right)
    {
        strcpy(mLeftBattingCamera, left);
        strcpy(mRightBattingCamera, right);
    }
    void SetFieldingCamera(const char* name) { strcpy(mFieldingCamera, name); }

    int mCameraOverridden;      // 0x14 a script's camera replaces the gameplay camera
    int mRunnerShown;           // 0x18 the layer follows a runner
    unsigned int mScriptCamera; // 0x1C the script's camera, or where its movement starts
    unsigned int mScriptEndCamera; // 0x20 where the movement ends
    float mBlend;               // 0x24 how far the movement has gone, from 0 to 1
    int mMovementOverridden;    // 0x28 a script moves the camera
    int mUnk2C;                 // 0x2C unknown use: cleared by Reset
    float mPosDamp;             // 0x30 how much the movement holds each part back
    float mPitchDamp;           // 0x34
    float mHeadDamp;            // 0x38
    float mRollDamp;            // 0x3C
    float mFOVDamp;             // 0x40
    cCameraHandheldSettings mHandheld; // 0x44 how the movement shakes
    cTPScene* mScene;           // 0x60
    cPresentationView* mView;   // 0x64 the layer it is the camera of
    cDebugCameraManual* mDebugCamera; // 0x68 the settings of the debug camera's view
    cCameraView* mReplayView;   // 0x6C
    cCameraView* mMainView;     // 0x70

public:
    cCameraView* mDebugView;    // 0x74 where the debug camera looks from

protected:
    cCameraView* mRunnerView;   // 0x78
    int mState;                 // 0x7C an eCameraState
    int mNextState;             // 0x80 the state that the next update goes to
    int mStartMode;             // 0x84 how its camera starts (cCameraView::SetTunables)
    int mDelayedState;          // 0x88 a state that waits, or 0
    float mDelay;               // 0x8C seconds until it starts
    int mDelayedStartMode;      // 0x90 how its camera starts
    int mBehindHome;            // 0x94 the ball is seen from behind home plate
    int mUseNamedCamera;        // 0x98
    unsigned int mCameraKey;    // 0x9C

public:
    int mShowName;              // 0xA0 the name of the camera is shown

protected:
    char mCameraName[32];       // 0xA4
    int mMainViewOnly;          // 0xC4 the constructor's last argument
    char mLeftBattingCamera[32]; // 0xC8 the camera behind the plate for a left-handed batter
    char mRightBattingCamera[32]; // 0xE8
    char mPostHitCamera[32];    // 0x108 the camera behind the plate once the ball is hit
    char mFieldingCamera[32];   // 0x128
    bool mSnap;                 // 0x148 the next camera starts at its place
    int mHeld;                  // 0x14C nothing is updated
    int mPickOff;               // 0x150 a pickoff throw was started
    int mPreviewing;            // 0x154 the menu shows a view that is not chosen yet
    int mPreviewView;           // 0x158 that view
    int mFieldingViewHeld;      // 0x15C the fielding camera stays the one it is
    cCameraTunables* mRunnerCamera; // 0x160
    cCameraPole* mReplayCamera; // 0x164 the replay's free camera
};

// The camera of a layer that shows one of the bases (table 0x806643D0). It follows the runner who
// goes there and never looks at the game.
class cBaseCamera : public cPresentationCamera {
public:
    cBaseCamera(cTPScene* scene, cPresentationView* view);
    virtual ~cBaseCamera();
    virtual void OnEvent(int event, cGameEvent* payload, int value) {}
    virtual void Update(int track);
    virtual void DrawDebug();
    virtual void Restart();
    virtual bool IsBattingView() { return false; }
    virtual bool IsPitcherView() { return false; }
};

#endif
