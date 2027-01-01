// fegraph.h: the graphs that the owner's screens draw from the pictures of a layout.
#ifndef FEGRAPH_H
#define FEGRAPH_H

#include "common/frontend/feelement.h"

class cFloatColor;

struct cGraphPoint {
    float mX;
    float mY;
};

// The points of one of the things that a graph compares.
struct cGraphSeries {
    enum { MAX_POINTS = 100 };

    cGraphSeries() { Clear(); }

    void Clear()
    {
        mCount = 0;
        for (int i = 0; i < MAX_POINTS; i++) {
            mPoints[i].mX = 0.0f;
            mPoints[i].mY = 0.0f;
        }
    }

    cGraphPoint mPoints[MAX_POINTS];
    int mCount;
};

// A rectangle of values: the range the axes show, or the area of the screen the graph fills.
struct cGraphArea {
    cGraphArea() { Clear(); }

    void Clear()
    {
        mLeft = 0.0f;
        mBottom = 0.0f;
        mRight = 0.0f;
        mTop = 0.0f;
    }

    float mLeft;
    float mBottom;
    float mRight;
    float mTop;
};

// A graph of up to four series of points. What it is drawn with is up to the class below.
class cFEGraph {
public:
    enum {
        MAX_SERIES = 4,

        SHOW_AXES = 0x01,    // the names of the axes
        SHOW_LEGEND = 0x02,  // the names of the series
        SHOW_X_RANGE = 0x04, // the first and the last value of the axis
        SHOW_Y_RANGE = 0x08,
        SHOW_MONEY = 0x20, // the values are amounts of money
        SHOW_BAR_LABELS = 0x40
    };

    cFEGraph();
    virtual ~cFEGraph() {}

    virtual void Init(cFEGroup* group, int flags);
    virtual void Reset();
    virtual void SetFlags(int flags) { mFlags = flags; }
    virtual int GetFlags() { return mFlags; }
    virtual void SetRange(float minX, float minY, float maxX, float maxY);
    virtual void SetAxisNames(int xTextId, int yTextId);
    virtual void SetAxisNames(const char* x, const char* y);
    virtual void SetAxisNames(const unsigned short* x, const unsigned short* y);
    virtual void SetSeriesName(int textId, int series);
    virtual void SetSeriesName(const char* name, int series);
    virtual int AddSeries(int pointCount);
    virtual void SetPoint(int series, int point, float x, float y);
    virtual int AddPoint(int series, float x, float y);
    virtual int GetSeriesCount() { return mSeriesCount; }
    virtual int GetMaxPointCount();
    virtual int GetPointCount(int series) { return mSeries[series].mCount; }
    virtual void SetHasData(int hasData) { mHasData = hasData; }
    virtual int HasData() { return mHasData; }
    virtual void SetVisible(bool visible) { mGroup->SetVisible(visible); }
    virtual bool IsVisible() { return mGroup->IsVisible(); }
    virtual void Draw() = 0;
    virtual void DrawAxes();
    virtual void DrawLegend();
    virtual void UnusedGraphHook() {}
    virtual int GetZeroHeight();

protected:
    cGraphArea mRange;
    cGraphArea mArea;
    int mHasData;
    cGraphSeries mSeries[MAX_SERIES];
    int mSeriesCount;
    int mFlags;
    cFEGroup* mGroup;
};

// A graph with a bar for every point.
class cFEBarGraph : public cFEGraph {
public:
    cFEBarGraph() {}
    virtual ~cFEBarGraph() {}

    virtual void Init(cFEGroup* group, int flags) { cFEGraph::Init(group, flags); }
    virtual void Reset();
    virtual void SetRange(float minX, float minY, float maxX, float maxY) {
        SetBarRange(minY, maxY);
    }
    virtual void SetPoint(int series, int point, float x, float y) {
        cFEGraph::SetPoint(series, point, 0.0f, y);
    }
    virtual void Draw();

    virtual void SetBarRange(float min, float max);
    virtual void SetBar(int series, int bar, float value) {
        cFEGraph::SetPoint(series, bar, 0.0f, value);
    }
    virtual void SetBarColor(cFloatColor color, int series, int bar);
    virtual void SetFilled(float filled);
    virtual void SetBarName(int textId, int bar);
    virtual void SetBarName(const char* name, int bar);
    virtual void SetBarName(const unsigned short* name, int bar);
    virtual void DrawBarNames();

private:
    float mFilled; // the part of its place that a bar fills
};

#endif
