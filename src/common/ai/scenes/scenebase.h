// scenebase.h: cSceneBase, the part of a scene that shows it and records it: six layers with a
// camera and a clock each, and the samples a replay plays back. cScene adds the game on top. The
// class name, its members' names and this header's name are ours: the binary names none of them.
#ifndef SCENEBASE_H
#define SCENEBASE_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/presentationview.h"
#include "common/animation/animactor.h"
#include "realcore/realmath.h"
#include "unk/unk_803249D4.h"

class cRandomGenerator;
class cSceneObject;

// What a scene's +0x54C points to. In progress: its type and every other member are unknown.
struct cSceneUnk54C {
    char mPad0[0xC];             // 0x000 layout unknown
    cSceneObject* mUnkC;         // 0x00C unknown use: the linear chooser measures to its position
    struct {
        char mPad0[0x14];        // 0x000 layout unknown
        int mUnk14;              // 0x014 unknown use: no debug text over the players when set
    }* mUnk10;                   // 0x010
    char mPad14[0x30];           // 0x014 layout unknown
    int mReplay;                 // 0x044 the frames shown are recorded ones
    char mPad48[0xC];            // 0x048 layout unknown
    int mUnk54;                  // 0x054 unknown use: no debug text over the players when 1
};

// In progress: what several members and three of the virtual functions are for is unknown.
class cSceneBase : public cAnimClient, public cLibNodeUser {
public:
    enum { kLayerCount = 6, kMainLayer = 1 };

    cSceneBase();
    virtual ~cSceneBase();

    virtual void ClientSlot5() {}
    virtual void Update() {}

    // Returns the frame counters and the unknown members to zero.
    virtual void Reset();
    // Clears the counters and the recorded samples before another game is shown.
    virtual void ResetForNewScene();
    // Runs the layers' scripts. The base has none.
    virtual void UpdateScripts() {}
    // Moves each layer's clock on by a frame.
    virtual void UpdateLayers();
    virtual int GetUnkA8() { return 0; }
    virtual COORD3 GetUnkB0()
    {
        COORD3 position = { 0.0f };
        return position;
    }

    // Receives the events of the nodes linked to this one. The base ignores them.
    virtual void OnEvent(int event, void* payload) {}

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
    int mUnk548;                 // 0x548 cleared by Reset
    cSceneUnk54C* mUnk54C;       // 0x54C unknown use: the linear chooser reads it
    int mUnk550;                 // 0x550 cleared by Reset
    cRandomGenerator* mRandom;   // 0x554 the generator the choosers draw from
    int mUnk558;                 // 0x558 cleared by the constructor
    int mUnk55C;                 // 0x55C cleared by Reset

private:
    // The replay time that the right stick of the watching controller moves to.
    float ScrubReplayTime(cPresentationView* layer);
};

#endif
