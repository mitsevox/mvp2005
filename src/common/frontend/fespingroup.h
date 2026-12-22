// fespingroup.h: a choice with an arrow on each side ("SpinGroup" in the element type table). The
// class name is EA's type name with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FESPINGROUP_H
#define FESPINGROUP_H

#include "common/frontend/feelement.h"

// The two arrows around a choice. The screen passes its buttons on, the group moves the arrows and
// calls cFEScreen::OnSpin, and the screen changes what is shown.
class cFESpinGroup : public cFEGroup {
public:
    cFESpinGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, cFEScreen* screen, bool flag8, bool flag9, float alpha);

    virtual void Init();
    virtual void Update();
    virtual bool Unk0B0(int value);

    // Tell the screen that the choice moved on or back.
    virtual void SpinNext();
    virtual void SpinPrevious();
    // Moves every list of the group to the given entry.
    virtual void SetIndex(int index);

    // The buttons, pressed and let go. A press clicks when playSound is set.
    virtual void OnNext(bool playSound);
    virtual void OnNextReleased();
    virtual void OnPrevious(bool playSound);
    virtual void OnPreviousReleased();

    virtual cFEElement* GetNextArrow() { return mNextArrow; }
    virtual cFEElement* GetPreviousArrow() { return mPreviousArrow; }
    virtual void SetArrowsVisible(bool visible);

private:
    cFEElement* mNextArrow;
    cFEElement* mPreviousArrow;
    char mPad4C[0x28]; // Two timers that repeat a held button, not read yet.
    cFEScreen* mScreen;
};

#endif
