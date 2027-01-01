// scenebase.h: cSceneBase, the part of a scene that shows it and records it: six layers with a
// camera and a clock each, and the samples a replay plays back. cTPScene adds the game on top. The
// class name, its members' names and this header's name are ours: the binary names none of them.
#ifndef SCENEBASE_H
#define SCENEBASE_H

#include "common/ai/scenes/presentationview.h"
#include "common/animation/animclient.h"
#include "gamelib/corelib/libnode.h"
#include "realcore/realmath.h"
#include "common/replay/timelinesamples.h"

class cRandomGenerator;

// In progress: what several members and three of the virtual functions are for is unknown.
class cSceneBase : public cAnimClient, public cLibNodeUser {
public:
    // The first layer is for a picture on the ballpark's big screen, but nothing makes it. The ones
    // after the main layer are the small pictures of the bases. The inset is the small second
    // picture beside the menus.
    enum {
        kJumboLayer = 0,
        kMainLayer = 1,
        kFirstPiPLayer = 2,
        kLastPiPLayer = 4,
        kInsetLayer = 5,
        kLayerCount = 6
    };

    cSceneBase();
    virtual ~cSceneBase();

    virtual void UpdateFrame() {}
    virtual void Update() {}

    // Returns the frame counters and the unknown members to zero.
    virtual void Reset();
    // Clears the counters and the recorded samples before another game is shown.
    virtual void ResetForNewScene();
    // Runs the layers' scripts. The base has none.
    virtual void UpdateScripts() {}
    // Moves each layer's clock on by a frame.
    virtual void UpdateLayers();
    virtual int GetUnusedNumber() { return 0; }
    virtual COORD3 GetUnusedPoint()
    {
        COORD3 position = { 0.0f };
        return position;
    }

    // Receives the events of the nodes linked to this one. The base ignores them.
    virtual void OnEvent(int event, cGameEvent* payload, int value) {}

    cPresentationView* GetLayer(int layer);
    // The main layer's clock, in seconds.
    float GetTime();
    // How long the game has run, in seconds.
    float GetFrameTime() { return mFrameCount * (1.0f / 60.0f); }
    // Places the main layer's clock, unless the game is fast-forwarding.
    void SetTime(float time);
    // Sets how many frames the main layer's clock moves for each frame drawn.
    void SetRate(float rate);
    // Sets the colour every layer clears its part of the screen to.
    void SetBackgroundColour(unsigned int colour);
    // Whether the main layer shows a frame at least two behind the newest one.
    bool IsBehind();
    // Counts another recorded frame.
    void AdvanceFrame();
    // The time of the newest frame, in seconds from the first.
    float GetLastFrameTime() const { return mLastFrame * (1.0f / 60.0f); }

    cPresentationView* mLayers[kLayerCount]; // 0x030 the layers, back to front
    unsigned int mLastFrame;     // 0x048 the highest frame reached
    unsigned int mFrameCount;    // 0x04C frames counted at 60 Hz; the runner times windows by it
    cTimelineSamples mSamples;   // 0x050 what a replay plays back
    int mIsDisabled;             // 0x548 the scene stands still and is not drawn; nothing sets it
    cPresentationView* mDrawnLayer; // 0x54C the layer being drawn
    int mDrawnTrack;             // 0x550 the track of the players the drawn layer shows
    cRandomGenerator* mRandom;   // 0x554 the generator the choosers draw from
    int mUnk558;                 // 0x558 cleared by the constructor
    int mTicksLeft;              // 0x55C ticks this frame still has to run

private:
    // The replay time that the triggers of the watching controller move to.
    float ScrubReplayTime(cPresentationView* layer);
};

#endif
