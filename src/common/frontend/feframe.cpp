// feframe.cpp: the frame that stretches. See feframe.h.
#include "common/frontend/feframe.h"

#include "common/frontend/feshape.h"

// A new frame has no parts; Init finds them.
cFEFrame::cFEFrame(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                   int height, bool followsPointer, bool absolute, bool keepsX, float alpha)
    : cFEGroup(name, depth, visible, enabled, x, y, width, height, followsPointer, absolute, keepsX,
               alpha)
{
    mNormalParts = 0;
    mPressedParts = 0;
    mHighlightedParts = 0;
    mDisabledParts = 0;
    mSelectedParts = 0;
    mType = FEELEMENT_FRAME;
}

// Finds the parts of each state. A state without pictures counts as one the frame does not have.
void cFEFrame::Init()
{
    mNormalParts = Find("NO", true)->AsGroup();
    mPressedParts = Find("PR", true)->AsGroup();
    mHighlightedParts = Find("HI", true)->AsGroup();
    mDisabledParts = Find("DI", true)->AsGroup();
    mSelectedParts = Find("SE", true)->AsGroup();
    if (!mNormalParts->FindType(FEELEMENT_SHAPE, true))
        mNormalParts = 0;
    else
        InitParts(mNormalParts);
    if (!mPressedParts->FindType(FEELEMENT_SHAPE, true))
        mPressedParts = 0;
    else
        InitParts(mPressedParts);
    if (!mHighlightedParts->FindType(FEELEMENT_SHAPE, true))
        mHighlightedParts = 0;
    else
        InitParts(mHighlightedParts);
    if (!mDisabledParts->FindType(FEELEMENT_SHAPE, true))
        mDisabledParts = 0;
    else
        InitParts(mDisabledParts);
    if (!mSelectedParts->FindType(FEELEMENT_SHAPE, true))
        mSelectedParts = 0;
    else
        InitParts(mSelectedParts);
}

// The nine parts by column, by row, and in order.
static const char* sLeftParts[] = {"F1", "F4", "F7"};
static const char* sMiddleParts[] = {"F2", "F5", "F8"};
static const char* sRightParts[] = {"F3", "F6", "F9"};
static const char* sTopParts[] = {"F1", "F2", "F3"};
static const char* sCenterParts[] = {"F4", "F5", "F6"};
static const char* sBottomParts[] = {"F7", "F8", "F9"};
static const char* sParts[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9"};

// Shows the parts of the state the frame is in, or the normal ones where it has none for it.
void cFEFrame::Draw()
{
    if (mVisible) {
        if (mPressed) {
            if (mNormalParts)
                mNormalParts->SetVisible(false);
            if (mPressedParts)
                mPressedParts->SetVisible(true);
            else if (mNormalParts)
                mNormalParts->SetVisible(true);
            if (mHighlightedParts)
                mHighlightedParts->SetVisible(false);
            if (mDisabledParts)
                mDisabledParts->SetVisible(false);
            if (mSelectedParts)
                mSelectedParts->SetVisible(false);
        } else if (mHighlighted) {
            if (mNormalParts)
                mNormalParts->SetVisible(false);
            if (mPressedParts)
                mPressedParts->SetVisible(false);
            if (mHighlightedParts)
                mHighlightedParts->SetVisible(true);
            else if (mNormalParts)
                mNormalParts->SetVisible(true);
            if (mDisabledParts)
                mDisabledParts->SetVisible(false);
            if (mSelectedParts)
                mSelectedParts->SetVisible(false);
        } else if (!mEnabled) {
            if (mNormalParts)
                mNormalParts->SetVisible(false);
            if (mPressedParts)
                mPressedParts->SetVisible(false);
            if (mHighlightedParts)
                mHighlightedParts->SetVisible(false);
            if (mDisabledParts)
                mDisabledParts->SetVisible(true);
            else if (mNormalParts)
                mNormalParts->SetVisible(true);
            if (mSelectedParts)
                mSelectedParts->SetVisible(false);
        } else if (mSelected) {
            if (mNormalParts)
                mNormalParts->SetVisible(false);
            if (mPressedParts)
                mPressedParts->SetVisible(false);
            if (mHighlightedParts)
                mHighlightedParts->SetVisible(false);
            if (mDisabledParts)
                mDisabledParts->SetVisible(false);
            if (mSelectedParts)
                mSelectedParts->SetVisible(true);
            else if (mNormalParts)
                mNormalParts->SetVisible(true);
        } else {
            if (mNormalParts)
                mNormalParts->SetVisible(true);
            if (mPressedParts)
                mPressedParts->SetVisible(false);
            if (mHighlightedParts)
                mHighlightedParts->SetVisible(false);
            if (mDisabledParts)
                mDisabledParts->SetVisible(false);
            if (mSelectedParts)
                mSelectedParts->SetVisible(false);
        }
        cFEGroup::Draw();
    }
}

// A frame that follows the pointer lights while it is on it.
bool cFEFrame::CheckPointer(cFEScreen* screen)
{
    if (mFollowsPointer)
        SetHighlighted(IsPointedAt());
    return cFEGroup::CheckPointer(screen);
}

// The parts of every state are asked to stretch.
void cFEFrame::SetWidth(int width)
{
    mWidth = width;
    if (mNormalParts)
        StretchWidth(width, mNormalParts);
    if (mPressedParts)
        StretchWidth(width, mPressedParts);
    if (mHighlightedParts)
        StretchWidth(width, mHighlightedParts);
    if (mDisabledParts)
        StretchWidth(width, mDisabledParts);
    if (mSelectedParts)
        StretchWidth(width, mSelectedParts);
}

// The parts of every state are asked to stretch.
void cFEFrame::SetHeight(int height)
{
    mHeight = height;
    if (mNormalParts)
        StretchHeight(height, mNormalParts);
    if (mPressedParts)
        StretchHeight(height, mPressedParts);
    if (mHighlightedParts)
        StretchHeight(height, mHighlightedParts);
    if (mDisabledParts)
        StretchHeight(height, mDisabledParts);
    if (mSelectedParts)
        StretchHeight(height, mSelectedParts);
}

// Row by row: the left part goes to the edge of the frame, the middle one takes what the other two
// leave, and the right one follows it. The parts are looked up in the whole frame and not in the
// given group, so only the first state stretches.
void cFEFrame::StretchWidth(int width, cFEGroup* parts)
{
    for (int row = 0; row < 3; ++row) {
        cFEElement* left = Get(sLeftParts[row], true);
        cFEElement* middle = Get(sMiddleParts[row], true);
        cFEElement* right = Get(sRightParts[row], true);
        left->SetX(mX);
        middle->SetX(left->mX + left->mWidth);
        middle->SetWidth(width - left->mWidth - right->mWidth);
        right->SetX(middle->mX + middle->mWidth);
    }
}

// The same by column, from top to bottom.
void cFEFrame::StretchHeight(int height, cFEGroup* parts)
{
    for (int column = 0; column < 3; ++column) {
        cFEElement* top = Get(sTopParts[column], true);
        cFEElement* center = Get(sCenterParts[column], true);
        cFEElement* bottom = Get(sBottomParts[column], true);
        top->SetY(mY);
        center->SetY(top->mY + top->mHeight);
        center->SetHeight(height - top->mHeight - bottom->mHeight);
        bottom->SetY(center->mY + center->mHeight);
    }
}

// The places and sizes of the parts are drawn as parts of the screen.
void cFEFrame::InitParts(cFEGroup* parts)
{
    parts->Find(sParts[0], true);
    for (int part = 0; part < 9; ++part) {
        cFEElement* element = parts->Find(sParts[part], true);
        if (element)
            element->AsShape()->SetIsScaled(true);
    }
}
