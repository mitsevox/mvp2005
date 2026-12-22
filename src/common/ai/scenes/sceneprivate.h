#ifndef SCENEPRIVATE_H
#define SCENEPRIVATE_H

#include "common/animation/animactor.h"
#include "common/clamp.h"
#include "realcore/realmath.h"

class cFEIngameReplay;
class cPlayer;
class cTPScene;

// A scene actor and the art asset key used to order it.
struct cSceneSortEntry {
    cPlayer* mPlayer;
    char mKey[16];
};

// Keeps what the ballpark's collision tests find (constructor 0x8019B24C). In progress: its code is
// still in assembly.
class cColliderManager : public cAnimClient {
public:
    cColliderManager(cTPScene* scene);
    virtual ~cColliderManager();
    virtual void ClientSlot5();
    virtual void Update();
    virtual void Slot17();

    void Reset();

private:
    char mPad24[0x3C8];
};

// Something the scene can own that nothing in this build makes (destructor 0x8019D014).
class Unk8019D014 {
public:
    ~Unk8019D014();
};

// The scene-owned replay state. In progress: only the fields used here are described.
class cSceneReplay {
public:
    cSceneReplay(cTPScene* scene);
    virtual ~cSceneReplay();

    void Reset();
    void Stop();
    // Plays the pitch again for a highlight, from just after its release.
    void StartHighlight();
    void CheckQuickReplayRequest();
    void StartQuickReplay(int controller);
    // Whether there is a pitch to show again and nothing else is being shown.
    int CanReplay();
    // Runs the controls of whoever may move the replay, and leaves it when it is over.
    void Update();
    bool NextController(int& controller);
    void StopAutoPlay();
    void NextCamera();
    // The last moment the replay shows, in seconds.
    float GetEndTime();
    // Begins or ends the replay.
    void SetActive(int active);
    // The camera it is seen from; 0 is the free one.
    int GetCamera() const { return mCamera; }
    // A replay is being shown.
    int IsActive() const { return mActive; }
    // It shows the last pitch only.
    int IsQuick() const { return mQuick; }
    // Draws what is shown over a replay.
    void Draw();
    // How fast it is moved by hand: 1 is as fast as the game.
    float GetSpeed() const { return mSpeed; }
    // The play button is down: the replay runs as fast as the game.
    bool IsPlaying() const { return mPlaying; }

private:
    // When the last pitch left the pitcher's hand, or -1 when none has.
    float GetPitchTime();
    void Leave();
    void UpdateSpeed(int controller);
    void UpdateCameraControls(int controller);
    void UpdateManualCameraPosition(int controller);
    void PressPlayButton();
    void DrawCameraMarker();
    void SetSpeed(float speed) { mSpeed = speed; }

    cTPScene* mScene;      // 0x00 owns this replay state
    COORD3 mPosition;      // 0x04 replay position
    int mUnk10;            // 0x10 written by the camera update
    int mUnk14;            // 0x14 read by the camera update
    int mQuick;            // 0x18 shows the last pitch only, with cameras of its own
    int mAutoPlay;         // 0x1C runs slowly by itself until someone moves it
    int mActive;           // 0x20 replay activation state
    float mSpeed;          // 0x24 how fast it is moved: 1 is as fast as the game
    // The replay's controls on the screen, or 0.
    cFEIngameReplay* mScreen; // 0x28
    bool mPlaying;         // 0x2C runs at full speed by itself
    int mButtonDeadline;   // 0x30 timer tick when the play button lets go
    int mButtonPressed;    // 0x34 the play button is shown pressed
    int mCamera;           // 0x38 selected replay-camera index
};

// Map a tuning weight to a value between the two endpoints.
inline float InterpolateSceneValue(float low, float weight, float high)
{
    return low + weight * (high - low);
}

inline float ClampSceneValue(float low, float value, float high)
{
    return CLAMP(value, low, high);
}

#endif
