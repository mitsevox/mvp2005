// fehscroll.cpp: the scroll bar that lies on its side. See fescroll.h.
#include "common/frontend/fescroll.h"

// A scroll bar whose first place is at the left.
cFEHScroll::cFEHScroll(const char* name, int depth, bool visible, bool enabled, int x, int y,
                       int width, int height, int count, bool absolute, bool keepsX)
    : cFEScroll(name, FEELEMENT_HSCROLL, depth, visible, enabled, x, y, width, height, count,
                absolute, keepsX)
{
}

// The thumb has as many steps from one end of the track to the other as there are places.
void cFEHScroll::PlaceThumb()
{
    cFEElement* thumb = GetThumb();
    cFEElement* track = GetTrack();
    if (track && thumb) {
        int trackX = track->mX;
        int trackWidth = track->mWidth;
        int thumbWidth = thumb->mWidth;
        float step;
        if (GetCount() == 1)
            step = 0.0f;
        else
            step = (float)(trackWidth - thumbWidth) / (float)(GetCount() - 1);
        int x = trackX + GetIndex() * step;
        thumb->SetX(x);
    }
}

// The thumb follows the next time the bar runs.
void cFEHScroll::SetCount(int count)
{
    cFEScroll::SetCount(count);
}
