// febutton.cpp: a button and its looks. See febutton.h.
#include "common/frontend/febutton.h"

#include "common/frontend/fehelplayout.h"
#include "common/frontend/femanager.h"
#include "common/input/controllers.h"

// The looks are given to the button once they are made.
cFEButton::cFEButton(const char* name, int depth, bool visible, bool enabled, int x, int y,
                     int width, int height, bool followsPointer, int helpTextId, bool absolute,
                     bool keepsX)
    : cFEElement(name, FEELEMENT_BUTTON, depth, visible, enabled, x, y, width, height, absolute,
                 keepsX, 0, 1.0f)
{
    mNormalLook = 0;
    mPressedLook = 0;
    mHighlightedLook = 0;
    mDisabledLook = 0;
    mSelectedLook = 0;
    mHelpTextId = helpTextId;
    mFollowsPointer = followsPointer;
}

// The looks belong to the button.
cFEButton::~cFEButton()
{
    if (mNormalLook)
        delete mNormalLook;
    if (mPressedLook)
        delete mPressedLook;
    if (mHighlightedLook)
        delete mHighlightedLook;
    if (mDisabledLook)
        delete mDisabledLook;
    if (mSelectedLook)
        delete mSelectedLook;
}

// Draws the look of the state the button is in.
void cFEButton::Draw()
{
    if (mVisible) {
        cFEElement* look = mNormalLook;
        if (!mEnabled)
            look = mDisabledLook;
        else if (mPressed)
            look = mPressedLook;
        else if (mSelected)
            look = mSelectedLook;
        else if (mHighlighted)
            look = mHighlightedLook;
        if (look)
            look->Draw();
    }
}

// All the looks run, whichever shows.
void cFEButton::Update()
{
    cFEElement::Update();
    if (mNormalLook)
        mNormalLook->Update();
    if (mPressedLook)
        mPressedLook->Update();
    if (mHighlightedLook)
        mHighlightedLook->Update();
    if (mDisabledLook)
        mDisabledLook->Update();
    if (mSelectedLook)
        mSelectedLook->Update();
}

// The highlighted look pulses while the button is lit.
void cFEButton::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
    if (mHighlightedLook) {
        mHighlightedLook->SetHighlighted(highlighted);
        mHighlightedLook->SetPulsing(highlighted);
    }
}

// The looks go where the button goes.
void cFEButton::MoveTo(int x, int y, int startFrame, int endFrame)
{
    cFEElement::MoveTo(x, y, startFrame, endFrame);
    if (mNormalLook)
        mNormalLook->MoveTo(x, y, startFrame, endFrame);
    if (mPressedLook)
        mPressedLook->MoveTo(x, y, startFrame, endFrame);
    if (mHighlightedLook)
        mHighlightedLook->MoveTo(x, y, startFrame, endFrame);
    if (mDisabledLook)
        mDisabledLook->MoveTo(x, y, startFrame, endFrame);
    if (mSelectedLook)
        mSelectedLook->MoveTo(x, y, startFrame, endFrame);
}

// The looks keep their places on the button.
void cFEButton::SetX(int x)
{
    int distance = x - mX;
    mX = x;
    if (mNormalLook)
        mNormalLook->SetX(mNormalLook->mX + distance);
    if (mPressedLook)
        mPressedLook->SetX(mPressedLook->mX + distance);
    if (mHighlightedLook)
        mHighlightedLook->SetX(mHighlightedLook->mX + distance);
    if (mDisabledLook)
        mDisabledLook->SetX(mDisabledLook->mX + distance);
    if (mSelectedLook)
        mSelectedLook->SetX(mSelectedLook->mX + distance);
}

// The looks keep their places on the button.
void cFEButton::SetY(int y)
{
    int distance = y - mY;
    mY = y;
    if (mNormalLook)
        mNormalLook->SetY(mNormalLook->mY + distance);
    if (mPressedLook)
        mPressedLook->SetY(mPressedLook->mY + distance);
    if (mHighlightedLook)
        mHighlightedLook->SetY(mHighlightedLook->mY + distance);
    if (mDisabledLook)
        mDisabledLook->SetY(mDisabledLook->mY + distance);
    if (mSelectedLook)
        mSelectedLook->SetY(mSelectedLook->mY + distance);
}

// The looks are on the layer of the button.
void cFEButton::SetLayer(int layer)
{
    mLayer = layer;
    if (mNormalLook)
        mNormalLook->SetLayer(layer);
    if (mPressedLook)
        mPressedLook->SetLayer(layer);
    if (mHighlightedLook)
        mHighlightedLook->SetLayer(layer);
    if (mDisabledLook)
        mDisabledLook->SetLayer(layer);
    if (mSelectedLook)
        mSelectedLook->SetLayer(layer);
}

// How the button looks when it is in none of the other states.
void cFEButton::SetNormalLook(cFEElement* element)
{
    mNormalLook = element;
    mNormalLook->SetLayer(mLayer);
    mNormalLook->SetVisible(true);
}

// How the button looks while it is held down.
void cFEButton::SetPressedLook(cFEElement* element)
{
    mPressedLook = element;
    mPressedLook->SetLayer(mLayer);
    mPressedLook->SetVisible(true);
}

// How the button looks while the player's choice is on it.
void cFEButton::SetHighlightedLook(cFEElement* element)
{
    mHighlightedLook = element;
    mHighlightedLook->SetLayer(mLayer);
    mHighlightedLook->SetVisible(true);
}

// How the button looks when it cannot be used.
void cFEButton::SetDisabledLook(cFEElement* element)
{
    mDisabledLook = element;
    mDisabledLook->SetLayer(mLayer);
    mDisabledLook->SetVisible(true);
}

// How the button looks when it is the one that was picked.
void cFEButton::SetSelectedLook(cFEElement* element)
{
    mSelectedLook = element;
    mSelectedLook->SetLayer(mLayer);
    mSelectedLook->SetVisible(true);
}

// Lights the button and shows its help line while the pointer is on it.
bool cFEButton::CheckPointer(cFEScreen* screen)
{
    if (mHelpTextId && IsPointedAt()) {
        cFEText* help = cFEManager::Get()->GetHelpLayout()->GetHelpText();
        if (help)
            help->SetTextId(mHelpTextId);
    }
    if (mFollowsPointer) {
        GetControllerBackendWord(GetId());
        GetControllerBackendWord(GetId());
        if (IsPointedAt() && !mHighlighted)
            SetHighlighted(true);
        else if (!IsPointedAt() && mHighlighted)
            SetHighlighted(false);
    }
    return cFEElement::CheckPointer(screen);
}

// The button itself draws nothing: its looks take the alpha.
void cFEButton::SetAlpha(float alpha)
{
    cFEElement* looks[] = {mNormalLook, mPressedLook, mHighlightedLook, mDisabledLook,
                           mSelectedLook};
    for (int look = 0; look < 5; ++look) {
        if (looks[look])
            looks[look]->SetAlpha(alpha);
    }
}

// The looks fade with the button.
void cFEButton::SetBlendAlpha(float value)
{
    cFEElement* looks[] = {mNormalLook, mPressedLook, mHighlightedLook, mDisabledLook,
                           mSelectedLook};
    for (int look = 0; look < 5; ++look) {
        if (looks[look])
            looks[look]->SetBlendAlpha(value);
    }
}

// SetWidth changes the button alone; this one takes its looks along.
void cFEButton::SetAllWidths(int width)
{
    mWidth = width;
    if (mNormalLook)
        mNormalLook->SetWidth(width);
    if (mPressedLook)
        mPressedLook->SetWidth(width);
    if (mHighlightedLook)
        mHighlightedLook->SetWidth(width);
    if (mDisabledLook)
        mDisabledLook->SetWidth(width);
    if (mSelectedLook)
        mSelectedLook->SetWidth(width);
}
