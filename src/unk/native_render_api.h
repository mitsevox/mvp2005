#ifndef NATIVE_RENDER_API_H
#define NATIVE_RENDER_API_H

#include "realcore/realmath.h"

namespace EAGL {
class TAR;
}

class cFloatColor;
class cRenderView;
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
    cRenderView* mpDefaultView;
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

// The render manager's depth of field state. In progress.
struct cDepthOfField
{
    void SetFrom(const cDepthOfFieldParameters* parameters)
    {
        if (parameters)
            mState.mFrom = parameters;
        else
            mState.Clear();
    }
    void SetTo(const cDepthOfFieldParameters* parameters) { mState.mTo = parameters; }

    int mUnk0;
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

class cRenderClientPool;

// In progress. Stores render dimensions, target resources and aspect controls.
class cRenderManager
{
public:
    void ReleaseTextureTarget();
    // Draws the loading bar, filled up to the given part.
    void DrawLoadingProgress(float progress, int step);
    cRenderView* GetDefaultView();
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
    char mPad00[0x14]; // Virtual dispatch prefix and unresolved state.
    int mRenderWidth;
    int mRenderHeight;
    char mPad1C[0x1C]; // Unmodeled state before the device targets.
    RenderDeviceTargets* mpTargets;
    cRenderClientPool* mClientPool; // 0x3C
    cDepthOfField mDepthOfField;
    char mPad58[0x1AC]; // Unmodeled state between the depth of field and the aspect controls.
    int mWideAspectMode;
    int mWideAspectOverride;
};

extern cRenderManager* lbl_8061FEDC;

#endif
