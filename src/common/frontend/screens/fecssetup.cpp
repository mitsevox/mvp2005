#include "common/frontend/screens/fecssetup.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"

// No part is chosen yet.
cFECsSetup::cFECsSetup(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPicture = 0;
    mTitle = 0;
    mRename = 0;
    mSetup = 0;
    mCollection = 0;
    mUnk148 = 0;
    mUnk14C = 0;
    mUnk150 = 0;
    for (int i = 0; i < 13; i++)
        mParts[i].Clear();
    mCollection = lbl_8061930C->GetWeightCollection();
}

// Down was let go: the menu stops scrolling.
bool cFECsSetup::OnDownReleased(int pad) {
    mSetup->OnDownReleased();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFECsSetup::OnUpReleased(int pad) {
    mSetup->OnUpReleased();
    return true;
}

// Moves right in the menu.
bool cFECsSetup::OnRight(int pad) {
    mSetup->OnRight();
    return true;
}

// Right was let go: the menu stops scrolling.
bool cFECsSetup::OnRightReleased(int pad) {
    mSetup->OnRightReleased();
    return true;
}

// Moves left in the menu.
bool cFECsSetup::OnLeft(int pad) {
    mSetup->OnLeft();
    return true;
}

// Left was let go: the menu stops scrolling.
bool cFECsSetup::OnLeftReleased(int pad) {
    mSetup->OnLeftReleased();
    return true;
}
