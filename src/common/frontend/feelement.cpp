// feelement.cpp: what every element of a menu screen does. See feelement.h.
#include "common/frontend/feelement.h"

#include "common/frontend/femanager.h"

#include <string.h>

extern "C" int fn_802D7EE4(int slot);
// The screen that is up.
extern cFEElement* lbl_8061ABE4;

cFEElement::cFEElement(const char* name, eFEElementType type, int depth, bool visible, bool enabled,
                       int x, int y, int width, int height, bool flag8, bool flag9, int layer,
                       float alpha)
{
    mId = -1;
    mVisible = visible;
    mEnabled = enabled;
    mSelected = false;
    mHighlighted = false;
    mPressed = false;
    mPulsing = false;
    mMoving = false;
    mFollowsPointer = false;
    mUnkBit8 = flag8;
    mUnkBit9 = flag9;
    mUnkBit10 = false;
    mKeepsId = false;
    mType = type;
    mDepth = depth;
    mX = x;
    mY = y;
    mWidth = width;
    mHeight = height;
    mLayer = layer;
    mNext = 0;
    mNextSibling = 0;
    mMoveX = 0;
    mMoveY = 0;
    mMoveStartFrame = 0;
    mMoveEndFrame = 0;
    mAlpha = alpha;
    strncpy(mName, name, sizeof(mName));
}

// EA's names of the element types.
void cFEElement::Print()
{
    char type[32];
    switch (mType) {
    case FEELEMENT_SCREEN:
        strcpy(type, "Screen");
        break;
    case FEELEMENT_BUTTON:
        strcpy(type, "Button");
        break;
    case FEELEMENT_SHAPE:
        strcpy(type, "Shape");
        break;
    case FEELEMENT_GROUP:
        strcpy(type, "Group");
        break;
    case FEELEMENT_TEXT:
        strcpy(type, "Text");
        break;
    case FEELEMENT_TEXT_BUTTON:
        strcpy(type, "TextButton");
        break;
    case FEELEMENT_HSCROLL:
        strcpy(type, "HScroll");
        break;
    case FEELEMENT_VSCROLL:
        strcpy(type, "VScroll");
        break;
    case FEELEMENT_GRID_GROUP:
        strcpy(type, "GridGroup");
        break;
    case FEELEMENT_SHAPE_LIST:
        strcpy(type, "ShapeList");
        break;
    case FEELEMENT_TEXT_LIST:
        strcpy(type, "TextList");
        break;
    case FEELEMENT_SPIN_GROUP:
        strcpy(type, "SpinGroup");
        break;
    case FEELEMENT_SKU_SHAPE_LIST:
        strcpy(type, "SKUShapeList");
        break;
    }
}

// A change of state is drawn at once, also when the game skips frames.
void cFEElement::SetVisible(bool visible)
{
    if (mVisible != visible)
        cFEManager::sDrawOnce = 1;
    mVisible = visible;
}

void cFEElement::SetHighlighted(bool highlighted)
{
    if (mHighlighted != highlighted)
        cFEManager::sDrawOnce = 1;
    mHighlighted = highlighted;
}

void cFEElement::SetPressed(bool pressed)
{
    if (mPressed != pressed)
        cFEManager::sDrawOnce = 1;
    mPressed = pressed;
}

void cFEElement::SetEnabled(bool enabled)
{
    if (mEnabled != enabled)
        cFEManager::sDrawOnce = 1;
    mEnabled = enabled;
}

void cFEElement::SetSelected(bool selected)
{
    if (mSelected != selected)
        cFEManager::sDrawOnce = 1;
    mSelected = selected;
}

// Takes the element a step nearer to where MoveTo sends it.
void cFEElement::Update()
{
    if (mMoving) {
        if (cFEManager::sFrameCount >= mMoveEndFrame) {
            mX = mMoveX;
            mY = mMoveY;
            mMoving = false;
            mMoveX = 0;
            mMoveY = 0;
            mMoveStartFrame = 0;
            mMoveEndFrame = 0;
        } else if (cFEManager::sFrameCount >= mMoveStartFrame &&
                   cFEManager::sFrameCount <= mMoveEndFrame) {
            int framesLeft = mMoveEndFrame - cFEManager::sFrameCount;
            mX += (int)((mMoveX - mX + 0.5) / framesLeft);
            mY += (int)((mMoveY - mY + 0.5) / framesLeft);
        }
    }
}

void cFEElement::MoveTo(int x, int y, int startFrame, int endFrame)
{
    mMoving = true;
    mMoveX = x;
    mMoveY = y;
    mMoveStartFrame = startFrame;
    mMoveEndFrame = endFrame;
}

// Nothing checks that the element is what it is taken for.
cFEScreen* cFEElement::AsScreen()
{
    return (cFEScreen*)this;
}

cFEButton* cFEElement::AsButton()
{
    return (cFEButton*)this;
}

cFEShape* cFEElement::AsShape()
{
    return (cFEShape*)this;
}

cFERect* cFEElement::AsRect()
{
    return (cFERect*)this;
}

cFEText* cFEElement::AsText()
{
    return (cFEText*)this;
}

cFEGroup* cFEElement::AsGroup()
{
    return (cFEGroup*)this;
}

cFETextButton* cFEElement::AsTextButton()
{
    return (cFETextButton*)this;
}

cFEHScroll* cFEElement::AsHScroll()
{
    return (cFEHScroll*)this;
}

cFEVScroll* cFEElement::AsVScroll()
{
    return (cFEVScroll*)this;
}

cFEShapeList* cFEElement::AsShapeList()
{
    return (cFEShapeList*)this;
}

cFETextList* cFEElement::AsTextList()
{
    return (cFETextList*)this;
}

cFESpinGroup* cFEElement::AsSpinGroup()
{
    return (cFESpinGroup*)this;
}

cFEGridGroup* cFEElement::AsGridGroup()
{
    return (cFEGridGroup*)this;
}

cFESKUShapeList* cFEElement::AsSKUShapeList()
{
    return (cFESKUShapeList*)this;
}

cFEFrame* cFEElement::AsFrame()
{
    return (cFEFrame*)this;
}

// An element without a controller of its own has the one of the screen that is up. A screen has none
// but its own.
int cFEElement::GetId()
{
    if (mId != -1)
        return mId;
    if (mType != FEELEMENT_SCREEN && lbl_8061ABE4 && lbl_8061ABE4->mType == FEELEMENT_SCREEN &&
        lbl_8061ABE4->mId != -1)
        return lbl_8061ABE4->mId;
    return 0;
}

void cFEElement::SetOwnId(int id)
{
    mId = id;
}

void cFEElement::ClearId()
{
    mId = -1;
}

bool cFEElement::IsPointedAt()
{
    return false;
}

bool cFEElement::CheckPointer(cFEScreen* screen)
{
    if (mVisible)
        fn_802D7EE4(GetId());
    return false;
}

bool cFEElement::Unk0B8(int value)
{
    return false;
}

void cFEElement::Blend(cFEElement* from, cFEElement* to, float amount)
{
    amount = amount > 1.0f ? 1.0f : amount < 0.0f ? 0.0f : amount;
    int x = (int)((to->mX - from->mX) * amount) + from->mX;
    int y = (int)((to->mY - from->mY) * amount) + from->mY;
    int width = (int)((to->mWidth - from->mWidth) * amount) + from->mWidth;
    int height = (int)((to->mHeight - from->mHeight) * amount) + from->mHeight;
    float alpha = (to->GetAlpha() - from->GetAlpha()) * amount + from->GetAlpha();
    if (alpha < 0.001f)
        alpha = 0.0f;
    mVisible = from->mVisible;
    SetX(x);
    SetY(y);
    SetWidth(width);
    SetHeight(height);
    Unk0A8(alpha);
}

// The id goes to everything below the element too.
void cFEElement::SetId(int id)
{
    if (!mKeepsId) {
        SetOwnId(id);
        for (cFEElement* element = mNext; element && element->mDepth > mDepth;
             element = element->mNext) {
            if (!element->mKeepsId)
                element->SetOwnId(id);
        }
    }
}
