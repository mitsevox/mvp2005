// feelement.cpp: what every element of a menu screen does. See feelement.h.
#include "common/frontend/feelement.h"

#include "common/frontend/femanager.h"
#include "common/input/controllers.h"

#include <string.h>

// The screen whose elements are being asked about the pointer (fescreen.cpp), and 0 the rest of the
// time.
cFEElement* gAskedScreen = 0;

// A new element belongs to no controller and is in none of the states but the two it is given.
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

// Highlighted: the player's choice is on it.
void cFEElement::SetHighlighted(bool highlighted)
{
    if (mHighlighted != highlighted)
        cFEManager::sDrawOnce = 1;
    mHighlighted = highlighted;
}

// Pressed: its button is held down.
void cFEElement::SetPressed(bool pressed)
{
    if (mPressed != pressed)
        cFEManager::sDrawOnce = 1;
    mPressed = pressed;
}

// An element that is not enabled still shows, but cannot be used.
void cFEElement::SetEnabled(bool enabled)
{
    if (mEnabled != enabled)
        cFEManager::sDrawOnce = 1;
    mEnabled = enabled;
}

// Selected: it is the one that was picked, wherever the player's choice has gone since.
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

// The frames are counted like cFEManager::sFrameCount. Update does the moving.
void cFEElement::MoveTo(int x, int y, int startFrame, int endFrame)
{
    mMoving = true;
    mMoveX = x;
    mMoveY = y;
    mMoveStartFrame = startFrame;
    mMoveEndFrame = endFrame;
}

// The fifteen functions from here on give the element as one of its types. Nothing checks that it is
// what it is taken for.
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

// The callers only use what every element has.
cFEElement* cFEElement::AsElement()
{
    return this;
}

// An element without a controller of its own has the one of the screen that is up. A screen has none
// but its own.
int cFEElement::GetId()
{
    if (mId != -1)
        return mId;
    if (mType != FEELEMENT_SCREEN && gAskedScreen && gAskedScreen->mType == FEELEMENT_SCREEN &&
        gAskedScreen->mId != -1)
        return gAskedScreen->mId;
    return 0;
}

// Gives the element a controller of its own.
void cFEElement::SetOwnId(int id)
{
    mId = id;
}

// Leaves the element to the controller of the screen that is up.
void cFEElement::ClearId()
{
    mId = -1;
}

// Always no: the GameCube has no pointer.
bool cFEElement::IsPointedAt()
{
    return false;
}

// The GameCube has no pointer: the controller is looked up and the answer is no.
bool cFEElement::CheckPointer(cFEScreen* screen)
{
    if (mVisible)
        GetControllerBackendWord(GetId());
    return false;
}

// No kind of element on the GameCube takes the value.
bool cFEElement::Unk0B8(int value)
{
    return false;
}

// Place, size and alpha change evenly from one to the other. An alpha near nothing is 0.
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
