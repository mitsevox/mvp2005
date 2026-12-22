// fegroup.cpp: an element that holds others. See feelement.h.
#include "common/frontend/feelement.h"

#include "gamelib/gamelib.h"

#include <string.h>

// While it is on, a wide screen draws things in their true width around the given column.
extern "C" void fn_80317120(bool on, int x);

void MeasureToken(const char* str, char sep, int* len);

// A new group is empty.
cFEGroup::cFEGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                   int height, bool followsPointer, bool flag8, bool flag9, float alpha)
    : cFEElement(name, FEELEMENT_GROUP, depth, visible, enabled, x, y, width, height, flag8, flag9,
                 0, alpha)
{
    mFirstChild = 0;
    mFollowsPointer = followsPointer;
}

// Sets up what is in the group.
void cFEGroup::Init()
{
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->Init();
}

// What is in the group goes to the same layer.
void cFEGroup::SetLayer(int layer)
{
    mLayer = layer;
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetLayer(layer);
}

// The column is the side of the group that is farther from the middle of the screen.
void cFEGroup::Draw()
{
    cFEElement* child = mFirstChild;
    if (mUnkBit9) {
        int left = mX;
        int right = mX + mWidth;
        fn_80317120(true, abs(320 - left) > abs(320 - right) ? left : right);
    }
    for (; child; child = child->mNextSibling) {
        if (child->mVisible)
            child->Draw();
    }
    if (mUnkBit9)
        fn_80317120(false, 0);
}

// What is in the group lights up with it.
void cFEGroup::SetHighlighted(bool highlighted)
{
    cFEElement::SetHighlighted(highlighted);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetHighlighted(highlighted);
}

// What is in the group can be used when the group can.
void cFEGroup::SetEnabled(bool enabled)
{
    cFEElement::SetEnabled(enabled);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetEnabled(enabled);
}

// What is in the group is selected with it.
void cFEGroup::SetSelected(bool selected)
{
    cFEElement::SetSelected(selected);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetSelected(selected);
}

// What is in the group looks pressed with it.
void cFEGroup::SetPressed(bool pressed)
{
    cFEElement::SetPressed(pressed);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetPressed(pressed);
}

// What is in the group pulses with it.
void cFEGroup::SetPulsing(bool value)
{
    mPulsing = value;
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetPulsing(value);
}

// What is in the group gets the same alpha.
void cFEGroup::SetAlpha(float alpha)
{
    cFEElement::SetAlpha(alpha);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetAlpha(alpha);
}

// What is in the group fades with it.
void cFEGroup::Unk0A8(float value)
{
    cFEElement::Unk0A8(value);
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->Unk0A8(value);
}

// What is in the group keeps its place in it.
void cFEGroup::SetX(int x)
{
    int distance = x - mX;
    mX = x;
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetX(child->mX + distance);
}

// What is in the group moves up or down with it.
void cFEGroup::SetY(int y)
{
    int distance = y - mY;
    mY = y;
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling)
        child->SetY(child->mY + distance);
}

// Takes the first name of the path among the group's own elements, and leaves the rest to the group
// it finds.
cFEElement* cFEGroup::FindPath(const char* path)
{
    char name[16];
    int length = 0;
    MeasureToken(path, '/', &length);
    strncpy(name, path, length);
    name[length] = 0;
    bool last = path[length] == 0;
    path += length + 1;
    for (cFEElement* child = mFirstChild; child; child = child->mNextSibling) {
        if (strcmp(child->mName, name) == 0) {
            if (last)
                return child;
            if (child->mType == FEELEMENT_GROUP || child->mType == FEELEMENT_GRID_GROUP ||
                child->mType == FEELEMENT_SCREEN || child->mType == FEELEMENT_SPIN_GROUP) {
                cFEElement* element = ((cFEGroup*)child)->FindPath(path);
                if (element)
                    return element;
            }
        }
    }
    return 0;
}

// The same as FindPath.
cFEElement* cFEGroup::GetPath(const char* path)
{
    cFEElement* element = FindPath(path);
    if (!element)
        return 0;
    return element;
}

// The elements below the group follow it in the screen's list, until one that is not deeper.
cFEElement* cFEGroup::Find(const char* name, bool anyDepth)
{
    cFEElement* element = mNext;
    while (element) {
        if (element->mDepth <= mDepth)
            break;
        if (!anyDepth) {
            while (element) {
                if (element->mDepth <= mDepth + 1)
                    break;
                element = element->mNext;
            }
            if (!element || element->mDepth <= mDepth)
                break;
        }
        if (strcmp(element->mName, name) == 0)
            return element;
        element = element->mNext;
    }
    return 0;
}

// Goes through the group like Find, and takes the first element of the type.
cFEElement* cFEGroup::FindType(eFEElementType type, bool anyDepth)
{
    cFEElement* element = mNext;
    while (element) {
        if (element->mDepth <= mDepth)
            break;
        if (!anyDepth) {
            while (element) {
                if (element->mDepth <= mDepth + 1)
                    break;
                element = element->mNext;
            }
            if (!element || element->mDepth <= mDepth)
                break;
        }
        if (element->mType == type)
            return element;
        element = element->mNext;
    }
    return 0;
}

// The same as Find.
cFEElement* cFEGroup::Get(const char* name, bool anyDepth)
{
    cFEElement* element = Find(name, anyDepth);
    if (!element)
        return 0;
    return element;
}

// The same as FindType.
cFEElement* cFEGroup::GetType(eFEElementType type, bool anyDepth)
{
    return FindType(type, anyDepth);
}

// Everything in the group, at any depth.
void cFEGroup::PrintAll()
{
    for (cFEElement* element = mNext; element && element->mDepth > mDepth;
         element = element->mNext)
        element->Print();
}

// Lights everything in the group while the pointer is on it.
bool cFEGroup::CheckPointer(cFEScreen* screen)
{
    if (mFollowsPointer) {
        bool pointedAt = IsPointedAt();
        for (cFEElement* element = mNext; element && element->mDepth > mDepth;
             element = element->mNext) {
            if (element->mHighlighted != pointedAt)
                element->SetHighlighted(pointedAt);
        }
    }
    return cFEElement::CheckPointer(screen);
}
