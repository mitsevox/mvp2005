// presentationview.h: cPresentationView, one layer of what a scene shows. A layer has its own
// viewport, its own camera and script playback, and its own clock, so a replay can run in one
// layer while the game stands still in another. The class name and this header's name are ours: the
// binary names neither (constructor 0x8031DD54).
// In progress: only the members read by reconstructed code are described.
#ifndef PRESENTATIONVIEW_H
#define PRESENTATIONVIEW_H

class cCameraView;
class cPresentationCamera;
class cTPScene;
class cScriptPlayback;

extern "C" void fn_803296AC();

namespace EAGL { class ViewPort; }

// What the renderer asks of a layer.
class cPresentationViewBase {
public:
    virtual void SetScreenSize(float width, float height) = 0;
    virtual void BeginView() = 0;
    virtual void EndView() = 0;
};

// What a layer's +0x10 points to. In progress: its type and every other member are unknown.
struct cPresentationViewUnk10 {
    char mPad00[0x14];
    int mUnk14;                    // 0x14 unknown use: no debug text over the players when set
};

class cPresentationView : public cPresentationViewBase {
public:
    // viewport names the part of the screen the layer draws to. Without a scene the layer is flat,
    // as the menus are.
    cPresentationView(cTPScene* scene, const char* viewport, int kind, EAGL::ViewPort* viewPort);
    virtual void SetScreenSize(float width, float height);
    virtual void BeginView();
    virtual void EndView();
    virtual ~cPresentationView();

    // Give the layer something to run scripts with, and a camera: one the scripts move, or one that
    // stays on a base.
    void CreatePlayback(cTPScene* scene);
    void CreateCamera(cTPScene* scene);
    void CreateBaseCamera(cTPScene* scene);

    // Returns the clock to zero and stops the layer's scripts.
    void Reset();
    // Selects the part of the screen the layer draws to by the name of its viewport record.
    void SetViewport(const char* name);
    // Moves the layer's clock to the next frame, stopping at the last frame recorded when the
    // layer is a replay.
    void AdvanceTime();
    // Sets the colour the layer clears its part of the screen to.
    void SetBackgroundColour(unsigned int colour);

    // The layer's time in seconds. A layer that is not a replay follows the layer it is linked to.
    const float GetTime()
    {
        return mReplay || !mTimeSource ? mTime : mTimeSource->GetTime();
    }

    // How far the layer's clock moves each frame, in seconds.
    const float GetRate()
    {
        return mReplay || !mTimeSource ? mRate : mTimeSource->GetRate();
    }

    // Switches the layer between the live game and a replay.
    void SetReplay(int replay)
    {
        if (mReplay != replay)
            fn_803296AC();
        mReplay = replay;
    }

    // Places the layer's clock.
    void SetTime(float time) { mTime = time; }
    // Sets how far the clock moves each frame, in seconds.
    void SetRate(float rate) { mRate = rate; }

    int mVisible;                  // 0x04 whether the layer is drawn
    EAGL::ViewPort* mViewPort;     // 0x08 the renderer's viewport
    cCameraView* mCameraView;      // 0x0C where the layer is seen from
    cPresentationViewUnk10* mUnk10; // 0x10
    char mPad14[8];                // 0x14 layout unknown
    cTPScene* mScene;              // 0x1C the scene the layer shows
    char mPad20[0x18];             // 0x20 layout unknown
    int mUnk38;                    // 0x38 unknown use: set, no reflections are drawn for the layer
    cPresentationCamera* mCamera;  // 0x3C camera for this layer
    cScriptPlayback* mPlayback;    // 0x40 runs the camera and actor scripts of this layer
    int mReplay;                   // 0x44 the clock runs over recorded frames
    cPresentationView* mTimeSource; // 0x48 the layer whose clock this one follows
    float mTime;                   // 0x4C seconds
    float mRate;                   // 0x50 seconds the clock moves each frame
    int mKind;                     // 0x54 the constructor's third argument
    char mPad58[0x5C];             // 0x58 layout unknown
};

#endif
