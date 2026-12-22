#ifndef NATIVE_RENDER_API_H
#define NATIVE_RENDER_API_H

#include "realcore/realmath.h"
#include "unk/native_render_model.h"

namespace EAGL {
class TAR;
}

class cFloatColor;
class cPresentationView;
class cRenderClientPool;
class cStadiumComponentFlags;

extern "C" void SetRenderCollectionComponentFlag(cStadiumComponentFlags* destination, int slot,
                                                  int flag);

// In progress. This target owns the texture passed to the framebuffer copy helper.
class RenderTargetBuffers
{
public:
    ~RenderTargetBuffers();
    void CaptureFramebuffer();

private:
    char mPad00[0x10]; // The viewport, context, and two shape pointers precede the capture texture.
    EAGL::TAR* mpCaptureTexture;
    char mPad14[0x14]; // Remaining native target state initialized and released by the retained helpers.
};

// Holds the default view and the device's three framebuffer targets.
struct RenderDeviceTargets
{
    char mPad00[0x0C]; // The device, render context, and the unresolved word before the default view.
    cPresentationView* mpDefaultView;
    RenderTargetBuffers mTextureTargets[3];
};

class cDepthOfFieldParameters;

// The two depth of field settings the picture is between, and how far it is from one to the other.
struct cDepthOfFieldBlend
{
    void Clear();

    const cDepthOfFieldParameters* mFrom;
    const cDepthOfFieldParameters* mTo;
    float mBlend;
    int mUnkC;
    int mUnk10;
};

// The render manager's depth of field: the settings in use, and the shared render client the effect
// draws through. In progress.
struct cDepthOfField
{
    ~cDepthOfField();
    // Take the shared client, and let go of it.
    void Initialize();
    void Release();

    void SetFrom(const cDepthOfFieldParameters* parameters)
    {
        if (!parameters)
            mState.Clear();
        else
            mState.mFrom = parameters;
    }
    void SetTo(const cDepthOfFieldParameters* parameters) { mState.mTo = parameters; }
    void SetBlend(float blend) { mState.mBlend = blend; }

    cSharedRenderClient* mClient;
    cDepthOfFieldBlend mState;
};

// Turns the effect off.
inline void cDepthOfFieldBlend::Clear()
{
    mFrom = 0;
    mTo = 0;
    mBlend = 0.0f;
    mUnkC = 0;
    mUnk10 = 0;
}

// The part of the render manager that other libraries call. In progress: what the slots do is
// unknown.
class cRenderManagerBase
{
public:
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
};

// In progress. Stores render dimensions, target resources and aspect controls.
class cRenderManager : public cRenderManagerBase
{
public:
    cRenderManager();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual ~cRenderManager();

    // Deletes the one manager.
    static void Destroy();
    // Starts the graphics library and makes the views.
    void Init();
    // Each unpacks a loading picture and shows it until the next one.
    void ShowBootScreen();
    void ShowGameLoadingScreen();
    void ShowFrontendLoadingScreen();
    // Draws the loading bar this full, from 0 to 1, if this is the bar being used.
    void DrawLoadingProgress(int bar, float progress);
    // Places the loading bar on the screen, in fractions of its width and height.
    void SetLoadingBarArea(float left, float top, float width, float height);
    void Unk80316B88(int bar);
    void RestoreScreenClear();
    void Unk80313B44();
    void Unk80313BCC();
    void ReleaseTextureTarget();
    cPresentationView* GetDefaultView();
    float MeasureTextHeightFraction(const unsigned char* text) const;
    float MeasureTextWidthFraction(const unsigned char* text) const;
    // Draw on the screen, with positions as fractions of its width and height.
    void DrawLine(COORD2 from, COORD2 to, cFloatColor color);
    void DrawTriangle(COORD2 a, COORD2 b, COORD2 c, cFloatColor color);
    int GetWideAspectMode() const { return mWideAspectMode; }
    int GetWideAspectOverride() const { return mWideAspectOverride; }
    cDepthOfField& GetDepthOfField() { return mDepthOfField; }
    cRenderClientPool* GetClientPool() { return mClientPool; }

private:
    char mPad04[0x10]; // Unresolved state.
    int mRenderWidth;
    int mRenderHeight;
    char mPad1C[0x18]; // Unmodeled state before the device targets.

public:
    int mUnk34; // 0x34 cleared when a game is loaded

private:
    RenderDeviceTargets* mpTargets;
    cRenderClientPool* mClientPool; // 0x3C

public:
    cDepthOfField mDepthOfField; // 0x40

private:
    char mPad58[0x184]; // Unmodeled state between the depth of field and the loading bar.

public:
    int mLoadingBar; // 0x1DC the loading bar that progress is drawn for, 0 when nothing loads

private:
    float mLoadingBarLeft;   // 0x1E0
    float mLoadingBarTop;
    float mLoadingBarWidth;
    float mLoadingBarHeight;
    char mPad1F0[0x14]; // Unmodeled state before the aspect controls.
    int mWideAspectMode;
    int mWideAspectOverride;
};

extern cRenderManager* lbl_8061FEDC;

#endif
