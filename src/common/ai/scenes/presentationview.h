// presentationview.h: cPresentationView, one layer of what a scene shows. A layer has its own
// viewport, its own camera and script playback, and its own clock, so a replay can run in one
// layer while the game stands still in another. The class name and this header's name are ours: the
// binary names neither (constructor 0x8031DD54).
// In progress: only the members read by reconstructed code are described.
#ifndef PRESENTATIONVIEW_H
#define PRESENTATIONVIEW_H

class cCameraView;
class cPresentationCamera;
class cScene;
class cScriptPlayback;

extern "C" void fn_803296AC();

namespace EAGL { class ViewPort; }

// What the renderer needs of a layer. In progress: what the slots do is unknown.
class cPresentationViewBase {
public:
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
};

class cPresentationView : public cPresentationViewBase {
public:
    cPresentationView(cScene* scene, const char* viewport, int unk54, EAGL::ViewPort* viewPort);
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual ~cPresentationView();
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
    char mPad10[0xC];              // 0x10 layout unknown
    cScene* mScene;                // 0x1C the scene the layer shows
    char mPad20[0x1C];             // 0x20 layout unknown
    cPresentationCamera* mCamera;  // 0x3C camera for this layer
    cScriptPlayback* mPlayback;    // 0x40 runs the camera and actor scripts of this layer
    int mReplay;                   // 0x44 the clock runs over recorded frames
    cPresentationView* mTimeSource; // 0x48 the layer whose clock this one follows
    float mTime;                   // 0x4C seconds
    float mRate;                   // 0x50 seconds the clock moves each frame
    char mPad54[0x60];             // 0x54 layout unknown
};

#endif
