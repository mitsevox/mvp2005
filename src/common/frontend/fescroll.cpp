// fescroll.cpp: what both scroll bars share. See fescroll.h.
#include "common/frontend/fescroll.h"

// The parts are given to the bar once they are made.
cFEScroll::cFEScroll(const char* name, eFEElementType type, int depth, bool visible, bool enabled,
                     int x, int y, int width, int height, int count, bool absolute, bool keepsX)
    : cFEElement(name, type, depth, visible, enabled, x, y, width, height, absolute, keepsX,
                 0, 1.0f)
{
    mCount = count;
    mIndex = 0;
    mPreviousArrow = 0;
    mNextArrow = 0;
    mTrack = 0;
    mThumb = 0;
}

// The arrows, the track and the thumb belong to the bar.
cFEScroll::~cFEScroll()
{
    if (mPreviousArrow)
        delete mPreviousArrow;
    if (mNextArrow)
        delete mNextArrow;
    if (mTrack)
        delete mTrack;
    if (mThumb)
        delete mThumb;
}

// The arrows look pressed as long as their button is held.
bool cFEScroll::OnPrevious()
{
    if (!mEnabled)
        return false;
    mPreviousArrow->SetPressed(true);
    if (--mIndex < 0)
        mIndex = 0;
    return true;
}

// The arrow stops looking pressed.
bool cFEScroll::OnPreviousReleased()
{
    if (!mEnabled)
        return false;
    mPreviousArrow->SetPressed(false);
    return true;
}

// At the last place the bar stays there.
bool cFEScroll::OnNext()
{
    if (!mEnabled)
        return false;
    mNextArrow->SetPressed(true);
    if (++mIndex >= mCount)
        mIndex = mCount - 1;
    return true;
}

// The arrow stops looking pressed.
bool cFEScroll::OnNextReleased()
{
    if (!mEnabled)
        return false;
    mNextArrow->SetPressed(false);
    return true;
}

// The thumb lies on the track, and the arrows on both.
void cFEScroll::Draw()
{
    if (mVisible) {
        if (mTrack)
            mTrack->Draw();
        if (mThumb)
            mThumb->Draw();
        if (mPreviousArrow)
            mPreviousArrow->Draw();
        if (mNextArrow)
            mNextArrow->Draw();
    }
}

// The thumb goes to the place that the bar shows.
void cFEScroll::Update()
{
    cFEElement::Update();
    PlaceThumb();
    if (mPreviousArrow)
        mPreviousArrow->Update();
    if (mNextArrow)
        mNextArrow->Update();
    if (mTrack)
        mTrack->Update();
    if (mThumb)
        mThumb->Update();
}

// The parts of the bar do not light up with it.
void cFEScroll::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
}

// The parts are all sent to the same place as the bar.
void cFEScroll::MoveTo(int x, int y, int startFrame, int endFrame)
{
    cFEElement::MoveTo(x, y, startFrame, endFrame);
    if (mPreviousArrow)
        mPreviousArrow->MoveTo(x, y, startFrame, endFrame);
    if (mNextArrow)
        mNextArrow->MoveTo(x, y, startFrame, endFrame);
    if (mTrack)
        mTrack->MoveTo(x, y, startFrame, endFrame);
    if (mThumb)
        mThumb->MoveTo(x, y, startFrame, endFrame);
}

// The parts keep their places on the bar.
void cFEScroll::SetX(int x)
{
    int distance = x - mX;
    mX = x;
    if (mPreviousArrow)
        mPreviousArrow->SetX(mPreviousArrow->mX + distance);
    if (mNextArrow)
        mNextArrow->SetX(mNextArrow->mX + distance);
    if (mTrack)
        mTrack->SetX(mTrack->mX + distance);
    if (mThumb)
        mThumb->SetX(mThumb->mX + distance);
}

// The parts keep their places on the bar.
void cFEScroll::SetY(int y)
{
    int distance = y - mY;
    mY = y;
    if (mPreviousArrow)
        mPreviousArrow->SetY(mPreviousArrow->mY + distance);
    if (mNextArrow)
        mNextArrow->SetY(mNextArrow->mY + distance);
    if (mTrack)
        mTrack->SetY(mTrack->mY + distance);
    if (mThumb)
        mThumb->SetY(mThumb->mY + distance);
}

// The whole bar is on one layer.
void cFEScroll::SetLayer(int layer)
{
    mLayer = layer;
    if (mPreviousArrow)
        mPreviousArrow->SetLayer(layer);
    if (mNextArrow)
        mNextArrow->SetLayer(layer);
    if (mTrack)
        mTrack->SetLayer(layer);
    if (mThumb)
        mThumb->SetLayer(layer);
}

// The arrow joins the layer of the bar.
void cFEScroll::SetPreviousArrow(cFEElement* element)
{
    mPreviousArrow = element;
    mPreviousArrow->SetLayer(mLayer);
}

// The arrow joins the layer of the bar.
void cFEScroll::SetNextArrow(cFEElement* element)
{
    mNextArrow = element;
    mNextArrow->SetLayer(mLayer);
}

// The track joins the layer of the bar.
void cFEScroll::SetTrack(cFEElement* element)
{
    mTrack = element;
    mTrack->SetLayer(mLayer);
}

// The thumb joins the layer of the bar.
void cFEScroll::SetThumb(cFEElement* element)
{
    mThumb = element;
    mThumb->SetLayer(mLayer);
}

// With a single place there is nothing to scroll, so the bar hides.
void cFEScroll::SetCount(int count)
{
    mCount = count;
    SetVisible(count > 1);
}
