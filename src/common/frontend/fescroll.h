// fescroll.h: the scroll bars ("HScroll" and "VScroll" in the element type table). The class names
// are EA's type names with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FESCROLL_H
#define FESCROLL_H

#include "common/frontend/feelement.h"

// What both scroll bars share: an arrow at each end, a track, and a thumb on it that shows where in
// a list of so many places the bar is.
class cFEScroll : public cFEElement {
public:
    cFEScroll(const char* name, eFEElementType type, int depth, bool visible, bool enabled, int x,
              int y, int width, int height, int count, bool absolute, bool keepsX);
    virtual ~cFEScroll();

    virtual void Draw();
    virtual void Update();
    virtual void MoveTo(int x, int y, int startFrame, int endFrame);
    virtual void SetX(int x);
    virtual void SetY(int y);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetLayer(int layer);

    virtual void SetTrack(cFEElement* element);
    virtual cFEElement* GetTrack() { return mTrack; }
    virtual void SetThumb(cFEElement* element);
    virtual cFEElement* GetThumb() { return mThumb; }
    virtual int GetCount() { return mCount; }
    // A bar with one place has nothing to show and hides.
    virtual void SetCount(int count);
    virtual int GetIndex() { return mIndex; }
    virtual void SetIndex(int index) { mIndex = index; }
    virtual cFEElement* GetPreviousArrow() { return mPreviousArrow; }
    virtual cFEElement* GetNextArrow() { return mNextArrow; }

    // Move by one place. They say whether the bar is one that can be used.
    virtual bool OnPrevious();
    virtual bool OnPreviousReleased();
    virtual bool OnNext();
    virtual bool OnNextReleased();
    virtual void SetPreviousArrow(cFEElement* element);
    virtual void SetNextArrow(cFEElement* element);
    virtual void PlaceThumb() = 0;

protected:
    int mCount;
    int mIndex;
    cFEElement* mPreviousArrow;
    cFEElement* mNextArrow;
    cFEElement* mTrack;
    cFEElement* mThumb;
};

class cFEHScroll : public cFEScroll {
public:
    cFEHScroll(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
               int height, int count, bool absolute, bool keepsX);

    virtual void SetCount(int count);
    virtual void PlaceThumb();

    virtual bool OnLeft() { return OnPrevious(); }
    virtual bool OnLeftReleased() { return OnPreviousReleased(); }
    virtual bool OnRight() { return OnNext(); }
    virtual bool OnRightReleased() { return OnNextReleased(); }
    virtual void SetLeftArrow(cFEElement* element) { SetPreviousArrow(element); }
    virtual void SetRightArrow(cFEElement* element) { SetNextArrow(element); }
};

class cFEVScroll : public cFEScroll {
public:
    cFEVScroll(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
               int height, int count, bool absolute, bool keepsX);

    virtual void SetTrack(cFEElement* element);
    virtual void SetCount(int count);
    virtual void SetPreviousArrow(cFEElement* element);
    virtual void SetNextArrow(cFEElement* element);
    virtual void PlaceThumb();

    virtual bool OnUp() { return OnPrevious(); }
    virtual bool OnUpReleased() { return OnPreviousReleased(); }
    virtual bool OnDown() { return OnNext(); }
    virtual bool OnDownReleased() { return OnNextReleased(); }
    virtual void SetUpArrow(cFEElement* element) { SetPreviousArrow(element); }
    virtual void SetDownArrow(cFEElement* element) { SetNextArrow(element); }

private:
    void FitTrack(); // 0x800D689C
};

#endif
