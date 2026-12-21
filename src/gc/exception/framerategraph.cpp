// framerategraph.cpp: the frame rate graph (framerategraph.h). Built inside exception_all.cpp; the
// file name is ours.
#include "gamelib/gamelib.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/framerategraph.h"
#include "unk/native_render_api.h"

extern int gReplayActive;
// The last six frame rates, newest first.
extern float gFrameRates[6];
extern cFrameRateGraph* gFrameRateGraph;

// Lays the graph out on the screen, in fractions of its width and height.
cFrameRateGraph::cFrameRateGraph()
{
    mHeight = 0.2f;
    mWidth = 0.4f;
    mFullScale = 100;
    mUnitHeight = mHeight / mFullScale;
    mBarWidth = mWidth * (1.0f / 6.0f);
    mLastBar = 0.0f;
    mTop = 0.3f;
    mLeft = 0.1f;
    mTopLeft.x = mLeft;
    mTopLeft.y = mTop;
    mTopRight.x = mLeft + mWidth;
    mTopRight.y = mTop;
    mBottomLeft.x = mLeft;
    mBottomLeft.y = mTop + mHeight;
    mPeak = mBottomLeft.y;
    mBottomRight.x = mLeft + mWidth;
    mBottomRight.y = mTop + mHeight;
    mTargetLeft.x = mLeft;
    mTargetLeft.y = mBottomLeft.y - (mHeight / mFullScale) * 60.0f;
    mTargetRight.x = mLeft + mWidth;
    mTargetRight.y = mBottomLeft.y - (mHeight / mFullScale) * 60.0f;
}

// Creates the graph the first time it is needed.
cFrameRateGraph* cFrameRateGraph::Get()
{
    if (!gFrameRateGraph)
        gFrameRateGraph = new ((cMemHeap*)0) cFrameRateGraph;
    return gFrameRateGraph;
}

// Draws the graph. The bars are left out while a replay is showing.
void cFrameRateGraph::Draw()
{
    DrawFrame();
    if (!gReplayActive)
        DrawBars();
}

// Draws the dark panel, its two red axes, the green line at 60 frames a second and a short purple
// mark at the highest rate so far.
void cFrameRateGraph::DrawFrame()
{
    lbl_8061FEDC->DrawTriangle(mTopLeft, mBottomRight, mBottomLeft, cFloatColor(0, 0, 0, 100));
    lbl_8061FEDC->DrawTriangle(mTopLeft, mBottomRight, mTopRight, cFloatColor(0, 0, 0, 100));
    lbl_8061FEDC->DrawLine(mBottomLeft, mTopLeft, cFloatColor(255, 0, 0, 255));
    lbl_8061FEDC->DrawLine(mBottomLeft, mBottomRight, cFloatColor(255, 0, 0, 255));
    lbl_8061FEDC->DrawLine(mTargetLeft, mTargetRight, cFloatColor(0, 255, 0, 255));
    float middle = mLeft + mWidth * 0.5f;
    COORD2 from = {middle - 0.01f, mPeak};
    COORD2 to = {middle + 0.01f, mPeak};
    lbl_8061FEDC->DrawLine(from, to, cFloatColor(255, 0, 255, 255));
}

// Joins the last six rates with lines, oldest first: red below 60 frames a second, blue otherwise.
void cFrameRateGraph::DrawBars()
{
    float x = mLeft;
    float y = mLastBar;
    float nextX = mLeft + mBarWidth;
    float nextY = 0.0f;
    for (int i = 5; i >= 0; --i) {
        float value = gFrameRates[i];
        nextY = mBottomLeft.y - value * (mHeight / mFullScale);
        if (nextY < mPeak)
            mPeak = nextY;
        COORD2 from = {x, y};
        COORD2 to = {nextX, nextY};
        if (value < 60.0f)
            lbl_8061FEDC->DrawLine(from, to, cFloatColor(255, 0, 0, 255));
        else
            lbl_8061FEDC->DrawLine(from, to, cFloatColor(0, 0, 255, 255));
        x = nextX;
        nextX += mBarWidth;
        y = nextY;
    }
    mLastBar = nextY;
}
