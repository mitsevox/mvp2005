// febutton.h: a button made of other elements ("Button" in the element type table). The class name is
// EA's type name with the front end's prefix; the rest is ours (evidence.tsv).
#ifndef FEBUTTON_H
#define FEBUTTON_H

#include "common/frontend/feelement.h"

// One thing on the screen with a different look for each of its states: each look is an element of
// its own, and the button draws the one for the state it is in.
class cFEButton : public cFEElement {
public:
    cFEButton(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
              int height, bool followsPointer, int helpTextId, bool absolute, bool keepsX);
    virtual ~cFEButton();

    virtual void Draw();
    virtual void Update();
    virtual void MoveTo(int x, int y, int startFrame, int endFrame);
    virtual void SetX(int x);
    virtual void SetY(int y);
    virtual void SetHighlighted(bool highlighted);
    virtual void SetLayer(int layer);
    virtual void SetAlpha(float alpha);
    virtual void SetBlendAlpha(float value);
    virtual bool CheckPointer(cFEScreen* screen);

    // The width of the button and of every look.
    virtual void SetAllWidths(int width);
    virtual void SetNormalLook(cFEElement* element);
    virtual void SetPressedLook(cFEElement* element);
    virtual void SetHighlightedLook(cFEElement* element);
    virtual void SetDisabledLook(cFEElement* element);
    virtual void SetSelectedLook(cFEElement* element);

private:
    cFEElement* mNormalLook;
    cFEElement* mPressedLook;
    cFEElement* mHighlightedLook;
    cFEElement* mDisabledLook;
    cFEElement* mSelectedLook;
    int mHelpTextId; // shown in the help line while the pointer is on the button, or 0
};

#endif
