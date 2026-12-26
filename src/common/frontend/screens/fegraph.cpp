#include "common/frontend/screens/fegraph.h"

#include "common/clamp.h"
#include "common/frontend/ferect.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"

#include <stdio.h>

// Starts without series.
cFEGraph::cFEGraph()
{
    Reset();
}

// Takes the group of the layout to draw with. Its "AREABG" is the area for the points.
void cFEGraph::Init(cFEGroup* group, int flags)
{
    Reset();
    mGroup = group;
    SetFlags(flags);
    mArea.mLeft = mGroup->Get("AREABG", true)->mX;
    mArea.mBottom = mGroup->Get("AREABG", true)->mY;
    mArea.mRight = mArea.mLeft + mGroup->Get("AREABG", true)->mWidth;
    mArea.mTop = mArea.mBottom + mGroup->Get("AREABG", true)->mHeight;
    Draw();
}

// Takes all series out and forgets the group.
void cFEGraph::Reset()
{
    mSeriesCount = 0;
    mFlags = SHOW_AXES | SHOW_LEGEND | SHOW_X_RANGE | SHOW_Y_RANGE;
    mGroup = 0;
    mHasData = 1;
    mRange.Clear();
    mArea.Clear();
    for (int i = 0; i < MAX_SERIES; i++)
        mSeries[i].Clear();
}

// The values at the ends of the two axes.
void cFEGraph::SetRange(float minX, float minY, float maxX, float maxY)
{
    mRange.mLeft = minX;
    mRange.mBottom = minY;
    mRange.mRight = maxX;
    mRange.mTop = maxY;
}

// The names of the axes, as text ids or as texts.
void cFEGraph::SetAxisNames(int xTextId, int yTextId)
{
    mGroup->Get("XAXIS", true)->AsText()->SetTextId(xTextId);
    mGroup->Get("YAXIS", true)->AsText()->SetTextId(yTextId);
}

// The same with texts of plain characters.
void cFEGraph::SetAxisNames(const char* x, const char* y)
{
    mGroup->Get("XAXIS", true)->AsText()->SetText(x);
    mGroup->Get("YAXIS", true)->AsText()->SetText(y);
}

// The same with wide characters.
void cFEGraph::SetAxisNames(const unsigned short* x, const unsigned short* y)
{
    mGroup->Get("XAXIS", true)->AsText()->SetText(x);
    mGroup->Get("YAXIS", true)->AsText()->SetText(y);
}

// Names a series in the legend, when the layout has one.
void cFEGraph::SetSeriesName(int textId, int series)
{
    if (mGroup->Find("LEGEND", true)) {
        cFEGroup* legend = mGroup->Get("LEGEND", true)->AsGroup();
        char name[6];
        sprintf(name, "S%d", series);
        if (legend->Find(name, true))
            legend->Get(name, true)->AsGroup()->Get("LABEL", true)->AsText()->SetTextId(textId);
    }
}

// The same with a text of plain characters.
void cFEGraph::SetSeriesName(const char* name, int series)
{
    if (mGroup->Find("LEGEND", true)) {
        cFEGroup* legend = mGroup->Get("LEGEND", true)->AsGroup();
        char groupName[6];
        sprintf(groupName, "S%d", series);
        if (legend->Find(groupName, true))
            legend->Get(groupName, true)->AsGroup()->Get("LABEL", true)->AsText()->SetText(name);
    }
}

// Adds a series with all its points at zero and returns its number.
int cFEGraph::AddSeries(int pointCount)
{
    for (int i = 0; i < pointCount; i++)
        mSeries[mSeriesCount].Clear();
    mSeries[mSeriesCount].mCount = pointCount;
    return mSeriesCount++;
}

// Adds a point at the end of a series and returns its number.
int cFEGraph::AddPoint(int series, float x, float y)
{
    mSeries[series].mPoints[mSeries[series].mCount].mX = x;
    mSeries[series].mPoints[mSeries[series].mCount].mY = y;
    return mSeries[series].mCount++;
}

// Moves a point of a series.
void cFEGraph::SetPoint(int series, int point, float x, float y)
{
    mSeries[series].mPoints[point].mX = x;
    mSeries[series].mPoints[point].mY = y;
}

// The number of points of the longest series.
int cFEGraph::GetMaxPointCount()
{
    int max = 0;
    for (int i = 0; i < mSeriesCount; i++) {
        if (mSeries[i].mCount > max)
            max = mSeries[i].mCount;
    }
    return max;
}

// Writes the ends of the axes, as numbers or as money, and shows the names of the axes. With money
// the end of the x axis is written over its start.
void cFEGraph::DrawAxes()
{
    char number[50];
    unsigned short money[128];
    if (mFlags & SHOW_X_RANGE) {
        mGroup->Get("XMIN", true)->SetVisible(true);
        mGroup->Get("XMAX", true)->SetVisible(true);
        if (mFlags & SHOW_MONEY) {
            FormatMoney(money, mRange.mLeft, 0, 3);
            mGroup->Get("XMIN", true)->AsText()->SetText(money);
            FormatMoney(money, mRange.mRight, 0, 3);
            mGroup->Get("XMIN", true)->AsText()->SetText(money);
        } else {
            sprintf(number, "%.0f", mRange.mLeft);
            mGroup->Get("XMIN", true)->AsText()->SetText(number);
            sprintf(number, "%.0f", mRange.mRight);
            mGroup->Get("XMAX", true)->AsText()->SetText(number);
        }
    } else {
        if (mGroup->Find("XMIN", true))
            mGroup->Get("XMIN", true)->SetVisible(false);
        if (mGroup->Find("XMAX", true))
            mGroup->Get("XMAX", true)->SetVisible(false);
    }
    if (mFlags & SHOW_Y_RANGE) {
        mGroup->Get("YMIN", true)->SetVisible(true);
        mGroup->Get("YMAX", true)->SetVisible(true);
        if (mFlags & SHOW_MONEY) {
            FormatMoney(money, mRange.mBottom, 0, 3);
            mGroup->Get("YMIN", true)->AsText()->SetText(money);
            FormatMoney(money, mRange.mTop, 0, 3);
            mGroup->Get("YMAX", true)->AsText()->SetText(money);
        } else {
            sprintf(number, "%.0f", mRange.mBottom);
            mGroup->Get("YMIN", true)->AsText()->SetText(number);
            sprintf(number, "%.0f", mRange.mTop);
            mGroup->Get("YMAX", true)->AsText()->SetText(number);
        }
    } else {
        if (mGroup->Find("YMIN", true))
            mGroup->Get("YMIN", true)->SetVisible(false);
        if (mGroup->Find("YMAX", true))
            mGroup->Get("YMAX", true)->SetVisible(false);
    }
    if (mFlags & SHOW_AXES) {
        mGroup->Get("XAXIS", true)->AsText()->SetVisible(true);
        mGroup->Get("YAXIS", true)->AsText()->SetVisible(true);
    } else {
        mGroup->Get("XAXIS", true)->AsText()->SetVisible(false);
        mGroup->Get("YAXIS", true)->AsText()->SetVisible(false);
    }
}

// Shows the names of the series, or hides them.
void cFEGraph::DrawLegend()
{
    if (mFlags & SHOW_LEGEND)
        mGroup->Get("LEGEND", true)->AsGroup()->SetVisible(true);
    else if (mGroup->Find("LEGEND", true))
        mGroup->Get("LEGEND", true)->AsGroup()->SetVisible(false);
}

// How far above the lower edge of the area the value 0 is.
int cFEGraph::GetZeroHeight()
{
    if (mRange.mBottom >= 0.0f)
        return 0;
    return (int)(-mRange.mBottom / (mRange.mTop - mRange.mBottom) * (mArea.mTop - mArea.mBottom));
}

// Has the bars fill three quarters of their places, with a name below each.
void cFEBarGraph::Reset()
{
    cFEGraph::Reset();
    mFilled = 0.75f;
    mFlags = SHOW_AXES | SHOW_LEGEND | SHOW_Y_RANGE | SHOW_BAR_LABELS;
}

// The values at the lower and the upper edge. The bars stand side by side, so x needs no range.
void cFEBarGraph::SetBarRange(float min, float max)
{
    cFEGraph::SetRange(0.0f, min, 1.0f, max);
}

// Colors a bar, when the layout has one for it.
void cFEBarGraph::SetBarColor(cFloatColor color, int series, int bar)
{
    char name[6];
    sprintf(name, "S%dB%d", series, bar);
    if (mGroup->Find(name, true)) {
        cFEGroup* group = mGroup->Get(name, true)->AsGroup();
        if (group->FindType(FEELEMENT_RECT, true))
            group->GetType(FEELEMENT_RECT, true)->AsRect()->SetFillColor(color);
    }
}

// How much of its place a bar fills, from 0 to 1.
void cFEBarGraph::SetFilled(float filled)
{
    mFilled = filled;
}

// Names a bar, when the layout has a place for it.
void cFEBarGraph::SetBarName(int textId, int bar)
{
    if (mGroup->Find("BARLABELS", true)) {
        cFEGroup* labels = mGroup->Get("BARLABELS", true)->AsGroup();
        char name[6];
        sprintf(name, "B%d", bar);
        if (labels->Find(name, true))
            labels->Get(name, true)->AsText()->SetTextId(textId);
    }
}

// The same with a text of plain characters.
void cFEBarGraph::SetBarName(const char* text, int bar)
{
    if (mGroup->Find("BARLABELS", true)) {
        cFEGroup* labels = mGroup->Get("BARLABELS", true)->AsGroup();
        char name[6];
        sprintf(name, "B%d", bar);
        if (labels->Find(name, true))
            labels->Get(name, true)->AsText()->SetText(text);
    }
}

// The same with wide characters.
void cFEBarGraph::SetBarName(const unsigned short* text, int bar)
{
    if (mGroup->Find("BARLABELS", true)) {
        cFEGroup* labels = mGroup->Get("BARLABELS", true)->AsGroup();
        char name[6];
        sprintf(name, "B%d", bar);
        if (labels->Find(name, true))
            labels->Get(name, true)->AsText()->SetText(text);
    }
}

// Hides the names of the bars when the graph goes without them.
void cFEBarGraph::DrawBarNames()
{
    bool visible = (mFlags & SHOW_BAR_LABELS) != 0;
    for (int i = 0; i < cGraphSeries::MAX_POINTS; i++) {
        cFEGroup* labels = mGroup->Get("BARLABELS", true)->AsGroup();
        char name[6];
        sprintf(name, "B%d", i);
        if (labels->Find(name, true) && !visible)
            labels->Get(name, true)->AsText()->SetVisible(false);
    }
}

// Shows a bar for each number, "S0B0" for the first of the first series, and hides the other bars
// of the layout. The bars of one number in every series stand side by side in the middle of the
// place they share, with their label. A number outside the range gets a bar of its edge. Without
// anything to show, the "NODATA" part of the layout takes the graph's place.
void cFEBarGraph::Draw() {
    float placeWidth = 0.0f;
    float margin = 0.0f;
    int barCount = GetMaxPointCount();
    if (barCount && mSeriesCount && mHasData) {
        char name[6];
        cFEGroup* group;
        cFEElement* element;
        mGroup->Get("DATA", true)->AsGroup()->SetVisible(true);
        mGroup->Get("NODATA", true)->AsGroup()->SetVisible(false);
        int barWidth = (int)((mArea.mRight - mArea.mLeft) * mFilled / (barCount * mSeriesCount));
        placeWidth = (mArea.mRight - mArea.mLeft) / barCount;
        margin = (placeWidth - barWidth * mSeriesCount) * 0.5f;
        for (int series = 0; series < mSeriesCount; series++) {
            for (int bar = 0; bar < mSeries[series].mCount; bar++) {
                float value = CLAMP(mSeries[series].mPoints[bar].mY, mRange.mBottom, mRange.mTop);
                int height =
                    (int)(value / (mRange.mTop - mRange.mBottom) * (mArea.mTop - mArea.mBottom));
                sprintf(name, "S%dB%d", series, bar);
                group = mGroup->Get(name, true)->AsGroup();
                group->SetX((int)(margin + mArea.mLeft + series * barWidth + bar * placeWidth));
                group->SetY((int)(mArea.mTop - height - GetZeroHeight()));
                group->SetWidth(barWidth);
                group->SetHeight(height);
                for (element = group->mFirstChild; element; element = element->mNextSibling) {
                    element->SetX(
                        (int)(margin + mArea.mLeft + series * barWidth + bar * placeWidth));
                    element->SetY((int)(mArea.mTop - height - GetZeroHeight()));
                    element->SetWidth(barWidth);
                    element->SetHeight(height);
                    element->SetVisible(true);
                }
                group->SetVisible(true);
            }
            for (int bar = mSeries[series].mCount; bar < cGraphSeries::MAX_POINTS; bar++) {
                sprintf(name, "S%dB%d", series, bar);
                if (mGroup->Find(name, true)) {
                    group = mGroup->Get(name, true)->AsGroup();
                    group->SetVisible(false);
                } else {
                    break;
                }
            }
        }
        for (int series = mSeriesCount; series < MAX_SERIES; series++) {
            for (int bar = 0; bar < cGraphSeries::MAX_POINTS; bar++) {
                sprintf(name, "S%dB%d", series, bar);
                if (mGroup->Find(name, true)) {
                    group = mGroup->Get(name, true)->AsGroup();
                    group->SetVisible(false);
                } else {
                    break;
                }
            }
            if (mGroup->Find("LEGEND", true)) {
                sprintf(name, "S%d", series);
                if (!mGroup->Get("LEGEND", true)->AsGroup()->Find(name, true))
                    break;
                mGroup->Get("LEGEND", true)
                    ->AsGroup()
                    ->Get(name, true)
                    ->AsGroup()
                    ->SetVisible(false);
            }
        }
        for (int bar = 0; bar < barCount; bar++) {
            sprintf(name, "B%d", bar);
            if (!mGroup->Get("BARLABELS", true)->AsGroup()->Find(name, true))
                break;
            element = mGroup->Get("BARLABELS", true)->AsGroup()->Get(name, true);
            element->SetX((int)(margin + mArea.mLeft + bar * placeWidth));
            element->SetWidth(barWidth * mSeriesCount);
            element->SetVisible(true);
        }
        for (int bar = barCount; bar < cGraphSeries::MAX_POINTS; bar++) {
            sprintf(name, "B%d", bar);
            if (mGroup->Get("BARLABELS", true)->AsGroup()->Find(name, true))
                mGroup->Get("BARLABELS", true)->AsGroup()->Get(name, true)->SetVisible(false);
        }
        DrawAxes();
        DrawLegend();
        DrawBarNames();
    } else {
        mGroup->Get("DATA", true)->AsGroup()->SetVisible(false);
        mGroup->Get("NODATA", true)->AsGroup()->SetVisible(true);
    }
}
