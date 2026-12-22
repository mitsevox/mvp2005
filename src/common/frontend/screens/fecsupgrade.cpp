#include "common/frontend/screens/fecsupgrade.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"

// Starts with nothing looked up or chosen.
cFECsUpgrade::cFECsUpgrade(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mLevels = 0;
    mInfo = 0;
    mCollection = 0;
    mUnk140 = 0;
    mUnk144 = 0;
    mCollection = lbl_8061930C->GetWeightCollection();
}

// Down was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnDownReleased(int pad) {
    mLevels->OnDownReleased();
    return true;
}

// Up was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnUpReleased(int pad) {
    mLevels->OnUpReleased();
    return true;
}
