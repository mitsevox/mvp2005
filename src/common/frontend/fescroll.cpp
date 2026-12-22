// fescroll.cpp: what both scroll bars share. See fescroll.h.
#include "common/frontend/fescroll.h"

cFEScroll::cFEScroll(const char* name, eFEElementType type, int depth, bool visible, bool enabled,
                     int x, int y, int width, int height, int count, bool flag8, bool flag9)
    : cFEElement(name, type, depth, visible, enabled, x, y, width, height, flag8, flag9, 0, 1.0f)
{
    mCount = count;
    mIndex = 0;
    mPreviousArrow = 0;
    mNextArrow = 0;
    mTrack = 0;
    mThumb = 0;
}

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

bool cFEScroll::OnPreviousReleased()
{
    if (!mEnabled)
        return false;
    mPreviousArrow->SetPressed(false);
    return true;
}

bool cFEScroll::OnNext()
{
    if (!mEnabled)
        return false;
    mNextArrow->SetPressed(true);
    if (++mIndex >= mCount)
        mIndex = mCount - 1;
    return true;
}

bool cFEScroll::OnNextReleased()
{
    if (!mEnabled)
        return false;
    mNextArrow->SetPressed(false);
    return true;
}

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

void cFEScroll::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
}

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

void cFEScroll::SetPreviousArrow(cFEElement* element)
{
    mPreviousArrow = element;
    mPreviousArrow->SetLayer(mLayer);
}

void cFEScroll::SetNextArrow(cFEElement* element)
{
    mNextArrow = element;
    mNextArrow->SetLayer(mLayer);
}

void cFEScroll::SetTrack(cFEElement* element)
{
    mTrack = element;
    mTrack->SetLayer(mLayer);
}

void cFEScroll::SetThumb(cFEElement* element)
{
    mThumb = element;
    mThumb->SetLayer(mLayer);
}

void cFEScroll::SetCount(int count)
{
    mCount = count;
    SetVisible(count > 1);
}
