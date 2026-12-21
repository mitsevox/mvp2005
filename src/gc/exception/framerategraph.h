// framerategraph.h: a debug graph of the last six frame rates. Names are ours (evidence.tsv).
#ifndef FRAMERATEGRAPH_H
#define FRAMERATEGRAPH_H

#include "realcore/realmath.h"

// Draws recent frame rates as a line graph against the 60 frames a second the game aims for.
class cFrameRateGraph {
public:
    cFrameRateGraph();
    static cFrameRateGraph* Get();
    void Draw();

private:
    void DrawFrame();
    void DrawBars();

    char mPad00[0x18];   // 0x00 unknown: not read by matched code
    float mWidth;        // 0x18
    float mHeight;       // 0x1C
    float mUnitHeight;   // 0x20 height of one frame a second
    float mBarWidth;     // 0x24 distance between two rates
    float mLastBar;      // 0x28 where the last line ended; the next graph starts there
    float mPeak;         // 0x2C the highest any rate has reached
    int mFullScale;      // 0x30 frame rate at the top of the graph
    float mLeft;         // 0x34
    float mTop;          // 0x38
    COORD2 mTopLeft;     // 0x3C
    COORD2 mTopRight;    // 0x44
    COORD2 mBottomLeft;  // 0x4C
    COORD2 mBottomRight; // 0x54
    COORD2 mTargetLeft;  // 0x5C the ends of the 60 frames a second line
    COORD2 mTargetRight; // 0x64
};

#endif
