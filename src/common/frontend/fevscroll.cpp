// fevscroll.cpp: the scroll bar that stands upright. See fescroll.h.
#include "common/frontend/fescroll.h"

// A scroll bar whose first place is at the top.
cFEVScroll::cFEVScroll(const char* name, int depth, bool visible, bool enabled, int x, int y,
                       int width, int height, int count, bool absolute, bool keepsX)
    : cFEScroll(name, FEELEMENT_VSCROLL, depth, visible, enabled, x, y, width, height, count,
                absolute, keepsX)
{
}

// The thumb has as many steps from one end of the track to the other as there are places.
void cFEVScroll::PlaceThumb()
{
    cFEElement* thumb = GetThumb();
    cFEElement* track = GetTrack();
    if (track && thumb) {
        int trackY = track->mY;
        int trackHeight = track->mHeight;
        int thumbHeight = thumb->mHeight;
        float step;
        if (GetCount() == 1)
            step = 0.0f;
        else
            step = (float)(trackHeight - thumbHeight) / (float)(GetCount() - 1);
        int y = trackY + GetIndex() * step;
        thumb->SetY(y);
    }
}

// The thumb follows the next time the bar runs.
void cFEVScroll::SetCount(int count)
{
    cFEScroll::SetCount(count);
}

// The track is fitted once both arrows and the track are there.
void cFEVScroll::SetPreviousArrow(cFEElement* element)
{
    cFEScroll::SetPreviousArrow(element);
    if (GetPreviousArrow() && GetNextArrow() && GetTrack())
        FitTrack();
}

// The track is fitted once both arrows and the track are there.
void cFEVScroll::SetNextArrow(cFEElement* element)
{
    cFEScroll::SetNextArrow(element);
    if (GetPreviousArrow() && GetNextArrow() && GetTrack())
        FitTrack();
}

// The track is fitted once both arrows and the track are there.
void cFEVScroll::SetTrack(cFEElement* element)
{
    cFEScroll::SetTrack(element);
    if (GetPreviousArrow() && GetNextArrow() && GetTrack())
        FitTrack();
}

// The track fills the space between the two arrows.
void cFEVScroll::FitTrack()
{
    cFEElement* previous = GetPreviousArrow();
    cFEElement* next = GetNextArrow();
    cFEElement* track = GetTrack();
    if (previous && next && track) {
        int top = previous->mY + previous->mHeight;
        track->SetY(top);
        track->SetHeight(next->mY - top - 1);
    }
}
