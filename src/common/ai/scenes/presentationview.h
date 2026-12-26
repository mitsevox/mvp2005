// presentationview.h: cPresentationView, one layer of what a scene shows. A layer has its own
// viewport, its own camera and script playback, and its own clock, so a replay can run in one
// layer while the game stands still in another. The class name and this header's name are ours: the
// binary names neither (constructor 0x8031DD54).
// In progress: only the members read by reconstructed code are described.
#ifndef PRESENTATIONVIEW_H
#define PRESENTATIONVIEW_H

#include "eagl/viewport.h"
#include "common/animation/animclientregistry.h"
#include "common/render/viewport.h"

class cAnimClient;
class cCameraView;
class cPresentationCamera;
class cTPScene;
class cScriptPlayback;

// What the renderer asks of a layer.
class cPresentationViewBase {
public:
    virtual void SetScreenSpace(float nearPlane, float farPlane) = 0;
    virtual void BeginView() = 0;
    virtual void EndView() = 0;
};

class cPresentationView : public cPresentationViewBase {
public:
    // A view with a number other than kScreenView draws into one of the render manager's textures.
    // The game makes none.
    enum { kTextureView = 1, kScreenView = 3 };

    // viewport names the part of the screen the layer draws to. Without a scene the layer is flat,
    // as the menus are.
    cPresentationView(cTPScene* scene, const char* viewport, int kind, EAGL::ViewPort* viewPort);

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

    // Has flat pictures drawn with positions in pixels, between these two depths.
    virtual void SetScreenSpace(float nearPlane, float farPlane)
    {
        mViewPort->SetOrthographicScreenSpace(nearPlane, farPlane);
    }
    virtual void BeginView() { mViewPort->BeginView(); }
    virtual void EndView() { mViewPort->EndView(); }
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
    void SetViewport(unsigned int nameHash);
    // Stops moving from one viewport record to another.
    void EndViewportBlend();
    // Moves the layer's clock to the next frame, stopping at the last frame recorded when the
    // layer is a replay.
    void AdvanceTime();
    // Sets the colour the layer clears its part of the screen to.
    void SetBackgroundColour(unsigned int colour);
    // Clears the layer's part of the screen.
    void Clear();
    // Give the renderer's viewport the layer's lens and its place, before the layer is drawn. A
    // flat picture has no perspective.
    void SetUpPerspective();
    void SetUpOrthographic();
    void UseCamera();
    // Whether the camera that the layer is seen from shows the ballpark's fog.
    bool HasFog();
    // Where a point of the ballpark is on the layer, as a fraction of its width and height.
    COORD3 ProjectToScreen(const COORD3& point);
    void GetCameraPosition(COORD3* position);
    // How near and how far the layer shows things, in inches.
    float GetNearPlane();
    float GetFarPlane();
    // Adds an object to the ones that the layer draws while it draws only those.
    void AddClient(cAnimClient* client);

    // Switches the layer between the live game and a replay.
    void SetReplay(int replay)
    {
        if (mReplay != replay)
            MarkAnimModelsChanged();
        mReplay = replay;
    }

    // Places the layer's clock.
    void SetTime(float time) { mTime = time; }
    // Draws the layer with its middle at another place than its viewport's.
    void MoveTo(const COORD2& place)
    {
        mMovedPlace = place;
        mMoved = 1;
    }
    COORD2 GetMovedPlace() const { return mMovedPlace; }
    // Sets how far the clock moves each frame, in seconds.
    void SetRate(float rate) { mRate = rate; }

private:
    void SetUpViewPort();
    void UseViewport();
    void SetShape(float left, float top, float width, float height);
    // The part of the screen that the layer's viewport record gives it, in fractions of the screen.
    void GetViewportEdges(float* left, float* top, float* right, float* bottom);
    float UseLetterbox();
    void GetLetterbox(float* aspect, float* left, float* top, float* width, float* height);

public:
    int mVisible;                  // 0x04 whether the layer is drawn
    EAGL::ViewPort* mViewPort;     // 0x08 the renderer's viewport
    cCameraView* mCameraView;      // 0x0C where the layer is seen from
    cViewport* mViewport;          // 0x10 the record of the part of the screen the layer draws to
    char mPad14[4];                // 0x14 layout unknown
    float mUnk18;                  // 0x18 unknown use: the constructor sets it to 0
    cTPScene* mScene;              // 0x1C the scene the layer shows
    int mMoved;                    // 0x20 the place after this replaces the viewport's
    COORD2 mMovedPlace;            // 0x24
    cViewport* mNextViewport;      // 0x2C the record the layer is moving to
    float mViewportBlend;          // 0x30 how far it has moved, from 0 to 1
    int mClearFlags;               // 0x34 which buffers Clear clears
    int mIsPiP;                    // 0x38 the layer is a small picture over the main one
    cPresentationCamera* mCamera;  // 0x3C camera for this layer
    cScriptPlayback* mPlayback;    // 0x40 runs the camera and actor scripts of this layer
    int mReplay;                   // 0x44 the clock runs over recorded frames
    cPresentationView* mTimeSource; // 0x48 the layer whose clock this one follows
    float mTime;                   // 0x4C seconds
    float mRate;                   // 0x50 seconds the clock moves each frame
    int mKind;                     // 0x54 the constructor's third argument
    int mClientsOnly;              // 0x58 only the objects of the list below are drawn
    int mClientCount;              // 0x5C
    int mFixedClientCount;         // 0x60 how many of them are not players near the runner
    cAnimClient* mClients[20];     // 0x64
};

#endif
